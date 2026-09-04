/**
 * @file mqtt_publisher_analog.cpp
 * @brief MQTT Publisher for Analog Inputs (C++ version)
 * 
 * This service reads analog input values from the database and publishes
 * them as JSON to an MQTT broker or AWS IoT Core. It supports TLS,
 * authentication, AWS certificate-based authentication, and automatically
 * reconnects. The message format is always JSON:
 * 
 * {
 *   "source": "192.168.1.50",
 *   "AI1": "01.234",
 *   "AI2": "12.300",
 *   ...
 * }
 * 
 * Only channels with pair=1 are included.
 * 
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
#include <iomanip>
#include <sstream>

using json = nlohmann::json;

// ============================================================
//  Debug Macros
// ============================================================
// #define DEBUG

#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#else
#define dbg_printf(fmt, args...)
#endif

#define err_printf(fmt, args...) fprintf(stderr, fmt, ##args)

// ============================================================
//  System Constants
// ============================================================
#define MAX_ANALOG_CHANNELS 4
#define MQTT_TLS_CA "/etc/ssl/mqtt/certs/ca.crt"
#define AWS_CERTS_DIR "/etc/ssl/mqtt/certs/aws/"
#define AWS_CLIENT_CERT AWS_CERTS_DIR "client.crt"
#define AWS_PRIVATE_KEY AWS_CERTS_DIR "client.key"
#define AWS_ROOT_CA AWS_CERTS_DIR "root-CA.crt"
// Azure Event Grid certificate paths (same structure)
#define AZURE_EG_CERTS_DIR "/etc/ssl/mqtt/certs/azure/"
#define AZURE_EG_CLIENT_CERT AZURE_EG_CERTS_DIR "client.crt"
#define AZURE_EG_PRIVATE_KEY AZURE_EG_CERTS_DIR "client.key"
#define AZURE_EG_CA_CERT AZURE_EG_CERTS_DIR "root-CA.crt"

// ============================================================
//  Configuration Structures
// ============================================================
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
    std::string client_id = "rlhanalog";
    int login = 0;
    std::string username = "";
    std::string password = "";
    int tls = 0;
    int qos = 1;
    std::string topic = "mqtt_topic";
    int msg_type = 0;            // not used (always JSON)
    int connection = 0;

    // AWS IoT Core fields
    std::string broker_type = "general";       // "general" or "aws"
    std::string aws_endpoint = "";
    std::string aws_region = "";
    std::string aws_thing_name = "";
    std::string aws_client_cert = "";
    std::string aws_private_key = "";
    std::string aws_ca_cert = "";
    
    // ----- NEW: Azure fields -----
    std::string azure_iot_hostname = "";
    std::string azure_device_id = "";
    std::string azure_sas_token = "";
    std::string azure_eventgrid_namespace = "";
    std::string azure_eventgrid_client_id = "";
    std::string azure_eventgrid_client_cert = "";
    std::string azure_eventgrid_private_key = "";
    std::string azure_eventgrid_ca_cert = "";
};

struct AnalogInputConfig {
    std::vector<int> pair;        // 1 = include in message
    std::vector<double> values;   // decimal_value from database
};

// ============================================================
//  Utility Functions
// ============================================================
bool file_exists(const std::string& path) {
    std::ifstream f(path.c_str());
    return f.good();
}

void set_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 32) return;
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i) {
    if (i < 0 || i >= 32) return;
    *a &= ~(1UL << i);
}

bool is_bit_set(uint32_t number, int bit_position) {
    return (number & (1UL << bit_position)) != 0;
}

// ============================================================
//  Network Utilities (get all local IPs)
// ============================================================
std::vector<std::string> get_all_local_ips() {
    std::vector<std::string> ips;
    struct ifaddrs* ifaddr;
    
    if (getifaddrs(&ifaddr) == -1) {
        err_printf("Failed to get network interfaces\n");
        return ips;
    }
    
    for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == nullptr) continue;
        if (ifa->ifa_addr->sa_family == AF_INET) {
            if (strcmp(ifa->ifa_name, "lo") == 0 || 
                strcmp(ifa->ifa_name, "can0") == 0 || 
                strcmp(ifa->ifa_name, "usb0") == 0) 
                continue;
            
            struct sockaddr_in* addr = (struct sockaddr_in*)ifa->ifa_addr;
            std::string ip = inet_ntoa(addr->sin_addr);
            if (std::find(ips.begin(), ips.end(), ip) == ips.end()) {
                ips.push_back(ip);
                dbg_printf("Found interface %s with IP: %s\n", ifa->ifa_name, ip.c_str());
            }
        }
    }
    freeifaddrs(ifaddr);
    return ips;
}

// Format float as "00.000" (zero-padded integer part)
std::string format_ain_value(double value) {
    int int_part = static_cast<int>(value);
    double frac_part = value - int_part;
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%02d.%03d", int_part, static_cast<int>(frac_part * 1000 + 0.5));
    return std::string(buffer);
}

// ============================================================
//  Database Bitmask Management (unchanged from digital code)
// ============================================================
bool setMQTTConnectedBitmask(MYSQL* conn) {
    if (!conn) return false;
    if (mysql_query(conn, "UPDATE connection_status SET mqtt_bitmask = 255 WHERE id = 1") != 0)
        return false;
    return true;
}

bool clearMQTTDisconnectedBitmask(MYSQL* conn) {
    if (!conn) return false;
    if (mysql_query(conn, "UPDATE connection_status SET mqtt_bitmask = 0 WHERE id = 1") != 0)
        return false;
    return true;
}

// ============================================================
//  Database Manager Class
// ============================================================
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
        MYSQL* conn = mysql_init(nullptr);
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
        
        // Updated query to include Azure columns
        std::string query = "SELECT enable, broker, port, client_id, login, username, password, "
                            "tls, qos, topic, broker_type, aws_endpoint, "
                            "aws_region, aws_thing_name, aws_client_cert, aws_private_key, aws_ca_cert, "
                            "azure_iot_hostname, azure_device_id, azure_sas_token, "
                            "azure_eventgrid_namespace, azure_eventgrid_client_id, "
                            "azure_eventgrid_client_cert, azure_eventgrid_private_key, "
                            "azure_eventgrid_ca_cert "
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
                mqtt_conf.client_id = row[3] ? row[3] : "rlhanalog";
                mqtt_conf.login = row[4] ? atoi(row[4]) : 0;
                mqtt_conf.username = row[5] ? row[5] : "";
                mqtt_conf.password = row[6] ? row[6] : "";
                mqtt_conf.tls = row[7] ? atoi(row[7]) : 0;
                mqtt_conf.qos = row[8] ? atoi(row[8]) : 1;
                mqtt_conf.topic = row[9] ? row[9] : "mqtt_topic";
                mqtt_conf.broker_type = row[10] ? row[10] : "general";
                mqtt_conf.aws_endpoint = row[11] ? row[11] : "";
                mqtt_conf.aws_region = row[12] ? row[12] : "";
                mqtt_conf.aws_thing_name = row[13] ? row[13] : "";
                mqtt_conf.aws_client_cert = row[14] ? row[14] : "";
                mqtt_conf.aws_private_key = row[15] ? row[15] : "";
                mqtt_conf.aws_ca_cert = row[16] ? row[16] : "";
                // Azure fields
                mqtt_conf.azure_iot_hostname = row[17] ? row[17] : "";
                mqtt_conf.azure_device_id = row[18] ? row[18] : "";
                mqtt_conf.azure_sas_token = row[19] ? row[19] : "";
                mqtt_conf.azure_eventgrid_namespace = row[20] ? row[20] : "";
                mqtt_conf.azure_eventgrid_client_id = row[21] ? row[21] : "";
                mqtt_conf.azure_eventgrid_client_cert = row[22] ? row[22] : "";
                mqtt_conf.azure_eventgrid_private_key = row[23] ? row[23] : "";
                mqtt_conf.azure_eventgrid_ca_cert = row[24] ? row[24] : "";
            }
            mysql_free_result(result);
        }
        mysql_close(conn);
        return mqtt_conf;
    }
    
    AnalogInputConfig fetchAnalogInputConfig() {
        AnalogInputConfig analog_conf;
        analog_conf.pair.assign(MAX_ANALOG_CHANNELS, 0);
        analog_conf.values.assign(MAX_ANALOG_CHANNELS, 0.0);
        MYSQL* conn = mysql_init(nullptr);
        if (!conn) {
            err_printf("mysql_init() failed\n");
            return analog_conf;
        }
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(), 
                                config.password.c_str(), config.db.c_str(), 
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect() failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return analog_conf;
        }
        
        // Fetch all rows from analog_input table
        std::string query = "SELECT pair, decimal_value FROM analog_input ORDER BY id;";
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchAnalogInputConfig query failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return analog_conf;
        }
        
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_ANALOG_CHANNELS) {
                analog_conf.pair[i] = row[0] ? atoi(row[0]) : 0;
                analog_conf.values[i] = row[1] ? atof(row[1]) : 0.0;
                i++;
            }
            mysql_free_result(result);
        }
        mysql_close(conn);
        return analog_conf;
    }
};

// ============================================================
//  MQTT Callback Handler (unchanged)
// ============================================================
class MQTTCallback : public virtual mqtt::callback {
private:
    MYSQL* mysql_conn;
public:
    MQTTCallback(MYSQL* conn) : mysql_conn(conn) {}
    void connected(const std::string& /*cause*/) override {
        dbg_printf("Connected to MQTT Broker!\n");
        if (mysql_conn) {
            if (setMQTTConnectedBitmask(mysql_conn))
                dbg_printf("Set MQTT bitmask to connected\n");
            else
                err_printf("Failed to set MQTT bitmask\n");
        }
    }
    void connection_lost(const std::string& cause) override {
        dbg_printf("Disconnected from MQTT Broker: %s\n", cause.empty() ? "unknown reason" : cause.c_str());
        if (mysql_conn) {
            if (clearMQTTDisconnectedBitmask(mysql_conn))
                dbg_printf("Cleared MQTT bitmask\n");
            else
                err_printf("Failed to clear MQTT bitmask\n");
        }
        if (cause == "Not authorized")
            err_printf("Not authorized.\n");
        else if (!cause.empty())
            err_printf("Unexpected disconnection: %s\n", cause.c_str());
    }
    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override {}
};

// ============================================================
//  Configuration Reload Thread (only analog config now)
// ============================================================
void configReloadThread(AnalogInputConfig &config, 
                        std::atomic<bool> &running, 
                        DatabaseManager &db_manager) {
    dbg_printf("Configuration reload thread started (every 10 seconds)\n");
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        AnalogInputConfig new_config = db_manager.fetchAnalogInputConfig();
        config.pair = new_config.pair;
        config.values = new_config.values;
        dbg_printf("Reloaded analog input configuration\n");
    }
}

// ============================================================
//  Message Generation (JSON only)
// ============================================================
// Store previous values and last message globally or as static variables
static double previous_values[MAX_ANALOG_CHANNELS] = {0.0};
static bool initialized[MAX_ANALOG_CHANNELS] = {false};
static std::string last_message = "";


std::string generate_mqtt_message(const AnalogInputConfig& config) {
    // Check if any value changed by more than 0.1
    bool significantChange = false;
    
    for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
        if (config.pair[i] == 1) {
            if (!initialized[i] || fabs(config.values[i] - previous_values[i]) > 0.1) {
                significantChange = true;
                break;
            }
        }
    }
    
    // If no significant changes, return the last message
    if (!significantChange) {
        dbg_printf("No significant changes (>0.1) in analog values, returning last message\n");
        return last_message;
    }
    
    // Significant change detected - build new message
    // Get local IP (use first available)
    std::vector<std::string> source_ips = get_all_local_ips();
    std::string source = source_ips.empty() ? "Unknown" : source_ips[0];
    
    json message;
    message["source"] = source;
    for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
        if (config.pair[i] == 1) {
            std::string formatted = format_ain_value(config.values[i]);
            message["AI" + std::to_string(i + 1)] = formatted;
        }
    }
    
    // Update previous values
    for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
        if (config.pair[i] == 1) {
            previous_values[i] = config.values[i];
            initialized[i] = true;
        }
    }
    
    // Store and return the new message
    last_message = message.dump(2);  // pretty print with indent 2
    dbg_printf("Significant changes detected, generated new message\n");
    return last_message;
}

// ============================================================
//  Timing Constants
// ============================================================
const long ANALOG_CHECK_INTERVAL_US = 500000;  // 500 ms
const long PUBLISH_INTERVAL_US = 1500000;      // 1.5 seconds
const long HEARTBEAT_INTERVAL_US = 10000000;   // 10 seconds

#if 0
// ============================================================
//  Main Function
// ============================================================
int main() {
    try {
        DatabaseManager db_manager;
        MQTTConfig mqtt_conf = db_manager.fetchMQTTConfig();
        if (mqtt_conf.enable != 1) {
            dbg_printf("MQTT client is disabled in configuration.\n");
            return 0;
        }
        
        AnalogInputConfig analog_conf = db_manager.fetchAnalogInputConfig();
        
        dbg_printf("MQTT Configuration: broker_type=%s, broker=%s, port=%d, topic=%s, qos=%d, tls=%d\n",
                   mqtt_conf.broker_type.c_str(), mqtt_conf.broker.c_str(), 
                   mqtt_conf.port, mqtt_conf.topic.c_str(), 
                   mqtt_conf.qos, mqtt_conf.tls);
        if (mqtt_conf.broker_type == "aws") {
            dbg_printf("  AWS Endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            dbg_printf("  AWS Region: %s\n", mqtt_conf.aws_region.c_str());
            dbg_printf("  Thing Name: %s\n", mqtt_conf.aws_thing_name.c_str());
        }
        for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
            dbg_printf("AI%d: pair=%d, value=%.3f\n", i+1, analog_conf.pair[i], analog_conf.values[i]);
        }
        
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
        
        bool useTLS = (mqtt_conf.tls == 1) || (mqtt_conf.broker_type == "aws");
        
        if (mqtt_conf.broker_type == "aws" && !mqtt_conf.aws_thing_name.empty()) {
            mqtt_conf.client_id = mqtt_conf.aws_thing_name;
            dbg_printf("Using AWS Thing Name as client ID: %s\n", mqtt_conf.client_id.c_str());
        }
        
        std::string serverURI;
        if (useTLS) {
            mqtt::ssl_options ssl_opts;
            ssl_opts.set_verify(true);
            
            if (mqtt_conf.broker_type == "aws") {
                std::string aws_cert_path = mqtt_conf.aws_client_cert.empty() 
                                            ? AWS_CLIENT_CERT : mqtt_conf.aws_client_cert;
                std::string aws_key_path  = mqtt_conf.aws_private_key.empty() 
                                            ? AWS_PRIVATE_KEY : mqtt_conf.aws_private_key;
                std::string aws_ca_path   = mqtt_conf.aws_ca_cert.empty() 
                                            ? AWS_ROOT_CA : mqtt_conf.aws_ca_cert;
                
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
                    dbg_printf("Using AWS CA certificate: %s\n", aws_ca_path.c_str());
                } else {
                    dbg_printf("No AWS CA provided; using system default CA bundle.\n");
                }
                serverURI = "ssl://" + mqtt_conf.aws_endpoint + ":8883";
                dbg_printf("AWS endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            } else {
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
            serverURI = "tcp://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
        }
        dbg_printf("Server URI: %s\n", serverURI.c_str());
        
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        MQTTCallback cb(conn);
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
        
        // Timing variables
        struct timeval last_check = {0, 0};
        struct timeval last_publish = {0, 0};
        struct timeval last_heartbeat = {0, 0};
        struct timeval now;
        gettimeofday(&last_check, NULL);
        gettimeofday(&last_publish, NULL);
        gettimeofday(&last_heartbeat, NULL);
        
        AnalogInputConfig last_published_config = analog_conf;  // copy values and pairs
        int message_count = 0;
        bool state_changed = false;
        
        dbg_printf("Starting main publish loop...\n");
        dbg_printf("  - Analog check interval: %ld ms\n", ANALOG_CHECK_INTERVAL_US / 1000);
        dbg_printf("  - Rate publish interval: %.1f seconds\n", PUBLISH_INTERVAL_US / 1000000.0);
        dbg_printf("  - Heartbeat interval: %ld seconds\n", HEARTBEAT_INTERVAL_US / 1000000);
        
        // Start configuration reload thread (only analog config)
        std::atomic<bool> reload_thread_running{true};
        std::thread reload_thread(configReloadThread, std::ref(analog_conf), 
                                  std::ref(reload_thread_running), 
                                  std::ref(db_manager));
        
        // Main loop
        while (true) {
            gettimeofday(&now, NULL);
            
            long check_elapsed = (now.tv_sec - last_check.tv_sec) * 1000000L + 
                                 (now.tv_usec - last_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000L + 
                                   (now.tv_usec - last_publish.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000L + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            // Read analog values every 500ms
            if (check_elapsed >= ANALOG_CHECK_INTERVAL_US) {
                analog_conf = db_manager.fetchAnalogInputConfig();  // also updates pairs
                last_check = now;
                
                // Compare with last published config
                bool changed = false;
                for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
                    if (analog_conf.pair[i] != last_published_config.pair[i] ||
                        analog_conf.values[i] != last_published_config.values[i]) {
                        changed = true;
                        break;
                    }
                }
                if (changed) {
                    state_changed = true;
                    dbg_printf("Analog input changed\n");
                } else {
                    state_changed = false;
                }
            }
            
            // Determine if we should publish
            bool should_publish = false;
            const char* reason = "";
            if (state_changed) {
                should_publish = true;
                reason = "state change";
                last_publish = now;
                last_heartbeat = now;
                dbg_printf("State change detected - sending immediate message\n");
            } else if (publish_elapsed >= PUBLISH_INTERVAL_US) {
                should_publish = true;
                reason = "rate";
                last_publish = now;
                dbg_printf("Rate publish\n");
            } else if (heartbeat_elapsed >= HEARTBEAT_INTERVAL_US) {
                should_publish = true;
                reason = "heartbeat";
                last_heartbeat = now;
                dbg_printf("Heartbeat publish\n");
            }
            
            if (should_publish) {
                // Always generate JSON (ignore msg_type)
                std::string message = generate_mqtt_message(analog_conf);
                dbg_printf("Publishing (reason=%s): %s\n", reason, message.c_str());
                try {
                    mqtt::message_ptr pubmsg = mqtt::make_message(mqtt_conf.topic, message, 
                                                                   mqtt_conf.qos, false);
                    client_with_uri.publish(pubmsg);
                    dbg_printf("Published #%d (reason=%s)\n", ++message_count, reason);
                    last_published_config = analog_conf;
                    state_changed = false;
                } catch (const mqtt::exception& e) {
                    err_printf("Failed to publish message: %s\n", e.what());
                }
            }
            
            usleep(1000);  // 1 ms to prevent CPU spinning
        }
        
        // Cleanup (unreachable)
        reload_thread_running = false;
        if (reload_thread.joinable()) reload_thread.join();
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


int main() {
    try {
        DatabaseManager db_manager;
        MQTTConfig mqtt_conf = db_manager.fetchMQTTConfig();
        if (mqtt_conf.enable != 1) {
            dbg_printf("MQTT client is disabled in configuration.\n");
            return 0;
        }
        
        AnalogInputConfig analog_conf = db_manager.fetchAnalogInputConfig();
        
        dbg_printf("MQTT Configuration: broker_type=%s, broker=%s, port=%d, topic=%s, qos=%d, tls=%d\n",
                   mqtt_conf.broker_type.c_str(), mqtt_conf.broker.c_str(), 
                   mqtt_conf.port, mqtt_conf.topic.c_str(), 
                   mqtt_conf.qos, mqtt_conf.tls);
        if (mqtt_conf.broker_type == "aws") {
            dbg_printf("  AWS Endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            dbg_printf("  AWS Region: %s\n", mqtt_conf.aws_region.c_str());
            dbg_printf("  Thing Name: %s\n", mqtt_conf.aws_thing_name.c_str());
        } else if (mqtt_conf.broker_type == "azure_iot") {
            dbg_printf("  Azure IoT Hub: %s\n", mqtt_conf.azure_iot_hostname.c_str());
            dbg_printf("  Device ID: %s\n", mqtt_conf.azure_device_id.c_str());
        } else if (mqtt_conf.broker_type == "azure_eventgrid") {
            dbg_printf("  Azure Event Grid Namespace: %s\n", mqtt_conf.azure_eventgrid_namespace.c_str());
            dbg_printf("  Client ID: %s\n", mqtt_conf.azure_eventgrid_client_id.c_str());
        }
        
        for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
            dbg_printf("AI%d: pair=%d, value=%.3f\n", i+1, analog_conf.pair[i], analog_conf.values[i]);
        }
        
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
        
        // Determine if TLS is required
        bool useTLS = (mqtt_conf.tls == 1) || 
                      (mqtt_conf.broker_type == "aws") ||
                      (mqtt_conf.broker_type == "azure_iot") ||
                      (mqtt_conf.broker_type == "azure_eventgrid");
        
        // ----- Handle Broker Type Specifics -----
        std::string serverURI;
        mqtt::ssl_options ssl_opts;
        
        if (mqtt_conf.broker_type == "general") {
            // General MQTT
            if (mqtt_conf.login == 1) {
                if (!mqtt_conf.username.empty() && !mqtt_conf.password.empty()) {
                    connOpts.set_user_name(mqtt_conf.username);
                    connOpts.set_password(mqtt_conf.password);
                    dbg_printf("Using authentication: %s\n", mqtt_conf.username.c_str());
                } else {
                    err_printf("[WARNING] Login enabled but no username/password provided!\n");
                }
            }
            
            if (useTLS) {
                if (file_exists(MQTT_TLS_CA)) {
                    ssl_opts.set_trust_store(MQTT_TLS_CA);
                    dbg_printf("Using general CA certificate: %s\n", MQTT_TLS_CA);
                } else {
                    err_printf("TLS enabled but CA file '%s' not found!\n", MQTT_TLS_CA);
                    mysql_close(conn);
                    return 1;
                }
                serverURI = "ssl://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
            } else {
                serverURI = "tcp://" + mqtt_conf.broker + ":" + std::to_string(mqtt_conf.port);
            }
        }
        else if (mqtt_conf.broker_type == "aws") {
            // AWS IoT Core – use certificates
            std::string aws_cert_path = mqtt_conf.aws_client_cert.empty() 
                                        ? AWS_CLIENT_CERT : mqtt_conf.aws_client_cert;
            std::string aws_key_path  = mqtt_conf.aws_private_key.empty() 
                                        ? AWS_PRIVATE_KEY : mqtt_conf.aws_private_key;
            std::string aws_ca_path   = mqtt_conf.aws_ca_cert.empty() 
                                        ? AWS_ROOT_CA : mqtt_conf.aws_ca_cert;
            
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
                dbg_printf("Using AWS CA certificate: %s\n", aws_ca_path.c_str());
            } else {
                dbg_printf("No AWS CA provided; using system default CA bundle.\n");
            }
            serverURI = "ssl://" + mqtt_conf.aws_endpoint + ":8883";
            dbg_printf("AWS endpoint: %s\n", mqtt_conf.aws_endpoint.c_str());
            
            // Set client ID from thing name if available
            if (!mqtt_conf.aws_thing_name.empty()) {
                mqtt_conf.client_id = mqtt_conf.aws_thing_name;
                dbg_printf("Using AWS Thing Name as client ID: %s\n", mqtt_conf.client_id.c_str());
            }
        }
        else if (mqtt_conf.broker_type == "azure_iot") {
            // Azure IoT Hub – SAS token authentication
            if (mqtt_conf.azure_iot_hostname.empty() || mqtt_conf.azure_device_id.empty() || mqtt_conf.azure_sas_token.empty()) {
                err_printf("Azure IoT Hub missing hostname, device ID, or SAS token.\n");
                mysql_close(conn);
                return 1;
            }
            // Username: <hostname>/<device-id>/?api-version=2018-06-30
            std::string username = mqtt_conf.azure_iot_hostname + "/" + mqtt_conf.azure_device_id + "/?api-version=2018-06-30";
            connOpts.set_user_name(username);
            connOpts.set_password(mqtt_conf.azure_sas_token);
            dbg_printf("Azure IoT Hub: using SAS token authentication.\n");
            
            // Use client ID = device ID
            mqtt_conf.client_id = mqtt_conf.azure_device_id;
            
            // TLS always on – port 8883
            serverURI = "ssl://" + mqtt_conf.azure_iot_hostname + ":8883";
            
            // CA certificate: use general CA or explicit Azure CA (if provided)
            // For Azure, we may need Baltimore CyberTrust Root. We'll use the general CA file if present.
            if (file_exists(MQTT_TLS_CA)) {
                ssl_opts.set_trust_store(MQTT_TLS_CA);
                dbg_printf("Using general CA certificate for Azure IoT Hub.\n");
            } else {
                dbg_printf("No CA certificate found; using system default.\n");
            }
        }
        else if (mqtt_conf.broker_type == "azure_eventgrid") {
            // Azure Event Grid – X.509 client certificate (mTLS)
            std::string eg_cert_path = mqtt_conf.azure_eventgrid_client_cert.empty() 
                                       ? AZURE_EG_CLIENT_CERT : mqtt_conf.azure_eventgrid_client_cert;
            std::string eg_key_path  = mqtt_conf.azure_eventgrid_private_key.empty() 
                                       ? AZURE_EG_PRIVATE_KEY : mqtt_conf.azure_eventgrid_private_key;
            std::string eg_ca_path   = mqtt_conf.azure_eventgrid_ca_cert.empty() 
                                       ? AZURE_EG_CA_CERT : mqtt_conf.azure_eventgrid_ca_cert;
            
            if (!file_exists(eg_cert_path)) {
                err_printf("Azure Event Grid client certificate not found: %s\n", eg_cert_path.c_str());
                mysql_close(conn);
                return 1;
            }
            if (!file_exists(eg_key_path)) {
                err_printf("Azure Event Grid private key not found: %s\n", eg_key_path.c_str());
                mysql_close(conn);
                return 1;
            }
            ssl_opts.set_key_store(eg_cert_path);
            ssl_opts.set_private_key(eg_key_path);
            if (file_exists(eg_ca_path)) {
                ssl_opts.set_trust_store(eg_ca_path);
                dbg_printf("Using Azure Event Grid CA certificate: %s\n", eg_ca_path.c_str());
            } else {
                dbg_printf("No CA provided; using system default.\n");
            }
            
            // Use client ID from config
            if (!mqtt_conf.azure_eventgrid_client_id.empty()) {
                mqtt_conf.client_id = mqtt_conf.azure_eventgrid_client_id;
                dbg_printf("Using Event Grid Client ID: %s\n", mqtt_conf.client_id.c_str());
            } else {
                err_printf("Azure Event Grid Client ID is empty!\n");
                mysql_close(conn);
                return 1;
            }
            
            serverURI = "ssl://" + mqtt_conf.azure_eventgrid_namespace + ":8883";
            dbg_printf("Azure Event Grid namespace: %s\n", mqtt_conf.azure_eventgrid_namespace.c_str());
        }
        else {
            err_printf("Unknown broker_type: %s\n", mqtt_conf.broker_type.c_str());
            mysql_close(conn);
            return 1;
        }
        
        // Apply SSL options if TLS is used
        if (useTLS) {
            connOpts.set_ssl(ssl_opts);
            dbg_printf("TLS enabled\n");
        }
        
        dbg_printf("Server URI: %s\n", serverURI.c_str());
        dbg_printf("Client ID: %s\n", mqtt_conf.client_id.c_str());
        
        // Create MQTT client
        mqtt::async_client client_with_uri(serverURI, mqtt_conf.client_id);
        MQTTCallback cb(conn);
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
        
        // Timing variables
        struct timeval last_check = {0, 0};
        struct timeval last_publish = {0, 0};
        struct timeval last_heartbeat = {0, 0};
        struct timeval now;
        gettimeofday(&last_check, NULL);
        gettimeofday(&last_publish, NULL);
        gettimeofday(&last_heartbeat, NULL);
        
        AnalogInputConfig last_published_config = analog_conf;
        int message_count = 0;
        bool state_changed = false;
        
        dbg_printf("Starting main publish loop...\n");
        dbg_printf("  - Analog check interval: %ld ms\n", ANALOG_CHECK_INTERVAL_US / 1000);
        dbg_printf("  - Rate publish interval: %.1f seconds\n", PUBLISH_INTERVAL_US / 1000000.0);
        dbg_printf("  - Heartbeat interval: %ld seconds\n", HEARTBEAT_INTERVAL_US / 1000000);
        
        // Start configuration reload thread
        std::atomic<bool> reload_thread_running{true};
        std::thread reload_thread(configReloadThread, std::ref(analog_conf), 
                                  std::ref(reload_thread_running), 
                                  std::ref(db_manager));
        
        // Main loop
        while (true) {
            gettimeofday(&now, NULL);
            
            long check_elapsed = (now.tv_sec - last_check.tv_sec) * 1000000L + 
                                 (now.tv_usec - last_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000L + 
                                   (now.tv_usec - last_publish.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000L + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            if (check_elapsed >= ANALOG_CHECK_INTERVAL_US) {
                analog_conf = db_manager.fetchAnalogInputConfig();
                last_check = now;
                
                bool changed = false;
                for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
                    if (analog_conf.pair[i] != last_published_config.pair[i] ||
                        analog_conf.values[i] != last_published_config.values[i]) {
                        changed = true;
                        break;
                    }
                }
                if (changed) {
                    state_changed = true;
                    dbg_printf("Analog input changed\n");
                } else {
                    state_changed = false;
                }
            }
            
            bool should_publish = false;
            const char* reason = "";
            if (state_changed) {
                should_publish = true;
                reason = "state change";
                last_publish = now;
                last_heartbeat = now;
                dbg_printf("State change detected - sending immediate message\n");
            } else if (publish_elapsed >= PUBLISH_INTERVAL_US) {
                should_publish = true;
                reason = "rate";
                last_publish = now;
                dbg_printf("Rate publish\n");
            } else if (heartbeat_elapsed >= HEARTBEAT_INTERVAL_US) {
                should_publish = true;
                reason = "heartbeat";
                last_heartbeat = now;
                dbg_printf("Heartbeat publish\n");
            }
            
            if (should_publish) {
                std::string message = generate_mqtt_message(analog_conf);
                dbg_printf("Publishing (reason=%s): %s\n", reason, message.c_str());
                try {
                    mqtt::message_ptr pubmsg = mqtt::make_message(mqtt_conf.topic, message, 
                                                                   mqtt_conf.qos, false);
                    client_with_uri.publish(pubmsg);
                    dbg_printf("Published #%d (reason=%s)\n", ++message_count, reason);
                    last_published_config = analog_conf;
                    state_changed = false;
                } catch (const mqtt::exception& e) {
                    err_printf("Failed to publish message: %s\n", e.what());
                }
            }
            
            usleep(1000);
        }
        
        // Cleanup (unreachable)
        reload_thread_running = false;
        if (reload_thread.joinable()) reload_thread.join();
        mysql_close(conn);
        client_with_uri.disconnect()->wait();
        client_with_uri.stop_consuming();
        
    } catch (const std::exception& e) {
        err_printf("Fatal error: %s\n", e.what());
        return 1;
    }
    return 0;
}