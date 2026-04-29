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
 */
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#else
#define dbg_printf(fmt, args...)
#endif

/**
 * @def err_printf
 * @brief Error printf macro - always prints errors
 * @param fmt Format string
 * @param args... Variable arguments
 */
#define err_printf(fmt, args...) fprintf(stderr, fmt, ##args)

// INPUT PORT DEFINED
#define INPUT_1S "PE0"
#define INPUT_2S "PD15"
#define INPUT_3S "PI2"
#define INPUT_4S "PC13"
#define INPUT_5S "PE0"
#define INPUT_6S "PD15"
#define INPUT_7S "PI2"
#define INPUT_8S "PC13"
#define INPUT_9S "PE0"
#define INPUT_10S "PD15"
#define INPUT_11S "PI2"
#define INPUT_12S "PC13"

#define MAX_INPUT_PORT 12
#define MAX_OUTPUT 12
#define MAX_INPUT_OUTPUT 24

// Security certificates path (matching Python)
#define MQTT_TLS_CA "/etc/ssl/mqtt/certs/ca.crt"

const char *gpio_ports[MAX_INPUT_PORT] = {
    INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, INPUT_5S, INPUT_6S, 
    INPUT_7S, INPUT_8S, INPUT_9S, INPUT_10S, INPUT_11S, INPUT_12S};

// Database configuration
struct DBConfig {
    std::string db = "smart_db";
    std::string user = "root";
    std::string password = "rlh@admin";
    std::string host = "localhost";
    int port = 3306;
    std::string socket = "/var/lib/mysql/mysql.sock";
};

// MQTT configuration from database (matching Python structure)
struct MQTTConfig {
    int enable = 0;
    std::string broker = "localhost";
    int port = 1883;
    std::string client_id = "rlhrelay";
    int login = 0;
    std::string username = "";
    std::string password = "";
    int tls = 0;           // 1 to enable TLS (matching Python MQTT_TLS_ENABLE)
    int qos = 1;
    std::string topic = "mqtt_topic";
    int msg_type = 0;      // 0: JSON, 1: Plain text (matching Python msg)
    int connection = 0;
};

// Input configuration
struct InputConfig {
    std::vector<int> invert;  // 12 values
    std::vector<int> pair;    // 12 values
};

// Function to check if file exists
bool file_exists(const std::string& path) {
    std::ifstream f(path.c_str());
    return f.good();
}

// Bit operations (from DDS publisher)
void set_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 24) return;
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}

bool is_bit_set(uint32_t number, int bit_position) {
    return (number & (1UL << bit_position)) != 0;
}

// GPIO functions (from DDS publisher)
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

// Get input status (from DDS publisher)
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

// Convert bits to string for debugging
std::string bits_to_string(uint32_t value, int num_bits = 24) {
    std::string s;
    s.reserve(num_bits);
    for (int i = num_bits - 1; i >= 0; --i) {
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

// ============================================================================
// Network Utilities - Get all local IPs from all interfaces
// ============================================================================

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
            // Skip loopback interface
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

// ============================================================================
// MQTT Message Generation
// ============================================================================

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
        // Plain text format (matching Python's text format)
        std::string message = "destination:";
        for (size_t i = 0; i < pub_allowed_ip.size(); i++) {
            if (i > 0) message += ", ";
            message += pub_allowed_ip[i];
        }
        message += "\n";
        message += "source:" + source + "\n";
        
        // Add only changed inputs that are paired (matching Python logic)
        for (int i = 0; i < MAX_INPUT_PORT; i++) {
            //if (config.pair[i] == 1 && is_bit_set(changed_bits_mask, i)) {
            //    int bit_value = is_bit_set(current_status, i) ? 1 : 0;
            //    message += "INPUT" + std::to_string(i + 1) + ":" + 
            //              std::to_string(bit_value) + "\n";
            //}
            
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
        // JSON format (matching Python's json format)
        json message;
        message["destination"] = pub_allowed_ip;
        
        // Handle source as either string or array based on number of IPs
        if (source_ips.size() == 1) {
            message["source"] = source_ips[0];
        } else {
            message["source"] = source_ips;  // Array of IPs
        }
        
        for (int i = 0; i < MAX_INPUT_PORT; i++) {
            // if (config.pair[i] == 1 && is_bit_set(changed_bits_mask, i)) {
            //     int bit_value = is_bit_set(current_status, i) ? 1 : 0;
            //     message["INPUT" + std::to_string(i + 1)] = bit_value;
            // }
            
            if (config.pair[i] == 1) {
                int bit_value = is_bit_set(current_status, i) ? 1 : 0;
                message["INPUT" + std::to_string(i + 1)] = bit_value;
            }
        }
        
        return message.dump(2);
    }
}

// ============================================================================
// Database Helper Functions
// ============================================================================

class DatabaseManager {
private:
    DBConfig config;
    
public:
    DatabaseManager() {
        mysql_library_init(0, nullptr, nullptr);
    }
    
    ~DatabaseManager() {
        mysql_library_end();
    }
    
    MQTTConfig fetchMQTTConfig() {
        MQTTConfig mqtt_conf;
        MYSQL* conn = nullptr;
        
        // Open connection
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
        
        // Execute query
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
        
        // Close connection
        mysql_close(conn);
        return mqtt_conf;
    }
    
    InputConfig fetchInputConfig() {
        InputConfig input_conf;
        input_conf.invert.assign(MAX_INPUT_PORT, 0);
        input_conf.pair.assign(MAX_INPUT_PORT, 0);
        MYSQL* conn = nullptr;
        
        // Open connection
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
        
        // Execute query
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
        
        // Close connection
        mysql_close(conn);
        return input_conf;
    }
    
    std::vector<std::string> fetchAllowedIPs() {
        std::vector<std::string> ips;
        MYSQL* conn = nullptr;
        
        // Open connection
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
        
        // Execute query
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
        
        // Close connection
        mysql_close(conn);
        return ips;
    }
};

// ============================================================================
// MQTT Callbacks (matching Python's callback structure)
// ============================================================================

// Update the MQTTCallback class to comment out unused parameters:
class MQTTCallback : public virtual mqtt::callback {
public:
    void connected(const std::string& /*cause*/) override {
        dbg_printf("Connected to MQTT Broker!\n");
    }
    
    void connection_lost(const std::string& cause) override {
        dbg_printf("Disconnected from MQTT Broker\n");
        
        if (cause == "Not authorized") {
            err_printf("Not authorized.\n");
        } else if (!cause.empty()) {
            err_printf("Unexpected disconnection: %s\n", cause.c_str());
        }
    }
    
    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override {
        // Not needed for publisher
    }
};

// ============================================================================
// Configuration Reload Thread
// ============================================================================

void configReloadThread(InputConfig &config, std::vector<std::string> &allowed_ips, 
                        std::atomic<bool> &running, DatabaseManager &db_manager) {
    dbg_printf("Configuration reload thread started (every 10 seconds)\n");
    
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
        // Fetch fresh configuration (each function opens and closes its own connection)
        InputConfig new_config = db_manager.fetchInputConfig();
        std::vector<std::string> new_allowed_ips = db_manager.fetchAllowedIPs();
        
        // Update configuration
        config.invert = new_config.invert;
        config.pair = new_config.pair;
        allowed_ips = new_allowed_ips;
        
        dbg_printf("Reloaded input configuration and allowed IPs\n");
    }
}

// ============================================================================
// Main MQTT Publisher Function
// ============================================================================
// ============================================================================
// Main MQTT Publisher Function
// ============================================================================

// Timing Constants (in microseconds)
const long INPUT_STATE_CHECK_INTERVAL_US = 5000;    // 5ms between GPIO reads
const long PUBLISH_INTERVAL_US = 1500000;           // 1.5 seconds between rate publishes
const long HEARTBEAT_INTERVAL_US = 10000000;        // 10 seconds between heartbeats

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
                return 1;
            }
        } else {
            serverURI = "tcp://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
        }
        
        dbg_printf("Server URI: %s\n", serverURI.c_str());
        
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        
        MQTTCallback cb;
        client_with_uri.set_callback(cb);
        
        dbg_printf("Attempting to connect to broker at %s\n", serverURI.c_str());
        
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
        
        // ============== Timing Variables ==============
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
        
        std::atomic<bool> reload_thread_running{true};
        std::thread reload_thread(configReloadThread, std::ref(input_conf), 
                                  std::ref(allowed_ips), std::ref(reload_thread_running), 
                                  std::ref(db_manager));
        
        // ============== Main Loop with Time-Based Checking ==============
        while (true) {
            gettimeofday(&now, NULL);
            
            // Calculate elapsed times in microseconds
            long state_check_elapsed = (now.tv_sec - last_state_check.tv_sec) * 1000000L + 
                                        (now.tv_usec - last_state_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000L + 
                                   (now.tv_usec - last_publish.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000L + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            // TASK 1: Check GPIO states every 5ms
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
            
            // TASK 2: Send messages on state change OR at rate OR heartbeat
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
        
        // Cleanup (unreachable in infinite loop, but good practice)
        reload_thread_running = false;
        if (reload_thread.joinable()) {
            reload_thread.join();
        }
        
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
        
        mqtt::async_client client("", mqtt_conf.client_id);
        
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
                return 1;
            }
        } else {
            serverURI = "tcp://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
        }
        
        dbg_printf("Server URI: %s\n", serverURI.c_str());
        
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        
        MQTTCallback cb;
        client_with_uri.set_callback(cb);
        
        dbg_printf("Attempting to connect to broker at %s\n", serverURI.c_str());
        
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
        
        uint32_t last_published_status = get_input_status(input_conf);
        uint32_t current_status = last_published_status;
        
        std::atomic<bool> reload_thread_running{true};
        std::thread reload_thread(configReloadThread, std::ref(input_conf), 
                                  std::ref(allowed_ips), std::ref(reload_thread_running), 
                                  std::ref(db_manager));
        
        dbg_printf("Starting main publish loop...\n");
        
        while (true) {
            current_status = get_input_status(input_conf);
            
            uint32_t changed_mask = last_published_status ^ current_status;
            
            if (changed_mask != 0) {
                dbg_printf("GPIO changed: 0x%s -> 0x%s\n", 
                           bits_to_string(last_published_status).c_str(), 
                           bits_to_string(current_status).c_str());
                
                std::string message = generate_mqtt_message(allowed_ips, input_conf, 
                                                             changed_mask, current_status, 
                                                             mqtt_conf.msg_type);
                
                dbg_printf("Publishing message: %s\n", message.c_str());
                
                try {
                    mqtt::message_ptr pubmsg = mqtt::make_message(mqtt_conf.topic, message, 
                                                                   mqtt_conf.qos, false);
                    client_with_uri.publish(pubmsg);
                    dbg_printf("Published message (state change)\n");
                    last_published_status = current_status;
                } catch (const mqtt::exception& e) {
                    err_printf("Failed to publish message: %s\n", e.what());
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1500));
        }
        
        reload_thread_running = false;
        if (reload_thread.joinable()) {
            reload_thread.join();
        }
        
        client_with_uri.disconnect()->wait();
        client_with_uri.stop_consuming();
        
    } catch (const std::exception& e) {
        err_printf("Fatal error: %s\n", e.what());
        return 1;
    }
    
    return 0;
}
#endif