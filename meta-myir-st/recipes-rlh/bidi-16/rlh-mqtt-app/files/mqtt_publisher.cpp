/**
 * @file mqtt_publisher.cpp
 * @brief MQTT Publisher Service for Industrial IoT Gateway
 * 
 * This application provides MQTT publishing functionality for industrial control systems.
 * It reads GPIO input states, publishes them to an MQTT broker, and maintains connection
 * status in a database. The service supports TLS encryption, authentication, and
 * configurable message formats (JSON/plain text).
 * 
 * Key Features:
 * - Reads 12 digital input channels via GPIO
 * - Supports input inversion and pairing configuration
 * - MQTT publishing with QoS levels 0, 1, 2
 * - TLS/SSL encryption support
 * - Username/password authentication
 * - Automatic reconnection with exponential backoff
 * - Database-backed configuration with runtime reload
 * - Connection status bitmask management in database
 * - Multiple message formats (JSON and plain text)
 * - Heartbeat mechanism for connection monitoring
 * 
 * @author System Administrator
 * @version 1.0
 * @date 2024
 */

#include <mqtt/client.h>
#include <mqtt/ssl_options.h>
#include <mysql/mysql.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <vector>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <sys/time.h> 
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <atomic>
#include <mutex>
#include <algorithm>

using json = nlohmann::json;

/* ============================================================
 *  Debug Macros
 * ============================================================ */
// #define DEBUG

/**
 * @def dbg_printf
 * @brief Debug printf macro - only prints when DEBUG is defined
 * @param fmt Format string
 * @param args... Variable arguments
 * @note Define DEBUG at compile time to enable debug output
 */
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#else
#define dbg_printf(fmt, args...)
#endif

/**
 * @def err_printf
 * @brief Error printf macro - always prints to stderr regardless of debug mode
 * @param fmt Format string
 * @param args... Variable arguments
 */
#define err_printf(fmt, args...) fprintf(stderr, fmt, ##args)

/* ============================================================
 *  GPIO Pin Definitions
 * ============================================================ */
/** 
 * @brief GPIO port mappings for 12 input channels
 * These correspond to physical GPIO pins on the embedded system
 */
#define INPUT_1S "PE0"   /**< Input channel 1 GPIO pin */
#define INPUT_2S "PD15"  /**< Input channel 2 GPIO pin */
#define INPUT_3S "PI2"   /**< Input channel 3 GPIO pin */
#define INPUT_4S "PC13"  /**< Input channel 4 GPIO pin */
#define INPUT_5S "PE0"   /**< Input channel 5 GPIO pin */
#define INPUT_6S "PD15"  /**< Input channel 6 GPIO pin */
#define INPUT_7S "PI2"   /**< Input channel 7 GPIO pin */
#define INPUT_8S "PC13"  /**< Input channel 8 GPIO pin */
#define INPUT_9S "PE0"   /**< Input channel 9 GPIO pin */
#define INPUT_10S "PD15" /**< Input channel 10 GPIO pin */
#define INPUT_11S "PI2"  /**< Input channel 11 GPIO pin */
#define INPUT_12S "PC13" /**< Input channel 12 GPIO pin */

/* ============================================================
 *  System Constants
 * ============================================================ */
#define MAX_INPUT_PORT 12      /**< Maximum number of input channels */
#define MAX_OUTPUT 12          /**< Maximum number of output channels */
#define MAX_INPUT_OUTPUT 24    /**< Total I/O channels (inputs + outputs) */

/** 
 * @brief Path to MQTT TLS CA certificate
 * Used for secure TLS connections to MQTT broker
 */
#define MQTT_TLS_CA "/etc/ssl/mqtt/certs/ca.crt"

/* ============================================================
 *  GPIO Port Array
 * ============================================================ */
/** 
 * @brief Array of GPIO port names for easy iteration
 * Index 0 corresponds to input channel 1, index 11 to channel 12
 */
const char *gpio_ports[MAX_INPUT_PORT] = {
    INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, INPUT_5S, INPUT_6S, 
    INPUT_7S, INPUT_8S, INPUT_9S, INPUT_10S, INPUT_11S, INPUT_12S};

/* ============================================================
 *  Configuration Structures
 * ============================================================ */

/**
 * @struct DBConfig
 * @brief Database connection configuration parameters
 */
struct DBConfig {
    std::string db = "smart_db";           /**< Database name */
    std::string user = "root";             /**< Database username */
    std::string password = "rlh@admin";    /**< Database password */
    std::string host = "localhost";        /**< Database host address */
    int port = 3306;                       /**< Database port number */
    std::string socket = "/var/lib/mysql/mysql.sock"; /**< Unix socket path */
};

/**
 * @struct MQTTConfig
 * @brief MQTT broker connection configuration
 * Matches the structure of mqtt_pub_conf table in database
 */
struct MQTTConfig {
    int enable = 0;               /**< Master enable/disable flag (1=enabled, 0=disabled) */
    std::string broker = "localhost"; /**< MQTT broker hostname/IP */
    int port = 1883;              /**< MQTT broker port (1883 for TCP, 8883 for TLS) */
    std::string client_id = "rlhrelay"; /**< MQTT client identifier */
    int login = 0;                /**< Enable authentication (1=yes, 0=no) */
    std::string username = "";    /**< MQTT username for authentication */
    std::string password = "";    /**< MQTT password for authentication */
    int tls = 0;                  /**< Enable TLS encryption (1=yes, 0=no) */
    int qos = 1;                  /**< MQTT Quality of Service level (0,1,2) */
    std::string topic = "mqtt_topic"; /**< MQTT publish topic */
    int msg_type = 0;             /**< Message format: 0=JSON, 1=Plain text */
    int connection = 0;           /**< Connection status flag (managed by system) */
};

/**
 * @struct InputConfig
 * @brief Input channel configuration from database
 */
struct InputConfig {
    std::vector<int> invert;  /**< Inversion flag for each channel (1=invert, 0=normal) */
    std::vector<int> pair;    /**< Pairing flag (1=include in messages, 0=exclude) */
};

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
 * @param i Bit position to set (0-23)
 * @note Only affects bits 0-23; bits outside this range are silently ignored
 * @warning No bounds checking beyond 0-23 range
 */
void set_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 24) return;
    *a |= (1UL << i);
}

/**
 * @brief Clear a specific bit in a 32-bit unsigned integer
 * @param a Pointer to the bitmask to modify
 * @param i Bit position to clear (0-23)
 * @note Only affects bits 0-23; bits outside this range are silently ignored
 */
void clear_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}

/**
 * @brief Check if a specific bit is set in a 32-bit unsigned integer
 * @param number Bitmask to examine
 * @param bit_position Bit position to check (0-23)
 * @return true if bit is set, false otherwise
 */
bool is_bit_set(uint32_t number, int bit_position) {
    return (number & (1UL << bit_position)) != 0;
}

/* ============================================================
 *  GPIO Control Functions
 * ============================================================ */

/**
 * @brief Read the current logic level of a GPIO pin
 * @param port GPIO port name (e.g., "PE0", "PD15")
 * @param level Output buffer to store the read level ('0' or '1')
 * @return Number of bytes read (1 on success), -1 on error
 * @note Reads from sysfs GPIO interface: /sys/class/gpio/{port}/value
 */
int gpio_get_level(const char *port, char *level) {
    int ret = 0;
    int fd;
    char value_path[255] = {'\0'};

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) return -1;

    ret = read(fd, level, 1);
    if (ret < 1) {
        close(fd);
        return -1;
    }
    close(fd);
    return ret;
}

/**
 * @brief Get the current status of all input channels as a bitmask
 * @param config Input configuration containing invert settings
 * @return 32-bit bitmask where bits 11-0 represent input channels 1-12
 * 
 * Bit mapping:
 * - Bit 0 = Input Channel 1
 * - Bit 1 = Input Channel 2
 * - ...
 * - Bit 11 = Input Channel 12
 * 
 * @note Invert setting flips the GPIO reading (0->1, 1->0)
 * @note Channels with read errors are treated as 0 (inactive)
 */
uint32_t get_input_status(const InputConfig &config) {
    int i;
    int ret;
    uint32_t currentvalue = 0;
    char clevel = 0;
    
    currentvalue = 0;
    for (i = 0; i < MAX_INPUT_PORT; i++) {
        clevel = '0';
        ret = gpio_get_level(gpio_ports[i], &clevel);
        if (ret < 0) continue;
        
        if (config.invert[i] == 0) {
            if (clevel == '0') set_bit(&currentvalue, i);
            else if (clevel == '1') clear_bit(&currentvalue, i);
        } else {
            if (clevel == '0') clear_bit(&currentvalue, i);
            else if (clevel == '1') set_bit(&currentvalue, i);
        }
    }
    return currentvalue;
}

/**
 * @brief Convert a 32-bit unsigned integer to a binary string representation
 * @param value The value to convert
 * @param num_bits Number of bits to display (default 24)
 * @return Binary string with most significant bit first
 * @note Useful for debugging bitmask values
 */
std::string bits_to_string(uint32_t value, int num_bits = 24) {
    std::string s;
    s.reserve(num_bits);
    for (int i = num_bits - 1; i >= 0; --i) {
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

/* ============================================================
 *  Network Utilities
 * ============================================================ */

/**
 * @brief Get all local IPv4 addresses from all network interfaces
 * @return Vector of IP address strings
 * 
 * Features:
 * - Excludes loopback interface (lo)
 * - Excludes CAN bus interface (can0)
 * - Excludes USB gadget interface (usb0)
 * - Returns all non-loopback IPv4 addresses
 * 
 * @note Used for populating the 'source' field in MQTT messages
 */
std::vector<std::string> get_all_local_ips() {
    std::vector<std::string> ips;
    struct ifaddrs* ifaddr;
    
    if (getifaddrs(&ifaddr) == -1) {
        err_printf("Failed to get network interfaces\n");
        return ips;
    }
    
    for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == nullptr) continue;
        
        // Check for IPv4 address
        if (ifa->ifa_addr->sa_family == AF_INET) {
            // Skip unwanted interfaces
            if (strcmp(ifa->ifa_name, "lo") == 0 || 
                strcmp(ifa->ifa_name, "can0") == 0 || 
                strcmp(ifa->ifa_name, "usb0") == 0) 
                continue;
            
            struct sockaddr_in* addr = (struct sockaddr_in*)ifa->ifa_addr;
            std::string ip = inet_ntoa(addr->sin_addr);
            
            // Add to list if not already present
            if (std::find(ips.begin(), ips.end(), ip) == ips.end()) {
                ips.push_back(ip);
                dbg_printf("Found interface %s with IP: %s\n", ifa->ifa_name, ip.c_str());
            }
        }
    }
    
    freeifaddrs(ifaddr);
    return ips;
}

/* ============================================================
 *  MQTT Message Generation
 * ============================================================ */

/**
 * @brief Generate MQTT message (JSON or plain text) with input status
 * @param pub_allowed_ip List of allowed destination IPs
 * @param config Input configuration (invert, pair settings)
 * @param changed_bits_mask Bitmask of changed input bits (for delta updates)
 * @param current_status Current input status bitmask
 * @param mqtt_msg_type Message type: 0=JSON, 1=Plain text
 * @return Formatted message string ready for publishing
 * 
 * Message Formats:
 * 
 * Plain Text (msg_type=1):
 * destination:192.168.1.100, 192.168.1.101
 * source:192.168.1.50
 * INPUT1:1
 * INPUT2:0
 * ...
 * 
 * JSON (msg_type=0):
 * {
 *   "destination": ["192.168.1.100", "192.168.1.101"],
 *   "source": "192.168.1.50",
 *   "INPUT1": 1,
 *   "INPUT2": 0,
 *   ...
 * }
 * 
 * @note Only paired channels (pair=1) are included in the message
 */
std::string generate_mqtt_message(
    const std::vector<std::string>& pub_allowed_ip,
    const InputConfig& config,
    uint32_t changed_bits_mask,
    uint32_t current_status,
    int mqtt_msg_type) {
    
    // Get IPs once and reuse
    std::vector<std::string> source_ips = get_all_local_ips();
    
    // Build source string from the IPs
    std::string source;
    if (source_ips.empty()) {
        source = "Unknown";
    } else {
        for (size_t i = 0; i < source_ips.size(); i++) {
            if (i > 0) source += ", ";
            source += source_ips[i];
        }
    }
    
    if (mqtt_msg_type == 1) {
        // Plain text format
        std::string message = "destination:";
        for (size_t i = 0; i < pub_allowed_ip.size(); i++) {
            if (i > 0) message += ", ";
            message += pub_allowed_ip[i];
        }
        message += "\n";
        message += "source:" + source + "\n";
        
        // Add all paired input channels
        for (int i = 0; i < MAX_INPUT_PORT; i++) {
            if (config.pair[i] == 1) {
                int bit_value = is_bit_set(current_status, i) ? 1 : 0;
                message += "INPUT" + std::to_string(i + 1) + ":" + 
                          std::to_string(bit_value) + "\n";
            }
        }
        
        // Remove trailing newline
        if (!message.empty() && message.back() == '\n') {
            message.pop_back();
        }
        
        return message;
    } else {
        // JSON format
        json message;
        message["destination"] = pub_allowed_ip;
        
        // Handle source as either string or array based on number of IPs
        if (source_ips.size() == 1) {
            message["source"] = source_ips[0];
        } else {
            message["source"] = source_ips;  // Array of IPs
        }
        
        for (int i = 0; i < MAX_INPUT_PORT; i++) {
            if (config.pair[i] == 1) {
                int bit_value = is_bit_set(current_status, i) ? 1 : 0;
                message["INPUT" + std::to_string(i + 1)] = bit_value;
            }
        }
        
        return message.dump(2);
    }
}

/* ============================================================
 *  Database Bitmask Management
 * ============================================================ */

/**
 * @brief Set MQTT connection bitmask (bits 11-0) to indicate connected state
 * @param conn MySQL connection handle
 * @return true on success, false on failure
 * 
 * When MQTT publisher successfully connects to broker:
 * - Sets all input bits (bits 11-0) to 1 (0xFFF)
 * - Preserves output bits (bits 23-12) unchanged
 * - Updates overall_bitmask as OR of TCP|MQTT|DDS
 * 
 * Bitmask Layout:
 * - Bits 23-12: Output connection status (preserved, not modified)
 * - Bits 11-0:  Input/MQTT connection status (all 1's = connected)
 * 
 * @note This function is called from MQTTCallback::connected()
 */
bool setMQTTConnectedBitmask(MYSQL* conn) {
    if (!conn) {
        err_printf("setMQTTConnectedBitmask: Invalid MySQL connection\n");
        return false;
    }
    
    // Read current MQTT bitmask first to preserve output bits
    uint32_t current_mqtt_bitmask = 0;
    const char* read_query = "SELECT mqtt_bitmask FROM connection_status WHERE id = 1";
    
    if (mysql_query(conn, read_query) != 0) {
        err_printf("Failed to read current mqtt_bitmask: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (result) {
        MYSQL_ROW row = mysql_fetch_row(result);
        if (row && row[0]) {
            current_mqtt_bitmask = (uint32_t)atoi(row[0]);
        }
        mysql_free_result(result);
    }
    
    // Store old input bits for logging
    uint32_t old_input_bits = current_mqtt_bitmask & 0xFFF;
    
    // Clear only the input bits (bits 11-0)
    for (int i = 0; i <= 11; i++) {
        current_mqtt_bitmask &= ~(1 << i);
    }
    
    // Set all input bits to 1 (connected)
    for (int i = 0; i <= 11; i++) {
        current_mqtt_bitmask |= (1 << i);
    }
    
    // If no change, return early
    if ((current_mqtt_bitmask & 0xFFF) == old_input_bits) {
        dbg_printf("MQTT input bits already set to 0x%03X (connected), no update needed\n", old_input_bits);
        return true;
    }
    
    // Read current TCP and DDS bitmasks to calculate overall_bitmask
    uint32_t tcp_bitmask = 0;
    uint32_t dds_bitmask = 0;
    const char* read_all_query = "SELECT tcp_bitmask, dds_bitmask FROM connection_status WHERE id = 1";
    
    if (mysql_query(conn, read_all_query) != 0) {
        err_printf("Failed to read TCP/DDS bitmasks: %s\n", mysql_error(conn));
    } else {
        MYSQL_RES* result2 = mysql_store_result(conn);
        if (result2) {
            MYSQL_ROW row = mysql_fetch_row(result2);
            if (row) {
                if (row[0]) tcp_bitmask = (uint32_t)atoi(row[0]);
                if (row[1]) dds_bitmask = (uint32_t)atoi(row[1]);
            }
            mysql_free_result(result2);
        }
    }
    
    // Calculate overall_bitmask as OR of all three
    uint32_t overall_bitmask = tcp_bitmask | current_mqtt_bitmask | dds_bitmask;
    
    // Update the database
    char update_query[512];
    snprintf(update_query, sizeof(update_query), 
             "UPDATE connection_status SET mqtt_bitmask = %u, overall_bitmask = %u WHERE id = 1",
             current_mqtt_bitmask, overall_bitmask);
    
    if (mysql_query(conn, update_query) != 0) {
        err_printf("Failed to set MQTT connected bitmask: %s\n", mysql_error(conn));
        return false;
    }
    
    dbg_printf("MQTT connected: Setting input bits to 0x%03X (output bits preserved: 0x%03X)\n",
               current_mqtt_bitmask & 0xFFF, (current_mqtt_bitmask >> 12) & 0xFFF);
    
    return true;
}

/**
 * @brief Clear MQTT connection bitmask (bits 11-0) to indicate disconnected state
 * @param conn MySQL connection handle
 * @return true on success, false on failure
 * 
 * When MQTT publisher disconnects from broker:
 * - Clears all input bits (bits 11-0) to 0 (0x000)
 * - Preserves output bits (bits 23-12) unchanged
 * - Updates overall_bitmask as OR of TCP|MQTT|DDS
 * 
 * Bitmask Layout:
 * - Bits 23-12: Output connection status (preserved, not modified)
 * - Bits 11-0:  Input/MQTT connection status (all 0's = disconnected)
 * 
 * @note This function is called from MQTTCallback::connection_lost()
 */
bool clearMQTTDisconnectedBitmask(MYSQL* conn) {
    if (!conn) {
        err_printf("clearMQTTDisconnectedBitmask: Invalid MySQL connection\n");
        return false;
    }
    
    // Read current MQTT bitmask first to preserve output bits
    uint32_t current_mqtt_bitmask = 0;
    const char* read_query = "SELECT mqtt_bitmask FROM connection_status WHERE id = 1";
    
    if (mysql_query(conn, read_query) != 0) {
        err_printf("Failed to read current mqtt_bitmask: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (result) {
        MYSQL_ROW row = mysql_fetch_row(result);
        if (row && row[0]) {
            current_mqtt_bitmask = (uint32_t)atoi(row[0]);
        }
        mysql_free_result(result);
    }
    
    // Store old input bits for logging
    uint32_t old_input_bits = current_mqtt_bitmask & 0xFFF;
    
    // Clear only the input bits (bits 11-0)
    for (int i = 0; i <= 11; i++) {
        current_mqtt_bitmask &= ~(1 << i);
    }
    
    // If no change, return early
    if ((current_mqtt_bitmask & 0xFFF) == old_input_bits) {
        dbg_printf("MQTT input bits already cleared (0x%03X), no update needed\n", old_input_bits);
        return true;
    }
    
    // Read current TCP and DDS bitmasks to calculate overall_bitmask
    uint32_t tcp_bitmask = 0;
    uint32_t dds_bitmask = 0;
    const char* read_all_query = "SELECT tcp_bitmask, dds_bitmask FROM connection_status WHERE id = 1";
    
    if (mysql_query(conn, read_all_query) != 0) {
        err_printf("Failed to read TCP/DDS bitmasks: %s\n", mysql_error(conn));
    } else {
        MYSQL_RES* result2 = mysql_store_result(conn);
        if (result2) {
            MYSQL_ROW row = mysql_fetch_row(result2);
            if (row) {
                if (row[0]) tcp_bitmask = (uint32_t)atoi(row[0]);
                if (row[1]) dds_bitmask = (uint32_t)atoi(row[1]);
            }
            mysql_free_result(result2);
        }
    }
    
    // Calculate overall_bitmask as OR of all three
    uint32_t overall_bitmask = tcp_bitmask | current_mqtt_bitmask | dds_bitmask;
    
    // Update the database
    char update_query[512];
    snprintf(update_query, sizeof(update_query), 
             "UPDATE connection_status SET mqtt_bitmask = %u, overall_bitmask = %u WHERE id = 1",
             current_mqtt_bitmask, overall_bitmask);
    
    if (mysql_query(conn, update_query) != 0) {
        err_printf("Failed to clear MQTT disconnected bitmask: %s\n", mysql_error(conn));
        return false;
    }
    
    dbg_printf("MQTT disconnected: Clearing input bits to 0x%03X (output bits preserved: 0x%03X)\n",
               current_mqtt_bitmask & 0xFFF, (current_mqtt_bitmask >> 12) & 0xFFF);
    
    return true;
}

/* ============================================================
 *  Database Manager Class
 * ============================================================ */

/**
 * @class DatabaseManager
 * @brief Manages all database operations for configuration retrieval
 * 
 * This class handles:
 * - MySQL connection management
 * - MQTT configuration retrieval
 * - Input channel configuration retrieval
 * - Allowed IP addresses retrieval
 * 
 * Each method opens and closes its own database connection to ensure
 * connection freshness and prevent connection leaks.
 * 
 * @note Uses mysql_library_init() and mysql_library_end() for thread safety
 */
class DatabaseManager {
private:
    DBConfig config;  /**< Database connection parameters */
    
public:
    /**
     * @brief Constructor - Initializes MySQL library
     */
    DatabaseManager() {
        mysql_library_init(0, nullptr, nullptr);
    }
    
    /**
     * @brief Destructor - Cleans up MySQL library
     */
    ~DatabaseManager() {
        mysql_library_end();
    }
    
    /**
     * @brief Fetch MQTT configuration from mqtt_pub_conf table
     * @return MQTTConfig structure containing all settings
     * @note Returns default values if query fails
     */
    MQTTConfig fetchMQTTConfig() {
        MQTTConfig mqtt_conf;
        MYSQL* conn = nullptr;
        
        conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() failed\n");
            return mqtt_conf;
        }
        
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(), 
                                config.password.c_str(), config.db.c_str(), 
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect() failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return mqtt_conf;
        }
        
        std::string query = "SELECT * FROM mqtt_pub_conf LIMIT 1;";
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchMQTTConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return mqtt_conf;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                mqtt_conf.enable = row[0] ? atoi(row[0]) : 0;
                mqtt_conf.broker = row[1] ? row[1] : "localhost";
                mqtt_conf.port = row[2] ? atoi(row[2]) : 1883;
                mqtt_conf.client_id = row[3] ? row[3] : "rlhrelay";
                mqtt_conf.login = row[4] ? atoi(row[4]) : 0;
                mqtt_conf.username = row[5] ? row[5] : "";
                mqtt_conf.password = row[6] ? row[6] : "";
                mqtt_conf.tls = row[7] ? atoi(row[7]) : 0;
                mqtt_conf.qos = row[8] ? atoi(row[8]) : 1;
                mqtt_conf.topic = row[9] ? row[9] : "mqtt_topic";
                mqtt_conf.msg_type = row[10] ? atoi(row[10]) : 0;
                mqtt_conf.connection = row[11] ? atoi(row[11]) : 0;
            }
            mysql_free_result(result);
        }
        
        mysql_close(conn);
        return mqtt_conf;
    }
    
    /**
     * @brief Fetch input configuration from input table
     * @return InputConfig structure with invert and pair settings for all channels
     * @note Returns default values (all zeros) if query fails
     */
    InputConfig fetchInputConfig() {
        InputConfig input_conf;
        input_conf.invert.assign(MAX_INPUT_PORT, 0);
        input_conf.pair.assign(MAX_INPUT_PORT, 0);
        MYSQL* conn = nullptr;
        
        conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() failed\n");
            return input_conf;
        }
        
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(), 
                                config.password.c_str(), config.db.c_str(), 
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect() failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return input_conf;
        }
        
        std::string query = "SELECT invert, pair FROM input LIMIT " + std::to_string(MAX_INPUT_PORT);
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchInputConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return input_conf;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_INPUT_PORT) {
                input_conf.invert[i] = row[0] ? atoi(row[0]) : 0;
                input_conf.pair[i] = row[1] ? atoi(row[1]) : 0;
                i++;
            }
            mysql_free_result(result);
        }
        
        mysql_close(conn);
        return input_conf;
    }
    
    /**
     * @brief Fetch list of allowed destination IPs from pub_allowed_ip table
     * @return Vector of IP address strings
     * @note Returns empty vector if query fails
     */
    std::vector<std::string> fetchAllowedIPs() {
        std::vector<std::string> ips;
        MYSQL* conn = nullptr;
        
        conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() failed\n");
            return ips;
        }
        
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(), 
                                config.password.c_str(), config.db.c_str(), 
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect() failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return ips;
        }
        
        std::string query = "SELECT ip FROM pub_allowed_ip;";
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchAllowedIPs query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return ips;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result))) {
                if (row[0]) {
                    ips.push_back(row[0]);
                }
            }
            mysql_free_result(result);
        }
        
        mysql_close(conn);
        return ips;
    }
};

/* ============================================================
 *  MQTT Callback Handler
 * ============================================================ */

/**
 * @class MQTTCallback
 * @brief Handles MQTT client connection events and updates database bitmask accordingly
 * 
 * This callback class monitors MQTT connection state and updates the
 * connection_status table in the database to reflect current connectivity.
 * 
 * Connection States:
 * - Connected: Sets all MQTT input bits (11-0) to 1
 * - Disconnected: Clears all MQTT input bits (11-0) to 0
 * 
 * @note Implements mqtt::callback interface from Paho MQTT library
 */
class MQTTCallback : public virtual mqtt::callback {
private:
    MYSQL* mysql_conn;  /**< MySQL connection for bitmask updates */
    
public:
    /**
     * @brief Constructor for MQTTCallback
     * @param conn Active MySQL connection handle
     * @note The connection must remain valid for the lifetime of this object
     */
    MQTTCallback(MYSQL* conn) : mysql_conn(conn) {}
    
    /**
     * @brief Called when successfully connected to MQTT broker
     * @param cause Connection cause string (e.g., "success")
     * 
     * Actions:
     * - Sets all MQTT input bits (bits 11-0) to 1 in connection_status table
     * - Preserves output bits (bits 23-12)
     * - Updates overall_bitmask
     */
    void connected(const std::string& /*cause*/) override {
        dbg_printf("Connected to MQTT Broker!\n");
        
        if (mysql_conn) {
            dbg_printf("Setting MQTT input bits to connected state...\n");
            if (setMQTTConnectedBitmask(mysql_conn)) {
                dbg_printf("Successfully set MQTT input bits to connected state\n");
            } else {
                err_printf("Failed to set MQTT input bits to connected state\n");
            }
        }
    }
    
    /**
     * @brief Called when connection to MQTT broker is lost
     * @param cause Reason for disconnection (e.g., "Network error", "Not authorized")
     * 
     * Actions:
     * - Clears all MQTT input bits (bits 11-0) to 0 in connection_status table
     * - Preserves output bits (bits 23-12)
     * - Updates overall_bitmask
     */
    void connection_lost(const std::string& cause) override {
        dbg_printf("Disconnected from MQTT Broker: %s\n", cause.empty() ? "unknown reason" : cause.c_str());
        
        if (mysql_conn) {
            dbg_printf("Clearing MQTT input bits due to connection loss...\n");
            if (clearMQTTDisconnectedBitmask(mysql_conn)) {
                dbg_printf("Successfully cleared MQTT input bits to disconnected state\n");
            } else {
                err_printf("Failed to clear MQTT input bits to disconnected state\n");
            }
        }
        
        if (cause == "Not authorized") {
            err_printf("Not authorized.\n");
        } else if (!cause.empty()) {
            err_printf("Unexpected disconnection: %s\n", cause.c_str());
        }
    }
    
    /**
     * @brief Called when message delivery is complete
     * @param token Delivery token for the completed message
     * @note Not used for publisher applications but required by interface
     */
    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override {
        // Not needed for publisher
    }
};

/* ============================================================
 *  Configuration Reload Thread
 * ============================================================ */

/**
 * @brief Background thread that periodically reloads configuration
 * @param config Reference to input configuration to update
 * @param allowed_ips Reference to allowed IPs vector to update
 * @param running Atomic flag to control thread execution
 * @param db_manager Database manager instance for queries
 * 
 * This thread runs every 10 seconds and:
 * - Refreshes input channel configuration (invert, pair settings)
 * - Refreshes allowed destination IPs list
 * - Updates the shared configuration structures atomically
 * 
 * @note Runs until 'running' flag is set to false
 */
void configReloadThread(InputConfig &config, std::vector<std::string> &allowed_ips, 
                        std::atomic<bool> &running, DatabaseManager &db_manager) {
    dbg_printf("Configuration reload thread started (every 10 seconds)\n");
    
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
        InputConfig new_config = db_manager.fetchInputConfig();
        std::vector<std::string> new_allowed_ips = db_manager.fetchAllowedIPs();
        
        config.invert = new_config.invert;
        config.pair = new_config.pair;
        allowed_ips = new_allowed_ips;
        
        dbg_printf("Reloaded input configuration and allowed IPs\n");
    }
}

/* ============================================================
 *  Timing Constants
 * ============================================================ */
const long INPUT_STATE_CHECK_INTERVAL_US = 5000;    /**< 5ms between GPIO reads */
const long PUBLISH_INTERVAL_US = 1500000;           /**< 1.5 seconds between rate publishes */
const long HEARTBEAT_INTERVAL_US = 10000000;        /**< 10 seconds between heartbeats */

/* ============================================================
 *  Main Function
 * ============================================================ */

/**
 * @brief Main entry point for MQTT Publisher service
 * @return 0 on success, non-zero on failure
 * 
 * The MQTT Publisher service provides:
 * 
 * 1. Configuration Management:
 *    - Reads MQTT broker settings from database
 *    - Reads input channel configuration (invert, pair)
 *    - Reads allowed destination IPs
 *    - Automatically reloads configuration every 10 seconds
 * 
 * 2. GPIO Monitoring:
 *    - Reads 12 digital input channels at 5ms intervals
 *    - Applies inversion settings per channel
 *    - Detects state changes for immediate publishing
 * 
 * 3. MQTT Publishing:
 *    - Supports TCP and TLS connections
 *    - Supports username/password authentication
 *    - Configurable QoS levels (0, 1, 2)
 *    - Automatic reconnection on connection loss
 *    - Message formats: JSON or plain text
 * 
 * 4. Publishing Triggers (priority order):
 *    - Immediate: State change detected (instant publish)
 *    - Rate: Every 1.5 seconds (regular updates)
 *    - Heartbeat: Every 10 seconds (keep-alive)
 * 
 * 5. Database Integration:
 *    - Sets MQTT bitmask (bits 11-0 all 1's) on connect
 *    - Clears MQTT bitmask (bits 11-0 all 0's) on disconnect
 *    - Preserves output bits (bits 23-12) for other protocols
 * 
 * Bitmask Meaning:
 * - MQTT bitmask bits 11-0 = 0xFFF: Publisher is connected to broker
 * - MQTT bitmask bits 11-0 = 0x000: Publisher is disconnected from broker
 * 
 * @note Runs indefinitely until terminated by signal
 * @note Requires proper GPIO sysfs interface setup
 * @note Requires MySQL database access
 * @note Requires MQTT broker network access
 */
int main() {
    try {
        DatabaseManager db_manager;
        
        MQTTConfig mqtt_conf = db_manager.fetchMQTTConfig();
        std::vector<std::string> allowed_ips = db_manager.fetchAllowedIPs();
        InputConfig input_conf = db_manager.fetchInputConfig();
        
        dbg_printf("MQTT Configuration: broker=%s, port=%d, topic=%s, qos=%d, tls=%d\n",
                   mqtt_conf.broker.c_str(), mqtt_conf.port, mqtt_conf.topic.c_str(), 
                   mqtt_conf.qos, mqtt_conf.tls);
        
        dbg_printf("Allowed IPs count: %zu\n", allowed_ips.size());
        
        if (mqtt_conf.enable != 1) {
            dbg_printf("MQTT client is disabled in configuration.\n");
            return 0;
        }
        
        // Initialize database connection for bitmask updates
        MYSQL* bitmask_conn = mysql_init(nullptr);
        if (!bitmask_conn) {
            err_printf("mysql_init() for bitmask connection failed\n");
            return 1;
        }
        
        if (!mysql_real_connect(bitmask_conn, "localhost", "root", "rlh@admin", 
                                "smart_db", 3306, nullptr, 0)) {
            err_printf("mysql_real_connect() for bitmask connection failed: %s\n", 
                       mysql_error(bitmask_conn));
            mysql_close(bitmask_conn);
            return 1;
        }
        
        // Setup MQTT connection options
        mqtt::connect_options connOpts;
        connOpts.set_keep_alive_interval(60);
        connOpts.set_clean_session(true);
        connOpts.set_automatic_reconnect(true);
        
        if (mqtt_conf.login == 1) {
            if (!mqtt_conf.username.empty() && !mqtt_conf.password.empty()) {
                connOpts.set_user_name(mqtt_conf.username);
                connOpts.set_password(mqtt_conf.password);
                dbg_printf("Using authentication: %s\n", mqtt_conf.username.c_str());
            } else {
                err_printf("[WARNING] Login enabled but no username/password provided!\n");
            }
        }
        
        // Build server URI with appropriate protocol
        std::string serverURI;
        if (mqtt_conf.tls == 1) {
            if (file_exists(MQTT_TLS_CA)) {
                dbg_printf("Enabling TLS using CA: %s\n", MQTT_TLS_CA);
                
                mqtt::ssl_options ssl_opts;
                ssl_opts.set_trust_store(MQTT_TLS_CA);
                ssl_opts.set_verify(true);
                connOpts.set_ssl(ssl_opts);
                
                serverURI = "ssl://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
                dbg_printf("TLS enabled successfully\n");
            } else {
                err_printf("TLS is enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
                mysql_close(bitmask_conn);
                return 1;
            }
        } else {
            serverURI = "tcp://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
        }
        
        dbg_printf("Server URI: %s\n", serverURI.c_str());
        
        // Create MQTT client and set callbacks
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        MQTTCallback cb(bitmask_conn);
        client_with_uri.set_callback(cb);
        
        dbg_printf("Attempting to connect to broker at %s\n", serverURI.c_str());
        
        // Connect with retry loop
        bool connected = false;
        while (!connected) {
            try {
                mqtt::token_ptr tok = client_with_uri.connect(connOpts);
                tok->wait();
                connected = true;
                dbg_printf("Connected to the broker successfully.\n");
            } catch (const mqtt::exception& e) {
                err_printf("Connection failed: %s\n", e.what());
                dbg_printf("Retrying connection in 5 seconds...\n");
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }
        
        client_with_uri.start_consuming();
        
        // Initialize timing variables
        struct timeval last_state_check = {0, 0};
        struct timeval last_publish = {0, 0};
        struct timeval last_heartbeat = {0, 0};
        struct timeval now;
        
        uint32_t current_status = 0;
        uint32_t last_published_status = get_input_status(input_conf);
        int message_count = 0;
        bool state_changed = false;
        
        gettimeofday(&last_state_check, NULL);
        gettimeofday(&last_publish, NULL);
        gettimeofday(&last_heartbeat, NULL);
        
        dbg_printf("Starting main publish loop with time-based approach...\n");
        dbg_printf("  - Input check interval: %ld us (%ld ms)\n", 
                   INPUT_STATE_CHECK_INTERVAL_US, INPUT_STATE_CHECK_INTERVAL_US/1000);
        dbg_printf("  - Rate publish interval: %ld us (%.1f seconds)\n", 
                   PUBLISH_INTERVAL_US, PUBLISH_INTERVAL_US/1000000.0);
        dbg_printf("  - Heartbeat interval: %ld us (%ld seconds)\n", 
                   HEARTBEAT_INTERVAL_US, HEARTBEAT_INTERVAL_US/1000000);
        
        // Start configuration reload thread
        std::atomic<bool> reload_thread_running{true};
        std::thread reload_thread(configReloadThread, std::ref(input_conf), 
                                  std::ref(allowed_ips), std::ref(reload_thread_running), 
                                  std::ref(db_manager));
        
        // Main processing loop
        while (true) {
            gettimeofday(&now, NULL);
            
            // Calculate elapsed times in microseconds
            long state_check_elapsed = (now.tv_sec - last_state_check.tv_sec) * 1000000L + 
                                        (now.tv_usec - last_state_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000L + 
                                   (now.tv_usec - last_publish.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000L + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            // Task 1: Check GPIO states every 5ms
            if (state_check_elapsed >= INPUT_STATE_CHECK_INTERVAL_US) {
                current_status = get_input_status(input_conf);
                last_state_check = now;
                
                if (current_status != last_published_status) {
                    state_changed = true;
                    dbg_printf("GPIO changed: 0x%s -> 0x%s\n", 
                               bits_to_string(last_published_status).c_str(), 
                               bits_to_string(current_status).c_str());
                } else {
                    state_changed = false;
                }
            }
            
            // Task 2: Determine if publishing is needed
            bool should_publish = false;
            const char* publish_reason = "";
            
            // Priority 1: Publish immediately on state change
            if (state_changed) {
                should_publish = true;
                publish_reason = "state change";
                last_publish = now;      // Reset rate timer
                last_heartbeat = now;    // Reset heartbeat timer
                dbg_printf("State change detected - sending immediate message\n");
            }
            // Priority 2: Publish at configured rate (1.5 seconds)
            else if (publish_elapsed >= PUBLISH_INTERVAL_US) {
                should_publish = true;
                publish_reason = "rate";
                last_publish = now;
                dbg_printf("Rate publish (every %.1f seconds)\n", PUBLISH_INTERVAL_US / 1000000.0);
            }
            // Priority 3: Heartbeat every 10 seconds
            else if (heartbeat_elapsed >= HEARTBEAT_INTERVAL_US) {
                should_publish = true;
                publish_reason = "heartbeat";
                last_heartbeat = now;
                dbg_printf("Heartbeat publish (every %ld seconds)\n", HEARTBEAT_INTERVAL_US / 1000000);
            }
            
            // Perform publishing if needed
            if (should_publish) {
                uint32_t changed_mask = (state_changed) ? (last_published_status ^ current_status) : 0;
                
                std::string message = generate_mqtt_message(allowed_ips, input_conf, 
                                                             changed_mask, current_status, 
                                                             mqtt_conf.msg_type);
                
                dbg_printf("Publishing message (reason=%s): %s\n", publish_reason, message.c_str());
                
                try {
                    mqtt::message_ptr pubmsg = mqtt::make_message(mqtt_conf.topic, message, 
                                                                   mqtt_conf.qos, false);
                    client_with_uri.publish(pubmsg);
                    dbg_printf("Published #%d: status=0x%s, reason=%s\n", 
                               message_count, 
                               bits_to_string(current_status).c_str(), 
                               publish_reason);
                    
                    last_published_status = current_status;
                    message_count++;
                    state_changed = false;  // Clear the flag after publishing
                    
                } catch (const mqtt::exception& e) {
                    err_printf("Failed to publish message: %s\n", e.what());
                }
            }
            
            // Sleep for 1ms to prevent CPU spinning
            usleep(1000);
        }
        
        // Cleanup (unreachable in infinite loop, but included for completeness)
        reload_thread_running = false;
        if (reload_thread.joinable()) {
            reload_thread.join();
        }
        
        mysql_close(bitmask_conn);
        client_with_uri.disconnect()->wait();
        client_with_uri.stop_consuming();
        
    } catch (const std::exception& e) {
        err_printf("Fatal error: %s\n", e.what());
        return 1;
    }
    
    return 0;
}
