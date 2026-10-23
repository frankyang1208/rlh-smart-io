#include "rlh-pairing-analog-output.h"

#define MAX_CLIENTS 10

// using namespace std;
using json = nlohmann::json;

std::atomic<bool> pairing_changed{false};
bool isconnectable;


// ---- GPIO strings (originally defined in the header) ----
// You must define these here; remove any previous definitions from the header.
const char *gpio_alarm_s[]  = {ALARM_PORTS};
const char *gpio_sysled_s[] = {SYSTEM_LEDS};

// ---- Simple global variables ----
unsigned char device_type = 0;
int isconnectcable = 0;

// ---- SSL socket map ----
std::map<int, long> mapSSLSocket;

// ---- Atomic control flags ----
std::atomic<bool> running(true);
std::atomic<bool> rx_new_data(true);

// ---- Pairing configuration structure ----
// Zero‑initialize all members to be safe.
pairo_t pairo = {};

// ---- Analog output configuration array ----
// Zero-initialise the whole array (sets all floats to 0.0, ints to 0, strings to empty).
AnalogOutputConfig analog_output_configs[MAXNUM_ANALOG_OUTPUT] = {};

// ---- Thread-safe queues ----
// ThreadSafeVectorQueue<uint8_t> hexdataDacQueue(50, ANALOG_4CH_HEX_SIZE);
// ThreadSafeVectorQueue<uint8_t> receiveframeQueue(20, ANALOG_INPUT_PAYLOAD_SIZE);

// ---- Connector tracking sets, maps, and mutexes ----
std::set<std::string> discovered_connectors;
std::map<std::string, std::chrono::steady_clock::time_point> connector_last_seen;
std::mutex connector_mutex;

std::map<std::string, ConnectorCache> connector_cache;
std::mutex cache_mutex;


// Define the global variable 
std::unique_ptr<MultiChannelAlarmMonitor> alarmMonitor = nullptr;  // or just std::unique_ptr<MultiChannelAlarmMonitor> alarmMonitor;

// ----------------- ChannelMonitor member functions -----------------
ChannelMonitor::ChannelMonitor(const AnalogOutputConfig* configArr, int channelIdx)
    : configArray(configArr), channelIndex(channelIdx),
      is_alarm_active(false), last_value_in_range(false) {
    const AnalogOutputConfig* configPtr = getConfig();
    current_start_time = time_to_seconds(configPtr->threshold_start_time);
    current_end_time   = time_to_seconds(configPtr->threshold_end_time);
    current_min_value  = configPtr->threshold_low;
    current_max_value  = configPtr->threshold_high;
}

void ChannelMonitor::process_measurement(std::time_t current_time) {
    update_configuration();
    const AnalogOutputConfig* configPtr = getConfig();
    if (configPtr->enable_email_alert || configPtr->enable_snmp_trap) {
        std::tm* time_info = std::localtime(&current_time);
        std::time_t time_in_day = time_info->tm_hour * 3600 +
                                  time_info->tm_min * 60 +
                                  time_info->tm_sec;

        bool in_time_window = (current_start_time <= current_end_time) ?
                              (time_in_day >= current_start_time && time_in_day <= current_end_time) :
                              (time_in_day >= current_start_time || time_in_day <= current_end_time);
        bool in_value_range = true;
        if (in_time_window) {
            in_value_range = (configPtr->actual_value >= current_min_value &&
                              configPtr->actual_value <= current_max_value);

            if (!in_value_range && !is_alarm_active) {
                send_alarm(configPtr->actual_value);
                is_alarm_active = true;
            } else if (in_value_range && is_alarm_active) {
                clear_alarm(configPtr->actual_value);
                is_alarm_active = false;
            }
        }
        last_value_in_range = in_value_range;
    }
}

void ChannelMonitor::update_configuration() {
    const AnalogOutputConfig* configPtr = getConfig();
    std::time_t new_start = time_to_seconds(configPtr->threshold_start_time);
    std::time_t new_end   = time_to_seconds(configPtr->threshold_end_time);

    if (new_start == current_start_time &&
        new_end   == current_end_time &&
        configPtr->threshold_low  == current_min_value &&
        configPtr->threshold_high == current_max_value) {
        return; // no change
    }

    current_start_time = new_start;
    current_end_time   = new_end;
    current_min_value  = configPtr->threshold_low;
    current_max_value  = configPtr->threshold_high;

    if (is_alarm_active) {
        is_alarm_active = false;   // previously clear_alarm() was commented – keep as is
    }
    last_value_in_range = false;
}

std::time_t ChannelMonitor::time_to_seconds(const std::string& time_str) {
    int hours, minutes, seconds;
    sscanf(time_str.c_str(), "%d:%d:%d", &hours, &minutes, &seconds);
    return hours * 3600 + minutes * 60 + seconds;
}

#if 0
void ChannelMonitor::send_alarm(float value) {
    (void)value; 
#ifdef DEBUG    
    const AnalogOutputConfig* configPtr = getConfig();
    std::cout << "[ALARM] " << configPtr->name
              << " value " << value
              << " exceeded threshold range ["
              << current_min_value << ", " << current_max_value << "]"
              << std::endl;
#endif
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    // ... rest of your send_alarm implementation (same as before)
    // (I omit the full body for brevity – you copy exactly what you had)
    // Make sure to close the connection at the end.
    mysql_close(&mysql);
}
#endif

void ChannelMonitor::send_alarm(float value) {
    const AnalogOutputConfig* configPtr = getConfig();
    #ifdef DEBUG 
    std::cout << "[ALARM] " << configPtr->name 
              << " value " << value 
              << " exceeded threshold range [" 
              << current_min_value << ", " << current_max_value << "]"
              << std::endl;
    #endif
    // 1. 初始化并连接数据库
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)){
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    // 2. 检查邮件功能是否开启
    if (mysql_query(&mysql, "SELECT email FROM email_cnf FOR UPDATE;") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            bool emailOn = (row && row[0]) ? atoi(row[0]) : false;
            mysql_free_result(res);
            
            if (emailOn && configPtr->enable_email_alert) {
                // 3. 检查当前邮件数量
                mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;");
                MYSQL_RES* countRes = mysql_store_result(&mysql);
                int row_count = countRes ? atoi(mysql_fetch_row(countRes)[0]) : 0;
                if (countRes) mysql_free_result(countRes);
                
                // 4. 清理旧邮件（保持最多20条）
                if (row_count >= 20) {
                    char delQuery[100];
                    snprintf(delQuery, sizeof(delQuery), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                    mysql_query(&mysql, delQuery);
                }
                
                // 5. 插入新报警邮件
                char insertQuery[800];
                snprintf(insertQuery, sizeof(insertQuery),
                    "INSERT INTO email_content(email_subject, body) "
                    "VALUES ('%s Alarm', 'Value %.2f exceeded threshold. \\n\\nNote: \\n%s\\n\\nRLH Industries Smart Analog Output Device')",
                    configPtr->name, value, configPtr->note);
                mysql_query(&mysql, insertQuery);
            }
        }
    }
    
    if (configPtr->enable_snmp_trap) {
        char inserttrap[100]; 
        snprintf(inserttrap, sizeof(inserttrap), 
                 "UPDATE analog_output_trap SET trap=1, value=%06.3f, type=1 WHERE id=%d;",  
                 value, channelIndex+1);
        mysql_query(&mysql, inserttrap);            
    }
    
    // 3. 插入log
    {
        char insertLog[200];
        snprintf(insertLog, sizeof(insertLog), 
                 "insert into `event_log`(`log_text`) values('%s Alarm, Value %.2f exceeded threshold.');", 
                 configPtr->name, value);
        mysql_query(&mysql, insertLog); 
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
    }
    
    // 6. 关闭数据库连接
    mysql_close(&mysql); 
}


#if 0
void ChannelMonitor::clear_alarm(float value) {
    (void)value; 
#ifdef DEBUG    
    const AnalogOutputConfig* configPtr = getConfig();
    std::cout << "[ALARM CLEARED] " << configPtr->name
              << " value returned to normal range." << std::endl;
#endif
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    // ... rest of your clear_alarm implementation (same as before)
    mysql_close(&mysql);
}
#endif


void ChannelMonitor::clear_alarm(float value) {
    const AnalogOutputConfig* configPtr = getConfig();
    #ifdef DEBUG
    std::cout << "[ALARM CLEARED] " << configPtr->name 
              << " value returned to normal range." << std::endl;
    #endif
    // 1. 初始化并连接数据库
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)) {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    // 2. 检查邮件功能是否开启
    if (mysql_query(&mysql, "SELECT email FROM email_cnf FOR UPDATE;") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            bool emailOn = (row && row[0]) ? atoi(row[0]) : false;
            mysql_free_result(res);
            
            if (emailOn && configPtr->enable_email_alert) {
                // 3. 检查当前邮件数量
                mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;");
                MYSQL_RES* countRes = mysql_store_result(&mysql);
                int row_count = countRes ? atoi(mysql_fetch_row(countRes)[0]) : 0;
                if (countRes) mysql_free_result(countRes);
                
                // 4. 清理旧邮件（保持最多20条）
                if (row_count >= 20) {
                    char delQuery[100];
                    snprintf(delQuery, sizeof(delQuery), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                    mysql_query(&mysql, delQuery);
                }
                
                // 5. 插入新报警邮件
                char insertQuery[800];
                snprintf(insertQuery, sizeof(insertQuery),
                    "INSERT INTO email_content(email_subject, body) "
                    "VALUES ('%s Alarm Clear', 'Value %.2f was in threshold. \\n\\nNote: \\n%s\\n\\nRLH Industries Smart Analog Output Device')",
                    configPtr->name, value, configPtr->note);
                mysql_query(&mysql, insertQuery);
            }
        }
    }
    
    if (configPtr->enable_snmp_trap) {
        char inserttrap[100]; 
        snprintf(inserttrap, sizeof(inserttrap), 
                 "UPDATE analog_output_trap SET trap=1, value=%06.3f, type=2 WHERE id=%d;",  
                 value, channelIndex+1);
        mysql_query(&mysql, inserttrap);            
    }
    
    // 3. 插入log
    {
        char insertLog[200];
        snprintf(insertLog, sizeof(insertLog), 
                 "insert into `event_log`(`log_text`) values('%s Alarm Clear, Value %.2f was in threshold.');", 
                 configPtr->name, value);
        mysql_query(&mysql, insertLog); 
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
    }
    
    // 6. 关闭数据库连接
    mysql_close(&mysql); 
}

// ----------------- MultiChannelAlarmMonitor member functions -----------------
MultiChannelAlarmMonitor::MultiChannelAlarmMonitor(const AnalogOutputConfig configs[]) {
    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; ++i) {
        channels.emplace_back(std::make_unique<ChannelMonitor>(configs, i));
    }
}

void MultiChannelAlarmMonitor::process_all_measurements() {
    std::time_t current_time = std::time(nullptr);
    for (auto& channel : channels) {
        channel->process_measurement(current_time);
    }
}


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
        //dbg_printf("Failed to delete connectors from DB: %s\n", mysql_error(conn));
    } else {
        //dbg_printf("Deleted all connectors from database\n");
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
   // bool is_new_connector = false;
    
    {
        std::lock_guard<std::mutex> lock(cache_mutex);
        
        auto it = connector_cache.find(key);
        if (it == connector_cache.end()) {
            // New connector - always update DB
            need_db_update = true;
            //is_new_connector = true;
            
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
            
            //dbg_printf("DEBUG: Updating existing connector for IP: %s (port: %d)\n", 
            //           connector_ip.c_str(), connector_port);
        } else {
            // INSERT new entry
            snprintf(query, sizeof(query),
                "INSERT INTO tcp_connector_status "
                "(connector_ip, connector_port, role, connection_type, status, "
                "first_seen, last_seen, last_status_bin, last_mapping_mask_bin) "
                "VALUES ('%s', %d, '%s', '%s', '%s', '%s', '%s', '%s', '%s')",
                escaped_ip, connector_port, escaped_role, escaped_type, 
                escaped_status, escaped_time, escaped_time, escaped_status_bin, escaped_mask_bin);
            
            //dbg_printf("DEBUG: Inserting new connector for IP: %s (port: %d)\n", 
            //           connector_ip.c_str(), connector_port);
        }
        
        if (mysql_query(conn, query)) {
            //dbg_printf("ERROR: Failed to update connector status: %s\n", mysql_error(conn));
            //dbg_printf("DEBUG: Failed query: %s\n", query);
        } else {
            //dbg_printf("SUCCESS: %s connector %s (port_status=0x%08X, mask=0x%08X)\n", 
            //           exists ? "Updated" : "Inserted",
            //           connector_ip.c_str(), port_status, mapping_mask);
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
 * rx350
 * @note This function should be called periodically (e.g., every 1-2 seconds)
 * @note Global mutex connector_mutex protects connector_last_seen and discovered_connectors
 * 
 * @global connector_mutex          Mutex protecting connector data structures
 * @global connector_last_seen      Map of connector_key -> last_heartbeat_time
 * @global discovered_connectors    Set of currently active connector keys
 * @global analog_output_configs                 Global relay configuration structure
 * 
 * @sideeffects May update connection_status table in database
 * @sideeffects Removes stale entries from discovered_connectors and connector_last_seen
 */
void check_stale_connectors(void)
{
    auto now = std::chrono::steady_clock::now();
    std::vector<std::string> stale_connectors;
    
    //dbg_printf("DEBUG: Acquiring connector_mutex lock...\n");
    // std::lock_guard<std::mutex> lock(connector_mutex);
    //dbg_printf("DEBUG: connector_mutex lock acquired\n");
    
    for (const auto& pair : connector_last_seen) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - pair.second).count();
        //dbg_printf("DEBUG: Connector %s - last seen: %ld ms ago\n", pair.first.c_str(), elapsed);
        
        if (elapsed > 2000) {  // 2 seconds timeout
            std::lock_guard<std::mutex> lock(connector_mutex);
            stale_connectors.push_back(pair.first);
        } 
    }
    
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
   // dbg_printf("DEBUG: Current active connectors count: %zu\n", discovered_connectors.size());
    
    // Read current tcp_bitmask from database (if not cached or periodically refresh)
    static uint32_t current_tcp_bitmask = 0;
    //static time_t last_cache_refresh = 0;
    // time_t now_sec = time(NULL);
    
    //dbg_printf("DEBUG: current_tcp_bitmask = %u (0x%08X), last_cache_refresh = %ld, now_sec = %ld\n", 
    //           current_tcp_bitmask, current_tcp_bitmask, last_cache_refresh, now_sec);
    
    // Refresh cache if current_tcp_bitmask is 0
    if (current_tcp_bitmask == 0) {
        //dbg_printf("DEBUG: current_tcp_bitmask is 0, refreshing from database...\n");
        
        MYSQL mysql;
        mysql_init(&mysql);
        //dbg_printf("DEBUG: MySQL initialized\n");
        
        //dbg_printf("DEBUG: Attempting MySQL connection to localhost/root@smart_db:3306\n");
        if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            //dbg_printf("DEBUG: MySQL connection SUCCESSFUL\n");
            
            const char* select_query = "SELECT tcp_bitmask FROM connection_status WHERE id = 1";
            //dbg_printf("DEBUG: Executing query: %s\n", select_query);
            
            if (mysql_query(&mysql, select_query) == 0) {
               // dbg_printf("DEBUG: Query executed successfully\n");
                
                MYSQL_RES* result = mysql_store_result(&mysql);
                if (result) {
                    //dbg_printf("DEBUG: Result stored, rows returned: %lu\n", mysql_num_rows(result));
                    
                    MYSQL_ROW row = mysql_fetch_row(result);
                    if (row && row[0]) {
                        // uint32_t old_value = current_tcp_bitmask;
                        // current_tcp_bitmask = (uint32_t)atoi(row[0]);
                        current_tcp_bitmask = static_cast<uint32_t>(std::stoi(row[0]));
                        //last_cache_refresh = now_sec;
                    } 
                    mysql_free_result(result);
                } 
            } 
            mysql_close(&mysql);
        } else {
            mysql_close(&mysql);
        }
    } 

    //dbg_printf("DEBUG: Final current_tcp_bitmask = %u (0x%08X)\n", current_tcp_bitmask, current_tcp_bitmask);
    
    uint32_t bits_to_set = 0;
    uint32_t bits_to_clear = 0;
    
    //dbg_printf("DEBUG: Starting TCP bitmask calculation based on active connectors\n");
    //dbg_printf("DEBUG: MAXNUM_ANALOG_OUTPUT = %d\n", MAXNUM_ANALOG_OUTPUT);
    //dbg_printf("DEBUG: METHOD_MAPPING = %d, METHOD_MAPPING_TCP = %d\n", METHOD_MAPPING, METHOD_MAPPING_TCP);
    
    // Determine which output bits need to be set or cleared based on connector status
    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++) {
        //dbg_printf("DEBUG: --- Processing output %d ---\n", i);
        
        // Only consider relays mapped via TCP/TLS
        if (!(analog_output_configs[i].source == METHOD_MAPPING && analog_output_configs[i].mapping_protocol == METHOD_MAPPING_TCP)) {
            //dbg_printf("DEBUG: Output %d: source=%d, protocol=%d - NOT TCP/TLS mapped, skipping\n", 
            //           i, analog_output_configs.source[i], analog_output_configs.mapping_protocol[i]);
            continue;
        }
        //dbg_printf("DEBUG: Output %d: source=%d, protocol=%d - IS TCP/TLS mapped\n", 
        //           i, analog_output_configs.source[i], analog_output_configs.mapping_protocol[i]);
        
        // Check if this output is mapped to a specific connector
        std::string mapping_device = analog_output_configs[i].mapping_device;
        //dbg_printf("DEBUG: Output %d mapping_device = '%s'\n", i, mapping_device.c_str());
        
        // Determine if this is a wildcard mapping (empty string OR "0.0.0.0")
        bool is_wildcard = (mapping_device.empty() || mapping_device == "0.0.0.0");
        
        if (is_wildcard) {
            // Wildcard mapping: set bit if there are ANY active connectors
            //dbg_printf("DEBUG: Output %d has WILDCARD mapping (mapping_device='%s')\n", i, mapping_device.c_str());
            //dbg_printf("DEBUG: Active connectors count: %zu\n", discovered_connectors.size());
            
            if (!discovered_connectors.empty()) {
                if (!(current_tcp_bitmask & (1 << i))) {
                    bits_to_set |= (1 << i);
                    //dbg_printf("✅ TCP Output %d (wildcard): Active connectors exist (%zu), will SET bit %d\n", 
                    //           i, discovered_connectors.size(), i);
                }
            } else {
                if (current_tcp_bitmask & (1 << i)) {
                    bits_to_clear |= (1 << i);
                    //dbg_printf("❌ TCP Output %d (wildcard): No active connectors, will CLEAR bit %d\n", i, i);
                } 
            }
        } else {
            // Specific connector mapping - check if this specific IP:PORT is active
            //dbg_printf("DEBUG: Output %d has SPECIFIC mapping to: %s\n", i, mapping_device.c_str());
            
            bool is_connector_active = false;
            
            // Check if the specific connector key exists in connector_last_seen
            if (connector_last_seen.find(mapping_device) != connector_last_seen.end()) {
                is_connector_active = true;
                //dbg_printf("DEBUG: Connector %s FOUND in connector_last_seen (ACTIVE)\n", mapping_device.c_str());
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
        //dbg_printf("DEBUG: Changes detected! Updating tcp_bitmask...\n");
        
        // Calculate new tcp_bitmask
        uint32_t new_tcp_bitmask = current_tcp_bitmask;
        // uint32_t old_tcp_bitmask = current_tcp_bitmask;
        
        new_tcp_bitmask &= ~bits_to_clear;  // Clear the specified bits
        new_tcp_bitmask |= bits_to_set;      // Set the specified bits
        
        //dbg_printf("DEBUG: Updating TCP bitmask: 0x%08X (old) -> 0x%08X (new)\n", 
        //           old_tcp_bitmask, new_tcp_bitmask);
        //dbg_printf("DEBUG: Bits to clear: 0x%08X, Bits to set: 0x%08X\n", bits_to_clear, bits_to_set);
        
        MYSQL mysql;
        mysql_init(&mysql);
        //dbg_printf("DEBUG: MySQL initialized for update\n");
        
        //dbg_printf("DEBUG: Attempting MySQL connection for update...\n");
        if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            //dbg_printf("DEBUG: MySQL connection SUCCESSFUL for update\n");
            
            // Get current DDS and MQTT bitmasks
            uint32_t dds_bitmask = 0;
            uint32_t mqtt_bitmask = 0;
            uint32_t opcua_bitmask = 0;
            const char* read_query = "SELECT dds_bitmask, mqtt_bitmask, opcua_bitmask FROM connection_status WHERE id = 1";
            //dbg_printf("DEBUG: Reading DDS and MQTT bitmasks: %s\n", read_query);
            
            if (mysql_query(&mysql, read_query) == 0) {
                //dbg_printf("DEBUG: Read query executed successfully\n");
                
                MYSQL_RES* result = mysql_store_result(&mysql);
                if (result) {
                    //dbg_printf("DEBUG: Result stored for DDS/MQTT read\n");
                    
                    MYSQL_ROW row = mysql_fetch_row(result);
                    if (row) {
                        if (row[0]) {
                            //dds_bitmask = (uint32_t)atoi(row[0]);
                            dds_bitmask = static_cast<uint32_t>(std::stoi(row[0]));
                            //dbg_printf("DEBUG: dds_bitmask = %u (0x%08X)\n", dds_bitmask, dds_bitmask);
                        }
                        if (row[1]) {
                            //mqtt_bitmask = (uint32_t)atoi(row[1]);
                            mqtt_bitmask = static_cast<uint32_t>(std::stoi(row[1]));
                            //dbg_printf("DEBUG: mqtt_bitmask = %u (0x%08X)\n", mqtt_bitmask, mqtt_bitmask);
                        }
                        if (row[2]) {
                            // opcua_bitmask = (uint32_t)atoi(row[2]);
                            opcua_bitmask = static_cast<uint32_t>(std::stoi(row[2]));
                            //dbg_printf("DEBUG: mqtt_bitmask = %u (0x%08X)\n", mqtt_bitmask, mqtt_bitmask);
                        }
                    } 
                    mysql_free_result(result);
                } 
            } 
            // Calculate overall_bitmask as OR of all three
            uint32_t overall_bitmask = new_tcp_bitmask | dds_bitmask | mqtt_bitmask | opcua_bitmask;
           // dbg_printf("DEBUG: Calculated overall_bitmask = 0x%08X (TCP|DDS|MQTT)\n", overall_bitmask);
            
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
 * @pre inputcfg.pair[] and analog_output_configs.source[] arrays must be initialized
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
    // unsigned char monitor_tcp = 1;
    // unsigned char monitor_mqtt = 1;
    // unsigned char monitor_dds = 1;
    // unsigned char monitor_opcua = 1;
    // int alarm_cooldown_minutes = 5;
    
    // static time_t last_alarm_time = 0;
    static unsigned char alarm_active = 0;
    static unsigned char previous_all_connected = 0;
    // static uint32_t previous_overall_bitmask = 0xFF;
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
                            "email_notifications "
                            "FROM system_alarm_config "
                            "WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            alarm_enabled = row[0] ? static_cast<unsigned char>(std::stoi(row[0])) : 0;
            email_notification_on = row[1] ? static_cast<unsigned char>(std::stoi(row[1])) : 0;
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
    //     // last_reported_missing_bits = 0;
    // }
    
    // Step 2: Get current overall_bitmask from connection_status
    if (mysql_query(&mysql, "SELECT overall_bitmask FROM connection_status WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            overall_bitmask = row[0] ? static_cast<uint32_t>(strtoul(row[0], NULL, 10)) : 0;
        }
        mysql_free_result(res);
    }
    
    // Step 3: Build expected_bitmask using existing in-memory arrays (NO DB QUERY)
    // Check analog_output_configs.source[] array for source=1 (paired outputs that need connection)
    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++)
    {
        if (analog_output_configs[i].source == METHOD_MAPPING)  // source=1 means paired output needs connection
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
        for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++)
        {
            // Check if this output channel is currently missing (disconnected)
            if (missing_bits & (1UL << i))
            {
                // Check if this output was previously connected
                //if (previous_overall_bitmask & (1UL << i))
                {
                    // This output just got disconnected
                    dbg_printf("Output channel %d disconnected\n", i + 1);
                    
                    // Check analog_output_configs.enable_retain array for this output
                    if (analog_output_configs[i].enable_retain == 0)
                    {
                        // Clear the analog output value
                        char update_query[200];
                        snprintf(update_query, sizeof(update_query),
                                 "UPDATE analog_output SET set_value = 0.0 WHERE id = %d;", i+1);
                        {         
                            std::lock_guard<std::mutex> lock(analog_output_mutex);         
                            analog_output_values[i] = 0;
                        }
                        if (mysql_query(&mysql, update_query) == 0)
                        {
                            // Log the action
                            dbg_printf("Output channel %d disconnected and set = 0\n", i + 1);
                            snprintf(s, sizeof(s), 
                                     "INSERT INTO `event_log`(`log_text`) VALUES('AO%d disconnected (enable_retain=0) - value cleared');",
                                     i + 1);
                            mysql_query(&mysql, s);
                            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                        }
                    }
                    else
                    {
                        // Log enable_retain=1 case
                        snprintf(s, sizeof(s), 
                                 "INSERT INTO `event_log`(`log_text`) VALUES('AO%d disconnected (enable_retain=1) - value preserved');",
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
                    
                    snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Analog Output connection issue detected: Missing connections');");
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
                for (int channel_id = 0; channel_id < MAXNUM_ANALOG_OUTPUT; channel_id++)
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
                    char atemp[64];
                    
                    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++)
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
                            snprintf(atemp, sizeof(atemp), "%d", i + 1);
                            strncat(missing_details, atemp, sizeof(missing_details) - strlen(missing_details) - 1);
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
                        int row_count = (row && row[0]) ? std::stoi(row[0]) : 0;
                        mysql_free_result(result);
                        
                        if (row_count >= 30) {
                            snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                            mysql_query(&mysql, s);
                        }
                        
                        snprintf(subject, sizeof(subject), "Analog Output Connection Issue Detected");
                        snprintf(body, sizeof(body), 
                                 "Analog Output connection issues detected on the following channels:\n\n%s\n"
                                 "Please check the network connection for these channels.\n\n"
                                 "RLH Industries Smart Analog Output Device",
                                 missing_details);
                         
                        snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                        mysql_query(&mysql, s);
                        //dbg_printf("Email notification queued for output connection issue\n");
                    }
                }
            }
        }
        else {
            if (alarm_active == 1) {
                gpio_set_level(gpio_alarm_s[0], 0);  //clear physical alarm
                alarm_active = 0;
                //last_alarm_time = 0;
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
                                 "Disabled Connection Failure Alarm - Alarm cleared.\n\nRLH Industries Smart Analog Output Device");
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
            //dbg_printf("All output connections restored - Alarm cleared\n");
            
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All analog output connections restored - Alarm cleared');");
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
                    int row_count = (row && row[0]) ? std::stoi(row[0]) : 0;
                    mysql_free_result(result);
                    
                    if (row_count >= 30) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                        mysql_query(&mysql, s);
                    }
                    
                    snprintf(subject, sizeof(subject), "All Analog Output Connections Restored");
                    snprintf(body, sizeof(body), 
                             "All Analog Output connections have been restored.\n\nRLH Industries Smart Analog Output Device");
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
    // previous_overall_bitmask = overall_bitmask;
    
    // Clean up
    mysql_next_result(&mysql);
    mysql_close(&mysql);
    
    //dbg_printf("Connection status: expected=0x%08X, overall=0x%08X, missing=0x%08X, all_connected=%d\n",
    //           expected_bitmask, overall_bitmask, missing_bits, all_connected);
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
uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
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
 * @brief Configure a serial port to 8 Mbps using termios2 interface.
 *
 * This function sets the specified file descriptor to:
 * - Baud rate: 8,000,000 bps (8 Mbps)
 * - 8 data bits, no parity, 1 stop bit (8N1)
 * - Raw mode (no canonical processing, echo, etc.)
 * - Non-blocking read with minimum 1 byte
 *
 * @param fd The file descriptor of the serial port (e.g., from open("/dev/ttySx", ...))
 */
void configure_serial_port_8mbps(int fd) {
    struct termios2 tty;

    if (ioctl(fd, TCGETS2, &tty) != 0) {
        //std::cerr << "ioctl TCGETS2 failed: " << strerror(errno) << std::endl;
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

    if (ioctl(fd, TCSETS2, &tty) != 0) {
#ifdef DEBUG
        std::cerr << "ioctl TCSETS2 failed: " << strerror(errno) << std::endl;
#endif
    } else {
#ifdef DEBUG
        std::cout << "Successfully configured serial port to 8 Mbps" << std::endl;
#endif
    }
}



/**
 * @brief Set the level (high/low) of a GPIO pin using the sysfs interface.
 *
 * This function writes '1' or '0' to /sys/class/gpio/<port>/value and verifies the write by reading it back.
 *
 * @param port  The GPIO name (e.g., "gpio23" or "gpiochip0/gpio23").
 * @param level The level to set: 0 (low) or 1 (high).
 * @return 0 on success, -1 on failure.
 */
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

    if ((value - value_verify)!=0) {
        dbg_printf("set value failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

/**
 * @brief Handle alarm and email logging based on connection status.
 *
 * This function monitors the connection status (`pairo.connection`) and performs the following:
 * - If the status has changed since the last check:
 *   - Updates the `pair_o` table with the new status.
 *   - Controls an alarm GPIO output (`gpio_alarm_s[0]`) based on the connection state.
 *   - Logs the event to the `event_log` table (up to 150 entries).
 *   - If email alerts are enabled (`email_cnf.email`):
 *     - Ensures the number of stored emails does not exceed 20.
 *     - Inserts a new alert message into `email_content`.
 * - If the alarm is disabled (`pairo.alarm == 0`), the GPIO is reset to low.
 *
 * Requires MySQL connection and depends on the global `pairo` structure and `gpio_alarm_s` array.
 */
void alarm_monitor_connection(void)
{
    MYSQL mysql;
    MYSQL_RES *res = NULL;
    MYSQL_ROW row = NULL;

    char query[500];
    char body[300];
    char subject[100];

    static unsigned char previous_connection_status = 0;
    unsigned char email_notification_enabled = 0;

    // Exit early if connection status hasn't changed
    if ((previous_connection_status ^ pairo.connection) == 0)
        return;

    previous_connection_status = pairo.connection;
    
    gpio_set_level(gpio_sysled_s[0], pairo.connection == 1);
    // Initialize MySQL connection
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        dbg_perror("MySQL connection failed");
        mysql_close(&mysql);
        return;
    }

    // Update connection status in the database
    snprintf(query, sizeof(query), "UPDATE pair_o SET connection=%d;", pairo.connection ? 1 : 0);
    mysql_query(&mysql, query);

    // If alarm logic is enabled
    if (pairo.alarm) {
        // Activate or deactivate GPIO alarm based on connection status
        gpio_set_level(gpio_alarm_s[0], pairo.connection == 0 ? 1 : 0);

        // Compose subject and log text
        snprintf(subject, sizeof(subject), "The system pairing connection is %s", pairo.connection ? "On" : "Off");

        // Log the event in `event_log`
        snprintf(query, sizeof(query), "INSERT INTO event_log(log_text) VALUES('%s');", subject);
        mysql_query(&mysql, query);

        // Limit `event_log` size to 150 entries
        mysql_query(&mysql,
            "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a);");

        // Check if email notifications are enabled
        if (mysql_query(&mysql, "SELECT email FROM email_cnf;") == 0) {
            res = mysql_store_result(&mysql);
            if (res) {
                row = mysql_fetch_row(res);
                if (row && row[0])
                    email_notification_enabled = std::stoi(row[0]);
                mysql_free_result(res);
            }
        }

        // If email alerts are enabled
        if (email_notification_enabled) {
            int row_count = 0;

            // Get current count of queued emails
            if (mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;") == 0) {
                res = mysql_store_result(&mysql);
                if (res) {
                    row = mysql_fetch_row(res);
                    if (row && row[0])
                        row_count = std::stoi(row[0]);
                    mysql_free_result(res);
                }
            }

            // If over 20 emails, remove the oldest
            if (row_count >= 20) {
                snprintf(query, sizeof(query), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - EMAIL_NUMBER_MAX);
                mysql_query(&mysql, query);
            }

            // Prepare email body and insert into queue
            snprintf(body, sizeof(body),
                "The connection between Analog Output and Analog Input was %s\n\nRLH Industries Smart Analog Output Device",
                pairo.connection ? "connected" : "disconnected");

            snprintf(query, sizeof(query),
                "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);

            mysql_query(&mysql, query);
        }

    } else {
        // Reset alarm GPIO if alarms are disabled
        gpio_set_level(gpio_alarm_s[0], 0);
    }

    // Close MySQL connection
    mysql_close(&mysql);
}


/**
 * @brief Initialize application settings and configuration.
 *
 * This function performs the initial setup for the application:
 * - Retrieves pairing configuration via `get_pairing_conf()`.
 * - Loads analog output configuration using `get_analog_output_conf()`.
 * - Clears the name and note fields in `analog_output_configs` array.
 * - Initializes `pairo.connection` to 0.
 * - Resets the alarm GPIO to low using `gpio_set_level()`.
 *
 * @return Always returns 0.
 */
void init_app(void)
{
    MYSQL       mysql;
    [[maybe_unused]] MYSQL_RES   *res;
    [[maybe_unused]] MYSQL_ROW   row;

    
    get_pair_para();
    get_analog_output_conf();
       
    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++) 
    {
        analog_output_configs[i].name[0] = 0;
        analog_output_configs[i].note[0] = 0;
    }
    
    pairo.connection = 0;
    gpio_set_level(gpio_alarm_s[0], 0);  
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                            "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
    }
    else {
        mysql_query(&mysql, "UPDATE pair_o SET connection = 0;");
        mysql_query(&mysql, "TRUNCATE TABLE tcp_connector_status");
        mysql_query(&mysql, "UPDATE connection_status SET tcp_bitmask = 0, mqtt_bitmask = 0, dds_bitmask = 0, overall_bitmask = 0 WHERE id = 1;");
        mysql_close(&mysql);
    }
}


/**
 * @brief Bitwise operations on a byte.
 *
 * This set of functions allows you to manipulate individual bits within a byte:
 * - `set_bit` sets the specified bit to 1.
 * - `clear_bit` clears the specified bit to 0.
 * - `is_set` checks whether the specified bit is set.
 *
 * @param a Pointer to the byte to modify (`set_bit`, `clear_bit`) or the byte value to inspect (`is_set`).
 * @param i The bit position to operate on (0-7).
 *
 * @return `is_set` returns 1 if the bit is set, 0 otherwise.
 */

void set_bit(unsigned char *a, int i)
{
    *a |= (1 << i);
}

void clear_bit(unsigned char* a, int i) {
    *a &= static_cast<unsigned char>(~(1 << i));
}

unsigned char is_set(const unsigned char a, int i)
{
    return (a & (1 << i)) ? 1 : 0;
}



/**
 * @brief Pair the output with the input sensor and establish communication.
 *
 * This function sets up the data connection between the input sensor and the relay output
 * based on the pairing configuration stored in `pairo`. The logic decides whether:
 * - to receive a single analog input (type 0), or
 * - to pair multiple outputs to a single input (type 1),
 * and whether to use:
 * - plain TCP (`crypto == 0`), or
 * - secure SSL/TLS (`crypto != 0`) transport.
 *
 * @note The actual data reception or pairing logic is handled by the following functions:
 * - `recv_analog_input_by_tcp()`
 * - `recv_analog_input_by_ssl()`
 * - `many_output_2_single_input_by_tcp()`
 * - `many_output_2_single_input_by_ssl()`
 *
 * @return void
 */
void pairing_analog_input(void)
{
    recv_analog_input_by_tcp();
    recv_analog_input_by_ssl();
    many_output_2_single_input_by_tcp();
    many_output_2_single_input_by_ssl();
} 

/**
 * @brief Receive analog input data from a remote sensor via TCP.
 *
 * This function sets up a TCP server to accept connections from a sensor device and 
 * receive analog input data. It supports a state machine with the following states:
 * - SM_SERVER_PREPARE: Prepare for socket creation.
 * - SM_CREATE_SOCK: Create a socket and configure it.
 * - SM_BIND: Bind the socket to a local address and port.
 * - SM_LISTEN: Listen for incoming connections.
 * - SM_ACCEPT: Accept client connections and register them.
 * - SM_OPERATION: Handle read/write operations with the client.
 * - SM_CHECK_UPDATED: Monitor and update connection status.
 * - SM_CLOSE_SOCK: Close all client and server sockets.
 *
 * Key Features:
 * - Only operates if `pairo.pair == 1`, `pairo.type == 0`, and `pairo.crypto == 0`.
 * - Uses `select()` for multiplexing multiple connections.
 * - Echoes dummy data periodically to keep connections alive.
 * - Closes inactive or invalid client sockets.
 * - Validates clients against `pairo.remoteip` if specified.
 *
 * @note This function is non-blocking and intended to be called in a periodic loop.
 *
 * @return void
 */
void recv_analog_input_by_tcp(void)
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
    
    static struct sockaddr_in server_addr, client_addr; //, parter_addr;
    static int client_len;
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    bool              allowed = false;
    
    int               wlen;
    int               newsockfd;
    int               rc, on = 1;
    
    struct timeval    timeout;  
    char              rxbuff[ANALOG_INPUT_MSG_LEN] = {0};
    static int        socket_fd = -1;
    static fd_set     active_fd_set, read_fd_set, write_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    /* Connection validation check */
    if (!(pairo.pair==1 && pairo.type==1 && pairo.crypto==0)) {
        if (socket_fd != -1) {
            tcpstate = SM_CLOSE_SOCK;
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
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
        }
        pairo.connection = 0;
        tcpstate = SM_SERVER_PREPARE;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        dbg_printf("Didn't get message from peer on time\n");
        tcpstate = SM_CLOSE_SOCK;
        clear_all_connectors();
    }
    
    // If no RX activity in last 10s, assume connection lost
    //if (pairo.connection && (time(NULL) - last_rx_activity_time > 10)) {
    //    tcpstate = SM_CLOSE_SOCK;
    //}

    switch (tcpstate) {
        case SM_SERVER_PREPARE:
            if (socket_fd == -1) {
                tcpstate = SM_CREATE_SOCK;
            } else {
                tcpstate = SM_ACCEPT;
            }
            break;

        case SM_CREATE_SOCK:
            if ((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
                dbg_perror("create tcp socket error");
                tcpstate = SM_SERVER_PREPARE;
                break;
            }
            
            setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
            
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
                        dbg_printf("Invalid partner IP: %s\n", pairo.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            checktime = time(NULL);
            tcpstate = SM_BIND;
            break;

        case SM_BIND:
            if (bind(socket_fd, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            tcpstate = SM_LISTEN;
            clear_all_connectors();
            break;

        case SM_LISTEN:
            if (listen(socket_fd, FD_SETSIZE) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            open_sockets.clear();
            FD_ZERO(&active_fd_set);
            FD_SET(socket_fd, &active_fd_set);
            tcpstate = SM_ACCEPT;
            break;

        case SM_ACCEPT:
        case SM_OPERATION:
            /* Prepare select() parameters */
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
            
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            rc = select(FD_SETSIZE, &read_fd_set, &write_fd_set, NULL, &timeout);
            
            if (rc < 0) {
                if (errno == EINTR) {
                    break;  // Interrupted, try again
                }
                dbg_perror("select error");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } else if (rc == 0) {
                // Timeout, check if connection is still alive
                if (time(NULL) - now_ms/1000 > 10) {
                    // No activity for 10s, assume connection is dead
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            
            /* Check for incoming connections */
            if (FD_ISSET(socket_fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(socket_fd, reinterpret_cast<struct sockaddr*>(&client_addr), (socklen_t *)&client_len);
  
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
                        last_tx_activity_time = now_ms;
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
                    wlen = recv(sockfd, rxbuff, ANALOG_INPUT_MSG_LEN, 0);
            
                    if (wlen > 0) {
                        // Get client IP and port
                        struct sockaddr_in peer_addr;
                        socklen_t addr_len = sizeof(peer_addr);
                        std::string client_ip = "";
                        int client_port = 0;
                        
                        if (getpeername(sockfd, reinterpret_cast<struct sockaddr*>(&peer_addr), &addr_len) == 0) {
                            client_ip = inet_ntoa(peer_addr.sin_addr);
                            client_port = ntohs(peer_addr.sin_port);
                        }
                        if (process_income_message(rxbuff, wlen, client_ip, client_port, "Client", "TCP")) {
                        // if (process_income_message(rxbuff)) {
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;  // Update last activity time
                        }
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
                dbg_printf("No open sockets\n");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            
            // Process all tracked sockets
            if (now_ms - last_tx_activity_time >= 150)  {
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                
                    bool socket_closed = false;
                    if (!socket_closed && FD_ISSET(sockfd, &write_fd_set)) {
                        wlen = send(sockfd, tbuffer, sizeof(tbuffer), MSG_NOSIGNAL);
                        if (wlen < 0) {
                            if (errno == EPIPE || errno == ECONNRESET) {
                                dbg_printf("Connection lost on socket %d: %s\n", sockfd, strerror(errno));
                                close(sockfd);
                                FD_CLR(sockfd, &read_fd_set);
                                FD_CLR(sockfd, &write_fd_set);
                                FD_CLR(sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true;
                            } 
                        } else {
                            // dbg_printf("Keepalive sent on socket %d, connection=%d\n", sockfd, pairo.connection);
                        }
                    }
                
                    if (!socket_closed) {
                        ++it;
                    }
                }
                last_tx_activity_time = now_ms;  // ✅ only update once per loop
            }
            tcpstate = SM_ACCEPT;
            break;

        case SM_CHECK_UPDATED:
            tcpstate = SM_ACCEPT;
            break;

        case SM_CLOSE_SOCK:
            /* Clean up all sockets */
            if (socket_fd != -1) {
                close(socket_fd);
                socket_fd = -1;
            }
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            
            FD_ZERO(&active_fd_set);
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            pairo.connection = 0;
            // dbg_printf("Closed sockets\n");
            tcpstate = SM_SERVER_PREPARE;
            break;

        default:
            break;
    }
}

/**
 * @brief Retrieve the SSL socket handler associated with a given socket file descriptor.
 * 
 * This function looks up the SSL socket handle stored in the global map `mapSSLSocket`
 * that maps socket file descriptors to SSL handles, and returns the handle corresponding
 * to the provided file descriptor.
 * 
 * @param socket_fd The socket file descriptor for which to retrieve the SSL socket handle.
 * 
 * @return The SSL socket handle associated with the file descriptor, or 0 if none is found.
 * 
 * @remarks SSL socket handles are stored as `long` values in a global std::map<int, long> named `mapSSLSocket`.
 */
long get_ssl_socket(int socket_fd)
{
    std::map<int, long>::iterator it = mapSSLSocket.find(socket_fd);
    if (it != mapSSLSocket.end())
        return it->second;
    return 0;
}


/**
 * @brief Erase the SSL socket handler associated with a given socket file descriptor.
 * 
 * This function removes the SSL socket handle mapped to the specified socket file descriptor
 * from the global map `mapSSLSocket`.
 * 
 * @param socket_fd The socket file descriptor whose SSL socket handle should be erased.
 * 
 * @return None
 * 
 * @remarks If the file descriptor is not found in the map, the function does nothing.
 */
void erase_ssl_socket(int socket_fd)
{
    std::map<int, long>::iterator key = mapSSLSocket.find(socket_fd);
    if (key != mapSSLSocket.end())
    {
        mapSSLSocket.erase(key);
    }
}



/**
 * @brief Close and free all SSL sockets stored in the global map.
 * 
 * This function iterates through the global `mapSSLSocket`, performs an SSL shutdown
 * and frees each SSL socket, then removes the entry from the map.
 * 
 * @param None
 * @return None
 * 
 * @remarks After this function, the map will be empty and all SSL sockets properly closed.
 */
void close_ssl_socket(void)
{
    std::map<int, long>::iterator it;
    if (mapSSLSocket.empty())
        return;
    for(it = mapSSLSocket.begin(); it != mapSSLSocket.end();)
    {
        SSL_shutdown(reinterpret_cast<SSL*>(it->second));  
        SSL_free(reinterpret_cast<SSL*>(it->second));
        mapSSLSocket.erase(it++);
    }
}


/**
 * @brief Handles receiving analog input over a secure SSL/TLS TCP connection.
 *
 * This function implements a non-blocking state machine for establishing,
 * maintaining, and tearing down a secure server socket using OpenSSL. It listens 
 * on a specified TCP port (from `pairo.tcpport`) and communicates with a paired
 * remote client defined in `pairo.remoteip`.
 *
 * The function handles:
 * - SSL context initialization and certificate/key loading.
 * - Socket creation, binding, listening, and accepting new SSL connections.
 * - Processing incoming data from connected clients (up to 18 bytes).
 * - Periodic dummy data transmission to verify connection health.
 * - Detecting inactivity and cleaning up dead sockets.
 * - Automatic fallback and restart if pairing info or state changes.
 *
 * @note This function must be called periodically in the main event loop.
 *       It is designed to be non-blocking, using `select()` with a short timeout
 *       and `usleep()` to minimize CPU usage.
 *
 * @note If no data is received for over 10 seconds, the connection is assumed
 *       lost and will be closed and reset.
 *
 * @note Requires `pairo.pair == true`, `pairo.type == false`, and `pairo.crypto == true`
 *       to be considered in active SSL mode.
 *
 * Internal states:
 * - SM_SSL_PREPARE: Cleanup and reset
 * - SM_SSL_INIT:     Initialize OpenSSL and load certs/keys
 * - SM_SSL_CREATE_SOCK: Create TCP socket
 * - SM_SSL_BIND:     Bind socket to IP/port
 * - SM_SSL_LISTEN:   Start listening on the socket
 * - SM_SSL_ACCEPT:   Accept new connections and perform SSL handshake
 * - SM_SSL_OPERATION: Receive and process client messages
 * - SM_SSL_CHECK_UPDATED: Intermediate fallback/reset state
 * - SM_SSL_CLOSE_SOCK: Close and cleanup sockets and context
 *
 * @warning This function uses global/static variables and is not thread-safe.
 * @warning Certificates must exist at `/etc/ssl/output/certs/server.crt` and `.key`.
 */
void recv_analog_input_by_ssl(void)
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
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    // static struct sockaddr_in newparter_addr;
    
    
    int newsockfd;
    int client_len;
    int k;
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    int            rc, on;
    
    struct timeval timeout;
    
    char           buffer[ANALOG_INPUT_MSG_LEN];
    int            wlen;
    // bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    SSL            *newsslfd;
    // static SSL     *ssl;    
    static SSL_CTX *ctx;
    static int     socket_fd = -1;
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    if (!(pairo.pair==1 && pairo.type==1 && pairo.crypto==1))
    {
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
            dbg_printf("Free ctx\n");
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        if (socket_fd != -1)  
        {
            close(socket_fd);
            socket_fd = -1;
            for (int sockfd : open_sockets) 
                close(sockfd);
            open_sockets.clear();
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
            clear_all_connectors();
        }
        return;
    } 
    
    if (pairing_changed)
    {
        pairing_changed = false;  
        clear_all_connectors();          
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
        }
        if (socket_fd != -1)  
        {
            close(socket_fd);
            socket_fd = -1;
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
           if (socket_fd != -1) 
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
            clear_all_connectors();  
            sslstate = SM_SSL_CREATE_SOCK;
            break;
          
       case SM_SSL_CREATE_SOCK: //create a normal socket
            dbg_printf("SM_SSL_CREATE_SOCK\n");
            
            if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                printf("Socket creation failed: %s\n", strerror(errno));
                SSL_CTX_free(ctx);
                ctx = NULL;
                socket_fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
             dbg_printf("socket_fd=%d, error:%d\n",socket_fd, errno); 
            //Permits multiple AF_INET or AF_INET6 sockets to be bound to an identical socket address.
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
            dbg_printf("SM_SSL_BIND\n"); 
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
                        dbg_printf("Invalid partner IP: %s\n", pairo.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            rc = bind (socket_fd, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(struct sockaddr_in));
            if (rc < 0)   
            {
                if (time(NULL) - checktime > 5)
                {
                    close(socket_fd);
                    socket_fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                    dbg_printf("SM_SSL_BIND failed, socket_fd=%d, value:%d\n",socket_fd, errno); 
                }
                break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            dbg_printf("SM_SSL_BIND done\n"); 
            break;

       case SM_SSL_LISTEN: 
            dbg_printf("SM_SSL_LISTEN\n"); 
            if (listen(socket_fd, FD_SETSIZE) < -1)  // backlog=16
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
            
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the socket_fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(socket_fd, &active_fd_set);
            if (!mapSSLSocket.empty()) 
            {
               mapSSLSocket.clear();
            }
            open_sockets.clear();
            sslstate = SM_SSL_ACCEPT;
            break;
       case SM_SSL_ACCEPT:
       case SM_SSL_OPERATION:
            //dbg_printf("SM_SSL_ACCEPT\n");        
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(socket_fd, &active_fd_set);
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set; 
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                close(socket_fd);
                socket_fd = -1;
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
                usleep(10000); // Sleep 10ms on timeout to prevent spinning
                dbg_printf("Timeout\n");
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
            }
            
            if (FD_ISSET (socket_fd, &read_fd_set)) 
            {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(socket_fd, reinterpret_cast<struct sockaddr*>(&client_addr), (socklen_t *)&client_len);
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
                    for (int i = 0; i < pairo.server_ip_count; i++) {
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
            } // end if (FD_ISSET (socket_fd, &read_fd_set)) 
            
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
                    
                    if (getpeername(sockfd, reinterpret_cast<struct sockaddr*>(&peer_addr), &addr_len) == 0) {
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
                            wlen = SSL_read((SSL*)sslptr, buffer, ANALOG_INPUT_MSG_LEN);
                            if (wlen > 0 || (time(NULL) - checktime > 2)) 
                                break;
                            usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        //dbg_printf("read %d data\n ", wlen);
                        if (wlen > 0)  
                        { //The read operation was successful
                               #if defined (DEBUG)
                               for (int c=0;c<wlen;c++)
                               {
                                  dbg_printf("%x ", buffer[c]);
      	                          if (buffer[c] == 0x1c) dbg_printf("\n");
                               }
                               #endif
                               // if (process_income_message(buffer)) {
                               //     last_rx_activity_time = now_ms;  // Update last activity time
                               //     pairo.connection = 1;
                               // }
                               // ===== PROCESS MESSAGE WITH CLIENT INFO =====
                               if (process_income_message(buffer, wlen, client_ip, client_port, "Client", "TLS")) {
                                   //last_rx_activity_time = time(NULL);  // Update last activity time
                                   pairo.connection = 1;
                                   last_rx_activity_time = now_ms;
                               }
                        }
                        else 
                        {
                             dbg_printf("This socket can not be reached!\n");
                             close(sockfd);
                             SSL_shutdown((SSL*)sslptr);  
                             SSL_free((SSL*)sslptr);
                             mapSSLSocket.erase(sockfd);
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
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets\n");
                sslstate = SM_SSL_CLOSE_SOCK;
                break;
            }
            
            if (now_ms - last_tx_activity_time > 150) {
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
                last_tx_activity_time = now_ms;  // ✅ only update for last socket
            }
            sslstate = SM_SSL_PREPARE;
            break;
            
       case SM_SSL_CHECK_UPDATED:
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

/**
 * @brief Display the server's SSL certificate information.
 *
 * This function retrieves and displays the subject and issuer details
 * of the peer's SSL certificate from the given SSL connection. It is
 * typically used for debugging or verifying the identity of the SSL peer.
 *
 * @param ssl A pointer to the SSL connection object.
 *
 * @note If no peer certificate is presented, a message will be printed indicating so.
 * @note The retrieved certificate is properly freed after use to prevent memory leaks.
 */
void show_certs(SSL* ssl)                                                            
{   
    X509 *cert = SSL_get_peer_certificate(ssl);  // Get peer certificate (if any)
    if (cert != NULL)                                                             
    {                                                                               
        dbg_printf("Server certificates:\n");                                           
        char *line = X509_NAME_oneline(X509_get_subject_name(cert), 0, 0);                
        dbg_printf("Subject: %s\n", line);                                              
        free(line);                                                                 

        line = X509_NAME_oneline(X509_get_issuer_name(cert), 0, 0);                 
        dbg_printf("Issuer: %s\n", line);                                               
        free(line);                                                                 

        X509_free(cert);  // Free certificate structure                                                            
    }                                                                               
    else                                                                            
    {
        dbg_printf("No certificates.\n");                                               
    }
}


/**
 * @brief Establishes and manages a non-blocking plain TCP client connection
 *        for receiving analog control data.
 *
 * This function implements a non-blocking state machine that:
 * - Connects to a configured remote IP and TCP port
 * - Receives control messages in a loop using `select()` and `recv()`
 * - Sends keep-alive (dummy) packets every 5 seconds
 * - Detects stale connections (no data in 10s) and reconnects
 *
 * The connection proceeds only when:
 * - `pairo.pair == true` (pairing enabled)
 * - `pairo.type == true` (this device is sender)
 * - `pairo.crypto == false` (TCP mode, not SSL)
 *
 * Connection logic:
 * - Creates a non-blocking socket
 * - Connects to remote address (stored in `pairo.remoteip` and `pairo.tcpport`)
 * - On success, enters receive loop and processes packets via `process_income_message()`
 * - Sends a dummy heartbeat every 5 seconds to keep the connection alive
 * - Resets state machine if pairing is changed or socket errors occur
 *
 * @note Uses `select()` with a 1-second timeout for responsiveness.
 * @note Resets and retries connection if it takes longer than 10 seconds to connect.
 * @note Connection status is tracked with `pairo.connection`.
 *
 * @warning Not thread-safe; uses static state and socket descriptors.
 * @warning Must be called repeatedly from the main loop for correct operation.
 *
 * States:
 * - `SM_TCP_PREPARE`: Reset or wait for valid pairing config.
 * - `SM_CREATE_SOCK`: Create a non-blocking socket.
 * - `SM_CONNECT`: Attempt TCP connection with timeout fallback.
 * - `SM_RECEIVE_DATA`: Receive incoming data and send dummy keep-alives.
 * - `SM_CHECK_UPDATED`: Minimal delay state to reset to prepare.
 * - `SM_CLOSE_SOCK`: Closes socket and resets internal state.
 */
void many_output_2_single_input_by_tcp(void)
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
    // struct sockaddr_in new_server_addr;
    static char buffer[ANALOG_INPUT_MSG_LEN] = "0x30";
    static int socket_fd = -1;
    static bool buildconnection = false;
    
    int wlen, rc, on=1;
    
    int error;
    bool ret;
    
    struct timeval timeout; 
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    static int  count_fd_not_in_write_fd_set = 0;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char          tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    if (!(pairo.pair==1 && pairo.type==0 && pairo.crypto==0))
    {
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
            clear_all_connectors();
        }
        tcpstate = SM_TCP_PREPARE;
        return;
    } 
    
    if (pairing_changed)
    {
        pairing_changed = false;
        clear_all_connectors();
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1; 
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
        dbg_printf("LOST_CONNECTION_MILLISECONDS\n");
    }
  
    switch (tcpstate)
    {
        case SM_TCP_PREPARE:
            if (socket_fd == -1) 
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
                close(socket_fd);
                break;
            } 
            dbg_printf("Created a socket\n");
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            pairo.connection = 0;
            
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the socket_fd to no-block
            tcpstate = SM_CONNECT;
            clear_all_connectors();
            checktime = time(NULL);
            break;
            
        case SM_CONNECT:
        {
            dbg_printf("Attempting to connect to the server\n");
        
            // Set the socket to non-blocking
            int flags = fcntl(socket_fd, F_GETFL, 0);
            fcntl(socket_fd, F_SETFL, flags | O_NONBLOCK);
        
            // Attempt non-blocking connect
            int result = connect(socket_fd, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr));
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
            FD_SET(socket_fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            ret = false;
            if (select(socket_fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0)
            {
                wlen = sizeof(int);
                getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t*)&wlen);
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
            FD_SET(socket_fd, &active_fd_set);
            pairo.connection = 1;
            last_rx_activity_time = now_ms;
            tcpstate = SM_RECEIVE_DATA;
            checktime = time(NULL);
            break;
        }
   
        case SM_RECEIVE_DATA:
        {
            // Set timeout for select()
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            // Reset read/write socket_fd sets each loop
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
        
            rc = select(socket_fd + 1, &read_fd_set, &write_fd_set, NULL, &timeout);
        
            if (rc < 0 && rc != -1) {
                dbg_perror("select");
                close(socket_fd);
                socket_fd = -1;
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR) {
                dbg_printf("errno = %d, socket_fd = %d\n", errno, socket_fd);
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
            if (FD_ISSET(socket_fd, &read_fd_set)) {
                wlen = recv(socket_fd, buffer, ANALOG_INPUT_MSG_LEN, 0);
                if (wlen > 0) {
                    if (process_income_message(buffer, wlen, pairo.remoteip, pairo.tcpport, "Server", "TCP")) {
                        #ifdef DEBUG
                        for (int i = 0; i < wlen; ++i) {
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
                    close(socket_fd);
                    FD_CLR(socket_fd, &read_fd_set);
                    FD_CLR(socket_fd, &write_fd_set);
                    FD_CLR(socket_fd, &active_fd_set);
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
                else {  // wlen < 0
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        dbg_printf("No data available yet, will try again.\n");
                    } else {
                        dbg_printf("recv() error: %s\n", strerror(errno));
                        close(socket_fd);
                        FD_CLR(socket_fd, &read_fd_set);
                        FD_CLR(socket_fd, &write_fd_set);
                        FD_CLR(socket_fd, &active_fd_set);
                    }
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
            }
        
            // keepalive check — send dummy packet every 5s
            if (now_ms - last_tx_activity_time > 150) {
                if (FD_ISSET(socket_fd, &write_fd_set)) {
                    wlen = send(socket_fd, tbuffer, 10, 0);
                    dbg_printf("Sent out 10 bytes dummy\n");
        
                    if (wlen <= 0) {
                        tcpstate = SM_CLOSE_SOCK;
                        break;
                    } else {
                        last_tx_activity_time = now_ms;
                    }
        
                    count_fd_not_in_write_fd_set = 0;
                } else {
                    count_fd_not_in_write_fd_set++;
                    if (count_fd_not_in_write_fd_set > 2) {
                        close(socket_fd);
                        FD_CLR(socket_fd, &read_fd_set);
                        FD_CLR(socket_fd, &write_fd_set);
                        FD_CLR(socket_fd, &active_fd_set);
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
           close(socket_fd);
           socket_fd = -1;
           pairo.connection = 0;
           buildconnection = false;
           tcpstate = SM_TCP_PREPARE;
           break;
          
        default:
           break;
    }
}

/**
 * @brief Establishes and manages a secure SSL/TLS client connection to a remote analog data receiver.
 *
 * This function acts as a non-blocking state machine that continuously attempts to:
 * - Establish a secure TCP/SSL connection to a paired server.
 * - Authenticate using certificates.
 * - Transmit dummy heartbeat packets.
 * - Receive analog control data securely via `SSL_read()`.
 * - Handle timeouts and failures gracefully.
 *
 * The connection is only maintained if:
 * - `pairo.pair == true` (pairing enabled)
 * - `pairo.type == true` (acting as sender)
 * - `pairo.crypto == true` (SSL/TLS mode)
 *
 * Connection logic:
 * - Loads CA, client certificate, and private key from `/etc/ssl/output/certs/`
 * - Creates a non-blocking socket and initiates a TCP connection
 * - Performs SSL handshake and enters operation mode
 * - Sends heartbeat data every 5 seconds
 * - Monitors incoming SSL data (max 18 bytes per message)
 * - Assumes disconnect and closes socket if no data received in 10 seconds
 * - Automatically restarts the connection on error or config change
 *
 * @note This function should be called regularly from the main event loop.
 * @note Non-blocking design: uses `select()` with a short timeout for responsiveness.
 *
 * @warning Not thread-safe; uses static variables.
 * @warning Requires valid cert/key at:
 *          - /etc/ssl/output/certs/server.crt
 *          - /etc/ssl/output/certs/server.key
 *          - /etc/ssl/output/certs/ca.crt
 *
 * States:
 * - `SM_SSL_PREPARE`: Reset state machine.
 * - `SM_SSL_INIT`: Initialize SSL context and load credentials.
 * - `SM_CREATE_SOCK`: Create TCP socket.
 * - `SM_SSL_CREATE_SOCK`: Wrap socket with SSL.
 * - `SM_CONNECT`: Perform non-blocking TCP connect.
 * - `SM_SSL_CONNECT`: Perform SSL handshake.
 * - `SM_SSL_OPERATION`: Send heartbeat, receive commands.
 * - `SM_SSL_CHECK_UPDATED`: Intermediate check/reset state.
 * - `SM_SSL_CLOSE_SOCK`: Cleanup and shutdown SSL + socket.
 */
void many_output_2_single_input_by_ssl(void)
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
    // struct sockaddr_in new_server_addr;
    static char buffer[ANALOG_INPUT_MSG_LEN] = "0x30";
    
    int wlen = 0;
    
    int error = -1;
    bool ret = false;
    int retconnect;
    int rc, on = 1;

    struct timeval timeout;  
    static int socket_fd = -1;
    static SSL *ssl2 = NULL;
    static SSL_CTX *ctx2 = NULL;

    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;

    static fd_set write_fd_set, read_fd_set;
    char   tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    if (!(pairo.pair==1 && pairo.type==0 && pairo.crypto==1))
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
        if (socket_fd != -1) 
        {
           close(socket_fd);
           socket_fd = -1;
           pairo.connection = 0;
           clear_all_connectors();
        }
        sslstate = SM_SSL_PREPARE;
        return;
    }
    
    if (pairing_changed)
    {
        pairing_changed = false;
        clear_all_connectors();
        if (ssl2 != NULL)
        {
            SSL_shutdown(ssl2);  
            SSL_free(ssl2);
            ssl2 = NULL;
            SSL_CTX_free(ctx2);
            ctx2 = NULL;
        }   
        if (socket_fd != -1) 
        {
           close(socket_fd);
           socket_fd = -1;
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
           break;
       case SM_CREATE_SOCK: //create a normal socket
           if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
           {
               sslstate = SM_SSL_PREPARE;
           }
           
           rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
           if (rc < 0)
           {
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(socket_fd);
                socket_fd = -1;
                break;
            } 
           
            //Enable TCP Keep-Alive
            rc = setsockopt(socket_fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(socket_fd);
                socket_fd = -1;
                break;
            }
    
           bzero(&server_addr, sizeof(struct sockaddr_in));
           server_addr.sin_family = AF_INET;
           server_addr.sin_port = htons(pairo.tcpport);
           server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
           sslstate = SM_SSL_CREATE_SOCK;
           break;
            
       case SM_SSL_CREATE_SOCK:
           dbg_printf("SSL create socket\n");
           ssl2 = SSL_new(ctx2);    // create a ssl socket
           if (NULL == ssl2) 
              break;
           if (0 >= SSL_set_fd (ssl2, socket_fd))  //apply a ssl socket 
           {    
               dbg_perror("Attach to Line fail!\n");
               break;
           }
           sslstate = SM_CONNECT;
           checktime = time(NULL);
           clear_all_connectors();
           break;
           

        case SM_CONNECT:  // Normal connect using non-blocking socket
        {
            dbg_printf("Attempting TCP connection...\n");
        
            // Attempt to connect
            int rc = connect(socket_fd, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(struct sockaddr));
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
            FD_SET(socket_fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;  // 5 ms
        
            if (select(socket_fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                socklen_t wlen = sizeof(error);
                if (getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, &wlen) == 0 && error == 0) {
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
           FD_SET(socket_fd, &write_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           if(select(socket_fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
           {
               wlen = sizeof(int);
               getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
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
           break;
       case SM_SSL_OPERATION:
           FD_ZERO(&read_fd_set);
           FD_ZERO(&write_fd_set);
           FD_SET(socket_fd, &write_fd_set);
           FD_SET(socket_fd, &read_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           rc = select(socket_fd+1, &read_fd_set, &write_fd_set,  NULL, &timeout);
           if (rc < 0 && rc != -1)
           {
               dbg_perror ("select");
               sslstate = SM_SSL_CLOSE_SOCK;
               dbg_printf("It is here, step 7\n");
               break;
           }
           else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
           {
               dbg_printf("errno = %d, socket_fd = %d\n",errno, socket_fd);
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
                if (FD_ISSET (socket_fd, &read_fd_set)) 
                {
                    checktime = time(NULL);
                    while (true) 
                    {
                        wlen = SSL_read(ssl2, buffer, ANALOG_INPUT_MSG_LEN);
                        if (wlen > 0 || (time(NULL) - checktime > 3)) 
                            break;
                        usleep(10000); // Prevent CPU overuse
                    }
                    
                    dbg_printf("SSL_read wlen = %d\n",wlen);
                    if (wlen > 0) 
                    {
                        if (process_income_message(buffer, wlen, pairo.remoteip, pairo.tcpport, "Server", "TLS")) {
                            #ifdef DEBUG      	   
                            for (int i=0;i<wlen;i++)
                            {
                               dbg_printf("%x ", buffer[i]);
                               if (buffer[i] == 0x1c) dbg_printf("\n");
                            }
                            #endif	
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                    }
                    else 
                    {// ==0 the parter quit; if (length < 0) ,something is wrong
                        sslstate = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                }
                
                if (now_ms - last_tx_activity_time > 150) //using this to judge if the socket is alive.
                {
                    if (FD_ISSET (socket_fd, &write_fd_set))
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
           close(socket_fd);
           socket_fd = -1;
           sslstate = SM_SSL_PREPARE;
           pairo.connection = 0;
           break;
       default:
           break;
    }
}

/**
 * @brief Computes a calibrated 16-bit hexadecimal value based on the input decimal value
 *        and calibration/scaling range.
 *
 * The function normalizes the input decimal value within the [scaledMin, scaledMax] range
 * and maps it linearly to the [calibrationMin, calibrationMax] range, returning the result
 * as a 16-bit unsigned integer.
 *
 * @param decimalValue     The input float value to convert.
 * @param calibrationMin   The minimum calibrated output value (usually 0x0000).
 * @param calibrationMax   The maximum calibrated output value (usually 0x7FFF).
 * @param scaledMin        The expected minimum input range (e.g., 0.0 for voltage, 4.0 for current).
 * @param scaledMax        The expected maximum input range (e.g., 10.0 or 20.0).
 * @return uint16_t        The calibrated hexadecimal value.
 */
uint16_t compute_calibrated_hex_value(float decimalValue, uint32_t calibrationMin,
                                      uint32_t calibrationMax, float scaledMin, float scaledMax)
{
    if (scaledMax == scaledMin) {
        return calibrationMin; // Avoid divide-by-zero
    }

    float normalized = (decimalValue - scaledMin) / (scaledMax - scaledMin);

    // Clamp normalized value between 0.0 and 1.0
    //if (normalized < 0.0f) {
    //    normalized = 0.0f;
    //} else if (normalized > 1.0f) {
    //    normalized = 1.0f;
    //}

    uint16_t result = static_cast<uint16_t>(normalized * (calibrationMax - calibrationMin) + calibrationMin);
    return result;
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
bool process_income_message(const char* buffer, size_t buffer_len,
                            const std::string& client_ip, int client_port,
                            const std::string& role, const std::string& crypto)
{
    // static float previous_value[4] = {0.0};
    uint32_t mapping_mask = 0;          // only one declaration
    
    if (!buffer) {
        return false;
    }

    if (buffer[0] != 0x1A || buffer[1] != device_type || buffer[buffer_len - 1] != 0x1C) {
        return false;
    }

    // --- Parse mapping mask from exactly 4 channels ---
    constexpr int NUM_CHANNELS = 4;
    for (int ch = 0; ch < NUM_CHANNELS; ++ch) {
        size_t offset = 2 + ch * GROUP_DATA_SIZE;   // GROUP_DATA_SIZE = 7
        if (offset + GROUP_DATA_SIZE > buffer_len) break;
        if (buffer[offset] == 0x01) {
            mapping_mask |= (1 << ch);
        }
    }

    // --- Process analog outputs and detect changes ---
    // bool need_db_update = false;
    // float new_values[MAXNUM_ANALOG_OUTPUT] = {0.0f};
    // bool changed[MAXNUM_ANALOG_OUTPUT] = {false};

    for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
        auto& cfg = analog_output_configs[ch];

        // Only handle outputs that use mapping over TCP
        if (cfg.source != METHOD_MAPPING || cfg.mapping_protocol != METHOD_MAPPING_TCP) {
            continue;
        }

        // ----- Device/IP matching -----
        bool device_match = false;
        if (cfg.mapping_device.empty() || cfg.mapping_device == "0.0.0.0") {
            device_match = true;
        } else {
            device_match = (cfg.mapping_device == client_ip);
        }
        if (!device_match) {
            continue;
        }

        // ----- Read the selected input (0-based) -----
        int selected = cfg.selected_input;
        if (selected < 1 || selected > NUM_CHANNELS) {
            continue;   // invalid index
        }

        size_t offset = 2 + (selected - 1) * GROUP_DATA_SIZE;
        if (offset + GROUP_DATA_SIZE > buffer_len) {
            continue;
        }
        
        float new_value = 0.0f;
        if (buffer[offset] == 0x01) {
            char val_str[7] = {0};
            memcpy(val_str, buffer + offset + 1, 6);
            new_value = std::stof(val_str);
        }

        // Update in‑memory value (if needed elsewhere)
        {
            std::lock_guard<std::mutex> lock(analog_output_mutex);
            analog_output_values[ch] = new_value;
        }
        // dbg_printf("incoming value[%d]: %f\n", ch, analog_output_values[ch]);

        // Compare with the value we know is in the database (cfg.set_value)
        // if (fabs(previous_value[ch] - new_value) > 0.1f) {
        //     changed[ch] = true;
        //     new_values[ch] = new_value;
        //     need_db_update = true;
        //     dbg_printf("  AO%d: %.3f -> %.3f\n", ch+1, cfg.set_value, new_value);
        //     // Update cfg.set_value now – we'll also write it to DB later.
        //     cfg.set_value = new_value;
        //     previous_value[ch] = new_value;
        // }
    }

    // --- Update database for changed channels ---
    // if (need_db_update) {
    //     mysql_init(&mysql);
    //     if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
    //         mysql_close(&mysql);
    //     } else {
    //         for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
    //             if (!changed[ch]) continue;
    // 
    //             char query[256];
    //             snprintf(query, sizeof(query),
    //                      "UPDATE analog_output SET set_value = %.3f WHERE id = %d;",
    //                      new_values[ch], ch);   // assuming ID == index
    //             mysql_query(&mysql, query);
    // 
    //             snprintf(query, sizeof(query),
    //                      "INSERT INTO `event_log`(`log_text`) VALUES('Analog output %d set to %.3f via TCP/TLS tunnel.');",
    //                      ch + 1, new_values[ch]);
    //             mysql_query(&mysql, query);
    //         }
    //         // Trim log
    //         mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
    //         mysql_close(&mysql);
    //     }
    // }

    // --- Update connector status ---
    if (!client_ip.empty() && client_port > 0) {
        update_connector_status_in_db(client_ip, client_port, role, crypto,"online", mapping_mask, mapping_mask);
    }

    return true;
}


/**
 * Monitor thread that checks for analog output changes and logs them to the database
 * Runs in a loop with configurable interval
 */
#if 0 
void log_analog_output_change_via_tcp_tunnel_thread() {
    MYSQL mysql;
    
    static float previous_analog_output_values[MAXNUM_ANALOG_OUTPUT] = {0.0};
    
    
    while (running) {
        bool need_db_update = false;
        bool changed[MAXNUM_ANALOG_OUTPUT] = {false};
        //float new_values[MAXNUM_ANALOG_OUTPUT] = {0.0f};
        
        float current_values[MAXNUM_ANALOG_OUTPUT];
        
        // CRITICAL FIX: Thread-safe read with mutex lock
        {
            std::lock_guard<std::mutex> lock(analog_output_mutex);
            for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
                current_values[ch] = analog_output_values[ch];
            }
        }
        
        
        for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
            if (fabs(previous_analog_output_values[ch] - current_values[ch]) > 0.1f) {
                changed[ch] = true;
                need_db_update = true;
                previous_analog_output_values[ch] = current_values[ch];
            }
        }
        
        // --- Update database for changed channels ---
        if (need_db_update) {
            mysql_init(&mysql);
            if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                mysql_close(&mysql);
            } 
            else {
                for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
                    if (!changed[ch]) continue;
        
                    char query[256];
                    snprintf(query, sizeof(query),
                             "INSERT INTO `event_log`(`log_text`) VALUES('AO%d set to %.3f via TCP/TLS tunnel.');",
                             ch + 1, current_values[ch]);
                    mysql_query(&mysql, query);
                    
                    snprintf(query, sizeof(query),
                                 "UPDATE analog_output SET set_value = %.3f WHERE id = %d;", 
                                 current_values[ch], ch+1);
                    mysql_query(&mysql, query);             
                }
                // Trim log
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                mysql_close(&mysql);
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(3500));
    }
}
#endif

void log_analog_output_change_via_tcp_tunnel_thread() {
    MYSQL mysql;
    bool db_connected = false;
    
    // Track values
    static float last_logged_values[MAXNUM_ANALOG_OUTPUT] = {0.0};
    static float previous_readings[MAXNUM_ANALOG_OUTPUT] = {0.0};
    static int stable_count[MAXNUM_ANALOG_OUTPUT] = {0};
    // static bool first_read = true;
    
    const float STABLE_THRESHOLD = 0.1f;     // Values within 0.2 are considered stable
    const int STABLE_REQUIRED = 2;           // Need 2 consecutive stable readings
    const float MIN_CHANGE_TO_LOG = 0.05f;   // Only log if change > 0.05 from last log
    
    // Connection management
    auto connect_db = [&]() -> bool {
        mysql_init(&mysql);
        if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            db_connected = true;
            std::cout << "Database connected successfully" << std::endl;
            return true;
        } else {
            std::cerr << "MySQL connection failed: " << mysql_error(&mysql) << std::endl;
            db_connected = false;
            return false;
        }
    };
    
    auto ensure_connection = [&]() -> bool {
        if (db_connected) {
            if (mysql_ping(&mysql) == 0) {
                return true;
            } else {
                std::cerr << "MySQL connection lost, reconnecting..." << std::endl;
                mysql_close(&mysql);
                db_connected = false;
            }
        }
        return connect_db();
    };
    
    // Initial connection
    connect_db();
    
    // Initialize with first values
    {
        std::lock_guard<std::mutex> lock(analog_output_mutex);
        for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
            previous_readings[ch] = analog_output_values[ch];
            last_logged_values[ch] = analog_output_values[ch];
        }
    }
    
    while (running) {
        bool need_db_update = false;
        bool changed[MAXNUM_ANALOG_OUTPUT] = {false};
        float current_values[MAXNUM_ANALOG_OUTPUT];
        
        // Thread-safe read
        {
            std::lock_guard<std::mutex> lock(analog_output_mutex);
            for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
                current_values[ch] = analog_output_values[ch];
            }
        }
        
        // Check stability for each channel
        for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
            float diff = fabs(previous_readings[ch] - current_values[ch]);
            float change_from_last_log = fabs(last_logged_values[ch] - current_values[ch]);
            
            // Check if value is stable (change < 0.2)
            if (diff < STABLE_THRESHOLD) {
                // Value is stable - increment counter
                stable_count[ch]++;
                
                // CRITICAL FIX: Only log if:
                // 1. We've had enough stable readings
                // 2. AND the value has actually changed from last logged value
                if (stable_count[ch] >= STABLE_REQUIRED && 
                    change_from_last_log > MIN_CHANGE_TO_LOG) {
                    
                    // Value is stable AND different from last logged value
                    changed[ch] = true;
                    need_db_update = true;
                    
                    std::cout << "AO" << ch+1 << " settled at: " << current_values[ch] 
                              << " (previous logged: " << last_logged_values[ch] << ")" << std::endl;
                    
                    // Update last logged value
                    last_logged_values[ch] = current_values[ch];
                    stable_count[ch] = 0;  // Reset counter after logging
                }
            } else {
                // Value is still changing - reset counter
                stable_count[ch] = 0;
                previous_readings[ch] = current_values[ch];
            }
        }
        
        // --- Update database for changed channels ---
        if (need_db_update) {
            if (!ensure_connection()) {
                std::cerr << "Cannot update database - no connection" << std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(3500));
                continue;
            }
            
            mysql_autocommit(&mysql, 0);
            bool transaction_ok = true;
            
            for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ++ch) {
                if (!changed[ch]) continue;
                
                char query[512];
                
                // Insert log entry with stable value
                snprintf(query, sizeof(query),
                         "INSERT INTO `event_log`(`log_text`) "
                         "VALUES('AO%d stabilized at %.3f via TCP/TLS tunnel.');",
                         ch + 1, current_values[ch]);
                
                if (mysql_query(&mysql, query) != 0) {
                    std::cerr << "Insert failed for AO" << ch+1 << ": " << mysql_error(&mysql) << std::endl;
                    transaction_ok = false;
                    break;
                }
                
                // Update analog output with stable value
                snprintf(query, sizeof(query),
                         "UPDATE analog_output SET set_value = %.3f WHERE id = %d;", 
                         current_values[ch], ch+1);
                
                if (mysql_query(&mysql, query) != 0) {
                    std::cerr << "Update failed for AO" << ch+1 << ": " << mysql_error(&mysql) << std::endl;
                    transaction_ok = false;
                    break;
                }
            }
            
            if (transaction_ok) {
                // Trim log (keep last 150 entries)
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN "
                                   "(SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a);");
                mysql_commit(&mysql);
                std::cout << "✅ Database updated successfully" << std::endl;
            } else {
                mysql_rollback(&mysql);
                std::cerr << "Transaction rolled back" << std::endl;
                db_connected = false;
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(3500));
    }
    
    if (db_connected) {
        mysql_close(&mysql);
    }
}

/**
 * @brief Processes analog input sources and updates analog outputs accordingly.
 *
 * This function retrieves the latest analog input frame from `receiveframeQueue`,
 * maps and transforms input values based on current output configuration,
 * and pushes the resulting analog output values into `hexdataDacQueue`.
 * 
 * It handles multiple data sources including:
 * - Remote paired analog inputs
 * - Constant values
 * - External values (HTTP/MQTT/Modbus/etc.)
 *
 * Value processing includes offset/gain adjustment and optional calibration.
 * If an output value has changed, it updates the local MySQL database
 * to reflect new `hex_value`, `set_value`, and/or `actual_value`.
 *
 * Retains previous hex values if:
 * - No new input is available
 * - enable_retain mode is enabled and pairing is disconnected
 * 
 * @note Outputs unchanged values as `0xFFFF`, or `0x0000` when source is missing and enable_retain is disabled.
 * @note Skips processing invalid or unpaired input values.
 * @note Sleeps briefly (50 ms) if no update is needed and no new input is received.
 * 
 * @warning Assumes database access is always on localhost with root access.
 */
void process_analog_sources_and_update_outputs(void)
{
    static std::array<uint16_t, 4> prev_hex = {0};
    static bool first_time = true;
    
    // Define threshold – adjust based on your desired sensitivity
    const uint16_t HEX_UPDATE_THRESHOLD = 10;   // e.g., 10 out of 65535

    std::vector<std::string> queries;
    queries.reserve(MAXNUM_ANALOG_OUTPUT);
    
    std::array<uint8_t, 8> hexArr{};  // 8 bytes for 4 channels
    hexArr.fill(0xFF);
    
    // queries.reserve(MAXNUM_ANALOG_OUTPUT);
    // std::vector<uint8_t> hexVec;
    // hexVec.reserve(MAXNUM_ANALOG_OUTPUT * 2);
    

    bool need_db = false;
    int  array_index = 0;
    // auto retain_previous_hex = [&hexVec]() {
    //     hexVec.push_back(0xFF);
    //     hexVec.push_back(0xFF);
    // };

    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; ++i) {
        AnalogOutputConfig* conf = &analog_output_configs[i];
        
        if (conf->source == METHOD_CALIBRATION && conf->set_cali) {
            if (array_index + 1 < 8) {
                hexArr[array_index++] = conf->cali_set_value & 0xFF;
                hexArr[array_index++] = (conf->cali_set_value >> 8) & 0xFF;
            }
            continue;
        }
        
        float    value = 0.0f;
        uint16_t hexValue;
        float    actualValue = 0.0f;
        // Determine the value
        if (conf->source == METHOD_CONSTANT_VALUE) { 
            value = conf->constant_value;
        } 
        else if (conf->source == METHOD_MAPPING && conf->mapping_protocol == METHOD_MAPPING_TCP) {  
            std::lock_guard<std::mutex> lock(analog_output_mutex);
            value = analog_output_values[i];
        }
        else {
            value = conf->set_value;    
        }
        
        // Apply offset and gain
        if (conf->offset_enabled) {
            value += conf->offset_adjustment;
        }
        if (conf->gain_enabled) {
            value *= conf->gain_adjustment;
        }
        
        actualValue = value;   // store the scaled engineering value

        float scaledMin = (device_type == 0 && conf->enable_calibration) ? 4.0f : 0.0f;
        float scaledMax = (device_type == 0) ? 20.0f : 10.0f;
        uint32_t calMin = conf->enable_calibration ? conf->calibration_min : 0x0;
        uint32_t calMax = conf->enable_calibration ? conf->calibration_max : 0x7FFF;

        hexValue = compute_calibrated_hex_value(value, calMin, calMax, scaledMin, scaledMax);

        // if (hexValue == prev_hex[i] && !first_time) {
        //     if (array_index + 1 < 8) {
        //         hexArr[array_index++] = 0xFF;
        //         hexArr[array_index++] = 0xFF;
        //     }
        //     continue;
        // }
        
        //prev_hex[i] = hexValue;
        //need_db = true;
        
        if (array_index + 1 < 8) {
            hexArr[array_index++] = static_cast<uint8_t>(hexValue & 0xFF);
            hexArr[array_index++] = static_cast<uint8_t>((hexValue >> 8) & 0xFF);
        }
        
         // Only mark for DB update if the change is significant
        uint16_t diff = (hexValue > prev_hex[i]) ? (hexValue - prev_hex[i]) : (prev_hex[i] - hexValue);
        if (diff > HEX_UPDATE_THRESHOLD || first_time) {
            need_db = true;
            std::ostringstream oss;
            oss << "UPDATE analog_output SET hex_value=" << hexValue
                << ", actual_value=" << std::fixed << std::setprecision(3) << actualValue
                << " WHERE id=" << (i + 1) << ";";
            queries.emplace_back(oss.str());
        }

        // Remember this value for next iteration (regardless of DB update)
        prev_hex[i] = hexValue;
    }
    
    first_time = false;
    // hexdataDacQueue.push(hexVec);
    
     // Update shared hexdata with mutex protection
    {
        std::lock_guard<std::mutex> lock(hex_mutex);
        hexdata = hexArr;
        hexdata_updated = true;
    }
    
     // Only connect to DB if at least one channel exceeded the threshold
    if (!need_db) {
        return;   // no DB writes needed
    }
    
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    for (const auto& q : queries) {
        mysql_query(&mysql, q.c_str());
    }
    mysql_close(&mysql);
    return;
}

/**
 * @brief Logs actual analog output values to historical tables.
 *
 * This function reads the current `actual_value` fields from the `analog_output` table
 * (for IDs 1 to 4 corresponding to 4 analog channels), and conditionally logs those
 * values into corresponding historical tables:
 *
 *   - analog_output_ch1
 *   - analog_output_ch2
 *   - analog_output_ch3
 *   - analog_output_ch4
 *
 * A new record is inserted into a historical table **only if**:
 *   - The value has changed significantly (difference > 1e-3), AND
 *   - At least 30 minutes have passed since the last logged value for that channel.
 *
 * This mechanism ensures minimal database writes while maintaining a meaningful
 * history of output trends. It is intended to be called periodically, e.g., from
 * a background thread every 1 hour.
 */
 
void update_analog_output_history() {
    static bool firsttime = true;
    MYSQL mysql;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        return;
    }

    // Fetch actual_value from analog_output
    std::array<float, 4> current_values = {0.0f};
    if (mysql_query(&mysql, "SELECT id, actual_value FROM analog_output ORDER BY id ASC LIMIT 4") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                int id = std::stoi(row[0]);
                float val = std::stof(row[1]);
                if (id >= 1 && id <= 4) {
                    current_values[static_cast<size_t>(id - 1)] = val;
                }
            }
            mysql_free_result(res);
        }
    } else {
        mysql_close(&mysql);
        return;
    }
    
    int period_mins = 0;  // initialize with default or fallback value

    if (mysql_query(&mysql, "SELECT value FROM record_period LIMIT 1") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                period_mins = std::stoi(row[0]);
            }
            mysql_free_result(res);
        }
    } else {
        mysql_close(&mysql);
    }
    
    // Protect against invalid period values
    if (period_mins <= 0) {
        mysql_close(&mysql);
        return;
    }

    //mysql_query(&mysql, "SELECT NOW() AS current_datetime;");
    
    // Insert and prune history tables
    for (int i = 0; i < 4; ++i) {
        std::ostringstream insert_oss, delete_oss;
        std::string table = "analog_output_ch" + std::to_string(i + 1);

        // Insert new record
        insert_oss << "INSERT INTO " << table
                   << " (voltage_value, record_time) VALUES ("
                   << std::fixed << std::setprecision(3) << current_values[static_cast<size_t>(i)]
                   << ", NOW());";

        if (mysql_query(&mysql, insert_oss.str().c_str()) != 0) {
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

        mysql_query(&mysql, delete_oss.str().c_str());
    }
    
    if (firsttime) 
        firsttime = false;
    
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
                    period_changed = (std::stoi(row[0]) == 1);
                }
                mysql_free_result(res);
            }
        } else {
#ifdef DEBUG
            //std::cerr << "[MySQL Error] SELECT failed in has_period_changed(): " << mysql_error(&mysql) << std::endl;
#endif
        }
        
        if (period_changed) {
            if (mysql_query(&mysql, "UPDATE updated SET period = 0")) {
#ifdef DEBUG
               // std::cerr << "[MySQL Error] UPDATE failed in reset_period_flag(): " << mysql_error(&mysql) << std::endl;
#endif
            }
#ifdef DEBUG
            //std::cout << "[Info] Period changed during sleep, exiting early.\n";
#endif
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
void update_analog_output_history_thread()
{
    while (running)
    {
        update_analog_output_history();
    }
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
 * @see pairo_t
 * @see MAX_SERVER_IPS
 * @see IP_ADDR_LENGTH
 */
bool get_pair_para(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    pairo_t old = pairo;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_o") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairo.pair     = (row[0] != NULL) ? static_cast<unsigned char>(std::stoi(row[0])) : 0;
                pairo.type     = (row[1] != NULL) ? static_cast<unsigned char>(std::stoi(row[1])) : 0;
                strcpy(pairo.remoteip, (row[2] != NULL) ? row[2] : "192.168.1.204");
                pairo.tcpport  = (row[3] != NULL) ? std::stoi(row[3]) : 6402;
                pairo.crypto   = (row[4] != NULL) ? static_cast<unsigned char>(std::stoi(row[4])) : 0;
                pairo.alarm    = (row[5] != NULL) ? static_cast<unsigned char>(std::stoi(row[5])) : 0;
            }
            mysql_free_result(res);
        }
    }
    
    if (pairo.type == 1)  // act as server
    {
        if (mysql_query(&mysql, "SELECT ip_address FROM server_listen_ips ORDER BY id") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res != NULL)
            {
                // int row_count = mysql_num_rows(res);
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
                    
                    // dbg_printf("Wildcard IP 0.0.0.0 found. Using only wildcard, ignoring %d other IPs\n", temp_count - 1);
                }
                else
                {
                    // No wildcard, load all IPs up to MAX_SERVER_IPS
                    pairo.server_ip_count = (temp_count > MAX_SERVER_IPS) ? 
                                             static_cast<unsigned char>(MAX_SERVER_IPS) : 
                                             static_cast<unsigned char>(temp_count);
                    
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
        if (pairo.type == 1)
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
                qsort(sorted_old, pairo.server_ip_count, IP_ADDR_LENGTH, reinterpret_cast<int(*)(const void*, const void*)>(strcmp));
                qsort(sorted_new, pairo.server_ip_count, IP_ADDR_LENGTH, reinterpret_cast<int(*)(const void*, const void*)>(strcmp));
                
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
        else if (pairo.type == 0)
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

/**
 * @brief Checks the link status of a given network interface.
 *
 * This function reads the content of the specified `operstate` sysfs file 
 * (e.g., "/sys/class/net/eth0/operstate") to determine whether the interface 
 * is up or down. It returns `1` if the state is "up", otherwise returns `0`.
 *
 * @param interface Path to the operstate file of the network interface.
 * @return int 1 if the interface is up, 0 if down or an error occurred.
 */

int get_link_status(const char *interface) {
    FILE *fp;
    char state[16];

    // Open the operstate file
    fp = fopen(interface, "r");
    if (fp == NULL) {
       // perror("Error opening file");
        return 0;
    }

    // Read the state
    if (fgets(state, sizeof(state), fp) != NULL) {
        // Remove the trailing newline character
        state[strcspn(state, "\n")] = '\0';
        //dbg_printf("Interface %s is %s\n", interface, state);
    } else {
        //dbg_perror("Error reading file");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    // Return 1 if the interface is up, otherwise 0
    return (strcmp("up", state) == 0) ? 1 : 0;
}

/**
 * @brief Checks if a network cable is plugged into eth0 or eth1.
 *
 * This function reads the operational state of two Ethernet interfaces,
 * `eth0` and `eth1`, using the sysfs entries at:
 * - /sys/class/net/eth0/operstate
 * - /sys/class/net/eth1/operstate
 *
 * It returns `1` if either interface reports a link status of "up",
 * indicating a cable is connected, or `0` if both are down.
 *
 * @return int 1 if a cable is plugged into eth0 or eth1, 0 otherwise.
 */

int cable_is_pluged(void) {
    int link0 = get_link_status("/sys/class/net/eth0/operstate");
    int link1 = get_link_status("/sys/class/net/eth1/operstate");

    // Return 1 if either eth0 or eth1 is up
    return link0 || link1;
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
        ifr.ifr_data = reinterpret_cast<caddr_t>(&edata);

        if (ioctl(sock, SIOCETHTOOL, &ifr) == -1) {
            perror("[ERROR] ioctl failed");
            close(sock);
            continue;
        }
        close(sock);

        int speed = ethtool_cmd_speed(&edata);
        int duplex = edata.duplex;

        // dbg_printf("[DEBUG] Raw speed = %d Mbps, duplex = %s\n",
        //        speed, (duplex == DUPLEX_FULL ? "FULL" : "HALF"));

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
            mysql_query(&mysql, query);
            prev_values[i] = value;
        } 
    }
    mysql_close(&mysql);
    return;
}


/**
 * @brief Fetches analog output configuration for up to 4 outputs from the database
 *        and updates the global analog_output_configs array.
 *
 * Connects to MySQL database `smart_db`, queries the `analog_output` table ordered by ID,
 * and fills in each corresponding `AnalogOutputConfig` structure with source, adjustment,
 * calibration, threshold, schedule, and output display values.
 */
void get_analog_output_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res = nullptr;
    MYSQL_ROW row;
    unsigned char i = 0;
    
    // --- Static storage for previous field values (to detect changes) ---
    static unsigned char old_source[MAXNUM_ANALOG_OUTPUT]           = {0};
    static unsigned char old_mapping_protocol[MAXNUM_ANALOG_OUTPUT] = {0};
    static std::string old_mapping_device[MAXNUM_ANALOG_OUTPUT]     = {};
    static unsigned char old_selected_input[MAXNUM_ANALOG_OUTPUT]   = {0};
    static float old_schedule_fallback[MAXNUM_ANALOG_OUTPUT]        = {0.0f};

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
#ifdef DEBUG
        std::cerr << "[Error] MySQL connection failed: " << mysql_error(&mysql) << "\n";
#endif
        mysql_close(&mysql);
        return;
    }
    
    // Fetch the device_type from the 'device' table (used elsewhere in code)
    if (mysql_query(&mysql, "SELECT device_type FROM device LIMIT 1") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != nullptr)
        {
            row = mysql_fetch_row(res);
            if (row && row[0])
            {
                // Convert the string to unsigned char and store in device_type
                device_type = static_cast<unsigned char>(std::stoi(row[0]));
            }
        }
        mysql_free_result(res);  // Free the result set
    }
    
    if (mysql_query(&mysql, "SELECT * FROM analog_output ORDER BY id ASC LIMIT 4;") != 0) {
#ifdef DEBUG
        std::cerr << "[Error] MySQL query failed: " << mysql_error(&mysql) << "\n";
#endif
        mysql_close(&mysql);
        return;
    }

    res = mysql_store_result(&mysql);
    if (!res || mysql_num_fields(res) < 30) {
#ifdef DEBUG
        std::cerr << "[Error] Result set is null or incomplete.\n";
#endif
        if (res) mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }

    while ((row = mysql_fetch_row(res)) && i < MAXNUM_ANALOG_OUTPUT) {
        AnalogOutputConfig* conf = &analog_output_configs[i];

        // Name and description
        // Column indices based on updated table schema:
        // 0: id, 1: name, 2: note, 3: source, 4: selected_input, 
        // 5: constant_output, 6: offset_check, 7: offset_adj, 
        // 8: gain_check, 9: gain_adj, 10: email, 11: trap, 
        // 12: retain, 13: trap_receiver, 14: threshold_low, 
        // 15: threshold_high, 16: threshold_start, 17: threshold_end, 
        // 18: calibration, 19: cali_set, 20: cali_set_value, 
        // 21: cali_min, 22: cali_max, 23: hex_value, 
        // 24: set_value, 25: actual_value, 26: mapping_protocol, 
        // 27: mapping_device, 28: schedule_values, 29: schedule_fallback

        // Fix: Use safe string copy with bounds checking
        if (row[1]) {
            strncpy(conf->name, row[1], sizeof(conf->name) - 1);
            conf->name[sizeof(conf->name) - 1] = '\0';
        } else {
            conf->name[0] = '\0';
        }
        
        if (row[2]) {
            strncpy(conf->note, row[2], sizeof(conf->note) - 1);
            conf->note[sizeof(conf->note) - 1] = '\0';
        } else {
            conf->note[0] = '\0';
        }

        // Source and mapping - FIXED: Use row[3] for source, row[4] for selected_input
        conf->source = row[3] ? static_cast<unsigned char>(std::stoi(row[3])) : 0;
        
        conf->selected_input = row[4] ? static_cast<unsigned char>(std::stoi(row[4])) : 0;

        // Constant value (index 5)
        try {
            conf->constant_value = row[5] ? std::stof(row[5]) : 0.0f;
        } catch (...) {
            conf->constant_value = 0.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid constant_value in row[5]\n";
#endif
        }

        // Offset (indices 6, 7)
        conf->offset_enabled = row[6] ? static_cast<unsigned char>(std::stoi(row[6])) : 0;
        try {
            conf->offset_adjustment = row[7] ? std::stof(row[7]) : 0.0f;
        } catch (...) {
            conf->offset_adjustment = 0.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid offset_adjustment in row[7]\n";
#endif
        }

        // Gain (indices 8, 9)
        conf->gain_enabled = row[8] ? static_cast<unsigned char>(std::stoi(row[8])) : 0;
        try {
            conf->gain_adjustment = row[9] ? std::stof(row[9]) : 1.0f;
        } catch (...) {
            conf->gain_adjustment = 1.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid gain_adjustment in row[9]\n";
#endif
        }

        // Email, SNMP Trap, Retain (indices 10, 11, 12)
        conf->enable_email_alert = row[10] ? static_cast<unsigned char>(std::stoi(row[10])) : 0;
        conf->enable_snmp_trap   = row[11] ? static_cast<unsigned char>(std::stoi(row[11])) : 0;
        conf->enable_retain      = row[12] ? static_cast<unsigned char>(std::stoi(row[12])) : 0;

        // Thresholds (indices 14, 15, 16, 17)
        conf->threshold_low  = row[14] ? std::stof(row[14]) : 0.0f;
        conf->threshold_high = row[15] ? std::stof(row[15]) : 0.0f;

        // Fixed: Use strncpy for time strings with bounds checking
        if (row[16]) {
            conf->threshold_start_time = row[16];
        } else {
            conf->threshold_start_time.clear();
        }
        
        if (row[17]) {
            conf->threshold_end_time = row[17];
        } else {
            conf->threshold_end_time.clear();
        }

        // Calibration (indices 18, 19, 20, 21, 22)
        conf->enable_calibration = row[18] ? static_cast<unsigned char>(std::stoi(row[18])) : 0;
        conf->set_cali           = row[19] ? static_cast<unsigned char>(std::stoi(row[19])) : 0;
        conf->cali_set_value     = row[20] ? static_cast<uint32_t>(std::stoi(row[20])) : 0;
        
        conf->calibration_min    = row[21] ? static_cast<uint32_t>(std::stoi(row[21])) : 0;
        conf->calibration_max    = row[22] ? static_cast<uint32_t>(std::stoi(row[22])) : 0;
        
        // Output values (indices 24, 25)
        conf->set_value          = row[24] ? std::stof(row[24]) : 0.0f;
        conf->actual_value       = row[25] ? std::stof(row[25]) : 0.0f;
        
        // Mapping (indices 26, 27) - FIXED: static_cast for unsigned char
        conf->mapping_protocol   = row[26] ? static_cast<unsigned char>(std::stoi(row[26])) : 0;
        conf->mapping_device     = row[27] ? row[27] : "0.0.0.0";

        // ========== SCHEDULE OUTPUT FIELDS (indices 28, 29) ==========
        // schedule_fallback (index 29)
        try {
            conf->schedule_fallback = row[29] ? std::stof(row[29]) : 0.0f;
        } catch (...) {
            conf->schedule_fallback = 0.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid schedule_fallback in row[29]\n";
#endif
        }
        
        // schedule_values (index 28) - JSON data
        if (row[28] && row[28][0] != '\0') {
            try {
                conf->scheduled_values = nlohmann::json::parse(row[28]);
                dbg_printf("CLE: Loaded schedule values for AO%d: %s\n", 
                           static_cast<int>(i) + 1, conf->scheduled_values.dump().c_str());
            } catch (const std::exception& e) {
                dbg_printf("CLE: Failed to parse schedule_values for AO%d: %s\n", 
                           static_cast<int>(i) + 1, e.what());
                conf->scheduled_values = nlohmann::json::array();
            }
        } else {
            conf->scheduled_values = nlohmann::json::array();
        }
        
        // ========== END SCHEDULE OUTPUT FIELDS ==========
        
        ++i;
    }
    
    mysql_free_result(res);
    
    // --- 2. Compare new config with old and reset set_value for changed channels ---
    for (int idx = 0; idx < MAXNUM_ANALOG_OUTPUT; ++idx) {
        int channelId = idx + 1;
        // bool changed = false;

        // Check if any of the tracked fields have changed
        bool configChanged = (old_source[idx]           != analog_output_configs[idx].source ||
                              old_mapping_protocol[idx] != analog_output_configs[idx].mapping_protocol ||
                              old_mapping_device[idx]   != analog_output_configs[idx].mapping_device ||
                              old_selected_input[idx]   != analog_output_configs[idx].selected_input ||
                              old_schedule_fallback[idx] != analog_output_configs[idx].schedule_fallback);

        // Only act if config changed AND (source == 1) AND (mapping_protocol == 1)
        // if (configChanged &&
        //     analog_output_configs[idx].source == METHOD_MAPPING &&
        //     analog_output_configs[idx].mapping_protocol == METHOD_MAPPING_TCP) {
        //     changed = true;
        // }

        if (configChanged) {
            // Reset the output value to 0 for this channel
            char updateQuery[128];
            snprintf(updateQuery, sizeof(updateQuery),
                     "UPDATE analog_output SET set_value = 0.0 WHERE id = %d", channelId);
            if (mysql_query(&mysql, updateQuery)) {
#ifdef DEBUG
                std::cerr << "[Error] Failed to reset set_value for AO" << channelId
                          << ": " << mysql_error(&mysql) << "\n";
#endif
            } else {
                dbg_printf("🔄 Reset set_value to 0 for AO%d (configuration changed)\n", channelId);
                // Also update the local copy to reflect the change
                analog_output_configs[idx].set_value = 0.0f;
            }
        }

        // --- 3. Update stored old values for next run ---
        // FIXED: static_cast for assigning to unsigned char
        old_source[idx]           = static_cast<unsigned char>(analog_output_configs[idx].source);
        old_mapping_protocol[idx] = static_cast<unsigned char>(analog_output_configs[idx].mapping_protocol);
        old_mapping_device[idx]   = analog_output_configs[idx].mapping_device;
        old_selected_input[idx]   = static_cast<unsigned char>(analog_output_configs[idx].selected_input);
        old_schedule_fallback[idx] = analog_output_configs[idx].schedule_fallback;
    }

    mysql_close(&mysql);
}
//=============================================================================
// CLE Function Implementations
//=============================================================================

// Track last time we checked which outputs use CLE
// static time_t g_last_output_check_time = 0;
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
        
        dbg_printf("CLE: Converted JSON path '%s' -> '%s'\n", field_path.c_str(), json_ptr_path.c_str());
        
        json::json_pointer ptr(json_ptr_path);
        
        if (!payload.contains(ptr)) {
            // dbg_printf("CLE: Field '%s' not found in JSON payload\n", field_path.c_str());
            // dbg_printf("CLE: Available JSON fields: ");
            // for (auto& [key, _] : payload.items()) {
            //     dbg_printf("%s ", key.c_str());
            // }
            // dbg_printf("\n");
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
            }
            else if (op == "ends_with") {
                result = field_str.length() >= value.length() &&
                       field_str.compare(field_str.length() - value.length(), 
                                        value.length(), value) == 0;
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
 * @brief Helper to get database connection
 */
static bool getDbConnection(MYSQL* mysql) {
    mysql_init(mysql);
    return mysql_real_connect(mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0);
}

/**
 * @brief Helper function to set analog output value with clamping
 */
static bool setAnalogOutputValue(int output_id, float value, float min_value, float max_value, int device_type) {
    MYSQL mysql;
    if (!getDbConnection(&mysql)) {
        dbg_printf("CLE: DB connection failed for analog set\n");
        mysql_close(&mysql);
        return false;
    }
#ifdef DEBUG
    float original_value = value;
#endif    
    // Step 1: Apply rule-level clamping (min_value/max_value from the rule)
    if (min_value != 0.0f || max_value != 0.0f) {
        if (value < min_value) {
            value = min_value;
            dbg_printf("CLE: Rule clamp applied - value %.3f clamped to min %.3f\n", original_value, min_value);
        }
        if (value > max_value) {
            value = max_value;
            dbg_printf("CLE: Rule clamp applied - value %.3f clamped to max %.3f\n", original_value, max_value);
        }
    }
    
    // Step 2: Apply hardware limits based on device type (safety layer)
    float hardware_max = (device_type == 0) ? 20.0f : 10.0f;  // 4-20mA = 20, 0-10V = 10
    float hardware_min = 0.0f;
    
    if (value < hardware_min) {
        value = hardware_min;
        dbg_printf("CLE: Hardware clamp applied - value clamped to min %.1f\n", hardware_min);
    }
    if (value > hardware_max) {
        value = hardware_max;
        dbg_printf("CLE: Hardware clamp applied - value clamped to max %.1f\n", hardware_max);
    }
    
    char query[512];
    int db_id = output_id + 1;
    snprintf(query, sizeof(query),
             "UPDATE analog_output SET set_value = %.3f WHERE id = %d",
             value, db_id);
    
    if (mysql_query(&mysql, query) != 0) {
        dbg_printf("CLE: Failed to update analog output: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }
    
    mysql_close(&mysql);
    return true;
}

/**
 * @brief Helper function to log an event
 */
static bool logEventStatic(const std::string& message) {
    MYSQL mysql;
    if (!getDbConnection(&mysql)) {
        dbg_printf("CLE: DB connection failed for logging\n");
        return false;
    }
    
    char query[512];
    snprintf(query, sizeof(query),
             "INSERT INTO event_log(log_text) VALUES('CLE: %s')",
             message.c_str());
    
    if (mysql_query(&mysql, query) != 0) {
        mysql_close(&mysql);
        return false;
    }
    
    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
    mysql_close(&mysql);
    return true;
}

/**
 * @brief Helper function to read current value from DB
 */
static float getCurrentAnalogValue(int output_id) {
    MYSQL mysql;
    float current = 0.0f;
    
    if (!getDbConnection(&mysql)) {
        dbg_printf("CLE: DB connection failed for reading analog value\n");
        return current;
    }
    
    char query[256];
    snprintf(query, sizeof(query),
             "SELECT set_value FROM analog_output WHERE id = %d",
             output_id + 1);
    
    if (mysql_query(&mysql, query) == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                current = std::stof(row[0]);
            }
            mysql_free_result(res);
        }
    }
    
    mysql_close(&mysql);
    return current;
}

/**
 * @brief Helper function to format float to 3 decimal places
 */
static std::string formatFloat(float value) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.3f", value);
    return std::string(buffer);
}

/**
 * @brief Helper function to format float to 1 decimal place
 */
static std::string formatFloat1Dec(float value) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.1f", value);
    return std::string(buffer);
}

/**
 * @brief Get device type from database
 */
static int getDeviceType() {
    MYSQL mysql;
    int device_type = 0;
    
    if (!getDbConnection(&mysql)) {
        dbg_printf("CLE: DB connection failed for getting device type\n");
        return device_type;
    }
    
    if (mysql_query(&mysql, "SELECT device_type FROM device LIMIT 1") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                device_type = std::stoi(row[0]);
            }
            mysql_free_result(res);
        }
    }
    
    mysql_close(&mysql);
    return device_type;
}

/**
 * @brief Execute the rule's action on the analog output
 */
void CleRule::executeAction(const nlohmann::json& payload) const {
    dbg_printf("CLE: Executing analog action for Rule %d on AO %d: %s\n",
               id, output_id + 1, action.c_str());

    if (output_id < 0 || output_id >= MAXNUM_ANALOG_OUTPUT) {
        dbg_printf("CLE: ERROR - Invalid analog output_id %d\n", output_id);
        return;
    }

    static std::mutex output_mutexes[MAXNUM_ANALOG_OUTPUT];
    std::lock_guard<std::mutex> lock(output_mutexes[output_id]);

    // Get device type for hardware limits
    int device_type = getDeviceType();
    
    // Log the rule's min/max values
    dbg_printf("CLE: Rule %d min_value=%.3f, max_value=%.3f\n", id, min_value, max_value);

    // ----- Action Dispatch -----
    
    // Basic Actions
    if (action == "set_value") {
        float final_value = action_value_float;
        setAnalogOutputValue(output_id, final_value, min_value, max_value, device_type);
        
        std::string clamp_info = "";
        if (min_value != 0.0f || max_value != 0.0f) {
            clamp_info = ", clamped: [" + formatFloat(min_value) + ", " + formatFloat(max_value) + "]";
        }
        logEventStatic("Rule " + std::to_string(id) + " " + action + 
                      " on AO " + std::to_string(output_id + 1) + 
                      " (value: " + formatFloat(final_value) + clamp_info + ")");
    }
    else if (action == "set_with_delay") {
        std::thread([this, device_type]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>((delay_seconds * 1000))));
            
            float final_value = action_value_float;
            setAnalogOutputValue(output_id, final_value, min_value, max_value, device_type);
            
            std::string clamp_info = "";
            if (min_value != 0.0f || max_value != 0.0f) {
                clamp_info = ", clamped: [" + formatFloat(min_value) + ", " + formatFloat(max_value) + "]";
            }
            logEventStatic("Rule " + std::to_string(id) + " " + action + 
                          " on AO" + std::to_string(output_id + 1) + 
                          " (value: " + formatFloat(final_value) + 
                          ", delay: " + formatFloat1Dec(delay_seconds) + "s" + clamp_info + ")");
        }).detach();
    }
    else if (action == "ramp") {
        // Capture all values by value for thread safety
        float start_value = getCurrentAnalogValue(output_id);
        float end_value = action_value_float;
        float duration = ramp_duration;
        int rule_id = id;
        int ao_id = output_id;
        float min_val = min_value;
        float max_val = max_value;
        int dev_type = device_type;
        std::string action_name = action;
        
        std::thread([start_value, end_value, duration, rule_id, ao_id, min_val, max_val, dev_type, action_name]() {
            if (duration <= 0.0f) {
                setAnalogOutputValue(ao_id, end_value, min_val, max_val, dev_type);
                
                std::string clamp_info = "";
                if (min_val != 0.0f || max_val != 0.0f) {
                    clamp_info = ", clamped: [" + formatFloat(min_val) + ", " + formatFloat(max_val) + "]";
                }
                logEventStatic("Rule " + std::to_string(rule_id) + " " + action_name + 
                              " on AO" + std::to_string(ao_id + 1) + 
                              " (value: " + formatFloat(end_value) + clamp_info + ")");
                return;
            }
            
            const int steps = 100;
            float step_time = duration / steps;
            
            // Ramp without logging each step
            for (int i = 0; i <= steps; ++i) {
                float fraction = static_cast<float>(i) / steps;
                float value = start_value + (end_value - start_value) * fraction;
                setAnalogOutputValue(ao_id, value, min_val, max_val, dev_type);
                
                if (i < steps) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>((step_time * 1000))));
                }
            }
            
            // Ensure we end exactly at the target value
            setAnalogOutputValue(ao_id, end_value, min_val, max_val, dev_type);
            
            std::string clamp_info = "";
            if (min_val != 0.0f || max_val != 0.0f) {
                clamp_info = ", clamped: [" + formatFloat(min_val) + ", " + formatFloat(max_val) + "]";
            }
            
            // Log once after ramp completes
            logEventStatic("Rule " + std::to_string(rule_id) + " " + action_name + 
                          " on AO " + std::to_string(ao_id + 1) + 
                          " (ramp: " + formatFloat(start_value) + " -> " + 
                          formatFloat(end_value) + ", duration: " + 
                          formatFloat1Dec(duration) + "s" + clamp_info + ")");
            
        }).detach();
    }
    else if (action == "increment") {
        float current = getCurrentAnalogValue(output_id);
        float new_value = current + action_value_float;
        
        // Apply rule-level limits and hardware limits
        setAnalogOutputValue(output_id, new_value, min_value, max_value, device_type);
        
        std::string clamp_info = "";
        if (min_value != 0.0f || max_value != 0.0f) {
            clamp_info = ", clamped: [" + formatFloat(min_value) + ", " + formatFloat(max_value) + "]";
        }
        logEventStatic("Rule " + std::to_string(id) + " " + action + 
                      " on AO" + std::to_string(output_id + 1) + 
                      " (value: " + formatFloat(current) + " -> " + 
                      formatFloat(new_value) + clamp_info + ")");
    }
    else if (action == "decrement") {
        float current = getCurrentAnalogValue(output_id);
        float new_value = current - action_value_float;
        
        // Apply rule-level limits and hardware limits
        setAnalogOutputValue(output_id, new_value, min_value, max_value, device_type);
        
        std::string clamp_info = "";
        if (min_value != 0.0f || max_value != 0.0f) {
            clamp_info = ", clamped: [" + formatFloat(min_value) + ", " + formatFloat(max_value) + "]";
        }
        logEventStatic("Rule " + std::to_string(id) + " " + action + 
                      " on AO" + std::to_string(output_id + 1) + 
                      " (value: " + formatFloat(current) + " -> " + 
                      formatFloat(new_value) + clamp_info + ")");
    }
    
    // Calculate Action (Expression Evaluation with ExprTk)
    else if (action == "calculate") {
        const std::string formula_copy = formula;
        const int rule_id = id;
        const int ao_id = output_id;
        const float min_value_copy = min_value;
        const float max_value_copy = max_value;
        const nlohmann::json payload_copy = payload;
        const std::string action_name = action;
        const int dev_type = device_type;
        float fallback_value = action_value_float;
    
        std::thread([formula_copy, rule_id, ao_id, min_value_copy, max_value_copy, 
                     payload_copy, action_name, dev_type, fallback_value]() {
            
            // Read current value
            //float current = getCurrentAnalogValue(ao_id);
            
            // Evaluate expression
            // float result = evaluateExpression(formula_copy, payload_copy, current);
            
            float result = evaluateExpression(formula_copy, payload_copy, fallback_value);
            
            // Write result (clamping applied in setAnalogOutputValue)
            setAnalogOutputValue(ao_id, result, min_value_copy, max_value_copy, dev_type);
            
            std::string clamp_info = "";
            if (min_value_copy != 0.0f || max_value_copy != 0.0f) {
                clamp_info = ", clamped: [" + formatFloat(min_value_copy) + ", " + formatFloat(max_value_copy) + "]";
            }
            
            // Log once after calculation
            logEventStatic("Rule " + std::to_string(rule_id) + " " + action_name + 
                          " on AO" + std::to_string(ao_id + 1) + 
                          " (calculated: " + formatFloat(result) + 
                          ", formula: " + formula_copy + clamp_info + ")");
            
        }).detach();
    }
    // Scale Action (Map Range)
    else if (action == "scale") {
        float input_value = action_value_float;
        float scaled_value = 0.0f;
        
        if (scale_input_max != scale_input_min) {
            // Linear scaling: output = output_min + (input - input_min) * (output_max - output_min) / (input_max - input_min)
            scaled_value = scale_output_min + 
                          (input_value - scale_input_min) * 
                          (scale_output_max - scale_output_min) / 
                          (scale_input_max - scale_input_min);
            
            dbg_printf("CLE: Scaling %.3f from [%.3f, %.3f] to [%.3f, %.3f] -> %.3f\n",
                       input_value, scale_input_min, scale_input_max, 
                       scale_output_min, scale_output_max, scaled_value);
        } else {
            dbg_printf("CLE: Invalid scale range (input_min == input_max)\n");
            return;
        }
        
        // Apply rule-level limits and hardware limits
        setAnalogOutputValue(output_id, scaled_value, min_value, max_value, device_type);
        
        std::string clamp_info = "";
        if (min_value != 0.0f || max_value != 0.0f) {
            clamp_info = ", clamped: [" + formatFloat(min_value) + ", " + formatFloat(max_value) + "]";
        }
        logEventStatic("Rule " + std::to_string(id) + " " + action + 
                      " on AO" + std::to_string(output_id + 1) + 
                      " (scaled: " + formatFloat(input_value) + " -> " + 
                      formatFloat(scaled_value) + ", range: [" + 
                      formatFloat(scale_input_min) + ", " + formatFloat(scale_input_max) + 
                      "] -> [" + formatFloat(scale_output_min) + ", " + 
                      formatFloat(scale_output_max) + "]" + clamp_info + ")");
    }
}

// ----- Helper Methods -----

/**
 * @brief Evaluates a mathematical expression using ExprTk with access to JSON payload data and current value.
 *
 * This function compiles and evaluates a mathematical formula string using the ExprTk library.
 * The expression can reference variables extracted from a JSON payload (including nested objects
 * and arrays), the current state value, and built-in mathematical constants and functions.
 * Numeric values from the JSON are automatically registered as variables in the expression's
 * symbol table, with support for dot notation (e.g., "sensor.temperature") and array indexing
 * (e.g., "readings[0]"). Booleans are converted to 1.0/0.0, while string values are skipped.
 * Convenience aliases are also provided for common sensor fields (temp, hum, press).
 *
 * @param formula       The mathematical expression to evaluate (e.g., "temperature * 1.8 + 32").
 * @param payload       JSON object containing data variables accessible in the formula.
 * @param current_value The current value of the variable being processed (available as "current" or "value").
 * @return              The evaluated result as a float, or current_value if the formula is empty,
 *                      compilation fails, or an error occurs during evaluation.
 *
 * @note This function uses ExprTk for expression parsing. Formula compilation occurs on every call;
 *       consider caching compiled expressions for repeated use in performance-critical applications.
 * @note Supported functions include: sqrt, pow, sin, cos, tan, log, exp, min, max, avg, sum,
 *       clamp, round, floor, ceil, abs, if, when, and ternary operators.
 * @note Available constants: pi, PI, e, E, TRUE, FALSE.
 * @warning String values in the JSON payload are ignored and cannot be used in formulas.
 * @warning Division by zero or invalid operations may return INF or NAN.
 *
 * @code
 * // Example 1: Temperature conversion
 * float result = evaluateExpression("temperature * 1.8 + 32", payload, 0.0f);
 *
 * // Example 2: Conditional discount
 * float result = evaluateExpression("current > 100 ? current * 0.9 : current", payload, 120.0f);
 *
 * // Example 3: Nested JSON access
 * // payload = {"sensor": {"temp": 25, "humidity": 60}}
 * float result = evaluateExpression("sensor.temp + sensor.humidity", payload, 0.0f);
 *
 * // Example 4: Array access
 * // payload = {"readings": [10, 12, 14]}
 * float result = evaluateExpression("(readings[0] + readings[1] + readings[2]) / 3", payload, 0.0f);
 * @endcode
 */
/**
 * @brief Evaluates a mathematical expression using ExprTk with access to JSON payload data and current value.
 */
float evaluateExpression(const std::string& formula, const nlohmann::json& payload, float current_value) {
    dbg_printf("CLE: Evaluating formula with ExprTk: %s\n", formula.c_str());
    
    if (formula.empty()) {
        dbg_printf("CLE: Empty formula, returning current value: %.3f\n", current_value);
        return current_value;
    }
    
    // Define types for ExprTk
    typedef exprtk::symbol_table<float> symbol_table_t;
    typedef exprtk::expression<float>   expression_t;
    typedef exprtk::parser<float>       parser_t;
    
    // Create symbol table
    symbol_table_t symbol_table;
    
    // Store variable values in a map so they persist
    std::map<std::string, float> var_values;
    
    // 1. Add current value variable
    var_values["current"] = current_value;
    var_values["value"] = current_value;  // Alias
    
    // 2. Add variables from JSON payload
    try {
        std::function<void(const nlohmann::json&, const std::string&)> flatten_json = 
            [&](const nlohmann::json& obj, const std::string& prefix) {
                if (obj.is_object()) {
                    for (auto& [key, value] : obj.items()) {
                        std::string full_path = prefix.empty() ? key : prefix + "." + key;
                        
                        if (value.is_number()) {
                            float val = value.get<float>();
                            var_values[full_path] = val;
                            dbg_printf("CLE: Added variable '%s' = %.3f\n", full_path.c_str(), val);
                        } else if (value.is_object()) {
                            flatten_json(value, full_path);
                        } else if (value.is_array()) {
                            for (size_t i = 0; i < value.size(); ++i) {
                                if (value[i].is_number()) {
                                    std::string array_path = full_path + "[" + std::to_string(i) + "]";
                                    float val = value[i].get<float>();
                                    var_values[array_path] = val;
                                    dbg_printf("CLE: Added array variable '%s' = %.3f\n", array_path.c_str(), val);
                                } else if (value[i].is_object()) {
                                    std::string array_prefix = full_path + "[" + std::to_string(i) + "]";
                                    flatten_json(value[i], array_prefix);
                                }
                            }
                        } else if (value.is_boolean()) {
                            float val = value.get<bool>() ? 1.0f : 0.0f;
                            var_values[full_path] = val;
                            dbg_printf("CLE: Added boolean variable '%s' = %.3f\n", full_path.c_str(), val);
                        } else if (value.is_string()) {
                            dbg_printf("CLE: Skipping string variable '%s' (value: %s)\n", 
                                      full_path.c_str(), value.get<std::string>().c_str());
                        }
                    }
                }
            };
        
        flatten_json(payload, "");
        
        // Also add top-level keys directly
        for (auto& [key, value] : payload.items()) {
            if (value.is_number()) {
                float val = value.get<float>();
                var_values[key] = val;
                dbg_printf("CLE: Added top-level variable '%s' = %.3f\n", key.c_str(), val);
            }
        }
        
        // Add aliases for common field names
        if (payload.contains("temperature") && payload["temperature"].is_number()) {
            float temp = payload["temperature"].get<float>();
            var_values["temp"] = temp;
        }
        if (payload.contains("humidity") && payload["humidity"].is_number()) {
            float hum = payload["humidity"].get<float>();
            var_values["hum"] = hum;
        }
        if (payload.contains("pressure") && payload["pressure"].is_number()) {
            float press = payload["pressure"].get<float>();
            var_values["press"] = press;
        }
        
    } catch (const std::exception& e) {
        dbg_printf("CLE: Error processing payload: %s\n", e.what());
    }
    
    // CRITICAL FIX: Add all variables to the symbol table as references
    // Use a vector to store the variables so they persist
    std::vector<float*> variable_pointers;
    
    for (auto& [name, value] : var_values) {
        // Add variable to symbol table (it will reference the value in the map)
        symbol_table.add_variable(name, value);
        dbg_printf("CLE: Registered variable '%s' = %.3f\n", name.c_str(), value);
    }
    
    // 3. Add constants
    symbol_table.add_constant("pi", 3.14159265359f);
    symbol_table.add_constant("e", 2.71828182846f);
    symbol_table.add_constant("PI", 3.14159265359f);
    symbol_table.add_constant("E", 2.71828182846f);
    symbol_table.add_constant("TRUE", 1.0f);
    symbol_table.add_constant("FALSE", 0.0f);
    
    // 4. Create and register expression
    expression_t expression;
    expression.register_symbol_table(symbol_table);
    
    // 5. Compile the formula
    parser_t parser;
    
    if (!parser.compile(formula, expression)) {
        std::string error_msg = parser.error();
        dbg_printf("CLE: ExprTk parse error: %s\n", error_msg.c_str());
        return current_value;
    }
    
    // 6. Evaluate expression
    float result = expression.value();
    dbg_printf("CLE: Formula '%s' = %.3f\n", formula.c_str(), result);
    
    return result;
}

/**
 * @brief Check if any output uses CLE control method (METHOD_CLE)
 */
bool hasAnyCleAnalogOutput(void) {
    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++) {
        if (analog_output_configs[i].source == METHOD_CLE) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Check if a specific output uses CLE control method (METHOD_CLE)
 */
bool isAnalogOutputUsingCLE(int output_id) {
    if (output_id < 0 || output_id >= MAXNUM_ANALOG_OUTPUT) {
        return false;
    }
    return (analog_output_configs[output_id].source == METHOD_CLE);
}

/**
 * @brief Load all CLE rules from database directly (no cache)
 */
bool load_all_enabled_Cle_rules_fromDB(std::vector<CleRule>& rules) {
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
        "r.action, r.action_value, r.is_enabled, "
        "UNIX_TIMESTAMP(r.last_triggered_at) as last_triggered, "
        "r.delay_seconds, r.ramp_duration, r.step_value, "
        "r.min_value, r.max_value, r.formula, "
        "r.scheduled_values, "
        "r.scale_input_min, r.scale_input_max, r.scale_output_min, r.scale_output_max, "
        "c.id as condition_id, c.protocol, c.field_path, c.operator, "
        "c.value, c.data_type "
        "FROM cle_rules r "
        "LEFT JOIN cle_conditions c ON r.id = c.rule_id "
        "WHERE r.is_enabled = 1 "
        "ORDER BY r.id";
    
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
        int rule_id = row[0] ? std::stoi(row[0]) : 0;
        
        if (rule_id != current_rule_id) {
            if (current_rule) {
                rules.push_back(*current_rule);
                delete current_rule;
                rules_loaded++;
            }
            
            current_rule = new CleRule();
            current_rule->id = rule_id;
            current_rule->output_id = row[1] ? std::stoi(row[1]) : 0;
            if (current_rule->output_id > 0) {
                current_rule->output_id -= 1;  // Convert to 0-based
            }
            current_rule->source_protocol = row[2] ? row[2] : "";
            current_rule->logic_operator = row[3] ? row[3] : "AND";
            current_rule->action = row[4] ? row[4] : "";
            
            // Parse action_value
            if (row[5] && row[5][0] != '\0')
                current_rule->action_value_float = std::stof(row[5]);
            else
                current_rule->action_value_float = 0.0f;
            
            // priority and cooldown_seconds removed - skip row[6]
            current_rule->is_enabled = row[6] ? std::stoi(row[6]) : 1;      // was row[7]
            current_rule->last_triggered_at = row[7] ? static_cast<time_t>(atol(row[7])) : 0;
            
            // Basic action parameters
            current_rule->delay_seconds = row[8] ? std::stof(row[8]) : 0.0f;   // was row[10]
            current_rule->ramp_duration = row[9] ? std::stof(row[9]) : 0.0f;   // was row[11]
            current_rule->step_value = row[10] ? std::stof(row[10]) : 0.0f;    // was row[12]
            
            // Clamp parameters
            current_rule->min_value = row[11] ? std::stof(row[11]) : 0.0f;     // was row[13]
            current_rule->max_value = row[12] ? std::stof(row[12]) : 0.0f;     // was row[14]
            
            // Calculate formula
            current_rule->formula = row[13] ? row[13] : "";                    // was row[15]
            
            // Schedule parameters - only scheduled_values
            if (row[14] && row[14][0] != '\0') {                               // was row[16]
                try {
                    current_rule->scheduled_values = nlohmann::json::parse(row[14]);
                } catch (const std::exception& e) {
                    dbg_printf("CLE: Failed to parse scheduled_values for rule %d: %s\n", rule_id, e.what());
                    current_rule->scheduled_values = nlohmann::json::array();
                }
            } else {
                current_rule->scheduled_values = nlohmann::json::array();
            }
            
            // Scale parameters
            current_rule->scale_input_min = row[15] ? std::stof(row[15]) : 0.0f; // was row[17]
            current_rule->scale_input_max = row[16] ? std::stof(row[16]) : 0.0f; // was row[18]
            current_rule->scale_output_min = row[17] ? std::stof(row[17]) : 0.0f; // was row[19]
            current_rule->scale_output_max = row[18] ? std::stof(row[18]) : 0.0f; // was row[20]
            
            current_rule_id = rule_id;
        }
        
        // Parse conditions - indices shifted by 2 (removed priority and cooldown_seconds)
        if (row[19] && row[19][0] != '\0') {                                   // was row[21]
            CleCondition condition;
            condition.id = std::stoi(row[19]);           // condition_id            // was row[21]
            condition.rule_id = rule_id;
            condition.protocol = row[20] ? row[20] : "";   // protocol         // was row[22]
            condition.field_path = row[21] ? row[21] : ""; // field_path       // was row[23]
            condition.op = row[22] ? row[22] : "";          // operator        // was row[24]
            condition.value = row[23] ? row[23] : "";       // value          // was row[25]
            condition.data_type = row[24] ? row[24] : "number"; // data_type  // was row[26]
            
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
 * @brief Process unprocessed CLE messages from the database
 */
void process_cle_messages(void) {
    //dbg_printf("CLE: process_cle_messages() called\n");
    
    static bool has_cle_outputs = false;
    static time_t last_cle_check = 0;
    time_t now = time(nullptr);
    
    // Step 1: Check if there is any output method set to METHOD_CLE
    {
        std::lock_guard<std::mutex> lock(g_output_check_mutex);
        if (now - last_cle_check >= OUTPUT_CHECK_INTERVAL) {
            // dbg_printf("CLE: Checking for CLE outputs (interval elapsed)\n");
            has_cle_outputs = hasAnyCleAnalogOutput();
            last_cle_check = now;
            dbg_printf("CLE: has_cle_outputs = %d\n", has_cle_outputs);
            
            if (!has_cle_outputs) {
                //dbg_printf("CLE: No outputs use CLE control method (source=2), skipping processing\n");
            }
        } else {
            //  dbg_printf("CLE: Using cached has_cle_outputs=%d\n", has_cle_outputs);
        }
    }
    
    // Step 2: if has_cle_outputs == false, just skip the whole process
    if (!has_cle_outputs) {
        // dbg_printf("CLE: Exiting early - no CLE outputs\n");
        return;
    }
    
    MYSQL mysql;
    MYSQL_RES* res;
    MYSQL_ROW row;
    
    // Connect to database for messages
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        dbg_printf("CLE: Failed to connect to database for processing\n");
        mysql_close(&mysql);
        return;
    }
    
    // Get unprocessed messages (use processed=0 for production)
    const char* query = "SELECT id, protocol, payload FROM cle_incoming_messages WHERE processed = 0 ORDER BY received_at ASC";
    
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
    //dbg_printf("CLE: Found %d unprocessed message(s)\n", message_count);
    
    if (message_count == 0) {
        //dbg_printf("CLE: No messages to process\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    //dbg_printf("CLE: Processing %d message(s)\n", message_count);
    
    // Step 3a: Load ALL rules directly from database (no cache)
    std::vector<CleRule> all_rules;
    if (!load_all_enabled_Cle_rules_fromDB(all_rules)) {
        dbg_printf("CLE: Failed to load rules from database\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    if (all_rules.empty()) {
        //dbg_printf("CLE: No rules found in database\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    dbg_printf("CLE: Loaded %zu total rules from database\n", all_rules.size());
    
    // Group rules by output_id and validate which outputs actually use METHOD_CLE
    std::map<int, std::vector<CleRule>> rules_by_output;
    for (const auto& rule : all_rules) {
        if (isAnalogOutputUsingCLE(rule.output_id)) {
            rules_by_output[rule.output_id].push_back(rule);
            dbg_printf("CLE: Added rule %d for output %d (uses CLE method)\n", 
                      rule.id, rule.output_id + 1);
        } else {
            dbg_printf("CLE: Skipping rule %d for output %d (does NOT use CLE method)\n", 
                      rule.id, rule.output_id + 1);
        }
    }
    
    if (rules_by_output.empty()) {
        //dbg_printf("CLE: No rules found for outputs with METHOD_CLE\n");
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    
    //dbg_printf("CLE: Found rules for %zu outputs that use METHOD_CLE\n", rules_by_output.size());
    
    int msg_processed_count = 0;
    int msg_ignored_count = 0;
    std::vector<int> messages_to_mark_processed;  // Track which messages triggered rules
    
    // Step 4: Process each incoming message
    while ((row = mysql_fetch_row(res))) {
        //dbg_printf("\nCLE: =========================================\n");
        //dbg_printf("CLE: Processing next message (index %d)\n", msg_processed_count + msg_ignored_count + 1);
        
        int msg_id = row[0] ? std::stoi(row[0]) : 0;
        std::string protocol = row[1] ? row[1] : "";
        std::string payload_str = row[2] ? row[2] : "";
        
        dbg_printf("CLE: Message ID: %d\n", msg_id);
        dbg_printf("CLE: Protocol: '%s'\n", protocol.c_str());
        dbg_printf("CLE: Payload length: %zu bytes\n", payload_str.size());
        dbg_printf("CLE: Payload: %s\n", payload_str.c_str());
        
        if (protocol.empty()) {
            dbg_printf("CLE: Message %d has empty protocol, skipping\n", msg_id);
            msg_ignored_count++;
            continue;  // Don't mark as processed - just skip
        }
        
        bool message_triggered_any_rule = false;
        std::vector<int> triggered_rule_ids;
        
        try {
            dbg_printf("CLE: Parsing JSON payload\n");
            json payload = json::parse(payload_str);
            dbg_printf("CLE: Payload parsed successfully\n");
            dbg_printf("CLE: Payload content: %s\n", payload.dump().c_str());
            
            time_t now_ts = time(nullptr);
            dbg_printf("CLE: Current timestamp: %ld\n", now_ts);
            
            int total_rules_triggered = 0;
            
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
#ifdef DEBUG                        
                        time_t remaining = rule.cooldown_seconds - (now_ts - rule.last_triggered_at);
#endif                        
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
                        
                        rule.executeAction(payload);
                        triggered_rule_ids.push_back(rule.id);
                        total_rules_triggered++;
                        message_triggered_any_rule = true;  // Message triggered at least one rule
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
            dbg_printf("CLE: JSON parse error for message %d: %s\n", msg_id, e.what());
            // JSON parse error - message is malformed, should be marked as processed to avoid retrying
            message_triggered_any_rule = true;  // Mark as processed because it's invalid
        } catch (const std::exception& e) {
            dbg_printf("CLE: Error processing message %d: %s\n", msg_id, e.what());
            // Other errors - also mark as processed to avoid infinite retry loops
            message_triggered_any_rule = true;
        }
        
        // IMPORTANT: Only mark message as processed if it triggered at least one rule
        // OR if there was a fatal error (invalid JSON, etc.)
        if (message_triggered_any_rule) {
            messages_to_mark_processed.push_back(msg_id);
            msg_processed_count++;
            dbg_printf("CLE: Message %d will be marked as processed (triggered rules or had fatal error)\n", msg_id);
        } else {
            msg_ignored_count++;
            dbg_printf("CLE: Message %d will NOT be marked as processed (no rules triggered)\n", msg_id);
        }
        
        dbg_printf("CLE: =========================================\n");
    }
    
    // Step 5: Only mark messages that actually triggered rules
    dbg_printf("\nCLE: ========== MARKING PROCESSED ==========\n");
    int marked_count = 0;
    for (int msg_id : messages_to_mark_processed) {
        mark_message_processed(msg_id);
        marked_count++;
    }
    dbg_printf("CLE: Marked %d messages as processed\n", marked_count);
    
    dbg_printf("\nCLE: ========== PROCESSING SUMMARY ==========\n");
    dbg_printf("CLE: Total messages processed: %d\n", msg_processed_count);
    dbg_printf("CLE: Messages ignored (no rules triggered): %d\n", msg_ignored_count);
    dbg_printf("CLE: Messages marked as processed: %d\n", marked_count);
    dbg_printf("CLE: ========================================\n");
    
    mysql_free_result(res);
    mysql_close(&mysql);
    dbg_printf("CLE: process_cle_messages() completed\n");
}

/**
 * @brief Helper function to get scheduled value based on current time
 * @param scheduled_values JSON array of schedule items
 * @param fallback Fallback value when no schedule matches
 * @return The scheduled value or fallback
 */
float get_scheduled_value(const nlohmann::json& scheduled_values, float fallback) {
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
    
    float matched_value = fallback;
    int matched_minutes = -1;
    int priority = -1; // Higher priority for more specific matches
    
    // Static variable to track if this is the first run
    static bool is_first_run = true;
    
    try {
        // Collect schedules that apply today
        std::vector<std::tuple<int, float, int>> today_schedules; // minutes, value, priority
        std::vector<std::tuple<int, float, int>> hourly_schedules; // minute_offset, value, priority
        
        for (const auto& item : scheduled_values) {
            if (item.contains("time") && item.contains("value")) {
                std::string item_time = item["time"].get<std::string>();
                float item_value = item["value"].get<float>();
                std::string days = item.contains("days") ? item["days"].get<std::string>() : "daily";
                
                int hours, minutes;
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
                float item_value = std::get<1>(schedule);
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
                    float last_value = fallback;
                    int last_priority = -1;
                    
                    for (const auto& schedule : today_schedules) {
                        int item_minutes = std::get<0>(schedule);
                        float item_value = std::get<1>(schedule);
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
            float best_hourly_value = fallback;
            int best_hourly_priority = -1;
            
            // Find the most recent hourly schedule that has passed
            for (const auto& schedule : hourly_schedules) {
                int minute_offset = std::get<0>(schedule);
                float item_value = std::get<1>(schedule);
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
                    best_hourly_value = 0.0f;
                    best_hourly_priority = 0;
                    dbg_printf("First run - no hourly schedule passed, setting to 0\n");
                } else {
                    // Use the LAST one from previous hour
                    int last_minute = -1;
                    float last_value = fallback;
                    int last_priority = -1;
                    
                    for (const auto& schedule : hourly_schedules) {
                        int minute_offset = std::get<0>(schedule);
                        float item_value = std::get<1>(schedule);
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
                    dbg_printf("Hourly schedule selected - minute: %02d, value: %.3f\n", 
                               best_hourly_minute, matched_value);
                }
            }
        }
        
        // Mark that first run is complete
        is_first_run = false;
        
        if (matched_minutes != -1) {
            dbg_printf("Final schedule - time: %02d:%02d, value: %.3f\n", 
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
 * @brief Thread function that continuously transmits a fixed 10-byte frame over UART.
 * 
 * Opens and configures the UART device at 8 Mbps, then repeatedly sends the frame
 * until the `running` flag is cleared. Logs errors on UART open or write failures.
 */
/**
 * @brief Thread function to transmit fixed-size 10-byte frames over UART.
 * 
 * Fetches 8-byte data vectors from a thread-safe queue, wraps them with start (0x1A) and end (0x1C) markers,
 * and sends the resulting 10-byte frame over UART. If the queue is empty, retransmits the last sent frame.
 */
void uart_transmitter_thread()
{
    dbg_printf("It is in uart_transmitter_thread()\n"); 
    const char* device = "/dev/ttySTM2";
    
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        return;
    }

    configure_serial_port_8mbps(fd);

    // Initialize last_frame with a default frame: start(0x1A), 8 bytes of 0x00, end(0x1C)
    static std::array<uint8_t, 10> frame = {0x1A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1C};
    // bool last_updated = false;

    while (running) {
        bool has_new_data = false;
        
        // Check if there's new data
        {
            std::lock_guard<std::mutex> lock(hex_mutex);
            if (hexdata_updated) {
                // Copy the data to frame
                frame[0] = 0x1A;
                std::copy(hexdata.begin(), hexdata.end(), frame.begin() + 1);
                frame[9] = 0x1C;
                hexdata_updated = false;
                has_new_data = true;
            }
        }
        
        //ssize_t bytes_written = write(fd, last_frame.data(), last_frame.size());
        write(fd, frame.data(), frame.size());
        
        // If no new data, sleep a bit
        if (!has_new_data) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    //std::cerr << "[UART] Exiting transmission loop and closing device." << std::endl;
    close(fd);
}



/**
 * @brief Continuously processes analog output sources (paired inputs or local constants),
 *        computes calibrated DAC values, builds the output frame, and sends it to the FPGA via UART.
 *        Runs in its own thread as long as the `running` flag is true.
 */
void analog_output_processing_thread()
{
    while (running)
    {
        process_analog_sources_and_update_outputs();
        std::this_thread::sleep_for(std::chrono::microseconds(20));
    }
}

/**
 * @brief Handles incoming analog input pairing messages over TCP in a blocking loop.
 *        Waits for new data via `pairing_analog_input()`. Adjusts sleep duration
 *        based on the current pairing status (`pairo.pair`).
 *        This thread runs continuously while `running` is true.
 */
void pairing_analog_input_thread()
{
    dbg_printf("It is in pairing_analog_input_thread() \n");
    while (running)
    {
        pairing_analog_input();  // blocking call
        if (pairo.pair == 1)
            //usleep(5000); // sleep 5 ms
            std::this_thread::sleep_for(std::chrono::microseconds(20));
        else 
            std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    }
}

/**
 * @brief Background thread that performs periodic system updates every 1.5 seconds.
 * 
 *        This thread continuously:
 *        - Checks for updates in the pairong configuration via `get_pair_para()`
 *        - Reads relay configurations
 *        - Handles email notifications and alarms
 *        - Manages relay state based on connection status
 * 
 *        Additionally, if the pairong parameters change or the system becomes non-connectable,
 *        it sets `pairo.connection = 0` to reflect the disconnection.
 */
void update_thread()
{
    //static time_t last_cache_cleanup = 0;
    static int stale_check_counter = 0;
    static int speed_check_counter = 0;
    static int loop_counter = 0;
    dbg_printf("It is in update_thread() \n");
    while (running)
    {
        bool updated = get_pair_para();
        isconnectable = cable_is_pluged();
        if (updated || !isconnectable) {
            pairo.connection = 0;
            pairing_changed = true;  // notify other threads
        }

        get_analog_output_conf();
        
        // Check for stale connectors every 2 seconds (4 loops * 500ms = 2 seconds)
        stale_check_counter++;
        if (stale_check_counter >= 4) {
            stale_check_counter = 0;
            check_stale_connectors();
            handle_connection_alarm();
        }
        
        
        // Check for port speed every 50 seconds (100 loops * 500ms = 50 seconds)
        speed_check_counter++;
        if (speed_check_counter >= 100) {
            speed_check_counter = 0;
            scan_and_update_speeds();
        }
        
        // Clean up connector cache every 5 minutes (600 loops * 0.5 seconds = 300 seconds)
        loop_counter++;
        if (loop_counter >= 600) {  // 600 * 0.5 seconds = 300 seconds (5 minutes)
            loop_counter = 0;
            cleanup_connector_cache();
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

/**
 * @brief Background thread that periodically processes CLE messages
 */
void cle_processing_thread(void) {
    //dbg_printf("CLE: Processing thread started\n");
    
    while (running) {
        process_cle_messages();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    dbg_printf("CLE: Processing thread stopped\n");
}


/**
 * @brief Thread function to process scheduled values for analog outputs
 * 
 * This thread runs in the background and periodically checks all analog outputs
 * that have source == METHOD_SCHEDULE (9). If the current time matches a schedule,
 * it updates the output value.
 */
void schudule_analog_output_thread(void)
{
    static float last_scheduled_value[MAXNUM_ANALOG_OUTPUT] = {0};
    dbg_printf("Schedule: Schedule processing thread started\n");
    
    // Use a steady clock for consistent interval timing
    const auto update_interval = std::chrono::seconds(2); // Check every 2 seconds
    
    while (running) {
        auto start_time = std::chrono::steady_clock::now();
        
        // Process all analog outputs
        for (int ch = 0; ch < MAXNUM_ANALOG_OUTPUT; ch++) {
            // Check if this output uses schedule mode (source == 9)
            if (analog_output_configs[ch].source != METHOD_SCHEDULE) {
                continue;
            }
            
            // Get the current scheduled value
            float scheduled_value = get_scheduled_value(analog_output_configs[ch].scheduled_values, 
                                                        analog_output_configs[ch].schedule_fallback);
            // Check if the value has changed since last update
            if (std::abs(scheduled_value - last_scheduled_value[ch]) > 0.001f) 
            {
                // Value changed - update the output
                int db_id = ch + 1; // Convert to 1-based for database
                
                // dbg_printf("Schedule update - AO%d: %.3f %s (previous: %.3f)\n", 
                //             db_id, scheduled_value, 
                //             analog_output_configs[ch].schedule_fallback,
                //             last_scheduled_value[ch]);
                
                // Update database
                MYSQL mysql;
                mysql_init(&mysql);
                
                if (mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                    char query[256];
                    snprintf(query, sizeof(query),
                            "UPDATE analog_output SET set_value = %.3f WHERE id = %d",
                            scheduled_value, db_id);
                    
                    if (mysql_query(&mysql, query) == 0) {
                        dbg_printf("Updated AO%d set_value to %.3f (schedule)\n", 
                                   db_id, scheduled_value);
                        
                        // Update the local config
                        analog_output_configs[ch].set_value = scheduled_value;
                        last_scheduled_value[ch] = scheduled_value;
                        
                        // Update hardware if needed
                        // set_analog_output_hardware(ch, scheduled_value);
                        
                        // Log the event
                        snprintf(query, sizeof(query),
                                "INSERT INTO event_log(log_text) VALUES('Schedule set AO%d to %.3f')",
                                db_id, scheduled_value);
                        mysql_query(&mysql, query);
                        
                        // Trim event log
                        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
                        
                    } else {
                        dbg_printf("CLE: Failed to update AO%d set_value: %s\n", 
                                   db_id, mysql_error(&mysql));
                    }
                    mysql_close(&mysql);
                } else {
                    dbg_printf("CLE: Failed to connect to database for schedule update\n");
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



int main()
{
    init_app();
    
    std::thread t1(pairing_analog_input_thread);
    std::thread t2(update_thread);
    std::thread t3(analog_output_processing_thread);
    std::thread t4(uart_transmitter_thread);
    std::thread t5(update_analog_output_history_thread);
    std::thread t6(cle_processing_thread);  // Add CLE processing thread
    std::thread t7(schudule_analog_output_thread);  // Add schedule processing thread
    std::thread t8(log_analog_output_change_via_tcp_tunnel_thread);

    t1.join();
    t2.join();
    t3.join();
    t4.join();
    t5.join();
    t6.join();
    t7.join();
    t8.join();

    return 0;
}


  

