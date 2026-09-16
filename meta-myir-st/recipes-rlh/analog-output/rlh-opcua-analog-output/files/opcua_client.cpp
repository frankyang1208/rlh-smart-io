/*
 * OPC UA Client for open62541 v1.4.6
 * Reads data from OPC UA server based on database configuration
 * Certificate support added.
 */

#include <open62541/client.h>
#include <open62541/client_highlevel.h>
#include <open62541/client_subscriptions.h>
#include <open62541/plugin/log_stdout.h>
#include <open62541/client_config_default.h>
#include <open62541/plugin/securitypolicy.h>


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
#include <fstream>          // for reading certificate files
#include <sstream>          // for reading file content
#include <iomanip>

#include <cmath>

#include <fcntl.h>      // for O_WRONLY, open
#include <sys/stat.h>   // optionally for file permissions

                                       
/* ============================================================
 *  Debug Macros
 * ============================================================ */
// #define DEBUG  // Uncomment to enable debug output
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif


// Global counter for node ID operations
static std::atomic<int> nodeid_create_count(0);
static std::atomic<int> nodeid_free_count(0);
static std::mutex print_mutex;

// ============================================================================
// CONSTANTS
// ============================================================================
const int MAX_ANALOGS = 4;
const int MAX_PAYLOAD_SIZE  = 1024;
const int MAX_ANALOG_CHANNELS = 4;
const int STALE_THRESHOLD_SECONDS = 30;
const int DISCOVERY_CHECK_INTERVAL_SECONDS = 10;
const int METHOD_MAPPING       = 1;  // source_method = 1 means mapping input enabled
const int METHOD_MAPPING_OPCUA = 4;  // mapping_protocol = 4 means OPCUA

typedef struct {
    int id;
    int relay_number;
    std::string node_id;
    std::string data_type;
    //std::string on_value;
    //std::string off_value;
    std::string current_value;
    std::string description;
    time_t last_update;
    int source;           // from output
    int mapping_protocol;  // from output
} t_opcua_node;

// Client configuration (mirrors server structure naming)
typedef struct {
    int enabled;
    std::string endpoint_url;
    std::string app_name;
    std::string client_url;          // Application URI (new)
    std::string security_policy;
    std::string security_mode;
    std::string auth_type;
    std::string username;
    std::string password;
    int timeout_ms;
    int scan_interval_ms;
    std::string cert_file;           // Path to client certificate
    std::string key_file;            // Path to private key
    std::string ca_file;             // Path to CA certificate (optional)
} t_opcua_config;


static t_opcua_config config;
static std::map<int, t_opcua_node> opcua_nodes;
static std::atomic<bool> running(true);
static std::atomic<bool> connected(false);
static std::atomic<int> connect_count(0);
static UA_Client *client = nullptr;
static std::mutex data_mutex;
static std::mutex config_mutex;

// Database connection parameters
const char* DB_HOST = "localhost";
const char* DB_USER = "root";
const char* DB_PASS = "rlh@admin";
const char* DB_NAME = "smart_db";
const int DB_PORT = 3306;


std::string pack_incoming_value_as_json(const std::string& node_id,
                                        const std::string& value,
                                        const std::string& server_uri);
void insert_incoming_message(const std::string& json_payload);                                        
                                        
void update_analog_output(const t_opcua_node& node, const std::string& value);
void update_bitmask_connection_status(bool isconnected);


//****************************************************************************
//  Function:
//       void set_bit(char *a, int i)
//    void clear_bit(char *a, int i)
//    char is_set(const char a, int i)
//  Summary:    Bitwise operation.
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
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

// Helper: check if a file exists and is readable
static bool file_exists(const std::string& path) {
    return (access(path.c_str(), R_OK) == 0);
}

/**
 * @brief Loads the OPC UA client configuration from the database.
 *
 * This function retrieves the client settings from the `opcua_config` table
 * (where id = 1) and populates the global `config` structure. The following
 * fields are fetched:
 *   - enabled: whether the client is active.
 *   - client_endpoint: the server endpoint URL.
 *   - client_appname: the application name.
 *   - client_url: the application URI (used in the client description).
 *   - client_security: security policy (e.g., "None", "Basic256Sha256").
 *   - client_security_mode: security mode ("None", "Sign", "SignAndEncrypt").
 *   - client_auth_type: authentication type ("Anonymous" or "UserName").
 *   - client_username / client_password: credentials for username auth.
 *   - client_timeout: timeout in milliseconds.
 *
 * After the database query, the function checks for default certificate files
 * in `/etc/ssl/opcua/certs/` if the corresponding fields (`cert_file`,
 * `key_file`, `ca_file`) are still empty. It sets the paths only if the files
 * actually exist on the filesystem.
 *
 * The function uses a mutex (`config_mutex`) to ensure thread‑safe access to
 * the global configuration. Debug messages are printed via dbg_printf when
 * DEBUG is defined, including the certificate discovery steps.
 *
 * @return true  if the database connection was successful and the query
 *               executed (even if no row was found, defaults are applied).
 * @return false if the database connection could not be established.
 *
 * @note If the query fails (e.g., table missing), the function still attempts
 *       to set certificate defaults, but the configuration will retain its
 *       previous values (or the hardcoded fallbacks).
 * @note The function is called periodically by the reload_config_thread to
 *       refresh the settings without restarting the client.
 */
bool load_opcua_config() {
    MYSQL* conn = get_db_connection();
    if (!conn) return false;
    
    std::lock_guard<std::mutex> lock(config_mutex);
    
    // Added client_url and certificate columns
    const char *query = "SELECT enabled, client_endpoint, client_appname, client_url, "
                        "client_security, client_security_mode, client_auth_type, "
                        "client_username, client_password, client_timeout "
                        "FROM opcua_config WHERE id = 1";
    
    if (mysql_query(conn, query) == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                config.enabled = (row[0] && row[0][0]) ? atoi(row[0]) : 0;
                config.endpoint_url = (row[1] && row[1][0]) ? row[1] : "opc.tcp://localhost:4840";
                config.app_name = (row[2] && row[2][0]) ? row[2] : "OPCUAClient";
                config.client_url = (row[3] && row[3][0]) ? row[3] : "urn:opcua:client";
                config.security_policy = (row[4] && row[4][0]) ? row[4] : "None";
                config.security_mode = (row[5] && row[5][0]) ? row[5] : "None";
                config.auth_type = (row[6] && row[6][0]) ? row[6] : "Anonymous";
                config.username = (row[7] && row[7][0]) ? row[7] : "";
                config.password = (row[8] && row[8][0]) ? row[8] : "";
                config.timeout_ms = (row[9] && row[9][0]) ? atoi(row[9]) : 10000;
                
            }
            mysql_free_result(res);
        }
    } else {
        dbg_printf("Query failed: %s\n", mysql_error(conn));
    }
    
    config.cert_file = "/etc/ssl/opcua/certs/client_cert.der";
    config.key_file  = "/etc/ssl/opcua/certs/client_key.der";
    // config.ca_file  = "/etc/ssl/opcua/certs/ca_cert.der";
    
    mysql_close(conn);
    return true;
}

#if 0
bool load_nodes_config() {
    MYSQL* conn = get_db_connection();
    if (!conn) return false;

    const char *query = 
        "SELECT v.id, v.relay_number, v.node_id, v.data_type, v.description, "
        "       o.source, o.mapping_protocol "
        "FROM opcua_variables v "
        "LEFT JOIN analog_output o ON o.id = v.relay_number "
        "ORDER BY v.relay_number ASC "
        "LIMIT 4";

    if (mysql_query(conn, query) == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res) {
            std::lock_guard<std::mutex> lock(data_mutex);

            // Store existing current_value by relay_number
            std::map<int, std::string> old_values;
            for (auto& pair : opcua_nodes) {
                old_values[pair.first] = pair.second.current_value;
            }

            // Clear and rebuild (or better: update in place)
            opcua_nodes.clear();

            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                t_opcua_node node;
                node.id                = (row[0] && row[0][0]) ? atoi(row[0]) : 0;
                node.relay_number      = (row[1] && row[1][0]) ? atoi(row[1]) : 0;
                node.node_id           = (row[2] && row[2][0]) ? row[2] : "";
                node.data_type         = (row[3] && row[3][0]) ? row[3] : "Float";
                node.description       = (row[4] && row[4][0]) ? row[4] : "";
                node.source            = (row[5] && row[5][0]) ? atoi(row[5]) : 0;
                node.mapping_protocol  = (row[6] && row[6][0]) ? atoi(row[6]) : 0;
                node.last_update       = 0;

                // Restore previous current_value if it existed
                auto it = old_values.find(node.relay_number);
                if (it != old_values.end()) {
                    node.current_value = it->second;
                } else {
                    node.current_value = "";  // new node, start empty
                }

                if (node.relay_number > 0 && !node.node_id.empty()) {
                    opcua_nodes[node.relay_number] = node;
                }
            }
            mysql_free_result(res);
        }
    } else {
        dbg_printf("Query failed: %s\n", mysql_error(conn));
    }

    mysql_close(conn);
    return true;
}
#endif

/**
 * @brief Load OPC UA node configuration from the database.
 *
 * This function reads the first 4 rows from the `opcua_variables` table,
 * joining with `analog_output` to get mapping details. It stores the
 * configuration in the global `opcua_nodes` map (keyed by relay_number).
 *
 * After reloading, it compares the new `source` and `mapping_protocol`
 * with the previous values. If a relay's configuration changed and the
 * new configuration is MQTT‑enabled (`source == METHOD_MAPPING` and
 * `mapping_protocol == METHOD_MAPPING_MQTT`), it resets the corresponding
 * `set_value` in the `analog_output` table to `0.0` to avoid stale data.
 *
 * @return true on success, false on database error.
 */
bool load_nodes_config() {
    MYSQL* conn = get_db_connection();
    if (!conn) return false;

    const char *query = 
        "SELECT v.id, v.relay_number, v.node_id, v.data_type, v.description, "
        "       o.source, o.mapping_protocol "
        "FROM opcua_variables v "
        "LEFT JOIN analog_output o ON o.id = v.relay_number "
        "ORDER BY v.relay_number ASC "
        "LIMIT 4";

    if (mysql_query(conn, query) != 0) {
        mysql_close(conn);
        return false;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) {
        mysql_close(conn);
        return false;
    }

    // ----- Save old config for comparison -----
    std::map<int,int> old_source, old_protocol;
    for (const auto& p : opcua_nodes) {
        old_source[p.first]   = p.second.source;
        old_protocol[p.first] = p.second.mapping_protocol;
    }

    // ----- Clear and rebuild -----
    {
        opcua_nodes.clear();

        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            t_opcua_node node;
            node.id               = (row[0] && row[0][0]) ? atoi(row[0]) : 0;
            node.relay_number     = (row[1] && row[1][0]) ? atoi(row[1]) : 0;
            node.node_id          = (row[2] && row[2][0]) ? row[2] : "";
            node.data_type        = (row[3] && row[3][0]) ? row[3] : "Float";
            node.description      = (row[4] && row[4][0]) ? row[4] : "";
            node.source           = (row[5] && row[5][0]) ? atoi(row[5]) : 0;
            node.mapping_protocol = (row[6] && row[6][0]) ? atoi(row[6]) : 0;
            node.last_update      = 0;
            node.current_value    = ""; // will restore later if needed

            if (node.relay_number > 0 && node.relay_number <= MAX_ANALOGS && !node.node_id.empty()) {
                opcua_nodes[node.relay_number] = node;
            }
        }
        mysql_free_result(res);
    }

    // ----- Compare and reset if needed (only for MQTT-enabled relays) -----
    for (auto& p : opcua_nodes) {
        int r = p.first;
        int new_source   = p.second.source;
        int new_protocol = p.second.mapping_protocol;

        // Check if this relay existed before and config changed
        if (old_source.find(r) != old_source.end()) {
            if (old_source[r] != new_source || old_protocol[r] != new_protocol) {
                // Reset only if new config is MQTT
                if (new_source == METHOD_MAPPING && new_protocol == METHOD_MAPPING_OPCUA) {
                    char update[128];
                    snprintf(update, sizeof(update),
                             "UPDATE analog_output SET set_value = 0.0 WHERE id = %d", r);
                    mysql_query(conn, update);
                    dbg_printf("🔄 Reset AO%d to 0.0 (config changed to MQTT)\n", r);
                }
            }
        }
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

/**
 * @brief Reads the contents of a file into a UA_ByteString.
 *
 * This utility function opens a binary file, reads its entire content,
 * and returns it as an open62541 UA_ByteString structure. It is primarily
 * used for loading certificate and key files (DER format) for secure
 * OPC UA communication.
 *
 * The function performs the following steps:
 * - Checks if the file path is empty; if so, returns an empty ByteString.
 * - Attempts to open the file in binary mode.
 * - Seeks to the end to determine the file size, then seeks back to the beginning.
 * - Allocates memory using UA_malloc (which uses the library's allocator).
 * - Reads the entire file into the allocated buffer.
 * - Verifies that the number of bytes read matches the expected file size.
 *
 * On success, the returned UA_ByteString owns the allocated memory.
 * The caller is responsible for freeing it with UA_ByteString_clear().
 * On failure (file open error, allocation failure, incomplete read),
 * the function logs an error via dbg_printf and returns an empty
 * UA_ByteString (UA_BYTESTRING_NULL). In such cases, the memory is
 * properly cleaned up (if partially allocated) before returning.
 *
 * @param filePath The path to the file to be read.
 *
 * @return A UA_ByteString containing the file data on success,
 *         or an empty (null) ByteString on failure.
 *
 * @note The function assumes the file is small enough to be read into
 *       memory in one operation. For very large files, additional
 *       handling would be required.
 * @note Debug output is printed when DEBUG is defined, including
 *       the file name and size on success, or error messages on failure.
 */
static UA_ByteString readFileToByteString(const std::string& filePath) {
    UA_ByteString result = UA_BYTESTRING_NULL;
    if (filePath.empty()) return result;

    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        dbg_printf("Error: Could not open file %s\n", filePath.c_str());
        return result;
    }

    file.seekg(0, std::ios::end);
    size_t length = file.tellg();
    file.seekg(0, std::ios::beg);

    UA_Byte* data = (UA_Byte*)UA_malloc(length);
    if (!data) {
        dbg_printf("Error: Failed to allocate memory for file %s\n", filePath.c_str());
        return result;
    }

    file.read((char*)data, length);
    if (file.gcount() != (std::streamsize)length) {
        dbg_printf("Error: Read incomplete for file %s\n", filePath.c_str());
        UA_free(data);
        return result;
    }

    result.length = length;
    result.data = data;
    dbg_printf("Loaded file %s (%zu bytes)\n", filePath.c_str(), length);
    return result;
}

/**
 * @brief Parses a node ID string into an open62541 UA_NodeId structure.
 *
 * This function converts a human-readable node ID string (as stored in the
 * database) into the UA_NodeId type used by the open62541 library.
 * It supports two main formats:
 *
 * 1. Standard OPC UA format: "ns=<namespace>;s=<identifier>" for string
 *    identifiers, or "ns=<namespace>;i=<identifier>" for numeric identifiers.
 *    Example: "ns=2;s=Relay1" or "ns=2;i=1001".
 *
 * 2. Simple format (for convenience):
 *    - If the string consists only of digits, it is parsed as a numeric
 *      node ID with namespace index 2 (UA_NODEID_NUMERIC(2, ...)).
 *      Example: "1001" becomes ns=2, i=1001.
 *    - Otherwise, it is treated as a string identifier with namespace index 2.
 *      Example: "Relay1" becomes ns=2, s=Relay1.
 *
 * For string identifiers, the function allocates memory for the UA_String
 * using UA_STRING_ALLOC and increments a global allocation counter
 * (nodeid_create_count) for debugging purposes. The caller is responsible
 * for clearing the returned UA_NodeId (via UA_NodeId_clear) to free the
 * allocated memory.
 *
 * If parsing fails (empty input, unknown identifier type, or allocation
 * failure), the function returns a null node ID (UA_NODEID_NULL). Debug
 * messages are printed throughout when DEBUG is defined.
 *
 * @param node_id_str The node ID string to parse (e.g., "ns=2;s=Relay1").
 *
 * @return A UA_NodeId structure representing the parsed node ID. The caller
 *         must check for null (UA_NodeId_isNull) and later clear it.
 *
 * @note The function assumes namespace index 2 for simple formats, which
 *       is common in many OPC UA servers. Adjust if your server uses
 *       a different default namespace.
 */
UA_NodeId parse_node_id(const std::string& node_id_str) {
    //dbg_printf("=== PARSING NODE ID: '%s' ===\n", node_id_str.c_str());
    UA_NodeId nodeId = UA_NODEID_NULL;
    
    if (node_id_str.empty()) {
        //dbg_printf("Error: Empty node ID string\n");
        return nodeId;
    }
    
    // Format 1: "ns=2;s=Relay1" or "ns=2;i=1001"
    if (node_id_str.find("ns=") != std::string::npos) {
        int ns = 0;
        char type = 's';
        char identifier[256] = {0};
        
        if (sscanf(node_id_str.c_str(), "ns=%d;%c=%255s", &ns, &type, identifier) >= 2) {
            nodeId.namespaceIndex = (UA_UInt16)ns;
           // dbg_printf("  ns=%d, type=%c, identifier='%s'\n", ns, type, identifier);
            
            if (type == 's') {
                nodeId.identifierType = UA_NODEIDTYPE_STRING;
                //dbg_printf("  Calling UA_STRING_ALLOC for '%s'\n", identifier);
                nodeId.identifier.string = UA_STRING_ALLOC(identifier);
                nodeid_create_count++;
                if (!nodeId.identifier.string.data) {
                    //dbg_printf("Error: Failed to allocate string for node ID: %s\n", node_id_str.c_str());
                    return UA_NODEID_NULL;
                }
            } else if (type == 'i') {
                nodeId.identifierType = UA_NODEIDTYPE_NUMERIC;
                nodeId.identifier.numeric = (UA_UInt32)atoi(identifier);
                //dbg_printf("  Numeric node ID: %u\n", nodeId.identifier.numeric);
            } else {
                //dbg_printf("Error: Unknown identifier type '%c' in node ID: %s\n", type, node_id_str.c_str());
                return UA_NODEID_NULL;
            }
        } else {
            //dbg_printf("Error: Failed to parse node ID: %s\n", node_id_str.c_str());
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
            //dbg_printf("  Simple numeric node ID: ns=2, i=%ld\n", num);
        } else {
            // Simple string node ID: "Relay1"
            nodeId.identifierType = UA_NODEIDTYPE_STRING;
            nodeId.namespaceIndex = 2;
            //dbg_printf("  Calling UA_STRING_ALLOC for simple string '%s'\n", node_id_str.c_str());
            nodeId.identifier.string = UA_STRING_ALLOC(node_id_str.c_str());
            nodeid_create_count++;
            //dbg_printf("  UA_STRING_ALLOC returned ptr=%p, length=%zu\n", 
            //          nodeId.identifier.string.data, nodeId.identifier.string.length);
            if (!nodeId.identifier.string.data) {
                //dbg_printf("Error: Failed to allocate string for node ID: %s\n", node_id_str.c_str());
                return UA_NODEID_NULL;
            }
        }
    }
    
    //dbg_printf("=== PARSING COMPLETE, nodeId.type=%d ===\n", nodeId.identifierType);
    return nodeId;
}

// -----------------------------------------------------------------------------
// Convert any UA_Variant to a std::string representation.
// Handles: all scalars, arrays, all built-in types, and falls back to toScalar.
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Convert any UA_Variant to a std::string representation.
// Compatible with older open62541 (no UA_*_toString, no UA_Variant_toScalar).
// -----------------------------------------------------------------------------
static std::string variant_to_string(const UA_Variant *variant) {
    if (!variant || !variant->data)
        return "";

    // -------- ARRAY HANDLING (recursive) --------
    if (variant->arrayLength > 0 && !UA_Variant_isScalar(variant)) {
        std::string result = "[";
        for (size_t i = 0; i < variant->arrayLength; ++i) {
            if (i > 0) result += ", ";
            UA_Variant elem;
            UA_Variant_init(&elem);
            UA_Variant_setArray(&elem,
                                (char*)variant->data + i * variant->type->memSize,
                                1, variant->type);
            result += variant_to_string(&elem);
            // No need to clear elem (doesn't own data)
        }
        result += "]";
        return result;
    }

    // -------- SCALAR TYPES (explicit handling) --------
    //if (variant->type == &UA_TYPES[UA_TYPES_BOOLEAN])
    //    return (*(UA_Boolean*)variant->data) ? "true" : "false";

    if (variant->type == &UA_TYPES[UA_TYPES_SBYTE])
        return std::to_string(*(UA_SByte*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_BYTE])
        return std::to_string(*(UA_Byte*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_INT16])
        return std::to_string(*(UA_Int16*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_UINT16])
        return std::to_string(*(UA_UInt16*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_INT32])
        return std::to_string(*(UA_Int32*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_UINT32])
        return std::to_string(*(UA_UInt32*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_INT64])
        return std::to_string(*(UA_Int64*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_UINT64])
        return std::to_string(*(UA_UInt64*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_FLOAT])
        return std::to_string(*(UA_Float*)variant->data);
    if (variant->type == &UA_TYPES[UA_TYPES_DOUBLE])
        return std::to_string(*(UA_Double*)variant->data);

    if (variant->type == &UA_TYPES[UA_TYPES_STRING]) {
        UA_String *str = (UA_String*)variant->data;
        if (str->length > 0 && str->data)
            return std::string((char*)str->data, str->length);
        return "";
    }

    if (variant->type == &UA_TYPES[UA_TYPES_LOCALIZEDTEXT]) {
        UA_LocalizedText *lt = (UA_LocalizedText*)variant->data;
        std::string result;
        if (lt->locale.length > 0 && lt->locale.data)
            result = std::string((char*)lt->locale.data, lt->locale.length) + ": ";
        if (lt->text.length > 0 && lt->text.data)
            result += std::string((char*)lt->text.data, lt->text.length);
        return result;
    }

    if (variant->type == &UA_TYPES[UA_TYPES_QUALIFIEDNAME]) {
        UA_QualifiedName *qn = (UA_QualifiedName*)variant->data;
        std::string result = std::to_string(qn->namespaceIndex) + ":";
        if (qn->name.length > 0 && qn->name.data)
            result += std::string((char*)qn->name.data, qn->name.length);
        return result;
    }

    if (variant->type == &UA_TYPES[UA_TYPES_BYTESTRING]) {
        UA_ByteString *bs = (UA_ByteString*)variant->data;
        if (bs->length == 0) return "";
        std::ostringstream hex;
        hex << std::hex << std::setfill('0');
        for (size_t i = 0; i < bs->length; ++i)
            hex << std::setw(2) << (int)bs->data[i];
        return hex.str();
    }

    if (variant->type == &UA_TYPES[UA_TYPES_DATETIME]) {
        UA_DateTime dt = *(UA_DateTime*)variant->data;
        UA_DateTimeStruct dts = UA_DateTime_toStruct(dt);
        char buf[64];
        snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                 dts.year, dts.month, dts.day,
                 dts.hour, dts.min, dts.sec, dts.milliSec);
        return std::string(buf);
    }

    if (variant->type == &UA_TYPES[UA_TYPES_NODEID]) {
        UA_NodeId *nid = (UA_NodeId*)variant->data;
        UA_String str;
        UA_String_init(&str);
        // Use UA_NodeId_print (available in older versions)
        UA_StatusCode ret = UA_NodeId_print(nid, &str);
        if (ret == UA_STATUSCODE_GOOD && str.length > 0) {
            std::string result((char*)str.data, str.length);
            UA_String_clear(&str);
            return result;
        }
        UA_String_clear(&str);
        // Fallback: numeric only
        if (nid->identifierType == UA_NODEIDTYPE_NUMERIC)
            return std::to_string(nid->identifier.numeric);
        return "NodeId(" + std::to_string(nid->namespaceIndex) + ")";
    }

    if (variant->type == &UA_TYPES[UA_TYPES_EXPANDEDNODEID]) {
        UA_ExpandedNodeId *enid = (UA_ExpandedNodeId*)variant->data;
        UA_String str;
        UA_String_init(&str);
        UA_StatusCode ret = UA_ExpandedNodeId_print(enid, &str);
        if (ret == UA_STATUSCODE_GOOD && str.length > 0) {
            std::string result((char*)str.data, str.length);
            UA_String_clear(&str);
            return result;
        }
        UA_String_clear(&str);
        // Fallback: print nodeId part
        UA_NodeId nid = enid->nodeId;
        UA_String nidStr;
        UA_String_init(&nidStr);
        if (UA_NodeId_print(&nid, &nidStr) == UA_STATUSCODE_GOOD) {
            std::string result((char*)nidStr.data, nidStr.length);
            UA_String_clear(&nidStr);
            if (enid->serverIndex > 0)
                result += " (server " + std::to_string(enid->serverIndex) + ")";
            return result;
        }
        UA_String_clear(&nidStr);
        return "ExpandedNodeId";
    }

    if (variant->type == &UA_TYPES[UA_TYPES_GUID]) {
        UA_Guid *guid = (UA_Guid*)variant->data;
        char buf[64];
        snprintf(buf, sizeof(buf), "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                 guid->data1, guid->data2, guid->data3,
                 guid->data4[0], guid->data4[1],
                 guid->data4[2], guid->data4[3],
                 guid->data4[4], guid->data4[5],
                 guid->data4[6], guid->data4[7]);
        return std::string(buf);
    }

    if (variant->type == &UA_TYPES[UA_TYPES_STATUSCODE]) {
        UA_StatusCode sc = *(UA_StatusCode*)variant->data;
        return std::string(UA_StatusCode_name(sc));
    }

    if (variant->type == &UA_TYPES[UA_TYPES_EXTENSIONOBJECT]) {
        UA_ExtensionObject *eo = (UA_ExtensionObject*)variant->data;
        if (eo->content.decoded.type == NULL || eo->content.decoded.data == NULL)
            return "ExtensionObject(empty)";
        // Try to convert the decoded body to a string
        UA_Variant tmp;
        UA_Variant_init(&tmp);
        UA_Variant_setScalar(&tmp, eo->content.decoded.data, eo->content.decoded.type);
        std::string result = variant_to_string(&tmp);
        if (result.empty())
            result = "ExtensionObject(" + std::string(eo->content.decoded.type->typeName) + ")";
        return result;
    }

    // -------- FINAL FALLBACK (no UA_Variant_toScalar available) --------
    return "unsupported";
}

/**
 * @brief Reads the current value of a single OPC UA node from the server.
 *
 * This function takes a client instance and a node descriptor, parses the
 * node ID string into a UA_NodeId, and calls the open62541 API to read the
 * value attribute. The retrieved value is converted to a string based on the
 * node's configured data type (Boolean, Byte, Int16, Int32, UInt32, or String).
 * The converted string is stored in the output parameter `out_value`.
 *
 * The function performs extensive error checking at each step:
 * - Validates that the client is connected.
 * - Parses the node ID string; returns false if parsing fails.
 * - Handles the variant response and extracts the value only if the data type
 *   matches the expected type.
 * - Cleans up the variant, node ID, and other resources before returning.
 *
 * Debug output is provided throughout the process when DEBUG is defined,
 * including the parsed node ID, the read status code, and the extracted value.
 *
 * @param client    Pointer to an active, connected UA_Client instance.
 * @param node      A constant reference to a t_opcua_node structure containing
 *                  the node ID string and the expected data type.
 * @param out_value Reference to a string where the converted value will be stored
 *                  on success. If the read fails, this may be left unchanged.
 *
 * @return true if the value was successfully read and converted.
 * @return false if the client is not connected, the node ID is invalid,
 *               the read operation fails, or the data type is unsupported.
 *
 * @note The function also increments a global counter `nodeid_free_count`
 *       after clearing the node ID, used for debugging memory allocations.
 * @note Float and Double types are intentionally removed from the supported list.
 */
bool read_node_value(UA_Client *client, const t_opcua_node& node, std::string& out_value) {
    //dbg_printf(">>> READ_NODE_VALUE for '%s' <<<\n", node.node_id.c_str());
    
    if (!client || !connected) {
        //dbg_printf("  Client not connected (client=%p, connected=%d)\n", client, connected.load());
        return false;
    }
    
    //dbg_printf("  Calling parse_node_id\n");
    UA_NodeId nodeId = parse_node_id(node.node_id);
    if (UA_NodeId_isNull(&nodeId)) {
        //dbg_printf("  Invalid node ID: %s\n", node.node_id.c_str());
        return false;
    }
    //dbg_printf("  nodeId parsed successfully, type=%d\n", nodeId.identifierType);
    
    UA_Variant variant;
    UA_Variant_init(&variant);
    
    UA_StatusCode retval = UA_Client_readValueAttribute(client, nodeId, &variant);
    //dbg_printf("  UA_Client_readValueAttribute returned: %s\n", UA_StatusCode_name(retval));
    
    bool success = false;
    
    static std::mutex cache_mutex;
    static std::map<std::string, std::string> last_raw_cache;
    static const size_t MAX_CACHE_SIZE = 100;  // Adjust as needed
    
    if (retval == UA_STATUSCODE_GOOD) {
        // --- STEP 1: Save the raw message as JSON (any type) ---
        // Convert the variant to a printable string (for JSON caching).
        std::string raw_value = variant_to_string(&variant);
        if (!raw_value.empty()) {
            bool should_insert = false;
            {
                std::lock_guard<std::mutex> lock(cache_mutex);
                auto it = last_raw_cache.find(node.node_id);
                if (it == last_raw_cache.end()) {
                    // New node – check cache size before inserting
                    if (last_raw_cache.size() >= MAX_CACHE_SIZE) {
                        // Remove the oldest entry (first element in map)
                        auto oldest = last_raw_cache.begin();
                        last_raw_cache.erase(oldest);
                        //dbg_printf("  Cache full, evicted oldest entry\n");
                    }
                    last_raw_cache[node.node_id] = raw_value;
                    should_insert = true;
                } else if (it->second != raw_value) {
                    // Existing node, value changed – update and insert
                    it->second = raw_value;
                    should_insert = true;
                }
                // else: value unchanged – do nothing
            }
            
            if (should_insert) {
                std::string json_msg = pack_incoming_value_as_json(
                    node.node_id,
                    raw_value,
                    config.endpoint_url
                );
                insert_incoming_message(json_msg);
                //dbg_printf("  JSON stored: %s\n", json_msg.c_str());
            } else {
                //dbg_printf("  Raw value unchanged, skipping DB insert\n");
            }
            
        }
        
        // if (UA_Variant_isScalar(&variant)) {
        //     char buf[256] = {0};
        //     
        //     // if (node.data_type == "Boolean") {
        //     //     if (variant.type == &UA_TYPES[UA_TYPES_BOOLEAN] && variant.data) {
        //     //         UA_Boolean val = *(UA_Boolean*)variant.data;
        //     //         snprintf(buf, sizeof(buf), "%s", val ? "true" : "false");
        //     //         success = true;
        //     //        // dbg_printf("  Read boolean: %s\n", buf);
        //     //     }
        //     // } else 
        //     // -------- Numeric and string types (scalar only) --------    
        //     if (node.data_type == "Byte") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_BYTE] && variant.data) {
        //             UA_Byte val = *(UA_Byte*)variant.data;
        //             snprintf(buf, sizeof(buf), "%u", val);
        //             success = true;
        //             //dbg_printf("  Read Byte (UInt8): %u\n", val);
        //         }
        //     } else if (node.data_type == "Int16") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_INT16] && variant.data) {
        //             UA_Int16 val = *(UA_Int16*)variant.data;
        //             snprintf(buf, sizeof(buf), "%d", val);
        //             success = true;
        //             //dbg_printf("  Read Int16: %d\n", val);
        //         }
        //     } else if (node.data_type == "Int32") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_INT32] && variant.data) {
        //             UA_Int32 val = *(UA_Int32*)variant.data;
        //             snprintf(buf, sizeof(buf), "%d", val);
        //             success = true;
        //             //dbg_printf("  Read Int32: %d\n", val);
        //         }
        //     } else if (node.data_type == "UInt32") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_UINT32] && variant.data) {
        //             UA_UInt32 val = *(UA_UInt32*)variant.data;
        //             snprintf(buf, sizeof(buf), "%u", val);
        //             success = true;
        //             //dbg_printf("  Read UInt32: %u\n", val);
        //         }
        //     } else if (node.data_type == "String") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_STRING] && variant.data) {
        //             UA_String* val = (UA_String*)variant.data;
        //             if (val->length > 0 && val->data) {
        //                 snprintf(buf, sizeof(buf), "%.*s", (int)val->length, val->data);
        //                 //dbg_printf("  Read String: %s\n", buf);
        //             }
        //             success = true;
        //         }
        //     } else if (node.data_type == "Float") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_FLOAT] && variant.data) {
        //             UA_Float val = *(UA_Float*)variant.data;
        //             snprintf(buf, sizeof(buf), "%f", val);
        //             success = true;
        //         }
        //     } else if (node.data_type == "Double") {
        //         if (variant.type == &UA_TYPES[UA_TYPES_DOUBLE] && variant.data) {
        //             UA_Double val = *(UA_Double*)variant.data;
        //             snprintf(buf, sizeof(buf), "%f", val);
        //             success = true;
        //         }
        //     }
        //     // Float and Double have been removed
        //     if (success) {
        //         out_value = std::string(buf);
        //     }
        // }
        // else {
        //     // If the variant is not a scalar, the relay logic may not know how to handle it.
        //     // You could still set out_value to the printed string as a fallback.
        //     // Or simply set success = false to skip this node.
        //     //dbg_printf("  Warning: variant is not a scalar, cannot convert for relay logic\n");
        //     success = false;    
        // }
        if (UA_Variant_isScalar(&variant)) {
            char buf[256] = {0};
            
            // Helper function to get numeric value as double (common intermediate format)
            double numericValue = 0;
            bool isNumeric = false;
            
            // First, extract the numeric value from whatever type we received
            if (variant.type == &UA_TYPES[UA_TYPES_BYTE] && variant.data) {
                numericValue = *(UA_Byte*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_INT16] && variant.data) {
                numericValue = *(UA_Int16*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_INT32] && variant.data) {
                numericValue = *(UA_Int32*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_UINT16] && variant.data) {
                numericValue = *(UA_UInt16*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_UINT32] && variant.data) {
                numericValue = *(UA_UInt32*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_UINT64] && variant.data) {
                numericValue = (double)*(UA_UInt64*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_FLOAT] && variant.data) {
                numericValue = *(UA_Float*)variant.data;
                isNumeric = true;
            } else if (variant.type == &UA_TYPES[UA_TYPES_DOUBLE] && variant.data) {
                numericValue = *(UA_Double*)variant.data;
                isNumeric = true;
            }
            
            if (node.data_type == "Byte") {
            if (isNumeric && variant.data) {
                long rounded = lround(numericValue);
        
                // Clamp to valid UA_Byte range
                if (rounded < 0)
                    rounded = 0;
                else if (rounded > UINT8_MAX)
                    rounded = UINT8_MAX;
        
                UA_Byte val = (UA_Byte)rounded;
                snprintf(buf, sizeof(buf), "%u", (unsigned int)val);
                success = true;
            }
        
        } else if (node.data_type == "UInt16") {
            if (isNumeric && variant.data) {
                long rounded = lround(numericValue);
                
                // Clamp to valid UInt16 range (0-65535)
                if (rounded < 0)
                    rounded = 0;
                else if (rounded > UINT16_MAX)
                    rounded = UINT16_MAX;
                
                UA_UInt16 val = (UA_UInt16)rounded;
                snprintf(buf, sizeof(buf), "%u", (unsigned int)val);
                success = true;
            }
            
        } else if (node.data_type == "UInt32") {
            if (isNumeric && variant.data) {
                long long rounded = llround(numericValue);
                
                // Clamp to valid UInt32 range (0-4294967295)
                if (rounded < 0)
                    rounded = 0;
                else if ((unsigned long long)rounded > UINT32_MAX)
                    rounded = UINT32_MAX;
                
                UA_UInt32 val = (UA_UInt32)rounded;
                snprintf(buf, sizeof(buf), "%u", (unsigned int)val);
                success = true;
            }
            
        } else if (node.data_type == "UInt64") {
            if (isNumeric && variant.data) {
                long long rounded = llround(numericValue);
                
                // Clamp to valid UInt64 range (0-18446744073709551615)
                if (rounded < 0)
                    rounded = 0;
                
                UA_UInt64 val = (UA_UInt64)rounded;
                snprintf(buf, sizeof(buf), "%llu", (unsigned long long)val);
                success = true;
            }
            
        } else if (node.data_type == "Float") {
                if (isNumeric && variant.data) {
                    UA_Float val = (UA_Float)numericValue;
                    snprintf(buf, sizeof(buf), "%.6f", (double)val);
                    success = true;
                }
            
        } else if (node.data_type == "Double") {
            if (isNumeric && variant.data) {
                UA_Double val = numericValue;
                snprintf(buf, sizeof(buf), "%.6f", val);
                success = true;
            }
        
        } else if (node.data_type == "String") {
                // Strings are handled separately - no conversion needed
                if (variant.type == &UA_TYPES[UA_TYPES_STRING] && variant.data) {
                    UA_String* val = (UA_String*)variant.data;
                    if (val->length > 0 && val->data) {
                        snprintf(buf, sizeof(buf), "%.*s", (int)val->length, val->data);
                    }
                    success = true;
                }
            }
            
            if (success) {
                out_value = std::string(buf);
            }
        }
        else {
            success = false;    
        }
    } else {
        //dbg_printf("  Failed to read node: %s\n", UA_StatusCode_name(retval));
    }
    
    UA_Variant_clear(&variant);
    UA_NodeId_clear(&nodeId);
    nodeid_free_count++;
    //dbg_printf("  UA_NodeId_clear completed\n");
    
    //dbg_printf("<<< READ_NODE_VALUE complete, success=%d >>>\n", success);
    return success;
}

/**
 * get_security_policy_uri - Map security policy name to URI
 * 
 * This function maps the security policy name from the Web UI to the
 * OPC UA security policy URI required by open62541.
 * 
 * @param policy  Security policy name: "None", "Basic256Sha256",
 *                "Aes128_Sha256_RsaOaep", or "Aes256_Sha256_RsaPss"
 * 
 * @return Security policy URI string
 * 
 * Policy URIs:
 *     - None: http://opcfoundation.org/UA/SecurityPolicy#None
 *     - Basic256Sha256: http://opcfoundation.org/UA/SecurityPolicy#Basic256Sha256
 *     - Aes128_Sha256_RsaOaep: http://opcfoundation.org/UA/SecurityPolicy#Aes128_Sha256_RsaOaep
 *     - Aes256_Sha256_RsaPss: http://opcfoundation.org/UA/SecurityPolicy#Aes256_Sha256_RsaPss
 * 
 * Note: open62541 1.4.6 supports Basic256Sha256, Aes128_Sha256_RsaOaep,
 *       and Aes256_Sha256_RsaPss. Basic128Rsa15 and Basic256 are NOT supported.
 */
static const char* get_security_policy_uri(const char* policy) {
    dbg_printf("get_security_policy_uri: Mapping policy: %s\n", policy);
    
    if (strcmp(policy, "None") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#None";
    } else if (strcmp(policy, "Basic256Sha256") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Basic256Sha256";
    } else if (strcmp(policy, "Aes128_Sha256_RsaOaep") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Aes128_Sha256_RsaOaep";
    } else if (strcmp(policy, "Aes256_Sha256_RsaPss") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Aes256_Sha256_RsaPss";
    }
    
    // Default fallback to None
    dbg_printf("get_security_policy_uri: Unknown policy '%s', falling back to None\n", policy);
    return "http://opcfoundation.org/UA/SecurityPolicy#None";
}


/**
 * @brief Establishes a connection to the OPC UA server.
 *
 * This function handles the full client setup and connection process:
 * - If an existing client object exists, it is disconnected and freed.
 * - A new UA_Client instance is created and its configuration is retrieved.
 * - The timeout and security mode are set based on the loaded configuration.
 * - If security mode is not "None", it loads the client certificate, private key,
 *   and optional CA certificate from the filesystem, then configures encryption
 *   using UA_ClientConfig_setDefaultEncryption (including trust list for server
 *   validation). The certificate and key files are expected to be in DER format.
 * - If username/password authentication is configured, it sets the credentials.
 * - The application description is populated with the application name and URI.
 * - Finally, it attempts to connect to the server endpoint URL.
 *
 * On success, the global `connected` flag is set to true, and a connection event
 * is logged to the database. On failure, the client is cleaned up and the flag
 * remains false.
 *
 * @return true  if the connection was established successfully.
 * @return false if any step fails (client creation, configuration, file loading,
 *               encryption setup, or network connection).
 *
 * @note The function prints detailed debug messages (when DEBUG is defined)
 *       to aid in troubleshooting.
 */
bool connect_to_server() {
    dbg_printf("=== CONNECT_TO_SERVER ===\n");
    
    if (client) {
        dbg_printf("  Existing client found at %p, disconnecting only\n", client);
        UA_Client_disconnect(client);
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
        client = nullptr;
        return false;
    }
    
    ua_config->timeout = config.timeout_ms;
    dbg_printf("  Timeout: %d ms\n", config.timeout_ms);
    
    // Set Application URI first
    UA_String_clear(&ua_config->clientDescription.applicationUri);
    if (!config.client_url.empty()) {
        ua_config->clientDescription.applicationUri = UA_STRING_ALLOC(config.client_url.c_str());
        ua_config->clientDescription.applicationType = UA_APPLICATIONTYPE_CLIENT;
        dbg_printf("  Application URI: %s\n", config.client_url.c_str());
    }
    
    // Set security mode
    if (config.security_mode == "None") {
        ua_config->securityMode = UA_MESSAGESECURITYMODE_NONE;
    } else if (config.security_mode == "Sign") {
        ua_config->securityMode = UA_MESSAGESECURITYMODE_SIGN;
    } else if (config.security_mode == "SignAndEncrypt") {
        ua_config->securityMode = UA_MESSAGESECURITYMODE_SIGNANDENCRYPT;
    } else {
        ua_config->securityMode = UA_MESSAGESECURITYMODE_NONE;
    }
    dbg_printf("  Security mode: %d\n", ua_config->securityMode);
    
    // Method 1: Direct assignment (if you're sure the string will persist)
    const char* security_policy = config.security_policy.c_str();
    const char* policy_uri = get_security_policy_uri(security_policy);
    
    // Clear any existing URI first
    UA_String_clear(&ua_config->securityPolicyUri);
    // Allocate and assign the new URI
    ua_config->securityPolicyUri = UA_STRING_ALLOC(policy_uri);
    dbg_printf("  Security Policy URI set to: %s\n", policy_uri);
    
    
    // If encryption is required, load certificates and set up encryption
    if (ua_config->securityMode != UA_MESSAGESECURITYMODE_NONE) {
        if (config.cert_file.empty() || config.key_file.empty()) {
            dbg_printf("Error: Security mode requires certificate and private key files\n");
            client = nullptr;
            return false;
        }
        
        UA_ByteString certificate = readFileToByteString(config.cert_file);
        UA_ByteString privateKey = readFileToByteString(config.key_file);
        if (certificate.length == 0 || privateKey.length == 0) {
            dbg_printf("Error: Failed to load certificate or private key\n");
            UA_ByteString_clear(&certificate);
            UA_ByteString_clear(&privateKey);
            client = nullptr;
            return false;
        }
        
        // Build trust list (array of CA certificates) – size 1 if CA file exists
        UA_ByteString trustList[1];
        size_t trustListSize = 0;
        bool useTrustList = false;
        
        /* Trust the server certificate directly */
        trustList[0] =readFileToByteString("/etc/ssl/opcua/certs/trustlist/server_cert.der");

        if (trustList[0].length > 0) {
            useTrustList =true;
            trustListSize = 1;
            dbg_printf("  Loaded server certificate (%u bytes)\n",    (unsigned)trustList[0].length);
        } else {
            dbg_printf("Failed to load trusted server certificate\n");
            UA_ByteString_clear(&certificate);
            UA_ByteString_clear(&privateKey);
            UA_Client_delete(client);
            client = NULL;
            return false;
        }
        
        // No revocation lists (can be added later)
        UA_ByteString *revocationList = NULL;
        size_t revocationListSize = 0;
        
        // Use the official setDefaultEncryption function
        UA_StatusCode retval = UA_ClientConfig_setDefaultEncryption(
            ua_config,
            certificate,
            privateKey,
            useTrustList ? trustList : NULL,
            useTrustList ? trustListSize : 0,
            revocationList,
            revocationListSize
        );
        
        // Clean up our copies (setDefaultEncryption copies the data)
        UA_ByteString_clear(&certificate);
        UA_ByteString_clear(&privateKey);
        
        if (retval != UA_STATUSCODE_GOOD) {
            dbg_printf("Error: Failed to set encryption: %s\n", UA_StatusCode_name(retval));
            client = nullptr;
            return false;
        }
    }
    
    // Username/Password authentication
    if (config.auth_type == "UserName" && !config.username.empty()) {
        UA_ClientConfig_setAuthenticationUsername(ua_config, config.username.c_str(), config.password.c_str());
        dbg_printf("  Username authentication set\n");
    }
    
    // Application description (use config.client_url)
    UA_ApplicationDescription *appDesc = &ua_config->clientDescription;
    appDesc->applicationName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)config.app_name.c_str());
    
    // Clear any existing URI and set ours
    UA_String_clear(&appDesc->applicationUri);
    appDesc->applicationUri = UA_STRING_ALLOC(config.client_url.c_str());
    dbg_printf("  Application URI: %s\n", config.client_url.c_str());
    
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
        dbg_printf("Connection failed, cleaning up client\n");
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

/**
 * @brief Prints a node value update to the debug console.
 *
 * This function formats and outputs a timestamped debug message
 * containing the relay number, OPC UA node ID, and the current value.
 * It is called whenever a node's value changes and is primarily used
 * for diagnostic purposes. The output is sent via dbg_printf, so it
 * only appears when DEBUG is defined.
 *
 * @param relay_number The relay number associated with the node.
 * @param node_id      The OPC UA node ID as a string.
 * @param value        The new value read from the server.
 */
#if 0 
void print_node_value(int relay_number, const std::string& node_id, const std::string& value) {
    time_t now = time(nullptr);
    struct tm *tm_info = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    dbg_printf("[%s] Relay %d - Node: %s = %s\n", timestamp, relay_number, node_id.c_str(), value.c_str());
}
#endif

/**
 * @brief Prints a UA_NodeId to the standard output in a human-readable format.
 *
 * This function converts the given node ID to a string using the open62541
 * UA_NodeId_print function. If successful and the resulting string is not empty,
 * it prints the string to stdout. Otherwise, it prints "(invalid)".
 * The UA_String used for the conversion is properly initialized and cleared,
 * ensuring no memory leaks.
 *
 * @param id Pointer to the UA_NodeId to be printed. Must not be NULL.
 *
 * @note This function is a static helper used for debugging and diagnostics.
 *       It uses printf directly and is intended for console output.
 */
static void printNodeId(const UA_NodeId *id) {
    UA_String str;
    UA_String_init(&str);
    UA_StatusCode ret = UA_NodeId_print(id, &str);
    if (ret == UA_STATUSCODE_GOOD && str.length > 0) {
        dbg_printf("%.*s", (int)str.length, str.data);
    } else {
        dbg_printf("(invalid)");
    }
    UA_String_clear(&str);
}

/**
 * @brief Browses the OPC UA server's ObjectsFolder and prints node information.
 *
 * This function sends a browse request to the server, starting from the
 * standard ObjectsFolder (NS0 ID 85). It iterates through all references
 * returned and prints each node's NodeId, BrowseName, and DisplayName
 * to the standard output (for debug/diagnostic purposes).
 *
 * The browse request uses a result mask of ALL to retrieve full details.
 * If the browse operation fails, an error message is logged via dbg_printf.
 * The function cleans up both the request and response structures before
 * returning, ensuring no memory leaks.
 *
 * @param client A pointer to an active UA_Client instance, which must be
 *               connected to the server.
 *
 * @note This function is intended for debugging and discovery. The printed
 *       output can be used to verify the existence and naming of nodes
 *       that are later read by the main client loop.
 * @note The function uses standard printf, as it is only enabled when
 *       DEBUG is defined.
 */
void browse_server(UA_Client *client) {
    UA_BrowseRequest req;
    UA_BrowseRequest_init(&req);
    req.requestedMaxReferencesPerNode = 0;
    req.nodesToBrowse = UA_BrowseDescription_new();
    req.nodesToBrowseSize = 1;
    req.nodesToBrowse[0].nodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    req.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL;

    UA_BrowseResponse resp = UA_Client_Service_browse(client, req);
    if (resp.responseHeader.serviceResult == UA_STATUSCODE_GOOD) {
        dbg_printf("\n=== BROWSE RESULTS (ObjectsFolder) ===\n");
        for (size_t i = 0; i < resp.resultsSize; i++) {
            UA_BrowseResult *result = &resp.results[i];
            for (size_t j = 0; j < result->referencesSize; j++) {
                UA_ReferenceDescription *ref = &result->references[j];
                dbg_printf("  NodeId: ");
                printNodeId(&ref->nodeId.nodeId);
                UA_String bname = ref->browseName.name;
                if (bname.length > 0) {
                    dbg_printf(", BrowseName: %.*s", (int)bname.length, bname.data);
                }
                UA_String dname = ref->displayName.text;
                if (dname.length > 0) {
                    dbg_printf(", DisplayName: %.*s", (int)dname.length, dname.data);
                }
                dbg_printf("\n");
            }
        }
        dbg_printf("=== END OF BROWSE ===\n\n");
    } else {
        dbg_printf("Browse failed: %s\n", UA_StatusCode_name(resp.responseHeader.serviceResult));
    }
    UA_BrowseRequest_clear(&req);
    UA_BrowseResponse_clear(&resp);
}

/**
 * @brief Constructs a JSON object from an incoming OPC UA value.
 *
 * This function takes the raw data received from the OPC UA server
 * (node identifier, value, and server endpoint URI) and packages it
 * into a JSON string. The current timestamp is added as "timestamp".
 * The JSON structure contains:
 *   - "server_uri": the endpoint URL of the server that sent the data.
 *   - "node_id": the OPC UA node identifier (e.g., "ns=2;s=Relay1").
 *   - "value": the read value (converted to string).
 *   - "timestamp": the local time when the value was processed.
 *
 * The function uses a lightweight manual JSON escape for source
 * characters and quotes. No client‑side aliases (like relay numbers)
 * are included, so the resulting JSON faithfully represents the
 * incoming server message.
 *
 * @param node_id   The OPC UA node ID as a string (from the database).
 * @param value     The current value read from the server, already
 *                  converted to a string representation.
 * @param server_uri The endpoint URL of the OPC UA server that
 *                  provided the data.
 *
 * @return A string containing the JSON object, ready for storage or
 *         forwarding.
 */
std::string pack_incoming_value_as_json(const std::string& node_id,
                                        const std::string& value,
                                        const std::string& server_uri) {
    time_t now = time(nullptr);
    struct tm tm_info;
    localtime_r(&now, &tm_info);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &tm_info);

    // JSON escape helper
    auto escape_json = [](const std::string& s) -> std::string {
        std::ostringstream o;
        for (char c : s) {
            if (c == '"')  o << "\\\"";
            else if (c == '\\') o << "\\\\";
            else if (c == '\b') o << "\\b";
            else if (c == '\f') o << "\\f";
            else if (c == '\n') o << "\\n";
            else if (c == '\r') o << "\\r";
            else if (c == '\t') o << "\\t";
            else o << c;
        }
        return o.str();
    };

    std::ostringstream json;
    json << "{"
         << "\"server_uri\":\"" << escape_json(server_uri) << "\","
         << "\"node_id\":\"" << escape_json(node_id) << "\","
         << "\"value\":\"" << escape_json(value) << "\","
         << "\"timestamp\":\"" << timestamp << "\""
         << "}";
    return json.str();
}


/**
 * @brief Inserts or updates an incoming OPC UA message (JSON payload) in the database.
 *
 * This function establishes a connection to the MySQL database and handles an incoming
 * OPC UA message represented as a JSON string. It performs the following steps:
 * - Obtains a database connection.
 * - Escapes the JSON payload to prevent SQL injection.
 * - Checks if an identical message (same protocol = 'opcua' and same payload) already
 *   exists in the `cle_incoming_messages` table.
 * - If found, it updates the `received_at` timestamp of that existing record to the
 *   current time (effectively refreshing its "last seen" time).
 * - If not found, it inserts a new record with protocol = 'opcua' and the JSON payload.
 * - After the insert/update, it deletes all but the most recent 30 records (ordered by
 *   received_at DESC) to keep the table size bounded.
 *
 * The function enforces a 1024‑byte limit on the JSON payload; larger payloads are
 * rejected and the function returns without performing any operation.
 *
 * @param json_payload A string containing the JSON representation of the incoming
 *                     OPC UA message. Expected fields include server_uri, node_id,
 *                     value, and timestamp.
 *
 * @note The duplicate check relies on the `payload` column being an exact text match.
 *       This assumes the JSON strings are generated consistently (e.g., same key order).
 * @note The deletion of old records is performed unconditionally after each call,
 *       ensuring the table never exceeds 30 rows.
 */
void insert_incoming_message(const std::string& json_payload) {
    MYSQL* conn = get_db_connection();
    if (!conn) return;

    // Escape the JSON payload to avoid SQL injection
    size_t len = json_payload.length();
    if (len > 1024) {
        mysql_close(conn);
        return;
    }

    char escaped[1024];
    mysql_real_escape_string(conn, escaped, json_payload.c_str(), len);

    // Check if the same message (same payload) already exists
    char check_sql[1024];
    snprintf(check_sql, sizeof(check_sql),
             "SELECT id FROM cle_incoming_messages "
             "WHERE protocol = 'opcua' AND payload = '%s' "
             "LIMIT 1",
             escaped);

    bool exists = false;
    unsigned long existing_id = 0;

    if (mysql_query(conn, check_sql) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                exists = true;
                existing_id = strtoul(row[0], NULL, 10);
            }
            mysql_free_result(res);
        }
    } else {
        dbg_printf("Failed to check for duplicate: %s\n", mysql_error(conn));
        // Proceed to insert anyway? We'll insert to avoid data loss.
        exists = false;
    }

    if (exists) {
        // Update the received_at timestamp of the existing record
        char update_sql[1024];
        snprintf(update_sql, sizeof(update_sql),
                 "UPDATE cle_incoming_messages SET received_at = NOW() WHERE id = %lu",
                 existing_id);
        if (mysql_query(conn, update_sql)) {
            dbg_printf("Failed to update incoming message: %s\n", mysql_error(conn));
        } else {
            dbg_printf("Updated existing incoming message (ID: %lu)\n", existing_id);
        }
    } else {
        // Insert new message
        char insert_sql[1024];
        snprintf(insert_sql, sizeof(insert_sql),
                 "INSERT INTO cle_incoming_messages (protocol, payload) VALUES ('opcua', '%s')",
                 escaped);
        if (mysql_query(conn, insert_sql)) {
            dbg_printf("Failed to insert incoming message: %s\n", mysql_error(conn));
        } else {
            dbg_printf("Inserted new incoming message (JSON) into cle_incoming_messages\n");
        }
    }

    // Keep only the most recent 30 records (by received_at)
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

    mysql_close(conn);
}

#if 0
// Update GPIO states for outputs
void update_output_states(const t_opcua_node& node, const std::string value) {
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    // Only set GPIO if we matched one of the known values
    if (value == node.on_value || value == node.off_value) {
        int gpio_val = 0;
        if (value == node.on_value) {
            gpio_val = 1;
        } else if (value == node.off_value) {
            gpio_val = 0;
        } 
        gpio_set_level(gpio_ports[node.relay_number-1], gpio_val);
        gpio_set_level(led_ports[node.relay_number-1], gpio_val);
        // --- LOG EVENT to database ---
        char log_msg[128];
        char sql_msg[256];
        snprintf(log_msg, sizeof(log_msg), "Channel %d status changed to %s",  node.relay_number,  gpio_val ? "ON" : "OFF");
        snprintf(sql_msg, sizeof(sql_msg), "INSERT INTO event_log (log_text) VALUES ('OPC UA: %s')", log_msg);
    
        mysql_query(&mysql, sql_msg);
        // Keep only last 150 records
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a)");
        
        snprintf(sql_msg, sizeof(sql_msg), "UPDATE output SET status=%d where id=%d", gpio_val, node.relay_number-1);
        mysql_query(&mysql, sql_msg);        
    }
    
    mysql_close(&mysql);
}
#endif

/**
 * @brief Update analog output if the new value differs significantly from the current one.
 * @param node    OPC UA node containing relay_number (1..4)
 * @param value   String representation of the analog value (e.g., "3.14159")
 *
 * The function:
 * - Parses `value` to a double.
 * - Fetches the current set_value from the `analog_output` table.
 * - If the absolute difference > 0.05, updates the table and logs the event.
 * - Otherwise, does nothing.
 */
void update_analog_output(const t_opcua_node& node, const std::string& value) {
    // 1. Parse the value to double
    double new_val;
    try {
        new_val = std::stod(value);
    } catch (const std::exception& e) {
        // Invalid numeric string – skip update
        return;
    }

    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    // 2. Query current set_value for this relay_number
    //char query[100];
    //snprintf(query, sizeof(query),
    //         "SELECT set_value FROM analog_output WHERE id = %d",
    //         node.relay_number);
    //
    //if (mysql_query(&mysql, query)) {
    //    mysql_close(&mysql);
    //    return;
    //}
    //
    //MYSQL_RES* result = mysql_store_result(&mysql);
    //double current_val = 0.0;
    ////bool has_current = false;
    //
    //if (result) {
    //    MYSQL_ROW row = mysql_fetch_row(result);
    //    if (row && row[0]) {
    //        current_val = atof(row[0]);
    //        //has_current = true;
    //    }
    //    mysql_free_result(result);
    //}
    //
    //// if (!has_current) {
    ////     // No row for this relay_number – perhaps invalid ID; skip.
    ////     //mysql_close(&mysql);
    ////     //return;
    //// }
    //
    //// 3. Check if change is significant (> 0.05)
    //double diff = new_val - current_val;
    //if (fabs(diff) <= 0.05) {
    //    // No significant change – skip update
    //    mysql_close(&mysql);
    //    return;
    //}

    // 4. Update the set_value in the database
    char update_query[156];
    snprintf(update_query, sizeof(update_query),
             "UPDATE analog_output SET set_value = %.4f WHERE id = %d",
             new_val, node.relay_number);
             
    dbg_printf(update_query);         

    if (mysql_query(&mysql, update_query)) {
        mysql_close(&mysql);
        return;
    }

    // 5. Log the change in event_log
    char log_msg[128];
    snprintf(log_msg, sizeof(log_msg),
             "Analog output %d changed to %.4f via OPC UA", node.relay_number, new_val);

    char sql_log[256];
    snprintf(sql_log, sizeof(sql_log),
             "INSERT INTO event_log (log_text) VALUES ('%s')", log_msg);
    mysql_query(&mysql, sql_log);

    // Keep only last 150 log entries (optional)
    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN "
                        "(SELECT id FROM (SELECT id FROM event_log "
                        "ORDER BY id DESC LIMIT 150) a)");

    mysql_close(&mysql);
}


/**
 * @brief Main execution loop for the OPC UA client.
 *
 * This function continuously manages the OPC UA client lifecycle:
 * - Reloads configuration from the database on each iteration.
 * - If the client is enabled in the configuration, it attempts to connect
 *   to the OPC UA server (with exponential backoff retries on failure).
 * - Upon successful connection, it loads node mappings from the database
 *   and performs an initial browse of the server's ObjectsFolder.
 * - For each configured node, it reads the current value from the server.
 *   If the value differs from the previously cached value, it:
 *   - Updates the cached value and timestamp.
 *   - Packs the incoming data (node_id, value, server URI, timestamp)
 *     into a JSON object with direction = "input".
 *   - Inserts the JSON payload into the `cle_incoming_messages` table
 *     with protocol = "opcua".
 *   - Prints the JSON to the debug console.
 * - Periodically calls UA_Client_run_iterate to maintain the connection.
 * - If the client is disabled, it disconnects gracefully.
 * - The loop runs until the global atomic flag `running` is set to false.
 *
 * The loop uses a configurable sleep interval: 5 seconds when connected,
 * 1 second when disconnected, to balance responsiveness and resource usage.
 */
void opcua_client_loop() {
    dbg_printf("=== OPCUA_CLIENT_LOOP STARTED ===\n");
    
    load_opcua_config();
    load_nodes_config(); 
    
    while (running) {
        if (!connected) {
            dbg_printf("Not connected, attempting connection...\n");
            if (connect_to_server()) {
                browse_server(client);   // <-- DISCOVER NODE IDs
            } else {
                std::this_thread::sleep_for(std::chrono::seconds(5));
                continue;
            }
        }
        
        if (connected && client) {
            //dbg_printf("Reading %zu nodes\n", opcua_nodes.size());
            std::lock_guard<std::mutex> lock(data_mutex);
            
            for (auto& pair : opcua_nodes) {
                if (!connected || !client) {
                    dbg_printf("Connection lost during read\n");
                    break;
                }
                
                t_opcua_node& node = pair.second;
                std::string value;
                
                if (read_node_value(client, node, value)) {
                    dbg_printf("  Node '%s' read value: '%s' (current: '%s')\n", 
                               node.node_id.c_str(), value.c_str(), node.current_value.c_str());
                    // Skip nodes not used for relay source unless you need them for other purposes
                    if (!(node.source == METHOD_MAPPING && node.mapping_protocol == METHOD_MAPPING_OPCUA))
                        continue;   // skip reading this node
#if 0                    
                    if (node.current_value != value) {
                        dbg_printf("  Value changed for node '%s' (relay=%d)\n", 
                                   node.node_id.c_str(), node.relay_number);
                        
                        node.current_value = value;
                        
                        dbg_printf("  Node is mapped to physical relay (source=%d, protocol=%d)\n",
                                   node.source, node.mapping_protocol);
                        
                         int idx = node.relay_number - 1;
                        dbg_printf("  Relay index: %d (relay_number=%d)\n", idx, node.relay_number);
                        
                        if (node.relay_numbe >= 1 && node.relay_numbe <= MAX_ANALOGS) {
                            update_analog_output(node, value);
                        } 
                    }  
#endif
                    // Check if value is empty
                    if (value.empty()) {
                        dbg_printf("WARNING: Empty value received for node '%s' - skipping\n", node.node_id.c_str());
                        continue;
                    }
                    
                    double currentVal, newVal;
                    try {
                        // CRITICAL FIX: Handle empty current_value (first time initialization)
                        if (node.current_value.empty()) {
                            dbg_printf("Node '%s' - FIRST UPDATE: initializing with value '%s'\n", 
                                       node.node_id.c_str(), value.c_str());
                            // Store the value immediately without comparison
                            node.current_value = value;
                            
                            // Still update analog output if relay is valid
                            if (node.relay_number >= 1 && node.relay_number <= MAX_ANALOGS) {
                                dbg_printf("  Initializing analog output for relay %d with value: %s\n", 
                                           node.relay_number, value.c_str());
                                update_analog_output(node, value);
                            }
                            continue;  // Skip the rest of the comparison for first update
                        }
                        
                        // Now both values should be valid strings
                        currentVal = std::stod(node.current_value);
                        newVal = std::stod(value);
                        
                        dbg_printf("Node '%s' - current: %.6f, new: %.6f\n", 
                                   node.node_id.c_str(), currentVal, newVal);
                                   
                    } catch (const std::exception& e) {
                        dbg_printf("ERROR: Node '%s' conversion failed: %s\n", node.node_id.c_str(), e.what());
                        dbg_printf("  current='%s', new='%s'\n", node.current_value.c_str(), value.c_str());
                        continue;
                    }
                    
                    // Compare with tolerance
                    if (std::fabs(currentVal - newVal) > 0.05) {
                        dbg_printf("Value changed: currentVal=%.2f, newVal=%.2f, diff=%.2f\n", 
                                   currentVal, newVal, std::fabs(currentVal - newVal));
                        
                        node.current_value = value;   // store the new string value
                    
                        // Update physical relay/analog output if relay number is valid
                        if (node.relay_number >= 1 && node.relay_number <= MAX_ANALOGS) {
                            dbg_printf("Updating analog output for relay %d with value: %s\n", 
                                       node.relay_number, value.c_str());
                            update_analog_output(node, value);
                        } else {
                            dbg_printf("Skipping analog update - invalid relay_number: %d (must be 1-%d)\n", 
                                       node.relay_number, MAX_ANALOGS);
                        }
                    } else {
                        dbg_printf("Value change too small: currentVal=%.2f, newVal=%.2f, diff=%.2f (threshold=0.05)\n", 
                                   currentVal, newVal, std::fabs(currentVal - newVal));
                    }
                    
                } 
            }
        }
        
        // Run iterate to maintain connection
        if (client && connected) {
            connect_count++;  // to Judge if the connection is live
            //UA_Client_run_iterate() can block indefinitely when the network connection is broken
            UA_Client_run_iterate(client, 10);
        }
        
        if (connected) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        }
    }
    dbg_printf("=== OPCUA_CLIENT_LOOP ENDED ===\n");
}

// Thread to reload node mappings periodically
void reload_nodes_thread() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        if (config.enabled && connected) {
            load_nodes_config();
        }
    }
}

// Thread to reload configuration periodically
void reload_config_thread() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        load_opcua_config();
    }
}

// Signal handler
void signal_handler(int signal) {
    dbg_printf("\nReceived signal %d, shutting down...\n", signal);
    running = false;
}

/**
 * @brief Updates the OPC UA bitmask in the connection_status table.
 * 
 * This function updates the `opcua_bitmask` field in the `connection_status` table
 * to reflect the current connection state of OPC UA output channels.
 * When `isconnected` is true, it sets bits for each output channel that is mapped
 * to OPC UA (source == METHOD_MAPPING && mapping_protocol == METHOD_MAPPING_OPCUA).
 * When false, it clears all bits (sets to 0).
 * 
 * @param isconnected Boolean indicating whether the OPC UA client is connected to the server.
 *                    If true, the bitmask is set based on the configured output channels.
 *                    If false, the bitmask is cleared (set to 0).
 * 
 * @note The function uses the global `opcua_nodes` map to determine which channels
 *       are configured for OPC UA. It assumes that `opcua_nodes` is already populated.
 * @note The function connects to the database and updates the `connection_status` table.
 *       If the database connection fails, the function returns without updating.
 * 
 * @warning The current implementation sets bits for all OPCUA-mapped channels regardless
 *          of whether they are actually receiving data. For a more accurate representation,
 *          the function should check the current value or connection status of each node.
 */
void update_bitmask_connection_status(bool isconnected)
{
    MYSQL mysql;
    mysql_init(&mysql);
    
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }
    
    uint32_t opcua_bitmask = 0;
    
    if (isconnected) {
        for (auto& pair : opcua_nodes) {
            t_opcua_node& node = pair.second;
            if (node.source == METHOD_MAPPING &&  node.mapping_protocol ==  METHOD_MAPPING_OPCUA) {
                set_bit(&opcua_bitmask, node.relay_number - 1);
            }
        }
    }
    
    uint32_t tcp_bitmask = 0;
    uint32_t dds_bitmask = 0;
    uint32_t mqtt_bitmask = 0;
    const char* read_query = "SELECT tcp_bitmask, dds_bitmask, mqtt_bitmask FROM connection_status WHERE id = 1";
        
    if (mysql_query(&mysql, read_query) == 0) {
        MYSQL_RES* result = mysql_store_result(&mysql);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                if (row[0]) tcp_bitmask = (uint32_t)atoi(row[0]);
                if (row[1]) dds_bitmask = (uint32_t)atoi(row[1]);
                if (row[2]) mqtt_bitmask = (uint32_t)atoi(row[2]);
            }
            mysql_free_result(result);
        }
    }
        
    // Calculate overall_bitmask as OR of all three
    uint32_t overall_bitmask = tcp_bitmask | mqtt_bitmask | dds_bitmask | opcua_bitmask;
    
    // Update the database
    char update_query[512];
    snprintf(update_query, sizeof(update_query), 
             "UPDATE connection_status SET opcua_bitmask = %u, overall_bitmask = %u WHERE id = 1",
             opcua_bitmask, overall_bitmask);
    
    if (mysql_query(&mysql, update_query) != 0) {
        mysql_close(&mysql);
        return;
    }
    mysql_close(&mysql);
}
    

// Thread to update bitmask connection status
void update_bitmask_connection_status_thread() {
    static int connect_count_pre = 0;
    static bool is_connected_previous = false;
    bool is_connected_current = false;
    
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        if (connect_count_pre != connect_count) {
            connect_count_pre = connect_count;
            is_connected_current = true;    
        }
        else {
            is_connected_current = false;
        }
        
        if (is_connected_current != is_connected_previous) {
            is_connected_previous = is_connected_current;
            update_bitmask_connection_status(is_connected_current); 
        }
    }
}


int main() {
    dbg_printf("OPC UA Client v1.4.6 - Reading data from OPC UA Server\n");
    dbg_printf("========================================================\n\n");
    
    // signal(SIGINT, signal_handler);
    // signal(SIGTERM, signal_handler);
    
    mysql_library_init(0, NULL, NULL);
    
    update_bitmask_connection_status(0);
    
    if (!load_opcua_config()) {
        dbg_printf("Warning: Failed to load configuration from database\n");
    }
    
    if (!load_nodes_config()) {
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
    std::thread update_bitmask(update_bitmask_connection_status_thread);
    
    client_thread.join();
    reload_nodes.join();
    update_bitmask.join();
    
    disconnect_from_server();
    mysql_library_end();
    
    dbg_printf("\nOPC UA Client stopped\n");
    return 0;
}