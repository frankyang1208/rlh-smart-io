/*
 * OPC UA Client for open62541 v1.4.6
 * Reads data from OPC UA server based on database configuration
 */

#include <open62541/client.h>
#include <open62541/client_highlevel.h>
#include <open62541/client_subscriptions.h>
#include <open62541/plugin/log_stdout.h>
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <atomic>
#include <thread>
#include <chrono>
#include <map>
#include <string>
#include <mutex>
#include <iostream>
#include <ctime>
#include <signal.h>
#include <execinfo.h>
#include <vector>

// #define DEBUG

#ifdef DEBUG
#define dbg_printf(fmt, args...) dbg_printf("DEBUG [%s:%d] " fmt, __FUNCTION__, __LINE__, ##args)
#define dbg_mem(fmt, args...) dbg_printf("MEMORY [%s:%d] " fmt, __FUNCTION__, __LINE__, ##args)
#else
#define dbg_printf(fmt, args...)
#define dbg_mem(fmt, args...)
#endif

// Global counter for node ID operations
static std::atomic<int> nodeid_create_count(0);
static std::atomic<int> nodeid_free_count(0);
static std::mutex print_mutex;

// Track all UA_String allocations
struct StringAlloc {
    void* ptr;
    size_t size;
    const char* function;
    int line;
    char node_id[256];
};

static std::vector<StringAlloc> string_allocs;
static std::mutex string_mutex;

typedef struct {
    int id;
    int relay_number;
    std::string node_id;
    std::string data_type;
    std::string on_value;
    std::string off_value;
    std::string current_value;
    std::string description;
    time_t last_update;
} t_opcua_node;

typedef struct {
    int enabled;
    std::string endpoint_url;
    std::string app_name;
    std::string security_policy;
    std::string security_mode;
    std::string auth_type;
    std::string username;
    std::string password;
    int timeout_ms;
    int scan_interval_ms;
} t_opcua_config;

static t_opcua_config config;
static std::map<int, t_opcua_node> opcua_nodes;
static std::atomic<bool> running(true);
static std::atomic<bool> connected(false);
static UA_Client *client = nullptr;
static std::mutex data_mutex;
static std::mutex config_mutex;

// Database connection parameters
const char* DB_HOST = "localhost";
const char* DB_USER = "root";
const char* DB_PASS = "rlh@admin";
const char* DB_NAME = "smart_db";
const int DB_PORT = 3306;

// Helper function to get MySQL connection
MYSQL* get_db_connection() {
    MYSQL* conn = mysql_init(NULL);
    if (!mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, DB_PORT, NULL, 0)) {
        dbg_printf("MySQL connection failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }
    return conn;
}

// Load OPC UA client configuration from database
bool load_config_from_db() {
    MYSQL* conn = get_db_connection();
    if (!conn) return false;
    
    std::lock_guard<std::mutex> lock(config_mutex);
    
    const char *query = "SELECT enabled, client_endpoint, client_appname, client_security, "
                        "client_security_mode, client_auth_type, client_username, "
                        "client_password, client_timeout FROM opcua_config WHERE id = 1";
    
    if (mysql_query(conn, query) == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                config.enabled = (row[0] && row[0][0]) ? atoi(row[0]) : 0;
                config.endpoint_url = (row[1] && row[1][0]) ? row[1] : "opc.tcp://localhost:4840";
                config.app_name = (row[2] && row[2][0]) ? row[2] : "OPCUAClient";
                config.security_policy = (row[3] && row[3][0]) ? row[3] : "None";
                config.security_mode = (row[4] && row[4][0]) ? row[4] : "None";
                config.auth_type = (row[5] && row[5][0]) ? row[5] : "Anonymous";
                config.username = (row[6] && row[6][0]) ? row[6] : "";
                config.password = (row[7] && row[7][0]) ? row[7] : "";
                config.timeout_ms = (row[8] && row[8][0]) ? atoi(row[8]) : 10000;
                config.scan_interval_ms = 1000;
                
                dbg_printf("Config loaded: enabled=%d, endpoint=%s\n", config.enabled, config.endpoint_url.c_str());
            }
            mysql_free_result(res);
        }
    } else {
        dbg_printf("Query failed: %s\n", mysql_error(conn));
    }
    
    mysql_close(conn);
    return true;
}

// Load node mappings from database
bool load_nodes_from_db() {
    MYSQL* conn = get_db_connection();
    if (!conn) return false;
    
    const char *query = "SELECT id, relay_number, node_id, data_type, on_value, off_value, description "
                        "FROM opcua_variables ORDER BY relay_number ASC";
    
    if (mysql_query(conn, query) == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res) {
            std::lock_guard<std::mutex> lock(data_mutex);
            opcua_nodes.clear();
            
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                t_opcua_node node;
                node.id = (row[0] && row[0][0]) ? atoi(row[0]) : 0;
                node.relay_number = (row[1] && row[1][0]) ? atoi(row[1]) : 0;
                node.node_id = (row[2] && row[2][0]) ? row[2] : "";
                node.data_type = (row[3] && row[3][0]) ? row[3] : "Boolean";
                node.on_value = (row[4] && row[4][0]) ? row[4] : "true";
                node.off_value = (row[5] && row[5][0]) ? row[5] : "false";
                node.description = (row[6] && row[6][0]) ? row[6] : "";
                node.current_value = "";
                node.last_update = 0;
                
                if (node.relay_number > 0 && !node.node_id.empty()) {
                    opcua_nodes[node.relay_number] = node;
                    dbg_printf("Loaded node: relay=%d, node_id=%s, type=%s\n", 
                              node.relay_number, node.node_id.c_str(), node.data_type.c_str());
                }
            }
            mysql_free_result(res);
            dbg_printf("Loaded %zu nodes from database\n", opcua_nodes.size());
        }
    } else {
        dbg_printf("Query failed: %s\n", mysql_error(conn));
    }
    
    mysql_close(conn);
    return true;
}

// Log event to database
void log_event(const std::string& message) {
    MYSQL* conn = get_db_connection();
    if (!conn) return;
    
    char sql[600];
    char escaped_msg[400];
    mysql_real_escape_string(conn, escaped_msg, message.c_str(), message.length());
    snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('OPC UA: %s')", escaped_msg);
    
    if (mysql_query(conn, sql)) {
        dbg_printf("Failed to insert event log: %s\n", mysql_error(conn));
    }
    
    // Keep only last 150 records
    mysql_query(conn, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
    
    mysql_close(conn);
}

// Parse node ID from string format for v1.4.6
UA_NodeId parse_node_id(const std::string& node_id_str) {
    dbg_printf("=== PARSING NODE ID: '%s' ===\n", node_id_str.c_str());
    UA_NodeId nodeId = UA_NODEID_NULL;
    
    if (node_id_str.empty()) {
        dbg_printf("Error: Empty node ID string\n");
        return nodeId;
    }
    
    // Format 1: "ns=2;s=Relay1" or "ns=2;i=1001"
    if (node_id_str.find("ns=") != std::string::npos) {
        int ns = 0;
        char type = 's';
        char identifier[256] = {0};
        
        if (sscanf(node_id_str.c_str(), "ns=%d;%c=%255s", &ns, &type, identifier) >= 2) {
            nodeId.namespaceIndex = (UA_UInt16)ns;
            dbg_printf("  ns=%d, type=%c, identifier='%s'\n", ns, type, identifier);
            
            if (type == 's') {
                nodeId.identifierType = UA_NODEIDTYPE_STRING;
                dbg_printf("  Calling UA_STRING_ALLOC for '%s'\n", identifier);
                nodeId.identifier.string = UA_STRING_ALLOC(identifier);
                nodeid_create_count++;
                if (!nodeId.identifier.string.data) {
                    dbg_printf("Error: Failed to allocate string for node ID: %s\n", node_id_str.c_str());
                    return UA_NODEID_NULL;
                }
            } else if (type == 'i') {
                nodeId.identifierType = UA_NODEIDTYPE_NUMERIC;
                nodeId.identifier.numeric = (UA_UInt32)atoi(identifier);
                dbg_printf("  Numeric node ID: %u\n", nodeId.identifier.numeric);
            } else {
                dbg_printf("Error: Unknown identifier type '%c' in node ID: %s\n", type, node_id_str.c_str());
                return UA_NODEID_NULL;
            }
        } else {
            dbg_printf("Error: Failed to parse node ID: %s\n", node_id_str.c_str());
            return UA_NODEID_NULL;
        }
    } 
    // Format 2: Simple numeric or string node ID (defaults to namespace 2)
    else {
        char* endptr;
        long num = strtol(node_id_str.c_str(), &endptr, 10);
        
        if (*endptr == '\0') {
            // Pure numeric: "1001"
            nodeId = UA_NODEID_NUMERIC(2, (UA_UInt32)num);
            dbg_printf("  Simple numeric node ID: ns=2, i=%ld\n", num);
        } else {
            // Simple string node ID: "Relay1"
            nodeId.identifierType = UA_NODEIDTYPE_STRING;
            nodeId.namespaceIndex = 2;
            dbg_printf("  Calling UA_STRING_ALLOC for simple string '%s'\n", node_id_str.c_str());
            nodeId.identifier.string = UA_STRING_ALLOC(node_id_str.c_str());
            nodeid_create_count++;
            dbg_printf("  UA_STRING_ALLOC returned ptr=%p, length=%zu\n", 
                      nodeId.identifier.string.data, nodeId.identifier.string.length);
            if (!nodeId.identifier.string.data) {
                dbg_printf("Error: Failed to allocate string for node ID: %s\n", node_id_str.c_str());
                return UA_NODEID_NULL;
            }
        }
    }
    
    dbg_printf("=== PARSING COMPLETE, nodeId.type=%d ===\n", nodeId.identifierType);
    return nodeId;
}

// Read value from OPC UA node (v1.4.6 compatible)
bool read_node_value(UA_Client *client, const t_opcua_node& node, std::string& out_value) {
    dbg_printf(">>> READ_NODE_VALUE for '%s' <<<\n", node.node_id.c_str());
    
    if (!client || !connected) {
        dbg_printf("  Client not connected (client=%p, connected=%d)\n", client, connected.load());
        return false;
    }
    
    dbg_printf("  Calling parse_node_id\n");
    UA_NodeId nodeId = parse_node_id(node.node_id);
    if (UA_NodeId_isNull(&nodeId)) {
        dbg_printf("  Invalid node ID: %s\n", node.node_id.c_str());
        return false;
    }
    dbg_printf("  nodeId parsed successfully, type=%d\n", nodeId.identifierType);
    
    UA_Variant variant;
    UA_Variant_init(&variant);
    
    dbg_printf("  Calling UA_Client_readValueAttribute\n");
    UA_StatusCode retval = UA_Client_readValueAttribute(client, nodeId, &variant);
    dbg_printf("  UA_Client_readValueAttribute returned: %s\n", UA_StatusCode_name(retval));
    
    bool success = false;
    
    if (retval == UA_STATUSCODE_GOOD && UA_Variant_isScalar(&variant)) {
        char buf[256] = {0};
        
        if (node.data_type == "Boolean") {
            if (variant.type == &UA_TYPES[UA_TYPES_BOOLEAN] && variant.data) {
                UA_Boolean val = *(UA_Boolean*)variant.data;
                snprintf(buf, sizeof(buf), "%s", val ? "true" : "false");
                success = true;
                dbg_printf("  Read boolean: %s\n", buf);
            }
        } else if (node.data_type == "Int16") {
            if (variant.type == &UA_TYPES[UA_TYPES_INT16] && variant.data) {
                UA_Int16 val = *(UA_Int16*)variant.data;
                snprintf(buf, sizeof(buf), "%d", val);
                success = true;
                dbg_printf("  Read Int16: %d\n", val);
            }
        } else if (node.data_type == "Int32") {
            if (variant.type == &UA_TYPES[UA_TYPES_INT32] && variant.data) {
                UA_Int32 val = *(UA_Int32*)variant.data;
                snprintf(buf, sizeof(buf), "%d", val);
                success = true;
                dbg_printf("  Read Int32: %d\n", val);
            }
        } else if (node.data_type == "UInt32") {
            if (variant.type == &UA_TYPES[UA_TYPES_UINT32] && variant.data) {
                UA_UInt32 val = *(UA_UInt32*)variant.data;
                snprintf(buf, sizeof(buf), "%u", val);
                success = true;
                dbg_printf("  Read UInt32: %u\n", val);
            }
        } else if (node.data_type == "Float") {
            if (variant.type == &UA_TYPES[UA_TYPES_FLOAT] && variant.data) {
                UA_Float val = *(UA_Float*)variant.data;
                snprintf(buf, sizeof(buf), "%.6f", val);
                success = true;
                dbg_printf("  Read Float: %f\n", val);
            }
        } else if (node.data_type == "Double") {
            if (variant.type == &UA_TYPES[UA_TYPES_DOUBLE] && variant.data) {
                UA_Double val = *(UA_Double*)variant.data;
                snprintf(buf, sizeof(buf), "%.6f", val);
                success = true;
                dbg_printf("  Read Double: %f\n", val);
            }
        } else if (node.data_type == "String") {
            if (variant.type == &UA_TYPES[UA_TYPES_STRING] && variant.data) {
                UA_String* val = (UA_String*)variant.data;
                if (val->length > 0 && val->data) {
                    snprintf(buf, sizeof(buf), "%.*s", (int)val->length, val->data);
                    dbg_printf("  Read String: %s\n", buf);
                }
                success = true;
            }
        }
        
        out_value = std::string(buf);
    } else if (retval != UA_STATUSCODE_GOOD) {
        dbg_printf("  Failed to read node: %s\n", UA_StatusCode_name(retval));
    }
    
    dbg_printf("  Calling UA_Variant_clear\n");
    UA_Variant_clear(&variant);
    
    dbg_printf("  Calling UA_NodeId_clear for nodeId (type=%d, ptr=%p)\n", 
               nodeId.identifierType, nodeId.identifier.string.data);
    UA_NodeId_clear(&nodeId);
    nodeid_free_count++;
    dbg_printf("  UA_NodeId_clear completed\n");
    
    dbg_printf("<<< READ_NODE_VALUE complete, success=%d >>>\n", success);
    return success;
}

// Connect to OPC UA server (v1.4.6 compatible)
bool connect_to_server() {
    dbg_printf("=== CONNECT_TO_SERVER ===\n");
    
    // IMPORTANT: Don't delete client here if it exists from previous failed connection
    // Just disconnect and let it be garbage collected
    if (client) {
        dbg_printf("  Existing client found at %p, disconnecting only (not deleting)\n", client);
        UA_Client_disconnect(client);
        // DO NOT delete client here - let it be reused or overwritten
        client = nullptr;
    }
    
    dbg_printf("  Creating new client\n");
    client = UA_Client_new();
    if (!client) {
        dbg_printf("Failed to create client\n");
        return false;
    }
    dbg_printf("  Client created at %p\n", client);
    
    UA_ClientConfig *ua_config = UA_Client_getConfig(client);
    if (!ua_config) {
        dbg_printf("Failed to get client config\n");
        // Don't delete client, just set to nullptr
        client = nullptr;
        return false;
    }
    
    ua_config->timeout = config.timeout_ms;
    dbg_printf("  Timeout: %d ms\n", config.timeout_ms);
    
    if (config.security_mode == "None") {
        ua_config->securityMode = UA_MESSAGESECURITYMODE_NONE;
    }
    
    if (config.security_policy != "None") {
        std::string policy_uri = "http://opcfoundation.org/UA/SecurityPolicy#" + config.security_policy;
        ua_config->securityPolicyUri = UA_STRING_ALLOC(policy_uri.c_str());
    }
    
    if (config.auth_type == "UserName" && !config.username.empty()) {
        UA_ClientConfig_setAuthenticationUsername(ua_config, config.username.c_str(), config.password.c_str());
    }
    
    UA_ApplicationDescription *appDesc = &ua_config->clientDescription;
    appDesc->applicationName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)config.app_name.c_str());
    appDesc->applicationUri = UA_STRING_ALLOC("urn:opcua:client");
    
    dbg_printf("  Connecting to %s\n", config.endpoint_url.c_str());
    UA_StatusCode retval = UA_Client_connect(client, config.endpoint_url.c_str());
    dbg_printf("  Connection result: %s\n", UA_StatusCode_name(retval));
    
    if (retval == UA_STATUSCODE_GOOD) {
        connected = true;
        dbg_printf("Connected successfully\n");
        log_event("Connected to OPC UA server: " + config.endpoint_url);
        return true;
    } else {
        connected = false;
        dbg_printf("Connection failed, cleaning up client without deleting\n");
        // IMPORTANT: Don't call UA_Client_delete on failed connection
        // Just set to nullptr and let the next iteration create a new one
        // The client will be overwritten on next connection attempt
        client = nullptr;
        return false;
    }
}

// Disconnect from server
void disconnect_from_server() {
    dbg_printf("=== DISCONNECT_FROM_SERVER ===\n");
    if (client) {
        dbg_printf("  Disconnecting client at %p\n", client);
        UA_Client_disconnect(client);
        UA_Client_delete(client);
        client = nullptr;
        connected = false;
        dbg_printf("Disconnected\n");
        log_event("Disconnected from OPC UA server");
    }
}

// Print node value to console with timestamp
void print_node_value(int relay_number, const std::string& node_id, const std::string& value) {
    time_t now = time(nullptr);
    struct tm *tm_info = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    dbg_printf("[%s] Relay %d - Node: %s = %s\n", timestamp, relay_number, node_id.c_str(), value.c_str());
}

// Main OPC UA client loop
void opcua_client_loop() {
    dbg_printf("=== OPCUA_CLIENT_LOOP STARTED ===\n");
    int reconnect_delay = 5;
    const int max_reconnect_delay = 60;
    bool was_enabled = false;
    int loop_count = 0;
    
    while (running) {
        loop_count++;
        dbg_printf("--- Loop iteration %d ---\n", loop_count);
        
        load_config_from_db();
        
        if (config.enabled) {
            if (!was_enabled) {
                dbg_printf("OPC UA Client enabled\n");
                was_enabled = true;
                reconnect_delay = 5;
            }
            
            if (!connected) {
                dbg_printf("Not connected, attempting connection...\n");
                if (connect_to_server()) {
                    load_nodes_from_db();
                    reconnect_delay = 5;
                    dbg_printf("Connection established\n");
                } else {
                    dbg_printf("Connection failed, retrying in %d seconds\n", reconnect_delay);
                    for (int i = 0; i < reconnect_delay && running; i++) {
                        std::this_thread::sleep_for(std::chrono::seconds(1));
                    }
                    reconnect_delay = std::min(reconnect_delay * 2, max_reconnect_delay);
                    continue;
                }
            }
            
            if (connected && client) {
                dbg_printf("Reading %zu nodes\n", opcua_nodes.size());
                std::lock_guard<std::mutex> lock(data_mutex);
                
                for (auto& pair : opcua_nodes) {
                    if (!connected || !client) {
                        dbg_printf("Connection lost during read\n");
                        break;
                    }
                    
                    t_opcua_node& node = pair.second;
                    std::string value;
                    
                    if (read_node_value(client, node, value)) {
                        if (node.current_value != value) {
                            node.current_value = value;
                            node.last_update = time(nullptr);
                            print_node_value(node.relay_number, node.node_id, value);
                        }
                    }
                }
            }
            
            if (client && connected) {
                dbg_printf("Running client iteration\n");
                UA_Client_run_iterate(client, 100); 
            }
            
        } else {
            if (was_enabled) {
                dbg_printf("OPC UA Client disabled\n");
                disconnect_from_server();
                was_enabled = false;
            }
            reconnect_delay = 5;
        }
        
        if (connected) {
            std::this_thread::sleep_for(std::chrono::milliseconds(config.scan_interval_ms));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
    dbg_printf("=== OPCUA_CLIENT_LOOP ENDED ===\n");
}

// Thread to reload node mappings periodically
void reload_nodes_thread() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(30));
        if (config.enabled && connected) {
            load_nodes_from_db();
        }
    }
}

// Thread to reload configuration periodically
void reload_config_thread() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        load_config_from_db();
    }
}

// Signal handler
void signal_handler(int signal) {
    dbg_printf("\nReceived signal %d, shutting down...\n", signal);
    running = false;
}

void print_summary() {
    dbg_printf("\n=== SUMMARY ===\n");
    dbg_printf("NodeId allocations: %d\n", nodeid_create_count.load());
    dbg_printf("NodeId frees: %d\n", nodeid_free_count.load());
    dbg_printf("Difference: %d\n", nodeid_create_count.load() - nodeid_free_count.load());
    
    std::lock_guard<std::mutex> lock(string_mutex);
    if (!string_allocs.empty()) {
        dbg_printf("UNFREED STRING ALLOCATIONS: %zu\n", string_allocs.size());
        for (const auto& alloc : string_allocs) {
            dbg_printf("  %p (%zu bytes) at %s:%d for node '%s'\n", 
                   alloc.ptr, alloc.size, alloc.function, alloc.line, alloc.node_id);
        }
    } else {
        dbg_printf("No unfreed string allocations\n");
    }
    dbg_printf("================\n");
}

int main() {
    dbg_printf("OPC UA Client v1.4.6 - Reading data from OPC UA Server\n");
    dbg_printf("========================================================\n\n");
    
    // signal(SIGINT, signal_handler);
    // signal(SIGTERM, signal_handler);
    
    mysql_library_init(0, NULL, NULL);
    
    if (!load_config_from_db()) {
        dbg_printf("Warning: Failed to load configuration from database\n");
    }
    
    if (!load_nodes_from_db()) {
        dbg_printf("Warning: Failed to load node mappings from database\n");
    }
    
    dbg_printf("Configuration:\n");
    dbg_printf("  Enabled: %s\n", config.enabled ? "Yes" : "No");
    dbg_printf("  Endpoint: %s\n", config.endpoint_url.c_str());
    dbg_printf("  Security Policy: %s\n", config.security_policy.c_str());
    dbg_printf("  Security Mode: %s\n", config.security_mode.c_str());
    dbg_printf("  Auth Type: %s\n", config.auth_type.c_str());
    dbg_printf("  Timeout: %d ms\n", config.timeout_ms);
    dbg_printf("  Scan Interval: %d ms\n", config.scan_interval_ms);
    dbg_printf("  Nodes to monitor: %zu\n\n", opcua_nodes.size());
    
    std::thread client_thread(opcua_client_loop);
    std::thread reload_nodes(reload_nodes_thread);
    std::thread reload_config(reload_config_thread);
    
    client_thread.join();
    reload_nodes.join();
    reload_config.join();
    
    disconnect_from_server();
    mysql_library_end();
    
    print_summary();
    
    dbg_printf("\nOPC UA Client stopped\n");
    return 0;
}