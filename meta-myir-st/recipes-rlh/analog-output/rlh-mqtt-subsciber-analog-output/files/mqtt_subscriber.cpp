/**
 * MQTT Subscriber for Analog Output Control
 * 
 * ----------------------------------------------------------------------------
 * PURPOSE
 * ----------------------------------------------------------------------------
 * This application subscribes to an MQTT topic, receives JSON messages
 * containing analog values (AI1..AI4), and updates the corresponding
 * analog_output table rows in the database. It is designed to work with
 * the Conditional Logic Engine (CLE) and provides real-time analog output
 * control via MQTT publishers.
 * 
 * 
 * ----------------------------------------------------------------------------
 * JSON MESSAGE FORMAT
 * ----------------------------------------------------------------------------
 * The expected JSON message has the following structure:
 * 
 * {
 *   "source": "192.168.1.212",
 *   "AI1": "01.234",
 *   "AI2": "12.345",
 *   "AI3": "03.456",
 *   "AI4": "23.567"
 * }
 * 
 * - "source"  : IP address or unique identifier of the publisher.
 * - "AI1".."AI4" : floating-point values as strings (or numbers) representing
 *                  the analog output values for channels 1 through 4.
 *                  Any combination of AI1..AI4 may be present; missing channels
 *                  are ignored.
 * 
 * 
 * ----------------------------------------------------------------------------
 * DATABASE SCHEMA & MAPPING
 * ----------------------------------------------------------------------------
 * The application relies on the following tables:
 * 
 * 1. analog_output
 *    - id              : INT (1..4)
 *    - set_value       : FLOAT (current output value)
 *    - source          : INT (0=disabled, 1= mapping input enabled)
 *    - mapping_protocol: INT (0=none, 2=MQTT)
 *    - mapping_device  : VARCHAR (IP or "0.0.0.0" for wildcard)
 * 
 * 2. cle_incoming_messages
 *    - Stores raw MQTT messages for the Conditional Logic Engine.
 *    - Fields: id, protocol, payload, processed, received_at
 * 
 * 3. mqtt_publisher_status
 *    - Tracks each publisher's online/offline status and latest analog values.
 *    - Fields: publisher_name, topic, status, last_seen, messages_received,
 *              last_analog_values (JSON), first_seen
 * 
 * 4. event_log
 *    - Logs all analog output changes.
 * 
 * Mapping Logic:
 * - An analog output is controlled via MQTT only if:
 *   - source_method = 1 (mapping input enabled)
 *   - mapping_protocol = 2 (MQTT)
 * - The source is allowed if:
 *   - mapping_device is "0.0.0.0" (wildcard, any source allowed) OR
 *   - mapping_device exactly matches the "source" field in the JSON.
 * 
 * 
 * ----------------------------------------------------------------------------
 * BEHAVIOR
 * ----------------------------------------------------------------------------
 * 1. On startup:
 *    - Clears mqtt_publisher_status.
 *    - Resets all MQTT-mapped analog outputs (where source_method=1 and
 *      mapping_protocol=2) to 0.0.
 *    - Loads analog output configuration from the database.
 * 
 * 2. For each incoming MQTT message:
 *    - Saves the raw payload to cle_incoming_messages (for CLE).
 *    - Parses JSON, extracts source and analog values.
 *    - Updates publisher status in mqtt_publisher_status.
 *    - For each AIx present:
 *      - Checks if the output is configured for MQTT mapping and source is allowed
 *        (using should_control_analog_mqtt()).
 *      - If allowed, compares the new value with the current set_value in the database.
 *      - If the difference exceeds 0.001, updates set_value and logs the change.
 *    - Stale publishers (no message for 30 seconds) are marked "stale" and removed
 *      from the active publisher list.
 * 
 * 3. Every 10 seconds:
 *    - Reloads analog_output configuration (to pick up changes in source_method,
 *      mapping_protocol, or mapping_device without restarting).
 *    - Checks for stale publishers and updates their status.
 * 
 * 
 * ----------------------------------------------------------------------------
 * DEPENDENCIES
 * ----------------------------------------------------------------------------
 * - Paho MQTT C++ client library
 * - MySQL C API (libmysqlclient)
 * - JsonCpp library (json/json.h)
 * - Standard C++ libraries (thread, chrono, mutex, etc.)
 * 
 * 
 * ----------------------------------------------------------------------------
 * COMPILATION
 * ----------------------------------------------------------------------------
 * Example compilation command:
 * 
 * g++ -std=c++11 -o mqtt_subscriber mqtt_subscriber.cpp \
 *     -lpaho-mqttpp3 -lpaho-mqtt3a -lmysqlclient -ljsoncpp
 * 
 * (Adjust include and library paths as needed.)
 * 
 * 
 * ----------------------------------------------------------------------------
 * CONFIGURATION
 * ----------------------------------------------------------------------------
 * The MQTT connection settings and topic are read from the mqtt_sub_conf table
 * in the database. The subscriber expects a row with enable=1.
 * 
 * The analog output configuration is read from the analog_output table.
 * 
 * ----------------------------------------------------------------------------
 */

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <fstream>
#include <sstream>
#include <regex>
#include <cstring>
#include <cstdio>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <ctime>
#include <cmath>

#include <sys/socket.h> 
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <unistd.h>


// MQTT Libraries
#include <mqtt/async_client.h>
#include <mqtt/connect_options.h>
#include <mqtt/message.h>
#include <mqtt/topic.h>

#include <mqtt/ssl_options.h> 

// MySQL C API
#include <mysql/mysql.h>

// JSON Library
#include <json/json.h>

// ============================================================================
// DEBUG MACROS
// ============================================================================

#define DEBUG

#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#else
#define dbg_printf(fmt, args...)
#endif

#define err_printf(fmt, args...) fprintf(stderr, fmt, ##args)

// ============================================================================
// CONSTANTS
// ============================================================================
const int MAX_ANALOGS = 4;
const int MAX_PAYLOAD_SIZE  = 1024;
const int MAX_ANALOG_CHANNELS = 4;
const int STALE_THRESHOLD_SECONDS = 30;
const int DISCOVERY_CHECK_INTERVAL_SECONDS = 10;
const int METHOD_MAPPING = 1;  // source_method = 1 means mapping input enabled
const int METHOD_MAPPING_MQTT = 2;  // mapping_protocol = 2 means MQTT


// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================

// Classes
class DatabaseManager;

// Utility functions
bool file_exists(const std::string& path);
void set_bit(uint32_t *a, int i);
void clear_bit(uint32_t *a, int i);
bool is_bit_set(uint32_t number, int bit_position);
uint32_t set_bit_int(uint32_t value, int bitPosition);
uint32_t clear_bit_int(uint32_t value, int bitPosition);
std::string bits_to_string(uint32_t value, int bits);
std::string int_to_hex(uint32_t value);
int countInputChannels(const std::vector<int>& inputData);
std::pair<uint32_t, uint32_t> calculateMaskAndStatus(const std::vector<int>& inputData);

// JSON and configuration helpers
bool isValidJSON(const std::string& str);
bool should_control_analog_mqtt(int outputId, const std::string& source, const std::string& mask);

// ============================================================================
// DATABASE CONFIGURATION STRUCTURES
// ============================================================================

struct DBConfig {
    std::string db = "smart_db";
    std::string user = "root";
    std::string password = "rlh@admin";
    std::string host = "localhost";
    int port = 3306;
    std::string socket = "/var/lib/mysql/mysql.sock";
};


struct MQTTConfig {
    int enable = 0;
    std::string broker = "localhost";
    int port = 1883;
    std::string client_id = "mqtt_subscriber";
    int login = 0;
    std::string username = "";
    std::string password = "";
    int tls = 0;
    int qos = 1;
    std::string topic = "mqtt_topic";
    int connection = 0;

    // ----- NEW: AWS IoT Core fields -----
    std::string broker_type = "general";       // "general" or "aws"
    std::string aws_endpoint = "";
    std::string aws_region = "";
    std::string aws_thing_name = "";
    std::string aws_client_cert = "";
    std::string aws_private_key = "";
    std::string aws_ca_cert = "";
    
    // ----- NEW: Azure IoT Hub -----
    std::string azure_iot_hostname;
    std::string azure_device_id;
    std::string azure_sas_token;
    // ----- NEW: Azure Event Grid -----
    std::string azure_eventgrid_namespace;
    std::string azure_eventgrid_client_id;
    std::string azure_eventgrid_client_cert;
    std::string azure_eventgrid_private_key;
    std::string azure_eventgrid_ca_cert;
};

struct AnalogOutputConfig {
    int source[MAX_ANALOG_CHANNELS];              // 0=disabled, 7=MQTT control enabled
    int mapping_protocol[MAX_ANALOG_CHANNELS];     // 1=MQTT, 2=DDS, etc.
    std::string mapping_device[MAX_ANALOG_CHANNELS]; // Specific publisher name or empty for any
    int selected_input[MAX_ANALOG_CHANNELS];       // Input bit index mapped to this relay (1-12)
};

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

// Global config
AnalogOutputConfig g_analogOutputConfig;
// uint32_t g_currentState = 0;

/* ============================================================
 *  Utility Functions
 * ============================================================ */

/**
 * @brief Check if a file exists at the specified path
 * @param path Filesystem path to check
 * @return true if file exists and is readable, false otherwise
 * @note Used for TLS certificate validation
 */
bool file_exists(const std::string& path) {
    std::ifstream f(path.c_str());
    return f.good();
}

/**
 * @brief Set a specific bit in a 32-bit unsigned integer
 * @param a Pointer to the bitmask to modify
 * @param i Bit position to set (0-31)
 */
void set_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 32) return;
    *a |= (1UL << i);
}

/**
 * @brief Clear a specific bit in a 32-bit unsigned integer
 * @param a Pointer to the bitmask to modify
 * @param i Bit position to clear (0-31)
 */
void clear_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 32) return;
    *a &= ~(1UL << i);
}

/**
 * @brief Check if a specific bit is set in a 32-bit unsigned integer
 * @param number Bitmask to examine
 * @param bit_position Bit position to check (0-31)
 * @return true if bit is set, false otherwise
 */
bool is_bit_set(uint32_t number, int bit_position) {
    return (number & (1UL << bit_position)) != 0;
}

/**
 * @brief Set a bit in a 32-bit value and return the new value (supports up to 32 bits)
 * @param value Original value
 * @param bitPosition Bit position to set (0-31)
 * @return New value with bit set
 */
uint32_t set_bit_int(uint32_t value, int bitPosition) {
    if (bitPosition < 0 || bitPosition >= 32) return value;
    return value | (1UL << bitPosition);
}

/**
 * @brief Clear a bit in a 32-bit value and return the new value (supports up to 32 bits)
 * @param value Original value
 * @param bitPosition Bit position to clear (0-31)
 * @return New value with bit cleared
 */
uint32_t clear_bit_int(uint32_t value, int bitPosition) {
    if (bitPosition < 0 || bitPosition >= 32) return value;
    return value & ~(1UL << bitPosition);
}

// ============================================================================
// STRING CONVERSION UTILITIES
// ============================================================================

/**
 * @brief Convert integer to binary string representation
 * @param value Integer value to convert
 * @param bits Number of bits to display (defaults to 32)
 * @return Binary string (MSB first)
 */
std::string bits_to_string(uint32_t value, int bits) {
    std::string result;
    for (int i = bits - 1; i >= 0; --i) {
        result += (value & (1UL << i)) ? '1' : '0';
    }
    return result;
} 

/**
 * @brief Convert integer to hexadecimal string
 * @param value Integer value to convert
 * @return Hexadecimal string (uppercase)
 */
std::string int_to_hex(uint32_t value) {
    char buffer[16];
    sprintf(buffer, "%X", value);
    return std::string(buffer);
}

/**
 * @brief Count the number of INPUT fields present in a parsed message
 * @param inputData Vector of input values (-1 = not present, 0/1 = value)
 * @return Number of INPUT fields present
 */
int countInputChannels(const std::vector<int>& inputData) {
    int count = 0;
    for (size_t i = 0; i < inputData.size(); ++i) {
        if (inputData[i] != -1) {
            count++;
        }
    }
    return count;
}

/**
 * @brief Calculate mapping mask and port status from input data (supports up to 32 channels)
 * @param inputData Vector of input values (-1 = not present, 0/1 = value)
 * @return Pair of (mappingMask, portStatus)
 */
std::pair<uint32_t, uint32_t> calculateMaskAndStatus(const std::vector<int>& inputData) {
    uint32_t mappingMask = 0;
    uint32_t portStatus = 0;
    
    for (size_t i = 0; i < inputData.size() && i < MAX_ANALOG_CHANNELS; ++i) {
        if (inputData[i] != -1) {
            mappingMask = set_bit_int(mappingMask, i);
            if (inputData[i] == 1) {
                portStatus = set_bit_int(portStatus, i);
            } else {
                portStatus = clear_bit_int(portStatus, i);
            }
        }
    }
    return std::make_pair(mappingMask, portStatus);
}

// ============================================================================
// DATABASE MANAGER CLASS (MySQL C API)
// ============================================================================
/**
 * @class DatabaseManager
 * @brief Manages MySQL database operations for configuration and status tracking
 */
class DatabaseManager {
private:
    DBConfig config;
    
    // Structure to track last sent values per source
    struct LastValueEntry {
        std::map<std::string, double> values;  // AI1, AI2, etc.
        time_t timestamp;
    };
    // Cache for deduplication based on values
    std::map<std::string, LastValueEntry> value_cache_;
    static const int VALUE_CACHE_WINDOW_SECONDS = 5;  // 5 seconds window
    static const size_t MAX_CACHE_SIZE = 100;
    
    MYSQL* connect() {
        MYSQL* conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() failed\n");
            return nullptr;
        }
        
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(),
                                config.password.c_str(), config.db.c_str(),
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect() failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return nullptr;
        }
        return conn;
    }
    
    void cleanupValueCache() {
        time_t now = time(nullptr);
        auto it = value_cache_.begin();
        while (it != value_cache_.end()) {
            if (now - it->second.timestamp > VALUE_CACHE_WINDOW_SECONDS) {
                dbg_printf("Cache cleanup - removing entry for source: '%s'\n", it->first.c_str());
                it = value_cache_.erase(it);
            } else {
                ++it;
            }
        }
        
        if (value_cache_.size() > MAX_CACHE_SIZE) {
            auto it = value_cache_.begin();
            size_t remove_count = value_cache_.size() - MAX_CACHE_SIZE;
            for (size_t i = 0; i < remove_count && it != value_cache_.end(); ++i) {
                it = value_cache_.erase(it);
            }
        }
    }
    
    // Check if values are significantly different from last sent
    bool hasSignificantChange(const std::string& source, const std::map<std::string, double>& new_values) {
        cleanupValueCache();
        
        auto it = value_cache_.find(source);
        if (it == value_cache_.end()) {
            // First time seeing this source - significant change
            return true;
        }
        
        // Check if cache entry is still valid
        time_t now = time(nullptr);
        if (now - it->second.timestamp > VALUE_CACHE_WINDOW_SECONDS) {
            // Cache expired - treat as significant change
            return true;
        }
        
        // Compare each value
        const auto& cached_values = it->second.values;
        for (const auto& [key, value] : new_values) {
            auto cached_it = cached_values.find(key);
            if (cached_it == cached_values.end()) {
                // New key not in cache - significant change
                return true;
            }
            
            // Check if difference exceeds threshold (0.1)
            if (std::fabs(value - cached_it->second) > 0.1) {
                dbg_printf("Significant change detected - %s: %.4f -> %.4f (diff: %.4f)\n",
                          key.c_str(), cached_it->second, value, std::fabs(value - cached_it->second));
                return true;
            }
        }
        
        dbg_printf("No significant change for source '%s' (within threshold 0.1)\n", source.c_str());
        return false;
    }
    
    void updateValueCache(const std::string& source, const std::map<std::string, double>& values) {
        LastValueEntry entry;
        entry.values = values;
        entry.timestamp = time(nullptr);
        value_cache_[source] = entry;
        dbg_printf("Updated cache for source '%s' with %zu values\n", 
                   source.c_str(), values.size());
    }
    
    // Helper to extract AI values from JSON
    std::map<std::string, double> extractAIValues(const Json::Value& json_data) {
        std::map<std::string, double> values;
        const char* ai_keys[] = {"AI1", "AI2", "AI3", "AI4"};
        
        for (const char* key : ai_keys) {
            if (json_data.isMember(key)) {
                double val = 0.0;
                bool ok = false;
                
                if (json_data[key].isNumeric()) {
                    val = json_data[key].asDouble();
                    ok = true;
                } else if (json_data[key].isString()) {
                    std::string strVal = json_data[key].asString();
                    // Check if it's a valid number
                    bool isNumeric = true;
                    bool hasDot = false;
                    for (size_t i = 0; i < strVal.size(); ++i) {
                        char c = strVal[i];
                        if (c == '.') {
                            if (hasDot) { isNumeric = false; break; }
                            hasDot = true;
                        } else if (!std::isdigit(static_cast<unsigned char>(c))) {
                            isNumeric = false;
                            break;
                        }
                    }
                    if (isNumeric && !strVal.empty()) {
                        val = std::stod(strVal);
                        ok = true;
                    }
                }
                
                if (ok) {
                    values[key] = val;
                }
            }
        }
        return values;
    }
    
public:
    DatabaseManager() {
        mysql_library_init(0, nullptr, nullptr);
    }
    
    ~DatabaseManager() {
        mysql_library_end();
    }
    
    /**
     * @brief Save incoming message to database with value deduplication
     * @param protocol Protocol type (e.g., "MQTT", "DDS")
     * @param payload Message payload to save
     * @param skip_similar_values If true, skip saving when values are very close
     * @return true if saved successfully, false otherwise
     */
    bool save_incoming_message(const std::string& protocol, const std::string& payload, 
                               bool skip_similar_values = true) {
        // Reject payloads that are too large
        if (payload.length() > MAX_PAYLOAD_SIZE) {
            dbg_printf("Payload too large (%zu bytes), rejecting\n", payload.length());
            return false;
        }
        
        // Validate JSON before parsing
        if (!isValidJSON(payload)) {
            return false;
        }
        
        // Parse JSON to check for source and AI values
        Json::Value json_data;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream iss(payload);
        
        if (!Json::parseFromStream(builder, iss, &json_data, &errors)) {
            dbg_printf("JSON parse error: %s\n", errors.c_str());
            return false;
        }
        
        // If skip_similar_values is enabled and we have source, check for significant changes
        if (skip_similar_values && json_data.isMember("source") && json_data["source"].isString()) {
            std::string source = json_data["source"].asString();
            auto values = extractAIValues(json_data);
            
            if (!values.empty()) {
                if (!hasSignificantChange(source, values)) {
                    dbg_printf("Skipping message from '%s' - values not significantly different\n", 
                               source.c_str());
                    return true;  // Return true as we're intentionally skipping
                }
                
                // Update cache with new values
                updateValueCache(source, values);
            }
        }
        
        // Save to database (original logic)
        MYSQL* conn = connect();
        if (!conn) return false;
        
        char* escaped_payload = new char[payload.length() * 2 + 1];
        mysql_real_escape_string(conn, escaped_payload, payload.c_str(), payload.length());
        
        std::string check_query = "SELECT id FROM cle_incoming_messages WHERE protocol = '" + 
                                  protocol + "' AND payload = '" + escaped_payload + "'";
        
        bool exists = false;
        unsigned long existing_id = 0;
        
        if (mysql_query(conn, check_query.c_str())) {
            err_printf("Failed to check existing message: %s\n", mysql_error(conn));
            delete[] escaped_payload;
            mysql_close(conn);
            return false;
        }
        
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            if (mysql_num_rows(result) > 0) {
                exists = true;
                MYSQL_ROW row = mysql_fetch_row(result);
                if (row && row[0]) {
                    existing_id = strtoul(row[0], NULL, 10);
                }
            }
            mysql_free_result(result);
        }
        
        bool success = true;
        if (exists) {
            std::string update_query = "UPDATE cle_incoming_messages SET received_at = NOW() WHERE id = " + 
                                       std::to_string(existing_id);
            if (mysql_query(conn, update_query.c_str())) {
                err_printf("Failed to update existing message: %s\n", mysql_error(conn));
                success = false;
            } else {
                dbg_printf("✓ Updated existing message (id=%lu)\n", existing_id);
            }
        } else {
            std::string insert_query = "INSERT INTO cle_incoming_messages (protocol, payload, processed, received_at) "
                                       "VALUES ('" + protocol + "', '" + escaped_payload + "', 0, NOW())";
            if (mysql_query(conn, insert_query.c_str())) {
                err_printf("Failed to insert message: %s\n", mysql_error(conn));
                success = false;
            } else {
                dbg_printf("✓ Inserted new message\n");
            }
            
            // Keep only the last 30 messages
            std::string delete_old_query = 
                "DELETE FROM cle_incoming_messages "
                "WHERE id NOT IN ("
                "  SELECT id FROM ("
                "    SELECT id FROM cle_incoming_messages "
                "    ORDER BY received_at DESC "
                "    LIMIT 30"
                "  ) AS temp"
                ")";
            mysql_query(conn, delete_old_query.c_str());
        }
        
        delete[] escaped_payload;
        mysql_close(conn);
        return success;
    }
    
    /**
     * @brief Save message with forced save (bypasses value deduplication)
     */
    bool save_incoming_message_force(const std::string& protocol, const std::string& payload) {
        return save_incoming_message(protocol, payload, false);
    }

    /**
     * @brief Clear all records from mqtt_publisher_status table
     */
    void clearPublisherStatusTable() {
        MYSQL* conn = connect();
        if (!conn) return;
        
        std::string query = "DELETE FROM mqtt_publisher_status";
        
        if (mysql_query(conn, query.c_str())) {
            err_printf("clearPublisherStatusTable failed: %s\n", mysql_error(conn));
        } else {
            dbg_printf("✓ Cleared mqtt_publisher_status table\n");
        }
        
        mysql_close(conn);
    }
    
    /**
     * @brief Fetch MQTT configuration from database
     * @return MQTTConfig structure with all settings
     */
    MQTTConfig fetchMQTTConfig() {
        MQTTConfig mqtt_conf;
        MYSQL* conn = connect();
        if (!conn) return mqtt_conf;
    
        std::string query = "SELECT enable, broker, port, client_id, login, username, password, "
                            "tls, qos, topic, connection, broker_type, aws_endpoint, aws_region, "
                            "aws_thing_name, aws_client_cert, aws_private_key, aws_ca_cert, "
                            // ----- NEW: Azure columns -----
                            "azure_iot_hostname, azure_device_id, azure_sas_token, "
                            "azure_eventgrid_namespace, azure_eventgrid_client_id, "
                            "azure_eventgrid_client_cert, azure_eventgrid_private_key, azure_eventgrid_ca_cert "
                            "FROM mqtt_sub_conf WHERE enable = 1 LIMIT 1;";
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchMQTTConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return mqtt_conf;
        }
    
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                // Index mapping (0‑17 are same as before)
                mqtt_conf.enable           = row[0] ? atoi(row[0]) : 0;
                mqtt_conf.broker           = row[1] ? row[1] : "localhost";
                mqtt_conf.port             = row[2] ? atoi(row[2]) : 1883;
                mqtt_conf.client_id        = row[3] ? row[3] : "mqtt_subscriber";
                mqtt_conf.login            = row[4] ? atoi(row[4]) : 0;
                mqtt_conf.username         = row[5] ? row[5] : "";
                mqtt_conf.password         = row[6] ? row[6] : "";
                mqtt_conf.tls              = row[7] ? atoi(row[7]) : 0;
                mqtt_conf.qos              = row[8] ? atoi(row[8]) : 1;
                mqtt_conf.topic            = row[9] ? row[9] : "mqtt_topic";
                // mqtt_conf.connection       = row[10] ? atoi(row[10]) : 0;
                mqtt_conf.broker_type      = row[11] ? row[11] : "general";
                mqtt_conf.aws_endpoint     = row[12] ? row[12] : "";
                mqtt_conf.aws_region       = row[13] ? row[13] : "";
                mqtt_conf.aws_thing_name   = row[14] ? row[14] : "";
                mqtt_conf.aws_client_cert  = row[15] ? row[15] : "";
                mqtt_conf.aws_private_key  = row[16] ? row[16] : "";
                mqtt_conf.aws_ca_cert      = row[17] ? row[17] : "";
                // ----- NEW: assign Azure fields -----
                mqtt_conf.azure_iot_hostname           = row[18] ? row[18] : "";
                mqtt_conf.azure_device_id              = row[19] ? row[19] : "";
                mqtt_conf.azure_sas_token              = row[20] ? row[20] : "";
                mqtt_conf.azure_eventgrid_namespace    = row[21] ? row[21] : "";
                mqtt_conf.azure_eventgrid_client_id    = row[22] ? row[22] : "";
                mqtt_conf.azure_eventgrid_client_cert  = row[23] ? row[23] : "";
                mqtt_conf.azure_eventgrid_private_key  = row[24] ? row[24] : "";
                mqtt_conf.azure_eventgrid_ca_cert      = row[25] ? row[25] : "";
            }
            mysql_free_result(result);
        }
        mysql_close(conn);
        return mqtt_conf;
    }
    
    
    /**
     * @brief Load analog output configuration from the database and reset output
     *        values if any channel's mapping has changed.
     *
     * This function reads the first 4 rows from the `analog_output` table,
     * compares them with the current configuration, and for any channel where
     * source_method, mapping_protocol, mapping_device, or selected_input differs,
     * it sets that channel's set_value to 0 in the database.
     */
    void reloadAnalogOutputConfig() {
        // 1. Save current configuration for comparison
        AnalogOutputConfig oldConfig = g_analogOutputConfig;
    
        // 2. Connect to database
        MYSQL* conn = connect();
        if (!conn) return;
    
        // 3. Initialize new config with safe defaults
        AnalogOutputConfig newConfig;
        for (int i = 0; i < MAX_ANALOG_CHANNELS; ++i) {
            newConfig.source[i] = 0;
            newConfig.mapping_protocol[i] = 0;
            newConfig.mapping_device[i] = "0.0.0.0";
            newConfig.selected_input[i] = 0;
        }
    
        // 4. Query the database for the first MAX_ANALOG_CHANNELS rows
        std::string query = "SELECT id, source, mapping_protocol, mapping_device, selected_input "
                            "FROM analog_output ORDER BY id ASC LIMIT " +
                            std::to_string(MAX_ANALOG_CHANNELS);
        if (mysql_query(conn, query.c_str())) {
            // err_printf("reloadAnalogOutputConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return;
        }
    
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result))) {
                int id = row[0] ? atoi(row[0]) : 0;
                if (id < 1 || id > MAX_ANALOG_CHANNELS) continue;
                int idx = id - 1;
    
                // Fill newConfig with DB values
                newConfig.source[idx]    = (row[1] != NULL) ? atoi(row[1]) : 0;
                newConfig.mapping_protocol[idx] = (row[2] != NULL) ? atoi(row[2]) : 0;
                newConfig.mapping_device[idx]   = (row[3] && strlen(row[3]) > 0) ? row[3] : "0.0.0.0";
                newConfig.selected_input[idx]   = (row[4] != NULL) ? atoi(row[4]) : 0;
    
                dbg_printf("AO%d config: source_method=%d, protocol=%d, device='%s', selected_input=%d\n",
                           id, newConfig.source[idx],
                           newConfig.mapping_protocol[idx],
                           newConfig.mapping_device[idx].c_str(),
                           newConfig.selected_input[idx]);
            }
            mysql_free_result(result);
        }
    
        // 5. Compare new config with old and reset set_value for changed channels
        bool anyChange = false;
        for (int idx = 0; idx < MAX_ANALOG_CHANNELS; ++idx) {
            int channelId = idx + 1;
            bool changed = false;
            
            bool configChanged = (oldConfig.source[idx]           != newConfig.source[idx] ||
                                  oldConfig.mapping_protocol[idx] != newConfig.mapping_protocol[idx] ||
                                  oldConfig.mapping_device[idx]   != newConfig.mapping_device[idx] ||
                                  oldConfig.selected_input[idx]   != newConfig.selected_input[idx]);
            if (configChanged && 
                newConfig.source[idx] == METHOD_MAPPING &&
                newConfig.mapping_protocol[idx] == METHOD_MAPPING_MQTT) {
                    changed = true;
            }
            
            if (changed) {
                // Reset the output value to 0 for this channel
                char updateQuery[128];
                snprintf(updateQuery, sizeof(updateQuery),
                         "UPDATE analog_output SET set_value = 0 WHERE id = %d", channelId);
                if (mysql_query(conn, updateQuery)) {
                   // err_printf("Failed to reset set_value for AO%d: %s\n", channelId, mysql_error(conn));
                } else {
                    dbg_printf("🔄 Reset set_value to 0 for AO%d (configuration changed)\n", channelId);
                    anyChange = true;
                }
            }
        }
    
        // 6. Apply the new configuration globally
        g_analogOutputConfig = newConfig;
    
        if (!anyChange) {
            dbg_printf("ℹ️  Analog output configuration unchanged, no reset needed.\n");
        }
    
        mysql_close(conn);
    } 
#if 0    
    void reloadAnalogOutputConfig() {
        MYSQL* conn = connect();
        if (!conn) return;

        // Initialize defaults
        for (int i = 0; i < MAX_ANALOG_CHANNELS; ++i) {
            g_analogOutputConfig.source[i] = 0;
            g_analogOutputConfig.mapping_protocol[i] = 0;
            g_analogOutputConfig.mapping_device[i] = "0.0.0.0";
            g_analogOutputConfig.selected_input[i] = 0;
        }

        std::string query = "SELECT id, source, mapping_protocol, mapping_device, selected_input "
                            "FROM analog_output ORDER BY id ASC LIMIT 4";
        if (mysql_query(conn, query.c_str())) {
            //err_printf("reloadAnalogOutputConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return;
        }

        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result))) {
                int id = row[0] ? atoi(row[0]) : 0;
                if (id < 1 || id > MAX_ANALOG_CHANNELS) continue;
                int idx = id - 1;
                g_analogOutputConfig.source[idx] = (row[1] != NULL) ? atoi(row[1]) : 0;
                g_analogOutputConfig.mapping_protocol[idx] = (row[2] != NULL) ? atoi(row[2]) : 0;
                if (row[3] && strlen(row[3]) > 0)
                    g_analogOutputConfig.mapping_device[idx] = row[3];
                else
                    g_analogOutputConfig.mapping_device[idx] = "0.0.0.0";
                
                g_analogOutputConfig.selected_input[idx] = (row[4] != NULL) ? atoi(row[4]) : 0;

                dbg_printf("AO%d config: source_method=%d, protocol=%d, device='%s', selected_input=%d,\n",
                           id, g_analogOutputConfig.source[idx],
                           g_analogOutputConfig.mapping_protocol[idx],
                           g_analogOutputConfig.mapping_device[idx].c_str(),
                           g_analogOutputConfig.selected_input[idx]
                           );
            }
            mysql_free_result(result);
        }

        mysql_close(conn);
    }
#endif
    /**
     * @brief Update MQTT output bitmask in connection_status table
     * @param outputBitmask 8-bit value for output connection status
     * @return true on success, false on failure
     */
    bool update_mqtt_connection_bitmask(uint32_t outputBitmask) {
        MYSQL* conn = connect();
        if (!conn) return false;
        
        // Only use lower 8 bits for 8 relays
        outputBitmask &= 0xFF;
        
        // Read current TCP and DDS bitmasks
        uint32_t tcp_bitmask = 0;
        uint32_t dds_bitmask = 0;
        uint32_t opcua_bitmask = 0;
        const char* read_query = "SELECT tcp_bitmask, dds_bitmask, opcua_bitmask FROM connection_status WHERE id = 1";
        
        if (mysql_query(conn, read_query) != 0) {
            //err_printf("Failed to read TCP/DDS bitmasks: %s\n", mysql_error(conn));
        } else {
            MYSQL_RES* result = mysql_store_result(conn);
            if (result) {
                MYSQL_ROW row = mysql_fetch_row(result);
                if (row) {
                    if (row[0]) tcp_bitmask = (uint32_t)atoi(row[0]);
                    if (row[1]) dds_bitmask = (uint32_t)atoi(row[1]);
                    if (row[2]) opcua_bitmask = (uint32_t)atoi(row[2]);
                }
                mysql_free_result(result);
            }
        }
        
        // Calculate overall_bitmask as OR of all three
        uint32_t overall_bitmask = tcp_bitmask | outputBitmask | dds_bitmask | opcua_bitmask;
        
        // Update the database
        char update_query[512];
        snprintf(update_query, sizeof(update_query), 
                 "UPDATE connection_status SET mqtt_bitmask = %u, overall_bitmask = %u WHERE id = 1",
                 outputBitmask, overall_bitmask);
        
        if (mysql_query(conn, update_query) != 0) {
            //err_printf("Failed to update mqtt_bitmask: %s\n", mysql_error(conn));
            mysql_close(conn);
            return false;
        }
        
        dbg_printf("MQTT bitmask updated: output bits 0x%02X\n", outputBitmask);
        
        mysql_close(conn);
        return true;
    }
    
    /**
     * @brief Update or insert publisher status in database
     * @param publisherName Name/IP of the publisher
     * @param portStatusBin Binary string of port status (e.g., "10101010001...")
     * @param mappingMaskBin Binary string of mapping mask (e.g., "101011111...")
     * @param topic MQTT topic
     * 
     * This function now dynamically handles publishers with variable numbers of channels.
     * It calculates the actual channel count from the mapping mask string (length)
     */
    void update_publisher_status(const std::string& publisherName, 
                           const std::string& portStatusBin,
                           const std::string& mappingMaskBin, 
                           const std::string& topic) {
        MYSQL* conn = connect();
        if (!conn) return;
        
        auto now = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        struct tm* local_time = std::localtime(&now_time);
        
        char time_buffer[64];
        strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", local_time);
        
        // Calculate the actual number of channels from the mask string length
        int channel_count = mappingMaskBin.length();
        
        // Convert binary strings to uint32_t for backward compatibility with existing columns
        uint32_t portStatus = 0;
        uint32_t mappingMask = 0;
        
        if (channel_count > 0 && channel_count <= 32) {
            portStatus = std::stoul(portStatusBin, nullptr, 2);
            mappingMask = std::stoul(mappingMaskBin, nullptr, 2);
        }
        
        // Debug output
        dbg_printf("=== Publisher Status Update ===\n");
        dbg_printf("Publisher: %s\n", publisherName.c_str());
        dbg_printf("Channel count: %d\n", channel_count);
        dbg_printf("Mapping Mask (bin): %s\n", mappingMaskBin.c_str());
        dbg_printf("Port Status (bin): %s\n", portStatusBin.c_str());
        dbg_printf("================================\n");
        
        char escaped_publisher[255];
        char escaped_topic[255];
        char escaped_port_bin[1024];
        char escaped_mask_bin[1024];
        char escaped_time[64];
        
        mysql_real_escape_string(conn, escaped_publisher, publisherName.c_str(), publisherName.length());
        mysql_real_escape_string(conn, escaped_topic, topic.c_str(), topic.length());
        mysql_real_escape_string(conn, escaped_port_bin, portStatusBin.c_str(), portStatusBin.length());
        mysql_real_escape_string(conn, escaped_mask_bin, mappingMaskBin.c_str(), mappingMaskBin.length());
        mysql_real_escape_string(conn, escaped_time, time_buffer, strlen(time_buffer));
        
        // Add channel_count to the update query
        // insert a new MQTT publisher status record, If the record already exists, update it instead
        std::string query = "INSERT INTO mqtt_publisher_status "
                            "(publisher_name, topic, port_status, mapping_mask, status, "
                            "last_seen, messages_received, last_port_status_bin, "
                            "last_mapping_mask_bin, first_seen, channel_count) "
                            "VALUES ('" + std::string(escaped_publisher) + "', '" + 
                            std::string(escaped_topic) + "', " +
                            std::to_string(portStatus) + ", " + std::to_string(mappingMask) +
                            ", 'online', '" + std::string(escaped_time) + "', 1, '" + 
                            std::string(escaped_port_bin) + "', '" + std::string(escaped_mask_bin) + 
                            "', '" + std::string(escaped_time) + "', " + std::to_string(channel_count) + ") "
                            "ON DUPLICATE KEY UPDATE "
                            "port_status = " + std::to_string(portStatus) +
                            ", mapping_mask = " + std::to_string(mappingMask) +
                            ", status = 'online', "
                            "last_seen = '" + std::string(escaped_time) + "', "
                            "messages_received = messages_received + 1, "
                            "last_port_status_bin = '" + std::string(escaped_port_bin) +
                            "', last_mapping_mask_bin = '" + std::string(escaped_mask_bin) +
                            "', channel_count = " + std::to_string(channel_count);
        
        if (mysql_query(conn, query.c_str())) {
            //err_printf("update_publisher_status failed: %s\n", mysql_error(conn));
        } else {
            dbg_printf("✓ Updated publisher status for %s (channels: %d, binary length: %zu)\n", 
                       publisherName.c_str(), channel_count, portStatusBin.length());
        }
        
        mysql_close(conn);
    }
    
    /**
     * @brief Mark a publisher as offline in the database
     * @param publisherName Name/IP of the publisher
     * @param status Status string (e.g., "stale", "offline")
     */
    void markPublisherOffline(const std::string& publisherName, const std::string& status) {
        MYSQL* conn = connect();
        if (!conn) return;
        
        auto now = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        struct tm* local_time = std::localtime(&now_time);
        
        char time_buffer[64];
        strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", local_time);
        
        char escaped_publisher[255];
        char escaped_time[64];
        char escaped_status[32];
        
        mysql_real_escape_string(conn, escaped_publisher, publisherName.c_str(), publisherName.length());
        mysql_real_escape_string(conn, escaped_time, time_buffer, strlen(time_buffer));
        mysql_real_escape_string(conn, escaped_status, status.c_str(), status.length());
        
        std::string query = "UPDATE mqtt_publisher_status SET status = '" + std::string(escaped_status) +
                           "', last_seen = '" + std::string(escaped_time) + 
                           "' WHERE publisher_name = '" + std::string(escaped_publisher) + "'";
        
        if (mysql_query(conn, query.c_str())) {
            //err_printf("markPublisherOffline failed: %s\n", mysql_error(conn));
        } else {
            dbg_printf("⚠️ Marked publisher %s as %s at %s\n", publisherName.c_str(), status.c_str(), time_buffer);
        }
        
        mysql_close(conn);
    }
    
    
    /**
     * @brief Apply analog output changes based on parsed input data with configuration filtering
     * @param source       Source IP/name of the publisher (used for permission checks)
     * @param analogValues Map of input channel ID (1..4) → requested double value
     * @param mask         Binary mask string (e.g., "0101") where bit index 0 = AI1, 1 = AI2, etc.
     *                     '1' means the corresponding input channel is present in the message.
     * @param db           DatabaseManager reference for logging and database operations
     *
     * The function:
     *   1. Checks if each analog output (1..4) is allowed to be controlled from this source
     *      via should_control_analog_mqtt().
     *   2. Maps the output to an input channel using g_analogOutputConfig.selected_input[].
     *   3. If the corresponding bit in the mask is set to '1', it looks up the value in
     *      analogValues using the input channel as the key.
     *   4. Updates the analog_output table (set_value) for that output ID.
     *   5. Logs the change in event_log and trims old entries.
     *
     * Outputs with no permission, no mask bit, or missing value are skipped.
     */
    void apply_analog_changes_filtered(const std::string& source, 
                                     std::map<int, double> analogValues,
                                     const std::string& mask) {
        MYSQL* conn = connect();
        if (!conn) return;
        
        dbg_printf("\n  🔧 Processing Analog value with configuration filtering...\n");
        
        // bool anyUpdate = false;
        char query[256];
        
        // Store previous values for each channel (index 0 = channel 1, etc.)
        static double previousValues[MAX_ANALOGS] = {0.0};
        static bool initialized[MAX_ANALOGS] = {false};
        static time_t lastLogTime[MAX_ANALOGS] = {0};
        
        time_t currentTime = time(nullptr);
        
        for (int outputIdx = 0; outputIdx < MAX_ANALOGS; ++outputIdx) {
            // Check if this relay should be controlled by MQTT from this source
            if (!should_control_analog_mqtt(outputIdx, source, mask)) {
                dbg_printf("     ⏭️  SKIPPING Relay %d (apply_analog_changes_filtered returned false)\n", outputIdx + 1);
                continue;
            }
            
            // Step 2: Get which input channel (1..4) is mapped to this output
            int inputBit = g_analogOutputConfig.selected_input[outputIdx];
            
            // Step 3: Check if this inputBit is set in the mask string
            // mask is like "0101" where index 0 = AI1, index 1 = AI2, etc.
            
            // the below already checked in should_control_analog_mqtt()
            // if (inputBit < 1 || inputBit > 4) {
            //     dbg_printf("     ⏭️  SKIPPING Analog %d (invalid inputBit: %d)\n", outputIdx + 1, inputBit);
            //     continue;
            // }
            // 
            // int maskIndex = inputBit - 1;  // 0-based index in mask string
            // if (maskIndex >= (int)mask.length() || mask[maskIndex] != '1') {
            //     dbg_printf("     ⏭️  SKIPPING Analog %d (input %d not set in mask)\n", outputIdx + 1, inputBit);
            //     continue;
            // }
            
            // Step 4: Get the value from analogValues map using inputBit as key
            auto it = analogValues.find(inputBit);
            if (it == analogValues.end()) {
                dbg_printf("     ⏭️  SKIPPING Analog %d (no value for input %d)\n", outputIdx + 1, inputBit);
                continue;
            }
            double newValue = it->second;
            
            // Get the current previous value for this channel
            double currentValue = previousValues[outputIdx];
            
            // Step 5: Build the UPDATE query string
            snprintf(query, sizeof(query),
                     "UPDATE analog_output SET set_value = %.4f WHERE id = %d",
                     newValue, outputIdx + 1);
            
            // Step 6: Perform the update
            if (mysql_query(conn, query) != 0) {
                //err_printf("Failed to update analog output %d: %s\n", outputIdx + 1, mysql_error(conn));
                continue;
            }
            
            dbg_printf("     ✅ Analog %d set to %.4f (from input %d)\n", outputIdx + 1, newValue, inputBit);
            //anyUpdate = true;
            
            // Log the change only if:
            // 1. Channel is initialized
            // 2. Value changed by more than 0.1
            // 3. At least 5 seconds have passed since last log for this channel
            double changeAmount = fabs(newValue - currentValue);
            bool significantChange = changeAmount > 0.1;
            bool timeElapsed = (currentTime - lastLogTime[outputIdx]) >= 5;
            char logMessage[512];
            
            if (initialized[outputIdx] && significantChange && timeElapsed) {
                
                snprintf(logMessage, sizeof(logMessage),
                         "Analog output %d set to %.3f via MQTT (source: %s)",
                         outputIdx + 1, newValue, source.c_str());
                
                std::string query_log = "INSERT INTO event_log (log_text) VALUES ('" + std::string(logMessage) + "')";
                
                std::string query_delete = "DELETE FROM event_log WHERE id NOT IN "
                                "(SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a)";
                
                mysql_query(conn, query_log.c_str());
                mysql_query(conn, query_delete.c_str());
                
                // Update last log time for this channel
                lastLogTime[outputIdx] = currentTime;
            }
            
            // Update the stored previous value for this channel
            previousValues[outputIdx] = newValue;
            initialized[outputIdx] = true;
        }
        
        // if (!anyUpdate) {
        //     dbg_printf("  ℹ️  No analog outputs were updated (no matching values or permissions)\n");
        // }
        
        mysql_close(conn);
    }
};

// ============================================================================
// Analog Output CONFIGURATION FILTERING
// ============================================================================

/**
 * @brief Check if an analog output should be controlled by this MQTT source
 * @param outputId 1-based output ID (1..4)
 * @param source Source IP/name from the message
 * @return true if allowed, false otherwise
 */
bool should_control_analog_mqtt(int outputId, 
                                const std::string& source,
                                const std::string& mask) {
    if (outputId < 0 || outputId >= MAX_ANALOG_CHANNELS) return false;
    int idx = outputId;

    // Check source_method and mapping_protocol
    if (g_analogOutputConfig.source[idx] != METHOD_MAPPING) {
        dbg_printf("AO%d: source_method=%d (not %d) - REJECTED\n",
                   outputId, g_analogOutputConfig.source[idx], METHOD_MAPPING);
        return false;
    }
    if (g_analogOutputConfig.mapping_protocol[idx] != METHOD_MAPPING_MQTT) {
        dbg_printf("AO%d: mapping_protocol=%d (not %d) - REJECTED\n",
                   outputId, g_analogOutputConfig.mapping_protocol[idx], METHOD_MAPPING_MQTT);
        return false;
    }
    
    // Check selected_input validity
    int inputBit = g_analogOutputConfig.selected_input[idx];
    dbg_printf("  [DEBUG] selected_input=%d (INPUT%d)\n", inputBit, inputBit + 1);
    
    if (inputBit < 0 || inputBit >= 32) {
        dbg_printf("  Analog Output %d: SKIPPED - invalid selected_input=%d\n", idx + 1, inputBit);
        dbg_printf("  [DEBUG] Analog Output %d rejected: inputBit out of range (0-31)\n", idx + 1);
        return false;
    }
    
    // Add detailed mask debugging
    dbg_printf("  [DEBUG] Mask check - inputBit=%d, mask.size()=%zu\n", inputBit, mask.size());
    if (inputBit < (int)mask.size()) {
        dbg_printf("  [DEBUG] mask[%d]='%c' (ASCII: %d)\n", inputBit, mask[inputBit], (int)mask[inputBit]);
    } else {
        dbg_printf("  [DEBUG] inputBit %d >= mask.size() %zu\n", inputBit, mask.size());
    }
    
    // Check mask and status availability
    if (inputBit >= (int)mask.size() || mask[inputBit] == '0') {
        dbg_printf("  Analog Output %d (mapped to INPUT%d): SKIPPED - mask bit is 0 or out of range (mask[%d]='%c')\n", 
                  idx + 1, inputBit + 1, inputBit, 
                  inputBit < (int)mask.size() ? mask[inputBit] : '?');
        dbg_printf("  [DEBUG] Relay %d rejected: mask condition failed\n", idx + 1);
        return false;
    }

    const std::string& device = g_analogOutputConfig.mapping_device[idx];
    // Wildcard allows any source
    if (device == "0.0.0.0" || device.empty()) {
        dbg_printf("AO%d: wildcard device - ALLOWED\n", outputId);
        return true;
    }

    bool allowed = (source == device);
    dbg_printf("AO%d: device='%s', source='%s' - %s\n",
               outputId, device.c_str(), source.c_str(), allowed ? "ALLOWED" : "REJECTED");
    return allowed;
}

// ============================================================================
// MESSAGE PARSING FUNCTIONS
// ============================================================================

/**
 * @brief Simple JSON validation
 * @param str String to validate as JSON
 * @return true if valid JSON, false otherwise
 */
#if 0 
bool isValidJSON(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");  //Remove leading whitespace
    if (start == std::string::npos) return false;
    
    size_t end = str.find_last_not_of(" \t\n\r");  //Remove trailing whitespace
    std::string trimmed = str.substr(start, end - start + 1);
    
    //Check the first and last characters
    if ((trimmed[0] == '{' && trimmed[trimmed.length() - 1] == '}') ||
        (trimmed[0] == '[' && trimmed[trimmed.length() - 1] == ']')) {
        
        int brace_count = 0;
        int bracket_count = 0;
        bool in_string = false;
        bool escape = false;
        
        for (size_t i = 0; i < trimmed.length(); i++) {
            char c = trimmed[i];
            
            if (escape) {
                escape = false;
                continue;
            }
            
            if (c == '\\') {
                escape = true;
                continue;
            }
            
            if (c == '"' && !escape) {
                in_string = !in_string;
                continue;
            }
            
            if (!in_string) {
                if (c == '{') brace_count++;
                else if (c == '}') brace_count--;
                else if (c == '[') bracket_count++;
                else if (c == ']') bracket_count--;
                
                if (brace_count < 0 || bracket_count < 0) return false;
            }
        }
        
        return (brace_count == 0 && bracket_count == 0);
    }
    
    return false;
}
#endif


bool isValidJSON(const std::string& str)
{
    Json::CharReaderBuilder builder;
    Json::Value root;
    std::string errors;

    std::istringstream iss(str);

    return Json::parseFromStream(builder, iss, &root, &errors);
}

// ============================================================================
// MESSAGE PARSER CLASS
// ============================================================================

/**
 * @class MessageParser
 * @brief Parses MQTT messages in JSON format
 */
class MessageParser {
public:
     struct ParsedMessage {
        std::string source;                 // IP or device identifier
        std::string status;                 // Bitmask of active channels (e.g., "0101")
        std::string mask;                   // Same as status for analog messages
        std::map<int, double> analogValues; // key: 1..4, value: numeric value
        bool isValid;                       // true if parsing succeeded
        std::string messageType;            // e.g., "analog_data", "missing_source", etc.
        Json::Value rawData;                // optional: keep full JSON for debugging

        ParsedMessage() : isValid(false), messageType("unknown") {}
    };
    
    /**
     * @brief Parse an MQTT message payload in JSON format
     * @param payload Raw message payload string (must be JSON)
     * @return ParsedMessage structure with extracted data
     */
    static ParsedMessage parse(const std::string& payload) {
        ParsedMessage result;
        result.isValid = false;
        
        // Merge the step 1 & 2
        // 1. Validate JSON syntax
        // if (!isValidJSON(payload)) {
        //     result.messageType = "invalid_json";
        //     return result;
        // }
        
        // 2. Parse JSON
        Json::Value root;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream iss(payload);

        if (!Json::parseFromStream(builder, iss, &root, &errors)) {
            result.messageType = "parse_error";
            return result;
        }
        
        // 3. Enforce strict key set (only source, AI1..AI4 allowed)
        if (!hasOnlyAllowedKeys(root)) {
            result.messageType = "extra_keys";
            return result;
        }
        
        // 4. Check for mandatory "source" (string)
        if (!root.isMember("source") || !root["source"].isString()) {
            result.messageType = "missing_source";
            return result;
        }
        result.source = root["source"].asString();
        
        // 5. Extract analog values and build status/mask
        bool hasAnyAI = false;
        int bitMask = 0;   // bit0 = AI1, bit1 = AI2, bit2 = AI3, bit3 = AI4
        const char* aiKeys[] = {"AI1", "AI2", "AI3", "AI4"};

        for (int i = 0; i < 4; ++i) {
            const char* key = aiKeys[i];
            if (root.isMember(key)) {
                double val = 0.0;
                bool ok = false;

                if (root[key].isNumeric()) {
                    val = root[key].asDouble();
                    ok = true;
                } else if (root[key].isString()) {
                    std::string strVal = root[key].asString();
                    if (isNumericString(strVal)) {
                        val = std::stod(strVal);
                        ok = true;
                    }
                }

                if (!ok) {
                    result.messageType = "non_numeric_ai";
                    return result;
                }

                // Store the value
                int channelId = i + 1;  // 1..4
                result.analogValues[channelId] = val;

                // Set the corresponding bit
                bitMask |= (1 << i);    // bit i (0-based) -> AI(i+1)
                hasAnyAI = true;
            }
        }
        
        // 6. Require at least one AI field
        if (!hasAnyAI) {
            result.messageType = "missing_ai";
            return result;
        }
        
        // 7. Build status and mask strings (4-bit, LSB = AI1)
        //    Example: AI1 and AI3 present -> bitMask = 0b1010 -> "1010"
        //    We'll generate a string of length 4, characters '0'/'1'
        std::string bits;
        for (int i = 0; i <= 3; ++i) {   // from LSB (AI1) to MSB (AI4) 
            bits += (bitMask & (1 << i)) ? '1' : '0';
        }
        result.status = bits;
        result.mask   = bits;   // same as status for analog

        // 8. All checks passed
        result.isValid = true;
        result.messageType = "analog_data";
        result.rawData = root;   // store full JSON (optional)

        return result;
    }
    
     /**
     * @brief Parse and save message to database using provided DatabaseManager
     * @param db DatabaseManager reference for saving messages
     * @param protocol Protocol type (e.g., "MQTT", "DDS")
     * @param payload Raw message payload string
     * @return ParsedMessage structure with extracted data
     */
    static ParsedMessage parseAndSave(DatabaseManager& db, const std::string& protocol, const std::string& payload) {
        // Save to database first
        db.save_incoming_message(protocol, payload);
        
        // Then parse and return
        return parse(payload);
    }
    
private:    
    // Helper: check if a JSON object contains only allowed keys
    static bool hasOnlyAllowedKeys(const Json::Value& root) {
        static const std::set<std::string> allowed = {"source", "AI1", "AI2", "AI3", "AI4"};
        for (const auto& key : root.getMemberNames()) {
            if (allowed.find(key) == allowed.end()) {
                return false;
            }
        }
        return true;
    }
    
    // Helper: check if a string represents a valid number (with optional decimal)
    static bool isNumericString(const std::string& s) {
        if (s.empty()) return false;
        bool hasDot = false;
        for (size_t i = 0; i < s.size(); ++i) {
            char c = s[i];
            if (c == '.') {
                if (hasDot) return false;   // more than one dot
                hasDot = true;
            } else if (!std::isdigit(static_cast<unsigned char>(c))) {
                return false;
            }
        }
        return true;   // allow integers or decimals (no sign)
    }
};

// ============================================================================
// PUBLISHER TRACKING CLASS
// ============================================================================

/**
 * @class PublisherTracker
 * @brief Tracks discovered publishers and updates connection status in database
 */
class PublisherTracker {
private:
    std::set<std::string> discoveredPublishers;
    std::map<std::string, std::chrono::steady_clock::time_point> publisherLastSeen;
    std::mutex trackerMutex;
    DatabaseManager& db;
    
    /**
     * @brief Calculate which output bits should be set based on active publishers and relay configuration
     * @param now Current time for staleness check
     * @return 24-bit mask with output bits (bits 23-12) set according to active publishers
     */
    uint32_t calculateOutputBitmask(const std::chrono::steady_clock::time_point& now) {
        uint32_t output_bitmask = 0;
        auto stale_threshold = std::chrono::seconds(STALE_THRESHOLD_SECONDS);
        
        // Determine which bits need to be set based on publisher status
        for (int i = 0; i < MAX_ANALOGS; i++) {
            // Only consider relays mapped via MQTT
            if (!(g_analogOutputConfig.source[i] == METHOD_MAPPING && 
                  g_analogOutputConfig.mapping_protocol[i] == METHOD_MAPPING_MQTT)) {
                continue;
            }
            
            if (g_analogOutputConfig.mapping_device[i] == "0.0.0.0" || g_analogOutputConfig.mapping_device[i].empty()) {
                // Wildcard mapping: set bit if there are ANY active publishers
                if (!discoveredPublishers.empty()) {
                    set_bit(&output_bitmask,  i);
                    dbg_printf("Relay %d (wildcard): Active publishers exist, will SET bit %d\n", i, i);
                }
            } else {
                // Specific publisher mapping
                std::string publisher_name = g_analogOutputConfig.mapping_device[i];
                
                // Check if this specific publisher is still active
                bool is_publisher_active = false;
                auto it = publisherLastSeen.find(publisher_name);
                if (it != publisherLastSeen.end()) {
                    if (now - it->second <= stale_threshold) {
                        is_publisher_active = true;
                    }
                }
                
                if (is_publisher_active) {
                    set_bit(&output_bitmask, i);
                    dbg_printf("Relay %d (mapped to %s): Publisher is active, will SET bit %d\n", i, publisher_name.c_str(), i);
                }
            }
        }
        
        return output_bitmask;
    }
    
public:
    PublisherTracker(DatabaseManager& database) : db(database) {}
    
    /**
     * @brief Update or add a publisher to the tracking list
     * @param publisherName Name/IP of the publisher
     */
    void updatePublisher(const std::string& publisherName) {
        std::lock_guard<std::mutex> lock(trackerMutex);
        auto now = std::chrono::steady_clock::now();
        
        if (discoveredPublishers.find(publisherName) == discoveredPublishers.end()) {
            discoveredPublishers.insert(publisherName);
            dbg_printf("🆕 NEW PUBLISHER DISCOVERED: %s (Total: %zu)\n",
                       publisherName.c_str(), discoveredPublishers.size());
            printStatus();
        }
        
        publisherLastSeen[publisherName] = now;
    }
    
    /**
     * @brief Check for stale publishers and update connection bitmask in database
     */
    void checkStalePublishers() {
        std::lock_guard<std::mutex> lock(trackerMutex);
        auto now = std::chrono::steady_clock::now();
        auto stale_threshold = std::chrono::seconds(STALE_THRESHOLD_SECONDS);
        std::vector<std::string> stalePublishers;
        
        // First identify stale publishers
        for (const auto& pair : publisherLastSeen) {
            if (now - pair.second > stale_threshold) {
                stalePublishers.push_back(pair.first);
            }
        }
        
        // Process each stale publisher
        if (!stalePublishers.empty()) {
            for (const auto& stale : stalePublishers) {
                db.markPublisherOffline(stale, "stale");
                discoveredPublishers.erase(stale);
                publisherLastSeen.erase(stale);
                dbg_printf("🗑️ Publisher %s removed (stale)\n", stale.c_str());
            }
        }
        
        // Calculate output bitmask based on current active publishers
        uint32_t output_bitmask = calculateOutputBitmask(now);
        
        // Update the mqtt_bitmask in connection_status table
        if (db.update_mqtt_connection_bitmask(output_bitmask)) {
            dbg_printf("✅ Updated MQTT connection bitmask: output bits 0x%02X\n", 
                       output_bitmask & 0xFF);
        }
        
        // printStatus();
    }
    
    /**
     * @brief Print current discovery status to debug output
     */
    void printStatus() {
        if (discoveredPublishers.empty()) {
            dbg_printf("🔍 No publishers connected. Waiting for discovery...\n");
        } else {
            dbg_printf("\n%s\n", std::string(60, '=').c_str());
            dbg_printf("📡 DISCOVERY STATUS - Connected to %zu publisher(s):\n", discoveredPublishers.size());
            dbg_printf("%s\n", std::string(60, '=').c_str());
        }
    }
    
    /**
     * @brief Get the number of connected publishers
     * @return Current publisher count
     */
    int getConnectedCount() {
        std::lock_guard<std::mutex> lock(trackerMutex);
        return discoveredPublishers.size();
    }
};

// ============================================================================
// MQTT CALLBACK HANDLER CLASS
// ============================================================================

/**
 * @class MQTTCallbackHandler
 * @brief Handles MQTT callbacks for connection events and incoming messages
 */
class MQTTCallbackHandler : public virtual mqtt::callback,
                            public virtual mqtt::iaction_listener {
private:
    mqtt::async_client& client;
    MQTTConfig& config;
    DatabaseManager& db;
    PublisherTracker& tracker;
    
public:
    MQTTCallbackHandler(mqtt::async_client& cl, MQTTConfig& cfg,
                        DatabaseManager& database, PublisherTracker& pubTracker)
        : client(cl), config(cfg), db(database), tracker(pubTracker) {
        // init_gpio_states();
    }
    
    void connected(const std::string& /*cause*/) override {
        dbg_printf("✓ Connected to MQTT Broker!\n");
        client.subscribe(config.topic, config.qos);
        dbg_printf("✓ Subscribed to topic: %s with QoS %d\n", config.topic.c_str(), config.qos);
    }
    
    void connection_lost(const std::string& /*cause*/) override {
        dbg_printf("Disconnected from MQTT Broker\n");
    }
    
    void message_arrived(mqtt::const_message_ptr msg) override {
        auto startTime = std::chrono::steady_clock::now();
        
        std::string payload = msg->get_payload_str();
        std::string topic = msg->get_topic();
        //int qos = msg->get_qos();
        
        dbg_printf("\n%s\n", std::string(60, '-').c_str());
        dbg_printf("📨 MESSAGE RECEIVED\n");
        dbg_printf("  Topic: %s\n", topic.c_str());
        // dbg_printf("  QoS: %d\n", qos);
        dbg_printf("  Payload: %.200s%s\n", payload.c_str(), payload.length() > 200 ? "..." : "");
        
        try {
            // Parse and save to database
            MessageParser::ParsedMessage parsed = MessageParser::parseAndSave(db, "MQTT", payload);
            
            tracker.updatePublisher(parsed.source); 
            
            dbg_printf("  Message Type: %s\n", parsed.messageType.c_str());
            dbg_printf("  Is GPIO Control: %s\n", parsed.isValid ? "Yes" : "No");
            
            if (parsed.isValid) {
                dbg_printf("  Source: %s\n", parsed.source.c_str());
                dbg_printf("  Status: %s\n", parsed.status.c_str());
                dbg_printf("  Mask: %s\n", parsed.mask.c_str());
                
                dbg_printf("\n  🔧 Processing Analog Input...\n");
                
                db.apply_analog_changes_filtered(parsed.source, parsed.analogValues, parsed.mask);
                
                // db.update_publisher_status(parsed.source, parsed.status, parsed.mask, topic);
                db.update_publisher_status(parsed.source, parsed.mask, parsed.mask, topic);
                
                dbg_printf("  ✓ GPIO control completed successfully\n");
            } 
            
        } catch (const std::exception& e) {
            dbg_printf("\n  ✗ ERROR processing message: %s\n", e.what());
        }
    }
    
    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override {}
    void on_failure(const mqtt::token& /*tok*/) override { dbg_printf("Connection attempt failed\n"); }
    void on_success(const mqtt::token& /*tok*/) override { dbg_printf("Connection attempt successful\n"); }
};





// ============================================================================
// STALE PUBLISHER CHECKER THREAD
// ============================================================================

/**
 * @brief Background thread that periodically checks for stale publishers
 * @param tracker Reference to PublisherTracker
 * @param running Atomic flag to control thread execution
 */
void stalePublisherCheckerLoop(PublisherTracker& tracker, std::atomic<bool>& running) {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(DISCOVERY_CHECK_INTERVAL_SECONDS));
        tracker.checkStalePublishers();
    }
}

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    dbg_printf("%s\n", std::string(60, '=').c_str());
    dbg_printf("MQTT SUBSCRIBER STARTING (C++ Version)\n");
    dbg_printf("%s\n", std::string(60, '=').c_str());

    DatabaseManager db_manager;

    db_manager.clearPublisherStatusTable();
    db_manager.reloadAnalogOutputConfig();

    MQTTConfig config = db_manager.fetchMQTTConfig();
    if (config.enable != 1) {
        dbg_printf("MQTT subscriber is disabled in configuration\n");
        return 0;
    }

    dbg_printf("\n📋 CONFIGURATION:\n");
    dbg_printf("  Broker Type: %s\n", config.broker_type.c_str());

    // Show relevant config based on type
    if (config.broker_type == "aws") {
        dbg_printf("  AWS Endpoint: %s\n", config.aws_endpoint.c_str());
        dbg_printf("  AWS Region: %s\n", config.aws_region.c_str());
        dbg_printf("  Thing Name: %s\n", config.aws_thing_name.c_str());
        dbg_printf("  Client Cert: %s\n", config.aws_client_cert.c_str());
        dbg_printf("  Private Key: %s\n", config.aws_private_key.c_str());
        dbg_printf("  Root CA: %s\n", config.aws_ca_cert.c_str());
    } else if (config.broker_type == "azure_iot") {
        dbg_printf("  Azure IoT Hub Hostname: %s\n", config.azure_iot_hostname.c_str());
        dbg_printf("  Device ID: %s\n", config.azure_device_id.c_str());
        dbg_printf("  SAS Token: %s\n", config.azure_sas_token.c_str());
    } else if (config.broker_type == "azure_eventgrid") {
        dbg_printf("  Azure Event Grid Namespace: %s\n", config.azure_eventgrid_namespace.c_str());
        dbg_printf("  Client ID: %s\n", config.azure_eventgrid_client_id.c_str());
        dbg_printf("  Client Cert: %s\n", config.azure_eventgrid_client_cert.c_str());
        dbg_printf("  Private Key: %s\n", config.azure_eventgrid_private_key.c_str());
        dbg_printf("  Root CA: %s\n", config.azure_eventgrid_ca_cert.c_str());
    } else {
        dbg_printf("  Broker: %s:%d\n", config.broker.c_str(), config.port);
        dbg_printf("  Client ID: %s\n", config.client_id.c_str());
        dbg_printf("  Authentication: %s\n", config.login ? "Enabled" : "Disabled");
        dbg_printf("  TLS: %s\n", config.tls ? "Enabled" : "Disabled");
    }
    dbg_printf("  Topic: %s\n", config.topic.c_str());
    dbg_printf("  QoS: %d\n", config.qos);

    dbg_printf("\n📋 RELAY CONFIGURATION:\n");
    int mqtt_relays = 0;
    for (int i = 0; i < MAX_ANALOGS; i++) {
        if (g_analogOutputConfig.source[i] == METHOD_MAPPING && 
            g_analogOutputConfig.mapping_protocol[i] == METHOD_MAPPING_MQTT) {
            mqtt_relays++;
            std::string device = g_analogOutputConfig.mapping_device[i].empty() ? 
                                "any" : g_analogOutputConfig.mapping_device[i];
            dbg_printf("  Relay %2d: device='%s', input_bit=%d\n", 
                       i+1, device.c_str(), g_analogOutputConfig.selected_input[i]);
        }
    }
    dbg_printf("  Total MQTT-controlled relays: %d/%d\n", mqtt_relays, MAX_ANALOGS);

    PublisherTracker tracker(db_manager);

    // ------------------------------------------------------------
    // Build MQTT connection options
    // ------------------------------------------------------------
    mqtt::connect_options connOpts;
    connOpts.set_keep_alive_interval(60);
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(true);

    // Determine broker type and override config fields if needed
    std::string serverURI;
    bool useTLS = false;

    if (config.broker_type == "azure_iot") {
        // ----- Azure IoT Hub -----
        // Override with Azure values
        config.broker   = config.azure_iot_hostname;
        config.client_id = config.azure_device_id;
        config.password  = config.azure_sas_token;
        config.port      = 8883;
        config.login     = 1;            // force login
        config.tls       = 1;            // force TLS
        useTLS           = true;

        // Username format: <hostname>/<device-id>/?api-version=2018-06-30
        std::string username = config.broker + "/" + config.client_id + "/?api-version=2021-04-12";
        connOpts.set_user_name(username);
        connOpts.set_password(config.password);

        serverURI = "ssl://" + config.broker + ":" + std::to_string(config.port);

        dbg_printf("  Azure IoT Hub mode\n");
        dbg_printf("  Hostname: %s\n", config.broker.c_str());
        dbg_printf("  Device ID: %s\n", config.client_id.c_str());
    }
    else if (config.broker_type == "azure_eventgrid") {
        // ----- Azure Event Grid MQTT (certificate-based) -----
        config.broker   = config.azure_eventgrid_namespace;
        config.client_id = config.azure_eventgrid_client_id;
        config.port      = 8883;
        config.login     = 0;            // no username/password
        config.tls       = 1;            // force TLS
        useTLS           = true;

        serverURI = "ssl://" + config.broker + ":" + std::to_string(config.port);

        dbg_printf("  Azure Event Grid mode\n");
        dbg_printf("  Namespace: %s\n", config.broker.c_str());
        dbg_printf("  Client ID: %s\n", config.client_id.c_str());
    }
    else if (config.broker_type == "aws") {
        // ----- AWS IoT Core (existing code) -----
        useTLS = true;
        // Override client ID with thing name
        if (!config.aws_thing_name.empty()) {
            config.client_id = config.aws_thing_name;
        }
        // Use endpoint as broker
        config.broker = config.aws_endpoint;
        config.port = 8883;
        serverURI = "ssl://" + config.broker + ":" + std::to_string(config.port);
        dbg_printf("  AWS IoT Core mode\n");
    }
    else { // "general"
        // ----- General MQTT -----
        useTLS = (config.tls == 1);
        if (config.login == 1) {
            connOpts.set_user_name(config.username);
            connOpts.set_password(config.password);
            dbg_printf("  Using username: %s\n", config.username.c_str());
        }
        serverURI = (useTLS ? "ssl://" : "tcp://") + config.broker + ":" + std::to_string(config.port);
    }

    // ------------------------------------------------------------
    // Configure SSL/TLS (if required)
    // ------------------------------------------------------------
    if (useTLS) {
        mqtt::ssl_options ssl_opts;
        ssl_opts.set_verify(true);

        if (config.broker_type == "aws") {
            // AWS: use certificate and private key
            std::string aws_cert_path = config.aws_client_cert.empty() 
                                        ? "/etc/ssl/mqtt/certs/aws/client.crt" 
                                        : config.aws_client_cert;
            std::string aws_key_path  = config.aws_private_key.empty() 
                                        ? "/etc/ssl/mqtt/certs/aws/client.key" 
                                        : config.aws_private_key;
            std::string aws_ca_path   = config.aws_ca_cert.empty() 
                                        ? "/etc/ssl/mqtt/certs/aws/root-CA.crt" 
                                        : config.aws_ca_cert;

            if (!file_exists(aws_cert_path)) {
                //err_printf("AWS client certificate not found: %s\n", aws_cert_path.c_str());
                return 1;
            }
            if (!file_exists(aws_key_path)) {
                //err_printf("AWS private key not found: %s\n", aws_key_path.c_str());
                return 1;
            }
            ssl_opts.set_key_store(aws_cert_path);
            ssl_opts.set_private_key(aws_key_path);

            if (file_exists(aws_ca_path)) {
                ssl_opts.set_trust_store(aws_ca_path);
                dbg_printf("  Using AWS CA certificate: %s\n", aws_ca_path.c_str());
            } else {
                dbg_printf("  No AWS CA provided; using system default CA bundle.\n");
            }
        }
        else if (config.broker_type == "azure_eventgrid") {
            // Azure Event Grid: use client certificate and private key
            std::string cert = config.azure_eventgrid_client_cert;
            std::string key  = config.azure_eventgrid_private_key;
            std::string ca   = config.azure_eventgrid_ca_cert;

            if (!file_exists(cert)) {
                //err_printf("Azure Event Grid client certificate not found: %s\n", cert.c_str());
                return 1;
            }
            if (!file_exists(key)) {
                //err_printf("Azure Event Grid private key not found: %s\n", key.c_str());
                return 1;
            }
            ssl_opts.set_key_store(cert);
            ssl_opts.set_private_key(key);

            if (!ca.empty() && file_exists(ca)) {
                ssl_opts.set_trust_store(ca);
                dbg_printf("  Using Azure Event Grid CA certificate: %s\n", ca.c_str());
            } else {
                dbg_printf("  No CA provided; using system default CA bundle.\n");
            }
        }
        else {
            // General MQTT TLS or Azure IoT Hub
            // Use the same CA file (or a dedicated one)
            const char* MQTT_TLS_CA = "/etc/ssl/mqtt/certs/ca.crt";
            if (file_exists(MQTT_TLS_CA)) {
                ssl_opts.set_trust_store(MQTT_TLS_CA);
                dbg_printf("  Using general CA certificate: %s\n", MQTT_TLS_CA);
            } else {
                //err_printf("TLS enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
                return 1;
            }
        }

        connOpts.set_ssl(ssl_opts);
        dbg_printf("  TLS enabled\n");
    }

    dbg_printf("  Server URI: %s\n", serverURI.c_str());

    // Create MQTT client
    mqtt::async_client client(serverURI, config.client_id);

    // Setup callback
    MQTTCallbackHandler cb(client, config, db_manager, tracker);
    client.set_callback(cb);

    // Start stale publisher checker thread
    std::atomic<bool> running(true);
    std::thread checkerThread(stalePublisherCheckerLoop, std::ref(tracker), std::ref(running));

    dbg_printf("\n🔌 Connecting to MQTT broker...\n");
    bool connected = false;
    int retry_count = 0;
    const int MAX_RETRIES = 3;

    while (!connected && retry_count < MAX_RETRIES) {
        try {
            mqtt::token_ptr conntok = client.connect(connOpts);
            conntok->wait();
            connected = true;
            dbg_printf("✓ Connected to broker successfully\n");
        } catch (const mqtt::exception& e) {
            //err_printf("✗ Connection attempt %d/%d failed: %s\n", retry_count + 1, MAX_RETRIES, e.what());
            retry_count++;
            if (retry_count < MAX_RETRIES) {
                dbg_printf("  Retrying in 5 seconds...\n");
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }
    }

    if (!connected) {
        //err_printf("✗ Failed to connect after %d attempts\n", MAX_RETRIES);
        running = false;
        checkerThread.join();
        return 1;
    }

    dbg_printf("\n%s\n", std::string(60, '=').c_str());
    dbg_printf("MQTT SUBSCRIBER RUNNING\n");
    dbg_printf("Press Ctrl+C to stop\n");
    dbg_printf("%s\n", std::string(60, '=').c_str());

    client.start_consuming();

    int config_reload_counter = 0;
    const int CONFIG_RELOAD_INTERVAL_SEC = 10;

    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        config_reload_counter++;
        if (config_reload_counter >= CONFIG_RELOAD_INTERVAL_SEC) {
            db_manager.reloadAnalogOutputConfig(); 
            config_reload_counter = 0;
            dbg_printf("🔄 Relay configuration reloaded\n");
        }
    }

    dbg_printf("\nDisconnecting...\n");
    client.disconnect()->wait();
    checkerThread.join();

    dbg_printf("MQTT SUBSCRIBER STOPPED\n");
    return 0;
}

#if 0
int main() {
    dbg_printf("%s\n", std::string(60, '=').c_str());
    dbg_printf("MQTT SUBSCRIBER STARTING (C++ Version)\n");
    dbg_printf("%s\n", std::string(60, '=').c_str());
    
    DatabaseManager db_manager;
    
    db_manager.clearPublisherStatusTable();
    db_manager.reloadAnalogOutputConfig();
    
    MQTTConfig config = db_manager.fetchMQTTConfig();
    if (config.enable != 1) {
        dbg_printf("MQTT subscriber is disabled in configuration\n");
        return 0;
    }
    
    dbg_printf("\n📋 CONFIGURATION:\n");
    dbg_printf("  Broker: %s:%d\n", config.broker.c_str(), config.port);
    dbg_printf("  Topic: %s\n", config.topic.c_str());
    dbg_printf("  QoS: %d\n", config.qos);
    dbg_printf("  Client ID: %s\n", config.client_id.c_str());
    dbg_printf("  Authentication: %s\n", config.login ? "Enabled" : "Disabled");
    dbg_printf("  TLS: %s\n", config.tls ? "Enabled" : "Disabled");
    
    dbg_printf("\n📋 RELAY CONFIGURATION:\n");
    int mqtt_relays = 0;
    for (int i = 0; i < MAX_ANALOGS; i++) {
        if (g_analogOutputConfig.control[i] == METHOD_MAPPING && 
            g_analogOutputConfig.mapping_protocol[i] == METHOD_MAPPING_MQTT) {
            mqtt_relays++;
            std::string device = g_analogOutputConfig.mapping_device[i].empty() ? 
                                "any" : g_analogOutputConfig.mapping_device[i];
            dbg_printf("  Relay %2d: device='%s', input_bit=%d\n", 
                       i+1, device.c_str(), g_analogOutputConfig.selected_input[i]);
        }
    }
    dbg_printf("  Total MQTT-controlled relays: %d/%d\n", mqtt_relays, MAX_ANALOGS);
    
    PublisherTracker tracker(db_manager);
    
    // Setup MQTT connection options FIRST
    mqtt::connect_options connOpts;
    connOpts.set_keep_alive_interval(60);
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(true);
    
    if (config.login == 1 && !config.username.empty()) {
        connOpts.set_user_name(config.username);
        connOpts.set_password(config.password);
        dbg_printf("  Using username: %s\n", config.username.c_str());
    }
    
    // Build server URI and configure TLS (MATCHES YOUR WORKING PUBLISHER)
    std::string serverURI;
    if (config.tls == 1) {
        const char* MQTT_TLS_CA = "/etc/ssl/mqtt/certs/ca.crt";
        
        if (file_exists(MQTT_TLS_CA)) {
            dbg_printf("Enabling TLS using CA: %s\n", MQTT_TLS_CA);
            
            mqtt::ssl_options ssl_opts;
            ssl_opts.set_trust_store(MQTT_TLS_CA);
            ssl_opts.set_verify(true);
            connOpts.set_ssl(ssl_opts);
            
            serverURI = "ssl://" + config.broker + ":" + std::to_string(config.port);
            dbg_printf("TLS enabled successfully\n");
        } else {
            //err_printf("TLS is enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
            return 1;
        }
    } else {
        serverURI = "tcp://" + config.broker + ":" + std::to_string(config.port);
    }
    
    dbg_printf("Server URI: %s\n", serverURI.c_str());
    
    // Create MQTT client AFTER serverURI is built
    mqtt::async_client client(serverURI, config.client_id);
    
    MQTTCallbackHandler cb(client, config, db_manager, tracker);
    client.set_callback(cb);
    
    std::atomic<bool> running(true);
    std::thread checkerThread(stalePublisherCheckerLoop, std::ref(tracker), std::ref(running));
    
    dbg_printf("\n🔌 Connecting to MQTT broker...\n");
    bool connected = false;
    int retry_count = 0;
    const int MAX_RETRIES = 3;
    
    while (!connected && retry_count < MAX_RETRIES) {
        try {
            mqtt::token_ptr conntok = client.connect(connOpts);
            conntok->wait();
            connected = true;
            dbg_printf("✓ Connected to broker successfully\n");
        } catch (const mqtt::exception& e) {
            //err_printf("✗ Connection attempt %d/%d failed: %s\n", retry_count + 1, MAX_RETRIES, e.what());
            retry_count++;
            if (retry_count < MAX_RETRIES) {
                dbg_printf("  Retrying in 5 seconds...\n");
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }
    }
    
    if (!connected) {
        //err_printf("✗ Failed to connect after %d attempts\n", MAX_RETRIES);
        running = false;
        checkerThread.join();
        return 1;
    }
    
    dbg_printf("\n%s\n", std::string(60, '=').c_str());
    dbg_printf("MQTT SUBSCRIBER RUNNING\n");
    dbg_printf("Press Ctrl+C to stop\n");
    dbg_printf("%s\n", std::string(60, '=').c_str());
    
    client.start_consuming();
    
    int config_reload_counter = 0;
    const int CONFIG_RELOAD_INTERVAL_SEC = 10;
    
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        config_reload_counter++;
        if (config_reload_counter >= CONFIG_RELOAD_INTERVAL_SEC) {
            db_manager.reloadAnalogOutputConfig();
            config_reload_counter = 0;
            dbg_printf("🔄 Relay configuration reloaded\n");
        }
    }
    
    dbg_printf("\nDisconnecting...\n");
    client.disconnect()->wait();
    checkerThread.join();
    
    dbg_printf("MQTT SUBSCRIBER STOPPED\n");
    return 0;
}
#endif