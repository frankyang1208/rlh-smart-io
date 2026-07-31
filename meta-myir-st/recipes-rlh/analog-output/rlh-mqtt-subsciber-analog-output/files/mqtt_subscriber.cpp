/**
 * MQTT Subscriber for Analog Output Control
 * 
 * JSON format:
 * {
 *   "source": "192.168.1.212",
 *   "AI1": "01.234",
 *   "AI2": "12.345",
 *   "AI3": "03.456",
 *   "AI4": "23.567"
 * }
 * 
 * - Updates analog_output.set_value only if the output is configured for MQTT
 *   (source_method = 7, mapping_protocol = 2) and the source is allowed.
 * - Logs changes to event_log.
 * - Saves raw messages to cle_incoming_messages for CLE.
 * - Tracks publisher online/offline status in mqtt_publisher_status.
 * - No GPIO or relay logic.
 */

#include <iostream>
#include <string>
#include <map>
#include <set>
#include <vector>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <cstring>
#include <cstdio>
#include <unistd.h>

#include <fstream>
#include <sstream>
#include <regex>
#include <fcntl.h>
#include <sys/stat.h>
#include <ctime>
#include <cmath> 

#include <mqtt/async_client.h>
#include <mqtt/connect_options.h>
#include <mqtt/message.h>
#include <mqtt/ssl_options.h>
#include <mqtt/topic.h>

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
// CONSTANTS
// ============================================================================
#define MAX_PAYLOAD_SIZE 1024
#define STALE_THRESHOLD_SECONDS 30
#define DISCOVERY_CHECK_INTERVAL_SECONDS 10
#define MAX_ANALOG_CHANNELS 4

// Mapping constants (same as digital version)
#define METHOD_MAPPING       1   // source_method = 1 means mapping input enabled
#define METHOD_MAPPING_MQTT  2   // mapping_protocol = 2 means MQTT

// ============================================================================
// DATABASE CONFIGURATION
// ============================================================================
struct DBConfig {
    std::string db = "smart_db";
    std::string user = "root";
    std::string password = "rlh@admin";
    std::string host = "localhost";
    int port = 3306;
    std::string socket = "/var/lib/mysql/mysql.sock";
};

// ============================================================================
// MQTT CONFIGURATION (with AWS support)
// ============================================================================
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
    std::string broker_type = "general";
    std::string aws_endpoint = "";
    std::string aws_region = "";
    std::string aws_thing_name = "";
    std::string aws_client_cert = "";
    std::string aws_private_key = "";
    std::string aws_ca_cert = "";
};

// ============================================================================
// ANALOG OUTPUT CONFIGURATION (for mapping checks)
// ============================================================================
struct AnalogOutputConfig {
    int source_method[MAX_ANALOG_CHANNELS];       // 0=disabled, 1= mapping enabled
    int mapping_protocol[MAX_ANALOG_CHANNELS];     // 0=none, 2=MQTT
    std::string mapping_device[MAX_ANALOG_CHANNELS]; // IP or "0.0.0.0" for wildcard
};

// Global config
AnalogOutputConfig g_analogOutputConfig;

// ============================================================================
// UTILITY
// ============================================================================
bool file_exists(const std::string& path) {
    std::ifstream f(path.c_str());
    return f.good();
}

// ============================================================================
// DATABASE MANAGER
// ============================================================================
class DatabaseManager {
private:
    DBConfig config;

    MYSQL* connect() {
        MYSQL* conn = mysql_init(nullptr);
        if (!conn) return nullptr;
        if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(),
                                config.password.c_str(), config.db.c_str(),
                                config.port, config.socket.c_str(), 0)) {
            err_printf("mysql_real_connect: %s\n", mysql_error(conn));
            mysql_close(conn);
            return nullptr;
        }
        return conn;
    }

public:
    DatabaseManager() { mysql_library_init(0, nullptr, nullptr); }
    ~DatabaseManager() { mysql_library_end(); }
    
    /**
     * @brief Load analog output configuration from the database
     */
    void reloadAnalogOutputConfig() {
        MYSQL* conn = connect();
        if (!conn) return;

        // Initialize defaults
        for (int i = 0; i < MAX_ANALOG_CHANNELS; ++i) {
            g_analogOutputConfig.source_method[i] = 0;
            g_analogOutputConfig.mapping_protocol[i] = 0;
            g_analogOutputConfig.mapping_device[i] = "0.0.0.0";
        }

        std::string query = "SELECT id, source, mapping_protocol, mapping_device "
                            "FROM analog_output ORDER BY id ASC LIMIT 4";
        if (mysql_query(conn, query.c_str())) {
            err_printf("reloadAnalogOutputConfig query failed: %s\n", mysql_error(conn));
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
                g_analogOutputConfig.source_method[idx] = (row[1] != NULL) ? atoi(row[1]) : 0;
                g_analogOutputConfig.mapping_protocol[idx] = (row[2] != NULL) ? atoi(row[2]) : 0;
                if (row[3] && strlen(row[3]) > 0)
                    g_analogOutputConfig.mapping_device[idx] = row[3];
                else
                    g_analogOutputConfig.mapping_device[idx] = "0.0.0.0";

                dbg_printf("AO%d config: source_method=%d, protocol=%d, device='%s'\n",
                           id, g_analogOutputConfig.source_method[idx],
                           g_analogOutputConfig.mapping_protocol[idx],
                           g_analogOutputConfig.mapping_device[idx].c_str());
            }
            mysql_free_result(result);
        }

        mysql_close(conn);
    }

    /**
     * @brief Check if an analog output should be controlled by this MQTT source
     * @param outputId 1-based output ID (1..4)
     * @param source Source IP/name from the message
     * @return true if allowed, false otherwise
     */
    bool should_control_analog_mqtt(int outputId, const std::string& source) {
        if (outputId < 1 || outputId > MAX_ANALOG_CHANNELS) return false;
        int idx = outputId - 1;

        // Check source_method and mapping_protocol
        if (g_analogOutputConfig.source_method[idx] != METHOD_MAPPING) {
            dbg_printf("AO%d: source_method=%d (not %d) - REJECTED\n",
                       outputId, g_analogOutputConfig.source_method[idx], METHOD_MAPPING);
            return false;
        }
        if (g_analogOutputConfig.mapping_protocol[idx] != METHOD_MAPPING_MQTT) {
            dbg_printf("AO%d: mapping_protocol=%d (not %d) - REJECTED\n",
                       outputId, g_analogOutputConfig.mapping_protocol[idx], METHOD_MAPPING_MQTT);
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

    /**
     * @brief Save incoming MQTT message to cle_incoming_messages (for CLE)
     */
    bool saveIncomingMessage(const std::string& payload) {
        if (payload.length() > MAX_PAYLOAD_SIZE) {
            dbg_printf("Payload too large (%zu), rejecting\n", payload.length());
            return false;
        }
        MYSQL* conn = connect();
        if (!conn) return false;

        char* escaped = new char[payload.length() * 2 + 1];
        mysql_real_escape_string(conn, escaped, payload.c_str(), payload.length());

        // Insert or update (deduplicate by exact payload)
        std::string check = "SELECT id FROM cle_incoming_messages WHERE payload = '" +
                            std::string(escaped) + "' ORDER BY received_at DESC LIMIT 1";
        bool exists = false;
        unsigned long existing_id = 0;
        if (mysql_query(conn, check.c_str()) == 0) {
            MYSQL_RES* res = mysql_store_result(conn);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                if (row && row[0]) {
                    exists = true;
                    existing_id = strtoul(row[0], NULL, 10);
                }
                mysql_free_result(res);
            }
        }

        bool success = true;
        if (exists) {
            std::string update = "UPDATE cle_incoming_messages SET received_at = NOW() WHERE id = " +
                                 std::to_string(existing_id);
            if (mysql_query(conn, update.c_str())) {
                err_printf("Failed to update existing message: %s\n", mysql_error(conn));
                success = false;
            }
        } else {
            std::string insert = "INSERT INTO cle_incoming_messages (protocol, payload, processed, received_at) "
                                 "VALUES ('MQTT', '" + std::string(escaped) + "', 0, NOW())";
            if (mysql_query(conn, insert.c_str())) {
                err_printf("Failed to insert message: %s\n", mysql_error(conn));
                success = false;
            }
            // Keep only last 30 messages
            std::string del = "DELETE FROM cle_incoming_messages WHERE id NOT IN ("
                              "SELECT id FROM (SELECT id FROM cle_incoming_messages "
                              "ORDER BY received_at DESC LIMIT 30) AS tmp)";
            mysql_query(conn, del.c_str());
        }

        delete[] escaped;
        mysql_close(conn);
        return success;
    }

    /**
     * @brief Update an analog output value if changed, and log the event.
     * @param outputId 1-based analog output ID (1..4)
     * @param newValue New floating-point value
     * @param source Publisher source string
     * @return true if updated or no change, false on error
     */
    bool updateAnalogOutput(int outputId, double newValue, const std::string& source) {
        MYSQL* conn = connect();
        if (!conn) return false;

        bool success = true;
        // Fetch current value
        std::string select = "SELECT set_value FROM analog_output WHERE id = " + std::to_string(outputId);
        if (mysql_query(conn, select.c_str())) {
            err_printf("select analog_output failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return false;
        }

        MYSQL_RES* res = mysql_store_result(conn);
        if (!res) {
            err_printf("mysql_store_result failed: %s\n", mysql_error(conn));
            mysql_close(conn);
            return false;
        }

        bool changed = false;
        if (mysql_num_rows(res) > 0) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                double current = atof(row[0]);
                if (fabs(current - newValue) > 0.001) {
                    changed = true;
                } else {
                    dbg_printf("AO%d unchanged (current=%.3f, new=%.3f)\n", outputId, current, newValue);
                }
            }
        }
        mysql_free_result(res);

        if (changed) {
            // Update set_value
            std::string update = "UPDATE analog_output SET set_value = " + std::to_string(newValue) +
                                 " WHERE id = " + std::to_string(outputId);
            if (mysql_query(conn, update.c_str())) {
                err_printf("update analog_output failed: %s\n", mysql_error(conn));
                success = false;
            } else {
                // Log the event
                char escaped_source[255];
                mysql_real_escape_string(conn, escaped_source, source.c_str(), source.length());
                char log_text[512];
                snprintf(log_text, sizeof(log_text), "AO%d is set value: %.3f by %s via MQTT",
                         outputId, newValue, escaped_source);
                std::string log_query = "INSERT INTO event_log (log_text) VALUES ('" +
                                        std::string(log_text) + "')";
                if (mysql_query(conn, log_query.c_str())) {
                    err_printf("event_log insert failed: %s\n", mysql_error(conn));
                    // not critical, continue
                }
                // Trim event_log to last 150 entries
                mysql_query(conn, "DELETE FROM event_log WHERE id NOT IN ("
                                  "SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) AS tmp)");
                dbg_printf("AO%d updated to %.3f by %s\n", outputId, newValue, source.c_str());
            }
        }

        mysql_close(conn);
        return success;
    }

    /**
     * @brief Update publisher status with last seen and analog values
     */
    void updatePublisherStatus(const std::string& source,
                               const std::map<int, double>& values,
                               const std::string& topic) {
        MYSQL* conn = connect();
        if (!conn) return;

        auto now = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        char time_buffer[64];
        strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", localtime(&now_time));

        // Build JSON of analog values
        Json::Value valObj;
        for (const auto& pair : values)
            valObj["AI" + std::to_string(pair.first)] = pair.second;
        std::string analog_json = Json::FastWriter().write(valObj);

        char escaped_source[255], escaped_topic[255], escaped_time[64], escaped_json[1024];
        mysql_real_escape_string(conn, escaped_source, source.c_str(), source.length());
        mysql_real_escape_string(conn, escaped_topic, topic.c_str(), topic.length());
        mysql_real_escape_string(conn, escaped_time, time_buffer, strlen(time_buffer));
        mysql_real_escape_string(conn, escaped_json, analog_json.c_str(), analog_json.length());

        std::string query = "INSERT INTO mqtt_publisher_status "
                            "(publisher_name, topic, status, last_seen, messages_received, "
                            "last_analog_values, first_seen) "
                            "VALUES ('" + std::string(escaped_source) + "', '" +
                            std::string(escaped_topic) + "', 'online', '" +
                            std::string(escaped_time) + "', 1, '" +
                            std::string(escaped_json) + "', '" +
                            std::string(escaped_time) + "') "
                            "ON DUPLICATE KEY UPDATE "
                            "status = 'online', "
                            "last_seen = '" + std::string(escaped_time) + "', "
                            "messages_received = messages_received + 1, "
                            "last_analog_values = '" + std::string(escaped_json) + "'";

        if (mysql_query(conn, query.c_str()))
            err_printf("updatePublisherStatus failed: %s\n", mysql_error(conn));
        else
            dbg_printf("✓ Publisher %s updated\n", source.c_str());

        mysql_close(conn);
    }

    void markPublisherOffline(const std::string& source, const std::string& status) {
        MYSQL* conn = connect();
        if (!conn) return;

        auto now = std::chrono::system_clock::now();
        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        char time_buffer[64];
        strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", localtime(&now_time));

        char escaped_source[255], escaped_time[64], escaped_status[32];
        mysql_real_escape_string(conn, escaped_source, source.c_str(), source.length());
        mysql_real_escape_string(conn, escaped_time, time_buffer, strlen(time_buffer));
        mysql_real_escape_string(conn, escaped_status, status.c_str(), status.length());

        std::string query = "UPDATE mqtt_publisher_status SET status = '" +
                            std::string(escaped_status) + "', last_seen = '" +
                            std::string(escaped_time) + "' WHERE publisher_name = '" +
                            std::string(escaped_source) + "'";

        if (mysql_query(conn, query.c_str()))
            err_printf("markPublisherOffline failed: %s\n", mysql_error(conn));
        else
            dbg_printf("⚠️ Publisher %s marked %s\n", source.c_str(), status.c_str());

        mysql_close(conn);
    }

    void clearPublisherStatusTable() {
        MYSQL* conn = connect();
        if (!conn) return;
        mysql_query(conn, "DELETE FROM mqtt_publisher_status");
        mysql_close(conn);
    }

    MQTTConfig fetchMQTTConfig() {
        MQTTConfig mqtt_conf;
        MYSQL* conn = connect();
        if (!conn) return mqtt_conf;

        std::string query = "SELECT enable, broker, port, client_id, login, username, password, "
                            "tls, qos, topic, connection, broker_type, aws_endpoint, aws_region, "
                            "aws_thing_name, aws_client_cert, aws_private_key, aws_ca_cert "
                            "FROM mqtt_sub_conf WHERE enable = 1 LIMIT 1";
        if (mysql_query(conn, query.c_str())) {
            err_printf("fetchMQTTConfig: %s\n", mysql_error(conn));
            mysql_close(conn);
            return mqtt_conf;
        }

        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                mqtt_conf.enable          = row[0] ? atoi(row[0]) : 0;
                mqtt_conf.broker          = row[1] ? row[1] : "localhost";
                mqtt_conf.port            = row[2] ? atoi(row[2]) : 1883;
                mqtt_conf.client_id       = row[3] ? row[3] : "mqtt_subscriber";
                mqtt_conf.login           = row[4] ? atoi(row[4]) : 0;
                mqtt_conf.username        = row[5] ? row[5] : "";
                mqtt_conf.password        = row[6] ? row[6] : "";
                mqtt_conf.tls             = row[7] ? atoi(row[7]) : 0;
                mqtt_conf.qos             = row[8] ? atoi(row[8]) : 1;
                mqtt_conf.topic           = row[9] ? row[9] : "mqtt_topic";
                mqtt_conf.connection      = row[10] ? atoi(row[10]) : 0;
                mqtt_conf.broker_type     = row[11] ? row[11] : "general";
                mqtt_conf.aws_endpoint    = row[12] ? row[12] : "";
                mqtt_conf.aws_region      = row[13] ? row[13] : "";
                mqtt_conf.aws_thing_name  = row[14] ? row[14] : "";
                mqtt_conf.aws_client_cert = row[15] ? row[15] : "";
                mqtt_conf.aws_private_key = row[16] ? row[16] : "";
                mqtt_conf.aws_ca_cert     = row[17] ? row[17] : "";
            }
            mysql_free_result(res);
        }
        mysql_close(conn);
        return mqtt_conf;
    }
    
    /**
     * @brief Reset all analog outputs that are configured for MQTT mapping to 0.0
     * @return true on success, false on error
     */
    bool resetMqttAnalogOutputs() {
        MYSQL* conn = connect();
        if (!conn) return false;
        
        // Update all rows where source_method == METHOD_MAPPING and mapping_protocol == METHOD_MAPPING_MQTT
        std::string query = "UPDATE analog_output SET set_value = 0.0 "
                            "WHERE source_method = " + std::to_string(METHOD_MAPPING) +
                            " AND mapping_protocol = " + std::to_string(METHOD_MAPPING_MQTT);
        
        bool success = true;
        if (mysql_query(conn, query.c_str())) {
            err_printf("resetMqttAnalogOutputs failed: %s\n", mysql_error(conn));
            success = false;
        } else {
            dbg_printf("Reset MQTT analog outputs to 0.0\n");
        }
        mysql_close(conn);
        return success;
    }
};

// ============================================================================
// MESSAGE PARSER (Analog version)
// ============================================================================
class MessageParser {
public:
    struct ParsedMessage {
        std::string source;
        std::map<int, double> analogValues;  // channel -> value
        Json::Value rawData;
        bool isValid = false;
    };

    static ParsedMessage parse(const std::string& payload) {
        ParsedMessage result;
        if (!isValidJSON(payload)) return result;

        Json::Value root;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream iss(payload);
        if (!Json::parseFromStream(builder, iss, &root, &errors))
            return result;

        if (!root.isMember("source"))
            return result;
        result.source = root["source"].asString();

        for (int i = 1; i <= MAX_ANALOG_CHANNELS; ++i) {
            std::string key = "AI" + std::to_string(i);
            if (root.isMember(key)) {
                Json::Value val = root[key];
                if (val.isString()) {
                    try { result.analogValues[i] = std::stod(val.asString()); }
                    catch (...) {}
                } else if (val.isNumeric()) {
                    result.analogValues[i] = val.asDouble();
                }
            }
        }

        result.isValid = !result.analogValues.empty();
        result.rawData = root;
        return result;
    }

private:
    static bool isValidJSON(const std::string& str) {
        size_t start = str.find_first_not_of(" \t\n\r");
        if (start == std::string::npos) return false;
        size_t end = str.find_last_not_of(" \t\n\r");
        std::string trimmed = str.substr(start, end - start + 1);
        if ((trimmed[0] != '{' && trimmed[0] != '[') ||
            (trimmed[trimmed.length()-1] != '}' && trimmed[trimmed.length()-1] != ']'))
            return false;
        int brace = 0, bracket = 0;
        bool in_string = false, escape = false;
        for (char c : trimmed) {
            if (escape) { escape = false; continue; }
            if (c == '\\') { escape = true; continue; }
            if (c == '"') { in_string = !in_string; continue; }
            if (!in_string) {
                if (c == '{') brace++;
                else if (c == '}') brace--;
                else if (c == '[') bracket++;
                else if (c == ']') bracket--;
                if (brace < 0 || bracket < 0) return false;
            }
        }
        return (brace == 0 && bracket == 0);
    }
};

// ============================================================================
// PUBLISHER TRACKER (stale detection)
// ============================================================================
class PublisherTracker {
private:
    std::set<std::string> publishers;
    std::map<std::string, std::chrono::steady_clock::time_point> lastSeen;
    std::mutex mtx;
    DatabaseManager& db;

public:
    PublisherTracker(DatabaseManager& database) : db(database) {}

    void updatePublisher(const std::string& name) {
        std::lock_guard<std::mutex> lock(mtx);
        auto now = std::chrono::steady_clock::now();
        if (publishers.find(name) == publishers.end()) {
            publishers.insert(name);
            dbg_printf("🆕 New publisher: %s\n", name.c_str());
        }
        lastSeen[name] = now;
    }

    void checkStale() {
        std::lock_guard<std::mutex> lock(mtx);
        auto now = std::chrono::steady_clock::now();
        auto threshold = std::chrono::seconds(STALE_THRESHOLD_SECONDS);
        std::vector<std::string> stale;
        for (const auto& pair : lastSeen) {
            if (now - pair.second > threshold)
                stale.push_back(pair.first);
        }
        for (const auto& name : stale) {
            db.markPublisherOffline(name, "stale");
            publishers.erase(name);
            lastSeen.erase(name);
            dbg_printf("🗑️ Publisher %s removed (stale)\n", name.c_str());
        }
    }
};

// ============================================================================
// MQTT CALLBACK
// ============================================================================
class MQTTCallback : public virtual mqtt::callback {
private:
    mqtt::async_client& client;
    MQTTConfig& config;
    DatabaseManager& db;
    PublisherTracker& tracker;

public:
    MQTTCallback(mqtt::async_client& cl, MQTTConfig& cfg,
                 DatabaseManager& database, PublisherTracker& t)
        : client(cl), config(cfg), db(database), tracker(t) {}

    void connected(const std::string&) override {
        dbg_printf("✓ Connected to MQTT broker\n");
        client.subscribe(config.topic, config.qos);
        dbg_printf("✓ Subscribed to %s (QoS %d)\n", config.topic.c_str(), config.qos);
    }

    void connection_lost(const std::string&) override {
        dbg_printf("Disconnected from MQTT broker\n");
    }

    void message_arrived(mqtt::const_message_ptr msg) override {
        std::string payload = msg->get_payload_str();
        std::string topic = msg->get_topic();

        dbg_printf("\n📨 Message received (topic: %s)\n", topic.c_str());
        dbg_printf("  Payload: %.200s%s\n", payload.c_str(), payload.length() > 200 ? "..." : "");

        // Save raw message for CLE
        db.saveIncomingMessage(payload);

        // Parse analog data
        auto parsed = MessageParser::parse(payload);
        if (!parsed.isValid) {
            dbg_printf("  ✗ Invalid JSON or no analog fields (AI1..AI4)\n");
            return;
        }

        dbg_printf("  Source: %s\n", parsed.source.c_str());
        for (const auto& pair : parsed.analogValues)
            dbg_printf("  AI%d: %.3f\n", pair.first, pair.second);

        // Update tracker and publisher status
        tracker.updatePublisher(parsed.source);
        db.updatePublisherStatus(parsed.source, parsed.analogValues, topic);

        // For each analog channel, check if allowed then update
        for (const auto& pair : parsed.analogValues) {
            int outputId = pair.first;      // 1..4
            double newValue = pair.second;

            // First check: is this output configured for MQTT mapping?
            if (!db.should_control_analog_mqtt(outputId, parsed.source)) {
                dbg_printf("  AO%d: not allowed by configuration, skipping\n", outputId);
                continue;
            }

            // Update if changed
            if (!db.updateAnalogOutput(outputId, newValue, parsed.source)) {
                err_printf("Failed to update analog output %d\n", outputId);
            }
        }

        dbg_printf("  ✓ Analog data processed\n");
    }

    void delivery_complete(mqtt::delivery_token_ptr) override {}
};

// ============================================================================
// STALE CHECKER THREAD
// ============================================================================
void staleCheckerLoop(PublisherTracker& tracker, std::atomic<bool>& running) {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(DISCOVERY_CHECK_INTERVAL_SECONDS));
        tracker.checkStale();
    }
}

// ============================================================================
// MAIN
// ============================================================================
int main() {
    dbg_printf("=== MQTT ANALOG SUBSCRIBER (Analog Output Control) ===\n");

    DatabaseManager db;
    
    db.resetMqttAnalogOutputs();
    db.clearPublisherStatusTable();

    // Load initial analog output configuration
    db.reloadAnalogOutputConfig();

    MQTTConfig config = db.fetchMQTTConfig();
    if (config.enable != 1) {
        dbg_printf("MQTT subscriber disabled in configuration.\n");
        return 0;
    }

    dbg_printf("Configuration:\n");
    dbg_printf("  Broker: %s:%d\n", config.broker.c_str(), config.port);
    dbg_printf("  Topic: %s\n", config.topic.c_str());
    dbg_printf("  QoS: %d\n", config.qos);
    dbg_printf("  TLS: %s\n", config.tls ? "Enabled" : "Disabled");
    if (config.broker_type == "aws")
        dbg_printf("  AWS endpoint: %s\n", config.aws_endpoint.c_str());

    PublisherTracker tracker(db);

    // Build MQTT connect options
    mqtt::connect_options connOpts;
    connOpts.set_keep_alive_interval(60);
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(true);

    if (config.login && !config.username.empty()) {
        connOpts.set_user_name(config.username);
        connOpts.set_password(config.password);
        dbg_printf("  Using username: %s\n", config.username.c_str());
    }

    bool useTLS = (config.tls == 1) || (config.broker_type == "aws");
    if (config.broker_type == "aws" && !config.aws_thing_name.empty())
        config.client_id = config.aws_thing_name;

    std::string serverURI;
    if (useTLS) {
        mqtt::ssl_options ssl_opts;
        ssl_opts.set_verify(true);

        if (config.broker_type == "aws") {
            std::string cert = config.aws_client_cert.empty() ?
                               "/etc/ssl/mqtt/certs/aws/client.crt" : config.aws_client_cert;
            std::string key  = config.aws_private_key.empty() ?
                               "/etc/ssl/mqtt/certs/aws/client.key" : config.aws_private_key;
            std::string ca   = config.aws_ca_cert.empty() ?
                               "/etc/ssl/mqtt/certs/aws/root-CA.crt" : config.aws_ca_cert;

            if (!file_exists(cert) || !file_exists(key)) {
                err_printf("Missing AWS client certificate or private key.\n");
                return 1;
            }
            ssl_opts.set_key_store(cert);
            ssl_opts.set_private_key(key);
            if (file_exists(ca))
                ssl_opts.set_trust_store(ca);
            serverURI = "ssl://" + config.aws_endpoint + ":8883";
            dbg_printf("  AWS endpoint: %s\n", config.aws_endpoint.c_str());
        } else {
            const char* ca = "/etc/ssl/mqtt/certs/ca.crt";
            if (!file_exists(ca)) {
                err_printf("TLS CA file not found: %s\n", ca);
                return 1;
            }
            ssl_opts.set_trust_store(ca);
            serverURI = "ssl://" + config.broker + ":" + std::to_string(config.port);
        }
        connOpts.set_ssl(ssl_opts);
        dbg_printf("  TLS enabled\n");
    } else {
        serverURI = "tcp://" + config.broker + ":" + std::to_string(config.port);
    }

    dbg_printf("  Server URI: %s\n", serverURI.c_str());

    mqtt::async_client client(serverURI, config.client_id);
    MQTTCallback cb(client, config, db, tracker);
    client.set_callback(cb);

    std::atomic<bool> running(true);
    std::thread staleThread(staleCheckerLoop, std::ref(tracker), std::ref(running));

    // Config reload thread
    std::thread configThread([&db, &running]() {
        while (running) {
            std::this_thread::sleep_for(std::chrono::seconds(10));
            db.reloadAnalogOutputConfig();
            dbg_printf("🔄 Analog output configuration reloaded\n");
        }
    });

    dbg_printf("Connecting to MQTT broker...\n");
    bool connected = false;
    const int MAX_RETRIES = 3;
    for (int i = 0; i < MAX_RETRIES && !connected; ++i) {
        try {
            client.connect(connOpts)->wait();
            connected = true;
            dbg_printf("✓ Connected\n");
        } catch (const mqtt::exception& e) {
            err_printf("Attempt %d/%d failed: %s\n", i+1, MAX_RETRIES, e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    if (!connected) {
        err_printf("Failed to connect after %d attempts.\n", MAX_RETRIES);
        running = false;
        staleThread.join();
        configThread.join();
        return 1;
    }

    dbg_printf("Running. Press Ctrl+C to stop.\n");
    client.start_consuming();

    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    client.disconnect()->wait();
    staleThread.join();
    configThread.join();
    dbg_printf("Stopped.\n");
    return 0;
}