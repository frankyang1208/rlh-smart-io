#include "rlh-pairing-input.h"

// using namespace std;

std::map<int,long> map_ssl_socket;

std::atomic<bool> pairing_changed{false};
bool isconnectable;

#define MESSAGE_BUFFER_SIZE 18  // 1 start + 16 data + 1 end

#define CLIENT 0
#define SERVER 1

char message_buffer[MESSAGE_BUFFER_SIZE];  // Global message buffer

// Atomic flag to indicate a new message is ready
std::atomic<bool> is_new_message_ready{false};

constexpr uint64_t LOST_CONNECTION_MILLISECONDS = 2500;


static uint64_t get_milliseconds();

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
 * Delete all entries from tcp_connector_status table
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
    if (mysql_query(conn, "TRUNCATE TABLE tcp_connector_status")) {
        dbg_printf("Failed to delete connectors from DB: %s\n", mysql_error(conn));
    } else {
        dbg_printf("Deleted all connectors from database\n");
    }
    
    mysql_close(conn);
    
    // Clear local tracking
    std::lock_guard<std::mutex> lock(connector_mutex);
    discovered_connectors.clear();
    connector_last_seen.clear();
    
    dbg_printf("Cleared all connectors from tracking (Total: 0)\n");
}


/**
 * @brief Updates or inserts connector status information into the database with caching optimization
 * 
 * This function records the status of a discovered connector (e.g., TCP client) in the 
 * `tcp_connector_status` table. It uses a caching mechanism to minimize unnecessary 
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
 * **Database Table** (`tcp_connector_status`):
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
 * @sideeffects Updates or inserts record in tcp_connector_status table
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
            dbg_printf("DEBUG: New connector discovered (IP: %s)\n", connector_ip.c_str());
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
            dbg_printf("🔍 NEW CONNECTOR DISCOVERED: %s (Total: %zu)\n", 
                       connector_ip.c_str(), discovered_connectors.size());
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
        
        char query[2048];
        
        // First check if entry exists by IP only
        char check_query[256];
        snprintf(check_query, sizeof(check_query),
                "SELECT connector_ip FROM tcp_connector_status WHERE connector_ip = '%s'",
                escaped_ip);
        
        int exists = false;
        if (mysql_query(conn, check_query)) {
            dbg_printf("ERROR: Failed to check existing entry: %s\n", mysql_error(conn));
        } else {
            MYSQL_RES *result = mysql_store_result(conn);
            if (result) {
                exists = (mysql_num_rows(result) > 0);
                mysql_free_result(result);
            }
        }
        
        if (exists) {
            // UPDATE existing entry by IP only (ignore port)
            snprintf(query, sizeof(query),
                "UPDATE tcp_connector_status SET "
                "connector_port = %d, role = '%s', connection_type = '%s', "
                "status = '%s', last_seen = '%s', "
                "last_status_bin = '%s', last_mapping_mask_bin = '%s' "
                "WHERE connector_ip = '%s'",
                connector_port, escaped_role, escaped_type, 
                escaped_status, escaped_time, escaped_status_bin, escaped_mask_bin,
                escaped_ip);
            
        } else {
            // INSERT new entry
            snprintf(query, sizeof(query),
                "INSERT INTO tcp_connector_status "
                "(connector_ip, connector_port, role, connection_type, status, "
                "first_seen, last_seen, last_status_bin, last_mapping_mask_bin) "
                "VALUES ('%s', %d, '%s', '%s', '%s', '%s', '%s', '%s', '%s')",
                escaped_ip, connector_port, escaped_role, escaped_type, 
                escaped_status, escaped_time, escaped_time, escaped_status_bin, escaped_mask_bin);
        }
        
        mysql_query(conn, query);
        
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
 * @brief Monitors connector heartbeats and updates TCP bitmask based on active connections
 * 
 * This function performs two critical tasks for managing TCP connector health and
 * output control:
 * 
 * **Task 1: Stale Connector Detection & Cleanup**
 * - Tracks heartbeat timestamps for each connected client (identified by IP address)
 * - Identifies connectors that have not sent a heartbeat within the timeout period (2 seconds)
 * - Removes stale connectors from active tracking maps
 * - Updates database status to "stale" for offline connectors
 * 
 * **Task 2: TCP Bitmask Management**
 * - Sets the TCP output bitmask based on active connector presence
 * - If ANY connectors are active (discovered_connectors not empty):
 *   - Sets tcp_bitmask = 0xFF (enables ALL TCP-mapped outputs)
 * - If NO connectors are active:
 *   - Sets tcp_bitmask = 0 (disables ALL TCP-mapped outputs)
 * - Combines with DDS and MQTT bitmasks to calculate overall_bitmask
 * - Persists both bitmasks to the connection_status table in database
 * 
 * **Heartbeat Mechanism:**
 * - Connectors must periodically call an update function to refresh their timestamp
 * - Timestamps are stored in connector_last_seen map (IP -> last_seen_time)
 * - Functions as a dead-man switch - missing heartbeats trigger stale state
 * 
 * @note This function should be called periodically (e.g., every 1-2 seconds)
 * 
 * @warning 2-second timeout is aggressive. Ensure connectors send heartbeats
 *          frequently enough to avoid false stale detection.
 * 
 * @global connector_mutex           Mutex protecting connector data structures
 * @global connector_last_seen       Map<string, time_point> - IP -> last heartbeat time
 * @global discovered_connectors     Set<string> - Currently active connector IPs
 * 
 * @sideeffects Updates connection_status table in database (tcp_bitmask, overall_bitmask)
 * @sideeffects Removes stale entries from discovered_connectors and connector_last_seen
 * @sideeffects Marks stale connectors in database via update_connector_status_in_db()
 * 
 * @see update_connector_status_in_db() - Called to mark stale connectors
 */
void check_stale_connectors(void)
{
    auto now = std::chrono::steady_clock::now();
    std::vector<std::string> stale_connectors;
    
    /* -------- Task 1: detect stale connectors -------- */
    {
        std::lock_guard<std::mutex> lock(connector_mutex);

        for (const auto& pair : connector_last_seen) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                               now - pair.second).count();
            if (elapsed > 2000) {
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
    
    // If there are any IPs in discovered_connectors, set tcp_bitmask = 0xFF
    uint32_t  new_tcp_bitmask = 0;
    
    if (!discovered_connectors.empty()) {
        new_tcp_bitmask = 0xFF;
    }
    else {
        new_tcp_bitmask = 0x0;    
    }
        
    MYSQL mysql;
    mysql_init(&mysql);
    //dbg_printf("DEBUG: MySQL initialized for update\n");
    
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }
    
    int dds_enable = 0;
    int opcua_enable = 0;
    int mqtt_pub_enable = 0;
    int mqtt_bitmask = 0;
    int dds_bitmask = 0;
    int opcua_bitmask = 0;
    
    MYSQL_RES* result;
    MYSQL_ROW row;
    
    if (mysql_query(&mysql, "SELECT enable FROM dds_config WHERE id = 1") == 0) {
        result = mysql_store_result(&mysql);
        if (result) {
            row = mysql_fetch_row(result);
            if (row && row[0]) {
                dds_enable = (uint32_t)atoi(row[0]);
            }
            mysql_free_result(result);
        }
    }
    
    if (dds_enable) {
        const char* dds_bitmask_query = "SELECT dds_bitmask FROM connection_status WHERE id = 1";    
        if (mysql_query(&mysql, dds_bitmask_query) == 0) {
            result = mysql_store_result(&mysql);
            if (result) {
                row = mysql_fetch_row(result);
                if (row && row[0]) {
                    dds_bitmask = (uint32_t)atoi(row[0]);
                }
                mysql_free_result(result);
            }
        }
    }
    
    if (mysql_query(&mysql, "SELECT enable FROM mqtt_pub_conf;") == 0) {
        result = mysql_store_result(&mysql);
        if (result) {
            row = mysql_fetch_row(result);
            if (row && row[0]) {
                mqtt_pub_enable = (uint32_t)atoi(row[0]);
            }
            mysql_free_result(result);
        }
    }
    
    if (mqtt_pub_enable) {
        const char* mqtt_bitmask_query = "SELECT mqtt_bitmask FROM connection_status WHERE id = 1";    
        if (mysql_query(&mysql, mqtt_bitmask_query) == 0) {
            result = mysql_store_result(&mysql);
            if (result) {
                row = mysql_fetch_row(result);
                if (row && row[0]) {
                    mqtt_bitmask = (uint32_t)atoi(row[0]);
                }
                mysql_free_result(result);
            }
        }
    }
    
    if (mysql_query(&mysql, "SELECT enabled FROM opcua_server_config;") == 0) {
        result = mysql_store_result(&mysql);
        if (result) {
            row = mysql_fetch_row(result);
            if (row && row[0]) {
                opcua_enable = (uint32_t)atoi(row[0]);
            }
            mysql_free_result(result);
        }
    }
    
    if (opcua_enable) {
        const char* opcua_bitmask_query = "SELECT opcua_bitmask FROM connection_status WHERE id = 1";    
        if (mysql_query(&mysql, opcua_bitmask_query) == 0) {
            result = mysql_store_result(&mysql);
            if (result) {
                row = mysql_fetch_row(result);
                if (row && row[0]) {
                    opcua_bitmask = (uint32_t)atoi(row[0]);
                }
                mysql_free_result(result);
            }
        }
    }
    
    char query[256];
    dbg_printf("⏱️ [update connection_status] tcp_bitmask = %d\n", new_tcp_bitmask);
    snprintf(query, sizeof(query), "UPDATE connection_status SET tcp_bitmask = %d WHERE id = 1", new_tcp_bitmask);
    mysql_query(&mysql, query);
    
    
    // Determine if any protocol is enabled
    int any_enabled = pairi.pair || dds_enable || opcua_enable || mqtt_pub_enable;
    
    // Get current DDS and MQTT bitmasks
    int all_connected = any_enabled &&
                    (!pairi.pair || new_tcp_bitmask != 0) &&
                    (!dds_enable || dds_bitmask != 0) &&
                    (!opcua_enable || opcua_bitmask != 0) &&
                    (!mqtt_pub_enable || mqtt_bitmask != 0);
    
    if (all_connected) {
        dbg_printf("⏱️ [update connection_status] overall_bitmask = 255\n");
        mysql_query(&mysql, "UPDATE connection_status SET overall_bitmask = 255 WHERE id = 1");
    } else {
        dbg_printf("⏱️ [update connection_status] overall_bitmask = 0\n");
        mysql_query(&mysql, "UPDATE connection_status SET overall_bitmask = 0 WHERE id = 1");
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
void handle_connection_alarm(void)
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
    // int alarm_cooldown_minutes = 5;
    
    static time_t last_alarm_time = 0;
    static unsigned char alarm_active = 0;
    static unsigned char previous_all_connected = 0;
    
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
                            "email_notifications "
                            "FROM system_alarm_config "
                            "WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            alarm_enabled = row[0] ? (unsigned char)atoi(row[0]) : 0;
            monitor_tcp = row[1] ? (unsigned char)atoi(row[1]) : 1;
            monitor_mqtt = row[2] ? (unsigned char)atoi(row[2]) : 1;
            monitor_dds = row[3] ? (unsigned char)atoi(row[3]) : 1;
            email_notification_on = row[4] ? (unsigned char)atoi(row[4]) : 0;
            //alarm_cooldown_minutes = row[5] ? atoi(row[5]) : 5;
        }
        mysql_free_result(res);
    }
    
    // if (!alarm_enabled) 
    // {
    //     // ============================================================
    //     // UPDATE system_alarm_status TABLE - ALARM CLEARED
    //     // ============================================================
    //     snprintf(s, sizeof(s), 
    //              "UPDATE system_alarm_status SET "
    //              "alarm_active = 0, "
    //              "last_clear_time = NOW() "
    //              "WHERE id = 1;");
    //     mysql_query(&mysql, s);
    //     mysql_close(&mysql);
    //     // ============================================================
    //     // UPDATE physical Alarm & LED - ALARM CLEARED
    //     // ============================================================
    //     gpio_set_level(gpio_system_s[0], 0);
    //     gpio_set_level(gpio_alarm_s[0], 0);
    //     alarm_active = 0;
    //     return;
    // }
    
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
    
    all_connected = (overall_bitmask == 0xff);
    
    // Step 5: Update system LED based on connection status
    gpio_set_level(gpio_system_s[0], all_connected);
    
    // Step 7: Check if connection status changed (for logging and alarm trigger)
    if (previous_all_connected != all_connected)
    {
        previous_all_connected = all_connected;
        
        if (all_connected)
        {
            dbg_printf("All connections established! System Link LED ON\n");
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections established, and System Link LED ON');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
        }
    }
    
    // Step 8: Handle alarm based on overall_bitmask
    int has_connection_issue = (overall_bitmask == 0x00);
    
    if (has_connection_issue)
    {
        if (alarm_enabled)
        {
            // last_reported_missing_bits = missing_bits;  // Store current missing bits
            if (alarm_active == 0)
            {
                gpio_set_level(gpio_alarm_s[0], 1);
                alarm_active = 1;
                
                dbg_printf("Input connection issue detected - Alarm triggered\n");
                
                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Input connection issue detected: Missing connections');");
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            }
                
            // ============================================================
            // UPDATE system_alarm_status TABLE - ALARM ACTIVE
            // ============================================================
            char temp[64];
            
            snprintf(s, sizeof(s), 
                 "UPDATE system_alarm_status SET "
                 "alarm_active = 1, "
                 "last_clear_time = NOW() "
                 "WHERE id = 1;");
            mysql_query(&mysql, s);
            // If no row exists, insert it
            if (mysql_affected_rows(&mysql) == 0)
            {
                mysql_query(&mysql, "INSERT INTO system_alarm_status (id, alarm_active, last_trigger_time) VALUES (1, 1, NOW());");
            }
            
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
                    
                    snprintf(subject, sizeof(subject), "Input Connection Issue Detected");
                    snprintf(body, sizeof(body), 
                             "Input connection issues detected, Please check the network connection.\n\n"
                             "RLH Industries Smart Relay Device"
                             );
                     
                    snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                    mysql_query(&mysql, s);
                    dbg_printf("Email notification queued for output connection issue\n");
                }
            }
        }
        else {
            if (alarm_active == 1) {
                gpio_set_level(gpio_alarm_s[0], 0);  //clear physical alarm
                alarm_active = 0;
                last_alarm_time = 0;
                dbg_printf("All connections restored - Alarm cleared\n");
                
                /* ---------- Update system_alarm_status (clear) ---------- */
                char status_q[400];
                snprintf(status_q, sizeof(status_q),
                         "UPDATE system_alarm_status "
                         "SET alarm_active = 0, "
                         "    triggered_protocols = '', "
                         "    last_clear_time = NOW(), "
                         "    last_notification_time = NOW() "
                         "WHERE id = 1;");
                if (mysql_query(&mysql, status_q) != 0)
                {
                    dbg_printf("Failed to update system_alarm_status (clear): %s\n",
                               mysql_error(&mysql));
                }
                
                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Disabled Connection Failure Alarm - Alarm cleared');");
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                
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
                
                        if (row_count >= 20) {
                            snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                            mysql_query(&mysql, s);
                        }
                
                        snprintf(subject, sizeof(subject), "Alarm cleared");
                        snprintf(body, sizeof(body),
                                 "Disabled Connection Failure Alarm - Alarm cleared.\n\nRLH Industries Smart Input Device");
                        snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                        mysql_query(&mysql, s);
                        dbg_printf("Email notification queued for connection restoration\n");
                    }
                } 
            }
        }
    }
    else
    {
        if (alarm_active)
        {
            gpio_set_level(gpio_alarm_s[0], 0);
            alarm_active = 0;
            //last_alarm_time = 0;
            dbg_printf("All connections restored - Alarm cleared\n");
            
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections restored - Alarm cleared');");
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
                    
                    snprintf(subject, sizeof(subject), "All Connections Restored");
                    snprintf(body, sizeof(body), 
                             "All connections have been restored.\n\nRLH Industries Smart Input Device");
                    snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                    mysql_query(&mysql, s);
                    dbg_printf("Email notification queued for connection restoration\n");
                }
            }
        }
    }

    // Clean up
    mysql_next_result(&mysql);
    mysql_close(&mysql);
    
    dbg_printf("Connection status: expected=0x%08X, overall=0x%08X, missing=0x%08X, all_connected=%d\n",
               expected_bitmask, overall_bitmask, missing_bits, all_connected);
}




//****************************************************************************
//  Function:
//      int gpio_export(int number)
// 
//  Summary:
//  Description:
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_export(int number)
{
    int fd = -1;
    char gpio_str[8] =  { '\0' };
    int  len = 0;
    
    fd = open("/sys/class/gpio/export", O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        dbg_perror("open gpio export");
        return -1;
    }
    
    snprintf(gpio_str, sizeof(gpio_str), "%d", number);
    len = strlen(gpio_str);
    if (write(fd, gpio_str, len) < len) {
        dbg_perror("write to export");
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

//****************************************************************************
//  Function:
//  int gpio_unexport(int number)
// 
//  Summary:
//  Description:
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_unexport(int number)
{
    int  fd = -1;
    char gpio_str[8] =  { '\0' };
    int  len = 0;
    
    fd = open("/sys/class/gpio/unexport", O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
          dbg_perror("open gpio unexport");
          return -1;
    }
    
    snprintf(gpio_str, sizeof(gpio_str), "%d", number);
    len = strlen(gpio_str);
    if (write(fd, gpio_str, len) < len) {
        dbg_perror("write to unexport");
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

//****************************************************************************
//  Function:
//      int    gpio_set_direction(int number, int dir)
// 
//  Summary:             
//  Description:        
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_set_direction(const char *port, int dir)
{
    int  ret = 0;
    int  fd = -1;
    char dir_path[MAX_INPUT] = {'\0'};
    char dir_verify[4] = { '\0' };
    char dir_write[4] = {'\0'};
    
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
    fd = open(dir_path, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        dbg_perror("open gpio direction");
        return -1;
    }

    if(dir == GPIO_IN) {
        strcpy(dir_write, "in");
    }
    else if(dir == GPIO_OUT) {
        strcpy(dir_write, "out");
    }
    else {
        return -2;
    }

    ret = write(fd, dir_write, strlen(dir_write));
    if (ret < 0) {
        dbg_perror("write gpio direction");
        close(fd);
        return -1;
    }
    
    close(fd);
    
    fd = open(dir_path, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    ret = read(fd, dir_verify, strlen(dir_write));
    if (ret < 0) {
        dbg_perror("read direction back");
        close(fd);
      return -1;
    }

    if (strncmp(dir_write, dir_verify, strlen(dir_write)) != 0) {
        dbg_printf("set direction failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

//****************************************************************************
//  Function:
//      int    gpio_get_direction(int number, char* dir)
// 
//  Summary:            
//  Description:        
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_get_direction(const char *port, char* dir)
{
    int  ret = 0;
    int  fd = -1;
    char dir_path[MAX_INPUT] = {'\0'};
    char dir_verify[4] = { 0 };

    memset(dir_verify, 0, sizeof(dir_verify));
    
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
    fd = open(dir_path, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        dbg_perror("open gpio direction");
        return -1;
    }
    ret = read(fd, dir_verify, 3);
    if (ret < 0) {
        close(fd);
        dbg_perror("read direction back");
      return -1;
    }

    memcpy(dir, dir_verify, 3);
    close(fd);
    return 0;
}

//****************************************************************************
//  Function:
//      int    gpio_set_level
// 
//  Summary:    set the gpio level         
//  Input:          number        --  gpio number integer value. eg.gpio3_7 = 3*32+7
//                  level              --  set gpio level. 1: high; 0: low. 
//  Output:          
//  Return:         int            --  return the result
//  Others:         NONE
// *************************************************************************
int  gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  fd = -1;
    char value_path[MAX_INPUT] = { '\0' };
    char value = 0;
    char value_verify;

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR | O_CLOEXEC);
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
    fd = open(value_path, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    if (read(fd, &value_verify, 1) < 1) {
        dbg_perror("read value back");
        close(fd);
        return -1;
    }

    if ((value - value_verify)!=0) {
        dbg_printf("set value failed\n");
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
int gpio_get_level(const char *port, char *level)
{
    int  ret = 0;
    int  fd = -1;
    char value_path[MAX_INPUT] = { '\0' };

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR | O_CLOEXEC);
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

//******************************************************************************
//  Function:       void gpio_init(void)
//  Description:    Initialize the gpio and set the direction of each gpio
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//*******************************************************************************
void gpio_init(void)
{
    int gpio_in[GPIO_MAXNUM_INPUT] = {INPUT_1,INPUT_2,INPUT_3,INPUT_4,INPUT_5,INPUT_6,INPUT_7,INPUT_8};
    int gpio_out[GPIO_MAXNUM_OUTPUT+2] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT,SYSTEM_LED};                                          
    
    const char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S};
    const char *gpio_out_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};
    
    const char *led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S};

    int ret = 0;
    int i = 0;
    char clevel = 0;
    time_t checktime;

    for (i=0; i<GPIO_MAXNUM_INPUT; i++)
    {
        ret = gpio_export(gpio_in[i]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_in_s[i], GPIO_IN);
        if (ret < 0) continue;
    }
       
    for (i=0; i<GPIO_MAXNUM_OUTPUT+2; i++)
    {
        ret = gpio_export(gpio_out[i]);
        if (ret < 0) 
        {
            if(errno != EBUSY) continue;
        }
        ret = gpio_set_direction(gpio_out_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }
    
    unsigned char currentvalue = 0;
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_in_s[i], &clevel);
        if (ret < 0) {
           continue;
        }
        if(clevel == '0')  // physical ON
        {    
            if (inputcfg.invert[i]) 
                clear_bit(&currentvalue, i);
            else 
                set_bit(&currentvalue, i);
        }
        else if (clevel == '1') //physical OFF
        {
            if (inputcfg.invert[i]) 
               set_bit(&currentvalue, i);
            else 
               clear_bit(&currentvalue, i);
        }
    }
    
    checktime = time(NULL);
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) {
        recentstatus.status[i] = is_set(currentvalue, i);  
        gpio_set_level(led_s[i], recentstatus.status[i]) ;  //setup Channel LED
        recentstatus.t[i] = checktime;
    }
    
    gpio_set_level(ALARM_PORTS, 0) ;  //setup ALARM OFF
}

/**
 * @brief Reads GPIO input levels and updates the input status structure.
 *        If the input state or connection status has changed, updates timestamps,
 *        toggles LEDs, builds a new message in the global message_buffer, and
 *        sets the `is_new_message_ready` flag to true.
 *
 * @note Uses XOR difference to detect changes efficiently.
 *       Sleeps 100ms if no changes detected to reduce CPU usage.
 */
void update_input_status_and_build_message(void)
{
    static unsigned char last_input_value = 0;
    static int last_connection_status = -1;
    static uint64_t last_message_time = 0;
    static bool is_first_time = true;

    unsigned char current_input_value = 0;
    unsigned char diff = 0;
    char clevel = '0';
    time_t now = time(NULL);
    int ret = 0;
    constexpr int PERIODIC_TRIGGER_MS = 200;
    
    uint64_t now_ms = get_milliseconds();
    bool connection_changed = (pairi.connection != last_connection_status);
    bool time_triggered = (now_ms - last_message_time >= PERIODIC_TRIGGER_MS);  // 200-millisecond periodic trigger

    const char *gpio_in_s[] = {
        INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S,
        INPUT_5S, INPUT_6S, INPUT_7S, INPUT_8S
    };

    const char *led_s[] = {
        LED_1S, LED_2S, LED_3S, LED_4S,
        LED_5S, LED_6S, LED_7S, LED_8S
    };

    // Read current GPIO input levels
    for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
    {
        clevel = '0';
        ret = gpio_get_level(gpio_in_s[i], &clevel);
        if (ret < 0) continue;

        if (clevel == '0')  // Physical ON
        {
            if (inputcfg.invert[i])
                clear_bit(&current_input_value, i);
            else
                set_bit(&current_input_value, i);
        }
        else if (clevel == '1')  // Physical OFF
        {
            if (inputcfg.invert[i])
                set_bit(&current_input_value, i);
            else
                clear_bit(&current_input_value, i);
        }
    }

    // Check for input or connection changes
    diff = last_input_value ^ current_input_value;

    if (is_first_time || diff || connection_changed || time_triggered)
    {
        if (is_first_time) is_first_time = false;

        // Update status and LEDs for changed inputs
        for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
        {
            if (is_set(diff, i) || time_triggered)
            {
                recentstatus.status[i] = is_set(current_input_value, i);
                gpio_set_level(led_s[i], recentstatus.status[i]);  // Update LED
            }
        }

        recentstatus.currentvalue = current_input_value;
        last_input_value = current_input_value;
        last_connection_status = pairi.connection;
        last_message_time = now_ms;

        // Build the message buffer
        message_buffer[0] = 0x1A;  // Start marker

        for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
        {
            message_buffer[2 * i + 1] = inputcfg.pair[i] | 0x30;
            if (inputcfg.pair[i] == 1) 
                message_buffer[2 * i + 2] = recentstatus.status[i] | 0x30;
            else 
                message_buffer[2 * i + 2] = 0x30;
        }

        message_buffer[17] = 0x1C;  // End marker

        // Signal that a new message is ready
        is_new_message_ready = true;
    }
    //else
    //{
    //    // No change, sleep briefly
    //    usleep(50000);  // 50 ms
    //}
}


//******************************************************************************
//  Function:       void record_connection(void )
//  Description:    Store connection to database.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
#if 0
void record_connection(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[500];
    char body[300];
    char subject[100];
    
    static unsigned char pre_connection_status = 0;
    unsigned char email_notification_on = 0;
    
    if ((pre_connection_status ^ pairi.connection) == 0 )
        return;
    
    pre_connection_status = pairi.connection;
    dbg_printf("Status Changed! cur_output_status = %d\n", pairi.connection);
    gpio_set_level(gpio_system_s[0], pairi.connection == 1 ? 1 : 0);
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
    
    //record connection to the table pair_o
    if (pairi.connection) 
        mysql_query(&mysql, "UPDATE pair_i SET connection=1;");
    else 
        mysql_query(&mysql, "UPDATE pair_i SET connection=0;");
    
    if (pairi.alarm) 
    {
        gpio_set_level(gpio_alarm_s[0], pairi.connection == 0 ? 1 : 0);
        snprintf(subject, sizeof(subject),"The connection is %s", pairi.connection ? "On" : "Off");
        
        //log it
        snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('%s');", subject);
        mysql_query(&mysql, s);
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");  

        if (mysql_query(&mysql, "SELECT email FROM email_cnf;") == 0)  
        {
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                row = mysql_fetch_row(res);
                email_notification_on = (row[0] != NULL) ? atoi(row[0]) : 0;
            }
        }
        if (email_notification_on) 
        {
            // Step 1: Check the number of rows
            snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
            mysql_query(&mysql, s);
            MYSQL_RES *result = mysql_store_result(&mysql);
            MYSQL_ROW row = mysql_fetch_row(result);
            int row_count = atoi(row[0]);
            
            // Step 2: If more than 20 rows, delete the oldest ones
            if (row_count >= 20) {
                snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                mysql_query(&mysql, s);
            }
            
            // Step 3: Insert the new row
            snprintf(body, sizeof(body), "The connection was %s \\n\\nRLH Industries Smart Relay Device", pairi.connection ? "On" : "Off");
            snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
            mysql_query(&mysql, s);
        }
    }
    else 
    {
       gpio_set_level(gpio_alarm_s[0], 0) ;
    }
    mysql_close(&mysql);  //close mysql connection
}
#endif

/**
 * @brief Records input status changes to database and triggers email notifications
 * 
 * This function monitors the current state of all input GPIO pins and updates the
 * database whenever a status change is detected. It provides the following functionality:
 * 
 * 1. **Initialization (First Run Only)**:
 *    - Connects to MySQL database and selects the smart_db schema
 *    - Initializes the input table with current status values for all inputs
 *    - Returns immediately after initialization
 * 
 * 2. **Change Detection**:
 *    - Compares the current input bitmask with the previous value using XOR
 *    - Only proceeds if at least one input has changed state
 * 
 * 3. **Database Updates**:
 *    - Updates the `input` table with the new status for each changed input
 *    - Inserts a timestamped log entry into the `event_log` table
 *    - Maintains only the 150 most recent log entries (auto-cleanup)
 * 
 * 4. **Email Notifications** (Conditional):
 *    - Checks if email notifications are enabled globally via `email_cnf` table
 *    - Sends email only for inputs that have email notifications configured
 *    - Manages email queue: keeps maximum 30 pending emails, deletes oldest if exceeded
 *    - Inserts email subject and body into `email_content` table for processing
 * 
 * @note Uses static variables to persist state between function calls:
 *       - lasttimevalue: stores previous input bitmask for change detection
 *       - firsttime: ensures database initialization runs only once
 * 
 * @global recentstatus.currentvalue  Current input bitmask (bit i = 1 means input i active)
 * @global recentstatus.status[i]     Current ON/OFF status for individual input i
 * @global inputcfg.name[i]           Human-readable name for input i
 * @global inputcfg.note[i]           Description/note for input i
 * @global inputcfg.email[i]          Flag indicating if email should be sent for input i
 * 
 * @sideeffects Updates MySQL tables: input, event_log, email_content
 * @sideeffects Maintains email queue size limit (30 rows max)
 * @sideeffects Maintains event log size limit (150 rows max)
 * 
 * @warning Database connection is opened and closed on every status change.
 *          For high-frequency polling, consider connection pooling.
 * 
 * @note Helper macro is_set(bitmask, bit) should be defined elsewhere as:
 *       #define is_set(bitmask, bit) ((bitmask >> bit) & 1)
 */
void record_input_status_database(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    static unsigned char lasttimevalue = 0xFF;
    unsigned char        isemailon = 0;
    unsigned char        diff_bit, i;
    static unsigned char firsttime = 1;
    
    char s[800];
    char body[600];
    char status[4];
    char name[100];
    char subject[101];
     
    if (firsttime) {
        firsttime = 0;
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
        for (i=0; i<GPIO_MAXNUM_INPUT; i++)  {
            snprintf(s, sizeof(s), "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
            mysql_query(&mysql, s);
        }
        mysql_close(&mysql);  //close mysql connection
        return;
    }   
    
    // ========== CHANGE DETECTION ==========
    diff_bit = lasttimevalue ^ recentstatus.currentvalue;
    if (diff_bit != 0) 
    {
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
        
        if (mysql_query(&mysql, "select email from email_cnf for update;") == 0)  //sucess return 0
        {
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                row = mysql_fetch_row(res);
                isemailon = (row[0] != NULL)? atoi(row[0]):0;
            }
            mysql_free_result(res);
        }
        
        // Update last known state
        lasttimevalue = recentstatus.currentvalue;
        
        // ========== PROCESS EACH CHANGED INPUT ==========
        for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
        {
            if (is_set(diff_bit, i)) 
            {
                // 1. Update input status table
                snprintf(s, sizeof(s), "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
                mysql_query(&mysql, s);
                
                // 2. Format status string
                strcpy(status, recentstatus.status[i]==1? "On" : "Off");
                
                // 3. Get input name (use default if not configured)
                if (strlen(inputcfg.name[i]) != 0) 
                    strcpy(name,inputcfg.name[i]);
                else 
                    snprintf(name, sizeof(name), "Input_%d",i+1);
                
                // 4. Insert into event log
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('%s status changed to %s');", name, status);
                mysql_query(&mysql, s); 
                
                // 5. Keep only last 150 event log entries
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
                
                // ========== EMAIL NOTIFICATION ==========
                if (isemailon && inputcfg.email[i]) 
                {
                    // Step 1: Check current email queue size
                    snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                    mysql_query(&mysql, s);
                    MYSQL_RES *result = mysql_store_result(&mysql);
                    MYSQL_ROW row = mysql_fetch_row(result);
                    int row_count = atoi(row[0]);
                    
                    // Step 2: If queue exceeds limit (30), delete oldest
                    if (row_count >= 30) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                        mysql_query(&mysql, s);
                    }
                    
                    // Step 3: Insert new email notification
                    snprintf(body, sizeof(body),"%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Input Device", name, status, inputcfg.note[i]);    
                    snprintf(subject, sizeof(subject),"%s status was changed", name);
                    snprintf(s, sizeof(s), "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                    mysql_query(&mysql, s);
                }
            }
        }
        mysql_close(&mysql);  //close mysql connection
    }
}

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
//       int init_daemon(void) 
// 
//  Summary:    To create a linux daemon
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
//int init_daemon(void) 
//{ 
//    int pid; 
//    int i; 
// 
//    signal(SIGTTOU,SIG_IGN);
//    signal(SIGTTIN,SIG_IGN);
//    signal(SIGTSTP,SIG_IGN);
//    signal(SIGHUP,SIG_IGN);
//    
//    pid = fork();
//    if(pid > 0) {
//     exit(0); 
//  }
//    else if(pid < 0) { 
//         return -1;
//    }
// 
//    setsid();
// 
//    pid=fork();
//    if( pid > 0) {
//        exit(0);
//    }
//    else if( pid< 0) {
//        return -1;
//    }
//    for(i=0;i< NOFILE;close(i++));
//
//    chdir("/");
// 
//    umask(0);
// 
//    signal(SIGCHLD,SIG_IGN); 
//    
//    return 0;
//}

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
int init_app(void)
{
    int i;
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    
    get_pair_conf();
    get_input_conf();
    
    for (i=0;i<GPIO_MAXNUM_INPUT;i++) 
    {
         inputcfg.name[i][0] = 0;
         inputcfg.note[i][0] = 0;
    }
    pairi.connection = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return -1;
    }
    mysql_query(&mysql, "UPDATE pair_i SET connection = 0;");
    mysql_query(&mysql, "UPDATE connection_status SET tcp_bitmask = 0, mqtt_bitmask = 0, dds_bitmask = 0, overall_bitmask = 0 WHERE id = 1;");
    mysql_query(&mysql, "TRUNCATE TABLE tcp_connector_status");
    mysql_close(&mysql);  //close mysql connection
    return 0;
}

//****************************************************************************
//  Function:
//       void set_bit(char *a, int i)
//    void clear_bit(char *a, int i)
//    char is_set(const char a, int i)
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


/**
 * @brief Fetches input pairing configuration from the database and updates the global `pairi` structure.
 * 
 *        Connects to MySQL and reads from the `pair_i` table in the `smart_db` database.
 *        If any field in `pairi` changes compared to the previous state, the function returns `true`.
 * 
 * @return true  if any field in `pairi` has changed
 * @return false if all fields remain the same or if the query fails
 */
#if 0 
bool get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairi old = pairi;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_i") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairi.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairi.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairi.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairi.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairi.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairi.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;

                // Check if any value has changed
                if (pairi.pair        != old.pair ||
                    pairi.type        != old.type ||
                    pairi.crypto      != old.crypto ||
                    strcmp(pairi.remoteip, old.remoteip) != 0 ||
                    pairi.tcpport     != old.tcpport)
                {
                    changed = true;
                }
            }
            mysql_free_result(res);
        }
    }

    mysql_close(&mysql);
    return changed;
}
#endif
/**
 * @brief Fetches pairing configuration from the database and updates the global `pairi` structure.
 * 
 *        Connects to MySQL database and reads configuration from two tables:
 *        1. `pair_i` - Main pairing configuration (pairing mode, type, crypto, alarm, etc.)
 *        2. `server_listen_ips` - Server mode IP whitelist (when type = server)
 *        
 *        The function compares the newly fetched values with the previous state stored in `pairi`.
 *        Change detection follows specific rules:
 *        - Basic fields (pair, crypto, alarm, tcpport) are always checked
 *        - If pairing type changes (0=client, 1=server), configuration is considered changed
 *        - If type remains 0 (client mode), only the remote IP is compared
 *        - If type remains 1 (server mode), the IP list count and contents are compared
 *          (IP order doesn't matter - sets are sorted before comparison)
 *        
 *        The function returns `true` if any configuration change is detected, allowing the
 *        caller to trigger appropriate reconfiguration actions.
 * 
 * @note Database connection uses hardcoded credentials: localhost:3306, user "root", 
 *       password "rlh@admin", database "smart_db"
 * @note Maximum of 12 server IPs are supported (MAX_SERVER_IPS defined elsewhere)
 * @note IP addresses are stored in fixed buffers of IP_ADDR_LENGTH (20 characters)
 * @note Server IP comparison is order-independent - IPs are sorted before comparison
 * 
 * @return true  if any configuration field has changed compared to previous state
 * @return false if all fields remain identical or if database connection fails
 * 
 * @global pairi The global pairing configuration structure that gets updated
 * 
 * @see t_pairi Structure definition for pairing configuration
 * @see MAX_SERVER_IPS Maximum number of server IPs supported
 * @see IP_ADDR_LENGTH Maximum length of IP address string
 */
bool get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairi old = pairi;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_i") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairi.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairi.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairi.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairi.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairi.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairi.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;
            }
            mysql_free_result(res);
        }
    }
    
    if (pairi.type == SERVER ) 
    {    
        if (mysql_query(&mysql, "SELECT ip_address FROM server_listen_ips ORDER BY id") == 0)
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
                    memset(pairi.server_ip_list[i], 0, IP_ADDR_LENGTH);
                }
                
                if (has_wildcard)
                {
                    // Only keep 0.0.0.0, ignore all other IPs
                    strncpy(pairi.server_ip_list[0], "0.0.0.0", IP_ADDR_LENGTH - 1);
                    pairi.server_ip_list[0][IP_ADDR_LENGTH - 1] = '\0';
                    pairi.server_ip_count = 1;
                    
                    dbg_printf("Wildcard IP 0.0.0.0 found. Using only wildcard, ignoring %d other IPs\n", 
                              temp_count - 1);
                }
                else
                {
                    // No wildcard, load all IPs up to MAX_SERVER_IPS
                    pairi.server_ip_count = (temp_count > MAX_SERVER_IPS) ? MAX_SERVER_IPS : temp_count;
                    
                    for (int i = 0; i < pairi.server_ip_count; i++)
                    {
                        row = mysql_fetch_row(res);
                        if (row && row[0] != NULL)
                        {
                            strncpy(pairi.server_ip_list[i], row[0], IP_ADDR_LENGTH - 1);
                            pairi.server_ip_list[i][IP_ADDR_LENGTH - 1] = '\0';
                        }
                        else
                        {
                            memset(pairi.server_ip_list[i], 0, IP_ADDR_LENGTH);
                        }
                    }
                }
                
                mysql_free_result(res);
            }
            else {
                pairi.server_ip_count = 0;
            }
        }
    }
    
    // Check if type changed
    if (pairi.type != old.type)
    {
        changed = true;
    }
    else
    {
        // Type is the same, check based on type
        if (pairi.type == CLIENT)
        {
            // Client mode: only check remoteip
            if (strcmp(pairi.remoteip, old.remoteip) != 0)
            {
                changed = true;
            }
        }
        else if (pairi.type == SERVER)
        {
            // Server mode: check IP count and list
            if (pairi.server_ip_count != old.server_ip_count)
            {
                changed = true;
            }
            else if (pairi.server_ip_count > 0)
            {
                // Count is same, check if IP sets are identical
                // Create a copy and sort both lists for comparison
                char sorted_old[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                char sorted_new[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                
                // Copy IPs
                for (int i = 0; i < pairi.server_ip_count; i++)
                {
                    strcpy(sorted_old[i], old.server_ip_list[i]);
                    strcpy(sorted_new[i], pairi.server_ip_list[i]);
                }
                
                // Sort both lists
                qsort(sorted_old, pairi.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                qsort(sorted_new, pairi.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                
                // Compare sorted lists
                for (int i = 0; i < pairi.server_ip_count; i++)
                {
                    if (strcmp(sorted_old[i], sorted_new[i]) != 0)
                    {
                        changed = true;
                        break;
                    }
                }
            }
        }
    }
    
    // ALWAYS check these basic fields
    if (pairi.pair != old.pair ||
        pairi.crypto != old.crypto ||
        pairi.tcpport != old.tcpport)
    {
        changed = true;
    }

    mysql_close(&mysql);
    return changed;
}

//****************************************************************************
//  Function:
//      void get_input_conf(MYSQL *mysql)
//
//  Summary:    Get input parameters from Mysql database.
//  Description:        
//  PreCondition: None
//  parameters: 
//
//  Remarks:
//     None.
// *************************************************************************

void get_input_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    unsigned char i;
    char s[60];
     
    static bool firsttime = true;
    int changed;

    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    
    mysql_query(&mysql, "UPDATE updated SET input=0;");
    for (i=0; i<8; i++)
    {
        snprintf(s, sizeof(s), "select * from input where id=%d;",i);
        if (mysql_query(&mysql, s) == 0) 
        { 
            res = mysql_store_result(&mysql);
            if (res != NULL)
            {
                row = mysql_fetch_row(res);
                if (row[1] != NULL) {
                   inputcfg.email[i] = atoi(row[1]);
                }
                if (row[2] != NULL) {
                   inputcfg.trap[i] = atoi(row[2]);
                }
                if (row[3] != NULL) {
                   strcpy(inputcfg.name[i], row[3]);
                }
                if (row[4] != NULL) {
                   strcpy(inputcfg.note[i], row[4]);
                }
                if (row[5] != NULL) {
                   inputcfg.invert[i] = atoi(row[5]);
                }
                if (row[6] != NULL) {
                   inputcfg.pair[i] = atoi(row[6]);
                }
            }
            mysql_free_result(res);
        }
    }
    mysql_close(&mysql);  //close mysql connection
}

//****************************************************************************
//  Function:
//     void sendout_input_status(void)
//
//  Summary:    Pair to the relay and build connection between the input and the relay.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: None.
// *************************************************************************
void sendout_input_status(void)
{
    sendout_input_status_by_tcp();
    sendout_input_status_by_ssl();
    single_input_to_multiple_relay_by_tcp();
    single_input_to_multiple_relay_by_ssl();
}


/**
 * @brief Validate if the incoming message contains only ASCII '0' (0x30) characters
 *        in the first 10 bytes.
 *
 * This function checks whether the first 10 bytes of the input buffer are all 0x30,
 * which is the ASCII representation of the character '0'. It is typically used to verify
 * a specific expected format of an incoming message.
 *
 * @param buffer A pointer to the incoming message buffer.
 * @return true if all the first 10 bytes are 0x30, false otherwise.
 */
bool valid_incoming_message(char *buffer, size_t buffer_len, const std::string& client_ip, 
                            int client_port, const std::string& role, const std::string& crypto)
{
    if (buffer_len != 10) 
        return false;
    for (int i = 0; i < 10; i++)
    {
        if (buffer[i] != 0x30)  // Check if byte is not ASCII '0'
        {
            return false;
        }
    }
    
    // ===== UPDATE CONNECTOR STATUS IN DATABASE =====
    if (!client_ip.empty() && client_port > 0) {
        update_connector_status_in_db(client_ip, client_port, role, crypto, "online", 0, 0);
    } 
    
    return true;
}

static uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


//****************************************************************************
//  Function:
//     void sendout_input_status_by_tcp(void)
//
//  Summary:    send out message to Relay by TCP / Encrypto TCP
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void sendout_input_status_by_tcp(void)
{
    static enum _tcpState
    {
          SM_TCP_PREPARE = 0,
          SM_CREATE_SOCK,
          SM_CONNECT,
          SM_SEND_DATA,
          SM_CHECK_UPDATED,
          SM_CLOSE_SOCK,
    } tcpstate = SM_TCP_PREPARE;
    
    static struct sockaddr_in  server_addr;
    struct sockaddr_in         new_server_addr;
    struct timeval             timeout; 
    static fd_set              write_fd_set, read_fd_set;
    static char  buffer[20] = {0x30};
    char         tbuffer[20];
    int          i, wlen;
    int          rc, on = 1;
    int          error = -1;
    bool         ret = false;
    int          newmessage;
    
    static time_t checktime;
    static uint64_t last_rx_activity_time = 0;
    
    static int   fd = -1;
    
    if (!(pairi.pair==1 && pairi.type== CLIENT && pairi.crypto==0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairi.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
            clear_all_connectors();
        }
        return;
    }
    
    if (pairing_changed) {
        pairing_changed = false;
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairi.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
            clear_all_connectors();
        }
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairi.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        tcpstate = SM_CLOSE_SOCK;
        dbg_printf("no last_rx_activity_time, go to SM_CLOSE_SOCK\n");
    }
    
    //if ((time(NULL) - last_rx_activity_time > 10) && pairi.connection) {
    //    tcpstate = SM_CLOSE_SOCK;
    //    dbg_printf("no last_rx_activity_time, go to SM_CLOSE_SOCK\n");
    //} 
    
    switch (tcpstate)
    {
        case SM_TCP_PREPARE:
            if (fd == -1) 
            {
                tcpstate = SM_CREATE_SOCK;
                dbg_printf("SM_TCP_PREPARE\n");
            }
            else 
            {
                tcpstate = SM_SEND_DATA;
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
                tcpstate = SM_CLOSE_SOCK;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            pairi.connection = 0;
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            tcpstate = SM_CONNECT;
            dbg_printf("SM_CREATE_SOCK\n");
            clear_all_connectors();
            //break;
               
        case SM_CONNECT:
            ret = false;
            
            if (connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) {
                if (errno == EINPROGRESS) {
                    FD_ZERO(&write_fd_set);
                    FD_SET(fd, &write_fd_set);
                    timeout.tv_sec = 4;
                    timeout.tv_usec = 0;
            
                    if (select(fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                        socklen_t wlen = sizeof(int);
                        getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &wlen);
                        if (error == 0) {
                            ret = true;
                        } else {
                            dbg_printf("Connection failed: %s\n", strerror(error));
                        }
                    } else {
                        dbg_printf("Connection timed out.\n");
                    }
                } else {
                    dbg_printf("Connection error: %s\n", strerror(errno));
                }
            } else {
                // Immediate success (rare in non-blocking, but valid in blocking socket)
                ret = true;
            }
            
            if (!ret) {
                tcpstate = SM_CLOSE_SOCK;
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                break;
            }
            
            dbg_printf("Successfully connected\n");
            tcpstate = SM_SEND_DATA;
            break;

                 
        case SM_SEND_DATA:
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(fd, &read_fd_set);
            timeout.tv_sec = 1; 
            timeout.tv_usec = 5000;
            rc = select (fd+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc > 0)
            {
                if (FD_ISSET (fd, &read_fd_set))    
                {
                    wlen = recv(fd, tbuffer, 10, 0);
                    if (wlen > 0) 
                    {
                        if (valid_incoming_message(tbuffer, wlen, pairi.remoteip, pairi.tcpport, "Server", "TCP"))
                        {
                            pairi.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                        #ifdef DEBUG  
                        for (i=0;i<wlen;i++) 
                        {
                            dbg_printf("%x ", tbuffer[i]);
                        }
                        dbg_printf("\n");
                        #endif 
                        tcpstate = SM_CHECK_UPDATED;
                       // break;    
                    }
                    else if (wlen == 0) // Connection closed by peer
                    {
                        dbg_printf("Connection closed by peer.\n");
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                    }
                    else // wlen < 0, error case
                    {
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                        {
                            dbg_printf("No data available yet, will try again.\n");
                        }
                        else
                        {
                            dbg_printf("recv() error: %s\n", strerror(errno));
                            close(fd);
                            FD_CLR(fd, &read_fd_set);
                            FD_CLR(fd, &write_fd_set);
                            tcpstate = SM_CLOSE_SOCK;
                        }
                    }
                }
                
                if (FD_ISSET (fd, &write_fd_set))    
                {
                    //newmessage = build_message(buffer);
                    if (is_new_message_ready == false)
                    {
                        tcpstate = SM_CHECK_UPDATED;
                        break;
                    }
                    wlen = send(fd, message_buffer, MSGLENGTH, 0);
                    if (wlen == MSGLENGTH) 
                    { //succefully
                        tcpstate = SM_CHECK_UPDATED;
                        is_new_message_ready =  false;
                    }
                    else 
                    {
                        tcpstate = SM_CLOSE_SOCK;
                    }
                }
            }    
            break;
            
        case SM_CHECK_UPDATED:
            //if (time(NULL) - last_rx_activity_time > 10) {
            //    tcpstate = SM_CLOSE_SOCK;
            //    break;                
            //}
            tcpstate = SM_TCP_PREPARE; 
            break;              
          
        case SM_CLOSE_SOCK:
            dbg_printf("Close socket, set pairi.connection = 0\n");
            close(fd);
            fd = -1;
            pairi.connection = 0;
            tcpstate = SM_TCP_PREPARE;
            break;
          
        default:
            break;
    }
}

//****************************************************************************
//  Function:
//     void sendout_input_status_by_ssl(void)
//
//  Summary:    send out message to Relay by SSL
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//
// *************************************************************************
void sendout_input_status_by_ssl(void)
{
    static enum _tcpState
    {
        SM_SSL_PREPARE = 0,
        SM_SSL_INIT,
        SM_CREATE_SOCK,
        SM_SSL_CREATE_SOCK,
        SM_CONNECT,
        SM_SSL_CONNECT,
        SM_SSL_SEND_DATA,
        SM_SSL_CLOSE_SOCK
    } ssl_tcp_state = SM_SSL_PREPARE;

    static struct sockaddr_in server_addr;
    struct sockaddr_in        new_server_addr;
    static char               buffer[20] = "0x30";
    int                       seed_int[100];
    
    int                       wlen;

    int                       error = -1;
    bool                      ret = false, done = false;

    static int                fd = -1;
    static SSL                *ssl = NULL;    
    static SSL_CTX            *ctx = NULL;
    
    struct timeval            timeout;
    
    int                       rc, on = 1, optval;
    socklen_t                 optlen;
    int                       newmessage;
    
    static time_t             checktime;
    static uint64_t           last_rx_activity_time = 0;
    
    static bool               issetup_server_addr = false;
    
    static fd_set             active_fd_set, write_fd_set, read_fd_set;
    
    
    if (!(pairi.pair==1 && pairi.type== CLIENT && pairi.crypto==1))
    {
        if (ssl != NULL)
        {
            SSL_shutdown(ssl);  
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            ctx = NULL;
            ssl = NULL;
            issetup_server_addr = false;
            pairi.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            issetup_server_addr = false;
            pairi.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
            clear_all_connectors();
        }
        return;
    }
    
    if (pairing_changed) {
        pairing_changed = false;
        if (ssl != NULL)
        {
            SSL_shutdown(ssl);  
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            ctx = NULL;
            ssl = NULL;
            
        }
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
        }
        
        issetup_server_addr = false;
        pairi.connection = 0; 
        ssl_tcp_state = SM_SSL_PREPARE;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairi.connection)
    {
        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
    }
  
    switch (ssl_tcp_state)
    {
        case SM_SSL_PREPARE:
            ssl_tcp_state = SM_SSL_INIT;
            //break;
            
        case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            SSL_load_error_strings();
            OpenSSL_add_ssl_algorithms();
            ctx = SSL_CTX_new( TLS_client_method() );
            if (NULL == ctx) 
            {
                 break;
            }
            // Load CA certificate to verify server
            if (!SSL_CTX_load_verify_locations(ctx, "/etc/ssl/input/certs/ca.crt", NULL)) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            
            // Load client certificate and private key
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/input/certs/client.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/input/certs/client.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            ssl_tcp_state = SM_CREATE_SOCK;
            clear_all_connectors();
            //break;     
                
        case SM_CREATE_SOCK: //create a normal socket
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(ctx);
                ctx = NULL;
                ssl_tcp_state = SM_SSL_PREPARE;
                break;
            }
            
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(fd);
                fd = -1;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(fd);
                fd = -1;
                break;
            }
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            issetup_server_addr = true;
            ssl_tcp_state = SM_SSL_CREATE_SOCK;
            //break;    
            
        case SM_SSL_CREATE_SOCK:
            dbg_printf("SSL create socket\n");
            ssl = SSL_new(ctx);    // create a sink.ssl socket
            if (NULL == ssl) 
                break;
            
            if (0 >= SSL_set_fd (ssl, fd)) //apply a sink.ssl socket 
            {    
                dbg_perror("Attach to Line fail!\n");
                break;
            }
            ssl_tcp_state = SM_CONNECT;
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            //break;                                

        case SM_CONNECT:  // Normal non-blocking connect
        {
            rc = connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
        
            if (rc < 0) {
                if (errno != EINPROGRESS) {
                    perror("connect");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                // Connection is in progress, wait for writability
                FD_ZERO(&write_fd_set);
                FD_SET(fd, &write_fd_set);
                timeout.tv_sec = 5;
                timeout.tv_usec = 0;
        
                rc = select(fd + 1, NULL, &write_fd_set, NULL, &timeout);
                if (rc <= 0) {
                    // rc == 0: timeout, rc < 0: select error
                    fprintf(stderr, "Connection timeout or error\n");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                // Check the result of the connection
                optlen = sizeof(optval);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0) {
                    perror("getsockopt");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                if (optval != 0) {
                    fprintf(stderr, "Socket error after select: %s\n", strerror(optval));
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
            }
        
            // Connection is successfully established
            fprintf(stdout, "Successfully connected\n");
            ssl_tcp_state = SM_SSL_CONNECT;
            break;
        }
            
        case SM_SSL_CONNECT:
             if (SSL_connect(ssl) != 1) 
             {
                 FD_ZERO(&read_fd_set);
                 FD_SET(fd, &read_fd_set);
                 timeout.tv_sec = 1; 
                 timeout.tv_usec = 5000;
                 rc = select (fd+1, &read_fd_set, NULL, NULL, &timeout);
                 if (rc < 0 && rc != -1)
                 {
                     dbg_perror ("select SSL");
                     ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                     break;
                 }
                 else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
                 {
                     dbg_perror ("select SSL");
                     break;
                 }
                 else if (rc == 0 ) //timeout
                 {
                     ssl_tcp_state = SM_CONNECT;
                     dbg_printf("Timeout SSL connected\n");
                     break;
                 }
            }
            pairi.connection = 1;
            last_rx_activity_time = now_ms;
            ssl_tcp_state = SM_SSL_SEND_DATA;
               //break;     
             
         case SM_SSL_SEND_DATA:
            //dbg_printf("It is here SM_SSL_SEND_DATA\n");
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(fd, &read_fd_set);
            timeout.tv_sec = 0; 
            timeout.tv_usec = 0;
            rc = select (fd+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout sending\n");
                break;
            } 
            else if (rc > 0)
           	{	
                if (FD_ISSET (fd, &write_fd_set))
                {
                	if (is_new_message_ready == true)
           	        {
                        wlen = SSL_write( ssl, message_buffer, MSGLENGTH);
                        if (wlen < 0) 
                        {
                        	 ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                        	 break;
                        }
                        is_new_message_ready = false;
                    }
                }
                
                if (FD_ISSET (fd, &read_fd_set))	
                {
               	   char tbuffer[11];
               	   checktime = time(NULL);
                   while (true) 
                   {
                       wlen = SSL_read( ssl, tbuffer, 10);
                       if (wlen > 0 || (time(NULL) - checktime > 6)) 
                           break;
                       usleep(10000); // Sleep briefly to prevent CPU overuse
                   }
                   
                   if (wlen > 0) 
                   {
      	               if (valid_incoming_message(tbuffer, wlen, pairi.remoteip, pairi.tcpport, "Server", "TLS"))
                       {
                        	last_rx_activity_time = now_ms;
                            pairi.connection = 1;
                       }
      	               #ifdef DEBUG  
      	               for ( int i=0;i<wlen;i++) 
      	               {
      	                   dbg_printf("%x ", tbuffer[i]);
	                   }
                       dbg_printf("\n");
                       #endif 
                       break;    
	               }
	               else if (wlen < 0) // ==0 server quit; if (length < 0) ,then something is wrong  
	               {
	               	    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
	               	    break;
	               }
                }
            }
            break;
          
        case SM_SSL_CLOSE_SOCK:
            dbg_printf("Shut down SSL\n");
            if (ssl != NULL)
            {
                SSL_shutdown(ssl);  
                SSL_free(ssl);
                SSL_CTX_free(ctx);
                ctx = NULL;
                ssl = NULL;
                //sleep(10);
            }
            close(fd);
            fd = -1;
            issetup_server_addr = false;
            ssl_tcp_state = SM_SSL_PREPARE;
            pairi.connection = 0;
            break;
                         
        default:
            break;
    }
}


int read_from_client (int filedes, char *buffer)
{
    int nbytes;
    
    nbytes = read (filedes, buffer, 50);
    if (nbytes < 0)
    {
        // Read error. 
        return -1;
    }
    else if (nbytes == 0)
        /* End-of-file. */
        return -1;
    else
        return nbytes;
    
}


//****************************************************************************
//  Function:
//     void single_input_to_multiple_relay_by_tcp(void)
//
//  Summary:    single input sensor send out message to multiple relay by TCP
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void single_input_to_multiple_relay_by_tcp(void)
{
    static enum _tcpState
    {
          SM_SERVER_PREPARE = 0,
          SM_CHECK_UPDATED,
          SM_CREATE_SOCK,
          SM_BIND,
          SM_LISTEN,
          SM_ACCEPT,
          SM_OPERATION,
          SM_CLOSE_SOCK
    } tcpstate = SM_SERVER_PREPARE;
    
    static struct sockaddr_in server_addr,client_addr; //,parter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    struct sockaddr_in new_client_addr;
    static int         client_len;
    static time_t      checktime;
    int                i,rc, on=1;
    
    //static fd_set  active_fd_set, write_fd_set;
    struct timeval     timeout;
    
    char               buffer[50];
    int                newmessage = 0;
    int                wlen;
    bool               done = false;
    static int         fd = -1;
    int                newsockfd;
    
    static uint64_t    last_rx_activity_time = 0;
    bool               allowed = false;
    
    static fd_set      active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    if (!(pairi.pair==1 && pairi.type==SERVER && pairi.crypto==0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            pairi.connection = 0; 
            clear_all_connectors();
        }
        else {
            return;
        }
    } 
    
    if (pairing_changed) {
        pairing_changed = false;
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
        }
        for (int sockfd : open_sockets) {
            close(sockfd);
        }
        open_sockets.clear();
        pairi.connection = 0; 
        tcpstate = SM_SERVER_PREPARE;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairi.connection) {
        tcpstate = SM_CLOSE_SOCK;
    }     

    switch (tcpstate)
    {
        case SM_SERVER_PREPARE:
            if (fd == -1) 
            {
                tcpstate = SM_CREATE_SOCK;
                dbg_printf("To create a new socket\n");
            }
            else 
            {
                tcpstate = SM_ACCEPT;
            }
            break;
            
        case SM_CREATE_SOCK:
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_SERVER_PREPARE;
            }
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(fd);
                fd = -1;
                break;
            }
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            for (i = 0; i < pairi.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairi.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairi.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairi.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairi.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            clear_all_connectors();
            //bzero(&parter_addr, sizeof(struct sockaddr_in));
            //parter_addr.sin_port = htons(pairi.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            
            checktime = time(NULL);
            tcpstate = SM_BIND;
            //dbg_printf("create tcp socket successfully!\n");
               break;
        case SM_BIND:
            //bind; if sucess return 0, otherwise return SOCKET_ERROR
            if (bind(fd, (struct sockaddr *)&server_addr, sizeof(struct sockaddr_in)) < 0)
            {
                if (time(NULL) - checktime > 5)
                {
                    tcpstate = SM_CLOSE_SOCK;
                    dbg_printf("SM_BIND failed\n"); 
                }
                break;
            }
            checktime = time(NULL);
            tcpstate = SM_LISTEN;
            dbg_printf("SM_BIND\n");
            break;
        case SM_LISTEN:
            if (listen(fd, FD_SETSIZE) < -1)
            {
                if (time(NULL) - checktime > 5) 
                {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
           
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            open_sockets.clear();
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set); 
            tcpstate = SM_ACCEPT;
            dbg_printf("SM_ACCEPT\n"); 
            break;               

        case SM_ACCEPT:
        case SM_OPERATION:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(fd, &active_fd_set); 
            write_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            read_fd_set = active_fd_set;
            //dbg_printf("errno = %d\n",errno);
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("fd = %d, errno = %d\n",fd, errno);
                sleep(2);
                tcpstate = SM_CHECK_UPDATED;;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            
            /* Check for incoming connections */
            if (FD_ISSET(fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
#if 0                
                if (newsockfd >= 0) {
                    /* Validate partner IP */
                    if (parter_addr.sin_addr.s_addr == 0 || parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                        FD_SET(newsockfd, &active_fd_set);
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        last_rx_activity_time = now_ms;
                        pairi.connection = 1;
                    } else {
                        close(newsockfd);
                        newsockfd = -1;
                    }
                }
#endif
                if (newsockfd >= 0) {
                    // Check if client IP is in the allowed partner list
                    allowed = false;
                    if (partner_addrs[0].sin_addr.s_addr == 0 && pairi.server_ip_count == 1) {
                        allowed = true;    
                    } else {
                        for (i = 0; i < pairi.server_ip_count; i++) {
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
                        pairi.connection = 1;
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
                if (FD_ISSET (sockfd, &read_fd_set))
                {
                    char rxbuff[18];
                    wlen = recv(sockfd, rxbuff, sizeof(rxbuff), 0);
                    if (wlen > 0)
                    {
                        // Get client IP and port
                        struct sockaddr_in peer_addr;
                        socklen_t addr_len = sizeof(peer_addr);
                        std::string client_ip = "";
                        int client_port = 0;
                        
                        if (getpeername(sockfd, (struct sockaddr*)&peer_addr, &addr_len) == 0) {
                            client_ip = inet_ntoa(peer_addr.sin_addr);
                            client_port = ntohs(peer_addr.sin_port);
                        }
                        
                        if (valid_incoming_message(rxbuff, wlen, client_ip, client_port, "Client", "TCP"))    
                        {
                            #ifdef DEBUG             
                            for (int k=0; k<10; k++) 
                            {
                                dbg_printf("%x ", rxbuff[k]);
                            }
                            dbg_printf("\n");
                            #endif
                            pairi.connection = 1;
                            last_rx_activity_time = now_ms;
                            break; //Only get one, it is ok to break the loop
                        }
                    }
                    else 
                    { 
                        close (sockfd);
                        tcpstate = SM_CHECK_UPDATED;
                        FD_CLR(sockfd, &read_fd_set);
                        FD_CLR(sockfd, &write_fd_set);
                        FD_CLR(sockfd, &active_fd_set);
                        it = open_sockets.erase(it);  // Remove and advance iterator
                        socket_closed = true;
                    }     
                }
                if (!socket_closed) {
                    ++it;
                }
            }
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets\n");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            
            if (is_new_message_ready == true && pairi.connection) {
                // Process all tracked sockets
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;
                
                    if (FD_ISSET (sockfd, &write_fd_set))
                    {
                        wlen = send(sockfd, message_buffer, MSGLENGTH, 0);
                        if (wlen != MSGLENGTH)  
                        { 
                            close (sockfd);
                            tcpstate = SM_CLOSE_SOCK;
                            FD_CLR(sockfd, &read_fd_set);
                            FD_CLR(sockfd, &write_fd_set);
                            FD_CLR(sockfd, &active_fd_set);
                            socket_closed = true;
                        }     
                    }
                    if (!socket_closed) {
                        ++it;
                    }
                }
                is_new_message_ready = false;
            }
                
            tcpstate = SM_CHECK_UPDATED;
            break;    

        case SM_CHECK_UPDATED:
            tcpstate = SM_SERVER_PREPARE;
            break;
            
          
        case SM_CLOSE_SOCK:
            close(fd);
            fd = -1;
            dbg_printf("close TCP socket\n");
            pairi.connection = 0;
            tcpstate = SM_SERVER_PREPARE;
            break;
          
        default:
             break;
    }
}

//****************************************************************************
//  Function:
//     void show_certs(SSL* ssl) 
//
//  Summary:     show the certificates (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void show_certs(SSL* ssl)                                                            
{   
    X509 *cert;                                                                     
    char *line;                                                                     
                                                                                    
    cert = SSL_get_peer_certificate(ssl);    /* Get certificates (if available) */     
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


//****************************************************************************
//  Function:
//     long get_ssl_socket(int fd ) 
//
//  Summary:     Get the SSL socket handle from the map (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
long get_ssl_socket(int fd )
{
    std::map<int, long>::iterator it = map_ssl_socket.find(fd);
 
    if (it != map_ssl_socket.end() )
        return it->second;
    return 0;
}

//****************************************************************************
//  Function:
//     void erase_ssl_socket(int fd) 
//
//  Summary:     To erase the SSL socket handle from the map (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void erase_ssl_socket(int fd)
{
    std::map<int,long>::iterator key = map_ssl_socket.find(fd);
    if(key != map_ssl_socket.end())
    {
          map_ssl_socket.erase(key);
    }
}
//****************************************************************************
//  Function:
//     void close_ssl_socket(void) 
//
//  Summary:     Shut down all SSL socket whose handle is in the map.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void close_ssl_socket(void)
{
    std::map<int,long>::iterator it;
    if (map_ssl_socket.empty())
         return;
    for(it = map_ssl_socket.begin(); it != map_ssl_socket.end();)
    {
        //close(it->first);
        SSL_shutdown((SSL*)it->second);  
        SSL_free((SSL*)it->second);
        map_ssl_socket.erase(it++);
    }
}


//****************************************************************************
//  Function:
//     void void single_input_to_multiple_relay_by_ssl(void)
//
//  Summary:    single input sensor send out message to multiple relay by ssl
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//
// *************************************************************************
void single_input_to_multiple_relay_by_ssl(void)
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
    } sslstate = SM_SSL_PREPARE;
    
    
    static struct sockaddr_in server_addr,client_addr; //, parter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    struct sockaddr_in newparter_addr;
    
    int            newsockfd;
    int            client_len;
    int            k, i;
                   
    static int     fd = -1;
    static SSL     *ssl = NULL;    
    static SSL_CTX *ctx = NULL;
  
    static time_t  checktime;
    int            rc, on=1;
    struct timeval timeout;
    
    char           buffer[50];
    int            newmessage = 0;
    int            wlen;
    bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    static uint64_t last_rx_activity_time = 0;
    
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;
    
    char           tbuffer[11];
    
    if (!(pairi.pair && pairi.type == SERVER && pairi.crypto))
    {                                              
        if (ctx != NULL || fd != -1) 
        {
            if (fd != -1)
            {
                dbg_printf("Close SSL fd\n");
                close(fd);
                fd = -1;
                for (i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &write_fd_set))
                    {
                        close (i);
                    }
                }
                clear_all_connectors();
            }
            if (ctx != NULL)
            {
               dbg_printf("Close SSL ctx\n");
               close_ssl_socket();
               SSL_CTX_free(ctx);
               ctx = NULL;
            }
            pairi.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        return;
    } 
    
    if (pairing_changed) {
        pairing_changed = false;
        if (ctx != NULL || fd != -1) 
        {
            if (fd != -1)
            {
                dbg_printf("Close SSL fd\n");
                close(fd);
                fd = -1;
                for (int i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &write_fd_set))
                    {
                        close (i);
                        FD_CLR(i, &write_fd_set); // Clear from the set after closing
                    }
                }
            }
            if (ctx != NULL)
            {
               dbg_printf("Close SSL ctx\n");
               close_ssl_socket();
               SSL_CTX_free(ctx);
               ctx = NULL;
            }
        }
        pairi.connection = 0;
        sslstate = SM_SSL_PREPARE;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairi.connection) {
        sslstate = SM_SSL_CLOSE_SOCK;
    }
    
    switch (sslstate)
    {
        case SM_SSL_PREPARE:
            if (fd != -1) 
            {
                sslstate = SM_SSL_ACCEPT;
            }
            else 
            {
                sslstate = SM_SSL_INIT;
            }
            break;
       
        case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            OpenSSL_add_ssl_algorithms (); //Load the algorithms library    // OpenSSL_add_all_algorithms();
            SSL_load_error_strings ();  //load error message 
            ctx = SSL_CTX_new( TLS_server_method() );
            if (NULL == ctx) 
            {
               sslstate = SM_SSL_PREPARE;
               break;
            }
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/input/certs/client.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/input/certs/client.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            SSL_CTX_set_mode(ctx, SSL_MODE_AUTO_RETRY);//no blocking, we need set this.
            sslstate = SM_SSL_CREATE_SOCK;
            clear_all_connectors();
            break;
           
        case SM_SSL_CREATE_SOCK: //create a normal socket
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(ctx);
                ctx = NULL;
                fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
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
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            for (i = 0; i < pairi.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairi.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairi.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairi.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairi.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            //parter_addr.sin_port = htons(pairi.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            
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
                    dbg_printf("SM_SSL_BIND failed\n"); 
                }
                break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            break;                                

        case SM_SSL_LISTEN: 
            if (listen(fd, FD_SETSIZE) < -1)  // backlog=FD_SETSIZE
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
            sslstate = SM_SSL_ACCEPT;
            dbg_printf("Enter into SM_SSL_ACCEPT\n");
             
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            
            open_sockets.clear();
            if (!map_ssl_socket.empty()) 
            {
               map_ssl_socket.clear();
            }
             //break;
             
        //case SM_TCP_ACCEPT:
        case SM_SSL_ACCEPT:
        case SM_SSL_OPERATION:    
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            write_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            read_fd_set = active_fd_set;
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                sslstate = SM_SSL_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("errno = %d, fd = %d\n",errno, fd);
                //sleep(6);
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout\n");
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
            }
            
            if (FD_ISSET (fd, &read_fd_set))  {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                
                if (newsockfd < 0)
                {
                    dbg_perror ("accept SSL");
                    sslstate = SM_SSL_CLOSE_SOCK;
                    break;
                }
#if 0                
                if (parter_addrs[0].sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                { //the ip of the parter is not valid ip 
                    close(newsockfd);
                    newsockfd = -1;
                    break;
                }
#endif
                // Check if client IP is in the allowed partner list
                allowed = false;
                if (partner_addrs[0].sin_addr.s_addr == 0 && pairi.server_ip_count == 1) {
                    allowed = true;    
                } else {
                    for (i = 0; i < pairi.server_ip_count; i++) {
                        if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                            allowed = true;
                            break;
                        }
                    }
                }
                
                if (allowed) {
                    ssl = SSL_new (ctx);
                    SSL_set_fd (ssl, newsockfd);
                    
                    k = SSL_accept (ssl);
                    if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                    {
                        //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        FD_SET (newsockfd, &active_fd_set);
                        map_ssl_socket.insert(std::pair<int, long>(newsockfd, (long)ssl));
                        pairi.connection = 1;
                        last_rx_activity_time = now_ms;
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
                    
                    sslptr = get_ssl_socket(sockfd);
                    if (sslptr == 0) //we can not find the SSL pointer in the map
                    {
                         SSL_shutdown((SSL*)sslptr);  
                         SSL_free((SSL*)sslptr);
                         
                         close (sockfd);
                         FD_CLR (sockfd, &read_fd_set);
                         FD_CLR (sockfd, &write_fd_set);
                         FD_CLR (sockfd, &active_fd_set);
                         it = open_sockets.erase(it);
                         socket_closed = true; 
                    }
                    
                    while (true) 
                    {
                        wlen = SSL_read((SSL*)sslptr, tbuffer, 10);
                        if (wlen > 0 || (time(NULL) - checktime > 3)) 
                            break;
                        usleep(10000); // Sleep briefly to prevent CPU overuse
                    }
                    
                    if (wlen > 0) 
                    {
                        dbg_printf("SSL_read wlen = %d\n",wlen);
                        if (valid_incoming_message(tbuffer, wlen, client_ip, client_port, "Client", "TLS")) {
                            #ifdef DEBUG  
                            for ( int i=0;i<wlen;i++) 
                            {
                                dbg_printf("%x ", tbuffer[i]);
                            }
                            dbg_printf("\n");
                            #endif 
                            pairi.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                        break;    //Only get one, it is ok to break the loop
                    }
                    else if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                    {
                        close (sockfd);
                        erase_ssl_socket(sockfd); //Remove the SSL pointer from map
                        FD_CLR (sockfd, &read_fd_set);
                        FD_CLR (sockfd, &write_fd_set);
                        FD_CLR (sockfd, &active_fd_set);
                        SSL_shutdown((SSL*)sslptr);  
                        SSL_free((SSL*)sslptr);
                        it = open_sockets.erase(it);
                        socket_closed = true; 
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
          
            if (is_new_message_ready == true && pairi.connection)
            {
                is_new_message_ready = false;
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;
                    if (FD_ISSET (sockfd, &write_fd_set)) {
                        sslptr = get_ssl_socket(sockfd);
                        if (sslptr == 0) {//we can not find the SSL pointer in the map
                            close (sockfd);
                            FD_CLR (sockfd, &read_fd_set);
                            FD_CLR (sockfd, &write_fd_set);
                            FD_CLR (sockfd, &active_fd_set);
                            it = open_sockets.erase(it);
                            socket_closed = true; 
                            SSL_shutdown((SSL*)sslptr);  
                            SSL_free((SSL*)sslptr);                             
                        }
                        else {
                            wlen = SSL_write( (SSL*)sslptr, message_buffer, MSGLENGTH);
                            if (wlen != MSGLENGTH) {
                                close (sockfd);
                                FD_CLR (sockfd, &read_fd_set);
                                FD_CLR (sockfd, &write_fd_set);
                                FD_CLR (sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true; 
                                erase_ssl_socket(sockfd); //Remove the SSL pointer from map
                                SSL_shutdown((SSL*)sslptr);  
                                SSL_free((SSL*)sslptr);
                            }  
                        } 
                    }
                    if (!socket_closed) {
                        ++it;
                    }
                }
            }
            sslstate = SM_SSL_CHECK_UPDATED;
            break;      

        case SM_SSL_CHECK_UPDATED:
            if (map_ssl_socket.empty()) 
               pairi.connection = 0; 
            else 
               pairi.connection = 1;   
            
            sslstate = SM_SSL_PREPARE;
            break;
          
        case SM_SSL_CLOSE_SOCK:
            close_ssl_socket();
            if (ctx != NULL) 
            {
                SSL_CTX_free(ctx);
            }
            if (fd != -1)  
            {  
                close(fd);
                fd = -1;
            }
            sslstate = SM_SSL_PREPARE;
            pairi.connection = 0;
            break;
                         
        default: 
            sslstate = SM_SSL_CLOSE_SOCK;
            break;
    }
}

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
       // dbg_printf("Interface %s is %s\n", interface, state);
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
    static time_t checktime;
    static int link0 = 0,link1 = 0;
    static unsigned char firsttime = 1;
    
    if (time(NULL) - checktime > 3 || firsttime) 
    {
        checktime = time(NULL);
        link0 = get_link_status("/sys/class/net/eth0/operstate");
        link1 = get_link_status("/sys/class/net/eth1/operstate");
        if (firsttime)
            firsttime = 0;
    }

    // Return 1 if either eth0 or eth1 is up
    return link0 || link1;
}

std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void sendout_input_status_thread()
{
    while (running)
    {
        sendout_input_status();  // blocking call
        if (pairi.pair == 1)
            usleep(10000); // sleep 10 ms
        else 
            sleep(3);
    }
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
void scan_and_update_speeds(void)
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



/**
 * @brief Main update thread that periodically refreshes configuration, monitors connectors, and updates system status
 * 
 * This thread runs continuously and performs the following tasks at regular intervals:
 * 
 * **Every Loop (500ms):**
 * - Fetches pairing configuration from database
 * - Checks Ethernet cable connection status (eth0/eth1)
 * - Fetches input configuration from database
 * - Records input status changes to database (with email notifications)
 * 
 * **Every 2 seconds (4 loops):**
 * - Checks for stale/offline connectors (heartbeat timeout detection)
 * - Updates TCP bitmask based on active connectors
 * - Handles connection alarms (LEDs, logging, email notifications)
 * 
 * **Every 50 seconds (100 loops):**
 * - Scans and updates Ethernet interface speeds (eth0/eth1)
 * 
 * **Every 5 minutes (600 loops):**
 * - Cleans up old connector cache entries (inactive for >5 minutes)
 * 
 * The thread also detects configuration changes and notifies other threads via
 * the `pairing_changed` atomic flag.
 * 
 * @note Loop timing is controlled by a 500ms sleep at the end of each iteration
 * @note Total cycle time for each task is approximate due to execution time
 * 
 * @global running          Atomic flag controlling thread execution
 * @global pairi            Global pairing configuration structure
 * @global isconnectable    Global flag indicating Ethernet cable status
 * @global pairing_changed  Atomic flag set when configuration changes
 * 
 * @see get_pair_conf()      Fetches pairing configuration from database
 * @see cable_is_pluged()    Checks Ethernet cable connection status
 * @see get_input_conf()     Fetches input configuration from database
 * @see record_input_status_database()  Records input status changes
 * @see check_stale_connectors()        Detects and removes stale connectors
 * @see handle_connection_alarm()        Manages connection alarm system
 * @see scan_and_update_speeds()         Updates Ethernet interface speeds
 * @see cleanup_connector_cache()        Removes old cache entries
 */
void update_thread()
{
    static time_t last_cache_cleanup = 0;
    static int stale_check_counter = 0;
    static int speed_check_counter = 0;
    static int loop_counter = 0;
    
    while (running)
    {
        // ========== FETCH PAIRING CONFIGURATION ==========
        bool updated = get_pair_conf();
        
        // ========== CHECK ETHERNET CABLE STATUS ==========
        isconnectable = cable_is_pluged();
        
        // ========== HANDLE CONFIGURATION CHANGE OR CABLE DISCONNECT ==========
        if (updated || !isconnectable) {
            dbg_printf("⚠️ [update_thread] Configuration change or cable disconnect detected! ");
            if (updated) dbg_printf("(config updated) ");
            if (!isconnectable) dbg_printf("(cable disconnected) ");
            dbg_printf("\n");
            pairi.connection = 0;
            pairing_changed = true;  // notify other threads
        }
        
        // ========== FETCH INPUT CONFIGURATION ==========
        get_input_conf();
        
        // ========== RECORD INPUT STATUS TO DATABASE ==========
        record_input_status_database();
        
        // ========== STALE CONNECTOR CHECK (Every 2 seconds) ==========
        stale_check_counter++;
        dbg_printf("⏱️ [update_thread] Stale check counter: %d/4\n", stale_check_counter);
        
        if (stale_check_counter >= 4) {
            dbg_printf("🔍 [update_thread] *** RUNNING STALE CONNECTOR CHECK *** (every 2 seconds)\n");
            stale_check_counter = 0;
            
            dbg_printf("📊 [update_thread] Current active connectors before check: %zu\n", 
                       discovered_connectors.size());
            
            check_stale_connectors();
            dbg_printf("✅ [update_thread] Stale connector check completed\n");
            
            dbg_printf("🚨 [update_thread] Handling connection alarm...\n");
            handle_connection_alarm();
            dbg_printf("✅ [update_thread] Connection alarm handling completed\n");
            dbg_printf("📊 [update_thread] Active connectors after check: %zu\n", 
                       discovered_connectors.size());
        }
        
        // ========== SPEED CHECK (Every 50 seconds) ==========
        speed_check_counter++;
        if (speed_check_counter >= 100) {
            speed_check_counter = 0;
            scan_and_update_speeds();
        }
        
        // ========== CACHE CLEANUP (Every 5 minutes) ==========
        loop_counter++;
        if (loop_counter >= 600) {
            loop_counter = 0;
            cleanup_connector_cache();
        }
        
        // ========== SLEEP UNTIL NEXT CYCLE ==========
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}


void get_input_status_thread()
{
    while (running)
    {
        update_input_status_and_build_message();
        if (pairi.pair == 1)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        else 
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}


int main() 
{ 
    init_app();
    
    pairi.connection = 0;
    
    std::thread t1(sendout_input_status_thread);
    std::thread t2(update_thread);
    std::thread t3(get_input_status_thread);

    t1.join();
    t2.join();
    t3.join();

    return 0;
}



  

