#include "rlh-pairing-output.h"
#include <cinttypes>

#define CLIENT 0
#define SERVER 1

using json = nlohmann::json;

/**
 * @brief Converts a 32-bit bitmask to a human-readable binary string
 * 
 * This helper function takes a 32-bit unsigned integer and converts it to
 * a string of '0' and '1' characters representing the binary value,
 * formatted with spaces every 4 bits for readability.
 * 
 * Example: 0x0F (15 decimal) -> "0000 1111"
 * 
 * @param mask  32-bit bitmask value to convert
 * @return      std::string containing formatted binary representation
 * 
 * @note The returned string always contains 35 characters: 32 bits + 3 spaces
 * @note Spaces are inserted after every 4th bit (positions 3, 7, 11, 15, 19, 23, 27)
 * 
 * @code
 * uint32_t value = 0x12345678;
 * std::string binary = bits_to_string(value);
 * // Result: "0001 0010 0011 0100 0101 0110 0111 1000"
 * @endcode
 */
std::string bits_to_string(uint32_t value)
{
    std::string s;
    s.reserve(32);
    for (int i = 31; i >= 0; --i) {
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

/**
 * @brief Clear all connectors when configuration changes
 * Delete all entries from output_tcp_connector_status table
 * and clear the local tracking maps
 */
void clear_all_connectors(void)
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) return;

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        mysql_close(conn);
        return;
    }
    // Delete all entries from the table
    if (mysql_query(conn, "TRUNCATE TABLE output_tcp_connector_status")) {
        //dbg_printf("Failed to delete connectors from DB: %s\n", mysql_error(conn));
    } else {
        //dbg_printf("Deleted all connectors from database\n");
    }
    
    // Get current DDS, MQTT, and OPCUA bitmasks before updating tcp_bitmask
    uint32_t dds_bitmask = 0;
    uint32_t mqtt_bitmask = 0;
    uint32_t opcua_bitmask = 0;
    const char* read_query = "SELECT dds_bitmask, mqtt_bitmask, opcua_bitmask FROM connection_status WHERE id = 1";
    
    if (mysql_query(conn, read_query) == 0) {
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                if (row[0]) dds_bitmask   = (uint32_t)atoi(row[0]);
                if (row[1]) mqtt_bitmask  = (uint32_t)atoi(row[1]);
                if (row[2]) opcua_bitmask = (uint32_t)atoi(row[2]);
            }
            mysql_free_result(result);
        }
    }
    
    // New tcp_bitmask after clearing (keep upper nibble, clear lower nibble)
    uint32_t new_tcp_bitmask = 0; // will be fetched from DB after update, or compute directly
    
    // Update tcp_bitmask (preserve upper nibble) and compute overall_bitmask
    // We can do both in a single UPDATE using SQL expressions
    char update_query[512];
    snprintf(update_query, sizeof(update_query),
             "UPDATE connection_status SET "
             "tcp_bitmask = (tcp_bitmask & 0xF0), "
             "overall_bitmask = ((tcp_bitmask & 0xF0) | %u | %u | %u) "
             "WHERE id = 1",
             dds_bitmask, mqtt_bitmask, opcua_bitmask);
    
    if (mysql_query(conn, update_query)) {
        dbg_printf("Failed to update connection_status from DB: %s\n", mysql_error(conn));
    } else {
        dbg_printf("Update connection_status from database\n");
    }
    
    mysql_close(conn);
    
    // Clear local tracking
    {
       std::lock_guard<std::mutex> lock(connector_mutex);
       discovered_connectors.clear();
       connector_last_seen.clear();
    }
    //dbg_printf("Cleared all connectors from tracking (Total: 0)\n");
}


/**
 * @brief Updates or inserts connector status information into the database with caching optimization
 * 
 * This function records the status of a discovered connector (e.g., TCP client) in the 
 * `output_tcp_connector_status` table. It uses a caching mechanism to minimize unnecessary 
 * database operations.
 * 
 * The function performs the following steps:
 * 1. **Cache Check**: Determines if a database update is needed based on:
 *    - New connector (always update)
 *    - Status changed (update immediately)
 *    - Port status or mapping mask changed (update immediately)
 *    - Time-based refresh (update every 30 seconds even if unchanged)
 * 
 * 2. **Memory Tracking**: Updates in-memory structures for active connector tracking:
 *    - Updates `connector_last_seen` map with current timestamp
 *    - Adds to `discovered_connectors` set if new
 * 
 * 3. **Database Operation**: If update needed, performs either:
 *    - INSERT for new connectors (stores first_seen and last_seen timestamps)
 *    - UPDATE for existing connectors (updates last_seen only)
 * 
 * **Key Features**:
 * - Uses IP address as the unique identifier (not IP:port) - multiple entries with same IP
 *   but different ports will overwrite each other
 * - Converts bitmask values to binary string representation for better readability in DB
 * - Implements debouncing to prevent database flooding from frequent updates
 * - Escapes all string inputs to prevent SQL injection
 * 
 * **Cache Structure**:
 * - `connector_cache`: Maps IP -> ConnectorCache containing status, port_status, 
 *   mapping_mask, and last_db_update timestamp
 * - `cache_mutex`: Protects access to connector_cache
 * 
 * **Database Table** (`output_tcp_connector_status`):
 * - `connector_ip` (PRIMARY KEY): Connector's IP address
 * - `connector_port`: Port number (most recent if multiple)
 * - `role`: Connector role (e.g., "master", "slave")
 * - `connection_type`: Type of connection ("tcp", "tls", etc.)
 * - `status`: Current status ("active", "stale", "offline")
 * - `first_seen`: Timestamp when connector was first discovered
 * - `last_seen`: Timestamp of most recent heartbeat
 * - `last_status_bin`: Binary string representation of port_status
 * - `last_mapping_mask_bin`: Binary string representation of mapping_mask
 * 
 * @param connector_ip     IP address of the connector (used as unique key)
 * @param connector_port   Port number the connector is using
 * @param role             Connector's functional role (e.g., "relay_controller")
 * @param connection_type  Protocol type ("TCP", "TLS", "MQTT", "DDS")
 * @param status           Current state ("active", "stale", "offline")
 * @param port_status      Bitmask representing which ports/channels are active
 * @param mapping_mask     Bitmask for output mapping configuration
 * 
 * @note Uses global mutexes: cache_mutex (for connector_cache) and connector_mutex 
 *       (for connector_last_seen/discovered_connectors)
 * @note Database updates are rate-limited to max once per 30 seconds for unchanged data
 * @note MySQL connection errors are silently ignored (errors logged but function continues)
 * @note Binary string conversion uses bits_to_string() helper function
 * 
 * @global connector_cache       Map caching connector data to reduce DB writes
 * @global connector_last_seen   Map tracking last heartbeat time per connector
 * @global discovered_connectors Set of currently active connector IPs
 * 
 * @sideeffects Updates or inserts record in output_tcp_connector_status table
 * @sideeffects Updates in-memory connector tracking structures
 * 
 * @warning Multiple connectors on same IP but different ports will overwrite each other
 *          since only IP is used as key
 */
void update_connector_status_in_db(const std::string& connector_ip, 
                                   int connector_port, 
                                   const std::string& role, 
                                   const std::string& connection_type,
                                   const std::string& status,
                                   uint32_t port_status,
                                   uint32_t mapping_mask)
{
    // Use only IP as the key (not port)
    std::string key = connector_ip;
    auto now = std::chrono::steady_clock::now();
    
    // Check if we need to update the database
    bool need_db_update = false;
    bool is_new_connector = false;
    
    {
        std::lock_guard<std::mutex> lock(cache_mutex);
        
        auto it = connector_cache.find(key);
        if (it == connector_cache.end()) {
            // New connector - always update DB
            need_db_update = true;
            is_new_connector = true;
            
            ConnectorCache cache;
            cache.status = status;
            cache.port_status = port_status;
            cache.mapping_mask = mapping_mask;
            cache.last_db_update = now;
            connector_cache[key] = cache;
            //dbg_printf("DEBUG: New connector discovered (IP: %s)\n", connector_ip.c_str());
        } else {
            ConnectorCache& cache = it->second;
            
            // Check if status or values changed significantly
            bool status_changed = (cache.status != status);
            bool values_changed = (cache.port_status != port_status || 
                                   cache.mapping_mask != mapping_mask);
            
            // Check if last DB update was more than 30 seconds ago
            auto time_since_last_update = std::chrono::duration_cast<std::chrono::seconds>(
                now - cache.last_db_update);
            
            // Update DB if: status changed, values changed, or 30 seconds passed
            if (status_changed || values_changed || time_since_last_update.count() >= 30) {
                need_db_update = true;
                cache.status = status;
                cache.port_status = port_status;
                cache.mapping_mask = mapping_mask;
                cache.last_db_update = now;
                //dbg_printf("DEBUG: Existing connector needs DB update (IP: %s)\n", connector_ip.c_str());
            } else {
                //dbg_printf("DEBUG: Existing connector unchanged, skipping DB update (IP: %s)\n", connector_ip.c_str());
            }
        }
    }
    
    // Update in-memory tracking (use IP as key)
    {
        std::lock_guard<std::mutex> lock(connector_mutex);
        connector_last_seen[key] = now;
        
        if (discovered_connectors.find(key) == discovered_connectors.end()) {
            discovered_connectors.insert(key);
            //dbg_printf("🔍 NEW CONNECTOR DISCOVERED: %s (Total: %zu)\n", 
            //           connector_ip.c_str(), discovered_connectors.size());
        }
    }
    
    // Only update database if needed
    if (need_db_update) {
        MYSQL *conn = mysql_init(nullptr);
        if (!conn) return;

        if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
            //dbg_printf("ERROR: MySQL connection failed in update_connector_status_in_db\n");
            mysql_close(conn);
            return;
        }

        // Get current timestamp
        auto now_sys = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now_sys);
        struct tm* local_time = std::localtime(&now_time);
        
        char time_buffer[64];
        strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", local_time);
        
        // Convert to binary string for display
        std::string status_bin = bits_to_string(port_status);
        std::string mask_bin = bits_to_string(mapping_mask);
        
        // Escape strings for SQL
        char escaped_ip[64];
        char escaped_role[16];
        char escaped_type[16];
        char escaped_status[32];
        char escaped_time[64];
        char escaped_status_bin[128];
        char escaped_mask_bin[128];
        
        mysql_real_escape_string(conn, escaped_ip, connector_ip.c_str(), connector_ip.length());
        mysql_real_escape_string(conn, escaped_role, role.c_str(), role.length());
        mysql_real_escape_string(conn, escaped_type, connection_type.c_str(), connection_type.length());
        mysql_real_escape_string(conn, escaped_status, status.c_str(), status.length());
        mysql_real_escape_string(conn, escaped_time, time_buffer, strlen(time_buffer));
        mysql_real_escape_string(conn, escaped_status_bin, status_bin.c_str(), status_bin.length());
        mysql_real_escape_string(conn, escaped_mask_bin, mask_bin.c_str(), mask_bin.length());
        
        char check_query[256];
        snprintf(check_query, sizeof(check_query),
                "SELECT connector_ip FROM output_tcp_connector_status WHERE connector_ip = '%s'",
                escaped_ip);
        
        int exists = 0;
        
        if (mysql_query(conn, check_query) != 0) {
            dbg_printf("MySQL SELECT failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return;
        }
        
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            exists = (mysql_num_rows(result) > 0);
            mysql_free_result(result);
        } else {
            // mysql_store_result returns NULL on error OR when the query has no result set.
            // Distinguish with mysql_field_count.
            if (mysql_field_count(conn) == 0) {
                // no result set at all — shouldn't happen for SELECT
                dbg_printf("No result set from SELECT\n");
            } else {
                dbg_printf("mysql_store_result failed: %s\n", mysql_error(conn));
            }
            mysql_close(conn);
            return;
        }
        
        char query[2048];
        
        if (exists) {
            snprintf(query, sizeof(query),
                "UPDATE output_tcp_connector_status SET "
                "connector_port = %d, role = '%s', connection_type = '%s', "
                "status = '%s', last_seen = '%s', "
                "last_status_bin = '%s', last_mapping_mask_bin = '%s' "
                "WHERE connector_ip = '%s'",
                connector_port, escaped_role, escaped_type,
                escaped_status, escaped_time, escaped_status_bin, escaped_mask_bin,
                escaped_ip);
        } else {
            snprintf(query, sizeof(query),
                "INSERT INTO output_tcp_connector_status "
                "(connector_ip, connector_port, role, connection_type, status, "
                " first_seen, last_seen, last_status_bin, last_mapping_mask_bin) "
                "VALUES ('%s', %d, '%s', '%s', '%s', '%s', '%s', '%s', '%s')",
                escaped_ip, connector_port, escaped_role, escaped_type,
                escaped_status, escaped_time, escaped_time,
                escaped_status_bin, escaped_mask_bin);
        }
        
        if (mysql_query(conn, query) != 0) {
            dbg_printf("MySQL write failed: %s\n", mysql_error(conn));
        }
        mysql_close(conn);
    }
}

/**
 * @brief Clean up old cache entries (call periodically)
 */
void cleanup_connector_cache(void)
{
    auto now = std::chrono::steady_clock::now();
    auto cache_timeout = std::chrono::seconds(300); // 5 minutes
    
    std::lock_guard<std::mutex> lock(cache_mutex);
    
    auto it = connector_cache.begin();
    while (it != connector_cache.end()) {
        auto time_since_update = std::chrono::duration_cast<std::chrono::seconds>(
            now - it->second.last_db_update);
        
        if (time_since_update.count() > 300) { // Remove if inactive for 5 minutes
            it = connector_cache.erase(it);
        } else {
            ++it;
        }
    }
}

/**
 * @brief Checks for stale/offline connectors and updates TCP bitmask accordingly
 * 
 * This function performs two main tasks:
 * 1. Identifies connectors that have not sent heartbeats within the timeout period
 *    and marks them as stale in the database.
 * 2. Updates the TCP bitmask in the connection_status table based on currently
 *    active connectors and their mapping configuration.
 * 
 * The function uses a connector_last_seen map to track the last heartbeat time
 * for each connector (identified by "IP:PORT"). Connectors not seen within
 * 2 seconds are considered stale and are removed from active tracking.
 * 
 * For bitmask updates, the function examines each GPIO output that is configured
 * for TCP/TLS protocol and determines whether its corresponding bit should be
 * set or cleared based on:
 * - Wildcard mapping (empty or "0.0.0.0"): Bit set if ANY connector is active
 * - Specific mapping: Bit set only if that specific IP:PORT connector is active
 * 
 * The function then updates tcp_bitmask and overall_bitmask (TCP | DDS | MQTT)
 * in the connection_status table.
 * 
 * @note This function should be called periodically (e.g., every 1-2 seconds)
 * @note Global mutex connector_mutex protects connector_last_seen and discovered_connectors
 * 
 * @global connector_mutex          Mutex protecting connector data structures
 * @global connector_last_seen      Map of connector_key -> last_heartbeat_time
 * @global discovered_connectors    Set of currently active connector keys
 * @global relaycfg                 Global relay configuration structure
 * 
 * @sideeffects May update connection_status table in database
 * @sideeffects Removes stale entries from discovered_connectors and connector_last_seen
 */
#if 0
#define OUTPUT_CH_MASK  0x0Fu   /* bits 3..0 = 4 output channels */ 
void check_stale_connectors(void)
{
    auto now = std::chrono::steady_clock::now();
    std::vector<std::string> stale_connectors;
    
     // ---- Scope 1: collect stale keys under the lock, then release ----
    {
        std::lock_guard<std::mutex> lock(connector_mutex);
        
        for (const auto& pair : connector_last_seen) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - pair.second).count();
            //dbg_printf("DEBUG: Connector %s - last seen: %ld ms ago\n", pair.first.c_str(), elapsed);
            
            if (elapsed > 2000) {  // 2 seconds timeout
                stale_connectors.push_back(pair.first);
            } 
        }
        
        // Remove them from the in-memory maps right here, under the same lock.
        // This way we don't need to re-lock later.
        for (const auto& stale_ip : stale_connectors) {
            discovered_connectors.erase(stale_ip);
            connector_last_seen.erase(stale_ip);
        }
    }
    
    // ---- Scope 2: DB work with no locks held ----
    for (const auto& stale_ip : stale_connectors) {
        // Key is IP only (no port tracked here)
        update_connector_status_in_db(stale_ip, 0, "", "", "stale", 0, 0);
    }
    
    
    if (pairo.mode != 0 ) 
        return;        
    // Read current tcp_bitmask from database (if not cached or periodically refresh)
    static uint32_t current_tcp_bitmask = 0;
    static time_t last_cache_refresh = 0;
    time_t now_sec = time(NULL);
    
    // Refresh cache if current_tcp_bitmask is 0
    if (current_tcp_bitmask == 0) {
        MYSQL mysql;
        mysql_init(&mysql);
        
        //dbg_printf("DEBUG: Attempting MySQL connection to localhost/root@smart_db:3306\n");
        if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            const char* select_query = "SELECT tcp_bitmask FROM connection_status WHERE id = 1";
            //dbg_printf("DEBUG: Executing query: %s\n", select_query);
            
            if (mysql_query(&mysql, select_query) == 0) {
                
                MYSQL_RES* result = mysql_store_result(&mysql);
                if (result) {
                    
                    MYSQL_ROW row = mysql_fetch_row(result);
                    if (row && row[0]) {
                        uint32_t old_value = current_tcp_bitmask;
                        current_tcp_bitmask = (uint32_t)atoi(row[0]) & OUTPUT_CH_MASK;
                        last_cache_refresh = now_sec;
                    } 
                    mysql_free_result(result);
                } 
            } 
            mysql_close(&mysql);
        } else {
            mysql_close(&mysql);
        }
    } 

    uint32_t bits_to_set = 0;
    uint32_t bits_to_clear = 0;
    
    // Determine which output bits need to be set or cleared based on connector status
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        // Only consider relays mapped via TCP/TLS
        if (!(relaycfg.control[i] == METHOD_MAPPING && relaycfg.mapping_protocol[i] == METHOD_MAPPING_TCP)) {
            continue;
        }
        
        // Check if this output is mapped to a specific connector
        std::string mapping_device = relaycfg.mapping_device[i];
        
        // Determine if this is a wildcard mapping (empty string OR "0.0.0.0")
        bool is_wildcard = (mapping_device.empty() || mapping_device == "0.0.0.0");
        
        if (is_wildcard) {
            
            if (!discovered_connectors.empty()) {
                if (!(current_tcp_bitmask & (1 << i))) {
                    bits_to_set |= (1 << i);
                }
            } else {
                if (current_tcp_bitmask & (1 << i)) {
                    bits_to_clear |= (1 << i);
                } 
            }
        } else {
           
            bool is_connector_active = false;
            
            // Check if the specific connector key exists in connector_last_seen
            if (connector_last_seen.find(mapping_device) != connector_last_seen.end()) {
                is_connector_active = true;
            } 
            
            if (is_connector_active) {
                if (!(current_tcp_bitmask & (1 << i))) {
                    bits_to_set |= (1 << i);
                } 
            } else {
                if (current_tcp_bitmask & (1 << i)) {
                    bits_to_clear |= (1 << i);
                } 
            }
        }
    }
    
    // Update the tcp_bitmask if there are changes
    if ((bits_to_set != 0) || (bits_to_clear != 0)) {
        // Calculate new tcp_bitmask
        uint32_t new_tcp_bitmask = current_tcp_bitmask;
        uint32_t old_tcp_bitmask = current_tcp_bitmask;
        
        // Mask the changes to the low 4 bits only
        uint32_t set_low4   = bits_to_set   & OUTPUT_CH_MASK;
        uint32_t clear_low4 = bits_to_clear & OUTPUT_CH_MASK;
        
        new_tcp_bitmask &= ~clear_low4;   // Clear only low 4 bits
        new_tcp_bitmask |=  set_low4;     // Set only low 4 bits
        
        MYSQL mysql;
        mysql_init(&mysql);
        
        //dbg_printf("DEBUG: Attempting MySQL connection for update...\n");
        if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            
            // Get current DDS and MQTT bitmasks
            uint32_t dds_bitmask = 0;
            uint32_t mqtt_bitmask = 0;
            uint32_t opcua_bitmask = 0;
            const char* read_query = "SELECT dds_bitmask, mqtt_bitmask, opcua_bitmask FROM connection_status WHERE id = 1";
            
            if (mysql_query(&mysql, read_query) == 0) {
                //dbg_printf("DEBUG: Read query executed successfully\n");
                
                MYSQL_RES* result = mysql_store_result(&mysql);
                if (result) {
                    //dbg_printf("DEBUG: Result stored for DDS/MQTT read\n");
                    
                    MYSQL_ROW row = mysql_fetch_row(result);
                    if (row) {
                        if (row[0]) {
                            dds_bitmask = (uint32_t)atoi(row[0]);
                        }
                        if (row[1]) {
                            mqtt_bitmask = (uint32_t)atoi(row[1]);
                        }
                        if (row[2]) {
                            opcua_bitmask = (uint32_t)atoi(row[2]);
                        }
                    } 
                    mysql_free_result(result);
                } 
            } 
            // Calculate overall_bitmask as OR of all three
            uint32_t overall_bitmask = new_tcp_bitmask | dds_bitmask | mqtt_bitmask | opcua_bitmask;
            
            // Update the database
            char update_query[512];
            snprintf(update_query, sizeof(update_query), 
                     "UPDATE connection_status SET tcp_bitmask = %u, overall_bitmask = %u WHERE id = 1", 
                     new_tcp_bitmask, overall_bitmask);
            
            if (mysql_query(&mysql, update_query) == 0) {
                current_tcp_bitmask = new_tcp_bitmask;
            } 
            mysql_close(&mysql);
        } else {
            mysql_close(&mysql);
        }
    } 
}
#endif

/**
 * @brief Detect stale connectors, then refresh the low nibble of
 *        @c connection_status.tcp_bitmask to reflect which TCP-mapped
 *        outputs are currently active.
 *
 * Runs two independent tasks on each invocation. Call periodically
 * (every 1 s is typical).
 *
 * **Task 1 — Stale connector detection & cleanup**
 *   - Iterates @c connector_last_seen and flags any connector whose last
 *     heartbeat is older than @c STALE_TIMEOUT_MS (currently 2000 ms).
 *   - Stale IPs are erased from both @c discovered_connectors and
 *     @c connector_last_seen under @c connector_mutex, in a single
 *     critical section.
 *   - Each stale IP is then written to the database as @c "stale" via
 *     @c update_connector_status_in_db(), with the mutex released.
 *
 * **Task 2 — TCP output low nibble (bits 3..0 of @c tcp_bitmask)**
 *   - For each GPIO output channel @c i mapped via TCP/TLS
 *     (@c control[i] == METHOD_MAPPING &&
 *      @c mapping_protocol[i] == METHOD_MAPPING_TCP), decide whether the
 *     channel should be reported active:
 *       - Wildcard mapping (empty string or @c "0.0.0.0"):
 *         active iff any connector is present.
 *       - Specific-IP mapping:
 *         active iff that IP is present in @c connector_last_seen.
 *   - Channel @c i sets bit @c i (0..3) of the mask.
 *   - The desired low nibble is published to @c connection_status using a
 *     read-modify-write:
 *         @c "UPDATE ... SET tcp_bitmask = (tcp_bitmask & 0xF0) | <new>"
 *     so bits 7..4 are preserved and bits 3..0 are fully replaced
 *     (set *and* cleared).
 *   - The UPDATE is skipped when the computed value already matches the
 *     DB.
 *
 * @note Task 2 is skipped entirely when @c pairo.mode != 0; in that mode
 *       the low nibble is owned by the legacy pairing path. Task 1 always
 *       runs, regardless of pairing mode.
 *
 * @warning The 2000 ms heartbeat timeout is aggressive. Increase
 *          @c STALE_TIMEOUT_MS if connectors are expected to be slow or if
 *          heartbeat jitter is observed on loaded networks.
 *
 * @sideeffect Erases stale entries from @c discovered_connectors and
 *             @c connector_last_seen.
 * @sideeffect Writes @c "stale" status for expired connectors via
 *             @c update_connector_status_in_db().
 * @sideeffect Updates @c connection_status.tcp_bitmask bits 3..0 only.
 *
 * @threadsafety Acquires @c connector_mutex in two short critical
 *               sections: (1) stale detection + eviction, and (2) the
 *               Task 2 mapping loop. All DB work runs with the mutex
 *               released. At the 1 Hz call cadence the Task 2 section
 *               holds the mutex for only a few microseconds, so the
 *               heartbeat path never meaningfully contends.
 *
 * @see update_connector_status_in_db
 */
#if 0 
void check_stale_connectors(void)
{
    static constexpr int64_t  STALE_TIMEOUT_MS = 2000;
    static constexpr uint32_t OUTPUT_CH_MASK   = 0x0Fu;  // bits 3..0 (4 outputs)

    /* ===================== Task 1: stale cleanup ===================== */

    const auto now = std::chrono::steady_clock::now();
    std::vector<std::string> stale_connectors;

    {
        std::lock_guard<std::mutex> lock(connector_mutex);

        for (const auto& [ip, last_seen] : connector_last_seen) {
            const auto elapsed_ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - last_seen).count();
            if (elapsed_ms > STALE_TIMEOUT_MS) {
                stale_connectors.push_back(ip);
            }
        }

        for (const auto& ip : stale_connectors) {
            discovered_connectors.erase(ip);
            connector_last_seen.erase(ip);
        }
    }

    for (const auto& ip : stale_connectors) {
        update_connector_status_in_db(ip, /*port=*/0, /*proto=*/"",
                                      /*extra=*/"", /*status=*/"stale",
                                      /*a=*/0, /*b=*/0);
    }

    /* Legacy pairing mode owns the low nibble. */
    if (pairo.mode != 0) {
        return;
    }

    /* ===================== Task 2: TCP output nibble ================= */

    /* Build the desired low nibble. The mapping loop holds the mutex for
     * its whole duration (a few microseconds at this cadence) so it can
     * read discovered_connectors / connector_last_seen directly, without
     * copying them into a snapshot. */
    uint32_t bits_to_set = 0;

    {
        std::lock_guard<std::mutex> lock(connector_mutex);

        const bool any_connector_active = !discovered_connectors.empty();

        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; ++i) {
            if (!(relaycfg.control[i] == METHOD_MAPPING &&
                  relaycfg.mapping_protocol[i] == METHOD_MAPPING_TCP)) {
                continue;
            }

            const std::string& mapping_device = relaycfg.mapping_device[i];
            const bool is_wildcard =
                mapping_device.empty() || mapping_device == "0.0.0.0";

            const bool active = is_wildcard
                ? any_connector_active
                : (connector_last_seen.find(mapping_device) !=
                   connector_last_seen.end());

            if (active && i < 32) {
                bits_to_set |= (1u << i);
            }
        }
    }

    /* Desired low nibble: channel i -> bit i (0..3). Bits 7..4 untouched. */
    const uint32_t new_output_bits = bits_to_set & OUTPUT_CH_MASK;

    /* ---------- DB connection ---------- */
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                            "smart_db", 3306, nullptr, 0)) {
        dbg_printf("❌ MySQL connect failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    /* The connection_status singleton row (id = 1) always exists with a
     * non-NULL tcp_bitmask, so a failed SELECT is treated as a transient
     * error and the current value falls back to 0. */
    // uint32_t current_tcp_bitmask = 0;
    // 
    // if (mysql_query(&mysql,
    //         "SELECT tcp_bitmask FROM connection_status WHERE id = 1") == 0) {
    //     MYSQL_RES* res = mysql_store_result(&mysql);
    //     if (res) {
    //         MYSQL_ROW row = mysql_fetch_row(res);
    //         if (row && row[0]) {
    //             current_tcp_bitmask =
    //                 static_cast<uint32_t>(std::strtoul(row[0], nullptr, 10));
    //         }
    //         mysql_free_result(res);
    //     }
    // } else {
    //     dbg_printf("❌ tcp_bitmask read failed: %s\n", mysql_error(&mysql));
    // }

    /* Read-modify-write: replace low nibble, preserve high nibble. */
    // const uint32_t new_tcp_bitmask =
    //     (current_tcp_bitmask & ~OUTPUT_CH_MASK) | new_output_bits;
    // 
    // if (new_tcp_bitmask == current_tcp_bitmask) {
    //     mysql_close(&mysql);
    //     return;   // truly nothing changed
    // }

    char update_query[256];
    std::snprintf(update_query, sizeof(update_query),
                  "UPDATE connection_status "
                  "SET tcp_bitmask = (tcp_bitmask & 0xF0) | %u "
                  "WHERE id = 1",
                  new_output_bits);

    if (mysql_query(&mysql, update_query) != 0) {
        dbg_printf("❌ tcp_bitmask update failed: %s\n", mysql_error(&mysql));
    } else {
        dbg_printf("⏱️ [conn_status] tcp_bitmask low nibble = 0x%02X "
                   "(was 0x%02X)\n",
                   new_output_bits, current_tcp_bitmask & OUTPUT_CH_MASK);
    }

    mysql_close(&mysql);
}
#endif

void check_stale_connectors(void)
{
    static constexpr int64_t  STALE_TIMEOUT_MS = 2000;
    static constexpr uint32_t OUTPUT_CH_MASK   = 0x0000000Fu;  // bits 3..0 (4 outputs)

    /* ===================== Task 1: stale cleanup ===================== */

    const auto now = std::chrono::steady_clock::now();
    std::vector<std::string> stale_connectors;

    {
        std::lock_guard<std::mutex> lock(connector_mutex);

        for (const auto& [ip, last_seen] : connector_last_seen) {
            const auto elapsed_ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - last_seen).count();
            if (elapsed_ms > STALE_TIMEOUT_MS) {
                stale_connectors.push_back(ip);
            }
        }

        for (const auto& ip : stale_connectors) {
            discovered_connectors.erase(ip);
            connector_last_seen.erase(ip);
        }
    }

    for (const auto& ip : stale_connectors) {
        update_connector_status_in_db(ip, /*port=*/0, /*proto=*/"",
                                      /*extra=*/"", /*status=*/"stale",
                                      /*a=*/0, /*b=*/0);
    }

    /* Legacy pairing mode owns the low nibble. */
    if (pairo.mode != 0) {
        return;
    }

    /* ===================== Task 2: compute desired low nibble ===================== */

    /* Build the desired low nibble directly. No need to fetch the DB value
     * first — the UPDATE below is a masked read-modify-write inside MySQL,
     * so the high bits are preserved without a SELECT. */
    uint32_t desired_low_nibble = 0;

    {
        std::lock_guard<std::mutex> lock(connector_mutex);

        const bool any_connector_active = !discovered_connectors.empty();

        for (int i = 0; i < GPIO_MAXNUM_OUTPUT && i < 4; ++i) {   // only bits 0..3
            if (!(relaycfg.control[i] == METHOD_MAPPING &&
                  relaycfg.mapping_protocol[i] == METHOD_MAPPING_TCP)) {
                continue;
            }

            const std::string& mapping_device = relaycfg.mapping_device[i];
            const bool is_wildcard =
                mapping_device.empty() || mapping_device == "0.0.0.0";

            const bool active = is_wildcard
                ? any_connector_active
                : (connector_last_seen.find(mapping_device) !=
                   connector_last_seen.end());

            if (active) {
                desired_low_nibble |= (1u << i);
            }
        }
    }

    desired_low_nibble &= OUTPUT_CH_MASK;   // safety mask

    /* ===================== Task 3: atomic masked update ===================== */

    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                            "smart_db", 3306, nullptr, 0)) {
        dbg_printf("❌ MySQL connect failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    /* Read-modify-write inside SQL:
     *   - keep bits 31..4 untouched
     *   - replace bits 3..0 with desired_low_nibble
     * The WHERE clause skips the write if the low nibble already matches,
     * which avoids redundant writes without a separate SELECT. */
    char update_query[256];
    std::snprintf(update_query, sizeof(update_query),
                  "UPDATE connection_status "
                  "SET tcp_bitmask = (tcp_bitmask & 0xFFFFFFF0) | %" PRIu32 " "
                  "WHERE id = 1 "
                  "  AND (tcp_bitmask & 0x0000000F) <> %" PRIu32,
                  desired_low_nibble, desired_low_nibble);

    if (mysql_query(&mysql, update_query) != 0) {
        dbg_printf("❌ tcp_bitmask update failed: %s\n", mysql_error(&mysql));
    } else if (mysql_affected_rows(&mysql) > 0) {
        dbg_printf("⏱️ [conn_status] tcp_bitmask low nibble -> 0x%02" PRIX32 "\n",
                   desired_low_nibble);
    }

    mysql_close(&mysql);
}


/**
 * @brief Monitor connection status and trigger alarms, LED updates, and output clearing
 *
 * This comprehensive function manages the entire connection alarm system including:
 * - Reading alarm configuration from system_alarm_config table
 * - Calculating expected vs actual connection bitmasks
 * - Updating system LED based on connection health
 * - Clearing output states for disconnected channels where retain=0
 * - Triggering audible/visual alarms when connections are missing
 * - Queueing email notifications for connection issues and restoration
 * - Logging all connection state changes to event_log
 *
 * The function implements cooldown logic to prevent alarm flooding and tracks
 * connection state changes to only trigger actions when transitions occur.
 *
 * @param none
 * 
 * @return void
 *
 * @pre Database connection must be available
 * @pre inputcfg.pair[] and relaycfg.control[] arrays must be initialized
 * @pre GPIO configurations must be set up for system LED and alarm outputs
 *
 * @post System LED reflects overall connection status
 * @post Alarm GPIO is set/cleared based on missing connections
 * @post Database logs and email notifications are generated as needed
 * @post Output states are cleared for disconnected non-retained channels
 *
 * @note This function is called periodically (typically every 500ms) to monitor
 *       connection status and should not block for extended periods.
 */
#if 0 
// void handle_connection_alarm(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[500];
    char body[300];
    char subject[100];
    
    unsigned char email_notification_on = 0;
    unsigned char alarm_enabled = 0;
    unsigned char monitor_tcp = 1;
    unsigned char monitor_mqtt = 1;
    unsigned char monitor_dds = 1;
    unsigned char monitor_opcua = 1;
    // int alarm_cooldown_minutes = 5;
    
    static time_t last_alarm_time = 0;
    static unsigned char alarm_active = 0;
    static unsigned char previous_all_connected = 0;
    static uint32_t previous_overall_bitmask = 0xFF;
    static uint32_t last_reported_missing_bits = 0;  // Track last reported missing bits
    
    uint32_t overall_bitmask = 0;
    uint32_t expected_bitmask = 0;
    uint32_t missing_bits = 0;
    unsigned char all_connected = 0;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }
    
    // Step 1: Read system_alarm_config
    if (mysql_query(&mysql, "SELECT enable_alarm, "
                            "monitor_tcp, "
                            "monitor_mqtt, "
                            "monitor_dds, "
                            "monitor_opcua, "
                            "email_notifications "
                            "FROM system_alarm_config "
                            "WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            alarm_enabled = row[0] ? (unsigned char)atoi(row[0]) : 0;
            monitor_tcp   = row[1] ? (unsigned char)atoi(row[1]) : 1;
            monitor_mqtt  = row[2] ? (unsigned char)atoi(row[2]) : 1;
            monitor_dds   = row[3] ? (unsigned char)atoi(row[3]) : 1;
            monitor_opcua = row[4] ? (unsigned char)atoi(row[4]) : 1;
            email_notification_on = row[5] ? (unsigned char)atoi(row[5]) : 0;
            //alarm_cooldown_minutes = row[5] ? atoi(row[5]) : 5;
        }
        mysql_free_result(res);
    }
    
    if (!alarm_enabled) 
    {
        // ============================================================
        // UPDATE system_alarm_status TABLE - ALARM CLEARED
        // ============================================================
        snprintf(s, sizeof(s), 
                 "UPDATE system_alarm_status SET "
                 "alarm_active = 0, "
                 "last_clear_time = NOW() "
                 "WHERE id = 1;");
        mysql_query(&mysql, s);
        // last_reported_missing_bits = 0;
    }
    
    // Step 2: Get current overall_bitmask from connection_status
    if (mysql_query(&mysql, "SELECT overall_bitmask FROM connection_status WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            overall_bitmask = row[0] ? (uint32_t)strtoul(row[0], NULL, 10) : 0;
        }
        mysql_free_result(res);
    }
    
    // Step 3: Build expected_bitmask using existing in-memory arrays (NO DB QUERY)
    // Check relaycfg.control[] array for control=7 (paired outputs that need connection)
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        if (relaycfg.control[i] == METHOD_MAPPING)  // control=7 means paired output needs connection
        {
            expected_bitmask |= (1UL << i);   // Output channels use bits 0-7
            // dbg_printf("Expected OUTPUT channel %d (bit %d) to be connected\n", i, i);
        }
    }
    
    // Step 4: Calculate missing bits and determine if all connections are established
    missing_bits = expected_bitmask & ~overall_bitmask;
    
    int missing_bits_changed = (missing_bits != last_reported_missing_bits); 
    all_connected = (missing_bits == 0 && expected_bitmask != 0);
    
    // Step 5: Update system LED based on connection status
    gpio_set_level(gpio_sysled_s[0], all_connected);
    
    // Step 6: Handle output state clearing when disconnected
    if (missing_bits_changed) 
    {
        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
        {
            // Check if this output channel is currently missing (disconnected)
            if (missing_bits & (1UL << i))
            {
                // Check if this output was previously connected
                //if (previous_overall_bitmask & (1UL << i))
                {
                    // This output just got disconnected
                    //dbg_printf("Output channel %d disconnected\n", i + 1);
                    
                    // Check relaycfg.retain array for this output
                    if (relaycfg.retain[i] == 0)
                    {
                        // Clear the output state
                        char update_query[300];
                        snprintf(update_query, sizeof(update_query),
                                 "UPDATE output SET status = 0 WHERE id = %d;", i);
                        
                        if (mysql_query(&mysql, update_query) == 0)
                        {
                           // dbg_printf("Output channel %d: retain=0 - State cleared\n", i + 1);
                            // Update GPIOs
                            gpio_set_level(gpio_led_s[i], 0);
                            gpio_set_level(gpio_out_s[i], 0);
                            
                            // Log the action
                            snprintf(s, sizeof(s), 
                                     "INSERT INTO `event_log`(`log_text`) VALUES('Output %d disconnected (retain=0) - State cleared');",
                                     i + 1);
                            mysql_query(&mysql, s);
                            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                        }
                    }
                    else
                    {
                        //dbg_printf("Output channel %d: retain=1 - State preserved\n", i + 1);
                        
                        // Log retain=1 case
                        snprintf(s, sizeof(s), 
                                 "INSERT INTO `event_log`(`log_text`) VALUES('Output %d disconnected (retain=1) - State preserved');",
                                 i + 1);
                        mysql_query(&mysql, s);
                        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                    }
                }
            }
        }
    }
    
    // Step 7: Check if connection status changed (for logging and alarm trigger)
    if (previous_all_connected != all_connected)
    {
        previous_all_connected = all_connected;
        
        if (all_connected)
        {
            //dbg_printf("All connections established! System Link LED ON\n");
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections established, and System Link LED ON');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
        }
    }
    
    // Step 8: Handle alarm based on missing bits
    int has_connection_issue = (missing_bits != 0);
    
    if (has_connection_issue)
    {
        if (alarm_enabled)
        {
            // Check if missing_bits changed since last report
            //int missing_bits_changed = (missing_bits != last_reported_missing_bits);
            
            //if (alarm_active == 0 && time_since_last_alarm >= alarm_cooldown_minutes)
            if (missing_bits_changed) 
            {                
                // last_reported_missing_bits = missing_bits;  // Store current missing bits
                if (alarm_active == 0)
                {
                    gpio_set_level(gpio_alarm_s[0], 1);
                    alarm_active = 1;
                    
                    //dbg_printf("Output connection issue detected - Alarm triggered\n");
                    
                    snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Output connection issue detected: Missing connections');");
                    mysql_query(&mysql, s);
                    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                }
                    
                // ============================================================
                // UPDATE system_alarm_status TABLE - ALARM ACTIVE
                // ============================================================
                // Build comma-separated list of channels that are in alarm state
                char triggered_channels[256] = {0};
                char temp[64];
                
                // Iterate through each bit in missing_bits to find which channels are alarming
                for (int channel_id = 0; channel_id < GPIO_MAXNUM_OUTPUT; channel_id++)
                {
                    if (missing_bits & (1 << channel_id))  // Check if this channel's bit is set
                    {
                        if (strlen(triggered_channels) > 0) strcat(triggered_channels, ",");
                        snprintf(temp, sizeof(temp), "CH%d", channel_id + 1);
                        strcat(triggered_channels, temp);
                    }
                }
                
                if (strlen(triggered_channels) == 0)
                {
                    strcpy(triggered_channels, "None");
                }
                
                snprintf(s, sizeof(s), 
                         "UPDATE system_alarm_status SET "
                         "alarm_active = 1, "
                         "triggered_protocols = '%s', "
                         "last_trigger_time = NOW() "
                         "WHERE id = 1;",
                         triggered_channels);
                mysql_query(&mysql, s);
                // If no row exists, insert it
                if (mysql_affected_rows(&mysql) == 0)
                {
                    snprintf(s, sizeof(s), 
                             "INSERT INTO system_alarm_status (id, alarm_active, triggered_protocols, last_trigger_time) "
                             "VALUES (1, 1, '%s', NOW());",
                             triggered_channels);
                    mysql_query(&mysql, s);
                }
                
                if (email_notification_on)
                {
                    // Build missing output details
                    char missing_details[1024] = {0};
                    char temp[64];
                    
                    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
                    {
                        if (missing_bits_changed & (1UL << i))
                        {
                            if (strlen(missing_details) == 0)
                            {
                                snprintf(missing_details, sizeof(missing_details), "CH");
                            }
                            else
                            {
                                strncat(missing_details, ", ", sizeof(missing_details) - strlen(missing_details) - 1);
                            }
                            snprintf(temp, sizeof(temp), "%d", i + 1);
                            strncat(missing_details, temp, sizeof(missing_details) - strlen(missing_details) - 1);
                        }
                    }
                    
                    if (strlen(missing_details) == 0)
                    {
                        snprintf(missing_details, sizeof(missing_details), "Unknown outputs");
                    }
                    
                    snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                    mysql_query(&mysql, s);
                    MYSQL_RES *result = mysql_store_result(&mysql);
                    if (result)
                    {
                        row = mysql_fetch_row(result);
                        int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                        mysql_free_result(result);
                        
                        if (row_count >= 30) {
                            snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                            mysql_query(&mysql, s);
                        }
                        
                        snprintf(subject, sizeof(subject), "Output Connection Issue Detected");
                        snprintf(body, sizeof(body), 
                                 "Output connection issues detected on the following channels:\n\n%s\n"
                                 "Please check the network connection for these channels.\n\n"
                                 "RLH Industries Smart Relay Device",
                                 missing_details);
                         
                        snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                        mysql_query(&mysql, s);
                        //dbg_printf("Email notification queued for output connection issue\n");
                    }
                }
            }
        }
    }
    else
    {
        if (alarm_active)
        {
            // gpio_set_level(gpio_alarm_s[0], 0);
            // alarm_active = 0;
            //last_alarm_time = 0;
            //dbg_printf("All output connections restored - Alarm cleared\n");
            
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All output connections restored - Alarm cleared');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            
            // ============================================================
            // UPDATE system_alarm_status TABLE - ALARM CLEARED
            // ============================================================
            snprintf(s, sizeof(s), 
                     "UPDATE system_alarm_status SET "
                     "alarm_active = 0, "
                     "last_clear_time = NOW() "
                     "WHERE id = 1;");
            mysql_query(&mysql, s);
            // ============================================================
            
            if (email_notification_on)
            {
                snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                if (result)
                {
                    row = mysql_fetch_row(result);
                    int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                    mysql_free_result(result);
                    
                    if (row_count >= 30) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                        mysql_query(&mysql, s);
                    }
                    
                    snprintf(subject, sizeof(subject), "All Output Connections Restored");
                    snprintf(body, sizeof(body), 
                             "All output connections have been restored.\n\nRLH Industries Smart Relay Device");
                    snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                    mysql_query(&mysql, s);
                    //dbg_printf("Email notification queued for connection restoration\n");
                }
            }
        }
        gpio_set_level(gpio_alarm_s[0], 0);
        alarm_active = 0;
    }
    
    last_reported_missing_bits = missing_bits;  // Store current missing bits
    // Store current bitmask for next iteration
    previous_overall_bitmask = overall_bitmask;
    
    // Clean up
    mysql_next_result(&mysql);
    mysql_close(&mysql);
    
    //dbg_printf("Connection status: expected=0x%08X, overall=0x%08X, missing=0x%08X, all_connected=%d\n",
    //           expected_bitmask, overall_bitmask, missing_bits, all_connected);
}
#endif


//****************************************************************************
//  Function:
//      int    gpio_set_level
// 
//  Summary:    set the gpio level         
//  Input:          number        --  gpio number integer value. eg.gpio3_7 = 3*32+7
//                  level         --  set gpio level. 1: high; 0: low. 
//  Output:          
//  Return:         int           --  return the result
//  Others:         NONE
// *************************************************************************
int  gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  fd;
    char value_path[MAX_OUTPUT] = { '\0' };
    char value;
    char value_verify;
    //dbg_printf("gpio_set_level\n");
    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }
    if(level == 1){
        value = '1';
    }
    else if(level == 0){
        value = '0';
    }

    write(fd, &value, 1);
    if (ret < 0) {
        dbg_perror("write gpio level");
        return -1;
    }

    close(fd);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    if (read(fd, &value_verify, 1) < 1) {
        dbg_perror("read value back");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

//******************************************************************************
//  Function:       gpio_get_level
//  Description:    get the gpio level
//  Input:          number --  gpio number integer value. eg. gpio3_7 = 3*32+7
//                  level  --  1: high; 0: low. 
//  Output:          
//  Return:         int    --  return the result
//  Others:         NONE
//*******************************************************************************
#if 0
// nt gpio_get_level(const char *port, char *level)
{
    int  ret = 0;
    int  fd;
    char value_path[MAX_OUTPUT] = { '\0' };
    //dbg_printf("gpio_get_level\n");
    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    ret = read(fd, level, 1);
    if ( ret < 1) {
        dbg_perror("read value back");
        close(fd);
        return -1;
    }
    close(fd);
    return ret;
}
#endif

//******************************************************************************
//  Function:       void get_output_status(void)
//  Description:    Get output status by reading the GPIOs
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//******************************************************************************
#if 0
// unsigned char get_output_status(void)
{
    int  i;
    int  ret;
    unsigned char currentvalue = 0;
    
    // read back level '0': low; '1': high
    char clevel = 0;
  
    currentvalue = 0;
    for (i=0; i<8; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_out_s[i], &clevel);
        if (ret < 0) {
            continue;
        }
        if(clevel == '1')  // physical ON
        {
            set_bit(&currentvalue, i);
        }
        else if (clevel == '0') //physical OFF
        {
            clear_bit(&currentvalue, i);
        }
    }
    return currentvalue;
}
#endif

//******************************************************************************
//  Function:       void email_notification(void )
//  Description:    Store email notifications to the database.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
#if 0
//void email_notification(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[800];
    char body[600];
    char subject[100];
    char name[100];
    char relaystatus[4];
    
    static unsigned char pre_output_status =0xff;
    unsigned char cur_output_status = 0x00;
    unsigned char email_notification_on = 0;
    unsigned char diff_bit;
    
    
    
    static struct timespec checktime = {0};
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);  // Get the current time

    long diff_ms = (now.tv_sec - checktime.tv_sec) * 1000 + 
                   (now.tv_nsec - checktime.tv_nsec) / 1000000;

    if (diff_ms < 200)  // Check if less than 100 milliseconds
        return;
    checktime = now;  // Update the last check time
    
    cur_output_status = get_output_status();
    
    if ((cur_output_status ^ pre_output_status) == 0)
        return;
    
    diff_bit = cur_output_status ^ pre_output_status;
    pre_output_status = cur_output_status;
    
    //dbg_printf("Status Changed! cur_output_status = %d\n", cur_output_status);
    
    mysql_init(&mysql);  
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
      
    if (mysql_query(&mysql, "select email from email_cnf;") == 0)  
    {
        res = mysql_store_result(&mysql);
        if (res != NULL) 
        {
            row = mysql_fetch_row(res);
            if (row[0] != NULL) 
                email_notification_on = atoi(row[0]);
            else 
                email_notification_on = 0;
        }
        mysql_free_result(res);
    }
    
    if (!email_notification_on) {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) 
    {
        if (is_set(diff_bit, i)) 
        {
            if (is_set(cur_output_status, i)) 
                strcpy(relaystatus, "Off");
            else 
                strcpy(relaystatus, "On");
            
            // Use .c_str() to convert std::string to const char*
            if (!relaycfg.name[i].empty()) 
                strcpy(name, relaycfg.name[i].c_str());
            else 
                snprintf(name, sizeof(name), "Relay_%d", i+1);
            
            if (relaycfg.email[i]) 
            {
                // Step 1: Check the number of rows
                snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                if (result) {
                    row = mysql_fetch_row(result);
                    int row_count = row ? atoi(row[0]) : 0;
                    mysql_free_result(result);
                    
                    // Step 2: If more than 30 rows, delete the oldest ones
                    if (row_count >= 30) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                        mysql_query(&mysql, s);
                    }
                }
                
                // Step 3: Insert the new row
                // Use .c_str() for note as well
                snprintf(body, sizeof(body), "%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Relay Device", 
                         name, relaystatus, relaycfg.note[i].c_str());	
                snprintf(subject, sizeof(subject), "%s status was changed", name);
                snprintf(s, sizeof(s), "INSERT INTO `email_content`(`email_subject`,`body`) VALUES ('%s','%s');", subject, body);
                mysql_query(&mysql, s); 
            }
        }
    }
    
    mysql_close(&mysql);
}
#endif

//****************************************************************************
//  Function:
//      void execute_shell_cmd(const char *cmd) 
// 
//  Summary:    Execute a shell command    
//             
//  Description:        
//        Returns after the command has been completed.
//  PreCondition: None
//     
//  parameters: The shell command.
//      
//  Remarks:
//     None.
// *************************************************************************
void execute_shell_cmd(const char *cmd)   
{   
    char ps[1024] = {0};   
    FILE *ptr;   
    strcpy(ps, cmd);   
    if((ptr=popen(ps, "r"))!=NULL)   
    {   
        pclose(ptr);   
        ptr = NULL;   
    }   
}


//****************************************************************************
//  Function:
//       void initapp(void)
// 
//  Summary:
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// ************************************************************************* 
void init_app(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    int         i;

    get_pair_conf();
    get_relay_cfg();

    /* Clear relay names and notes */
    for (i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        relaycfg.name[i][0] = '\0';
        relaycfg.note[i][0] = '\0';
    }

    pairo.connection = 0;
    // gpio_set_level(gpio_alarm_s[0], 0);

    database_status_byte = 0;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }

    /* Query current output states */
    if (mysql_query(&mysql, "SELECT control FROM output LIMIT 4;") == 0)
    {
        res = mysql_store_result(&mysql);
        i = 0;

        while ((row = mysql_fetch_row(res)) && i < 4)
        {
            int control = (row[0] ? atoi(row[0]) : 0);

            if (control == 1)
            {
                set_bit(&database_status_byte, i);
            }
            i++;
        }

        mysql_free_result(res);
    }

    mysql_query(&mysql, "UPDATE pair_o SET connection = 0;");
    // mysql_query(&mysql, "UPDATE connection_status SET tcp_bitmask & 0xF0 WHERE id = 1;");
    mysql_close(&mysql);
    clear_all_connectors();
}


//****************************************************************************
//  Function:
//    void set_bit(unsigned char *a, int i)
//    void clear_bit(unsigned char *a, int i)
//    char is_set(const unsigned char a, int i)
//  Summary:    Bitwise operation.
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
void set_bit(unsigned char *a, int i)
{
    *a |= (1<<i);
}


void clear_bit(unsigned char *a, int i)
{   
    *a &= (~(1<<i));    
}

unsigned char is_set(const unsigned char a, int i)
{
    if (a & (1<<i)) 
        return 1;
    else 
        return 0;
}


//****************************************************************************
//  Function:
//     void pairing_input_status(void)
//
//  Summary:Pair to the input sensor and build connection between the input and the relay.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: None.
// *************************************************************************
void pairing_input_status(void)
{
    server_output_recv_status_by_tcp();
    server_output_recv_status_by_ssl();
    client_output_recv_status_by_tcp();
    client_output_recv_status_by_ssl();
}

static uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


//****************************************************************************
//  Function:
//     void server_output_recv_status_by_tcp(void)
//
//  Summary:receive message from input sensor by TCP / Encrypto TCP
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
void server_output_recv_status_by_tcp(void)
{
    static enum _tcpState {
        SM_SERVER_PREPARE = 0,
        SM_CHECK_UPDATED,
        SM_CREATE_SOCK,
        SM_BIND,
        SM_LISTEN,
        SM_ACCEPT,
        SM_OPERATION,
        SM_CLOSE_SOCK
    } tcpstate = SM_SERVER_PREPARE;
    
    static struct sockaddr_in server_addr, client_addr;//, parter_addr;
    static int client_len;
    
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    bool               allowed = false;
    
    int wlen = 0;
    int bytes_read = 0;
    int newsockfd = 0;
    int rc, on = 1;
    
    struct     timeval timeout;  
    char       rxbuff[100] = {0x30};
    static int fd = -1;
    static fd_set active_fd_set, read_fd_set, write_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    /* Connection validation check */
    if (!(pairo.pair==1 && pairo.type == SERVER && pairo.crypto == 0)) {
        if (fd != -1) {
            tcpstate = SM_CLOSE_SOCK;
            clear_all_connectors();
        }
        else { 
            return;
        }
    }
    
    if (pairo_changed) {
        pairo_changed = false;
        if (fd != -1)
        {
            close(fd);
            fd = -1;
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
           // dbg_printf("clear open_sockets at pairo_changed\n");
        }
        pairo.connection = 0;
        tcpstate = SM_SERVER_PREPARE;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        //dbg_printf("Didn't get message from peer on time\n");
        clear_all_connectors();
        tcpstate = SM_CLOSE_SOCK;
    }

    switch (tcpstate) {
        case SM_SERVER_PREPARE:
            if (fd == -1) {
                tcpstate = SM_CREATE_SOCK;
            } else {
                tcpstate = SM_ACCEPT;
            }
            break;

        case SM_CREATE_SOCK:
            if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
                dbg_perror("create tcp socket error");
                tcpstate = SM_SERVER_PREPARE;
                break;
            }
            
            setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
            
            memset(&server_addr, 0, sizeof(server_addr));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = INADDR_ANY;
            
            //memset(&parter_addr, 0, sizeof(parter_addr));
            //parter_addr.sin_port = htons(pairo.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            for (int i = 0; i < pairo.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairo.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairo.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairo.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        //dbg_printf("Invalid partner IP: %s\n", pairo.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            clear_all_connectors();
            checktime = time(NULL);
            tcpstate = SM_BIND;
            break;

        case SM_BIND:
            if (bind(fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            tcpstate = SM_LISTEN;
            break;

        case SM_LISTEN:
            if (listen(fd, FD_SETSIZE) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            open_sockets.clear();
            dbg_printf("clear open_sockets at SM_LISTEN\n");
            FD_ZERO(&active_fd_set);
            FD_SET(fd, &active_fd_set);
            tcpstate = SM_ACCEPT;
            break;

        case SM_ACCEPT:
        case SM_OPERATION:
            /* Prepare select() parameters */
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
            
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            rc = select(FD_SETSIZE+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            
            if (rc < 0) {
                if (errno == EINTR) {
                    break;  // Interrupted, try again
                }
                //dbg_perror("select error");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } else if (rc == 0) {
                // Timeout, check if connection is still alive
                if (now_ms - last_rx_activity_time > 20000) {
                    // No activity for 10s, assume connection is dead
                    dbg_printf("No activity for 10s, assume connection is dead\n");
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            
            /* Check for incoming connections */
            if (FD_ISSET(fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);

                if (newsockfd >= 0) {
                    // Check if client IP is in the allowed partner list
                    allowed = false;
                    if (partner_addrs[0].sin_addr.s_addr == 0 && pairo.server_ip_count == 1) {
                        allowed = true;    
                    } else {
                        for (int i = 0; i < pairo.server_ip_count; i++) {
                            if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                                allowed = true;
                                break;
                            }
                        }
                    }

                    if (allowed) {
                        FD_SET(newsockfd, &active_fd_set);
                        open_sockets.push_back(newsockfd);
                        last_rx_activity_time = now_ms;
                        pairo.connection = 1;
                        dbg_printf("Accepted connection from %s\n", inet_ntoa(client_addr.sin_addr));
                    } else {
                        dbg_printf("Rejected connection from %s (not in partner list)\n", inet_ntoa(client_addr.sin_addr));
                        close(newsockfd);
                        newsockfd = -1;
                    }
                }           
            }

            // Process all tracked sockets
            for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                int sockfd = *it;
            
                bool socket_closed = false;
            
                // Check for incoming data (indicates connection is alive)
                if (FD_ISSET(sockfd, &read_fd_set)) {
                    // First read the minimum expected bytes (18)
                    wlen = recv(sockfd, rxbuff, 18, 0);
                    if (wlen > 0) {
                        // Check if this is a 67-byte message
                        // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                        if (wlen == 18 && rxbuff[17] == 0x1c)
                        {
                            // Use MSG_DONTWAIT to check if more data is available without blocking
                            bytes_read = recv(sockfd, rxbuff + wlen, 49, MSG_DONTWAIT);
                            if (bytes_read > 0)
                            {
                                wlen += bytes_read;
                            }
                        }
                        
                        #ifdef DEBUG      	   
                        for (int i=0;i<wlen;i++)
                        {
                           dbg_printf("0x%02x ", rxbuff[i]);
                        }
                        dbg_printf("\n");
                        #endif	
                        
                        // Get client IP and port
                        struct sockaddr_in peer_addr;
                        socklen_t addr_len = sizeof(peer_addr);
                        std::string client_ip = "";
                        int client_port = 0;
                        
                        if (getpeername(sockfd, (struct sockaddr*)&peer_addr, &addr_len) == 0) {
                            client_ip = inet_ntoa(peer_addr.sin_addr);
                            client_port = ntohs(peer_addr.sin_port);
                        }
                        
                        // Process the message with the actual length
                        if (process_income_message(rxbuff, wlen, client_ip, client_port, "Client", "TCP")) {
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;  // Update last activity time
                        }
                        tcpstate = SM_CHECK_UPDATED;
                    } else if (wlen == 0) {
                        // Connection closed by peer
                        dbg_printf("Socket %d closed by peer\n", sockfd);
                        close(sockfd);
                        FD_CLR(sockfd, &active_fd_set);
                        it = open_sockets.erase(it);
                        socket_closed = true;
                    } else {
                        // Error occurred
                        if (errno != EAGAIN && errno != EWOULDBLOCK) {
                            dbg_printf("Error on socket %d: %s\n", sockfd, strerror(errno));
                            close(sockfd);
                            FD_CLR(sockfd, &read_fd_set);
                            FD_CLR(sockfd, &write_fd_set);
                            FD_CLR(sockfd, &active_fd_set);
                            it = open_sockets.erase(it);
                            socket_closed = true;
                        }
                    }
                }
                
                if (!socket_closed) {
                    ++it;
                }
            }
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets, empty was true\n");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } 
            
            // Process all tracked sockets
            if (now_ms - last_tx_activity_time >= 150) {
                last_tx_activity_time = now_ms;
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                
                    bool socket_closed = false;
                    if (!socket_closed && FD_ISSET(sockfd, &write_fd_set)) {
                        wlen = send(sockfd, tbuffer, sizeof(tbuffer), MSG_NOSIGNAL);
                        if (wlen < 0) {
                            if (errno == EPIPE || errno == ECONNRESET) {
                                //dbg_printf("Connection lost on socket %d: %s\n", sockfd, strerror(errno));
                                close(sockfd);
                                FD_CLR(sockfd, &read_fd_set);
                                FD_CLR(sockfd, &write_fd_set);
                                FD_CLR(sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true;
                            }
                        } 
                    }
                
                    if (!socket_closed) {
                        ++it;
                    }
                }
            }
            tcpstate = SM_ACCEPT;
            break;

        case SM_CHECK_UPDATED:
            tcpstate = SM_ACCEPT;
            break;

        case SM_CLOSE_SOCK:
            /* Clean up all sockets */
            if (fd != -1) {
                close(fd);
                fd = -1;
            }
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            
            FD_ZERO(&active_fd_set);
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            pairo.connection = 0;
            //dbg_printf("Closed sockets, pairo.connection=%d\n",pairo.connection);
            tcpstate = SM_SERVER_PREPARE;
            break;

        default:
            break;
    }
}

//****************************************************************************
//  Function:
//     long get_ssl_socket(int fd )
//
//  Summary:  Get the SSL socket handler which was attached the accepted socket fd from the map<int,long>
//  Description:
//  PreCondition: None
//  parameters: 
//  return: SSL socket handle pointer 
//  Remarks: 
//*************************************************************************
long get_ssl_socket(int fd )
{
    std::map<int, long>::iterator it = mapSSLSocket.find(fd);
    if (it != mapSSLSocket.end() )
        return it->second;
    return 0;
}

//****************************************************************************
//  Function:
//     void erase_ssl_socket(int fd)
//
//  Summary:To erase th SSL socket handler point which was associated with fd from the map<>
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
void erase_ssl_socket(int fd)
{
    std::map<int, long>::iterator key = mapSSLSocket.find(fd);
    if(key != mapSSLSocket.end())
    {
        mapSSLSocket.erase(key);
    }
}


//****************************************************************************
//  Function:
//     void close_ssl_socket(void)
//
//  Summary:to close all SSL sockets which stored in the map<>
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
void close_ssl_socket(void)
{
    std::map<int, long>::iterator it;
    if (mapSSLSocket.empty())
        return;
    for(it = mapSSLSocket.begin(); it != mapSSLSocket.end();)
    {
        SSL_shutdown((SSL*)it->second);  
        SSL_free((SSL*)it->second);
        mapSSLSocket.erase(it++);
    }
}

//****************************************************************************
//  Function:
//     void recv_sensorstatus_by_ssl(void)
//
//  Summary:Receive message from input sensor by SSL
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void server_output_recv_status_by_ssl(void)
{
    static enum _sslState
    {
        SM_SSL_PREPARE = 0,
        SM_SSL_INIT,
        SM_SSL_CREATE_SOCK,
        SM_SSL_BIND,
        SM_SSL_LISTEN,
        SM_SSL_ACCEPT,
        SM_SSL_OPERATION,
        SM_SSL_CHECK_UPDATED,
        SM_SSL_CLOSE_SOCK
    } sslstate = SM_SSL_INIT;
    
    static struct sockaddr_in server_addr,client_addr;
    //static struct sockaddr_in parter_addr;
    static struct sockaddr_in newparter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    int newsockfd;
    int client_len;
    int k, i, max_sd;
    
    static time_t   checktime;
    static int      check_timeout = 0;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    int            rc, on;
    int            bytes_read = 0;
    int            maxfd = -1;
    
    struct timeval timeout;
    
    char           buffer[100] = {0x30};
    int            wlen;
    bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    SSL            *newsslfd;
    static SSL     *ssl;    
    static SSL_CTX *ctx;
    static int     fd = -1;
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    if (!(pairo.pair == 1 && pairo.type == SERVER && pairo.crypto == 1))
    {
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
            //dbg_printf("Free ctx\n");
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        if (fd != -1)  
        {
            close(fd);
            fd = -1;
            for (int sockfd : open_sockets) 
                close(sockfd);
            open_sockets.clear();
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
            clear_all_connectors();
        }
        return;
    } 
    
    if (pairo_changed)
    {
        pairo_changed = false; 
        clear_all_connectors();          
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
        }
        if (fd != -1)  
        {
            close(fd);
            fd = -1;
            for (int sockfd : open_sockets) 
                close(sockfd);
            open_sockets.clear();
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        pairo.connection = 0;
        sslstate = SM_SSL_PREPARE;
    } 

    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        sslstate = SM_SSL_CLOSE_SOCK;
        clear_all_connectors();
    }
  
  // dbg_printf("pairo.crypto = %d!\n", pairo.crypto);
    switch (sslstate)
    {
       case SM_SSL_PREPARE:
           if (fd != -1) 
               sslstate = SM_SSL_ACCEPT;
           else 
               sslstate = SM_SSL_INIT;
           break;
       
       case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            SSL_load_error_strings();
            OpenSSL_add_ssl_algorithms();
            ctx = SSL_CTX_new( TLS_server_method() );
            if (NULL == ctx) 
            {
                 //sslstate = SM_SSL_PREPARE;
                 break;
            }
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/output/certs/server.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/output/certs/server.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            SSL_CTX_set_mode(ctx, SSL_MODE_AUTO_RETRY);
            sslstate = SM_SSL_CREATE_SOCK;
            check_timeout = 0;
            clear_all_connectors();
            break;
          
       case SM_SSL_CREATE_SOCK: //create a normal socket
            //dbg_printf("SM_SSL_CREATE_SOCK\n");
            
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                printf("Socket creation failed: %s\n", strerror(errno));
                SSL_CTX_free(ctx);
                ctx = NULL;
                fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
            // dbg_printf("fd=%d, error:%d\n",fd, errno); 
            //Permits multiple AF_INET or AF_INET6 sockets to be bound to an identical socket address.
            on = 1;
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(fd);
                fd = -1;
                break;
            } 
            sslstate = SM_SSL_BIND;
            checktime = time(NULL);
            break;
          
       case SM_SSL_BIND:
            //dbg_printf("SM_SSL_BIND\n"); 
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            //parter_addr.sin_port = htons(pairo.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            for (int i = 0; i < pairo.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairo.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairo.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairo.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        // dbg_printf("Invalid partner IP: %s\n", pairo.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            rc = bind (fd, (struct sockaddr *) &server_addr, sizeof(struct sockaddr_in));
            if (rc < 0)   
            {
               if (time(NULL) - checktime > 5)
               {
                      close(fd);
                      fd = -1;
                      SSL_CTX_free(ctx);
                      ctx = NULL;
                      sslstate = SM_SSL_PREPARE;
                      // dbg_printf("SM_SSL_BIND failed, fd=%d, value:%d\n",fd, errno); 
               }
               break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            // dbg_printf("SM_SSL_BIND done\n"); 
            break;

       case SM_SSL_LISTEN: 
            //dbg_printf("SM_SSL_LISTEN\n"); 
            if (listen(fd, FD_SETSIZE) < -1)  // backlog=16
            {
                if (time(NULL) - checktime > 5) 
                {
                    close(fd);
                    fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                }
                break;
            }
            
            // fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            if (!mapSSLSocket.empty()) 
            {
               mapSSLSocket.clear();
            }
            open_sockets.clear();
            sslstate = SM_SSL_ACCEPT;
            break;
       case SM_SSL_ACCEPT:
       case SM_SSL_OPERATION:
            //dbg_printf("SM_SSL_OPERATION\n"); 

            FD_ZERO(&read_fd_set);
            maxfd = -1;
            // Listening socket
            FD_SET(fd, &read_fd_set);
            maxfd = fd;
            // Existing client sockets
            for (auto sockfd : open_sockets)
            {
                FD_SET(sockfd, &read_fd_set);
            
                if (sockfd > maxfd)
                    maxfd = sockfd;
            }  
                        
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 500000;
            FD_SET(fd, &active_fd_set);
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set; 
            rc = select (maxfd + 1,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                // dbg_perror ("select");
                close(fd);
                fd = -1;
                SSL_CTX_free(ctx);
                ctx = NULL;
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                sslstate = SM_SSL_CHECK_UPDATED;
                dbg_printf("RUNNING here step 1\n");
                break;
            }
            else if (rc == 0 ) //timeout
            {
                usleep(20000); // Sleep 10ms on timeout to prevent spinning
                dbg_printf("Timeout, pairo.connection = %d \n", pairo.connection);
                sslstate = SM_SSL_CHECK_UPDATED;
                // break;
            }
            
            if (FD_ISSET (fd, &read_fd_set)) 
            {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                if (newsockfd < 0)
                {
                    close(newsockfd);
                    newsockfd = -1;
                    sslstate = SM_SSL_CLOSE_SOCK;
                    break;
                }
                
                // Check if client IP is in the allowed partner list
                allowed = false;
                if (partner_addrs[0].sin_addr.s_addr == 0 && pairo.server_ip_count == 1) {
                    allowed = true;    
                } else {
                    for (i = 0; i < pairo.server_ip_count; i++) {
                        if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                            allowed = true;
                            break;
                        }
                    }
                }
                
                if (allowed) {
                    newsslfd = SSL_new (ctx);
                    SSL_set_fd (newsslfd, newsockfd);
                    
                    k = SSL_accept (newsslfd);
                    if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                    {
                        //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        FD_SET (newsockfd, &active_fd_set);
                        pairo.connection = 1;
                        last_rx_activity_time = now_ms;
                        last_tx_activity_time = now_ms;
                        mapSSLSocket.insert(std::pair<int, long>(newsockfd, (long)newsslfd));
                    }  
                } else {
                    dbg_printf("Rejected connection from %s (not in partner list)\n", inet_ntoa(client_addr.sin_addr));
                    close(newsockfd);
                    newsockfd = -1;
                }
            }
            
            // Process all tracked sockets
            for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                int sockfd = *it;
                bool socket_closed = false;
                
                if (FD_ISSET (sockfd, &read_fd_set))
                {
                    // Get client IP and port for this socket
                    struct sockaddr_in peer_addr;
                    socklen_t addr_len = sizeof(peer_addr);
                    std::string client_ip = "";
                    int client_port = 0;
                    
                    if (getpeername(sockfd, (struct sockaddr*)&peer_addr, &addr_len) == 0) {
                        client_ip = inet_ntoa(peer_addr.sin_addr);
                        client_port = ntohs(peer_addr.sin_port);
                    }
                    
                    dbg_printf("socket %d is ready\n ", sockfd);
                    sslptr = get_ssl_socket(sockfd);
                    if (sslptr == 0) //we can not find the SSL pointer in the map
                    {
                        close (sockfd);
                        FD_CLR (sockfd, &active_fd_set);
                        it = open_sockets.erase(it);
                        socket_closed = true; 
                    }
                    else {
                        checktime = time(NULL);
                        while (true) 
                        {
                            // First read the minimum expected bytes (18)
                            wlen = SSL_read((SSL*)sslptr, buffer, 18);
                            if (wlen > 0 || (time(NULL) - checktime > 2)) 
                                break;
                            usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        
                        if (wlen > 0)  
                        {  
                            // Check if this is a 67-byte message
                            // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                            if (wlen == 18 && buffer[17] == 0x1C && SSL_pending((SSL*)sslptr) > 0)
                            {
                                // Read the remaining 49 bytes to complete the 67-byte message
                                // bytes_read = SSL_read((SSL*)sslptr, buffer + wlen, 49);
                                checktime = time(NULL);
                                while (true) 
                                {
                                    bytes_read = SSL_read((SSL*)sslptr, buffer + wlen, 49);
                                    dbg_printf("read other %d data\n ", bytes_read);
                                    if (bytes_read > 0 || (time(NULL) - checktime > 2)) 
                                        break;
                                    usleep(10000); // Sleep briefly to prevent CPU overuse
                                }
                                
                                if (bytes_read > 0)
                                {
                                    wlen += bytes_read;
                                }
                            }
                            
                            #ifdef DEBUG      	   
                            for (i=0;i<wlen;i++)
                            {
                               dbg_printf("0x%02x ", buffer[i]);
                            }
                            dbg_printf("\n");
                            #endif	
                            // Process the message with the actual length
                            if (process_income_message(buffer, wlen, client_ip, client_port, "Client", "TLS")) {
                                last_rx_activity_time = now_ms;
                                pairo.connection = 1;
                            }
                        }          
	                    else if (wlen < 0) // ==0 server quit; if (length < 0) ,then something is wrong  
	                    {
	                    	sslstate = SM_SSL_CLOSE_SOCK;
	                    	break;
	                    }                         
                    }
                }
                if (!socket_closed) {
                    ++it;
                }
            }
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets\n");
                sslstate = SM_SSL_CLOSE_SOCK;
                break;
            }
            
            if (now_ms - last_tx_activity_time > 150) {
                last_tx_activity_time = now_ms;  // ✅ only update for last socket
                // Process all tracked sockets
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;            
                    if (!socket_closed && FD_ISSET(sockfd, &write_fd_set)) {
                        sslptr = get_ssl_socket(sockfd);
                        if (!sslptr) {
                            close(sockfd);
                            FD_CLR (sockfd, &read_fd_set);
                            FD_CLR (sockfd, &write_fd_set);
                            FD_CLR (sockfd, &active_fd_set);
                            it = open_sockets.erase(it);
                            socket_closed = true;
                        }
                        else {
                            dbg_printf("Sending out 10 dummy bytes\n");
                            wlen = SSL_write((SSL*)sslptr, tbuffer, 10);
                            if (wlen >= 0) 
                            { 
                               dbg_printf("Sent out 10 dummy bytes\n");
                            }
                            else 
                            {
                                close(sockfd);
                                mapSSLSocket.erase(sockfd);
                                SSL_shutdown((SSL*)sslptr);  
                                SSL_free((SSL*)sslptr);
                                FD_CLR (sockfd, &read_fd_set);
                                FD_CLR (sockfd, &write_fd_set);
                                FD_CLR (sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true;
                            }
                        }
                    }
                    
                    if (!socket_closed) {
                        ++it;
                    }
                }
                //last_tx_activity_time = time(NULL);  // ✅ only update for last socket
            }
            sslstate = SM_SSL_PREPARE;
            break;
            
       case SM_SSL_CHECK_UPDATED:
            sslstate = SM_SSL_PREPARE;
            break;
          
      case SM_SSL_CLOSE_SOCK:
           close_ssl_socket();
           dbg_printf("Closed sockets\n");
           if (ctx != NULL) 
           {
              SSL_CTX_free(ctx);
           }
           if (fd != -1)  
           {
               close(fd);
               fd = -1;
               for (int sockfd : open_sockets) 
                   close(sockfd);
               open_sockets.clear();
           }
           sslstate = SM_SSL_PREPARE;
           pairo.connection = 0;
           break;
       default: 
           sslstate = SM_SSL_CLOSE_SOCK;
           break;
    }
}

//****************************************************************************
//  Function:
//     void ShowCerts(SSL* ssl) 
//
//  Summary:	 show the certificates (if available) 
//  Description:		
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void ShowCerts(SSL* ssl)                                                            
{   
	  
	  X509 *cert;                                                                     
    char *line;                                                                     
                                                                                    
    cert = SSL_get_peer_certificate(ssl);	/* Get certificates (if available) */     
    if ( cert != NULL )                                                             
    {                                                                               
        dbg_printf("Server certificates:\n");                                           
        line = X509_NAME_oneline(X509_get_subject_name(cert), 0, 0);                
        dbg_printf("Subject: %s\n", line);                                              
        free(line);                                                                 
        line = X509_NAME_oneline(X509_get_issuer_name(cert), 0, 0);                 
        dbg_printf("Issuer: %s\n", line);                                               
        free(line);                                                                 
        X509_free(cert);                                                            
    }                                                                               
    else                                                                            
        dbg_printf("No certificates.\n");                                               
}   




/****************************************************************************
  Function:
     void client_output_recv_status_by_tcp(void)

  Summary:many (up to 8) relay(acts as client) receive message from single input sensor (acts as server)
  Description:
  PreCondition: None
  parameters: 
  return:  None 
  Remarks: 
 *************************************************************************/
void client_output_recv_status_by_tcp(void)
{
    static enum _tcpState
    {
        SM_TCP_PREPARE = 0,
        SM_CREATE_SOCK,
        SM_CONNECT,
        SM_CHECK_UPDATED,
        SM_RECEIVE_DATA,
        SM_CLOSE_SOCK
    } tcpstate = SM_TCP_PREPARE;
    
    static struct sockaddr_in server_addr;
    struct sockaddr_in new_server_addr;
    static char buffer[100] = "0x30";
    static int fd = -1;
    static bool buildconnection = false;
    
    int i, wlen, rc, on=1;
    int bytes_read = 0;
    
    int error;
    bool ret;
    
    struct timeval timeout; 
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    static int  count_fd_not_in_write_fd_set = 0;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char          tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    if (!(pairo.pair == 1 && pairo.type == CLIENT && pairo.crypto == 0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
        }
        tcpstate = SM_TCP_PREPARE;
        return;
    } 
    
    if (pairo_changed)
    {
        pairo_changed = false;
        clear_all_connectors();
        if (fd != -1) 
        {
            close(fd);
            fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
        }
        tcpstate = SM_TCP_PREPARE;
    } 
    
    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        tcpstate = SM_CLOSE_SOCK;
        clear_all_connectors();
    }
    
    switch (tcpstate)
    {
        case SM_TCP_PREPARE:
            if (fd == -1) 
            {
                tcpstate = SM_CREATE_SOCK;
                buildconnection = false;
                dbg_printf("Goto create socket\n");
            }
            else 
            {
                //tcpstate = SM_CONNECT;
                if (buildconnection)
                   tcpstate = SM_RECEIVE_DATA;
                else 
                 tcpstate = SM_CONNECT;
            }
            break;
        case SM_CREATE_SOCK:
       	    if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_TCP_PREPARE;
                break;
            }
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(fd);
                break;
            } 
            dbg_printf("Created a socket\n");
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            pairo.connection = 0;
            
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            tcpstate = SM_CONNECT;
            checktime = time(NULL);
            clear_all_connectors();
            break;
            
        case SM_CONNECT:
        {
            dbg_printf("Attempting to connect to the server\n");
            // Record connection attempt
            // update_connector_status_in_db(pairo.remoteip, pairo.tcpport, "client", "TCP", "connecting", 0, 0);
            
            // Set the socket to non-blocking
            int flags = fcntl(fd, F_GETFL, 0);
            fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        
            // Attempt non-blocking connect
            int result = connect(fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
            if (result == -1 && errno != EINPROGRESS)
            {
                dbg_perror("connect");
                std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Add delay on immediate failure
                if (time(NULL) - checktime > 10)
                    tcpstate = SM_CLOSE_SOCK;
                break;
            }
        
            // Use select() to wait until socket is writable (i.e., connection success or failure)
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            ret = false;
            if (select(fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0)
            {
                wlen = sizeof(int);
                getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t*)&wlen);
                if (error == 0)
                {
                    dbg_printf("The TCP handshake was successful\n");
                    ret = true;
                }
                else
                {
                    dbg_perror("getsockopt after select");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Delay on failed connect
                }
            }
            else
            {
                dbg_perror("select timeout or error");
                std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Delay on select timeout
            }
        
            if (!ret)
            {
                if (time(NULL) - checktime > 10)
                    tcpstate = SM_CLOSE_SOCK;
                break;
            }
        
            // Connection is now established
            buildconnection = true;
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            pairo.connection = 1;
            last_rx_activity_time = now_ms;
            // Record successful connection
            // update_connector_status_in_db(pairo.remoteip, pairo.tcpport, "client", "TCP", "online", 0, 0);
            
            tcpstate = SM_RECEIVE_DATA;
            checktime = time(NULL);
            break;
        }
   
        case SM_RECEIVE_DATA:
        {
            // Set timeout for select()
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            // Reset read/write fd sets each loop
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
        
            rc = select(fd + 1, &read_fd_set, &write_fd_set, NULL, &timeout);
        
            if (rc < 0 && rc != -1) {
                dbg_perror("select");
                close(fd);
                fd = -1;
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR) {
                dbg_printf("errno = %d, fd = %d\n", errno, fd);
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0) {
                // Timeout occurred
                usleep(10000);  // Sleep 10ms to prevent tight loop
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
        
            // Data is available or socket is writable
            if (FD_ISSET(fd, &read_fd_set)) {
#if 0                
                wlen = recv(fd, buffer, MSGLENGTH, 0);
                if (wlen > 0) {
                    if (process_income_message(buffer, wlen, pairo.remoteip, pairo.tcpport, "Server", "TCP")) {
                        #ifdef DEBUG
                        for (i = 0; i < wlen; ++i) {
                            dbg_printf("%02x ", buffer[i]);
                            if (buffer[i] == 0x1c)
                                dbg_printf("\n");
                        }
                        #endif
                        
                        pairo.connection = 1;
                        last_rx_activity_time = now_ms; 
                    }
                    tcpstate = SM_CHECK_UPDATED;
                }
                else if (wlen == 0) {
                    // Connection closed by peer
                    dbg_printf("Connection closed by peer.\n");
                    // update_connector_status_in_db(pairo.remoteip, pairo.tcpport, "client", "TCP", "offline", 0, 0);
                    close(fd);
                    FD_CLR(fd, &read_fd_set);
                    FD_CLR(fd, &write_fd_set);
                    FD_CLR(fd, &active_fd_set);
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
                else {  // wlen < 0
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        dbg_printf("No data available yet, will try again.\n");
                    } else {
                        dbg_printf("recv() error: %s\n", strerror(errno));
                         // update_connector_status_in_db(pairo.remoteip, pairo.tcpport, "client", "TCP", "offline", 0, 0);
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        FD_CLR(fd, &active_fd_set);
                    }
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
#endif
                // First read the minimum expected bytes (18)
                wlen = recv(fd, buffer, 18, 0);
                if (wlen > 0) {
                    // Check if this is a 67-byte message
                    // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                    if (wlen == 18 && buffer[17] == 0x1c)
                    {
                        // Use MSG_DONTWAIT to check if more data is available without blocking
                        bytes_read = recv(fd, buffer + wlen, 49, MSG_DONTWAIT);
                        if (bytes_read > 0)
                        {
                            wlen += bytes_read;
                        }
                    }
                    
                    #ifdef DEBUG
                    for (int i = 0; i < wlen; ++i) {
                        dbg_printf("%02x ", buffer[i]);
                    }
                    dbg_printf("\n");
                    #endif
                    
                    // Process the message with the actual length
                    if (process_income_message(buffer, wlen, pairo.remoteip, pairo.tcpport, "Server", "TCP")) {
                        pairo.connection = 1;
                        last_rx_activity_time = now_ms;
                    }
                    tcpstate = SM_CHECK_UPDATED;
                }      
                else if (wlen < 0) {
                    dbg_printf("recv() error: %s\n", strerror(errno));
                    //close(client_tcp_fd);
                    FD_CLR(fd, &read_fd_set);
                    FD_CLR(fd, &write_fd_set);
                    tcpstate = SM_CLOSE_SOCK;
                }                
            }
        
            // keepalive check — send dummy packet every 150ms
            if (now_ms - last_tx_activity_time > 150) {
                if (FD_ISSET(fd, &write_fd_set)) {
                    wlen = send(fd, tbuffer, 10, 0);
                    dbg_printf("Sent out 10 bytes dummy\n");
        
                    if (wlen <= 0) {
                        tcpstate = SM_CLOSE_SOCK;
                        break;
                    } else {
                        //last_tx_activity_time = time(NULL);
                        last_tx_activity_time = now_ms;
                    }
        
                    count_fd_not_in_write_fd_set = 0;
                } else {
                    count_fd_not_in_write_fd_set++;
                    if (count_fd_not_in_write_fd_set > 2) {
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        FD_CLR(fd, &active_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                        break;
                    }
                }
            }
        
            tcpstate = SM_CHECK_UPDATED;
            break;
        }
       
        case SM_CHECK_UPDATED:
            tcpstate = SM_TCP_PREPARE;
            break;
    
        case SM_CLOSE_SOCK:
           dbg_printf("pairo.connection = %d, Closing the socket!\n", pairo.connection);
           close(fd);
           fd = -1;
           pairo.connection = 0;
           buildconnection = false;
           tcpstate = SM_TCP_PREPARE;
           break;
          
        default:
           break;
    }
}


//****************************************************************************
//  Function:
//     void client_output_recv_status_by_ssl(void)
//
//  Summary:many (up to 1024) relay(acts as client) receive message from single input 
//            sensor (acts as server) by ssl.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void client_output_recv_status_by_ssl(void)
{
    static enum _tcpState
    {
        SM_SSL_PREPARE = 0,
        SM_SSL_INIT,
        SM_CREATE_SOCK,
        SM_SSL_CREATE_SOCK,
        SM_CONNECT,
        SM_SSL_CONNECT,
        SM_SSL_CHECK_UPDATED,
        SM_SSL_OPERATION,
        SM_SSL_CLOSE_SOCK
    } sslstate = SM_SSL_PREPARE;
    
    static struct sockaddr_in server_addr;
    struct sockaddr_in new_server_addr;
    static char buffer[100] = "0x30";
    
    int i, wlen;
    int bytes_read = 0;
    
    int error = -1;
    bool ret = false;
    int retconnect;
    int rc, on = 1, err;

    struct timeval timeout;  
    static int fd = -1;
    static SSL *ssl2 = NULL;
    static SSL_CTX *ctx2 = NULL;

    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;

    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char   tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    if (!(pairo.pair == 1 && pairo.type == CLIENT && pairo.crypto == 1))
    {
        if (ssl2 != NULL)
        {
            SSL_shutdown(ssl2);  
            SSL_free(ssl2);
            ssl2 = NULL;
            SSL_CTX_free(ctx2);
            ctx2 = NULL;
            pairo.connection = 0;
        }   
        if (fd != -1) 
        {
           close(fd);
           fd = -1;
           pairo.connection = 0;
           clear_all_connectors();
        }
        sslstate = SM_SSL_PREPARE;
        return;
    }
    
    if (pairo_changed)
    {
        pairo_changed = false;
        clear_all_connectors();
        if (ssl2 != NULL)
        {
            SSL_shutdown(ssl2);  
            SSL_free(ssl2);
            ssl2 = NULL;
            SSL_CTX_free(ctx2);
            ctx2 = NULL;
        }   
        if (fd != -1) 
        {
           close(fd);
           fd = -1;
        }
        pairo.connection = 0;
        sslstate = SM_SSL_PREPARE;
    }
    
     // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        sslstate = SM_SSL_CLOSE_SOCK;
        clear_all_connectors();
    }
    
    switch (sslstate)
    {
       case SM_SSL_PREPARE:
           if (ssl2 != NULL) 
               sslstate = SM_SSL_OPERATION;
           else 
               sslstate = SM_SSL_INIT;
           break;
       case SM_SSL_INIT:
           dbg_printf("SM_SSL_INIT\n");
           OpenSSL_add_ssl_algorithms (); //Load the algorithms library    // OpenSSL_add_all_algorithms();
           SSL_load_error_strings ();  //load error message 
           ctx2 = SSL_CTX_new( TLS_client_method() );
           if (NULL == ctx2) 
                break;
            
           // Load CA certificate to verify server
           if (!SSL_CTX_load_verify_locations(ctx2, "/etc/ssl/output/certs/ca.crt", NULL)) {
               ERR_print_errors_fp(stderr);
               SSL_CTX_free(ctx2);
               ctx2 = NULL;
               break;
           }
           
           // Load client certificate and private key
           if (SSL_CTX_use_certificate_file(ctx2, "/etc/ssl/output/certs/server.crt", SSL_FILETYPE_PEM) <= 0) {
               ERR_print_errors_fp(stderr);
               SSL_CTX_free(ctx2);
               ctx2 = NULL;
               break;
           }
           if (SSL_CTX_use_PrivateKey_file(ctx2, "/etc/ssl/output/certs/server.key", SSL_FILETYPE_PEM) <= 0) {
               ERR_print_errors_fp(stderr);
               SSL_CTX_free(ctx2);
               ctx2 = NULL;
               break;
           }
           sslstate = SM_CREATE_SOCK;
       case SM_CREATE_SOCK: //create a normal socket
           if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
           {
               sslstate = SM_SSL_PREPARE;
           }
           
           rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
           if (rc < 0)
           {
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(fd);
                fd = -1;
                break;
            } 
           
            //Enable TCP Keep-Alive
            rc = setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(fd);
                fd = -1;
                break;
            }
    
           bzero(&server_addr, sizeof(struct sockaddr_in));
           server_addr.sin_family = AF_INET;
           server_addr.sin_port = htons(pairo.tcpport);
           server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
           sslstate = SM_SSL_CREATE_SOCK;
           clear_all_connectors();
           break;
            
       case SM_SSL_CREATE_SOCK:
           dbg_printf("SSL create socket\n");
           ssl2 = SSL_new(ctx2);    // create a ssl socket
           if (NULL == ssl2) 
              break;
           if (0 >= SSL_set_fd (ssl2, fd))  //apply a ssl socket 
           {    
               dbg_perror("Attach to Line fail!\n");
               break;
           }
           sslstate = SM_CONNECT;
           checktime = time(NULL);
           

        case SM_CONNECT:  // Normal connect using non-blocking socket
        {
            dbg_printf("Attempting TCP connection...\n");
        
            // Attempt to connect
            int rc = connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
            ret = false;
        
            if (rc == 0) {
                // Immediate success (rare, but possible)
                dbg_printf("The TCP handshake was successful (immediate)\n");
                sslstate = SM_SSL_CONNECT;
                checktime = time(NULL);
                break;
            } else if (errno != EINPROGRESS) {
                // Immediate failure
                dbg_perror("connect");
                sslstate = SM_SSL_CLOSE_SOCK;
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                break;
            }
        
            // Connection in progress, wait for writability
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;  // 5 ms
        
            if (select(fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                socklen_t wlen = sizeof(error);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &wlen) == 0 && error == 0) {
                    // Connection established
                    dbg_printf("The TCP handshake was successful\n");
                    sslstate = SM_SSL_CONNECT;
                    checktime = time(NULL);
                    ret = true;
                } else {
                    dbg_printf("Connection failed after select: %s\n", strerror(error));
                }
            } else {
                dbg_perror("select timeout or error");
            }
        
            if (!ret) {
                sslstate = SM_SSL_CLOSE_SOCK;
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));  // Optional delay
            }
        
            break;
        }

        case SM_SSL_CONNECT:
           FD_ZERO(&write_fd_set);
           FD_SET(fd, &write_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           if(select(fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
           {
               wlen = sizeof(int);
               getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
               if(error == 0)  ret = true;
               else ret = false;
           }
           else ret = false;
           
           if(!ret) {
              dbg_perror("select SM_SSL_CONNECT");
              if (time(NULL)- checktime > 6)
                  sslstate = SM_SSL_CLOSE_SOCK;
              break;
           }
           retconnect = SSL_connect(ssl2);
           if (retconnect <=0) 
           {
               //if (time(NULL)- checktime > 10)
               //{
                   sslstate = SM_SSL_CLOSE_SOCK;
               //}
               std::this_thread::sleep_for(std::chrono::milliseconds(1500));  // Optional delay
               break;
           }
           sslstate = SM_SSL_OPERATION;
           //pairo.connection = 1;
           last_rx_activity_time = now_ms;
           //break;
       case SM_SSL_OPERATION:
           FD_ZERO(&read_fd_set);
           FD_ZERO(&write_fd_set);
           FD_SET(fd, &write_fd_set);
           FD_SET(fd, &read_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 500000;
           rc = select(fd+1, &read_fd_set, &write_fd_set,  NULL, &timeout);
           if (rc < 0 && rc != -1)
           {
               dbg_perror ("select");
               sslstate = SM_SSL_CLOSE_SOCK;
               dbg_printf("It is here, step 7\n");
               break;
           }
           else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
           {
               dbg_printf("errno = %d, fd = %d\n",errno, fd);
               sslstate = SM_SSL_CHECK_UPDATED;
               break;
           }
           else if (rc == 0 ) //timeout
           {
                dbg_printf("Timeout\n");
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
           }
           else if (rc > 0) 
           {
                if (FD_ISSET (fd, &read_fd_set)) 
                {
                    checktime = time(NULL);
                    while (true) 
                    {
                        // First read the minimum expected bytes (18)
                        wlen = SSL_read((SSL*)ssl2, buffer, 18);
                        if (wlen > 0 || (time(NULL) - checktime > 2)) 
                            break;
                        usleep(10000); // Sleep briefly to prevent CPU overuse
                    }
                    
                    //dbg_printf("read %d data\n ", wlen);
                    if (wlen > 0)  
                    {  
                        // Check if this is a 67-byte message
                        // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                        if (wlen == 18 && buffer[17] == 0x1c && SSL_pending((SSL*)ssl2) > 0)
                        {
                            checktime = time(NULL);
                            while (true) 
                            {
                                bytes_read = SSL_read((SSL*)ssl2, buffer + wlen, 49);
                                dbg_printf("read other %d data\n ", bytes_read);
                                if (bytes_read > 0 || (time(NULL) - checktime > 2)) 
                                    break;
                                usleep(10000); // Sleep briefly to prevent CPU overuse
                            }
                            
                            
                            // Read the remaining 49 bytes to complete the 67-byte message
                            // bytes_read = SSL_read((SSL*)ssl2, buffer + wlen, 49);
                            if (bytes_read > 0)
                            {
                                wlen += bytes_read;
                            }
                        }
                        
                        // Process the message with the actual length
                        if (process_income_message(buffer, wlen, pairo.remoteip, pairo.tcpport, "Server", "TLS")) {
                            #ifdef DEBUG      	   
                            for (i=0;i<wlen;i++)
                            {
                               dbg_printf("0x%02x ", buffer[i]);
                            }
                            dbg_printf("\n");
                            #endif	
                            last_rx_activity_time = now_ms;
                            pairo.connection = 1;
                        }
                    }          
	                else if (wlen < 0) // ==0 server quit; if (length < 0) ,then something is wrong  
	                {
	                	sslstate = SM_SSL_CLOSE_SOCK;
	                	break;
	                }                     
                }
                
                if (now_ms - last_tx_activity_time > 150) //using this to judge if the socket is alive.
                {
                    if (FD_ISSET (fd, &write_fd_set))
                    {
                        wlen = SSL_write( ssl2, tbuffer, 10);
                        dbg_printf("Sent out 10 bytes dummy\n");
                        if (wlen <= 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            sslstate = SM_SSL_CLOSE_SOCK; 
                            break;
                        }
                    }
                    last_tx_activity_time = now_ms;
                }
           }
           sslstate = SM_SSL_CHECK_UPDATED; 
           break;
       case SM_SSL_CHECK_UPDATED:
           sslstate = SM_SSL_PREPARE;
           break; 
          
       case SM_SSL_CLOSE_SOCK:
           dbg_printf("Shut down SSL\n");
           SSL_shutdown(ssl2);  
           SSL_free(ssl2);
           SSL_CTX_free(ctx2);
           ctx2 = NULL;
           ssl2 = NULL;
           close(fd);
           fd = -1;
           sslstate = SM_SSL_PREPARE;
           pairo.connection = 0;
           break;
       default:
           break;
    }
}

/**
 * @brief Parse port status and mapping mask from incoming TCP/TLS message
 * 
 * This function parses a binary message containing channel pair data and extracts
 * two 32-bit bitmasks: mapping_mask and port_status.
 * 
 * @details Message Format:
 * The message follows this structure:
 * ┌────────┬────────────────────────────┬────────┐
 * │ Header │ Channel Data (pairs)       │ Footer │
 * ├────────┼────────────────────────────┼────────┤
 * │  0x1A  │ M1 S1 M2 S2 ... Mn Sn      │  0x1C  │
 * └────────┴────────────────────────────┴────────┘
 * 
 * - Header (1 byte): 0x1A - Marks the beginning of the message
 * - Footer (1 byte): 0x1C - Marks the end of the message
 * - Channel Data: Each channel is represented by 2 bytes:
 *   * Mark byte (Mx): First byte of the pair - Builds the mapping_mask
 *   * Status byte (Sx): Second byte of the pair - Builds the port_status
 * 
 * @note Valid byte values are only 0x30 ('0') and 0x31 ('1')
 *       - 0x30 represents OFF/CLEAR
 *       - 0x31 represents ON/SET
 * 
 * @param buffer        Pointer to the received message buffer
 * @param buffer_len    Length of the buffer in bytes
 * @param port_status   [OUT] 32-bit bitmask where each bit represents channel status
 *                      Bit n = 1 -> Channel n is ON
 *                      Bit n = 0 -> Channel n is OFF
 * @param mapping_mask  [OUT] 32-bit bitmask where each bit represents channel validity
 *                      Bit n = 1 -> Channel n has valid mark byte (0x30 or 0x31)
 *                      Bit n = 0 -> Channel n has invalid mark byte or doesn't exist
 * 
 * @return void (Results are returned via reference parameters)
 * 
 * @warning Maximum supported channels is 32 (due to uint32_t limit)
 * @warning Buffer must contain at least 4 bytes (header + 1 pair + footer)
 * 
 * @example
 * Example message for 8 channels:
 * Buffer: [0x1A] [0x30] [0x31] [0x30] [0x31] [0x30] [0x31] [0x30] [0x31] [0x30] [0x31] [0x31] [0x31] [0x31] [0x31] [0x31] [0x31] [0x1C]
 *         Header  Ch1    Ch2    Ch3    Ch4    Ch5    Ch6    Ch7    Ch8            Footer
 *                 M  S   M  S   M  S   M  S   M  S   M  S   M  S   M  S
 * 
 * Result:
 * - mapping_mask: Bits 0-4 = 0, Bits 5-7 = 1
 * - port_status:  Bits 0-7 = 1 (all channels ON)
 */
void parse_port_status_and_mapping_mask(const char *buffer, size_t buffer_len, 
                                         uint32_t &port_status, uint32_t &mapping_mask)
{
    port_status = 0;
    mapping_mask = 0;
    
    //dbg_printf("DEBUG: parse_port_status_and_mapping_mask - buffer length: %zu bytes\n", buffer_len);
    
    // Print entire buffer content in hex
    //dbg_printf("DEBUG: Buffer content (hex): ");
    //for (size_t i = 0; i < buffer_len; i++) {
    //    dbg_printf("%02X ", (unsigned char)buffer[i]);
    //}
    //dbg_printf("\n");
    
    // Print buffer content as characters
    // dbg_printf("DEBUG: Buffer content (char): ");
    // for (size_t i = 0; i < buffer_len; i++) {
    //     if (buffer[i] >= 0x20 && buffer[i] <= 0x7E) {
    //         dbg_printf("'%c' ", buffer[i]);
    //     } else {
    //         dbg_printf("[%02X] ", (unsigned char)buffer[i]);
    //     }
    // }
    // dbg_printf("\n");
    
    // Validate minimum message length (header + at least 1 pair + footer = 1 + 2 + 1 = 4 bytes)
    if (buffer_len < 4) {
        //dbg_printf("ERROR: Message too short! Length: %zu bytes (minimum 4 bytes)\n", buffer_len);
        return;
    }
    
    // Check header and footer
    if ((unsigned char)buffer[0] != 0x1a) {
        //dbg_printf("ERROR: Invalid header! Expected 0x1A, got 0x%02X\n", (unsigned char)buffer[0]);
        return;
    }
    // dbg_printf("DEBUG: Header validation PASSED - buffer[0]=0x1A\n");
    
    if ((unsigned char)buffer[buffer_len - 1] != 0x1c) {
        //dbg_printf("ERROR: Invalid footer! Expected 0x1C at position %zu, got 0x%02X\n", 
        //           buffer_len - 1, (unsigned char)buffer[buffer_len - 1]);
        return;
    }
    //dbg_printf("DEBUG: Footer validation PASSED - buffer[%zu]=0x1C\n", buffer_len - 1);
    
    // Calculate number of channels:
    // Total length - header(1) - footer(1) = data bytes (each channel uses 2 bytes)
    // Then divide by 2 to get channel count
    int data_bytes = buffer_len - 2;  // Subtract header and footer
    int total_channels = data_bytes / 2;  // Each channel uses 2 bytes
    
    //dbg_printf("DEBUG: Message analysis - buffer_len=%zu, data_bytes=%d, total_channels=%d (each channel = 2 bytes)\n", 
    //           buffer_len, data_bytes, total_channels);
    
    // Maximum 32 channels
    if (total_channels > 32) {
        //dbg_printf("WARNING: Total channels (%d) exceeds maximum 32, limiting to 32 channels\n", total_channels);
        total_channels = 32;
    }
    
    //dbg_printf("DEBUG: Processing %d channels (max 32)\n", total_channels);
    
    for (int channel = 0; channel < total_channels; channel++) {
        int mark_pos = 1 + (channel * 2);      // Position of mark byte (first byte of the pair)
        int status_pos = 2 + (channel * 2);    // Position of status byte (second byte of the pair)
        
        // dbg_printf("DEBUG: --- Channel %d ---\n", channel + 1);
        // dbg_printf("DEBUG: mark_pos=%d, status_pos=%d\n", mark_pos, status_pos);
        
        // Ensure we don't read beyond buffer
        if (status_pos >= (int)buffer_len - 1) {
            //dbg_printf("WARNING: Channel %d - buffer overflow protection triggered\n", channel + 1);
            break;
        }
        
        unsigned char mark_byte = (unsigned char)buffer[mark_pos];
        unsigned char status_byte = (unsigned char)buffer[status_pos];
        
        //dbg_printf("DEBUG: mark_byte=0x%02X ('%c'), status_byte=0x%02X ('%c')\n", 
        //           mark_byte, (mark_byte >= 0x20 && mark_byte <= 0x7E) ? mark_byte : '?',
        //           status_byte, (status_byte >= 0x20 && status_byte <= 0x7E) ? status_byte : '?');
        
        // Process mark byte for mapping_mask (first byte of the pair)
        if (mark_byte == 0x31) {
            mapping_mask |= (1UL << channel);  // Set bit in mapping_mask
            //dbg_printf("DEBUG: Channel %d mark byte = 0x31 - setting mapping_mask bit %d (now 0x%08X)\n", 
            //           channel + 1, channel, mapping_mask);
        } else if (mark_byte == 0x30) {
            mapping_mask &= ~(1UL << channel);  // Clear bit in mapping_mask
        } else {
            //dbg_printf("WARNING: Channel %d has invalid mark byte: 0x%02X (expected 0x30 or 0x31)\n", 
            //           channel + 1, mark_byte);
        }
        
        // Process status byte for port_status (second byte of the pair)
        if (status_byte == 0x31) {
            port_status |= (1UL << channel);  // Set bit in port_status (ON)
            //dbg_printf("DEBUG: Channel %d status byte = 0x31 - setting port_status bit %d (now 0x%08X)\n", 
            //           channel + 1, channel, port_status);
        } else if (status_byte == 0x30) {
            port_status &= ~(1UL << channel);  // Clear bit in port_status (OFF)
            //dbg_printf("DEBUG: Channel %d status byte = 0x30 - clearing port_status bit %d (now 0x%08X)\n", 
            //           channel + 1, channel, port_status);
        } else {
            //dbg_printf("WARNING: Channel %d has invalid status byte: 0x%02X (expected 0x30 or 0x31)\n", 
            //           channel + 1, status_byte);
        }
    }
    
    //dbg_printf("DEBUG: ===== FINAL RESULTS =====\n");
    //dbg_printf("DEBUG: Total channels processed: %d\n", total_channels);
    //dbg_printf("DEBUG: mapping_mask = 0x%08X (binary: ", mapping_mask);
    // for (int bit = 31; bit >= 0; bit--) {
    //     //dbg_printf("%d", (mapping_mask >> bit) & 1);
    //     if (bit % 4 == 0 && bit != 0) dbg_printf(" ");
    // }
    //dbg_printf(")\n");
    
    //dbg_printf("DEBUG: port_status = 0x%08X (binary: ", port_status);
    //for (int bit = 31; bit >= 0; bit--) {
    //    dbg_printf("%d", (port_status >> bit) & 1);
    //    if (bit % 4 == 0 && bit != 0) dbg_printf(" ");
    //}
    //dbg_printf(")\n");
    //
    //dbg_printf("DEBUG: parse_port_status_and_mapping_mask COMPLETE\n");
}

/**
 * @brief Process incoming TCP/TLS message containing relay control data
 * 
 * This function is the main entry point for processing incoming messages from
 * TCP/TLS clients. It parses the message, updates relay states, and synchronizes
 * status with the database.
 * 
 * @details Message Processing Flow:
 * 1. Validates message header (0x1A)
 * 2. Parses port_status and mapping_mask from message
 * 3. Updates GPIO relays and LEDs based on channel mapping
 * 4. Updates connector status in database
 * 5. If relay states changed, updates output table and event log
 * 
 * @param buffer        Pointer to the received message buffer
 * @param buffer_len    Length of the buffer in bytes
 * @param client_ip     IP address of the connected client (e.g., "192.168.1.100")
 * @param client_port   Port number of the connected client (e.g., 57448)
 * @param role          Role of the connection ("server" or "client")
 * @param crypto        Encryption type ("TCP" for plain TCP, "TLS" for TLS/SSL)
 * 
 * @return true  - Message processed successfully
 * @return false - Message processing failed (invalid header, DB error, etc.)
 * 
 * @note The message format expected:
 *       - Header: 0x1A at buffer[0]
 *       - Channel data: Pairs of bytes (mark_byte, status_byte) for each channel
 *       - Footer: 0x1C at buffer[buffer_len - 1]
 * 
 * @note GPIO_MAXNUM_OUTPUT defines the number of physical relays/LEDs
 * @note relaycfg structure contains mapping configuration for each relay
 * 
 * @warning This function modifies GPIO pins directly (gpio_set_level)
 * @warning Database operations are performed only when status changes
 * 
 * @see parse_port_status_and_mapping_mask()
 * @see update_connector_status_in_db()
 */
bool process_income_message(char *buffer, size_t buffer_len, const std::string& client_ip, 
                            int client_port, const std::string& role, const std::string& crypto)
{
    char            s[150]; 
    unsigned char   current_relay_status = 0xff;
    unsigned char   bitchanged = 0x00;
    int             pair, value;
    uint32_t        port_status = 0;
    uint32_t        mapping_mask = 0;
    int             mapping_index = 0;
    
    MYSQL mysql;

    // Validate message header (quick check)
    if (buffer_len < 3 || buffer[0] != 0x1a)
    {
        return false;
    }
    
    // ===== PARSE port_status AND mapping_mask FROM THE RECEIVED MESSAGE =====
    parse_port_status_and_mapping_mask(buffer, buffer_len, port_status, mapping_mask);

    int max_possible_channels = (buffer_len - 2) / 2;  // Total channels in the message
    
    current_relay_status = 0;
    
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        //dbg_printf("DEBUG: --- Processing relay index %d ---\n", i);
        
        mapping_index = relaycfg.selected_input[i];
        //dbg_printf("DEBUG: relaycfg.selected_input[%d] = %d\n", i, mapping_index);
        
        if (mapping_index >= 0 && mapping_index < max_possible_channels) {
            pair  = buffer[1 + (mapping_index * 2)] - 0x30;
            value = buffer[2 + (mapping_index * 2)] - 0x30;
        }
        else {
            value = 0;
            pair = 0;
        }
        
        // Check if mapping_device matches client_ip or should be skipped
        bool device_match = false;
        
        // Check if mapping_device is empty or "0.0.0.0" - skip compare
        if (relaycfg.mapping_device[i].empty() || 
            relaycfg.mapping_device[i] == "0.0.0.0") {
            device_match = true;  // Skip the comparison
        } else {
            // Compare mapping_device with client_ip
            device_match = (relaycfg.mapping_device[i] == client_ip);
        }
        
        if (device_match && pair == 1 && relaycfg.control[i] == 7 && relaycfg.mapping_protocol[i] == 1)  //paired
        {
            gpio_set_level(gpio_led_s[i], value);  //setup Channel LED
            gpio_set_level(gpio_out_s[i], value);  //setup Relay
            
            if (value == 1)
            {
                set_bit(&current_relay_status, i);
            }
        }
    }
    
    //return true;
    
    // ===== UPDATE CONNECTOR STATUS IN DATABASE =====
    //dbg_printf("DEBUG: Checking if connector status update needed (client_ip empty? %s, client_port>0? %s)\n", 
    //           client_ip.empty() ? "YES" : "NO", 
    //           client_port > 0 ? "YES" : "NO");
    //
    if (!client_ip.empty() && client_port > 0) {
        update_connector_status_in_db(client_ip, client_port, role, crypto, "online", port_status, mapping_mask);
    } 
    
    if (current_relay_status != database_status_byte) {
        mysql_init(&mysql);  
        
        unsigned int connect_timeout = 3;
        unsigned int read_timeout    = 3;
        unsigned int write_timeout   = 3;
        mysql_options(&mysql, MYSQL_OPT_CONNECT_TIMEOUT, &connect_timeout);
        mysql_options(&mysql, MYSQL_OPT_READ_TIMEOUT,    &read_timeout);
        mysql_options(&mysql, MYSQL_OPT_WRITE_TIMEOUT,   &write_timeout);

        
        //dbg_printf("DEBUG: Attempting MySQL connection to localhost/root@smart_db:3306\n");
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);
            return false;
        }
        
        bitchanged = current_relay_status ^ database_status_byte;
        
        int update_count = 0;
        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) 
        {
            if (is_set(bitchanged, i)) {
                
                if (is_set(current_relay_status, i)) {
                    snprintf(s, sizeof(s), "UPDATE output SET status=1 WHERE id=%d;", i);
                } else {
                    snprintf(s, sizeof(s), "UPDATE output SET status=0 WHERE id=%d;", i);
                }
                
                mysql_query(&mysql, s);
                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Relay %d status changed by Input mapping via TCP/TLS Tunnel.');", i+1);
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            } 
        }
        
        mysql_query(&mysql, "UPDATE updated SET status=1;");
        mysql_close(&mysql);
        database_status_byte = current_relay_status;
        
    } 
    return true;
}

#if 0
void set_timer()
{
    static struct itimerval oldtv;
    struct itimerval itv;
    itv.it_interval.tv_sec = 0;
    itv.it_interval.tv_usec = 500000; 
    itv.it_value.tv_sec = 0;
    itv.it_value.tv_usec = 50000;  
    setitimer(ITIMER_REAL, &itv, &oldtv); 
}
#endif

//void signal_handler(int m)
//{
//    static bool WORKING_LED_STATUS = 1;
   // WORKING_LED_STATUS = WORKING_LED_STATUS ^ 1;
   // gpio_set_level(SYSTEM_LEDS, WORKING_LED_STATUS) ;  //setup SYSTEM LED ON
//}

// Helper function to check the link status of a network interface
int get_link_status(const char *interface) {
    FILE *fp;
    char state[16];

    // Open the operstate file
    fp = fopen(interface, "r");
    if (fp == NULL) {
        perror("Error opening file");
        return 0;
    }

    // Read the state
    if (fgets(state, sizeof(state), fp) != NULL) {
        // Remove the trailing newline character
        state[strcspn(state, "\n")] = '\0';
        //dbg_printf("Interface %s is %s\n", interface, state);
    } else {
        dbg_perror("Error reading file");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    // Return 1 if the interface is up, otherwise 0
    return (strcmp("up", state) == 0) ? 1 : 0;
}

int cable_is_pluged(void) {
    int link0 = get_link_status("/sys/class/net/eth0/operstate");
    int link1 = get_link_status("/sys/class/net/eth1/operstate");

    // Return 1 if either eth0 or eth1 is up
    return link0 || link1;
}

/**
 * @brief Fetches pairing configuration from the database and updates the global `pairo` structure.
 *
 *        This function connects to a MySQL database and retrieves pairing configuration
 *        from the following tables:
 *
 *        1. `pair_o`
 *           - Pairing enable flag
 *           - Operating type (0 = server, 1 = client)
 *           - Remote IP (used in client mode)
 *           - TCP port
 *           - Crypto enable flag
 *           - Alarm enable flag
 *
 *        2. `server_listen_ips` (used only when type = server)
 *           - List of IP addresses the server is allowed to listen on
 *
 *        The newly fetched configuration is compared against the previous state
 *        stored in the global `pairo` structure to detect changes.
 *
 *        Change detection rules:
 *        - If the pairing type changes (server ↔ client), configuration is considered changed
 *        - In server mode (type = 0):
 *          - The number of server IPs is compared
 *          - The IP list contents are compared in an order-independent manner
 *          - If the wildcard IP "0.0.0.0" exists, all other IPs are ignored
 *        - In client mode (type = 1):
 *          - Only the remote IP address is compared
 *        - The following fields are always checked regardless of type:
 *          - pair
 *          - crypto
 *          - tcpport
 *
 *        If any difference is detected, the function returns true so the caller
 *        can trigger reconfiguration actions.
 *
 * @note Database connection uses hardcoded credentials:
 *       host = localhost, port = 3306, user = "root",
 *       password = "rlh@admin", database = "smart_db"
 *
 * @note A maximum of MAX_SERVER_IPS server IP addresses are supported
 * @note IP strings are stored in fixed-length buffers of IP_ADDR_LENGTH
 * @note Server IP comparison is order-independent (lists are sorted before comparison)
 *
 * @return true  Configuration has changed compared to the previous state
 * @return false No configuration change detected or database connection failed
 *
 * @global pairo Global pairing configuration structure updated by this function
 *
 * @see t_pairo
 * @see MAX_SERVER_IPS
 * @see IP_ADDR_LENGTH
 */
bool get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairo old = pairo;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }
    
    if (mysql_query(&mysql, "SELECT mode FROM pair_io") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairo.mode = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
            }
            mysql_free_result(res);
        }
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_o") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairo.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairo.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairo.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairo.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairo.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairo.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;
            }
            mysql_free_result(res);
        }
    }
    
    if (pairo.mode == 1) {
        pairo.pair = 0;
        mysql_close(&mysql);
        return true;        
    }
    
    if (pairo.type == SERVER)  // act as server
    {
        if (mysql_query(&mysql, "SELECT ip_address FROM output_server_listen_ips ORDER BY id") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res != NULL)
            {
                int row_count = mysql_num_rows(res);
                
                // First pass: Check if 0.0.0.0 exists
                bool has_wildcard = false;
                MYSQL_ROW temp_row;
                
                // Store all rows temporarily to check for wildcard
                char temp_ip_list[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                int temp_count = 0;
                
                while ((temp_row = mysql_fetch_row(res)) && temp_count < MAX_SERVER_IPS)
                {
                    if (temp_row && temp_row[0] != NULL)
                    {
                        strncpy(temp_ip_list[temp_count], temp_row[0], IP_ADDR_LENGTH - 1);
                        temp_ip_list[temp_count][IP_ADDR_LENGTH - 1] = '\0';
                        
                        // Check if this is the wildcard IP
                        if (strcmp(temp_ip_list[temp_count], "0.0.0.0") == 0)
                        {
                            has_wildcard = true;
                        }
                        
                        temp_count++;
                    }
                }
                
                // Reset result pointer to beginning
                mysql_data_seek(res, 0);
                
                // Clear all IP slots first
                for (int i = 0; i < MAX_SERVER_IPS; i++)
                {
                    memset(pairo.server_ip_list[i], 0, IP_ADDR_LENGTH);
                }
                
                if (has_wildcard)
                {
                    // Only keep 0.0.0.0, ignore all other IPs
                    strncpy(pairo.server_ip_list[0], "0.0.0.0", IP_ADDR_LENGTH - 1);
                    pairo.server_ip_list[0][IP_ADDR_LENGTH - 1] = '\0';
                    pairo.server_ip_count = 1;
                    
                    //dbg_printf("Wildcard IP 0.0.0.0 found. Using only wildcard, ignoring %d other IPs\n", temp_count - 1);
                }
                else
                {
                    // No wildcard, load all IPs up to MAX_SERVER_IPS
                    pairo.server_ip_count = (temp_count > MAX_SERVER_IPS) ? MAX_SERVER_IPS : temp_count;
                    
                    for (int i = 0; i < pairo.server_ip_count; i++)
                    {
                        row = mysql_fetch_row(res);
                        if (row && row[0] != NULL)
                        {
                            strncpy(pairo.server_ip_list[i], row[0], IP_ADDR_LENGTH - 1);
                            pairo.server_ip_list[i][IP_ADDR_LENGTH - 1] = '\0';
                        }
                        else
                        {
                            memset(pairo.server_ip_list[i], 0, IP_ADDR_LENGTH);
                        }
                    }
                }
                
                mysql_free_result(res);
            }
            else {
                pairo.server_ip_count = 0;    
            }
        }
    }
    
    // Check if type changed
    if (pairo.type != old.type)
    {
        changed = true;
    }
    else
    {
        // Type is the same, check based on type
        if (pairo.type == SERVER)
        {
            // Server mode: check IP count and list
            if (pairo.server_ip_count != old.server_ip_count)
            {
                changed = true;
            }
            else if (pairo.server_ip_count > 0)
            {
                // Count is same, check if IP sets are identical
                // Create a copy and sort both lists for comparison
                char sorted_old[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                char sorted_new[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                
                // Copy IPs
                for (int i = 0; i < pairo.server_ip_count; i++)
                {
                    strcpy(sorted_old[i], old.server_ip_list[i]);
                    strcpy(sorted_new[i], pairo.server_ip_list[i]);
                }
                
                // Sort both lists
                qsort(sorted_old, pairo.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                qsort(sorted_new, pairo.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                
                // Compare sorted lists
                for (int i = 0; i < pairo.server_ip_count; i++)
                {
                    if (strcmp(sorted_old[i], sorted_new[i]) != 0)
                    {
                        changed = true;
                        break;
                    }
                }
            }
        }
        else if (pairo.type == CLIENT)
        {
            // Client mode: only check remoteip
            if (strcmp(pairo.remoteip, old.remoteip) != 0)
            {
                changed = true;
            }
        }
    }
    
    // ALWAYS check these basic fields
    if (pairo.pair != old.pair ||
        pairo.crypto != old.crypto ||
        pairo.tcpport != old.tcpport)
    {
        changed = true;
    }

    mysql_close(&mysql);
    return changed;
}

//****************************************************************************
//  Function:
//      void get_relay_cfg(void)
//
//  Summary:Get relay parameters from Mysql database.
//  Description:
//  PreCondition: None
//  parameters: 
//  return: return the value to the structure of t_relaycfg. 
//  Remarks:
//     None.
// *************************************************************************
void get_relay_cfg(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[256];
    unsigned char i;

    // Initialize MySQL handler
    mysql_init(&mysql);

    // Connect to database
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        dbg_printf("CLE: Failed to connect to MySQL: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    for (i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        snprintf(s, sizeof(s),
                 "SELECT "
                 "email, trap, control, name, note, retain, "
                 "selected_input, mapping_protocol, mapping_device, "
                 "schedule_values, schedule_fallback "
                 "FROM output WHERE id = %d;",
                 static_cast<int>(i));

        if (mysql_query(&mysql, s) != 0) {
            dbg_printf("CLE: Query failed for Relay %d: %s\n",
                       static_cast<int>(i) + 1, mysql_error(&mysql));
            continue;
        }

        res = mysql_store_result(&mysql);
        if (res == NULL) {
            dbg_printf("CLE: mysql_store_result failed for Relay %d: %s\n",
                       static_cast<int>(i) + 1, mysql_error(&mysql));
            continue;
        }

        row = mysql_fetch_row(res);
        if (row == NULL) {
            // No row for this id — skip cleanly
            mysql_free_result(res);
            continue;
        }

        // ---- Scalar fields (each with NULL-safety) ----
        relaycfg.email[i]            = (row[0]  != NULL) ? atoi(row[0]) : 0;
        relaycfg.trap[i]             = (row[1]  != NULL) ? atoi(row[1]) : 0;
        relaycfg.control[i]          = (row[2]  != NULL) ? atoi(row[2]) : 0;

        // ---- String fields (std::string) ----
        relaycfg.name[i]             = (row[3]  != NULL) ? row[3] : "";
        relaycfg.note[i]             = (row[4]  != NULL) ? row[4] : "";

        relaycfg.retain[i]           = (row[5]  != NULL) ? atoi(row[5]) : 0;
        relaycfg.selected_input[i]   = (row[6]  != NULL) ? atoi(row[6]) : 0;

        // mapping_protocol defaults to 1 (TCP/TLS) when NULL
        relaycfg.mapping_protocol[i] = (row[7]  != NULL) ? atoi(row[7]) : 1;

        relaycfg.mapping_device[i]   = (row[8]  != NULL) ? row[8] : "0.0.0.0";

        // ---- Schedule fields ----
        // schedule_fallback: 0 (OFF) or 1 (ON); default 0
        if (row[10] != NULL) {
            try {
                relaycfg.schedule_fallback[i] = std::stoi(row[10]) == 1 ? 1 : 0;
            } catch (const std::exception&) {
                relaycfg.schedule_fallback[i] = 0;
            }
        } else {
            relaycfg.schedule_fallback[i] = 0;
        }

        // schedule_values: JSON array
        if (row[9] != NULL && row[9][0] != '\0') {
            try {
                relaycfg.scheduled_values[i] = nlohmann::json::parse(row[9]);
                // dbg_printf("CLE: Loaded schedule values for Relay %d: %s\n",
                //            static_cast<int>(i) + 1,
                //            relaycfg.scheduled_values[i].dump().c_str());
            } catch (const std::exception& e) {
                dbg_printf("CLE: Failed to parse schedule_values for Relay %d: %s\n",
                           static_cast<int>(i) + 1, e.what());
                relaycfg.scheduled_values[i] = nlohmann::json::array();
            }
        } else {
            relaycfg.scheduled_values[i] = nlohmann::json::array();
        }

        mysql_free_result(res);
    }

    mysql_close(&mysql);
}

/**
 * scan_and_update_speeds - Checks eth0 & eth1 speeds, updates DB only if changed
 *
 * Keeps previous speed values in static array:
 *   prev_values[0] -> eth0
 *   prev_values[1] -> eth1
 *
 * On first run: just store initial speeds, update DB once.
 * On later runs: update DB only if new value != previous value.
 */
#if 0 
// void scan_and_update_speeds(void)
{
    const char *interfaces[] = {"eth0", "eth1"};
    const int ids[] = {1, 2};
    static int prev_values[2] = {-1, -1};
    
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    for (int i = 0; i < 2; i++) {
        const char *ifname = interfaces[i];
        int id = ids[i];

        //dbg_printf("[DEBUG] Scanning interface: %s (DB id=%d)\n", ifname, id);

        int sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock < 0) {
            //perror("[ERROR] socket creation failed");
            continue;
        }

        struct ifreq ifr;
        memset(&ifr, 0, sizeof(ifr));
        strncpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name) - 1);

        struct ethtool_cmd edata;
        edata.cmd = ETHTOOL_GSET;
        ifr.ifr_data = (caddr_t)&edata;

        if (ioctl(sock, SIOCETHTOOL, &ifr) == -1) {
            perror("[ERROR] ioctl failed");
            close(sock);
            continue;
        }
        close(sock);

        int speed = ethtool_cmd_speed(&edata);
        int duplex = edata.duplex;

        //dbg_printf("[DEBUG] Raw speed = %d Mbps, duplex = %s\n",
        //       speed, (duplex == DUPLEX_FULL ? "FULL" : "HALF"));

        //if (speed == SPEED_UNKNOWN) {
        //    printf("[DEBUG] %s speed unknown, skipping update\n", ifname);
        //    continue;
        //}

        int value = 0;
        if (speed == 1000 && duplex == DUPLEX_FULL) value = 5;
        else if (speed == 100 && duplex == DUPLEX_FULL) value = 4;
        else if (speed == 100 && duplex == DUPLEX_HALF) value = 3;
        else if (speed == 10 && duplex == DUPLEX_FULL) value = 2;
        else if (speed == 10 && duplex == DUPLEX_HALF) value = 1;
        else if (speed == SPEED_UNKNOWN) value = 6;

        //dbg_printf("[DEBUG] Mapped speed value = %d, previous value = %d\n",
        //       value, prev_values[i]);

        if (prev_values[i] != value) {
            char query[256];
            snprintf(query, sizeof(query),
                     "UPDATE network SET speed=%d WHERE id=%d", value, id);

            if (mysql_query(&mysql, query)) {
                //dbg_printf(stderr, "[ERROR] MySQL query failed: %s\n", mysql_error(&mysql));
            } else {
                //dbg_printf("[INFO] Updated DB for %s (id=%d) to %d\n", ifname, id, value);
            }

            prev_values[i] = value;
        } else {
            //dbg_printf("[DEBUG] No change in speed for %s, DB not updated\n", ifname);
        }

        //dbg_printf("--------------------------------------------------\n");
    }
    mysql_close(&mysql);
    return;
}
#endif


std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void mapping_input_status_thread()
{
    while (running)
    {
        pairing_input_status();  // blocking call
        if (pairo.pair == 1) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));   // 5 ms
        }
        else {
            pairo.connection = 0;
            std::this_thread::sleep_for(std::chrono::seconds(3));       // 3 s
        }
    }
}

/**
 * @brief Background thread that performs periodic system updates every 1.5 seconds.
 * 
 *        This thread continuously:
 *        - Checks for updates in the pairong configuration via `get_pair_conf()`
 *        - Reads relay configurations
 *        - Handles email notifications and alarms
 *        - Manages relay state based on connection status
 * 
 *        Additionally, if the pairong parameters change or the system becomes non-connectable,
 *        it sets `pairo.connection = 0` to reflect the disconnection.
 */
void update_thread()
{
    static time_t last_cache_cleanup = 0;
    static int stale_check_counter = 0;
    static int speed_check_counter = 0;
    static int loop_counter = 0;
    
    while (running)
    {
        bool updated = get_pair_conf();
        isconnectable = cable_is_pluged();
        if (updated || !isconnectable) {
            pairo.connection = 0;
            pairo_changed = true;  // notify other threads
        }

        get_relay_cfg();
        
        // email_notification();
        
        // Check for stale connectors every 2 seconds (4 loops * 500ms = 2 seconds)
        stale_check_counter++;
        if (stale_check_counter >= 4) {
            stale_check_counter = 0;
            check_stale_connectors();
            // handle_connection_alarm();
        }
        
        
        // Check for port speed every 50 seconds (100 loops * 500ms = 50 seconds)
        // speed_check_counter++;
        // if (speed_check_counter >= 100) {
        //     speed_check_counter = 0;
        //     scan_and_update_speeds();
        // }
        
        // Clean up connector cache every 5 minutes (600 loops * 0.5 seconds = 300 seconds)
        loop_counter++;
        if (loop_counter >= 600) {  // 600 * 0.5 seconds = 300 seconds (5 minutes)
            loop_counter = 0;
            cleanup_connector_cache();
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

//=============================================================================
// CLE Function Implementations
//=============================================================================

// Track last time we checked which outputs use CLE
static time_t g_last_output_check_time = 0;
static std::mutex g_output_check_mutex;
static const int OUTPUT_CHECK_INTERVAL = 30; // Check every 30 seconds

/**
 * @brief Evaluate a single condition against the JSON payload
 */
bool CleCondition::evaluate(const json& payload) const {
    dbg_printf("CLE: Evaluating condition - field='%s', op='%s', value='%s', type='%s'\n", 
               field_path.c_str(), op.c_str(), value.c_str(), data_type.c_str());
    
    try {
        // Handle nested JSON paths (e.g., "sensor.temperature" or "data.values[0]")
        std::string json_ptr_path = "/";
        for (char c : field_path) {
            if (c == '.') {
                json_ptr_path += '/';
            } else {
                json_ptr_path += c;
            }
        }
        
        dbg_printf("CLE: Converted JSON path '%s' -> '%s'\n", 
                   field_path.c_str(), json_ptr_path.c_str());
        
        json::json_pointer ptr(json_ptr_path);
        
        if (!payload.contains(ptr)) {
            dbg_printf("CLE: Field '%s' not found in JSON payload\n", field_path.c_str());
            dbg_printf("CLE: Available JSON fields: ");
            for (auto& [key, _] : payload.items()) {
                dbg_printf("%s ", key.c_str());
            }
            dbg_printf("\n");
            return false;
        }
        
        json field_value = payload.at(ptr);
        dbg_printf("CLE: Retrieved field value: %s (type: %s)\n", 
                   field_value.dump().c_str(), field_value.type_name());
        
        if (data_type == "number") {
            if (!field_value.is_number()) {
                dbg_printf("CLE: Type mismatch - Field '%s' expected number but got %s (value: %s)\n", 
                          field_path.c_str(), field_value.type_name(), field_value.dump().c_str());
                return false;
            }
            
            double field_num = field_value.get<double>();
            double compare_num = std::stod(value);
            
            dbg_printf("CLE: Comparing numbers: %.6f %s %.6f\n", 
                       field_num, op.c_str(), compare_num);
            
            bool result = false;
            if (op == ">") result = field_num > compare_num;
            else if (op == ">=") result = field_num >= compare_num;
            else if (op == "<") result = field_num < compare_num;
            else if (op == "<=") result = field_num <= compare_num;
            else if (op == "==") result = field_num == compare_num;
            else if (op == "!=") result = field_num != compare_num;
            else {
                dbg_printf("CLE: Unknown numeric operator '%s'\n", op.c_str());
                return false;
            }
            
            dbg_printf("CLE: Numeric evaluation result: %s\n", result ? "true" : "false");
            return result;
            
        } else if (data_type == "string") {
            if (!field_value.is_string()) {
                dbg_printf("CLE: Type mismatch - Field '%s' expected string but got %s (value: %s)\n", 
                          field_path.c_str(), field_value.type_name(), field_value.dump().c_str());
                return false;
            }
            
            std::string field_str = field_value.get<std::string>();
            dbg_printf("CLE: Comparing strings: '%s' %s '%s'\n", 
                       field_str.c_str(), op.c_str(), value.c_str());
            
            bool result = false;
            if (op == "==") result = field_str == value;
            else if (op == "!=") result = field_str != value;
            else if (op == "contains") {
                result = field_str.find(value) != std::string::npos;
                dbg_printf("CLE: String contains check - searching for '%s' in '%s': %s\n", 
                           value.c_str(), field_str.c_str(), result ? "found" : "not found");
            }
            else if (op == "starts_with") {
                result = field_str.rfind(value, 0) == 0;
                dbg_printf("CLE: String starts_with check - '%s' %s with '%s': %s\n", 
                           field_str.c_str(), result ? "starts" : "does not start", value.c_str());
            }
            else if (op == "ends_with") {
                result = field_str.length() >= value.length() &&
                       field_str.compare(field_str.length() - value.length(), 
                                        value.length(), value) == 0;
                dbg_printf("CLE: String ends_with check - '%s' %s with '%s': %s\n", 
                           field_str.c_str(), result ? "ends" : "does not end", value.c_str());
            }
            else {
                dbg_printf("CLE: Unknown string operator '%s'\n", op.c_str());
                return false;
            }
            
            dbg_printf("CLE: String evaluation result: %s\n", result ? "true" : "false");
            return result;
                                        
        } else if (data_type == "boolean") {
            if (!field_value.is_boolean()) {
                dbg_printf("CLE: Type mismatch - Field '%s' expected boolean but got %s (value: %s)\n", 
                          field_path.c_str(), field_value.type_name(), field_value.dump().c_str());
                return false;
            }
            
            bool field_bool = field_value.get<bool>();
            bool compare_bool = (value == "true" || value == "1");
            
            dbg_printf("CLE: Comparing booleans: %s %s %s\n", 
                       field_bool ? "true" : "false", 
                       op.c_str(), 
                       compare_bool ? "true" : "false");
            
            bool result = false;
            if (op == "==") result = field_bool == compare_bool;
            else if (op == "!=") result = field_bool != compare_bool;
            else {
                dbg_printf("CLE: Unknown boolean operator '%s'\n", op.c_str());
                return false;
            }
            
            dbg_printf("CLE: Boolean evaluation result: %s\n", result ? "true" : "false");
            return result;
        } else {
            dbg_printf("CLE: Unknown data type '%s' for field '%s'\n", 
                       data_type.c_str(), field_path.c_str());
        }
        
    } catch (const json::out_of_range& e) {
        dbg_printf("CLE: Path error - Field path '%s' not found in JSON (exception: %s)\n", 
                   field_path.c_str(), e.what());
        dbg_printf("CLE: Full JSON payload: %s\n", payload.dump().c_str());
        return false;
    } catch (const std::invalid_argument& e) {
        dbg_printf("CLE: Invalid argument - Failed to convert value '%s' to number for field '%s': %s\n", 
                   value.c_str(), field_path.c_str(), e.what());
        return false;
    } catch (const std::out_of_range& e) {
        dbg_printf("CLE: Out of range - Numeric value '%s' out of range for field '%s': %s\n", 
                   value.c_str(), field_path.c_str(), e.what());
        return false;
    } catch (const json::parse_error& e) {
        dbg_printf("CLE: JSON parse error - Failed to parse field '%s': %s\n", 
                   field_path.c_str(), e.what());
        return false;
    } catch (const std::exception& e) {
        dbg_printf("CLE: Unexpected error evaluating condition field='%s', op='%s', value='%s': %s\n", 
                   field_path.c_str(), op.c_str(), value.c_str(), e.what());
        return false;
    }
    
    dbg_printf("CLE: Reached end of evaluation without returning - this should not happen\n");
    return false;
}

/**
 * @brief Check if cooldown period has expired
 */
bool CleRule::isCooldownExpired(time_t now) const {
    if (cooldown_seconds == 0) return true;
    return (now - last_triggered_at) >= cooldown_seconds;
}

/**
 * @brief Evaluate all conditions for this rule
 */
bool CleRule::evaluateConditions(const json& payload) const {
    if (conditions.empty()) return true;
    
    bool result = (logic_operator == "OR") ? false : true;
    
    for (const auto& condition : conditions) {
        bool cond_result = condition.evaluate(payload);
        
        if (logic_operator == "AND") {
            result = result && cond_result;
            if (!result) break;
        } else if (logic_operator == "OR") {
            result = result || cond_result;
            if (result) break;
        } else if (logic_operator == "XOR") {
            result = result != cond_result;
        }
    }
    return result;
}

/**
 * @brief Set output status in database and hardware
 */
void CleRule::setOutputStatus(MYSQL* mysql, int status) const {
    if (!mysql) return;
    
    int db_output_id = output_id;  // Convert to 1-based for database
    dbg_printf("CLE: setOutputStatus - output %d (DB ID: %d) status to %d\n", 
               output_id + 1, db_output_id  +1, status);
    
    char query[512];
    snprintf(query, sizeof(query), 
            "UPDATE output SET status = %d WHERE id = %d", status, db_output_id); 
    
    if (mysql_query(mysql, query) == 0) {
        dbg_printf("CLE: Successfully updated output %d status to %d\n", output_id + 1, status);
    } else {
        dbg_printf("CLE: Failed to update output %d status: %s\n", output_id + 1, mysql_error(mysql));
        return;
    }
    
    // Update hardware GPIOs if within range
    if (output_id >= 0 && output_id < GPIO_MAXNUM_OUTPUT) {
        gpio_set_level(gpio_led_s[output_id], status);
        gpio_set_level(gpio_out_s[output_id], status);
        dbg_printf("CLE: Updated GPIO for output %d to %d\n", output_id + 1, status);
    }
    
    // Log event
    snprintf(query, sizeof(query), 
            "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d action %s on output %d (value: %d)')",
            id, action.c_str(), output_id + 1, status);
    mysql_query(mysql, query);
    
    // Trim event log to last 150 entries
    mysql_query(mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
}

/**
 * @brief Toggle output status in database and hardware
 */
void CleRule::toggleOutput(MYSQL* mysql) const {
    if (!mysql) return;
    
    int db_output_id = output_id;  // Convert to 1-based for database
    
    char select_query[256];
    snprintf(select_query, sizeof(select_query), 
            "SELECT status FROM output WHERE id = %d", db_output_id);  
    
    int new_status = 0;
    if (mysql_query(mysql, select_query) == 0) {
        MYSQL_RES* res = mysql_store_result(mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                int current = atoi(row[0]);
                new_status = current ? 0 : 1;
                dbg_printf("CLE: Toggling output %d from %d to %d\n", output_id + 1, current, new_status);
            }
            mysql_free_result(res);
        }
    }
    
    char query[512];
    snprintf(query, sizeof(query), 
            "UPDATE output SET status = %d WHERE id = %d", new_status, db_output_id);
    
    if (mysql_query(mysql, query) == 0) {
        dbg_printf("CLE: Successfully toggled output %d to %d\n", output_id + 1, new_status);
    } else {
        dbg_printf("CLE: Failed to toggle output %d: %s\n", output_id + 1, mysql_error(mysql));
        return;
    }
    
    if (output_id >= 0 && output_id < GPIO_MAXNUM_OUTPUT) {
        gpio_set_level(gpio_led_s[output_id], new_status);
        gpio_set_level(gpio_out_s[output_id], new_status);
        dbg_printf("CLE: Updated GPIO for output %d to %d\n", output_id + 1, new_status);
    }
    
    snprintf(query, sizeof(query), 
            "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d action toggle on output %d (new status: %d)')",
            id, output_id + 1, new_status);
    mysql_query(mysql, query);
    
    mysql_query(mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
}

/**
 * @brief Execute the rule's action on the output relay
 */
void CleRule::executeAction() const {
    dbg_printf("CLE: Executing action for Rule ID %d on Output ID %d: %s", 
               id, output_id + 1, action.c_str());
    
    if (!action_value.empty()) {
        dbg_printf(" with value: %s seconds", action_value.c_str());
    }
    dbg_printf("\n");
    
    // Validate output_id
    if (output_id < 0 || output_id >= GPIO_MAXNUM_OUTPUT) {
        dbg_printf("CLE: ERROR - Invalid output_id %d for rule %d\n", output_id, id);
        return;
    }
    
    // Capture all needed data by VALUE (not by reference)
    int rule_id = this->id;
    int output_id_copy = this->output_id;
    std::string action_copy = this->action;
    std::string action_value_copy = this->action_value;
    
    std::thread([rule_id, output_id_copy, action_copy, action_value_copy]() {
        MYSQL mysql;
        mysql_init(&mysql);
        
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            dbg_printf("CLE: Failed to connect to database for action execution\n");
            mysql_close(&mysql);
            return;
        }
        
        float delaySeconds = 0.0f;
        if (!action_value_copy.empty()) {
            try {
                delaySeconds = std::stof(action_value_copy);
            } catch (const std::exception& e) {
                dbg_printf("CLE: Invalid action value '%s': %s\n", action_value_copy.c_str(), e.what());
                mysql_close(&mysql);
                return;
            }
        }
        
        int db_output_id = output_id_copy;
        
        // Use a mutex to prevent concurrent access to the same output
        static std::mutex output_mutexes[GPIO_MAXNUM_OUTPUT];
        std::lock_guard<std::mutex> lock(output_mutexes[output_id_copy]);
        
        if (action_copy == "activate") {
            if (delaySeconds > 0) {
                dbg_printf("CLE: Waiting %.1f seconds before activating output %d\n", delaySeconds, db_output_id);
                std::this_thread::sleep_for(std::chrono::milliseconds((int)(delaySeconds * 1000)));
            }
            
            char query[512];
            snprintf(query, sizeof(query), 
                    "UPDATE output SET status = 1 WHERE id = %d", db_output_id);
            mysql_query(&mysql, query);
            
            if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                gpio_set_level(gpio_led_s[output_id_copy], 1);
                gpio_set_level(gpio_out_s[output_id_copy], 1);
                dbg_printf("CLE: Activated output %d\n", db_output_id);
            }
            
            snprintf(query, sizeof(query), 
                    "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d activate on output %d')",
                    rule_id, db_output_id + 1);
            mysql_query(&mysql, query);
            
        } else if (action_copy == "deactivate") {
            if (delaySeconds > 0) {
                dbg_printf("CLE: Waiting %.1f seconds before deactivating output %d\n", delaySeconds, db_output_id);
                std::this_thread::sleep_for(std::chrono::milliseconds((int)(delaySeconds * 1000)));
            }
            
            char query[512];
            snprintf(query, sizeof(query), 
                    "UPDATE output SET status = 0 WHERE id = %d", db_output_id);
            mysql_query(&mysql, query);
            
            if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                gpio_set_level(gpio_led_s[output_id_copy], 0);
                gpio_set_level(gpio_out_s[output_id_copy], 0);
                dbg_printf("CLE: Deactivated output %d\n", db_output_id);
            }
            
            snprintf(query, sizeof(query), 
                    "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d deactivate on output %d')",
                    rule_id, db_output_id + 1);
            mysql_query(&mysql, query);
            
        } else if (action_copy == "toggle") {
            if (delaySeconds > 0) {
                dbg_printf("CLE: Waiting %.1f seconds before toggling output %d\n", delaySeconds, db_output_id + 1);
                std::this_thread::sleep_for(std::chrono::milliseconds((int)(delaySeconds * 1000)));
            }
            
            char select_query[256];
            snprintf(select_query, sizeof(select_query), 
                    "SELECT status FROM output WHERE id = %d", db_output_id);
            
            int new_status = 0;
            if (mysql_query(&mysql, select_query) == 0) {
                MYSQL_RES* res = mysql_store_result(&mysql);
                if (res) {
                    MYSQL_ROW row = mysql_fetch_row(res);
                    if (row && row[0]) {
                        int current = atoi(row[0]);
                        new_status = current ? 0 : 1;
                    }
                    mysql_free_result(res);
                }
            }
            
            char query[512];
            snprintf(query, sizeof(query), 
                    "UPDATE output SET status = %d WHERE id = %d", new_status, db_output_id);
            mysql_query(&mysql, query);
            
            if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                gpio_set_level(gpio_led_s[output_id_copy], new_status);
                gpio_set_level(gpio_out_s[output_id_copy], new_status);
                dbg_printf("CLE: Toggled output %d to %d\n", db_output_id + 1, new_status);
            }
            
            snprintf(query, sizeof(query), 
                    "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d toggle on output %d (new status: %d)')",
                    rule_id, db_output_id  + 1, new_status);
            mysql_query(&mysql, query);
            
        } else if (action_copy == "pulse_on") {
            if (delaySeconds <= 0) {
                dbg_printf("CLE: Invalid pulse duration for output %d\n", db_output_id + 1);
                mysql_close(&mysql);
                return;
            }
            
            dbg_printf("CLE: Pulse ON output %d for %.1f seconds\n", db_output_id + 1, delaySeconds);
            
            char query[512];
            snprintf(query, sizeof(query), 
                    "UPDATE output SET status = 1 WHERE id = %d", db_output_id);
            mysql_query(&mysql, query);
            
            if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                gpio_set_level(gpio_led_s[output_id_copy], 1);
                gpio_set_level(gpio_out_s[output_id_copy], 1);
            }
            
            mysql_close(&mysql);
            
            std::thread([output_id_copy, db_output_id, duration = delaySeconds, rule_id]() {
                std::this_thread::sleep_for(std::chrono::milliseconds((int)(duration * 1000)));
                
                MYSQL mysql2;
                mysql_init(&mysql2);
                if (mysql_real_connect(&mysql2, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                    char query[512];
                    snprintf(query, sizeof(query), 
                            "UPDATE output SET status = 0 WHERE id = %d", db_output_id);
                    mysql_query(&mysql2, query);
                    
                    if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                        gpio_set_level(gpio_led_s[output_id_copy], 0);
                        gpio_set_level(gpio_out_s[output_id_copy], 0);
                    }
                    
                    snprintf(query, sizeof(query), 
                            "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d pulse_on completed on output %d (duration: %.1fs)')",
                            rule_id, db_output_id + 1, duration);
                    mysql_query(&mysql2, query);
                    mysql_query(&mysql2, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
                    
                    dbg_printf("CLE: Pulse_ON completed for output %d\n", db_output_id);
                    mysql_close(&mysql2);
                }
            }).detach();
            return;
            
        } else if (action_copy == "pulse_off") {
            if (delaySeconds <= 0) {
                dbg_printf("CLE: Invalid pulse duration for output %d\n", db_output_id + 1);
                mysql_close(&mysql);
                return;
            }
            
            dbg_printf("CLE: Pulse OFF output %d for %.1f seconds\n", db_output_id, delaySeconds);
            
            char query[512];
            snprintf(query, sizeof(query), 
                    "UPDATE output SET status = 0 WHERE id = %d", db_output_id);
            mysql_query(&mysql, query);
            
            if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                gpio_set_level(gpio_led_s[output_id_copy], 0);
                gpio_set_level(gpio_out_s[output_id_copy], 0);
            }
            
            mysql_close(&mysql);
            
            std::thread([output_id_copy, db_output_id, duration = delaySeconds, rule_id]() {
                std::this_thread::sleep_for(std::chrono::milliseconds((int)(duration * 1000)));
                
                MYSQL mysql2;
                mysql_init(&mysql2);
                if (mysql_real_connect(&mysql2, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                    char query[512];
                    snprintf(query, sizeof(query), 
                            "UPDATE output SET status = 1 WHERE id = %d", db_output_id);
                    mysql_query(&mysql2, query);
                    
                    if (output_id_copy >= 0 && output_id_copy < GPIO_MAXNUM_OUTPUT) {
                        gpio_set_level(gpio_led_s[output_id_copy], 1);
                        gpio_set_level(gpio_out_s[output_id_copy], 1);
                    }
                    
                    snprintf(query, sizeof(query), 
                            "INSERT INTO event_log(log_text) VALUES('CLE: Rule %d pulse_off completed on output %d (duration: %.1fs)')",
                            rule_id, db_output_id + 1, duration);
                    mysql_query(&mysql2, query);
                    mysql_query(&mysql2, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
                    
                    dbg_printf("CLE: Pulse_OFF completed for output %d\n", db_output_id + 1);
                    mysql_close(&mysql2);
                }
            }).detach();
            return;
        }
        
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
        mysql_close(&mysql);
        
    }).detach();
}

/**
 * @brief Check if any output uses CLE control method (8)
 */
bool hasAnyCleOutput(void) {
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        if (relaycfg.control[i] == METHOD_CLE) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Check if a specific output uses CLE control method (8)
 */
bool isOutputUsingCLE(int output_id) {
    if (output_id < 0 || output_id >= GPIO_MAXNUM_OUTPUT) {
        return false;
    }
    return (relaycfg.control[output_id] == METHOD_CLE);
}

/**
 * @brief Load all CLE rules from database directly (no cache)
 */
bool loadAllCleRulesFromDB(std::vector<CleRule>& rules) {
    dbg_printf("CLE: Loading rules from database...\n");
    
    MYSQL mysql;
    mysql_init(&mysql);
    
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        dbg_printf("CLE: Failed to connect to database for loading rules\n");
        mysql_close(&mysql);
        return false;
    }
    
    rules.clear();
    
    const char* query = 
        "SELECT r.id, r.output_id, r.source_protocol, r.logic_operator, "
        "r.action, r.action_value, r.priority, r.is_enabled, r.cooldown_seconds, "
        "UNIX_TIMESTAMP(r.last_triggered_at) as last_triggered, "
        "c.id as condition_id, c.protocol, c.field_path, c.operator, "
        "c.value, c.data_type "
        "FROM cle_rules r "
        "LEFT JOIN cle_conditions c ON r.id = c.rule_id "
        "WHERE r.is_enabled = 1 "
        "ORDER BY r.priority DESC, r.id";
    
    if (mysql_query(&mysql, query) != 0) {
        dbg_printf("CLE: Failed to query rules: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(&mysql);
    if (!res) {
        dbg_printf("CLE: No results from rules query\n");
        mysql_close(&mysql);
        return false;
    }
    
    MYSQL_ROW row;
    int current_rule_id = -1;
    CleRule* current_rule = nullptr;
    int rules_loaded = 0;
    
    while ((row = mysql_fetch_row(res))) {
        int rule_id = row[0] ? atoi(row[0]) : 0;
        
        if (rule_id != current_rule_id) {
            if (current_rule) {
                rules.push_back(*current_rule);
                delete current_rule;
                rules_loaded++;
            }
            
            current_rule = new CleRule();
            current_rule->id = rule_id;
            current_rule->output_id = row[1] ? atoi(row[1]) : 0;
            if (current_rule->output_id > 0) {
                current_rule->output_id -= 1;  // Convert to 0-based
            }
            current_rule->source_protocol = row[2] ? row[2] : "";
            current_rule->logic_operator = row[3] ? row[3] : "AND";
            current_rule->action = row[4] ? row[4] : "";
            current_rule->action_value = row[5] ? row[5] : "";
            current_rule->priority = row[6] ? atoi(row[6]) : 0;
            current_rule->is_enabled = row[7] ? atoi(row[7]) : 1;
            current_rule->cooldown_seconds = row[8] ? atoi(row[8]) : 0;
            current_rule->last_triggered_at = row[9] ? (time_t)atol(row[9]) : 0;
            
            current_rule_id = rule_id;
        }
        
        if (row[10] && row[10][0] != '\0') {
            CleCondition condition;
            condition.id = atoi(row[10]);
            condition.rule_id = rule_id;
            condition.protocol = row[11] ? row[11] : "";
            condition.field_path = row[12] ? row[12] : "";
            condition.op = row[13] ? row[13] : "";
            condition.value = row[14] ? row[14] : "";
            condition.data_type = row[15] ? row[15] : "number";
            
            current_rule->conditions.push_back(condition);
        }
    }
    
    if (current_rule) {
        rules.push_back(*current_rule);
        delete current_rule;
        rules_loaded++;
    }
    
    mysql_free_result(res);
    mysql_close(&mysql);
    
    dbg_printf("CLE: Loaded %d rules from database\n", rules_loaded);
    return rules_loaded > 0;
}

/**
 * @brief Update the last_triggered timestamp for a rule
 */
void update_rule_triggered_time(int rule_id) {
    MYSQL mysql;
    mysql_init(&mysql);
    
    if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        char query[256];
        snprintf(query, sizeof(query),
                "UPDATE cle_rules SET last_triggered_at = NOW() WHERE id = %d",
                rule_id);
        if (mysql_query(&mysql, query) == 0) {
            dbg_printf("CLE: Updated last_triggered for rule %d\n", rule_id);
        }
        mysql_close(&mysql);
    }
}

/**
 * @brief Mark a message as processed in the database
 */
void mark_message_processed(int message_id) {
    MYSQL mysql;
    mysql_init(&mysql);
    
    if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        char query[256];
        snprintf(query, sizeof(query),
                "UPDATE cle_incoming_messages SET processed = 1 WHERE id = %d",
                message_id);
        if (mysql_query(&mysql, query) == 0) {
            dbg_printf("CLE: Marked message %d as processed\n", message_id);
        } else {
            dbg_printf("CLE: Failed to mark message %d as processed: %s\n", 
                      message_id, mysql_error(&mysql));
        }
        mysql_close(&mysql);
    }
}

/**
 * @brief Process unprocessed CLE messages from the database.
 *
 * Only messages that actually trigger at least one rule are marked
 * as processed (processed = 1). Messages that don't match any rule
 * stay unprocessed so they can be re-evaluated if rules change.
 */
void process_cle_messages(void) {
    dbg_printf("CLE: process_cle_messages() called\n");
    
    MYSQL mysql;
    MYSQL_RES* res;
    MYSQL_ROW row;
    
    static bool has_cle_outputs = false;
    static time_t last_cle_check = 0;
    time_t now = time(nullptr);
    
    // Step 1: Check if there is any output method set to METHOD_CLE
    {
        std::lock_guard<std::mutex> lock(g_output_check_mutex);
        if (now - last_cle_check >= OUTPUT_CHECK_INTERVAL) {
            dbg_printf("CLE: Checking for CLE outputs (interval elapsed)\n");
            has_cle_outputs = hasAnyCleOutput();
            last_cle_check = now;
            dbg_printf("CLE: has_cle_outputs = %d\n", has_cle_outputs);
            
            if (!has_cle_outputs) {
                dbg_printf("CLE: No outputs use CLE control method (control=8), skipping processing\n");
            }
        } else {
            dbg_printf("CLE: Using cached has_cle_outputs=%d\n", has_cle_outputs);
        }
    }
    
    // Step 2: if has_cle_outputs == false, just skip the whole process
    if (!has_cle_outputs) {
        dbg_printf("CLE: Exiting early - no CLE outputs\n");
        return;
    }
    
    // Connect to database for messages
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        dbg_printf("CLE: Failed to connect to database for processing\n");
        mysql_close(&mysql);
        return;
    }
    
    // Get unprocessed messages (use processed=0 for production)
    const char* query = "SELECT id, protocol, payload FROM cle_incoming_messages WHERE processed = 0 ORDER BY received_at ASC";
    dbg_printf("CLE: Executing query: %s\n", query);
    
    if (mysql_query(&mysql, query) != 0) {
        dbg_printf("CLE: Failed to query messages: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }
    
    res = mysql_store_result(&mysql);
    if (!res) {
        dbg_printf("CLE: No results from query\n");
        mysql_close(&mysql);
        return;
    }
    
    int message_count = mysql_num_rows(res);
    dbg_printf("CLE: Found %d unprocessed message(s)\n", message_count);
    
    if (message_count == 0) {
        dbg_printf("CLE: No messages to process\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    dbg_printf("CLE: Processing %d message(s)\n", message_count);
    
    // Step 3a: Load ALL rules directly from database (no cache)
    std::vector<CleRule> all_rules;
    if (!loadAllCleRulesFromDB(all_rules)) {
        dbg_printf("CLE: Failed to load rules from database\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    if (all_rules.empty()) {
        dbg_printf("CLE: No rules found in database\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    dbg_printf("CLE: Loaded %zu total rules from database\n", all_rules.size());
    
    // Group rules by output_id and validate which outputs actually use METHOD_CLE
    std::map<int, std::vector<CleRule>> rules_by_output;
    for (const auto& rule : all_rules) {
        if (isOutputUsingCLE(rule.output_id)) {
            rules_by_output[rule.output_id].push_back(rule);
            dbg_printf("CLE: Added rule %d for output %d (uses CLE method)\n", 
                      rule.id, rule.output_id + 1);
        } else {
            dbg_printf("CLE: Skipping rule %d for output %d (does NOT use CLE method)\n", 
                      rule.id, rule.output_id + 1);
        }
    }
    
    if (rules_by_output.empty()) {
        dbg_printf("CLE: No rules found for outputs with METHOD_CLE\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    dbg_printf("CLE: Found rules for %zu outputs that use METHOD_CLE\n", rules_by_output.size());
    
    int msg_processed_count = 0;
    int msg_skipped_count   = 0;
    
    // Step 4: Process each incoming message
    while ((row = mysql_fetch_row(res))) {
        dbg_printf("\nCLE: =========================================\n");
        dbg_printf("CLE: Processing next message (index %d)\n", msg_processed_count + 1);
        
        int msg_id = row[0] ? atoi(row[0]) : 0;
        std::string protocol = row[1] ? row[1] : "";
        std::string payload_str = row[2] ? row[2] : "";
        
        dbg_printf("CLE: Message ID: %d\n", msg_id);
        dbg_printf("CLE: Protocol: '%s'\n", protocol.c_str());
        dbg_printf("CLE: Payload length: %zu bytes\n", payload_str.size());
        dbg_printf("CLE: Payload: %s\n", payload_str.c_str());
        
        if (protocol.empty()) {
            dbg_printf("CLE: Message %d has empty protocol, marking as processed\n", msg_id);
            msg_skipped_count++;
            // mark_message_processed(msg_id);
            continue;
        }
        
        int total_rules_triggered = 0;
        
        try {
            dbg_printf("CLE: Parsing JSON payload\n");
            json payload = json::parse(payload_str);
            dbg_printf("CLE: Payload parsed successfully\n");
            dbg_printf("CLE: Payload content: %s\n", payload.dump().c_str());
            
            time_t now_ts = time(nullptr);
            dbg_printf("CLE: Current timestamp: %ld\n", now_ts);
            
            std::vector<int> triggered_rule_ids;
            
            // Process each output's rules
            for (auto& [output_id, output_rules] : rules_by_output) {
                dbg_printf("\nCLE: ----- Checking Output %d (CLE method) -----\n", output_id + 1);
                dbg_printf("CLE: Output %d has %zu rule(s)\n", output_id + 1, output_rules.size());
                
                for (auto& rule : output_rules) {
                    dbg_printf("\nCLE:   --- Evaluating Rule ID=%d for Output %d ---\n", rule.id, output_id + 1);
                    
                    // Check if rule's source protocol matches
                    if (rule.source_protocol != "any" && rule.source_protocol != protocol) {
                        dbg_printf("CLE:   Rule %d source_protocol '%s' doesn't match message protocol '%s', skipping\n", 
                                  rule.id, rule.source_protocol.c_str(), protocol.c_str());
                        continue;
                    }
                    dbg_printf("CLE:   Rule %d source_protocol '%s' matches\n", rule.id, rule.source_protocol.c_str());
                    
                    if (!rule.is_enabled) {
                        dbg_printf("CLE:   Rule %d is disabled, skipping\n", rule.id);
                        continue;
                    }
                    
                    if (!rule.isCooldownExpired(now_ts)) {
                        time_t remaining = rule.cooldown_seconds - (now_ts - rule.last_triggered_at);
                        dbg_printf("CLE:   Rule %d is in cooldown (remaining: %ld seconds), skipping\n", 
                                  rule.id, remaining);
                        continue;
                    }
                    
                    dbg_printf("CLE:   Rule %d - Logic: %s, Conditions: %zu\n", 
                              rule.id, rule.logic_operator.c_str(), rule.conditions.size());
                    
                    for (size_t ci = 0; ci < rule.conditions.size(); ci++) {
                        dbg_printf("CLE:     Condition %zu: field_path='%s', op='%s', value='%s', data_type='%s'\n",
                                   ci, rule.conditions[ci].field_path.c_str(),
                                   rule.conditions[ci].op.c_str(),
                                   rule.conditions[ci].value.c_str(),
                                   rule.conditions[ci].data_type.c_str());
                    }
                    
                    bool conditions_met = rule.evaluateConditions(payload);
                    dbg_printf("CLE:   Rule %d evaluation result: %s\n", rule.id, conditions_met ? "TRUE" : "FALSE");
                    
                    if (conditions_met) {
                        dbg_printf("CLE:   ✓✓✓ Rule %d conditions MET! Executing action '%s' on output %d\n", 
                                  rule.id, rule.action.c_str(), output_id + 1);
                        
                        rule.executeAction();
                        triggered_rule_ids.push_back(rule.id);
                        total_rules_triggered++;
                    } else {
                        dbg_printf("CLE:   ✗ Rule %d conditions NOT met\n", rule.id);
                    }
                }
            }
            
            // Update last_triggered_at for all triggered rules
            for (int rule_id : triggered_rule_ids) {
                update_rule_triggered_time(rule_id);
            }
            
            if (total_rules_triggered > 0) {
                dbg_printf("\nCLE: ✓ Message %d triggered %d rule(s) total\n", msg_id, total_rules_triggered);
            } else {
                dbg_printf("\nCLE: Message %d did not trigger any rules\n", msg_id);
            }
        } catch (const json::parse_error& e) {
            // JSON parse error: message will be left unprocessed on purpose
            // so you can inspect/fix it manually. Change to `total_rules_triggered = 1`
            // below if you'd rather have malformed messages auto-marked as processed.
            total_rules_triggered = 0;
        } catch (const std::exception& e) {
            dbg_printf("CLE: Error processing message %d: %s\n", msg_id, e.what());
            total_rules_triggered = 0;
        }
        
        // ---------------------------------------------------------------
        // Only mark as processed if at least one rule actually triggered.
        // Otherwise leave processed = 0 so the message can be re-evaluated.
        // ---------------------------------------------------------------
        if (total_rules_triggered > 0) {
            mark_message_processed(msg_id);
            msg_processed_count++;
            dbg_printf("CLE: Message %d marked as processed (triggered %d rule(s))\n",
                       msg_id, total_rules_triggered);
        } else {
            msg_skipped_count++;
            dbg_printf("CLE: Message %d left UNPROCESSED (no rules triggered)\n", msg_id);
        }
        dbg_printf("CLE: =========================================\n");
    }
    
    dbg_printf("\nCLE: ========== PROCESSING SUMMARY ==========\n");
    dbg_printf("CLE: Total messages examined : %d\n", msg_processed_count + msg_skipped_count);
    dbg_printf("CLE: Messages marked processed: %d\n", msg_processed_count);
    dbg_printf("CLE: Messages left unprocessed: %d\n", msg_skipped_count);
    dbg_printf("CLE: ========================================\n");
    
    mysql_free_result(res);
    mysql_close(&mysql);
    dbg_printf("CLE: process_cle_messages() completed\n");
}

/**
 * @brief Background thread that periodically processes CLE messages
 */
void cle_processing_thread(void) {
    dbg_printf("CLE: Processing thread started\n");
    
    while (running) {
        //process_cle_messages();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    dbg_printf("CLE: Processing thread stopped\n");
}

/**
 * @brief Load current output status values from the database.
 *
 * Populates the given array (size GPIO_MAXNUM_OUTPUT) with the
 * `status` column for each output id (0..GPIO_MAXNUM_OUTPUT-1).
 *
 * Any row that is missing or has a NULL/invalid status defaults to 0.
 *
 * @param out_status  Array to fill with current statuses (0/1).
 * @return true on success, false if the DB connection or query failed.
 */
static bool load_output_statuses(int out_status[GPIO_MAXNUM_OUTPUT])
{
    // Default all to 0 first
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; ++i) {
        out_status[i] = 0;
    }

    MYSQL mysql;
    mysql_init(&mysql);

    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                            "smart_db", 3306, NULL, 0))
    {
        dbg_printf("Schedule: Failed to connect to DB to load output statuses: %s\n",
                   mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }

    const char* query = "SELECT id, status FROM output WHERE id >= 0 AND id < 4 ORDER BY id";

    if (mysql_query(&mysql, query) != 0) {
        dbg_printf("Schedule: Failed to query output statuses: %s\n",
                   mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }

    MYSQL_RES* res = mysql_store_result(&mysql);
    if (!res) {
        dbg_printf("Schedule: No result set for output statuses: %s\n",
                   mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        int id     = row[0] ? atoi(row[0]) : -1;
        int status = row[1] ? ((atoi(row[1]) == 1) ? 1 : 0) : 0;

        if (id >= 0 && id < GPIO_MAXNUM_OUTPUT) {
            out_status[id] = status;
        }
    }

    mysql_free_result(res);
    mysql_close(&mysql);

    // Debug: dump what we loaded
    //for (int i = 0; i < GPIO_MAXNUM_OUTPUT; ++i) {
    //    dbg_printf("Schedule: initial last_scheduled_value[%d] = %d\n",
    //               i, out_status[i]);
    //}

    return true;
}

/**
 * @brief Get scheduled relay state (0 = OFF, 1 = ON) based on current time.
 * @param scheduled_values JSON array of schedule items
 * @param fallback Fallback value when no schedule matches
 * @return 0 (OFF) or 1 (ON)
 */
int get_scheduled_value(const nlohmann::json& scheduled_values, int fallback) {
    
    // Normalize fallback to 0/1
    fallback = (fallback == 1) ? 1 : 0;
    
    if (!scheduled_values.is_array() || scheduled_values.empty()) {
        return fallback;
    }
    
    time_t now = time(nullptr);
    struct tm* tm_info = localtime(&now);
    
    // Get current time as minutes since midnight
    int current_minutes = tm_info->tm_hour * 60 + tm_info->tm_min;
    int day_of_week = tm_info->tm_wday;  // 0=Sunday, 1=Monday, ...
    bool is_weekday = (day_of_week >= 1 && day_of_week <= 5);
    bool is_weekend = (day_of_week == 0 || day_of_week == 6);
    
    dbg_printf("Schedule: Current time: %02d:%02d (%d minutes), day: %d\n", 
               tm_info->tm_hour, tm_info->tm_min, current_minutes, day_of_week);
    
    int matched_value = fallback;
    int matched_minutes = -1;
    int priority = -1; // Higher priority for more specific matches
    
    // Static variable to track if this is the first run
    static bool is_first_run = true;
    
    try {
        // Collect schedules that apply today
        std::vector<std::tuple<int, int, int>> today_schedules; // minutes, value, priority
        std::vector<std::tuple<int, int, int>> hourly_schedules; // minute_offset, value, priority
        
        for (const auto& item : scheduled_values) {
            if (item.contains("time") && item.contains("value")) {
                std::string item_time = item["time"].get<std::string>();
                
                // Coerce value to 0/1
                int item_value = 0;
                try {
                    int raw = item["value"].is_number()
                                  ? item["value"].get<int>()
                                  : std::stoi(item["value"].get<std::string>());
                    item_value = (raw == 1) ? 1 : 0;
                } catch (const std::exception&) {
                    item_value = 0;
                }

                std::string days = item.contains("days") ? item["days"].get<std::string>() : "daily";
                
                int hours =0, minutes = 0;
                bool is_hourly = false;
                int item_minutes = 0;
                
                // Check if this is an hourly schedule (format "00:XX")
                if (item_time.length() == 5 && item_time[0] == '0' && item_time[1] == '0' && item_time[2] == ':') {
                    is_hourly = true;
                    hours = 0;
                    minutes = std::stoi(item_time.substr(3));
                    item_minutes = minutes; // Store just the minute offset for hourly
                } else {
                    // Regular schedule format: "HH:MM"
                    if (sscanf(item_time.c_str(), "%d:%d", &hours, &minutes) != 2) {
                        dbg_printf("Invalid time format: %s\n", item_time.c_str());
                        continue;
                    }
                    item_minutes = hours * 60 + minutes;
                }
                
                // Check if this schedule applies to today
                bool applies_today = false;
                int schedule_priority = 0;
                
                if (days == "daily") {
                    applies_today = true;
                    schedule_priority = 1;
                } else if (days == "weekdays") {
                    applies_today = is_weekday;
                    schedule_priority = 2;
                } else if (days == "weekends") {
                    applies_today = is_weekend;
                    schedule_priority = 2;
                } else if (days == "monday") {
                    applies_today = (day_of_week == 1);
                    schedule_priority = 3;
                } else if (days == "tuesday") {
                    applies_today = (day_of_week == 2);
                    schedule_priority = 3;
                } else if (days == "wednesday") {
                    applies_today = (day_of_week == 3);
                    schedule_priority = 3;
                } else if (days == "thursday") {
                    applies_today = (day_of_week == 4);
                    schedule_priority = 3;
                } else if (days == "friday") {
                    applies_today = (day_of_week == 5);
                    schedule_priority = 3;
                } else if (days == "saturday") {
                    applies_today = (day_of_week == 6);
                    schedule_priority = 3;
                } else if (days == "sunday") {
                    applies_today = (day_of_week == 0);
                    schedule_priority = 3;
                } else if (days == "hourly") {
                    applies_today = true;
                    schedule_priority = 1;
                }
                
                if (applies_today) {
                    if (is_hourly || days == "hourly") {
                        hourly_schedules.push_back({minutes, item_value, schedule_priority + 10});
                    } else {
                        today_schedules.push_back({item_minutes, item_value, schedule_priority});
                    }
                }
            }
        }
        
        // Handle regular (non-hourly) schedules
        if (!today_schedules.empty()) {
            // Sort by priority (higher priority first), then by time
            std::sort(today_schedules.begin(), today_schedules.end(),
                [](const auto& a, const auto& b) {
                    int priority_a = std::get<2>(a);
                    int priority_b = std::get<2>(b);
                    int minutes_a = std::get<0>(a);
                    int minutes_b = std::get<0>(b);
                    
                    if (priority_a != priority_b) return priority_a > priority_b;
                    return minutes_a < minutes_b;
                });
            
            // Find the most recent schedule that has passed
            for (const auto& schedule : today_schedules) {
                int item_minutes = std::get<0>(schedule);
                int item_value = std::get<1>(schedule);
                int item_priority = std::get<2>(schedule);
                
                if (item_minutes <= current_minutes) {
                    // Schedule has passed - use the most recent one (highest minutes)
                    if (item_priority > priority || 
                        (item_priority == priority && item_minutes > matched_minutes)) {
                        matched_value = item_value;
                        matched_minutes = item_minutes;
                        priority = item_priority;
                    }
                }
            }
            
            // If NO schedule has passed yet today
            if (matched_minutes == -1 && priority == -1) {
                // On first run, set to 0
                if (is_first_run) {
                    matched_value = 0.0f;
                    matched_minutes = current_minutes;
                    priority = 0;
                    dbg_printf("First run - no schedule passed, setting to 0\n");
                } else {
                    // Use the LAST schedule from yesterday
                    int last_minutes = -1;
                    int last_value = fallback;
                    int last_priority = -1;
                    
                    for (const auto& schedule : today_schedules) {
                        int item_minutes = std::get<0>(schedule);
                        int item_value = std::get<1>(schedule);
                        int item_priority = std::get<2>(schedule);
                        
                        if (item_minutes > last_minutes ||
                            (item_minutes == last_minutes && item_priority > last_priority)) {
                            last_minutes = item_minutes;
                            last_value = item_value;
                            last_priority = item_priority;
                        }
                    }
                    
                    if (last_minutes != -1) {
                        matched_value = last_value;
                        matched_minutes = last_minutes;
                        priority = last_priority;
                        dbg_printf("No schedule passed today, using LAST schedule from yesterday: %02d:%02d\n",
                                   matched_minutes / 60, matched_minutes % 60);
                    }
                }
            }
        }
        
        // Handle hourly schedules
        if (!hourly_schedules.empty()) {
            // Sort hourly schedules by minute offset
            std::sort(hourly_schedules.begin(), hourly_schedules.end(),
                [](const auto& a, const auto& b) {
                    return std::get<0>(a) < std::get<0>(b);
                });
            
            int current_minute = tm_info->tm_min;
            int best_hourly_minute = -1;
            int best_hourly_value = fallback;
            int best_hourly_priority = -1;
            
            // Find the most recent hourly schedule that has passed
            for (const auto& schedule : hourly_schedules) {
                int minute_offset = std::get<0>(schedule);
                int item_value = std::get<1>(schedule);
                int item_priority = std::get<2>(schedule);
                
                if (minute_offset <= current_minute) {
                    // This schedule has passed in the current hour
                    // Use the most recent one (highest minute offset)
                    if (item_priority > best_hourly_priority ||
                        (item_priority == best_hourly_priority && minute_offset > best_hourly_minute)) {
                        best_hourly_minute = minute_offset;
                        best_hourly_value = item_value;
                        best_hourly_priority = item_priority;
                    }
                }
            }
            
            // If NO hourly schedule has passed yet this hour
            if (best_hourly_minute == -1 && !hourly_schedules.empty()) {
                // On first run, set to 0
                if (is_first_run) {
                    best_hourly_minute = current_minute;
                    best_hourly_value = 0;
                    best_hourly_priority = 0;
                    dbg_printf("First run - no hourly schedule passed, setting to 0\n");
                } else {
                    // Use the LAST one from previous hour
                    int last_minute = -1;
                    int last_value = fallback;
                    int last_priority = -1;
                    
                    for (const auto& schedule : hourly_schedules) {
                        int minute_offset = std::get<0>(schedule);
                        int item_value = std::get<1>(schedule);
                        int item_priority = std::get<2>(schedule);
                        
                        if (minute_offset > last_minute ||
                            (minute_offset == last_minute && item_priority > last_priority)) {
                            last_minute = minute_offset;
                            last_value = item_value;
                            last_priority = item_priority;
                        }
                    }
                    
                    if (last_minute != -1) {
                        best_hourly_minute = last_minute;
                        best_hourly_value = last_value;
                        best_hourly_priority = last_priority;
                        dbg_printf("Hourly: No schedule passed this hour, using LAST from previous hour: minute %02d\n", 
                                   last_minute);
                    }
                }
            }
            
            // Compare hourly match with regular schedule match
            if (best_hourly_minute != -1) {
                int hourly_absolute_minutes = tm_info->tm_hour * 60 + best_hourly_minute;
                
                // Use hourly if: no regular match, or hourly has higher priority,
                // or same priority but hourly is more recent
                if (priority == -1 || 
                    best_hourly_priority > priority ||
                    (best_hourly_priority == priority && hourly_absolute_minutes > matched_minutes)) {
                    matched_value = best_hourly_value;
                    matched_minutes = hourly_absolute_minutes;
                    priority = best_hourly_priority;
                    dbg_printf("Hourly schedule selected - minute: %02d, value: %d\n", 
                               best_hourly_minute, matched_value);
                }
            }
        }
        
        // Mark that first run is complete
        is_first_run = false;
        
        if (matched_minutes != -1) {
            dbg_printf("Final schedule - time: %02d:%02d, value: %d\n", 
                       matched_minutes / 60, matched_minutes % 60, matched_value);
        } else {
            dbg_printf("No schedules found for today\n");
            return fallback;
        }
        
    } catch (const std::exception& e) {
        dbg_printf("Error parsing scheduled values: %s\n", e.what());
        return fallback;
    }
    
    return matched_value;
}



/**
 * @brief Thread function to process scheduled values for outputs
 * 
 * This thread runs in the background and periodically checks alloutputs
 * that have source == METHOD_SCHEDULE (9). If the current time matches a schedule,
 * it updates the output value.
 */
void schudule_output_thread(void)
{
    int last_scheduled_value[GPIO_MAXNUM_OUTPUT];
    
    // Seed from the DB so we don't fight a state we didn't set.
    // (If the DB is unreachable at startup, fall back to all-zero.)
    if (!load_output_statuses(last_scheduled_value)) {
        dbg_printf("Schedule: Could not load initial output statuses — "
                   "defaulting all channels to 0\n");
        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; ++i) {
            last_scheduled_value[i] = 0;
        }
    }
    
    dbg_printf("Schedule: Schedule processing thread started\n");
    
    // Use a steady clock for consistent interval timing
    const auto update_interval = std::chrono::seconds(1); // Check every 2 seconds
    
    while (running) {
        auto start_time = std::chrono::steady_clock::now();
        
        // Process all analog outputs
        for (int ch = 0; ch < GPIO_MAXNUM_OUTPUT; ch++) {
            // Check if this output uses schedule mode (source == 9)
            if (relaycfg.control[ch] != METHOD_SCHEDULE) {
                continue;
            }
            
            // Get the current scheduled value
            int scheduled_value = get_scheduled_value(relaycfg.scheduled_values[ch], 
                                                        relaycfg.schedule_fallback[ch]);
            // Only act when the scheduled state actually changed
            if (scheduled_value != last_scheduled_value[ch])
            {
                // Remember the last applied state for this channel
                last_scheduled_value[ch] = scheduled_value;
            
                MYSQL mysql;
                mysql_init(&mysql);
            
                if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                                       "smart_db", 3306, NULL, 0))
                {
                    // ---- 1) Update the output row ----
                    char query[512];
            
                    // Store the new status (0 or 1)
                    snprintf(query, sizeof(query),
                             "UPDATE output SET status = %d WHERE id = %d",
                             scheduled_value, ch);
                    if (mysql_query(&mysql, query) != 0) {
                        dbg_printf("Schedule: Failed to update output %d: %s\n",
                                   ch + 1, mysql_error(&mysql));
                    }
            
                    // ---- 2) Drive the GPIO pins ----
                    gpio_set_level(gpio_led_s[ch], scheduled_value);
                    gpio_set_level(gpio_out_s[ch], scheduled_value);
            
                    // ---- 3) Event log ----
                    snprintf(query, sizeof(query),
                             "INSERT INTO event_log (log_text) "
                             "VALUES ('Scheduled: Output %d turned %s')",
                             ch + 1,
                             scheduled_value ? "ON" : "OFF");
                    mysql_query(&mysql, query);
            
                    // ---- 5) Trim event log (keep last 150 entries) ----
                    mysql_query(&mysql,
                                "DELETE FROM event_log "
                                "WHERE id NOT IN ("
                                "  SELECT id FROM ("
                                "    SELECT id FROM event_log ORDER BY id DESC LIMIT 150"
                                "  ) AS keep"
                                ")");
            
                    mysql_close(&mysql);
                }
                else
                {
                    dbg_printf("Schedule: Failed to connect to database: %s\n",
                               mysql_error(&mysql));
                    mysql_close(&mysql);
                }
            }
        }
        
        // Calculate time spent and sleep for the remainder of the interval
        auto end_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        if (elapsed < update_interval) {
            std::this_thread::sleep_for(update_interval - elapsed);
        } 
    }
    
    dbg_printf("CLE: Schedule processing thread stopped\n");
}


void manual_control_output_thread(void)
{
    int last_output_value[GPIO_MAXNUM_OUTPUT];
    
    // Seed from the DB so we don't fight a state we didn't set.
    // (If the DB is unreachable at startup, fall back to all-zero.)
    if (!load_output_statuses(last_output_value)) {
        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; ++i) {
            last_output_value[i] = 0;
        }
    }
    
    // Use a steady clock for consistent interval timing
    const auto update_interval = std::chrono::seconds(1); // Check every 2 seconds
    
    while (running) {
        auto start_time = std::chrono::steady_clock::now();
        
        // Process all analog outputs
        for (int ch = 0; ch < GPIO_MAXNUM_OUTPUT; ch++) {
            // Check if this output uses schedule mode (source == 9)
            if (relaycfg.control[ch] > METHOD_MANUAL_ON) {
                continue;
            }
            
            if (relaycfg.control[ch] != last_output_value[ch])
            {
                MYSQL mysql;
                mysql_init(&mysql);
            
                if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                                       "smart_db", 3306, NULL, 0))
                {
                    last_output_value[ch] = relaycfg.control[ch];
                    gpio_set_level(gpio_led_s[ch], relaycfg.control[ch]);
                    gpio_set_level(gpio_out_s[ch], relaycfg.control[ch]);
                    
                    // ---- 1) Update the output row ----
                    char query[512];
                    
                    // Store the new status (0 or 1)
                    snprintf(query, sizeof(query),
                             "UPDATE output SET status = %d WHERE id = %d",
                             relaycfg.control[ch], ch);
                    mysql_query(&mysql, query);
                    
                    // ---- 3) Event log ----
                    snprintf(query, sizeof(query),
                             "INSERT INTO event_log (log_text) "
                             "VALUES ('Manually set output %d to %s')",
                             ch + 1,
                             relaycfg.control[ch] ? "ON" : "OFF");
                    mysql_query(&mysql, query);
                    
                    // ---- 5) Trim event log (keep last 150 entries) ----
                    mysql_query(&mysql,
                                "DELETE FROM event_log "
                                "WHERE id NOT IN ("
                                "  SELECT id FROM ("
                                "    SELECT id FROM event_log ORDER BY id DESC LIMIT 150"
                                "  ) AS keep"
                                ")");
                    
                    mysql_close(&mysql);
                }
                else
                {
                    dbg_printf("Schedule: Failed to connect to database: %s\n",
                               mysql_error(&mysql));
                    mysql_close(&mysql);
                }
            }
        }
        
        // Calculate time spent and sleep for the remainder of the interval
        auto end_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        if (elapsed < update_interval) {
            std::this_thread::sleep_for(update_interval - elapsed);
        } 
    }
}



int main()
{
    //get_pair_conf();
    //get_relay_cfg();
    init_app();
    
    std::thread t1(mapping_input_status_thread);
    std::thread t2(update_thread);
    std::thread t3(cle_processing_thread);  // Add CLE processing thread
    std::thread t4(schudule_output_thread);  // Add schedule processing thread
    std::thread t5(manual_control_output_thread);  // Add manual processing thread
    

    t1.join();
    t2.join();
    t3.join();
    t4.join();
    t5.join();

    return 0;
}


  

