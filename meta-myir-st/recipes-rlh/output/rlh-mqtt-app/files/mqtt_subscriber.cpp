/**
 * MQTT Subscriber with Publisher Discovery and Tracking
 * 
 * This application subscribes to MQTT topics, processes incoming messages,
 * controls GPIO relays based on message content, and tracks publisher status.
 * It updates the mqtt_bitmask in connection_status table to indicate which
 * output channels are connected to active publishers.
 * 
 * Bitmask Layout for mqtt_bitmask:
 * - Bits 23-12: Output connection status (each bit represents a relay channel)
 *   * Bit 12 = Channel 1 output connection status
 *   * Bit 13 = Channel 2 output connection status
 *   * ...
 *   * Bit 23 = Channel 12 output connection status
 * - Bits 11-0: Input connection status (preserved, not modified by this application)
 * 
 * When a publisher is active (sending messages):
 * - For wildcard mapping (mapping_device = "0.0.0.0"): Sets bits for all MQTT-controlled relays
 * - For specific mapping: Sets bit only for the relay mapped to that specific publisher
 * 
 * When a publisher becomes stale (no messages for STALE_THRESHOLD_SECONDS):
 * - Clears the corresponding output bits
 * - Marks publisher as offline in mqtt_publisher_status table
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

// #define DEBUG

#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#else
#define dbg_printf(fmt, args...)
#endif

#define err_printf(fmt, args...) fprintf(stderr, fmt, ##args)

// ============================================================================
// GPIO PIN DEFINITIONS
// ============================================================================
#define OUTPUT_1S     "PE0" 
#define OUTPUT_2S     "PD15"  
#define OUTPUT_3S     "PI2"
#define OUTPUT_4S     "PC13"
#define OUTPUT_5S     "PE10" 
#define OUTPUT_6S     "PD14" 
#define OUTPUT_7S     "PG7" 
#define OUTPUT_8S     "PE11"

//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PD2"  
#define LED_3S      "PD12"  
#define LED_4S      "PI0"
#define LED_5S      "PI7"
#define LED_6S      "PC8"
#define LED_7S      "PE8"
#define LED_8S      "PG12"
#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH14"

// ============================================================================
// CONSTANTS AND CONFIGURATION
// ============================================================================

#define MAX_OUTPUT_PORT 8
#define MAX_INPUT_CHANNELS 32  // Support up to 32 input channels

#define METHOD_MAPPING 7
#define METHOD_MAPPING_MQTT 2

// Bit position definitions for MQTT bitmask
#define MQTT_OUTPUT_BIT_START 0   // Output channel 0 starts at bit 0
#define MQTT_OUTPUT_BIT_END 7     // Output channel 7 ends at bit 7
#define MQTT_INPUT_BIT_START 0     // Input bits start at bit 0 (preserved)

// Maximum payload size: 1 KB
#define MAX_PAYLOAD_SIZE 1024

const char *gpio_relays[MAX_OUTPUT_PORT] = {
    OUTPUT_1S, OUTPUT_2S, OUTPUT_3S, OUTPUT_4S, 
    OUTPUT_5S, OUTPUT_6S, OUTPUT_7S, OUTPUT_8S};

const char *gpio_leds[MAX_OUTPUT_PORT] = {
    LED_1S, LED_2S, LED_3S, LED_4S, LED_5S, LED_6S, LED_7S, LED_8S};

const int MAX_RELAYS = 8;
const int MASK_8BIT = 0xFF;
const int STALE_THRESHOLD_SECONDS = 30;
const int DISCOVERY_CHECK_INTERVAL_SECONDS = 10;

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================

class DatabaseManager;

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
#if 0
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
};
#endif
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

struct RelayConfig {
    int control[MAX_RELAYS];              // 0=disabled, 7=MQTT control enabled
    int mapping_protocol[MAX_RELAYS];     // 1=MQTT, 2=DDS, etc.
    std::string mapping_device[MAX_RELAYS]; // Specific publisher name or empty for any
    int selected_input[MAX_RELAYS];       // Input bit index mapped to this relay (1-12)
};


bool isValidJSON(const std::string& str);

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

RelayConfig g_relayConfig;
uint32_t g_currentState = 0;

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
// GPIO FUNCTIONS
// ============================================================================

/**
 * @brief Set the level of a GPIO pin
 * @param port GPIO port name
 * @param level true for high (1), false for low (0)
 * @return 0 on success, -1 on error
 */
int gpio_set_level(const char *port, bool level) {
    char path[128];
    snprintf(path, sizeof(path), "/sys/class/gpio/%s/value", port);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    
    char value = level ? '1' : '0';
    if (write(fd, &value, 1) < 0) {
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

/**
 * @brief Read the level of a GPIO pin
 * @param port GPIO port name
 * @param level Output buffer for read level ('0' or '1')
 * @return 0 on success, -1 on error
 */
int gpio_get_level(const char *port, char *level) {
    int fd;
    char value_path[255] = {'\0'};

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) return -1;

    if (read(fd, level, 1) < 1) {
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

/**
 * @brief Initialize GPIO states by reading current hardware levels
 */
void init_gpio_states() {
    char level = '0';
    g_currentState = 0;
    
    for (int i = 0; i < MAX_RELAYS; ++i) {
        if (gpio_get_level(gpio_relays[i], &level) >= 0) {
            if (level == '1') {
                set_bit(&g_currentState, i);
            }
        }
    }
    dbg_printf("Initialized GPIO states: 0x%06X\n", g_currentState);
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
std::string bits_to_string(uint32_t value, int bits = 32) {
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
    
    for (size_t i = 0; i < inputData.size() && i < MAX_INPUT_CHANNELS; ++i) {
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
    
public:
    DatabaseManager() {
        mysql_library_init(0, nullptr, nullptr);
    }
    
    ~DatabaseManager() {
        mysql_library_end();
    }
    
    /**
     * @brief Save incoming message to database
     * @param protocol Protocol type (e.g., "MQTT", "DDS")
     * @param payload Message payload to save
     * @return true if saved successfully, false otherwise
     */
    bool save_incoming_message(const std::string& protocol, const std::string& payload) {
        // Reject payloads that are too large
        if (payload.length() > MAX_PAYLOAD_SIZE) {
            dbg_printf("Payload too large (%zu bytes), rejecting\n", payload.length());
            return false;
        }
        
        // Validate JSON before parsing
        if (!isValidJSON(payload)) {
            return false;
        }
        
        MYSQL* conn = connect();
        if (!conn) return false;
        
        char* escaped_payload = new char[payload.length() * 2 + 1];
        mysql_real_escape_string(conn, escaped_payload, payload.c_str(), payload.length());
        
        std::string check_query = "SELECT id FROM cle_incoming_messages WHERE protocol = '" + 
                                  protocol + "' AND payload = '" + escaped_payload + "'";
        
        bool exists = false;
        unsigned long existing_id = 0;
        
        if (mysql_query(conn, check_query.c_str())) {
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
                mqtt_conf.connection       = row[10] ? atoi(row[10]) : 0;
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
    * @brief Load relay/output mapping configuration from database
    * @param config Reference to RelayConfig structure to populate
    */
    void reloadRelayConfig(void) {
        // 1. Save current configuration for comparison
        RelayConfig oldConfig = g_relayConfig;
        
        // 2. Connect to database
        MYSQL* conn = connect();
        if (!conn) return;
        
        // 3. Initialize new config with safe defaults
        RelayConfig newConfig;
        for (int i = 0; i < MAX_RELAYS; ++i) {
            newConfig.control[i] = -1;
            newConfig.mapping_protocol[i] = 0;
            newConfig.mapping_device[i].clear();
            newConfig.selected_input[i] = -1;
        }
        
        // 4. Query the database for the first MAX_OUTPUT_PORT rows
        std::string query = "SELECT control, mapping_protocol, mapping_device, selected_input FROM output LIMIT 8";
        
        if (mysql_query(conn, query.c_str())) {
            // err_printf("reloadRelayConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_RELAYS) {
                newConfig.control[i] = (row[0] != NULL) ? atoi(row[0]) : 0;
                newConfig.mapping_protocol[i] = (row[1] != NULL) ? atoi(row[1]) : 0;
                
                if (row[2] && strlen(row[2]) > 0) {
                    newConfig.mapping_device[i] = row[2];
                } else {
                    newConfig.mapping_device[i] = "0.0.0.0";
                }
                
                newConfig.selected_input[i] = (row[3] != NULL) ? atoi(row[3]) : i;
                
                dbg_printf("Relay %d config: control=%d, protocol=%d, device='%s', selected_input=%d\n",
                          i+1, newConfig.control[i], newConfig.mapping_protocol[i], 
                          newConfig.mapping_device[i].c_str(), newConfig.selected_input[i]);
                i++;
            }
            mysql_free_result(result);
        }
        
        // 5. Compare new config with old and reset set_value for changed channels
        bool anyChange = false;
        for (int idx = 0; idx < MAX_RELAYS; ++idx) {
            bool changed = false;
            
            bool configChanged = (oldConfig.control[idx]          != newConfig.control[idx] ||
                                  oldConfig.mapping_protocol[idx] != newConfig.mapping_protocol[idx] ||
                                  oldConfig.mapping_device[idx]   != newConfig.mapping_device[idx] ||
                                  oldConfig.selected_input[idx]   != newConfig.selected_input[idx]);
            if (configChanged && 
                newConfig.control[idx] == METHOD_MAPPING &&
                newConfig.mapping_protocol[idx] == METHOD_MAPPING_MQTT) {
                    changed = true;
            }
    
            if (changed) {
                // Reset the output value to 0 for this channel
                gpio_set_level(gpio_relays[idx], 0);
                gpio_set_level(gpio_leds[idx], 0);
                
                char updateQuery[128];
                snprintf(updateQuery, sizeof(updateQuery),
                         "UPDATE output SET status = 0 WHERE id = %d", idx);
                if (mysql_query(conn, updateQuery)) {
                   // err_printf("Failed to reset set_value for AO%d: %s\n", idx+1, mysql_error(conn));
                } else {
                    dbg_printf("🔄 Reset status to 0 for Relay_%d (configuration changed)\n", idx+1);
                    anyChange = true;
                }
            }
        }
    
        // 6. Apply the new configuration globally
        g_relayConfig = newConfig;
        
        mysql_close(conn);
    } 
#if 0     
    void reloadRelayConfig(RelayConfig& config) {
        MYSQL* conn = connect();
        if (!conn) return;
        
        for (int i = 0; i < MAX_RELAYS; ++i) {
            config.control[i] = -1;
            config.mapping_protocol[i] = 0;
            config.mapping_device[i].clear();
            config.selected_input[i] = i;
        }
        
        std::string query = "SELECT control, mapping_protocol, mapping_device, selected_input FROM output LIMIT 8";
        
        if (mysql_query(conn, query.c_str())) {
            err_printf("reloadRelayConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_RELAYS) {
                config.control[i] = (row[0] != NULL) ? atoi(row[0]) : 0;
                config.mapping_protocol[i] = (row[1] != NULL) ? atoi(row[1]) : 0;
                
                if (row[2] && strlen(row[2]) > 0) {
                    config.mapping_device[i] = row[2];
                } else {
                    config.mapping_device[i] = "0.0.0.0";
                }
                
                config.selected_input[i] = (row[3] != NULL) ? atoi(row[3]) : i;
                
                dbg_printf("Relay %d config: control=%d, protocol=%d, device='%s', selected_input=%d\n",
                          i+1, config.control[i], config.mapping_protocol[i], 
                          config.mapping_device[i].c_str(), config.selected_input[i]);
                i++;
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
            err_printf("Failed to read TCP/DDS bitmasks: %s\n", mysql_error(conn));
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
            err_printf("Failed to update mqtt_bitmask: %s\n", mysql_error(conn));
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
            err_printf("update_publisher_status failed: %s\n", mysql_error(conn));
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
            err_printf("markPublisherOffline failed: %s\n", mysql_error(conn));
        } else {
            dbg_printf("⚠️ Marked publisher %s as %s at %s\n", publisherName.c_str(), status.c_str(), time_buffer);
        }
        
        mysql_close(conn);
    }
    
    /**
     * @brief Log an event to the database
     * @param relayId Relay ID (0-7)
     * @param newState New state (0=off, 1=on)
     * @param source Source of the event (publisher IP)
     * @param method Method that triggered the event
     */
    void logEvent(int relayId, int newState, const std::string& source, const std::string& method) {
        MYSQL* conn = connect();
        if (!conn) return;
        
        std::string logText = "Triggered Relay " + std::to_string(relayId + 1) +
                              " to " + (newState ? "On" : "Off") +
                              " by " + source + " via " + method;
        
        std::string query1 = "INSERT INTO event_log (log_text) VALUES ('" + logText + "')";
        std::string query2 = "UPDATE output SET status=" + std::to_string(newState) +
                            " WHERE id=" + std::to_string(relayId);
        std::string query3 = "DELETE FROM event_log WHERE id NOT IN "
                            "(SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a)";
        std::string query4 = "UPDATE updated SET status=1";
        
        mysql_query(conn, query1.c_str());
        mysql_query(conn, query2.c_str());
        mysql_query(conn, query3.c_str());
        mysql_query(conn, query4.c_str());
        
        mysql_close(conn);
    }
};

// ============================================================================
// RELAY CONFIGURATION FILTERING
// ============================================================================

/**
 * @brief Check if a relay should be controlled by MQTT from a specific source
 * @param relayIdx Relay index (0-11)
 * @param source Source IP/name from the message
 * @param mask Binary mask string (e.g., "101011111...") where '1' means control allowed, '0' means skip
 * @param status Binary status string (e.g., "10101010001...") where '1' means ON, '0' means OFF
 * @return true if this relay should be controlled, false otherwise
 */
#if 0 
bool should_control_relay_mqtt(int relayIdx, const std::string& source, 
                                const std::string& mask, const std::string& status) {
    if (relayIdx < 0 || relayIdx >= MAX_RELAYS) return false;
    
    dbg_printf("  Checking Relay %d: control=%d, protocol=%d, device='%s', source='%s'\n", 
               relayIdx + 1, 
               g_relayConfig.control[relayIdx], 
               g_relayConfig.mapping_protocol[relayIdx],
               g_relayConfig.mapping_device[relayIdx].c_str(),
               source.c_str());
    
    if (g_relayConfig.control[relayIdx] != METHOD_MAPPING) {
        return false;
    }
    
    if (g_relayConfig.mapping_protocol[relayIdx] != METHOD_MAPPING_MQTT) {
        return false;
    }
    
    // Check selected_input validity
    int inputBit = g_relayConfig.selected_input[relayIdx];
    
    if (inputBit < 0 || inputBit >= 32) {
        dbg_printf("  Relay %d: SKIPPED - invalid selected_input=%d\n", relayIdx + 1, inputBit);
        return false;
    }
    
    // Check mask and status availability
    if (inputBit >= (int)mask.size() || mask[inputBit] == '0') {
        dbg_printf("  Relay %d (mapped to INPUT%d): SKIPPED - mask bit is 0 or out of range (mask[%d]='%c')\n", 
                  relayIdx + 1, inputBit + 1, inputBit, 
                  inputBit < (int)mask.size() ? mask[inputBit] : '?');
        return false;
    }
    
    if (inputBit >= (int)status.size()) {
        dbg_printf("  Relay %d (mapped to INPUT%d): SKIPPED - no status bit available at position %d (status length=%d)\n", 
                  relayIdx + 1, inputBit + 1, inputBit, (int)status.size());
        return false;
    }
    
    if (status[inputBit] != '0' && status[inputBit] != '1') {
        dbg_printf("  Relay %d (mapped to INPUT%d): SKIPPED - invalid status bit '%c' at position %d\n", 
                  relayIdx + 1, inputBit + 1, status[inputBit], inputBit);
        return false;
    }
    
    std::string mappingDevice = g_relayConfig.mapping_device[relayIdx];
    
    if (mappingDevice == "0.0.0.0" || mappingDevice.empty()) {
        return true;
    }
    
    return (source == mappingDevice);
}
#endif

bool should_control_relay_mqtt(int relayIdx, const std::string& source, 
                                const std::string& mask, const std::string& status) {
    // Add entry debug
    dbg_printf("\n  [ENTRY] should_control_relay_mqtt(relayIdx=%d, source='%s')\n", relayIdx, source.c_str());
    
    if (relayIdx < 0 || relayIdx >= MAX_RELAYS) {
        dbg_printf("  [DEBUG] Relay index out of bounds: %d (max=%d)\n", relayIdx, MAX_RELAYS-1);
        return false;
    }
    
    // Add debug for input parameters
    dbg_printf("  [DEBUG] mask='%s', len=%zu\n", mask.c_str(), mask.length());
    dbg_printf("  [DEBUG] status='%s', len=%zu\n", status.c_str(), status.length());
    
    dbg_printf("  Checking Relay %d: control=%d, protocol=%d, device='%s', source='%s'\n", 
               relayIdx + 1, 
               g_relayConfig.control[relayIdx], 
               g_relayConfig.mapping_protocol[relayIdx],
               g_relayConfig.mapping_device[relayIdx].c_str(),
               source.c_str());
    
    // Add debug for control method check
    dbg_printf("  [DEBUG] Checking control method: expected=%d, actual=%d\n", 
               METHOD_MAPPING, g_relayConfig.control[relayIdx]);
    
    if (g_relayConfig.control[relayIdx] != METHOD_MAPPING) {
        dbg_printf("  [DEBUG] Relay %d rejected: control method mismatch\n", relayIdx + 1);
        return false;
    }
    
    // Add debug for protocol check
    dbg_printf("  [DEBUG] Checking protocol: expected=%d, actual=%d\n", 
               METHOD_MAPPING_MQTT, g_relayConfig.mapping_protocol[relayIdx]);
    
    if (g_relayConfig.mapping_protocol[relayIdx] != METHOD_MAPPING_MQTT) {
        dbg_printf("  [DEBUG] Relay %d rejected: protocol mismatch\n", relayIdx + 1);
        return false;
    }
    
    // Check selected_input validity
    int inputBit = g_relayConfig.selected_input[relayIdx];
    dbg_printf("  [DEBUG] selected_input=%d (INPUT%d)\n", inputBit, inputBit + 1);
    
    if (inputBit < 0 || inputBit >= 32) {
        dbg_printf("  Relay %d: SKIPPED - invalid selected_input=%d\n", relayIdx + 1, inputBit);
        dbg_printf("  [DEBUG] Relay %d rejected: inputBit out of range (0-31)\n", relayIdx + 1);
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
        dbg_printf("  Relay %d (mapped to INPUT%d): SKIPPED - mask bit is 0 or out of range (mask[%d]='%c')\n", 
                  relayIdx + 1, inputBit + 1, inputBit, 
                  inputBit < (int)mask.size() ? mask[inputBit] : '?');
        dbg_printf("  [DEBUG] Relay %d rejected: mask condition failed\n", relayIdx + 1);
        return false;
    }
    
    // Add detailed status debugging
    dbg_printf("  [DEBUG] Status check - inputBit=%d, status.size()=%zu\n", inputBit, status.size());
    if (inputBit < (int)status.size()) {
        dbg_printf("  [DEBUG] status[%d]='%c' (ASCII: %d)\n", inputBit, status[inputBit], (int)status[inputBit]);
    } else {
        dbg_printf("  [DEBUG] inputBit %d >= status.size() %zu\n", inputBit, status.size());
    }
    
    if (inputBit >= (int)status.size()) {
        dbg_printf("  Relay %d (mapped to INPUT%d): SKIPPED - no status bit available at position %d (status length=%d)\n", 
                  relayIdx + 1, inputBit + 1, inputBit, (int)status.size());
        dbg_printf("  [DEBUG] Relay %d rejected: status bit out of range\n", relayIdx + 1);
        return false;
    }
    
    if (status[inputBit] != '0' && status[inputBit] != '1') {
        dbg_printf("  Relay %d (mapped to INPUT%d): SKIPPED - invalid status bit '%c' at position %d\n", 
                  relayIdx + 1, inputBit + 1, status[inputBit], inputBit);
        dbg_printf("  [DEBUG] Relay %d rejected: invalid status character (not '0' or '1')\n", relayIdx + 1);
        return false;
    }
    
    std::string mappingDevice = g_relayConfig.mapping_device[relayIdx];
    dbg_printf("  [DEBUG] Device matching: mappingDevice='%s', source='%s'\n", 
               mappingDevice.c_str(), source.c_str());
    
    if (mappingDevice == "0.0.0.0" || mappingDevice.empty()) {
        dbg_printf("  [DEBUG] Device is wildcard ('%s'), allowing any source\n", 
                   mappingDevice.empty() ? "empty" : "0.0.0.0");
        dbg_printf("  [DEBUG] Relay %d accepted (wildcard device)\n", relayIdx + 1);
        return true;
    }
    
    bool sourceMatches = (source == mappingDevice);
    dbg_printf("  [DEBUG] Source match result: %s\n", sourceMatches ? "TRUE" : "FALSE");
    
    if (sourceMatches) {
        dbg_printf("  [DEBUG] Relay %d accepted (source matches device)\n", relayIdx + 1);
    } else {
        dbg_printf("  [DEBUG] Relay %d rejected: source does not match device\n", relayIdx + 1);
    }
    
    return (source == mappingDevice);
}

/**
 * @brief Apply GPIO changes based on parsed input data with configuration filtering
 * @param mask Binary mask string (e.g., "101011111...") where '1' means control allowed, '0' means skip
 * @param status Binary status string (e.g., "10101010001...") where '1' means ON, '0' means OFF
 * @param source Source IP/name of the publisher
 * @param db DatabaseManager reference for logging
 */
void apply_gpio_changes_filtered(const std::string& source, 
                                 const std::string& status, 
                                 const std::string& mask,                                 
                                 DatabaseManager& db) {
    dbg_printf("\n  🔧 Processing GPIO control with configuration filtering...\n");
    
    for (int outputIdx = 0; outputIdx < MAX_RELAYS; ++outputIdx) {
        // Check if this relay should be controlled by MQTT from this source
        if (!should_control_relay_mqtt(outputIdx, source, mask, status)) {
            dbg_printf("     ⏭️  SKIPPING Relay %d (should_control_relay_mqtt returned false)\n", outputIdx + 1);
            continue;
        }
        
        int inputBit = g_relayConfig.selected_input[outputIdx];
        
        bool newState = (status[inputBit] == '1');
        bool currentState = is_bit_set(g_currentState, outputIdx);
        
        dbg_printf("  Relay %d (mapped to INPUT%d): current=%d, new=%d\n", 
                  outputIdx + 1, inputBit+1, currentState ? 1 : 0, newState ? 1 : 0);
        
        if (newState != currentState) {
            gpio_set_level(gpio_relays[outputIdx], newState);
            gpio_set_level(gpio_leds[outputIdx], newState);
            
            if (newState) {
                set_bit(&g_currentState, outputIdx);
            } else {
                clear_bit(&g_currentState, outputIdx);
            }
            
            db.logEvent(outputIdx, newState ? 1 : 0, source, "MQTT");
        } 
    }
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
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return false;
    
    size_t end = str.find_last_not_of(" \t\n\r");
    std::string trimmed = str.substr(start, end - start + 1);
    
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

/**
 * @brief Save incoming message to database
 * @param protocol Protocol type (e.g., "MQTT", "DDS")
 * @param payload Message payload to save
 * @return true if saved successfully, false otherwise
 */
bool save_incoming_message_to_db(const std::string& protocol, const std::string& payload) {
    // Reject payloads that are too large
    if (payload.length() > MAX_PAYLOAD_SIZE) {
        return false;
    }
    
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        return false;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        mysql_close(conn);
        return false;
    }

    char* escaped_payload = new char[payload.length() * 2 + 1];
    mysql_real_escape_string(conn, escaped_payload, payload.c_str(), payload.length());
    
    std::string check_query = "SELECT id FROM cle_incoming_messages WHERE protocol = '" + 
                              protocol + "' AND payload = '" + escaped_payload + "'";
    
    bool exists = false;
    unsigned long existing_id = 0;
    
    if (mysql_query(conn, check_query.c_str())) {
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
    
    if (exists) {
        std::string update_query = "UPDATE cle_incoming_messages SET received_at = NOW() WHERE id = " + 
                                   std::to_string(existing_id);
        mysql_query(conn, update_query.c_str());
    } else {
        std::string insert_query = "INSERT INTO cle_incoming_messages (protocol, payload, processed, received_at) "
                                   "VALUES ('" + protocol + "', '" + escaped_payload + "', 0, NOW())";
        mysql_query(conn, insert_query.c_str());
        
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
    return true;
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
        std::string from;           // Source identifier (for GPIO control)
        std::string status;         // Status string (for GPIO control)
        std::string mask;           // Mask string (for GPIO control)
        Json::Value rawData;        // For storing arbitrary JSON data (like DDS)
        std::string messageType;
        bool isGPIOControl;
    };
    
    /**
     * @brief Parse an MQTT message payload in JSON format
     * @param payload Raw message payload string (must be JSON)
     * @return ParsedMessage structure with extracted data
     */
    static ParsedMessage parse(const std::string& payload) {
        ParsedMessage result;
        result.isGPIOControl = false;
        
        // Validate JSON before parsing
        // if (!isValidJSON(payload)) {
        //     result.messageType = "invalid_json";
        //     return result;
        // }
        
        // Parse JSON
        Json::Value root;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream iss(payload);
        
        if (Json::parseFromStream(builder, iss, &root, &errors)) {
            // Check if this is a GPIO control message
            if (root.isMember("from") && root.isMember("status") && root.isMember("mask")) {
                result.from = root["from"].asString();
                result.status = root["status"].asString();
                result.mask = root["mask"].asString();
                result.isGPIOControl = true;
                result.messageType = "gpio_control";
            }
            
            // Store the raw JSON data for DDS-like handling
            result.rawData = root;
            
            // Determine message type if not already set
            if (!result.isGPIOControl) {
                // if (root.isMember("type")) {
                //     result.messageType = root["type"].asString();
                // } else if (root.isMember("temperature") && root.isMember("humidity")) {
                //     result.messageType = "sensor_data";
                // } else {
                //     result.messageType = "generic_json";
                // }
                result.messageType = "generic_json";
            }
        } else {
            result.messageType = "parse_error";
        }
        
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
        for (int i = 0; i < MAX_OUTPUT_PORT; i++) {
            // Only consider relays mapped via MQTT
            if (!(g_relayConfig.control[i] == METHOD_MAPPING && 
                  g_relayConfig.mapping_protocol[i] == METHOD_MAPPING_MQTT)) {
                continue;
            }
            
            if (g_relayConfig.mapping_device[i] == "0.0.0.0" || g_relayConfig.mapping_device[i].empty()) {
                // Wildcard mapping: set bit if there are ANY active publishers
                if (!discoveredPublishers.empty()) {
                    set_bit(&output_bitmask, MQTT_OUTPUT_BIT_START + i);
                    dbg_printf("Relay %d (wildcard): Active publishers exist, will SET bit %d\n", 
                               i, MQTT_OUTPUT_BIT_START + i);
                }
            } else {
                // Specific publisher mapping
                std::string publisher_name = g_relayConfig.mapping_device[i];
                
                // Check if this specific publisher is still active
                bool is_publisher_active = false;
                auto it = publisherLastSeen.find(publisher_name);
                if (it != publisherLastSeen.end()) {
                    if (now - it->second <= stale_threshold) {
                        is_publisher_active = true;
                    }
                }
                
                if (is_publisher_active) {
                    set_bit(&output_bitmask, MQTT_OUTPUT_BIT_START + i);
                    dbg_printf("Relay %d (mapped to %s): Publisher is active, will SET bit %d\n", 
                               i, publisher_name.c_str(), MQTT_OUTPUT_BIT_START + i);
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
        init_gpio_states();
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
        //dbg_printf("  QoS: %d\n", qos);
        dbg_printf("  Payload: %.200s%s\n", payload.c_str(), payload.length() > 200 ? "..." : "");
        
        try {
            // Parse and save to database
            MessageParser::ParsedMessage parsed = MessageParser::parseAndSave(db, "MQTT", payload);
            
            tracker.updatePublisher(parsed.from); 
            
            dbg_printf("  Message Type: %s\n", parsed.messageType.c_str());
            dbg_printf("  Is GPIO Control: %s\n", parsed.isGPIOControl ? "Yes" : "No");
            
            if (parsed.isGPIOControl) {
                dbg_printf("  From: %s\n", parsed.from.c_str());
                dbg_printf("  Status: %s\n", parsed.status.c_str());
                dbg_printf("  Mask: %s\n", parsed.mask.c_str());
                
                dbg_printf("\n  🔧 Processing GPIO control...\n");
                
                apply_gpio_changes_filtered(parsed.from, parsed.status, parsed.mask, db);
                
                db.update_publisher_status(parsed.from, parsed.status, parsed.mask, topic);
                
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
    db_manager.reloadRelayConfig();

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
    for (int i = 0; i < MAX_RELAYS; i++) {
        if (g_relayConfig.control[i] == METHOD_MAPPING && 
            g_relayConfig.mapping_protocol[i] == METHOD_MAPPING_MQTT) {
            mqtt_relays++;
            std::string device = g_relayConfig.mapping_device[i].empty() ? 
                                "any" : g_relayConfig.mapping_device[i];
            dbg_printf("  Relay %2d: device='%s', input_bit=%d\n", 
                       i+1, device.c_str(), g_relayConfig.selected_input[i]);
        }
    }
    dbg_printf("  Total MQTT-controlled relays: %d/%d\n", mqtt_relays, MAX_RELAYS);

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
                err_printf("AWS client certificate not found: %s\n", aws_cert_path.c_str());
                return 1;
            }
            if (!file_exists(aws_key_path)) {
                err_printf("AWS private key not found: %s\n", aws_key_path.c_str());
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
                err_printf("Azure Event Grid client certificate not found: %s\n", cert.c_str());
                return 1;
            }
            if (!file_exists(key)) {
                err_printf("Azure Event Grid private key not found: %s\n", key.c_str());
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
                err_printf("TLS enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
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
            err_printf("✗ Connection attempt %d/%d failed: %s\n", 
                       retry_count + 1, MAX_RETRIES, e.what());
            retry_count++;
            if (retry_count < MAX_RETRIES) {
                dbg_printf("  Retrying in 5 seconds...\n");
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }
    }

    if (!connected) {
        err_printf("✗ Failed to connect after %d attempts\n", MAX_RETRIES);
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
            db_manager.reloadRelayConfig();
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
    db_manager.reloadRelayConfig();
    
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
    for (int i = 0; i < MAX_RELAYS; i++) {
        if (g_relayConfig.control[i] == METHOD_MAPPING && 
            g_relayConfig.mapping_protocol[i] == METHOD_MAPPING_MQTT) {
            mqtt_relays++;
            std::string device = g_relayConfig.mapping_device[i].empty() ? 
                                "any" : g_relayConfig.mapping_device[i];
            dbg_printf("  Relay %2d: device='%s', input_bit=%d\n", 
                       i+1, device.c_str(), g_relayConfig.selected_input[i]);
        }
    }
    dbg_printf("  Total MQTT-controlled relays: %d/%d\n", mqtt_relays, MAX_RELAYS);
    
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
            err_printf("TLS is enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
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
            err_printf("✗ Connection attempt %d/%d failed: %s\n", 
                       retry_count + 1, MAX_RETRIES, e.what());
            retry_count++;
            if (retry_count < MAX_RETRIES) {
                dbg_printf("  Retrying in 5 seconds...\n");
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }
    }
    
    if (!connected) {
        err_printf("✗ Failed to connect after %d attempts\n", MAX_RETRIES);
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
            db_manager.reloadRelayConfig();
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