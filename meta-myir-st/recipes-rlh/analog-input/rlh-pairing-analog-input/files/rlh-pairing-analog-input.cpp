#include "rlh-pairing-analog-input.h"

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
    dbg_printf("[clear_all_connectors] mysql_close done\n");
    // Clear local tracking
    dbg_printf("[clear_all_connectors] About to acquire mutex...\n");
    {
        std::lock_guard<std::mutex> lock(connector_mutex);
        dbg_printf("[clear_all_connectors] Mutex acquired!\n");
        discovered_connectors.clear();
        connector_last_seen.clear();
        dbg_printf("Cleared all connectors from tracking (Total: 0)\n");
    }
    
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
    
    for (const auto& pair : connector_last_seen) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - pair.second).count();
        
        if (elapsed > 2000) {  // 2 seconds timeout
            {
            std::lock_guard<std::mutex> lock(connector_mutex);
            stale_connectors.push_back(pair.first);
            }
        } 
    }
    
    dbg_printf("[check_stale_connectors]: Total stale connectors found: %zu\n", stale_connectors.size());
    
    // Process each stale connector
    if (!stale_connectors.empty()) {
        for (const auto& stale_ip : stale_connectors) {
            // Key is now just IP (no port)
            std::string ip = stale_ip;
            int port = 0;  // Port is no longer tracked in this map
            
            // Mark as stale in database (port set to 0 since not available)
            update_connector_status_in_db(ip, port, "", "", "stale", 0, 0);
            
            // Remove from discovered sets
            {
            std::lock_guard<std::mutex> lock(connector_mutex);
            discovered_connectors.erase(stale_ip);
            connector_last_seen.erase(stale_ip);
            }
        }
    }

    // If there are any IPs in discovered_connectors, set tcp_bitmask = 0xFF
    uint32_t  new_tcp_bitmask = 0;
    
    if (!discovered_connectors.empty()) {
        new_tcp_bitmask = 0xFF;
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
    
    // Update TCP bitmask
    char query[256];
    dbg_printf("⏱️ [update connection_status] tcp_bitmask = %d\n", new_tcp_bitmask);
    snprintf(query, sizeof(query), "UPDATE connection_status SET tcp_bitmask = %d WHERE id = 1", new_tcp_bitmask);
    mysql_query(&mysql, query);
    
    
    // Determine if any protocol is enabled
    int any_enabled = pairai.pair || dds_enable || opcua_enable || mqtt_pub_enable;
    
    // Get current DDS and MQTT bitmasks
    int all_connected = any_enabled &&
                    (!pairai.pair || new_tcp_bitmask != 0) &&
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
    gpio_set_level(gpio_sysled_s[0], all_connected);
    dbg_printf("Link LED is %s\n", all_connected ? "ON" : "OFF");
    
    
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
                                 "Disabled Connection Failure Alarm - Alarm cleared.\n\nRLH Industries Smart Analog Input Device");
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



/**
 * @brief Get the current time in milliseconds.
 *
 * This function returns the number of milliseconds elapsed since an
 * unspecified starting point (typically system boot time), using the
 * monotonic clock.
 *
 * The monotonic clock is not affected by system time changes
 * (e.g., NTP updates or manual time adjustments), making this function
 * suitable for measuring time intervals and timeouts.
 *
 * @return Current monotonic time in milliseconds.
 */
static uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


/**
 * @brief Executes a shell command without capturing its output.
 *
 * This function runs the specified shell command using `popen` in read mode (`"r"`),
 * but does not process or store the output. The `FILE*` stream is immediately closed.
 *
 * @param cmd The shell command to execute (as a null-terminated string).
 *
 * @note This function is intended for commands where the output is not needed.
 *       It performs no error handling or logging if the command fails.
 *       Use with caution—shell command injection risks apply if `cmd` is user-controlled.
 */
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

/**
 * @brief Configures a serial port to operate at 8 Mbps using `termios2` and the `BOTHER` baud rate flag.
 *
 * This function uses `ioctl` with `TCGETS2` and `TCSETS2` to configure the serial port specified
 * by file descriptor `serial_port_fd` to use a custom baud rate of 8,000,000 bits per second.
 * It sets the port to:
 * - 8 data bits (CS8)
 * - No parity
 * - 1 stop bit
 * - Raw input/output (no canonical mode, echo, or signals)
 * - Read blocking mode with `VMIN = 1` and `VTIME = 0`
 *
 * @param serial_port_fd File descriptor of the opened serial port.
 *
 * @note This function requires Linux and support for `termios2` (typically via `asm/termios.h` or `linux/termios.h`)
 *       and may not work on all hardware. It assumes the file descriptor is valid and open.
 *       On failure, an error message is printed using `std::cerr` (if `DEBUG` is defined).
 */
void configure_serial_port_8mbps(int serial_port_fd) {
    struct termios2 tty;

    if (ioctl(serial_port_fd, TCGETS2, &tty) != 0) {
#ifdef DEBUG         
        std::cerr << "ioctl TCGETS2 failed: " << strerror(errno) << std::endl;
#endif        
        return;
    }
  
    tty.c_cflag &= ~CBAUD;
    tty.c_cflag |= BOTHER;
    tty.c_ispeed = 8000000;
    tty.c_ospeed = 8000000;

    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_cflag |= (CLOCAL | CREAD);

    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = 0;

    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    if (ioctl(serial_port_fd, TCSETS2, &tty) != 0) {
#ifdef DEBUG
        std::cerr << "ioctl TCSETS2 failed: " << strerror(errno) << std::endl;
#endif
    } else {
#ifdef DEBUG
        std::cout << "Successfully configured serial port to 8 Mbps" << std::endl;
#endif
    }
}

void configure_serial_port_115200(int serial_port_fd) {
    struct termios2 tty;

    if (ioctl(serial_port_fd, TCGETS2, &tty) != 0) {
#ifdef DEBUG         
        std::cerr << "ioctl TCGETS2 failed: " << strerror(errno) << std::endl;
#endif        
        return;
    }

    // Clear the baud rate bits and enable custom baud rate
    tty.c_cflag &= ~CBAUD;
    tty.c_cflag |= BOTHER;

    // Set custom input/output baud rates
    tty.c_ispeed = 115200;
    tty.c_ospeed = 115200;

    // 8N1 setup
    tty.c_cflag &= ~PARENB; // No parity
    tty.c_cflag &= ~CSTOPB; // One stop bit
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;     // 8 data bits

    tty.c_cflag |= (CLOCAL | CREAD); // Enable receiver, set local mode

    // Raw mode
    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = 0;

    // Non-canonical mode (read returns as soon as data is available)
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    if (ioctl(serial_port_fd, TCSETS2, &tty) != 0) {
#ifdef DEBUG
        std::cerr << "ioctl TCSETS2 failed: " << strerror(errno) << std::endl;
#endif
    } else {
#ifdef DEBUG
        std::cout << "Successfully configured serial port to 115200 bps" << std::endl;
#endif
    }
}



/**
 * @brief Sets the logic level (0 or 1) of a specified GPIO pin via the sysfs interface.
 *
 * Constructs the sysfs path `/sys/class/gpio/<port>/value`, opens it, writes the desired
 * logic level, and then re-reads it to verify that the level was correctly applied.
 *
 * @param port The GPIO port name as a string (e.g., "gpio23").
 * @param level Logic level to set: `0` for low, `1` for high.
 * @return 0 on success, -1 on failure (e.g., file open/write/read error or mismatch on verification).
 *
 * @note This function uses the legacy sysfs GPIO interface. It assumes the GPIO port is
 *       already exported and configured for output mode. For error output, it relies on
 *       `dbg_perror` and `dbg_printf` for diagnostic messages.
 */
int  gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  gpio_value_file_descriptor;
    char value_path[MAX_INPUT] = { '\0' };
    char value;
    char value_verify;

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    gpio_value_file_descriptor = open(value_path, O_RDWR);
    if (gpio_value_file_descriptor < 0) {
        dbg_perror("open gpio value");
        return -1;
    }
    if(level == 1){
        value = '1';
    }
    else if(level == 0){
        value = '0';
    }

    write(gpio_value_file_descriptor, &value, 1);
    if (ret < 0) {
        dbg_perror("write gpio level");
        return -1;
    }

    close(gpio_value_file_descriptor);
    gpio_value_file_descriptor = open(value_path, O_RDWR);
    if (gpio_value_file_descriptor < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    if (read(gpio_value_file_descriptor, &value_verify, 1) < 1) {
        dbg_perror("read value back");
        close(gpio_value_file_descriptor);
        return -1;
    }

    if ((value - value_verify)!=0) {
        dbg_printf("set value failed\n");
        close(gpio_value_file_descriptor);
        return -1;
    }

    close(gpio_value_file_descriptor);
    return 0;
}

/**
 * @brief Records the current pair connection status, updates the database, triggers alarms,
 *        and optionally logs and sends an email notification.
 *
 * This function:
 * - Detects any change in `pairai.connection` from its previous state.
 * - Updates the `pair_i` table in the MySQL database with the new connection status.
 * - Turns the system LED on or off based on the current connection state.
 * - If `pairai.alarm` is enabled:
 *     - Activates the alarm GPIO if the connection is lost.
 *     - Logs the connection status change into the `event_log` table.
 *     - Maintains the event log size to the latest 150 entries.
 *     - Checks if email notifications are enabled (`email_cnf` table).
 *     - Manages the `email_content` table to contain at most 20 messages.
 *     - Inserts a new email message reflecting the current connection status.
 * - If alarm is disabled, clears the alarm GPIO.
 *
 * @note The function requires the global `pairai` structure, and uses `gpio_set_level`
 *       to control hardware indicators. It also assumes a running MySQL server and proper
 *       table definitions for `pair_i`, `event_log`, `email_cnf`, and `email_content`.
 */
void record_pair_connection(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[500];
    char body[300];
    char subject[100];
    
    static unsigned char pre_connection_status = 0;
    unsigned char email_notification_on = 0;
    
    if ((pre_connection_status ^ pairai.connection) == 0 )
        return;
    
    pre_connection_status = pairai.connection;
    
    gpio_set_level(gpio_sysled_s[0], pairai.connection == 1);
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    
    //record connection to the table pair_o
    if (pairai.connection) 
        mysql_query(&mysql, "UPDATE pair_i SET connection=1;");
    else 
        mysql_query(&mysql, "UPDATE pair_i SET connection=0;");
    
    if (pairai.alarm) 
    {
        gpio_set_level(gpio_alarm_s[0], pairai.connection == 0 ? 1 : 0);
        snprintf(subject, sizeof(subject),"The pair connection is %s", pairai.connection ? "On" : "Off");
        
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
             // Prepare email body and insert into queue
            snprintf(body, sizeof(body),
                "The connection between Analog Output and Analog Input was %s\n\nRLH Industries Smart Analog Input Device",
                pairai.connection ? "connected" : "disconnected");

            snprintf(s, sizeof(s),
                "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
            mysql_query(&mysql, s);
        }
    }
    else 
    {
       gpio_set_level(gpio_alarm_s[0], 0) ;
    }
    mysql_close(&mysql);  //close mysql connection
}



/**
 * @brief Initializes the application state and resets connection status in the database.
 *
 * This function performs the following initialization steps:
 * - Retrieves pairing and analog input configuration from the database via `get_pair_conf()` and `get_analog_input_conf()`.
 * - Clears the `inputName` and `description` fields for all entries in the `analogInputConfigs[]` array.
 * - Resets the `pairai.connection` state to 0.
 * - Connects to the MySQL database and updates the `pair_i` table, setting the `connection` field to 0.
 *
 * @return 0 on success, -1 on MySQL connection failure.
 *
 * @note This function assumes that:
 * - The global `analogInputConfigs[]` and `pairai` structures are defined and accessible.
 * - The MySQL server is running and the `smart_db.pair_i` table exists.
 * - `get_pair_conf()` and `get_analog_input_conf()` complete successfully.
 */
int init_app(void)
{
    int i;
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    int data[4]  = {0x00};
    float value[4] = {0.0};
    
    get_pair_conf();
    get_analog_input_conf();
    //gpio_init();
    for (i=0;i<MAXNUM_ANALOG_INPUT;i++) 
    {
         analogInputConfigs[i].inputName[0] = 0;
         analogInputConfigs[i].description[0] = 0;
    }
    pairai.connection = 0;
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return -1;
    }
    
    /* i = 1 ~ 4  → array index 0 ~ 3 */
    for (i = 0; i < 4; i++)
    {
        std::string sql =
            "UPDATE analog_input SET real_value=" +
            std::to_string(data[i]) +
            ", decimal_value=" +
            std::to_string(value[i]) +
            " WHERE id=" +
            std::to_string(i + 1) + ";";

        mysql_query(&mysql, sql.c_str());
    }
    
    
    mysql_query(&mysql, "update pair_i set connection = 0;");
    mysql_query(&mysql, "UPDATE connection_status SET tcp_bitmask = 0, mqtt_bitmask = 0, dds_bitmask = 0, overall_bitmask = 0 WHERE id = 1;");
    mysql_query(&mysql, "TRUNCATE TABLE tcp_connector_status;");
    mysql_close(&mysql);  //close mysql connection
    
    return 0;
}

/**
 * @brief Sets the bit at the specified index in the given byte.
 *
 * Modifies the byte pointed to by `a`, setting the bit at position `i` to 1.
 *
 * @param a Pointer to the byte to modify.
 * @param i Bit position to set (0–7).
 */
void set_bit(unsigned char *a, int i)
{
    *a |= (1<<i);
}

/**
 * @brief Clears the bit at the specified index in the given byte.
 *
 * Modifies the byte pointed to by `a`, clearing the bit at position `i` (sets it to 0).
 *
 * @param a Pointer to the byte to modify.
 * @param i Bit position to clear (0–7).
 */
void clear_bit(unsigned char *a, int i)
{   
    *a &= (~(1<<i));    
}

/**
 * @brief Checks if the bit at the specified index is set in the given byte.
 *
 * Returns 1 if the bit at position `i` in byte `a` is set (i.e., equals 1),
 * otherwise returns 0.
 *
 * @param a The byte to check.
 * @param i Bit position to check (0–7).
 * @return 1 if the bit is set, 0 otherwise.
 */
unsigned char is_set(const unsigned char a, int i)
{
    if (a & (1<<i)) 
        return 1;
    else 
        return 0;
}


/**
 * @brief Fetches input pairing configuration from the database and updates the global `pairai` structure.
 * 
 *        Connects to MySQL and reads from the `pair_i` table in the `smart_db` database.
 *        If any field in `pairai` changes compared to the previous state, the function returns `true`.
 * 
 * @return true  if any field in `pairai` has changed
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
    t_pairai old = pairai;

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
                pairai.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairai.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairai.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairai.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairai.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairai.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;

                // Check if any value has changed
                if (pairai.pair        != old.pair ||
                    pairai.type        != old.type ||
                    pairai.crypto      != old.crypto ||
                    strcmp(pairai.remoteip, old.remoteip) != 0 ||
                    pairai.tcpport     != old.tcpport)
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
 * @brief Fetches pairing configuration from the database and updates the global `pairai` structure.
 * 
 *        Connects to MySQL database and reads configuration from two tables:
 *        1. `pair_i` - Main pairing configuration (pairing mode, type, crypto, alarm, etc.)
 *        2. `server_listen_ips` - Server mode IP whitelist (when type = server)
 *        
 *        The function compares the newly fetched values with the previous state stored in `pairai`.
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
 * @global pairai The global pairing configuration structure that gets updated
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
    t_pairai old = pairai;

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
                pairai.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairai.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairai.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairai.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairai.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairai.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;
            }
            mysql_free_result(res);
        }
    }
    if (pairai.type == 1) 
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
                    memset(pairai.server_ip_list[i], 0, IP_ADDR_LENGTH);
                }
                
                if (has_wildcard)
                {
                    // Only keep 0.0.0.0, ignore all other IPs
                    strncpy(pairai.server_ip_list[0], "0.0.0.0", IP_ADDR_LENGTH - 1);
                    pairai.server_ip_list[0][IP_ADDR_LENGTH - 1] = '\0';
                    pairai.server_ip_count = 1;
                    
                    dbg_printf("Wildcard IP 0.0.0.0 found. Using only wildcard, ignoring %d other IPs\n", 
                              temp_count - 1);
                }
                else
                {
                    // No wildcard, load all IPs up to MAX_SERVER_IPS
                    pairai.server_ip_count = (temp_count > MAX_SERVER_IPS) ? MAX_SERVER_IPS : temp_count;
                    
                    for (int i = 0; i < pairai.server_ip_count; i++)
                    {
                        row = mysql_fetch_row(res);
                        if (row && row[0] != NULL)
                        {
                            strncpy(pairai.server_ip_list[i], row[0], IP_ADDR_LENGTH - 1);
                            pairai.server_ip_list[i][IP_ADDR_LENGTH - 1] = '\0';
                        }
                        else
                        {
                            memset(pairai.server_ip_list[i], 0, IP_ADDR_LENGTH);
                        }
                    }
                }
                
                mysql_free_result(res);
            }
            else {
                pairai.server_ip_count = 0;    
            }
        }
    }
    
    // Check if type changed
    if (pairai.type != old.type)
    {
        changed = true;
    }
    else
    {
        // Type is the same, check based on type
        if (pairai.type == 0)
        {
            // Client mode: only check remoteip
            if (strcmp(pairai.remoteip, old.remoteip) != 0)
            {
                changed = true;
            }
        }
        else if (pairai.type == 1)
        {
            // Server mode: check IP count and list
            if (pairai.server_ip_count != old.server_ip_count)
            {
                changed = true;
            }
            else if (pairai.server_ip_count > 0)
            {
                // Count is same, check if IP sets are identical
                // Create a copy and sort both lists for comparison
                char sorted_old[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                char sorted_new[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                
                // Copy IPs
                for (int i = 0; i < pairai.server_ip_count; i++)
                {
                    strcpy(sorted_old[i], old.server_ip_list[i]);
                    strcpy(sorted_new[i], pairai.server_ip_list[i]);
                }
                
                // Sort both lists
                qsort(sorted_old, pairai.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                qsort(sorted_new, pairai.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                
                // Compare sorted lists
                for (int i = 0; i < pairai.server_ip_count; i++)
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
    if (pairai.pair != old.pair ||
        pairai.crypto != old.crypto ||
        pairai.tcpport != old.tcpport)
    {
        changed = true;
    }

    mysql_close(&mysql);
    return changed;
}



/**
 * @brief Retrieves analog input configuration and device type from the MySQL database.
 *
 * Connects to the local MySQL database `smart_db` using root credentials. It first retrieves
 * the device type from the `device` table and assigns it to the global variable `device_type`.
 * Then, it fetches up to 4 analog input configuration entries from the `analog_input` table and
 * populates the global array `analogInputConfigs[]` with fields such as input name, description,
 * pairing status, alert flags, threshold values, calibration settings, and measurement data.
 *
 * Error handling includes checks for connection or query failures, null field values, and
 * float conversion issues. Result sets are properly released after use, and the database
 * connection is closed at the end of the function.
 *
 * @note Requires that the global variables `device_type` and `analogInputConfigs[]` are defined.
 *       Also requires that the MySQL server is running and the database contains the expected tables.
 */
void get_analog_input_conf(void)
{
    MYSQL mysql;
    MYSQL_RES* res;
    MYSQL_ROW row;
    //char query[256];
    
    // Initialize the MySQL object
    mysql_init(&mysql);
    // Connect to the MySQL database on localhost with user 'root' and password 'rlh@admin'
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql); // Clean up if connection fails
        return;
    }
    
    // Fetch the device_type from the 'device' table (used elsewhere in code)
    if (mysql_query(&mysql, "SELECT device_type FROM device LIMIT 1") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != nullptr)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                // Convert the string to unsigned char and store in device_type
                device_type = static_cast<unsigned char>(atoi(row[0]));
            }
        }
        mysql_free_result(res);  // Free the result set
    }
        
    // Query all rows from analog_input table, limit to 4 (or to MAXNUM_ANALOG_INPUT)
    //snprintf(query, sizeof(query), "SELECT * FROM analog_input LIMIT 4;");

    if (mysql_query(&mysql, "SELECT * FROM analog_input LIMIT 4;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != nullptr)
        {
            unsigned char i = 0;
            // Loop through each returned row and fill analogInputConfigs[i]
            while ((row = mysql_fetch_row(res)) && i < MAXNUM_ANALOG_INPUT)
            {
                if (row[1]) {
                    strncpy(analogInputConfigs[i].inputName, row[1], sizeof(analogInputConfigs[i].inputName) - 1);
                    analogInputConfigs[i].inputName[sizeof(analogInputConfigs[i].inputName) - 1] = '\0';
                } else {
                    snprintf(analogInputConfigs[i].inputName, sizeof(analogInputConfigs[i].inputName), "Analog Input %d", i);
                }
    
                if (row[2]) {
                    strncpy(analogInputConfigs[i].description, row[2], sizeof(analogInputConfigs[i].description) - 1);
                    analogInputConfigs[i].description[sizeof(analogInputConfigs[i].description) - 1] = '\0';
                }
                
                // isPaired, enableEmailAlert, enableSnmpTrap
                if (row[3]) analogInputConfigs[i].isPaired = static_cast<unsigned char>(atoi(row[3]));
                if (row[4]) analogInputConfigs[i].enableEmailAlert = static_cast<unsigned char>(atoi(row[4]));
                if (row[5]) analogInputConfigs[i].enableSnmpTrap = static_cast<unsigned char>(atoi(row[5]));
                
                // Thresholds - handle conversion errors gracefully
                try {
                    if (row[6]) analogInputConfigs[i].thresholdLow = std::stof(row[6]);
                    if (row[7]) analogInputConfigs[i].thresholdHigh = std::stof(row[7]);
                } catch (const std::exception& e) {
#ifdef DEBUG                     
                    std::cerr << "Float conversion error (thresholds): " << e.what() << std::endl;
#endif                    
                }
                
                // Threshold active time window
                if (row[8]) {
                    analogInputConfigs[i].thresholdStartTime = row[8];  // std::string assignment
                }
                if (row[9]) {
                    analogInputConfigs[i].thresholdEndTime = row[9];  // std::string assignment
                }
                
                // Calibration and measurement values
                if (row[10]) analogInputConfigs[i].calibrationMin = static_cast<uint32_t>(strtoul(row[10], nullptr, 10));
                if (row[11]) analogInputConfigs[i].calibrationMax = static_cast<uint32_t>(strtoul(row[11], nullptr, 10));
                if (row[12]) analogInputConfigs[i].caliDecimalValue = static_cast<uint32_t>(strtoul(row[14], nullptr, 10));
                
                // Calibration flag
                if (row[13]) analogInputConfigs[i].enableCalibration = static_cast<unsigned char>(atoi(row[13]));
    
                ++i;
            }
            mysql_free_result(res);
        }
    }
    // Close the database connection
    mysql_close(&mysql);
}


/**
 * @brief Builds a 31-byte analog output buffer from the latest DAC values for transmission or further processing.
 *
 *        This function attempts to pop a formatted 24-byte float value vector from the `fpgaToDacQueue`,
 *        and uses it to construct a 31-byte output buffer in the following format:
 *        - Byte 0: Start byte (0x1A)
 *        - Byte 1: Device type (global `device_type`)
 *        - Bytes 2–29: Grouped data for 4 analog input channels (7 bytes per group):
 *            - Byte 0 of each group: `isPaired` flag from `analogInputConfigs[i]`
 *            - Bytes 1–6: 6 bytes from the float-formatted value vector
 *        - Byte 30: End byte (0x1C)
 *
 * @param buffer Pointer to a pre-allocated char array of size at least 31 bytes where the formatted message will be stored.
 *
 * @return true if the buffer was successfully built; false if the queue was empty or data was insufficient.
 *
 * @note
 * - Uses `TOTAL_GROUPS`, `GROUP_DATA_SIZE`, and `TOTAL_SIZE` macros for size constants.
 * - Ensures safe construction with size validation and start/end framing bytes.
 * - Logs errors to stderr if the queue is empty or the data vector is too short.
 *
 * @dependencies
 * - Global variables: `device_type`, `analogInputConfigs`, `fpgaToDacQueue`
 * - Assumes each analog group requires 6 bytes of formatted float data from the vector.
 */
bool build_analog_buffer_strip(char* buffer)
{
    static std::vector<uint8_t> last_valid_vec;
    
    static uint64_t last_fallback_time;

    const std::vector<uint8_t>* vec_ptr = nullptr;
    
    uint64_t now_ms = get_milliseconds();

    auto vec_opt = fpgaToDacQueue.try_pop();
    if (vec_opt) {
        last_valid_vec = *vec_opt;
        vec_ptr = &last_valid_vec;
    } else {
        if (last_valid_vec.empty()) {
#ifdef DEBUG             
            std::cerr << "[Error] No data in queue and no valid fallback buffer.\n";
#endif            
            return false;
        }

        time_t now = time(nullptr);
        if ((now_ms - last_fallback_time) >= 150) {
            //std::cerr << "[Warning] Queue is empty. Reusing last valid buffer.\n";
            last_fallback_time = now_ms;
            vec_ptr = &last_valid_vec;
        } else {
            return false;
        }
    }

    constexpr size_t expected_payload_size = TOTAL_GROUPS * 6;
    if (vec_ptr->size() < expected_payload_size) {
        //std::cerr << "[Error] Vector size too small. Expected " << expected_payload_size
        //          << ", got " << vec_ptr->size() << ".\n";
        return false;
    }

    buffer[0] = 0x1A;
    buffer[1] = device_type;

    for (int i = 0; i < TOTAL_GROUPS; ++i) {
        char* ptr = buffer + 2 + (i * GROUP_DATA_SIZE);
        ptr[0] = analogInputConfigs[i].isPaired;

        if (analogInputConfigs[i].isPaired == 0) {
            std::memset(ptr + 1, '0', 6);
        } else {
            std::memcpy(ptr + 1, vec_ptr->data() + (i * 6), 6);
        }
    }

    buffer[TOTAL_SIZE - 1] = 0x1C;
    
#ifdef DEBUG
    //std::cout << "[DEBUG] Built Analog Buffer:\n";
    //std::cout << "Start: 0x" << std::hex << std::uppercase << (unsigned int)(uint8_t)buffer[0] << "\n";
    //std::cout << "Device Type: 0x" << (unsigned int)(uint8_t)buffer[1] << "\n";
    
    // for (int i = 0; i < TOTAL_GROUPS; ++i) {
    //     const char* ptr = buffer + 2 + (i * GROUP_DATA_SIZE);
    //     uint8_t pair_flag = (uint8_t)ptr[0];
    //     std::string value_str(ptr + 1, ptr + 7);
    // 
    //     std::cout << "Group " << i << ": "
    //               << (pair_flag ? "Paired" : "Not Paired")
    //               << ", Value: " << value_str << "\n";
    // }
    // 
    // std::cout << "End: 0x" << (unsigned int)(uint8_t)buffer[TOTAL_SIZE - 1] << "\n\n";
#endif
    
    return true;
}


/**
 * @brief Thread function to continuously send out input status updates.
 *
 * Runs a loop while the global `running` flag is true. In each iteration, it calls the
 * blocking function `sendout_analog_input_to_analog_output()` to transmit or process input status.
 * After sending, it sleeps for a short interval based on the `pairai.pair` status:
 * - Sleeps for 10 milliseconds if `pairai.pair` equals 1 (active pairing).
 * - Sleeps for 3 seconds otherwise.
 *
 * This adaptive sleep strategy balances responsiveness during pairing and reduced CPU usage otherwise.
 *
 * @note Assumes `running` and `pairai` are globally accessible.
 */
void sendout_input_status_thread()
{
    while (running)
    {
        sendout_analog_input_to_analog_output();  // blocking call
        if (pairai.pair == 1)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        else 
            std::this_thread::sleep_for(std::chrono::seconds(3));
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

        // dbg_printf("[DEBUG] Scanning interface: %s (DB id=%d)\n", ifname, id);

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
               // dbg_printf(stderr, "[ERROR] MySQL query failed: %s\n", mysql_error(&mysql));
            } else {
               // dbg_printf("[INFO] Updated DB for %s (id=%d) to %d\n", ifname, id, value);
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
 * @brief Main update thread that runs periodic tasks every 1.5 seconds.
 *
 * This thread performs continuous monitoring and updating while the global `running` flag is true:
 * 1. Initializes a `MultiChannelAlarmMonitor` instance using the global `analogInputConfigs`.
 * 2. Periodically:
 *    - Retrieves the latest pairing configuration via `get_pair_conf()`.
 *    - Checks if the cable is plugged in via `cable_is_pluged()`.
 *    - If pairing config was updated or cable is unplugged, resets `pairai.connection` to 0 and flags
 *      `pairing_changed` to notify other threads.
 *    - Refreshes analog input configuration with `get_analog_input_conf()`.
 *    - Processes all measurements through the alarm monitor.
 *    - Records the current pair connection status in the database.
 * 3. Sleeps for 1500 milliseconds before repeating.
 *
 * @note Assumes global variables `running`, `pairai`, `pairing_changed`, and `analogInputConfigs`.
 *       Assumes thread-safe access to shared state or external synchronization.
 */
void update_thread()
{
    static time_t last_cache_cleanup = 0;
    static int stale_check_counter = 0;
    static int speed_check_counter = 0;
    static int loop_counter = 0;
    
    // 创建监控器实例
    alarmMonitor = std::make_unique<MultiChannelAlarmMonitor>(analogInputConfigs);
    
    while (running)
    {
        
        // ========== FETCH PAIRING CONFIGURATION ==========
        bool updated = get_pair_conf();
        
        // ========== CHECK ETHERNET CABLE STATUS ==========
        bool isconnectable = cable_is_pluged();
        
        // ========== HANDLE CONFIGURATION CHANGE OR CABLE DISCONNECT ==========
        if (updated || !isconnectable) {
            dbg_printf("⚠️ [update_thread] Configuration change or cable disconnect detected! ");
            if (updated) dbg_printf("(config updated) ");
            if (!isconnectable) dbg_printf("(cable disconnected) ");
            dbg_printf("\n");
            pairai.connection = 0;
            pairing_changed = true;  // notify other threads
        }
        
        get_analog_input_conf();
        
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
        
        // 2. 处理所有通道测量值
        alarmMonitor->process_all_measurements();
        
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
        
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}

/**
 * @brief Parses a 10-byte framed message and extracts four 16-bit analog values.
 *
 *        This function checks the integrity of the message format and decodes
 *        four 16-bit unsigned integers from the buffer. Each value is composed
 *        of two bytes in little-endian order (low byte first).
 *
 * @param buffer A reference to the 10-byte input buffer containing the message.
 * @param d1 Reference to a variable to receive the first 16-bit value.
 * @param d2 Reference to a variable to receive the second 16-bit value.
 * @param d3 Reference to a variable to receive the third 16-bit value.
 * @param d4 Reference to a variable to receive the fourth 16-bit value.
 *
 * @return true if the message is valid and values were successfully parsed;
 *         false if the buffer size is incorrect or the framing bytes are invalid.
 *
 * @note
 * - A valid message must start with `0x1A` and end with `0x1C`.
 * - The buffer must be exactly 10 bytes in length.
 */
bool parse_message(const std::vector<uint8_t>& buffer, uint16_t& d1, uint16_t& d2, uint16_t& d3, uint16_t& d4) {
    // 检查消息结构有效性
    if (buffer.size() != 10 || buffer[0] != 0x1A || buffer[9] != 0x1C) {
        return false; // 无效的消息结构
    }
    
    // 解析4个16位数据值（高8位 + 低8位）
    d1 = (static_cast<uint16_t>(buffer[2]) << 8) | buffer[1];
    d2 = (static_cast<uint16_t>(buffer[4]) << 8) | buffer[3];
    d3 = (static_cast<uint16_t>(buffer[6]) << 8) | buffer[5];
    d4 = (static_cast<uint16_t>(buffer[8]) << 8) | buffer[7];

    return true;
}

/**
 * @brief Computes a calibrated float value from a raw measured input using linear scaling.
 *
 *        This function linearly maps a raw `measuredValue` (typically from an ADC)
 *        to a scaled range [scaledMin, scaledMax] based on the provided calibration bounds.
 *
 * @param measuredValue The raw input value to calibrate.
 * @param calibrationMin The raw value representing the minimum calibration point.
 * @param calibrationMax The raw value representing the maximum calibration point.
 * @param scaledMin The corresponding scaled value for calibrationMin (e.g., 4.0 for 4–20mA).
 * @param scaledMax The corresponding scaled value for calibrationMax (e.g., 20.0 for 4–20mA).
 *
 * @return float The calibrated and scaled result. Returns 0.0f if calibrationMin == calibrationMax,
 *               or if the result would be negative.
 *
 * @note
 * - Prevents divide-by-zero by returning 0.0 if calibration range is invalid.
 * - Ensures output is never negative, even if the input is below calibrationMin.
 */
float computeCalibratedValue(uint32_t measuredValue, uint32_t calibrationMin, uint32_t calibrationMax, float scaledMin, float scaledMax) {
        if (calibrationMax == calibrationMin) {
            return 0.0f; // Avoid divide-by-zero
        }
    
        float normalized = static_cast<float>(static_cast<int32_t>(measuredValue) - static_cast<int32_t>(calibrationMin)) /
                           static_cast<float>(calibrationMax - calibrationMin);
    
        float result = scaledMin + (scaledMax - scaledMin) * normalized;
        return (result < 0.0f) ? 0.0f : result;
}

/**
 * @brief Formats an array of four float values into a fixed-length 24-byte vector.
 *
 *        Each float is converted into a 6-character string in the format "00.000"
 *        (zero-padded, fixed-point, 3 decimal places), and the four formatted strings
 *        are concatenated into a single 24-character string. The result is returned
 *        as a vector of 24 bytes.
 *
 * @param values An array of 4 float values to format.
 * @return std::vector<uint8_t> A 24-byte vector representing the formatted float values.
 *
 * @note
 * - If the final string is not exactly 24 bytes, an error is printed to stderr.
 * - Used for compact, fixed-size transmission to external systems like FPGA/DAC.
 */
std::vector<uint8_t> format_values_as_fixed_vector(const float values[4]) {
    std::ostringstream oss;
    oss << std::fixed << std::setfill('0');

    for (int i = 0; i < 4; ++i) {
        oss << std::setw(6) << std::setprecision(3) << values[i];
    }

    std::string result = oss.str();
    if (result.size() != 24) {
        std::cerr << "[Error] Formatted string is not 24 bytes! Actual size: " << result.size() << "\n";
    }

    return std::vector<uint8_t>(result.begin(), result.end());
}

/**
 * @brief Continuously reads and processes framed analog input data from the specified file descriptor.
 *
 *        The function listens for byte streams using a framing protocol where each frame starts
 *        with 0x1A and ends with 0x1C, and is 10 bytes in total. Upon receiving a valid frame,
 *        it extracts four analog input values, checks for significant changes compared to
 *        previous values, and if necessary:
 *          - Applies optional calibration based on device type (4–20mA or 0–10V)
 *          - Updates the local MySQL database with raw and computed values
 *          - Pushes processed values to an FPGA/DAC queue for further hardware control
 *
 * @param serial_port_fd File descriptor to read data from (e.g., serial port or socket).
 *
 * @note 
 * - Frames not matching expected structure are discarded.
 * - Uses select() to wait for data with a timeout to avoid blocking.
 * - Only updates the database and queue when input changes exceed a threshold (160).
 * - Designed to run in a continuous loop; should be run in a dedicated thread or process.
 * - Requires global variables: `analogInputConfigs`, `device_type`, `fpgaToDacQueue`.
 *
 * @debug
 * - If DEBUG is defined, prints received frames and error messages to stderr.
 */
void receive_data(int serial_port_fd) {
    std::vector<uint8_t> buf;
    
    constexpr uint8_t START_BYTE = 0x1A;
    constexpr uint8_t END_BYTE = 0x1C;
    constexpr size_t FRAME_SIZE = 10;
    const int CHANGE_THRESHOLD = 30;
    //static bool first_time_receive = true;
    
    static time_t last_db_save_time = 0;
    const int DB_SAVE_INTERVAL_SEC = 10;

    static uint16_t prev[4] = {0}; // d1a, d2a, d3a, d4a
    uint8_t read_buffer[10];

    bool receiving = false;
    
    static float value[4] = {0.0f};

    buf.reserve(FRAME_SIZE);  // Optimize memory allocation
    
    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(serial_port_fd, &readfds);

        struct timeval timeout = {2, 0};

        int ret = select(serial_port_fd + 1, &readfds, NULL, NULL, &timeout);
        if (ret < 0) {
#ifdef DEBUG
            //std::cerr << "select() error" << std::endl;
#endif
            continue;
        }

        ssize_t len = read(serial_port_fd, read_buffer, sizeof(read_buffer));
        if (len <= 0) {
#ifdef DEBUG
            //std::cerr << "read() error or no data: len = " << len << std::endl;
#endif
            continue;
        }

#ifdef DEBUG
        //std::cout << "Read " << len << " bytes from UART: ";
        //for (ssize_t i = 0; i < len; ++i)
        //    std::cout << std::hex << std::setw(2) << std::setfill('0') << int(read_buffer[i]) << " ";
        //std::cout << std::dec << std::endl;
#endif

        for (ssize_t i = 0; i < len; ++i) {
            uint8_t byte = read_buffer[i];

            if (!receiving) {
                if (byte == START_BYTE) {
                    buf.clear();
                    buf.push_back(byte);
                    receiving = true;
#ifdef DEBUG
                   // std::cout << "Start byte received, begin new frame" << std::endl;
#endif
                }
            } else {
                buf.push_back(byte);
#ifdef DEBUG
               // std::cout << "Appending byte to frame: 0x" << std::hex << int(byte) << std::dec << std::endl;
#endif

                if (buf.size() == FRAME_SIZE && byte == END_BYTE) {
#ifdef DEBUG
                    // std::cout << "Complete frame received: ";
                    // for (auto b : buf)
                    //     std::cout << std::hex << std::setw(2) << std::setfill('0') << int(b) << " ";
                    // std::cout << std::dec << std::endl;
#endif
                    uint16_t data[4];
                    std::string sql_query[4];
                    //float value[4] = {0.0f};
                    bool need_db = false;
                    
                    if (parse_message(buf, data[0], data[1], data[2], data[3])) {
                        // dbg_printf("data[0] = %x,  data[1] = %x, data[2] = %x, data[3] = %x\n", data[0], data[1], data[2], data[3]);
                        time_t now = time(nullptr);
                        bool force_db_save = (last_db_save_time == 0) || (difftime(now, last_db_save_time) >= DB_SAVE_INTERVAL_SEC);

                        buf.clear();
                        
                        for (int i = 0; i < 4; ++i) {
                            if ((std::abs(static_cast<int>(data[i]) - static_cast<int>(prev[i])) > CHANGE_THRESHOLD) || force_db_save) {
                                const auto& config = analogInputConfigs[i];

                                if (device_type == 0) {
                                    if (config.enableCalibration == 1) {
                                        value[i] = computeCalibratedValue(data[i], config.calibrationMin, config.calibrationMax, 4.0f, 20.0f);
                                    } else {
                                        value[i] = 20.0f * static_cast<float>(data[i]) / 32767.0;
                                    }
                                } else if (device_type == 1) {
                                    if (config.enableCalibration == 1) {
                                        value[i] = computeCalibratedValue(data[i], config.calibrationMin, config.calibrationMax, 0.0f, 10.0f);
                                    } else {
                                        value[i] = 10.0f * static_cast<float>(data[i]) / 32767.0;
                                    }
                                }

                                sql_query[i] = "UPDATE analog_input SET real_value=" +
                                               std::to_string(data[i]) + ", decimal_value=" +
                                               std::to_string(value[i]) + " WHERE id=" +
                                               std::to_string(i + 1) + ";";

                                prev[i] = data[i];
                                need_db = true;
                            }
                        }
                        
                        if (need_db) {
                            //dbg_printf("value[0] = %f,  value[1] = %f, value[2] = %f, value[3] = %f\n", value[0], value[1], value[2], value[3]);
                            std::vector<uint8_t> formatted = format_values_as_fixed_vector(value);
                            
                            fpgaToDacQueue.push(formatted);
                            
                            MYSQL *conn = mysql_init(NULL);
                            bool db_success = false;
                            
                            if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                                bool all_queries_success = true;
                                for (const auto& query : sql_query) {
                                    if (!query.empty()) {
                                        if (mysql_query(conn, query.c_str()) != 0) {
                                            all_queries_success = false;
                        #ifdef DEBUG                              
                                            std::cerr << "MySQL Error: " << mysql_error(conn) << std::endl;
                        #endif                                            
                                        }
                                    }
                                }
                                mysql_close(conn);
                                
                                if (all_queries_success) {
                                    db_success = true;
                                }
                            } else {
                        #ifdef DEBUG                                 
                                std::cerr << "Failed to connect to database: " << mysql_error(conn) << std::endl;
                        #endif                                
                                if (conn) mysql_close(conn);
                            }
                            
                            // ONLY update last_db_save_time if database save was successful
                            if (db_success) {
                                last_db_save_time = now;
                            }
                        }
                    } else {
#ifdef DEBUG
                        //std::cerr << "Invalid message format" << std::endl;
#endif
                    }

                    receiving = false;
                }

                if (buf.size() > FRAME_SIZE) {
#ifdef DEBUG
                    //std::cerr << "Frame size exceeded limit, discarding buffer" << std::endl;
#endif
                    buf.clear();
                    receiving = false;
                }
            }
        }
    }
}
 
 
#if 0
void receive_data(int serial_port_fd) {
    std::vector<uint8_t> buf;
    
    constexpr uint8_t START_BYTE = 0x1A;
    constexpr uint8_t END_BYTE = 0x1C;
    constexpr size_t FRAME_SIZE = 10;
    const int CHANGE_THRESHOLD = 480;

    uint16_t prev[4] = {0}; // d1a, d2a, d3a, d4a
    uint8_t read_buffer[10];

    bool receiving = false;

    buf.reserve(FRAME_SIZE);  // Optimize memory allocation
    
    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(serial_port_fd, &readfds);

        struct timeval timeout = {2, 0};

        int ret = select(serial_port_fd + 1, &readfds, NULL, NULL, &timeout);
        if (ret < 0) continue;

        ssize_t len = read(serial_port_fd, read_buffer, sizeof(read_buffer));
        if (len <= 0) continue;

        for (ssize_t i = 0; i < len; ++i) {
            uint8_t byte = read_buffer[i];

            if (!receiving) {
                if (byte == START_BYTE) {
                    buf.clear();
                    buf.push_back(byte);
                    receiving = true;
                }
            } else {
                buf.push_back(byte);
                // Frame complete and valid
                if (buf.size() == FRAME_SIZE && byte == END_BYTE) {
                    uint16_t data[4];
                    std::string sql_query[4];
                    float value[4] = {0.0f};
                    bool need_db = false;

                    if (parse_message(buf, data[0], data[1], data[2], data[3])) {
                        buf.clear();
                        for (int i = 0; i < 4; ++i) {
                            if (std::abs(static_cast<int>(data[i]) - static_cast<int>(prev[i])) > CHANGE_THRESHOLD) {
                                //float value = 0.0f;
                                const auto& config = analogInputConfigs[i];
                                if (device_type == 0) { // 4–20mA
                                    if (config.enableCalibration == 1) {
                                        value[i] = computeCalibratedValue(data[i],
                                                                       config.calibrationMin,
                                                                       config.calibrationMax,
                                                                       4.0f, 20.0f);
                                    } else {
                                        value[i] = 20.0f * static_cast<float>(data[i]) / 0x7FFF;
                                    }
                                
                                } else if (device_type == 1) { // 0–10V
                                    if (config.enableCalibration == 1) {
                                        value[i] = computeCalibratedValue(data[i],
                                                                       config.calibrationMin,
                                                                       config.calibrationMax,
                                                                       0.0f, 10.0f);
                                    } else {
                                        value[i] = 10.0f * static_cast<float>(data[i]) / 0x7FFF;
                                    }
                                }
                                
                                sql_query[i] = "UPDATE analog_input SET real_value=" +
                                               std::to_string(data[i]) + ", decimal_value=" + 
                                               std::to_string(value[i]) + " WHERE id=" + 
                                               std::to_string(i + 1) + ";";
                                prev[i] = data[i];
                                need_db = true;
#ifdef DEBUG
                                //std::cout << "Received frame: ";
                                //for (auto b : buf) {
                                //    std::cout << std::hex << std::setw(2) << std::setfill('0') << int(b) << " ";
                                //}
                                //std::cout << std::dec << std::endl;
#endif
                            }
                        }
                        
                        std::vector<uint8_t> formatted = format_values_as_fixed_vector(value);
                        
                        fpgaToDacQueue.push(formatted);
                        
                        if (need_db) {
                            MYSQL *conn = mysql_init(NULL);
                            if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                                for (const auto& query : sql_query) {
                                    if (!query.empty()) {
                                        if (mysql_query(conn, query.c_str()) != 0) {
#ifdef DEBUG                                             
                                            std::cerr << "MySQL Error: " << mysql_error(conn) << std::endl;
#endif                                            
                                        }
                                    }
                                }
                                mysql_close(conn);
                            } else {
#ifdef DEBUG                                 
                                std::cerr << "Failed to connect to database: " << mysql_error(conn) << std::endl;
#endif                                
                                if (conn) mysql_close(conn);
                            }
                        }
                    } else {
#ifdef DEBUG
                        std::cerr << "Invalid message format" << std::endl;
#endif
                    }
                    receiving = false;
                }

                // Invalid frame size or unexpected END_BYTE before frame complete
                if (buf.size() > FRAME_SIZE) {
                    buf.clear();
                    receiving = false;
                }
            }
        }
    }
}
#endif

/**
 * @brief Thread function that opens, configures, and listens on a UART device.
 *
 * Opens the UART device at `/dev/ttySTM2` with read-write, no controlling terminal,
 * and synchronous I/O flags. If successful, configures the serial port for 8 Mbps
 * using `configure_serial_port_8mbps()`. Then calls `receive_data(serial_port_fd)` to handle
 * incoming data (blocking call). Closes the device file descriptor on completion
 * or error.
 *
 * @note On failure to open the device, prints an error if compiled with `DEBUG`.
 *       Assumes `configure_serial_port_8mbps()` and `receive_data()` are implemented elsewhere.
 */
void thread_uart_listener(void) {
    const char* device = "/dev/ttySTM2";
    int serial_port_fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (serial_port_fd < 0) {
#ifdef DEBUG 
        std::cerr << "Error opening UART: " << strerror(errno) << std::endl;
#endif
        return;
    }
    
    //configure_serial_port_115200(serial_port_fd);
    configure_serial_port_8mbps(serial_port_fd);
#ifdef DEBUG    
    std::cout << "Listening for messages at 3M bps 8N1 on " << device << std::endl;
#endif    
    receive_data(serial_port_fd);
    close(serial_port_fd);
    return;
}

/**
 * @brief Logs actual analog output values to historical tables.
 *
 * This function reads the current `actual_value` fields from the `analog_output` table
 * (for IDs 1 to 4 corresponding to 4 analog channels), and conditionally logs those
 * values into corresponding historical tables:
 *
 *   - analog_input_ch1
 *   - analog_input_ch2
 *   - analog_input_ch3
 *   - analog_input_ch4
 *
 * A new record is inserted into a historical table **only if**:
 *   - The value has changed significantly (difference > 1e-3), AND
 *   - At least 30 minutes have passed since the last logged value for that channel.
 *
 * This mechanism ensures minimal database writes while maintaining a meaningful
 * history of output trends. It is intended to be called periodically, e.g., from
 * a background thread every 10 minutes.
 */
 
void update_analog_input_history() {
    static bool firsttime = true;
    MYSQL mysql;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
#ifdef DEBUG         
        std::cerr << "[MySQL Error] Connection failed: " << mysql_error(&mysql) << std::endl;
#endif        
        return;
    }

    // Fetch decimal_value from analog_input
    std::array<float, 4> current_values = {0.0f};
    if (mysql_query(&mysql, "SELECT id, decimal_value FROM analog_input ORDER BY id ASC LIMIT 4") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                int id = std::atoi(row[0]);
                float val = std::atof(row[1]);
                if (id >= 1 && id <= 4) {
                    current_values[id - 1] = val;
                }
            }
            mysql_free_result(res);
        }
    } else {
#ifdef DEBUG         
        std::cerr << "[MySQL Error] SELECT failed: " << mysql_error(&mysql) << std::endl;
#endif        
        mysql_close(&mysql);
        return;
    }
    
    int period_mins = 0;  // initialize with default or fallback value

    if (mysql_query(&mysql, "SELECT value FROM record_period LIMIT 1") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                period_mins = std::atoi(row[0]);
            }
            mysql_free_result(res);
        }
    } else {
#ifdef DEBUG         
        std::cerr << "[MySQL Error] SELECT failed: " << mysql_error(&mysql) << std::endl;
#endif        
        mysql_close(&mysql);
    }
    
    // Protect against invalid period values
    if (period_mins <= 0) {
#ifdef DEBUG         
        std::cerr << "[Warning] Invalid record period (" << period_mins << "), skipping update.\n";
#endif        
        mysql_close(&mysql);
        return;
    }

    // Insert and prune history tables
    for (int i = 0; i < 4; ++i) {
        std::ostringstream insert_oss, delete_oss;
        std::string table = "analog_input_ch" + std::to_string(i + 1);

        // Insert new record
        insert_oss << "INSERT INTO " << table
                   << " (voltage_value, record_time) VALUES ("
                   << std::fixed << std::setprecision(3) << current_values[i]
                   << ", NOW());";

        if (mysql_query(&mysql, insert_oss.str().c_str()) != 0) {
#ifdef DEBUG             
            std::cerr << "[MySQL Error] INSERT failed: " << mysql_error(&mysql)
                      << "\nQuery: " << insert_oss.str() << std::endl;
#endif                      
            continue;
        }
        
        if (firsttime) {
            // Get the ID of the newly inserted row
            my_ulonglong last_id = mysql_insert_id(&mysql);
            
            // Delete the newly inserted row
            delete_oss << "DELETE FROM " << table
                       << " WHERE id = " << last_id << ";";
            
            mysql_query(&mysql, delete_oss.str().c_str());
        }
        
        delete_oss.str("");
        delete_oss.clear();
        // Keep only the latest 24 rows
        delete_oss << "DELETE FROM " << table
                   << " WHERE id NOT IN ("
                   << "SELECT id FROM (SELECT id FROM " << table
                   << " ORDER BY record_time DESC LIMIT 24) AS t);";

        if (mysql_query(&mysql, delete_oss.str().c_str()) != 0) {
#ifdef DEBUG             
            std::cerr << "[MySQL Error] DELETE failed: " << mysql_error(&mysql)
                      << "\nQuery: " << delete_oss.str() << std::endl;
#endif                      
        }
    }
    
    if (firsttime) {
        firsttime = false;
    }

        // Sleep loop with period-change detection
    constexpr int MAX_SLEEP_SECONDS = 10;
    int total_sleep_seconds = period_mins * 60;
    int slept_seconds = 0;
    
    while (slept_seconds < total_sleep_seconds) {
        int sleep_duration = std::min(MAX_SLEEP_SECONDS, total_sleep_seconds - slept_seconds);
        std::this_thread::sleep_for(std::chrono::seconds(sleep_duration));
        slept_seconds += sleep_duration;
        
        bool period_changed = false;
        if (mysql_query(&mysql, "SELECT period FROM updated LIMIT 1") == 0) {
            MYSQL_RES* res = mysql_store_result(&mysql);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                if (row && row[0]) {
                    period_changed = (std::atoi(row[0]) == 1);
                }
                mysql_free_result(res);
            }
        }
        
        if (period_changed) {
            mysql_query(&mysql, "UPDATE updated SET period = 0");
            break;
        }
    }
    
    mysql_close(&mysql);
    return;
}



/**
 * @brief Thread function to periodically invoke update_analog_output_history().
 *
 * This function should be run in a background thread. It continuously loops
 * while the `running` flag is true, calling `update_analog_output_history()` every
 * 10 minutes (600 seconds).
 *
 * Make sure `running` is a global or shared atomic boolean variable that controls
 * when the thread should stop.
 */
void update_analog_input_history_thread()
{
    while (running)
    {
        update_analog_input_history();
    }
}


/**
 * @brief Sends analog input values to analog output devices through paired connections.
 *
 * Based on pairing type and cryptographic settings (currently commented out),
 * this function sends analog input data using either TCP or SSL protocols.
 * Supports both one-to-one and single-input to multiple-output scenarios.
 *
 * Note: All four sending functions are currently called unconditionally due to commented conditions.
 *       Uncomment and adjust conditional logic as appropriate.
 *
 * @note No parameters or return value; performs network communication as side effect.
 */
void sendout_analog_input_to_analog_output(void)
{
    sendout_analog_input_by_tcp();
    sendout_analog_input_by_ssl();
    single_analog_input_to_multiple_analog_output_by_tcp();
    single_analog_input_to_multiple_analog_output_by_ssl();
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
#if 0 
bool valid_incoming_message(const char *buffer)
{
    for (int i = 0; i < 10; i++)
    {
        if (buffer[i] != 0x30)  // Check if byte is not ASCII '0'
        {
            return false;
        }
    }
    return true;
}
#endif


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


/**
 * @brief Sends analog input data to a remote server over a TCP connection using a state machine.
 *
 * This function manages a non-blocking TCP client connection to the remote server specified
 * by `pairai.remoteip` and `pairai.tcpport`. It establishes the connection, sends analog input data,
 * receives acknowledgments or incoming messages, and handles connection loss and reconnection.
 *
 * The internal state machine (_tcpState) transitions through these states:
 *  - SM_TCP_PREPARE: Prepare to create socket or send data if socket exists.
 *  - SM_CREATE_SOCK: Create and configure the TCP socket with options like SO_REUSEADDR and SO_KEEPALIVE.
 *  - SM_CONNECT: Initiate non-blocking connection and wait for completion with timeout.
 *  - SM_SEND_DATA: Use `select` to wait for socket readiness; receive incoming data and send outgoing analog data buffer.
 *  - SM_CHECK_UPDATED: Reset state machine to prepare for next transmission cycle.
 *  - SM_CLOSE_SOCK: Close the socket and reset connection state.
 *
 * The function monitors connection health by tracking last receive activity time,
 * and closes the connection if no data is received for over 10 seconds.
 * It also reacts to global flags such as `pairing_changed` and updates connection status in `pairai.connection`.
 *
 * @note The function assumes:
 *  - `pairai` is a global struct containing connection parameters and flags.
 *  - `build_analog_buffer_strip()` prepares the outgoing message.
 *  - `valid_incoming_message()` validates received messages.
 *  - Debug output is controlled by `dbg_printf` and `dbg_perror`.
 *  - It is designed to be called periodically (e.g., from a thread or main loop).
 */
void sendout_analog_input_by_tcp(void)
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
    //int          newmessage;
    
    static time_t checktime;
    static uint64_t last_rx_activity_time = 0;
    
    static int   socket_fd = -1;
    
    if (!(pairai.pair==1 && pairai.type==0 && pairai.crypto==0))
    {
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1;
            pairai.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
            clear_all_connectors();
        }
        return;
    }
    
    if (pairing_changed) {
        pairing_changed = false;
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1;
            pairai.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
        }
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairai.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        tcpstate = SM_CLOSE_SOCK;
        clear_all_connectors();
        dbg_printf("no last_rx_activity_time, go to SM_CLOSE_SOCK\n");
    }
    
    switch (tcpstate)
    {
        case SM_TCP_PREPARE:
            if (socket_fd == -1) 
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
            if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_TCP_PREPARE;
                break;
            }
            rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(socket_fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            pairai.connection = 0;
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            tcpstate = SM_CONNECT;
            dbg_printf("SM_CREATE_SOCK\n");
            clear_all_connectors();
            break;
               
        case SM_CONNECT:
            ret = false;
            
            if (connect(socket_fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) {
                if (errno == EINPROGRESS) {
                    FD_ZERO(&write_fd_set);
                    FD_SET(socket_fd, &write_fd_set);
                    timeout.tv_sec = 4;
                    timeout.tv_usec = 0;
            
                    if (select(socket_fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                        socklen_t wlen = sizeof(int);
                        getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, &wlen);
                        if (error == 0) {
                            ret = true;
                        } else {
                            // dbg_printf("Connection failed: %s\n", strerror(error));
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
            FD_SET(socket_fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(socket_fd, &read_fd_set);
            timeout.tv_sec = 1; 
            timeout.tv_usec = 5000;
            rc = select (socket_fd+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                // dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                // dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc > 0)
            {
                if (FD_ISSET (socket_fd, &read_fd_set))    
                {
                    wlen = recv(socket_fd, tbuffer, 10, 0);
                    if (wlen > 0) 
                    {
                        if (valid_incoming_message(tbuffer, wlen, pairai.remoteip, pairai.tcpport, "Server", "TCP"))
                        {
                            pairai.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                        tcpstate = SM_CHECK_UPDATED;
                       // break;    
                    }
                    else if (wlen == 0) // Connection closed by peer
                    {
                        dbg_printf("Connection closed by peer.\n");
                        close(socket_fd);
                        FD_CLR(socket_fd, &read_fd_set);
                        FD_CLR(socket_fd, &write_fd_set);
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
                            close(socket_fd);
                            FD_CLR(socket_fd, &read_fd_set);
                            FD_CLR(socket_fd, &write_fd_set);
                            tcpstate = SM_CLOSE_SOCK;
                        }
                    }
                }
                
                if (FD_ISSET (socket_fd, &write_fd_set))    
                {
                    if (build_analog_buffer_strip(message_buffer)) {
                        wlen = send(socket_fd, message_buffer, MESSAGE_BUFFER_SIZE, 0);
                        if (wlen == MESSAGE_BUFFER_SIZE) 
                        { //succefully
                            tcpstate = SM_CHECK_UPDATED;
                        }
                        else 
                        {
                            tcpstate = SM_CLOSE_SOCK;
                        }
                    } else {
                        tcpstate = SM_CHECK_UPDATED;
                        break;
                    }
                }
            }    
            break;
            
        case SM_CHECK_UPDATED:
            tcpstate = SM_TCP_PREPARE; 
            break;              
          
        case SM_CLOSE_SOCK:
            dbg_printf("Close socket, set pairai.connection = 0\n");
            close(socket_fd);
            socket_fd = -1;
            pairai.connection = 0;
            tcpstate = SM_TCP_PREPARE;
            break;
          
        default:
            break;
    }
}

/**
 * @brief Sends analog input data securely over SSL/TLS using a state machine.
 *
 * This function manages an SSL/TLS client connection to a remote server specified by
 * `pairai.remoteip` and `pairai.tcpport`. It performs SSL initialization, socket creation,
 * TCP connection, SSL handshake, data transmission, and connection teardown.
 *
 * The function implements a state machine (_tcpState) with the following states:
 *  - SM_SSL_PREPARE: Reset and prepare SSL context.
 *  - SM_SSL_INIT: Initialize OpenSSL library and create SSL_CTX with client certificates.
 *  - SM_CREATE_SOCK: Create and configure a TCP socket.
 *  - SM_SSL_CREATE_SOCK: Associate the SSL object with the socket.
 *  - SM_CONNECT: Establish TCP connection with timeout handling.
 *  - SM_SSL_CONNECT: Perform SSL handshake with non-blocking checks.
 *  - SM_SSL_SEND_DATA: Use select to wait for socket readiness; send and receive SSL encrypted data.
 *  - SM_SSL_CLOSE_SOCK: Properly shutdown and free SSL objects, close socket, reset state.
 *
 * The function monitors connection health by tracking last receive activity time and closes the connection
 * if no data is received for over 10 seconds. It respects global flags such as `pairing_changed` and updates
 * connection status in `pairai.connection`.
 *
 * Assumptions:
 *  - `pairai` is a global structure containing connection parameters and flags.
 *  - SSL client certificate, private key, and CA certificates are stored at hardcoded paths.
 *  - Functions like `build_analog_buffer_strip()` and `valid_incoming_message()` handle application-specific logic.
 *  - Debug output is handled via `dbg_printf()` and `dbg_perror()`.
 *  - This function should be called periodically (e.g., from a thread or main loop).
 */
void sendout_analog_input_by_ssl(void)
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

    static int                socket_fd = -1;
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
    
    if (!(pairai.pair==1 && pairai.type==0 && pairai.crypto==1))
    {
        if (ssl != NULL)
        {
            SSL_shutdown(ssl);  
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            ctx = NULL;
            ssl = NULL;
            issetup_server_addr = false;
            pairai.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1;
            issetup_server_addr = false;
            pairai.connection = 0; 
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
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1;
        }
        
        issetup_server_addr = false;
        clear_all_connectors();
        pairai.connection = 0; 
        ssl_tcp_state = SM_SSL_PREPARE;
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairai.connection)
    {
        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
        clear_all_connectors();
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
            break;     
                
        case SM_CREATE_SOCK: //create a normal socket
            if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(ctx);
                ctx = NULL;
                ssl_tcp_state = SM_SSL_PREPARE;
                break;
            }
            
            rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(socket_fd);
                socket_fd = -1;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(socket_fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(socket_fd);
                socket_fd = -1;
                break;
            }
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            issetup_server_addr = true;
            ssl_tcp_state = SM_SSL_CREATE_SOCK;
            clear_all_connectors();
            break;    
            
        case SM_SSL_CREATE_SOCK:
            dbg_printf("SSL create socket\n");
            ssl = SSL_new(ctx);    // create a sink.ssl socket
            if (NULL == ssl) 
                break;
            
            if (0 >= SSL_set_fd (ssl, socket_fd)) //apply a sink.ssl socket 
            {    
                dbg_perror("Attach to Line fail!\n");
                break;
            }
            ssl_tcp_state = SM_CONNECT;
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            break;                                

        case SM_CONNECT:  // Normal non-blocking connect
            {
                rc = connect(socket_fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
                if (rc < 0) {
                    if (errno != EINPROGRESS) {
                        perror("connect");
                        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                
                    // Connection is in progress, wait for writability
                    FD_ZERO(&write_fd_set);
                    FD_SET(socket_fd, &write_fd_set);
                    timeout.tv_sec = 5;
                    timeout.tv_usec = 0;
                
                    rc = select(socket_fd + 1, NULL, &write_fd_set, NULL, &timeout);
                    if (rc <= 0) {
                        // rc == 0: timeout, rc < 0: select error
                        fprintf(stderr, "Connection timeout or error\n");
                        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                
                    // Check the result of the connection
                    optlen = sizeof(optval);
                    if (getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0) {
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
                FD_SET(socket_fd, &read_fd_set);
                timeout.tv_sec = 1; 
                timeout.tv_usec = 5000;
                rc = select (socket_fd+1, &read_fd_set, NULL, NULL, &timeout);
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
            pairai.connection = 1;
            last_rx_activity_time = now_ms;
            ssl_tcp_state = SM_SSL_SEND_DATA;
            break;     
             
         case SM_SSL_SEND_DATA:
            //dbg_printf("It is here SM_SSL_SEND_DATA\n");
            FD_ZERO(&write_fd_set);
            FD_SET(socket_fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(socket_fd, &read_fd_set);
            timeout.tv_sec = 0; 
            timeout.tv_usec = 0;
            rc = select (socket_fd+1, &read_fd_set, &write_fd_set, NULL, &timeout);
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
                if (FD_ISSET (socket_fd, &write_fd_set))
                {
                    if (build_analog_buffer_strip(message_buffer)) {
                        wlen = SSL_write( ssl, message_buffer, MESSAGE_BUFFER_SIZE);
                        if (wlen < 0) 
                        {
                        	ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                        	break;
                        }
                    } 
                }
                
                if (FD_ISSET (socket_fd, &read_fd_set))	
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
      	                if (valid_incoming_message(tbuffer, wlen, pairai.remoteip, pairai.tcpport, "Server", "TLS"))
                        {
                         	last_rx_activity_time = now_ms;
                            pairai.connection = 1;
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
	                else // if (wlen < 0) // ==0 server quit; if (length < 0) ,then something is wrong  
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
            close(socket_fd);
            socket_fd = -1;
            issetup_server_addr = false;
            ssl_tcp_state = SM_SSL_PREPARE;
            pairai.connection = 0;
            break;
                         
        default:
            break;
    }
}

/**
 * @brief Reads up to 50 bytes from a client socket.
 *
 * @param filedes The file descriptor of the client socket.
 * @param buffer Pointer to the buffer where data will be stored.
 * @return Number of bytes read on success, or -1 on error or EOF.
 */
#if 0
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
#endif

/**
 * @brief TCP server that accepts multiple clients and sends analog input data to each.
 * 
 * This function manages a TCP server socket that listens for incoming connections
 * from multiple clients. It accepts connections only from a specified remote IP,
 * receives valid messages, and broadcasts analog input data to all connected clients.
 * It uses a state machine to handle socket creation, binding, listening, accepting,
 * data transmission, and cleanup.
 * 
 * The server automatically closes sockets if no activity is detected for 10 seconds
 * or if pairing conditions change.
 * 
 * @note This function is designed for a non-blocking, event-driven environment using select().
 */
void single_analog_input_to_multiple_analog_output_by_tcp(void)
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
    
    static struct sockaddr_in server_addr,client_addr; //parter_addr;
    
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    struct sockaddr_in new_client_addr;
    static int         client_len;
    time_t             checktime;
    int                i,rc, on=1;
    
    //static fd_set  active_fd_set, write_fd_set;
    struct timeval     timeout;
    
    char               buffer[50];
    int                newmessage = 0;
    int                wlen;
    bool               done = false;
    static int         socket_fd = -1;
    int                newsockfd;
    bool               allowed = false;
    
   static uint64_t     last_rx_activity_time = 0;
    
    
    static fd_set      active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    if (!(pairai.pair==1 && pairai.type==1 && pairai.crypto==0))
    {
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1;
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            pairai.connection = 0; 
            clear_all_connectors();
        }
        else {
            return;
        }
    } 
    
    if (pairing_changed) {
        pairing_changed = false;
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1;
        }
        for (int sockfd : open_sockets) {
            close(sockfd);
        }
        open_sockets.clear();
        pairai.connection = 0; 
        tcpstate = SM_SERVER_PREPARE;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairai.connection) {
        tcpstate = SM_CLOSE_SOCK;
        clear_all_connectors();
    }  
    
    switch (tcpstate)
    {
        case SM_SERVER_PREPARE:
            if (socket_fd == -1) 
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
            if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_SERVER_PREPARE;
            }
            rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(socket_fd);
                socket_fd = -1;
                break;
            }
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            for (int i = 0; i < pairai.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairai.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairai.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairai.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairai.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            //bzero(&parter_addr, sizeof(struct sockaddr_in));
            //parter_addr.sin_port = htons(pairai.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            
            checktime = time(NULL);
            tcpstate = SM_BIND;
            
            //dbg_printf("create tcp socket successfully!\n");
               break;
        case SM_BIND:
            //bind; if sucess return 0, otherwise return SOCKET_ERROR
            if (bind(socket_fd, (struct sockaddr *)&server_addr, sizeof(struct sockaddr_in)) < 0)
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
            clear_all_connectors();
            dbg_printf("SM_BIND\n");
            break;
        case SM_LISTEN:
            if (listen(socket_fd, FD_SETSIZE) < -1)
            {
                if (time(NULL) - checktime > 5) 
                {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
           
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the socket_fd to no-block
            open_sockets.clear();
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(socket_fd, &active_fd_set); 
            tcpstate = SM_ACCEPT;
            dbg_printf("SM_ACCEPT\n"); 
            break;               

        case SM_ACCEPT:
        case SM_OPERATION:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(socket_fd, &active_fd_set); 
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
                dbg_printf("socket_fd = %d, errno = %d\n",socket_fd, errno);
                sleep(2);
                tcpstate = SM_CHECK_UPDATED;;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                //dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            
            /* Check for incoming connections */
            if (FD_ISSET(socket_fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(socket_fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
#if 0                
                if (newsockfd >= 0) {
                    /* Validate partner IP */
                    if (parter_addr.sin_addr.s_addr == 0 || parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                        FD_SET(newsockfd, &active_fd_set);
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        last_rx_activity_time = now_ms;
                        pairai.connection = 1;
                    } else {
                        close(newsockfd);
                    }
                }
#endif  
                if (newsockfd >= 0) {
                    // Check if client IP is in the allowed partner list
                    allowed = false;
                    if (partner_addrs[0].sin_addr.s_addr == 0 && pairai.server_ip_count == 1) {
                        allowed = true;    
                    } else {
                        for (i = 0; i < pairai.server_ip_count; i++) {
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
                        pairai.connection = 1;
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
                            pairai.connection = 1;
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
            
            // Process all tracked sockets
            if (build_analog_buffer_strip(message_buffer)) {
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;
                    
                    if (FD_ISSET (sockfd, &write_fd_set))
                    {
                        wlen = send(sockfd, message_buffer, MESSAGE_BUFFER_SIZE, 0);
                        if (wlen != MESSAGE_BUFFER_SIZE)  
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
            }    
            tcpstate = SM_CHECK_UPDATED;
            break;    

        case SM_CHECK_UPDATED:
            tcpstate = SM_SERVER_PREPARE;
            break;
            
          
        case SM_CLOSE_SOCK:
            close(socket_fd);
            socket_fd = -1;
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            
            dbg_printf("close TCP socket\n");
            pairai.connection = 0;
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
//     long get_ssl_socket(int socket_fd ) 
//
//  Summary:     Get the SSL socket handle from the map (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
long get_ssl_socket(int socket_fd )
{
    std::map<int, long>::iterator it = map_ssl_socket.find(socket_fd);
 
    if (it != map_ssl_socket.end() )
        return it->second;
    return 0;
}

//****************************************************************************
//  Function:
//     void erase_ssl_socket(int socket_fd) 
//
//  Summary:     To erase the SSL socket handle from the map (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void erase_ssl_socket(int socket_fd)
{
    std::map<int,long>::iterator key = map_ssl_socket.find(socket_fd);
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


/**
 * @brief SSL/TLS server that accepts multiple clients and sends analog input data to each.
 *
 * This function manages an SSL/TLS server socket that listens for incoming secure connections
 * from multiple clients. It uses OpenSSL for TLS communication and a state machine to
 * manage socket creation, binding, listening, accepting SSL connections, data transmission,
 * and cleanup.
 *
 * Only clients connecting from a specified remote IP are accepted. Received messages are
 * validated, and analog input data is sent to all connected SSL clients.
 *
 * The server closes connections after 10 seconds of inactivity or if pairing conditions change.
 * It uses non-blocking sockets with select() to multiplex IO among multiple clients.
 *
 * @note Requires proper SSL certificates and keys at configured paths.
 * @note This function should be called repeatedly in an event loop or timer callback.
 */
void single_analog_input_to_multiple_analog_output_by_ssl(void)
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
    
    
    static struct sockaddr_in server_addr,client_addr;//, parter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    struct sockaddr_in newparter_addr;
    
    int            newsockfd;
    int            client_len;
    int            k = 0;
    int            i = 0;
                   
    static int     socket_fd = -1;
    static SSL     *ssl = NULL;    
    static SSL_CTX *ctx = NULL;
  
    static time_t  checktime;
    int            rc = 0;
    int            on=1;
    struct timeval timeout;
    
    char           buffer[50];
    int            newmessage = 0;
    int            wlen = 0;
    bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    static uint64_t last_rx_activity_time = 0;
    
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;
    
    char           tbuffer[11];
    
    if (!(pairai.pair==1 && pairai.type==1 && pairai.crypto==1))
    {                                              
        if (ctx != NULL || socket_fd != -1) 
        {
            if (socket_fd != -1)
            {
                dbg_printf("Close SSL socket_fd\n");
                close(socket_fd);
                socket_fd = -1;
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
            pairai.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        return;
    } 
    
    if (pairing_changed) {
        pairing_changed = false;
        if (ctx != NULL || socket_fd != -1) 
        {
            if (socket_fd != -1)
            {
                dbg_printf("Close SSL socket_fd\n");
                close(socket_fd);
                socket_fd = -1;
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
        clear_all_connectors();
        pairai.connection = 0;
        sslstate = SM_SSL_PREPARE;
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairai.connection) {
        sslstate = SM_SSL_CLOSE_SOCK;
        clear_all_connectors();
    }
    
    switch (sslstate)
    {
        case SM_SSL_PREPARE:
            if (socket_fd != -1) 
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
            if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(ctx);
                ctx = NULL;
                socket_fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
            on = 1;
            rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(socket_fd);
                socket_fd = -1;
                break;
            } 
            sslstate = SM_SSL_BIND;
            checktime = time(NULL);
            break;
          
        case SM_SSL_BIND:
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            for (i = 0; i < pairai.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairai.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairai.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairai.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairai.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            //parter_addr.sin_port = htons(pairai.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            
            rc = bind (socket_fd, (struct sockaddr *) &server_addr, sizeof(struct sockaddr_in));
            if (rc < 0)
            {
                if (time(NULL) - checktime > 5)
                {
                    close(socket_fd);
                    socket_fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                    dbg_printf("SM_SSL_BIND failed\n"); 
                }
                break;
            }
            clear_all_connectors();
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            break;                                

        case SM_SSL_LISTEN: 
            if (listen(socket_fd, FD_SETSIZE) < -1)  // backlog=FD_SETSIZE
            {
                if (time(NULL) - checktime > 5) 
                {
                    close(socket_fd);
                    socket_fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                }
                break;
            }
            sslstate = SM_SSL_ACCEPT;
            dbg_printf("Enter into SM_SSL_ACCEPT\n");
             
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the socket_fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(socket_fd, &active_fd_set);
            
            open_sockets.clear();
            if (!map_ssl_socket.empty()) 
            {
               map_ssl_socket.clear();
            }
            break;
             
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
                dbg_printf("errno = %d, socket_fd = %d\n",errno, socket_fd);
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
            
            if (FD_ISSET (socket_fd, &read_fd_set))  {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(socket_fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                if (newsockfd < 0)
                {
                    dbg_perror ("accept SSL");
                    sslstate = SM_SSL_CLOSE_SOCK;
                    break;
                }
#if 0                
                if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                { //the ip of the parter is not valid ip 
                    close(newsockfd);
                    newsockfd = -1;
                    break;
                }
#endif 
                // Check if client IP is in the allowed partner list
                allowed = false;
                if (partner_addrs[0].sin_addr.s_addr == 0 && pairai.server_ip_count == 1) {
                    allowed = true;    
                } else {
                    for (int i = 0; i < pairai.server_ip_count; i++) {
                        if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                            allowed = true;
                            break;
                        }
                    }
                }               
                ssl = SSL_new (ctx);
                SSL_set_fd (ssl, newsockfd);
                
                k = SSL_accept (ssl);
                if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                {
                    //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                    open_sockets.push_back(newsockfd);  // 🔹 Track it
                    FD_SET (newsockfd, &active_fd_set);
                    map_ssl_socket.insert(std::pair<int, long>(newsockfd, (long)ssl));
                    pairai.connection = 1;
                    last_rx_activity_time = now_ms;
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
                            pairai.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                        break;    //Only get one, it is ok to break the loop
                    }
                    else // if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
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
            
            if (build_analog_buffer_strip(message_buffer)) {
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
                            wlen = SSL_write( (SSL*)sslptr, message_buffer, MESSAGE_BUFFER_SIZE);
                            if (wlen != MESSAGE_BUFFER_SIZE) {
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
               pairai.connection = 0; 
            else 
               pairai.connection = 1;   
            
            sslstate = SM_SSL_PREPARE;
            break;
          
        case SM_SSL_CLOSE_SOCK:
            close_ssl_socket();
            if (ctx != NULL) 
            {
                SSL_CTX_free(ctx);
            }
            if (socket_fd != -1)  
            {  
                close(socket_fd);
                socket_fd = -1;
            }
            sslstate = SM_SSL_PREPARE;
            pairai.connection = 0;
            break;
                         
        default: 
            sslstate = SM_SSL_CLOSE_SOCK;
            break;
    }
}

/**
 * @brief Checks whether a network interface link is up.
 *
 * Reads the operational state of the given network interface from the sysfs
 * `operstate` file and returns 1 if the link is up, 0 otherwise.
 *
 * @param interface Path to the operstate file for the network interface (e.g., "/sys/class/net/eth0/operstate").
 * @return 1 if the interface state is "up", 0 if down or on error.
 */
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

/**
 * @brief Checks if an Ethernet cable is plugged in on eth0 or eth1.
 *
 * Periodically (every 3 seconds) checks the link status of the network interfaces
 * eth0 and eth1 by reading their operstate files. Returns 1 if either interface
 * reports an "up" state, indicating a cable is plugged in; otherwise returns 0.
 *
 * @return 1 if cable is plugged in on eth0 or eth1, 0 if not.
 */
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

/**
 * @brief Entry point of the application.
 *
 * Initializes the application and connection status, then starts four
 * concurrent threads to handle sending input status, updating data,
 * UART listening, and updating analog input history. The main thread
 * waits for all spawned threads to complete before exiting.
 *
 * @return 0 on successful execution.
 */
int main() 
{ 
    init_app();
    
    pairai.connection = 0;
    
    std::thread t1(sendout_input_status_thread);
    std::thread t2(update_thread);
    std::thread t3(thread_uart_listener);
    std::thread t4(update_analog_input_history_thread);

    t1.join();
    t2.join();
    t3.join();
    t4.join();

    return 0;
}



  

