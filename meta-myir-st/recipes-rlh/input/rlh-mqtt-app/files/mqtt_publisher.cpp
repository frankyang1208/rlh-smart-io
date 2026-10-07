/**
 * @file mqtt_publisher.cpp
 * @brief MQTT Publisher Service for Industrial IoT Gateway
 * 
 * This application provides MQTT publishing functionality for industrial control systems.
 * It reads GPIO input states, publishes them to an MQTT broker, and maintains connection
 * status in a database. The service supports TLS encryption, authentication, AWS IoT Core,
 * and configurable message formats.
 * 
 * Key Features:
 * - Reads 8 digital input channels via GPIO
 * - Supports input inversion configuration
 * - MQTT publishing with QoS levels 0, 1, 2
 * - TLS/SSL encryption support
 * - AWS IoT Core support with certificate-based authentication
 * - Username/password authentication
 * - Automatic reconnection with exponential backoff
 * - Database-backed configuration with runtime reload
 * - Connection status bitmask management in database
 * - Multiple message formats (JSON and plain text)
 * - Heartbeat mechanism for connection monitoring
 * 
 * @author System Administrator
 * @version 2.0
 * @date 2026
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
#define DEBUG
 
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
 *  GPIO Pin Definitions (8 INPUT channels only)
 * ============================================================ */
/** 
 * @brief GPIO port mappings for 8 input channels
 * These correspond to physical GPIO pins on the embedded system
 */
#define INPUT_1     "PE0" 
#define INPUT_2     "PD15"
#define INPUT_3     "PI2"
#define INPUT_4     "PC13" 
#define INPUT_5     "PE10"
#define INPUT_6     "PD14"
#define INPUT_7     "PG7"
#define INPUT_8     "PE11"
 
/* ============================================================
 *  System Constants
 * ============================================================ */
#define MAX_INPUT_PORT 8      /**< Maximum number of input channels (8) */

/** 
 * @brief Path to MQTT TLS CA certificate
 * Used for secure TLS connections to MQTT broker
 */
#define MQTT_TLS_CA "/etc/ssl/mqtt/certs/ca.crt"

/** 
 * @brief Path to AWS IoT Core certificates directory
 */
#define AWS_CERTS_DIR "/etc/ssl/mqtt/certs/aws/"

/** 
 * @brief AWS IoT Core certificate file names
 */
#define AWS_CLIENT_CERT AWS_CERTS_DIR "client.crt"
#define AWS_PRIVATE_KEY AWS_CERTS_DIR "client.key"
#define AWS_ROOT_CA AWS_CERTS_DIR "root-CA.crt"


/* ============================================================
 *  GPIO Port Array
 * ============================================================ */
/** 
 * @brief Array of GPIO port names for easy iteration
 * Index 0 corresponds to input channel 1, index 7 to channel 8
 */
const char *gpio_ports[MAX_INPUT_PORT] = {
    INPUT_1, INPUT_2, INPUT_3, INPUT_4, 
    INPUT_5, INPUT_6, INPUT_7, INPUT_8};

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
#if 0 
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
#endif

/**
 * @struct MQTTConfig
 * @brief MQTT broker connection configuration
 * Matches the structure of mqtt_pub_conf table in database
 */
struct MQTTConfig {
    int enable = 0;               /**< Master enable/disable flag (1=enabled, 0=disabled) */
    std::string broker = "localhost"; /**< MQTT broker hostname/IP */
    int port = 1883;              /**< MQTT broker port (1883 for TCP, 8883 for TLS) */
    std::string client_id = "rlhinput8"; /**< MQTT client identifier */
    int login = 0;                /**< Enable authentication (1=yes, 0=no) */
    std::string username = "";    /**< MQTT username for authentication */
    std::string password = "";    /**< MQTT password for authentication */
    int tls = 0;                  /**< Enable TLS encryption (1=yes, 0=no) */
    int qos = 1;                  /**< MQTT Quality of Service level (0,1,2) */
    std::string topic = "mqtt_topic"; /**< MQTT publish topic */
    int msg_type = 0;             /**< Message format: 0=JSON, 1=Plain text */
    int connection = 0;           /**< Connection status flag (managed by system) */
    
    // ----- NEW: AWS IoT Core fields -----
    std::string broker_type = "general";       /**< "general" or "aws" */
    std::string aws_endpoint = "";             /**< AWS IoT Core endpoint */
    std::string aws_region = "";               /**< AWS region */
    std::string aws_thing_name = "";           /**< AWS Thing name (used as client ID) */
    std::string aws_client_cert = "";          /**< Client certificate path */
    std::string aws_private_key = "";          /**< Private key path */
    std::string aws_ca_cert = "";              /**< Root CA certificate path */
    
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
 * @param i Bit position to set (0-7 for 8 channels)
 * @note Only affects bits 0-7; bits outside this range are silently ignored
 * @warning No bounds checking beyond 0-7 range
 */
void set_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 32) return;
    *a |= (1UL << i);
}

/**
 * @brief Clear a specific bit in a 32-bit unsigned integer
 * @param a Pointer to the bitmask to modify
 * @param i Bit position to clear (0-7 for 8 channels)
 * @note Only affects bits 0-7; bits outside this range are silently ignored
 */
void clear_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 32) return;
    *a &= ~(1UL << i);
}

/**
 * @brief Check if a specific bit is set in a 32-bit unsigned integer
 * @param number Bitmask to examine
 * @param bit_position Bit position to check (0-7 for 8 channels)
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
 * @return 32-bit bitmask where bits 7-0 represent input channels 1-8
 * 
 * Bit mapping:
 * - Bit 0 = Input Channel 1
 * - Bit 1 = Input Channel 2
 * - ...
 * - Bit 7 = Input Channel 8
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
 * @param num_bits Number of bits to display (default 8)
 * @return Binary string with most significant bit first
 * @note Useful for debugging bitmask values
 */
std::string bits_to_string(uint32_t value, int num_bits = 8) {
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
#if 0 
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


/**
 * @brief Generate MQTT message (JSON format) with input status for GPIO control
 * @param pub_allowed_ip List of allowed destination IPs (not used in current format)
 * @param config Input configuration (invert, pair settings)
 * @param changed_bits_mask Bitmask of changed input bits (for delta updates)
 * @param current_status Current input status bitmask
 * @param mqtt_msg_type Message type: 0=JSON (GPIO control), 1=Plain text (deprecated, treated as JSON)
 * @return Formatted JSON message string ready for publishing
 * 
 * Message Format:
 * {
 *   "from": "192.168.1.50",
 *   "status": "10101010001...",
 *   "mask": "101011111..."
 * }
 * 
 * @note Only paired channels (pair=1) are included in the status and mask strings
 */
std::string generate_mqtt_message(
    const InputConfig& config,
    uint32_t current_status) {
    
    // Get IPs once and reuse
    std::vector<std::string> source_ips = get_all_local_ips();
    
    // Build source string (use first IP or comma-separated if multiple)
    std::string source;
    if (source_ips.empty()) {
        source = "Unknown";
    } else {
        for (size_t i = 0; i < source_ips.size(); i++) {
            if (i > 0) source += ",";
            source += source_ips[i];
        }
    }
    
    // Build status and mask strings for paired channels
    std::string status_bits;
    std::string mask_bits;
    
    for (int i = 0; i < MAX_INPUT_PORT; i++) {
        if (config.pair[i] == 1) {
            // Status bit (current state of input)
            int bit_value = is_bit_set(current_status, i) ? 1 : 0;
            status_bits += std::to_string(bit_value);
            
            // Mask bit (1 = this input is active/present)
            mask_bits += "1";
        }
    }
    
    // If no paired channels, send empty strings
    if (status_bits.empty()) {
        status_bits = "0";
        mask_bits = "0";
    }
    
    // Create JSON message
    Json::Value root;
    root["from"] = source;
    root["status"] = status_bits;
    root["mask"] = mask_bits;
    
    // Convert to JSON string (compact format)
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";  // Compact format (no spaces)
    std::string message = Json::writeString(writer, root);
    
    return message;
}
#endif 

std::string generate_mqtt_message(
    const InputConfig& config,
    uint32_t current_status) {
    
    // Get IPs once and reuse
    std::vector<std::string> source_ips = get_all_local_ips();
    
    // Build source string (use first IP or comma-separated if multiple)
    std::string source;
    if (source_ips.empty()) {
        source = "Unknown";
    } else {
        for (size_t i = 0; i < source_ips.size(); i++) {
            if (i > 0) source += ",";
            source += source_ips[i];
        }
    }
    
    // Build status and mask strings for paired channels
    std::string status_bits;
    std::string mask_bits;
    
    for (int i = 0; i < MAX_INPUT_PORT; i++) {
        // Status bit (current state of input)
        int bit_value = is_bit_set(current_status, i) ? 1 : 0;
        status_bits += std::to_string(bit_value);
        if (config.pair[i] == 1) {
            // Mask bit (1 = this input is active/present)
            mask_bits += "1";
        }
        else {
            mask_bits += "0";
        }            
            
    }
    
    // If no paired channels, send empty strings
    if (status_bits.empty()) {
        status_bits = "0";
        mask_bits = "0";
    }
    
    // Escape JSON strings (handle quotes and backslashes)
    auto escape_json = [](const std::string& s) -> std::string {
        std::string output;
        for (char c : s) {
            switch (c) {
                case '"': output += "\\\""; break;
                case '\\': output += "\\\\"; break;
                case '\b': output += "\\b"; break;
                case '\f': output += "\\f"; break;
                case '\n': output += "\\n"; break;
                case '\r': output += "\\r"; break;
                case '\t': output += "\\t"; break;
                default: output += c; break;
            }
        }
        return output;
    };
    
    // Manually construct JSON string
    std::string message = "{"
        "\"from\":\"" + escape_json(source) + "\","
        "\"status\":\"" + escape_json(status_bits) + "\","
        "\"mask\":\"" + escape_json(mask_bits) + "\""
    "}";
    
    return message;
}

/* ============================================================
 *  Database Bitmask Management
 * ============================================================ */

/**
 * @brief Updates MQTT connected status and recalculates overall bitmask
 * 
 * This function is called when an MQTT client connects to the broker. It sets the
 * MQTT bitmask to 0xFF (all outputs enabled via MQTT) and recalculates the overall
 * bitmask by ANDing together only the bitmasks of enabled communication protocols.
 * 
 * **Functionality:**
 * 
 * 1. **Query Enable Flags:**
 *    - Reads `link` from `pair_i` table (TCP enable flag)
 *    - Reads `enable` from `dds_config` table (DDS enable flag)
 *    - Note: MQTT is always considered enabled for this function (since it's called on MQTT connect)
 * 
 * 2. **Fetch Bitmasks (Conditional):**
 *    - If TCP enabled: fetches `tcp_bitmask` from `connection_status`
 *    - If DDS enabled: fetches `dds_bitmask` from `connection_status`
 *    - MQTT bitmask is hardcoded to 0xFF (all outputs enabled)
 * 
 * 3. **Calculate Overall Bitmask:**
 *    - Starts with `overall_bitmask = 0xFF`
 *    - ANDs with TCP bitmask if TCP is enabled
 *    - ANDs with DDS bitmask if DDS is enabled
 *    - MQTT is always enabled for this function call
 * 
 * 4. **Update Database:**
 *    - Sets `mqtt_bitmask = 255` (0xFF) in `connection_status`
 *    - Updates `overall_bitmask` with the calculated value
 * 
 * **Bitmask Calculation Logic:**
 * ```
 * overall_bitmask = 0xFF  // Start with all bits set
 * if (tcp_enable) overall_bitmask &= tcp_bitmask
 * if (dds_enable) overall_bitmask &= dds_bitmask
 * // MQTT is always enabled, effectively: overall_bitmask &= 0xFF (no change)
 * ```
 * 
 * @param conn Pointer to an active MySQL connection (must already be connected)
 * @return true on successful database update, false if connection pointer is invalid
 * 
 * @note This function assumes MQTT is the triggering protocol, so mqtt_bitmask
 *       is always set to 255 (0xFF) regardless of any configuration table.
 * 
 * @warning The function uses a global `mysql` variable in some queries but also
 *          accepts a `conn` parameter. This appears to be a bug - all queries
 *          should use the passed `conn` parameter consistently.
 * 
 * @bug **CRITICAL BUGS IN CURRENT IMPLEMENTATION:**
 *      1. Inconsistent connection usage: uses `conn` parameter for some queries
 *         but refers to global `mysql` variable in `mysql_store_result()` calls
 *      2. Wrong table column: queries `tcp_bitmask` from `connection_status`
 *         but stores in `tcp_bitmask` variable (correct), but variable naming
 *         is misleading (should be `tcp_bitmask_from_db`)
 *      3. Function name `setMQTTConnectedBitmask` is misleading - it doesn't
 *         just set MQTT bitmask, it recalculates the entire overall_bitmask
 *      4. Missing error handling for failed queries
 *      5. Missing check for result being NULL before mysql_fetch_row
 * 
 * @see check_stale_connectors() - Similar bitmask calculation for TCP connectors
 * @see setDDSConnectedBitmask() - Likely counterpart for DDS connections
 */
bool setMQTTConnectedBitmask(MYSQL* conn) {
    if (!conn) {
        return false;
    }
    
    if (mysql_query(conn, "UPDATE connection_status SET mqtt_bitmask = 255 WHERE id = 1") != 0) {
        return false;
    }
    
    return true;
}

/**
 * @brief Clear MQTT connection bitmask (bits 7-0) to indicate disconnected state
 * @param conn MySQL connection handle
 * @return true on success, false on failure
 * 
 * When MQTT publisher disconnects from broker:
 * - Clears all input bits (bits 7-0) to 0 (0x00)
 * - Updates overall_bitmask as OR of TCP|MQTT|DDS
 * 
 * Bitmask Layout:
 * - Bits 7-0: Input/MQTT connection status (all 0's = disconnected)
 * 
 * @note This function is called from MQTTCallback::connection_lost()
 */
bool clearMQTTDisconnectedBitmask(MYSQL* conn) {
    if (!conn) {
        err_printf("clearMQTTDisconnectedBitmask: Invalid MySQL connection\n");
        return false;
    }
    
    // Update the database: set mqtt_bitmask to 255 (all outputs enabled via MQTT)
    //char update_query[512];
    //snprintf(update_query, sizeof(update_query), 
    //         "UPDATE connection_status SET mqtt_bitmask = 0 WHERE id = 1" 
    //        );
    
    if (mysql_query(conn, "UPDATE connection_status SET mqtt_bitmask = 0 WHERE id = 1") != 0) {
        err_printf("clearMQTTDisconnectedBitmask: Failed to update database: %s\n", mysql_error(conn));
        return false;
    }
    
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
#if 0     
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
#endif 
#if 0   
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
        
        // Updated query to include AWS columns
        std::string query = "SELECT enable, broker, port, client_id, login, username, password, "
                            "tls, qos, topic, msg_type, connection, broker_type, aws_endpoint, "
                            "aws_region, aws_thing_name, aws_client_cert, aws_private_key, aws_ca_cert "
                            "FROM mqtt_pub_conf LIMIT 1;";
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
                // AWS fields
                mqtt_conf.broker_type = row[12] ? row[12] : "general";
                mqtt_conf.aws_endpoint = row[13] ? row[13] : "";
                mqtt_conf.aws_region = row[14] ? row[14] : "";
                mqtt_conf.aws_thing_name = row[15] ? row[15] : "";
                mqtt_conf.aws_client_cert = row[16] ? row[16] : "";
                mqtt_conf.aws_private_key = row[17] ? row[17] : "";
                mqtt_conf.aws_ca_cert = row[18] ? row[18] : "";
            }
            mysql_free_result(result);
        }
        
        mysql_close(conn);
        return mqtt_conf;
    }
#endif

    MQTTConfig fetchMQTTConfig() {
        MQTTConfig mqtt_conf;
        MYSQL* conn = nullptr;
        
        dbg_printf("fetchMQTTConfig: initializing MySQL...\n");
        conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() failed\n");
            return mqtt_conf;
        }
        
        dbg_printf("fetchMQTTConfig: connecting to database %s@%s:%d\n",
                     config.db.c_str(), config.host.c_str(), config.port);
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(), 
                                config.password.c_str(), config.db.c_str(), 
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect() failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return mqtt_conf;
        }
        dbg_printf("fetchMQTTConfig: connected successfully\n");
        
        // Updated query to include Azure columns
        std::string query = "SELECT enable, broker, port, client_id, login, username, password, "
                            "tls, qos, topic, broker_type, aws_endpoint, "
                            "aws_region, aws_thing_name, aws_client_cert, aws_private_key, aws_ca_cert, "
                            "azure_iot_hostname, azure_device_id, azure_sas_token, "
                            "azure_eventgrid_namespace, azure_eventgrid_client_id, "
                            "azure_eventgrid_client_cert, azure_eventgrid_private_key, azure_eventgrid_ca_cert "
                            "FROM mqtt_pub_conf LIMIT 1;";
        
        dbg_printf("fetchMQTTConfig: executing query: %s\n", query.c_str());
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchMQTTConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return mqtt_conf;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                dbg_printf("fetchMQTTConfig: row fetched, parsing fields...\n");
                
                // Index mapping (0‑16 for original + AWS, 17‑24 for Azure)
                mqtt_conf.enable          = row[0]  ? atoi(row[0]) : 0;
                mqtt_conf.broker          = row[1]  ? row[1] : "localhost";
                mqtt_conf.port            = row[2]  ? atoi(row[2]) : 1883;
                mqtt_conf.client_id       = row[3]  ? row[3] : "rlhrelay";
                mqtt_conf.login           = row[4]  ? atoi(row[4]) : 0;
                mqtt_conf.username        = row[5]  ? row[5] : "";
                mqtt_conf.password        = row[6]  ? row[6] : "";
                mqtt_conf.tls             = row[7]  ? atoi(row[7]) : 0;
                mqtt_conf.qos             = row[8]  ? atoi(row[8]) : 1;
                mqtt_conf.topic           = row[9]  ? row[9] : "mqtt_topic";
                mqtt_conf.broker_type     = row[10] ? row[10] : "general";
                mqtt_conf.aws_endpoint    = row[11] ? row[11] : "";
                mqtt_conf.aws_region      = row[12] ? row[12] : "";
                mqtt_conf.aws_thing_name  = row[13] ? row[13] : "";
                mqtt_conf.aws_client_cert = row[14] ? row[14] : "";
                mqtt_conf.aws_private_key = row[15] ? row[15] : "";
                mqtt_conf.aws_ca_cert     = row[16] ? row[16] : "";   // FIXED: was incorrectly using row[17]
                
                // Azure fields (indices 17‑24)
                mqtt_conf.azure_iot_hostname           = row[17] ? row[17] : "";
                mqtt_conf.azure_device_id              = row[18] ? row[18] : "";
                mqtt_conf.azure_sas_token              = row[19] ? row[19] : "";
                mqtt_conf.azure_eventgrid_namespace    = row[20] ? row[20] : "";
                mqtt_conf.azure_eventgrid_client_id    = row[21] ? row[21] : "";
                mqtt_conf.azure_eventgrid_client_cert  = row[22] ? row[22] : "";
                mqtt_conf.azure_eventgrid_private_key  = row[23] ? row[23] : "";
                mqtt_conf.azure_eventgrid_ca_cert      = row[24] ? row[24] : "";
                
                dbg_printf("fetchMQTTConfig: config loaded - enable=%d, broker=%s, port=%d, broker_type=%s\n",
                             mqtt_conf.enable, mqtt_conf.broker.c_str(), mqtt_conf.port, mqtt_conf.broker_type.c_str());
                dbg_printf("fetchMQTTConfig: AWS endpoint=%s, Azure hostname=%s\n",
                             mqtt_conf.aws_endpoint.c_str(), mqtt_conf.azure_iot_hostname.c_str());
            } else {
                dbg_printf("fetchMQTTConfig: no row returned (table empty?)\n");
            }
            mysql_free_result(result);
        } else {
            dbg_printf("fetchMQTTConfig: mysql_store_result() returned NULL\n");
        }
        
        mysql_close(conn);
        dbg_printf("fetchMQTTConfig: finished\n");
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
 * - Connected: Sets all MQTT input bits (7-0) to 1
 * - Disconnected: Clears all MQTT input bits (7-0) to 0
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
     * - Sets all MQTT input bits (bits 7-0) to 1 in connection_status table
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
     * - Clears all MQTT input bits (bits 7-0) to 0 in connection_status table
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
 *    - Reads 8 digital input channels at 5ms intervals
 *    - Applies inversion settings per channel
 *    - Detects state changes for immediate publishing
 * 
 * 3. MQTT Publishing:
 *    - Supports TCP and TLS connections
 *    - Supports username/password authentication
 *    - AWS IoT Core support with certificate-based authentication
 *    - Configurable QoS levels (0, 1, 2)
 *    - Automatic reconnection on connection loss
 *    - Message formats: JSON (fixed)
 * 
 * 4. Publishing Triggers (priority order):
 *    - Immediate: State change detected (instant publish)
 *    - Rate: Every 1.5 seconds (regular updates)
 *    - Heartbeat: Every 10 seconds (keep-alive)
 * 
 * 5. Database Integration:
 *    - Sets MQTT bitmask (bits 7-0 all 1's) on connect
 *    - Clears MQTT bitmask (bits 7-0 all 0's) on disconnect
 * 
 * Bitmask Meaning:
 * - MQTT bitmask bits 7-0 = 0xFF: Publisher is connected to broker
 * - MQTT bitmask bits 7-0 = 0x00: Publisher is disconnected from broker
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
        
        if (mqtt_conf.enable != 1) {
            dbg_printf("MQTT client is disabled in configuration.\n");
            return 0;
        }
        
        std::vector<std::string> allowed_ips = db_manager.fetchAllowedIPs();
        InputConfig input_conf = db_manager.fetchInputConfig();
        
        dbg_printf("MQTT Configuration: broker_type=%s\n", mqtt_conf.broker_type.c_str());
        
        // Show relevant config based on type
        if (mqtt_conf.broker_type == "aws") {
            dbg_printf("  AWS Endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            dbg_printf("  AWS Region: %s\n", mqtt_conf.aws_region.c_str());
            dbg_printf("  Thing Name: %s\n", mqtt_conf.aws_thing_name.c_str());
            dbg_printf("  Client Cert: %s\n", mqtt_conf.aws_client_cert.c_str());
            dbg_printf("  Private Key: %s\n", mqtt_conf.aws_private_key.c_str());
            dbg_printf("  Root CA: %s\n", mqtt_conf.aws_ca_cert.c_str());
        } else if (mqtt_conf.broker_type == "azure_iot") {
            dbg_printf("  Azure IoT Hub Hostname: %s\n", mqtt_conf.azure_iot_hostname.c_str());
            dbg_printf("  Device ID: %s\n", mqtt_conf.azure_device_id.c_str());
            dbg_printf("  SAS Token: %s\n", mqtt_conf.azure_sas_token.c_str());
        } else if (mqtt_conf.broker_type == "azure_eventgrid") {
            dbg_printf("  Azure Event Grid Namespace: %s\n", mqtt_conf.azure_eventgrid_namespace.c_str());
            dbg_printf("  Client ID: %s\n", mqtt_conf.azure_eventgrid_client_id.c_str());
            dbg_printf("  Client Cert: %s\n", mqtt_conf.azure_eventgrid_client_cert.c_str());
            dbg_printf("  Private Key: %s\n", mqtt_conf.azure_eventgrid_private_key.c_str());
            dbg_printf("  Root CA: %s\n", mqtt_conf.azure_eventgrid_ca_cert.c_str());
        } else {
            dbg_printf("  Broker: %s:%d\n", mqtt_conf.broker.c_str(), mqtt_conf.port);
            dbg_printf("  Client ID: %s\n", mqtt_conf.client_id.c_str());
            dbg_printf("  Authentication: %s\n", mqtt_conf.login ? "Enabled" : "Disabled");
            dbg_printf("  TLS: %s\n", mqtt_conf.tls ? "Enabled" : "Disabled");
        }
        dbg_printf("  Topic: %s\n", mqtt_conf.topic.c_str());
        dbg_printf("  QoS: %d\n", mqtt_conf.qos);
        dbg_printf("  Message Type: %s\n", mqtt_conf.msg_type == 0 ? "JSON" : "Plain Text");
        dbg_printf("Allowed IPs count: %zu\n", allowed_ips.size());
        
        // Initialize database connection for bitmask updates
        MYSQL* conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() for bitmask connection failed\n");
            return 1;
        }
        
        if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", 
                                "smart_db", 3306, nullptr, 0)) {
            err_printf("mysql_real_connect() for bitmask connection failed: %s\n", 
                       mysql_error(conn));
            mysql_close(conn);
            return 1;
        }
        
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

        if (mqtt_conf.broker_type == "azure_iot") {
            // ----- Azure IoT Hub -----
            // Override with Azure values
            mqtt_conf.broker   = mqtt_conf.azure_iot_hostname;
            mqtt_conf.client_id = mqtt_conf.azure_device_id;
            mqtt_conf.password  = mqtt_conf.azure_sas_token;
            mqtt_conf.port      = 8883;
            mqtt_conf.login     = 1;            // force login
            mqtt_conf.tls       = 1;            // force TLS
            useTLS              = true;

            // Username format: <hostname>/<device-id>/?api-version=2018-06-30
            std::string username = mqtt_conf.broker + "/" + mqtt_conf.client_id + "/?api-version=2021-04-12";
            connOpts.set_user_name(username);
            connOpts.set_password(mqtt_conf.password);

            serverURI = "ssl://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);

            dbg_printf("  Azure IoT Hub mode\n");
            dbg_printf("  Hostname: %s\n", mqtt_conf.broker.c_str());
            dbg_printf("  Device ID: %s\n", mqtt_conf.client_id.c_str());
        }
        else if (mqtt_conf.broker_type == "azure_eventgrid") {
            // ----- Azure Event Grid MQTT (certificate-based) -----
            mqtt_conf.broker   = mqtt_conf.azure_eventgrid_namespace;
            mqtt_conf.client_id = mqtt_conf.azure_eventgrid_client_id;
            mqtt_conf.port      = 8883;
            mqtt_conf.login     = 0;            // no username/password
            mqtt_conf.tls       = 1;            // force TLS
            useTLS              = true;

            serverURI = "ssl://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);

            dbg_printf("  Azure Event Grid mode\n");
            dbg_printf("  Namespace: %s\n", mqtt_conf.broker.c_str());
            dbg_printf("  Client ID: %s\n", mqtt_conf.client_id.c_str());
        }
        else if (mqtt_conf.broker_type == "aws") {
            // ----- AWS IoT Core -----
            useTLS = true;
            // Override client ID with thing name
            if (!mqtt_conf.aws_thing_name.empty()) {
                mqtt_conf.client_id = mqtt_conf.aws_thing_name;
            }
            // Use endpoint as broker
            mqtt_conf.broker = mqtt_conf.aws_endpoint;
            mqtt_conf.port = 8883;
            serverURI = "ssl://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
            dbg_printf("  AWS IoT Core mode\n");
        }
        else { // "general"
            // ----- General MQTT -----
            useTLS = (mqtt_conf.tls == 1);
            if (mqtt_conf.login == 1) {
                connOpts.set_user_name(mqtt_conf.username);
                connOpts.set_password(mqtt_conf.password);
                dbg_printf("  Using username: %s\n", mqtt_conf.username.c_str());
            }
            serverURI = (useTLS ? "ssl://" : "tcp://") + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
        }

        // ------------------------------------------------------------
        // Configure SSL/TLS (if required)
        // ------------------------------------------------------------
        if (useTLS) {
            mqtt::ssl_options ssl_opts;
            ssl_opts.set_verify(true);

            if (mqtt_conf.broker_type == "aws") {
                // AWS: use certificate and private key
                std::string aws_cert_path = mqtt_conf.aws_client_cert.empty() 
                                            ? AWS_CLIENT_CERT 
                                            : mqtt_conf.aws_client_cert;
                std::string aws_key_path  = mqtt_conf.aws_private_key.empty() 
                                            ? AWS_PRIVATE_KEY 
                                            : mqtt_conf.aws_private_key;
                std::string aws_ca_path   = mqtt_conf.aws_ca_cert.empty() 
                                            ? AWS_ROOT_CA 
                                            : mqtt_conf.aws_ca_cert;

                if (!file_exists(aws_cert_path)) {
                    err_printf("AWS client certificate not found: %s\n", aws_cert_path.c_str());
                    mysql_close(conn);
                    return 1;
                }
                if (!file_exists(aws_key_path)) {
                    err_printf("AWS private key not found: %s\n", aws_key_path.c_str());
                    mysql_close(conn);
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
            else if (mqtt_conf.broker_type == "azure_eventgrid") {
                // Azure Event Grid: use client certificate and private key
                std::string cert = mqtt_conf.azure_eventgrid_client_cert;
                std::string key  = mqtt_conf.azure_eventgrid_private_key;
                std::string ca   = mqtt_conf.azure_eventgrid_ca_cert;

                if (!file_exists(cert)) {
                    err_printf("Azure Event Grid client certificate not found: %s\n", cert.c_str());
                    mysql_close(conn);
                    return 1;
                }
                if (!file_exists(key)) {
                    err_printf("Azure Event Grid private key not found: %s\n", key.c_str());
                    mysql_close(conn);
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
                if (file_exists(MQTT_TLS_CA)) {
                    ssl_opts.set_trust_store(MQTT_TLS_CA);
                    dbg_printf("  Using general CA certificate: %s\n", MQTT_TLS_CA);
                } else {
                    err_printf("TLS enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
                    mysql_close(conn);
                    return 1;
                }
            }

            connOpts.set_ssl(ssl_opts);
            dbg_printf("  TLS enabled\n");
        }

        dbg_printf("  Server URI: %s\n", serverURI.c_str());

        // Create MQTT client and set callbacks
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        MQTTCallback cb(conn);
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
                std::string message = generate_mqtt_message(input_conf, current_status);
                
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
        
        mysql_close(conn);
        client_with_uri.disconnect()->wait();
        client_with_uri.stop_consuming();
        
    } catch (const std::exception& e) {
        err_printf("Fatal error: %s\n", e.what());
        return 1;
    }
    
    return 0;
} 
 
#if 0 
int main() {
    try {
        DatabaseManager db_manager;
        
        MQTTConfig mqtt_conf = db_manager.fetchMQTTConfig();
        
        if (mqtt_conf.enable != 1) {
            dbg_printf("MQTT client is disabled in configuration.\n");
            return 0;
        }
        
        std::vector<std::string> allowed_ips = db_manager.fetchAllowedIPs();
        InputConfig input_conf = db_manager.fetchInputConfig();
        
        dbg_printf("MQTT Configuration: broker_type=%s, broker=%s, port=%d, topic=%s, qos=%d, tls=%d\n",
                   mqtt_conf.broker_type.c_str(), mqtt_conf.broker.c_str(), 
                   mqtt_conf.port, mqtt_conf.topic.c_str(), 
                   mqtt_conf.qos, mqtt_conf.tls);
        
        if (mqtt_conf.broker_type == "aws") {
            dbg_printf("  AWS Endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            dbg_printf("  AWS Region: %s\n", mqtt_conf.aws_region.c_str());
            dbg_printf("  Thing Name: %s\n", mqtt_conf.aws_thing_name.c_str());
        }
        
        dbg_printf("Allowed IPs count: %zu\n", allowed_ips.size());
        
        // Initialize database connection for bitmask updates
        MYSQL* conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() for bitmask connection failed\n");
            return 1;
        }
        
        if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", 
                                "smart_db", 3306, nullptr, 0)) {
            err_printf("mysql_real_connect() for bitmask connection failed: %s\n", 
                       mysql_error(conn));
            mysql_close(conn);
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
        
        // Determine if TLS is required (explicitly set or AWS)
        bool useTLS = (mqtt_conf.tls == 1) || (mqtt_conf.broker_type == "aws");
        
        // Override client ID for AWS with thing name
        if (mqtt_conf.broker_type == "aws" && !mqtt_conf.aws_thing_name.empty()) {
            mqtt_conf.client_id = mqtt_conf.aws_thing_name;
            dbg_printf("Using AWS Thing Name as client ID: %s\n", mqtt_conf.client_id.c_str());
        }
        
        std::string serverURI;
        
        if (useTLS) {
            mqtt::ssl_options ssl_opts;
            ssl_opts.set_verify(true);

            if (mqtt_conf.broker_type == "aws") {
                // ----- AWS IoT Core: certificate-based authentication -----
                // Use fixed paths if not overridden
                std::string aws_cert_path = mqtt_conf.aws_client_cert.empty() 
                                            ? AWS_CLIENT_CERT 
                                            : mqtt_conf.aws_client_cert;
                std::string aws_key_path  = mqtt_conf.aws_private_key.empty() 
                                            ? AWS_PRIVATE_KEY 
                                            : mqtt_conf.aws_private_key;
                std::string aws_ca_path   = mqtt_conf.aws_ca_cert.empty() 
                                            ? AWS_ROOT_CA 
                                            : mqtt_conf.aws_ca_cert;

                if (!file_exists(aws_cert_path)) {
                    err_printf("AWS client certificate not found: %s\n", aws_cert_path.c_str());
                    mysql_close(conn);
                    return 1;
                }
                if (!file_exists(aws_key_path)) {
                    err_printf("AWS private key not found: %s\n", aws_key_path.c_str());
                    mysql_close(conn);
                    return 1;
                }

                ssl_opts.set_key_store(aws_cert_path);
                ssl_opts.set_private_key(aws_key_path);

                // Optional CA – if present, use it; otherwise rely on system CAs
                if (file_exists(aws_ca_path)) {
                    ssl_opts.set_trust_store(aws_ca_path);
                    dbg_printf("Using AWS CA certificate: %s\n", aws_ca_path.c_str());
                } else {
                    dbg_printf("No AWS CA provided; using system default CA bundle.\n");
                    // Paho will use the default system CA if trust_store is not set
                }

                serverURI = "ssl://" + mqtt_conf.aws_endpoint + ":8883";
                dbg_printf("AWS endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            } else {
                // ----- General MQTT with TLS -----
                if (file_exists(MQTT_TLS_CA)) {
                    ssl_opts.set_trust_store(MQTT_TLS_CA);
                    dbg_printf("Using general CA certificate: %s\n", MQTT_TLS_CA);
                } else {
                    err_printf("TLS enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
                    mysql_close(conn);
                    return 1;
                }
                serverURI = "ssl://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
            }

            connOpts.set_ssl(ssl_opts);
            dbg_printf("TLS enabled\n");
        } else {
            // Plain TCP
            serverURI = "tcp://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
        }
        
        dbg_printf("Server URI: %s\n", serverURI.c_str());
        
        // Create MQTT client and set callbacks
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        MQTTCallback cb(conn);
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
                std::string message = generate_mqtt_message(input_conf, current_status);
                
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
        
        mysql_close(conn);
        client_with_uri.disconnect()->wait();
        client_with_uri.stop_consuming();
        
    } catch (const std::exception& e) {
        err_printf("Fatal error: %s\n", e.what());
        return 1;
    }
    
    return 0;
}
#endif


