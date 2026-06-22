/**
 * =============================================================================
 * OPC UA Server Implementation - Gateway INPUT Device
 * =============================================================================
 * 
 * This module implements an OPC UA server that publishes 8 digital input 
 * channels with configurable data types. The server reads GPIO states from
 * the hardware and makes them available to OPC UA clients.
 * 
 * Key Features:
 *   - 8 configurable digital input channels
 *   - Multiple data type support (Boolean, Byte, UInt16, UInt32, UInt64, String)
 *   - Security policy support (None, Basic128Rsa15, Basic256, Basic256Sha256)
 *   - Security mode support (None, Sign, SignAndEncrypt)
 *   - Authentication (Anonymous, Username/Password)
 *   - Configurable scan interval and session timeout
 *   - Certificate-based security
 * 
 * =============================================================================
 */

#include <open62541/server.h>
#include <open62541/server_config_default.h>
#include <open62541/plugin/accesscontrol_default.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>  // for access() function
#include <mysql/mysql.h>

// GPIO Definitions
#define INPUT_1S     "PE0" 
#define INPUT_2S     "PD15"
#define INPUT_3S     "PI2" 
#define INPUT_4S     "PC13" 
#define INPUT_5S     "PE10"
#define INPUT_6S     "PD14"
#define INPUT_7S     "PG7" 
#define INPUT_8S     "PE11" 

/* ============================================================
 *  Debug Macros
 * ============================================================ */
#define DEBUG  // Uncomment to enable debug output
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

const char *gpio_ports[] = {INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, 
                            INPUT_5S, INPUT_6S, INPUT_7S, INPUT_8S};

/**
 * =============================================================================
 * Data Structures
 * =============================================================================
 */

/**
 * Server Configuration Structure
 * 
 * Holds all configuration parameters loaded from the database.
 * These values are configured through the Web UI.
 */
typedef struct {
    int enabled;                    /**< Server enabled/disabled flag (1=enable, 0=disable) */
    char server_endpoint[256];      /**< Endpoint URL (e.g., "opc.tcp://0.0.0.0:4840") */
    char server_name[256];          /**< Server display name shown to clients */
    char server_url[256];           /**< Application URI (e.g., "urn:opcua:server") */
    char security_policy[50];       /**< Security policy: "None", "Basic128Rsa15", "Basic256", "Basic256Sha256" */
    char security_mode[50];         /**< Security mode: "None", "Sign", "SignAndEncrypt" */
    char auth_type[50];             /**< Authentication type: "Anonymous" or "UserName" */
    char username[100];             /**< Username for authentication */
    char password[100];             /**< Password for authentication */
    int timeout_ms;                 /**< Session timeout in milliseconds */
    int scan_interval_ms;           /**< Scan interval for reading GPIO in milliseconds */
    char cert_file[256];     /**< Path to DER certificate file */
    char key_file[256];     /**< Path to DER private key file */
    int cert_available;             /**< Certificate availability flag (1=available, 0=missing) */
} server_config_t;

/**
 * Channel Configuration Structure
 * 
 * Holds configuration for each of the 8 digital input channels.
 * Each channel can have its own name, node ID, and data type.
 */
typedef struct {
    int channel_number;             /**< Channel number (1-8) */
    char channel_name[50];          /**< Human-readable channel name */
    char node_id[256];              /**< OPC UA Node ID (e.g., "ns=2;s=Channel1") */
    char data_type[20];             /**< Data type: "Boolean", "Byte", "UInt16", "UInt32", "UInt64", "String" */
    int current_state;              /**< Current state of the channel (0 or 1) */
    int default_state;              /**< Default state on startup (0 or 1) */
    int invert;                     /**< Invert flag: 1=invert signal, 0=normal */
    char description[256];          /**< Channel description */
} channel_config_t;

// Global variables
static server_config_t g_server_config;     /**< Global server configuration */
static channel_config_t g_channels[8];      /**< Global channel configurations */
static UA_Boolean g_running = true;         /**< Server running flag */
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;  /**< Mutex for thread safety */

// Function prototypes
MYSQL* db_connect(void);
int load_server_config(server_config_t *config);
int load_channel_configs(channel_config_t *channels);
int update_channel_state(int channel_number, int new_state);
int gpio_get_level(const char *port, char *level);
unsigned char get_io_status(void);
void* io_monitor_thread(void *arg);
static UA_StatusCode readChannel(UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
                                  const UA_NodeId *nodeId, void *nodeContext,
                                  UA_Boolean includeSourceTimeStamp, const UA_NumericRange *range,
                                  UA_DataValue *dataValue);
static void add_channel_variables(UA_Server *server, channel_config_t *channels);
static void configure_security(UA_Server *server, server_config_t *config);
static void stop_handler(int sig);

// Helper functions for security
static const char* get_security_policy_uri(const char* policy);
static UA_MessageSecurityMode get_security_mode(const char* mode);

// Helper functions for data types
static const UA_DataType* get_data_type(const char* data_type_str);
static void set_variant_value(UA_Variant *variant, int state, const char* data_type_str);


//******************************************************************************
// GPIO Functions
//******************************************************************************

/**
 * gpio_get_level - Read the current level of a GPIO pin
 * 
 * This function reads the value of a GPIO pin from the sysfs interface.
 * The GPIO pins are accessed through the /sys/class/gpio/ filesystem.
 * 
 * @param port   The GPIO port identifier (e.g., "PE0", "PD15", etc.)
 * @param level  Output buffer to store the read level ('0' or '1')
 * 
 * @return On success, returns 1. On failure, returns -1.
 * 
 * Example:
 *     char level;
 *     if (gpio_get_level("PE0", &level) == 1) {
 *         printf("GPIO PE0 level: %c\n", level);
 *     }
 * 
 * Thread Safety: Not thread-safe. Should be called from a single thread
 * or protected by mutex if accessed from multiple threads.
 */
int gpio_get_level(const char *port, char *level) {
    int fd;
    char value_path[255] = {0};
    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }
    int ret = read(fd, level, 1);
    close(fd);
    if (ret < 1) {
        return -1;
    }
    return ret;
}

/**
 * get_io_status - Read all 8 GPIO input channels
 * 
 * This function reads the current state of all 8 GPIO input channels
 * and returns them as a bitmask. Each channel's invert setting is applied
 * to normalize the signal.
 * 
 * @return Unsigned char bitmask where each bit represents a channel state:
 *         Bit 0 = Channel 1, Bit 1 = Channel 2, ..., Bit 7 = Channel 8
 * 
 * Example:
 *     unsigned char status = get_io_status();
 *     // Check if Channel 3 is active
 *     if (status & (1 << 2)) {
 *         printf("Channel 3 is ON\n");
 *     }
 * 
 * Thread Safety: Reads from g_channels array which should be protected by mutex.
 */
unsigned char get_io_status(void) {
    int i, ret;
    unsigned char currentvalue = 0x00;
    char clevel = 0;
    
    for (i = 0; i < 8; i++) {
        clevel = '0';
        ret = gpio_get_level(gpio_ports[i], &clevel);
        if (ret < 0) {
            continue;
        }
        
        if (g_channels[i].invert == 0) {
            if (clevel == '0') currentvalue |= (1 << i);
            else currentvalue &= ~(1 << i);
        } else {
            if (clevel == '1') currentvalue |= (1 << i);
            else currentvalue &= ~(1 << i);
        }
    }
    
    return currentvalue;
}

//******************************************************************************
// Database Functions
//******************************************************************************

/**
 * db_connect - Establish connection to MySQL database
 * 
 * This function establishes a connection to the MySQL database using
 * predefined credentials. The connection is used to load server and
 * channel configurations.
 * 
 * @return Pointer to MYSQL connection object on success, NULL on failure.
 * 
 * Database Credentials:
 *     - Host: localhost
 *     - User: root
 *     - Password: rlh@admin
 *     - Database: smart_db
 *     - Port: 3306
 * 
 * Note: The caller must close the connection using mysql_close() when done.
 */
MYSQL* db_connect(void) {
    MYSQL *conn = mysql_init(NULL);
    if (!conn) {
        return NULL;
    }
    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(conn);
        return NULL;
    }
    return conn;
}

/**
 * load_server_config - Load server configuration from database
 * 
 * This function queries the database for the OPC UA server configuration
 * and populates the server_config_t structure. It also checks if certificate
 * files exist on disk.
 * 
 * @param config  Pointer to server_config_t structure to populate
 * 
 * @return 0 on success, -1 on failure.
 * 
 * Database Query:
 *     SELECT enabled, server_endpoint, server_name, server_url,
 *            security_policy, security_mode, auth_type, username,
 *            password, timeout_ms, scan_interval_ms
 *     FROM opcua_server_config WHERE id = 1
 * 
 * Certificate Check:
 *     Checks for existence of:
 *         /etc/ssl/opcua/certs/server_cert.der
 *         /etc/ssl/opcua/certs/server_key.der
 * 
 * Note: Uses access() with F_OK flag to check file existence.
 */
int load_server_config(server_config_t *config) {
    MYSQL *conn = db_connect();
    if (!conn) {
        return -1;
    }
    
    const char *query = "SELECT enabled, server_endpoint, server_name, server_url, "
                        "security_policy, security_mode, auth_type, username, "
                        "password, timeout_ms, scan_interval_ms "
                        "FROM opcua_server_config WHERE id = 1";
    
    if (mysql_query(conn, query)) {
        mysql_close(conn);
        return -1;
    }
    
    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) {
        mysql_close(conn);
        return -1;
    }
    
    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        config->enabled = (row[0] ? atoi(row[0]) : 0);
        snprintf(config->server_endpoint, sizeof(config->server_endpoint), "%s", row[1] ? row[1] : "opc.tcp://0.0.0.0:4840");
        snprintf(config->server_name, sizeof(config->server_name), "%s", row[2] ? row[2] : "OPC UA Server");
        snprintf(config->server_url, sizeof(config->server_url), "%s", row[3] ? row[3] : "urn:opcua:server");
        snprintf(config->security_policy, sizeof(config->security_policy), "%s", row[4] ? row[4] : "None");
        snprintf(config->security_mode, sizeof(config->security_mode), "%s", row[5] ? row[5] : "None");
        snprintf(config->auth_type, sizeof(config->auth_type), "%s", row[6] ? row[6] : "Anonymous");
        snprintf(config->username, sizeof(config->username), "%s", row[7] ? row[7] : "");
        snprintf(config->password, sizeof(config->password), "%s", row[8] ? row[8] : "");
        config->timeout_ms = (row[9] ? atoi(row[9]) : 10000);
        config->scan_interval_ms = (row[10] ? atoi(row[10]) : 1000);
        
        // Set certificate paths
        snprintf(config->cert_file, sizeof(config->cert_file), 
                 "/etc/ssl/opcua/certs/server_cert.der");
        snprintf(config->key_file, sizeof(config->key_file), 
                 "/etc/ssl/opcua/certs/server_key.der");
        
        // Check if certificate files actually exist on disk
        config->cert_available = (access(config->cert_file, F_OK) == 0 && 
                                  access(config->key_file, F_OK) == 0) ? 1 : 0;
        
    } 
    
    mysql_free_result(result);
    mysql_close(conn);
    return 0;
}

/**
 * load_channel_configs - Load channel configurations from database
 * 
 * This function loads the configuration for all 8 channels from the database.
 * It initializes default values and then overrides them with database values.
 * 
 * @param channels  Pointer to array of 8 channel_config_t structures
 * 
 * @return 0 on success, -1 on failure.
 * 
 * Database Query:
 *     SELECT c.channel_number, c.channel_name, c.node_id, c.data_type,
 *            c.current_state, c.default_state, c.description,
 *            COALESCE(i.invert, 0) as invert
 *     FROM opcua_server_channels c
 *     LEFT JOIN input i ON i.id = (c.channel_number - 1)
 *     ORDER BY c.channel_number
 * 
 * Default Values:
 *     - Channel Name: "Channel N"
 *     - Node ID: "ns=2;s=ChannelN"
 *     - Data Type: "Boolean"
 *     - Current State: 0
 *     - Default State: 0
 *     - Invert: 0
 *     - Description: "Digital Input Channel N"
 */
int load_channel_configs(channel_config_t *channels) {
    MYSQL *conn = db_connect();
    if (!conn) {
        return -1;
    }
    
    const char *query = "SELECT c.channel_number, c.channel_name, c.node_id, c.data_type, "
                        "c.current_state, c.default_state, c.description, "
                        "COALESCE(i.invert, 0) as invert "
                        "FROM opcua_server_channels c "
                        "LEFT JOIN input i ON i.id = (c.channel_number - 1) "
                        "ORDER BY c.channel_number";
    if (mysql_query(conn, query)) {
        mysql_close(conn);
        return -1;
    }
    
    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) {
        mysql_close(conn);
        return -1;
    }
    
    // Initialize defaults
    for (int i = 0; i < 8; i++) {
        channels[i].channel_number = i + 1;
        snprintf(channels[i].channel_name, sizeof(channels[i].channel_name), "Channel %d", i+1);
        snprintf(channels[i].node_id, sizeof(channels[i].node_id), "ns=2;s=Channel%d", i+1);
        snprintf(channels[i].data_type, sizeof(channels[i].data_type), "Boolean");
        channels[i].current_state = 0;
        channels[i].default_state = 0;
        channels[i].invert = 0;
        snprintf(channels[i].description, sizeof(channels[i].description), "Digital Input Channel %d", i+1);
    }
    
    // Override with DB values
    int num_rows = mysql_num_rows(result);
    
    for (int i = 0; i < num_rows && i < 8; i++) {
        MYSQL_ROW row = mysql_fetch_row(result);
        if (row) {
            int ch = (row[0] ? atoi(row[0]) : i+1) - 1;
            if (ch >= 0 && ch < 8) {
                if (row[1]) snprintf(channels[ch].channel_name, sizeof(channels[ch].channel_name), "%s", row[1]);
                if (row[2]) snprintf(channels[ch].node_id, sizeof(channels[ch].node_id), "%s", row[2]);
                if (row[3]) snprintf(channels[ch].data_type, sizeof(channels[ch].data_type), "%s", row[3]);
                channels[ch].current_state = (row[4] ? atoi(row[4]) : 0);
                channels[ch].default_state = (row[5] ? atoi(row[5]) : 0);
                if (row[6]) snprintf(channels[ch].description, sizeof(channels[ch].description), "%s", row[6]);
                channels[ch].invert = (row[7] ? atoi(row[7]) : 0);
                
                dbg_printf("load_channel_configs: Channel %d: name=%s, node=%s, type=%s, invert=%d\n",
                           ch+1, channels[ch].channel_name, channels[ch].node_id, 
                           channels[ch].data_type, channels[ch].invert);
            }
        }
    }
    
    mysql_free_result(result);
    mysql_close(conn);
    dbg_printf("load_channel_configs: Completed\n");
    return 0;
}

/**
 * update_channel_state - Update channel state in the database
 * 
 * This function updates the current state of a channel in the database.
 * It is called whenever the IO monitor thread detects a state change.
 * 
 * @param channel_number  Channel number (1-8)
 * @param new_state       New state value (0 or 1)
 * 
 * @return 0 on success, -1 on failure.
 * 
 * Database Query:
 *     UPDATE opcua_server_channels SET current_state = [new_state]
 *     WHERE channel_number = [channel_number]
 * 
 * Note: This function is called from the IO monitor thread and updates
 * the persistent storage of channel states.
 */
int update_channel_state(int channel_number, int new_state) {
    MYSQL *conn = db_connect();
    if (!conn) {
        return -1;
    }
    
    char query[512];
    snprintf(query, sizeof(query), "UPDATE opcua_server_channels SET current_state = %d WHERE channel_number = %d", new_state, channel_number);
    
    if (mysql_query(conn, query)) {
        mysql_close(conn);
        return -1;
    }
    
    mysql_close(conn);
    dbg_printf("update_channel_state: Completed successfully\n");
    return 0;
}

//******************************************************************************
// Data Type Helper Functions
//******************************************************************************

/**
 * get_data_type - Map data type string to open62541 type pointer
 * 
 * This function maps the data type string from the Web UI to the
 * corresponding open62541 UA_DataType pointer.
 * 
 * @param data_type_str  Data type string: "Boolean", "Byte", "UInt16", 
 *                       "UInt32", "UInt64", or "String"
 * 
 * @return Pointer to UA_DataType on success, pointer to UA_TYPES_BOOLEAN on error.
 * 
 * Supported Data Types:
 *     - Boolean  -> UA_TYPES_BOOLEAN  (True/False)
 *     - Byte     -> UA_TYPES_BYTE     (8-bit unsigned, 0-255)
 *     - UInt16   -> UA_TYPES_UINT16   (16-bit unsigned, 0-65535)
 *     - UInt32   -> UA_TYPES_UINT32   (32-bit unsigned, 0-4.29B)
 *     - UInt64   -> UA_TYPES_UINT64   (64-bit unsigned, 0-1.84E19)
 *     - String   -> UA_TYPES_STRING   (Text string)
 * 
 * Example:
 *     const UA_DataType* type = get_data_type("UInt16");
 *     // type points to &UA_TYPES[UA_TYPES_UINT16]
 */
static const UA_DataType* get_data_type(const char* data_type_str) {
    
    if (strcmp(data_type_str, "Boolean") == 0) {
        dbg_printf("get_data_type: -> UA_TYPES_BOOLEAN\n");
        return &UA_TYPES[UA_TYPES_BOOLEAN];
    } else if (strcmp(data_type_str, "Byte") == 0) {
        dbg_printf("get_data_type: -> UA_TYPES_BYTE\n");
        return &UA_TYPES[UA_TYPES_BYTE];
    } else if (strcmp(data_type_str, "UInt16") == 0) {
        dbg_printf("get_data_type: -> UA_TYPES_UINT16\n");
        return &UA_TYPES[UA_TYPES_UINT16];
    } else if (strcmp(data_type_str, "UInt32") == 0) {
        dbg_printf("get_data_type: -> UA_TYPES_UINT32\n");
        return &UA_TYPES[UA_TYPES_UINT32];
    } else if (strcmp(data_type_str, "UInt64") == 0) {
        dbg_printf("get_data_type: -> UA_TYPES_UINT64\n");
        return &UA_TYPES[UA_TYPES_UINT64];
    } else if (strcmp(data_type_str, "String") == 0) {
        dbg_printf("get_data_type: -> UA_TYPES_STRING\n");
        return &UA_TYPES[UA_TYPES_STRING];
    }
    // Default to Boolean
    dbg_printf("get_data_type: Unknown type, defaulting to Boolean\n");
    return &UA_TYPES[UA_TYPES_BOOLEAN];
}

/**
 * set_variant_value - Set variant value based on data type
 * 
 * This function converts an integer state value to the appropriate
 * OPC UA data type and sets it in the variant.
 * 
 * @param variant         Pointer to UA_Variant to populate
 * @param state           Integer state value (0 or 1 from GPIO)
 * @param data_type_str   Data type string from channel configuration
 * 
 * Data Type Conversion:
 *     - Boolean: state != 0 -> UA_Boolean (true/false)
 *     - Byte: state -> UA_Byte (0-255)
 *     - UInt16: state -> UA_UInt16 (0-65535)
 *     - UInt32: state -> UA_UInt32 (0-4.29B)
 *     - UInt64: state -> UA_UInt64 (0-1.84E19)
 *     - String: state -> UA_String ("0" or "1")
 * 
 * Example:
 *     UA_Variant variant;
 *     set_variant_value(&variant, 1, "UInt16");
 *     // variant now contains UA_UInt16 value of 1
 */
static void set_variant_value(UA_Variant *variant,
                              int state,
                              const char* data_type_str)
{
    dbg_printf("set_variant_value: state=%d, type=%s\n",
               state, data_type_str);

    /* Clear any existing content first */
    UA_Variant_clear(variant);

    if(strcmp(data_type_str, "Boolean") == 0) {
        UA_Boolean value = (state != 0);

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_BOOLEAN]);

        dbg_printf("set_variant_value: Set Boolean: %d\n", value);
    }
    else if(strcmp(data_type_str, "Byte") == 0) {
        UA_Byte value = (UA_Byte)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_BYTE]);

        dbg_printf("set_variant_value: Set Byte: %u\n", value);
    }
    else if(strcmp(data_type_str, "UInt16") == 0) {
        UA_UInt16 value = (UA_UInt16)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_UINT16]);

        dbg_printf("set_variant_value: Set UInt16: %u\n", value);
    }
    else if(strcmp(data_type_str, "UInt32") == 0) {
        UA_UInt32 value = (UA_UInt32)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_UINT32]);

        dbg_printf("set_variant_value: Set UInt32: %u\n", value);
    }
    else if(strcmp(data_type_str, "UInt64") == 0) {
        UA_UInt64 value = (UA_UInt64)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_UINT64]);

        dbg_printf("set_variant_value: Set UInt64: %llu\n",
                   (unsigned long long)value);
    }
    else if(strcmp(data_type_str, "String") == 0) {
        char str_value[64];

        snprintf(str_value,
                 sizeof(str_value),
                 "%d",
                 state);

        UA_String value = UA_STRING(str_value);

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_STRING]);

        dbg_printf("set_variant_value: Set String: %s\n",
                   str_value);
    }
    else {
        UA_Boolean value = (state != 0);

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_BOOLEAN]);

        dbg_printf("set_variant_value: Unknown type, default Boolean: %d\n",
                   value);
    }
}

//******************************************************************************
// OPC UA Callbacks
//******************************************************************************

/**
 * readChannel - OPC UA Data Source Read Callback
 * 
 * This function is automatically invoked by the open62541 OPC UA server
 * whenever an OPC UA client issues a Read request for a channel node.
 * 
 * The callback retrieves the current channel state from the application's
 * internal channel database and returns it to the OPC UA client with the
 * appropriate data type.
 * 
 * Data Flow:
 * 
 *     OPC UA Client
 *           |
 *           | Read Request
 *           V
 *     OPC UA Variable Node
 *           |
 *           | DataSource Read
 *           V
 *     readChannel()
 *           |
 *           | Read g_channels[channel_index].current_state
 *           | Read g_channels[channel_index].data_type
 *           V
 *     Convert to appropriate data type
 *           |
 *           V
 *     Return Value with Timestamp
 *           |
 *           V
 *     OPC UA Client
 * 
 * Node Context:
 * 
 * The nodeContext parameter contains a pointer to an integer representing
 * the channel index associated with the OPC UA variable node.
 * 
 * Example:
 *     Channel1 Node -> nodeContext = 0
 *     Channel2 Node -> nodeContext = 1
 *     Channel3 Node -> nodeContext = 2
 * 
 * Data Type Support:
 * 
 * The callback automatically uses the data type configured for each channel:
 *     - Boolean: 0 -> false, 1 -> true
 *     - Byte: 0 -> 0, 1 -> 1
 *     - UInt16: 0 -> 0, 1 -> 1
 *     - UInt32: 0 -> 0, 1 -> 1
 *     - UInt64: 0 -> 0, 1 -> 1
 *     - String: 0 -> "0", 1 -> "1"
 * 
 * Thread Safety:
 * 
 * Access to the global channel database (g_channels[]) is protected by
 * g_mutex to prevent race conditions when other threads are updating
 * channel states simultaneously.
 * 
 * @param server      Pointer to the running OPC UA server instance
 * @param sessionId   OPC UA session identifier of the client
 * @param sessionContext  User-defined session context
 * @param nodeId      NodeId of the OPC UA variable being read
 * @param nodeContext User-defined context attached to the node
 * @param includeSourceTimeStamp  Whether to include source timestamp
 * @param range       Numeric range for array reads
 * @param dataValue   Output parameter for value and timestamps
 * 
 * @return UA_STATUSCODE_GOOD on success, error code on failure
 * 
 * Example:
 *     // Returns current channel value to OPC UA client
 *     // If Channel 1 is ON (state=1):
 *     //   - Boolean: true
 *     //   - UInt16: 1
 *     //   - String: "1"
 */
static UA_StatusCode readChannel(UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
                                  const UA_NodeId *nodeId, void *nodeContext,
                                  UA_Boolean includeSourceTimeStamp, const UA_NumericRange *range,
                                  UA_DataValue *dataValue) {
    (void)server;
    (void)sessionId;
    (void)sessionContext;
    (void)nodeId;
    (void)includeSourceTimeStamp;
    (void)range;
    
    int channel_index = *(int*)nodeContext;
    dbg_printf("readChannel: Reading channel index %d\n", channel_index);
    
    pthread_mutex_lock(&g_mutex);
    int state = g_channels[channel_index].current_state;
    const char* data_type = g_channels[channel_index].data_type;
    pthread_mutex_unlock(&g_mutex);
    
    dbg_printf("readChannel: Channel %d state=%d, type=%s\n", 
               channel_index+1, state, data_type);
    
    // Set the variant value based on data type
    set_variant_value(&dataValue->value, state, data_type);
    dataValue->hasValue = true;
    dataValue->hasServerTimestamp = true;
    dataValue->serverTimestamp = UA_DateTime_now();
    
    dbg_printf("readChannel: Completed successfully\n");
    return UA_STATUSCODE_GOOD;
}

/**
 * add_channel_variables - Create OPC UA variable nodes for all channels
 * 
 * This function dynamically creates OPC UA DataSource Variable nodes for
 * all 8 channels and adds them to the OPC UA server address space.
 * 
 * Address Space Structure:
 * 
 *     Objects Folder (UA_NS0ID_OBJECTSFOLDER)
 *       |
 *       +-- Channel1 (ns=2;s=Channel1)
 *       +-- Channel2 (ns=2;s=Channel2)
 *       +-- Channel3 (ns=2;s=Channel3)
 *       +-- ...
 *       +-- Channel8 (ns=2;s=Channel8)
 * 
 * Data Source Model:
 * 
 * Each variable is configured as a DataSource Variable, meaning that
 * the OPC UA server does not store the variable value internally.
 * Instead, whenever a client reads the variable, the server invokes
 * the readChannel() callback to obtain the latest value directly from
 * the application.
 * 
 * Node Properties:
 * 
 *     - NodeId: Configured from database (e.g., "ns=2;s=Channel1")
 *     - BrowseName: Channel name (e.g., "Channel 1")
 *     - DisplayName: Channel name (localized to en-US)
 *     - AccessLevel: Read-only (UA_ACCESSLEVELMASK_READ)
 *     - DataType: Configured from database
 * 
 * Channel Mapping:
 * 
 *     Channel1 -> context = 0 -> readChannel() uses index 0
 *     Channel2 -> context = 1 -> readChannel() uses index 1
 *     Channel3 -> context = 2 -> readChannel() uses index 2
 *     ...
 *     Channel8 -> context = 7 -> readChannel() uses index 7
 * 
 * @param server    Pointer to the active OPC UA server instance
 * @param channels  Array of channel configuration structures
 * 
 * Note: This function allocates memory for the node context using UA_malloc().
 * The memory is freed when the node is removed from the server.
 */
 
static UA_UInt16 g_channelNamespace = 0;
 
static void add_channel_variables(UA_Server *server, channel_config_t *channels) {
    dbg_printf("add_channel_variables: Adding 8 channel variables\n");
    
    // Add custom namespace once
    if (g_channelNamespace == 0) {
        g_channelNamespace = UA_Server_addNamespace(server, g_server_config.server_url);
        dbg_printf("Added channel namespace with index %d\n", g_channelNamespace);
    }

    
    
    UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
    
    for (int i = 0; i < 8; i++) {
        dbg_printf("add_channel_variables: Creating channel %d\n", i+1);
        
        UA_NodeId nodeId;
        UA_NodeId_init(&nodeId);
        nodeId.namespaceIndex = g_channelNamespace;
        nodeId.identifierType = UA_NODEIDTYPE_STRING;
        nodeId.identifier.string = UA_STRING_ALLOC(channels[i].node_id);
        
        UA_VariableAttributes attr = UA_VariableAttributes_default;
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en-US", channels[i].channel_name);
        attr.accessLevel = UA_ACCESSLEVELMASK_READ;
        
        // Set the correct data type for the variable
        const UA_DataType* data_type = get_data_type(channels[i].data_type);
        
        // Initialize with a default value of the correct type
        if (data_type == &UA_TYPES[UA_TYPES_BOOLEAN]) {
            UA_Boolean default_val = (channels[i].default_state != 0);
            UA_Variant_setScalarCopy(&attr.value, &default_val, data_type);
        } else if (data_type == &UA_TYPES[UA_TYPES_BYTE]) {
            UA_Byte default_val = (UA_Byte)channels[i].default_state;
            UA_Variant_setScalarCopy(&attr.value, &default_val, data_type);
        } else if (data_type == &UA_TYPES[UA_TYPES_UINT16]) {
            UA_UInt16 default_val = (UA_UInt16)channels[i].default_state;
            UA_Variant_setScalarCopy(&attr.value, &default_val, data_type);
        } else if (data_type == &UA_TYPES[UA_TYPES_UINT32]) {
            UA_UInt32 default_val = (UA_UInt32)channels[i].default_state;
            UA_Variant_setScalarCopy(&attr.value, &default_val, data_type);
        } else if (data_type == &UA_TYPES[UA_TYPES_UINT64]) {
            UA_UInt64 default_val = (UA_UInt64)channels[i].default_state;
            UA_Variant_setScalarCopy(&attr.value, &default_val, data_type);
        } else if (data_type == &UA_TYPES[UA_TYPES_STRING]) {
            char str_value[64];
            snprintf(str_value, sizeof(str_value), "%d", channels[i].default_state);
            UA_String default_val = UA_STRING_ALLOC(str_value);
            UA_Variant_setScalarCopy(&attr.value, &default_val, data_type);
            UA_String_clear(&default_val);
        } else {
            // Default to Boolean
            UA_Boolean default_val = (channels[i].default_state != 0);
            UA_Variant_setScalarCopy(&attr.value, &default_val, &UA_TYPES[UA_TYPES_BOOLEAN]);
        }
        
        UA_DataSource dataSource;
        dataSource.read = readChannel;
        dataSource.write = NULL;
        
        int *context = (int*)UA_malloc(sizeof(int));
        *context = i;
        
        UA_StatusCode ret = UA_Server_addDataSourceVariableNode(server, nodeId, parentNodeId,
                                            parentReferenceNodeId,
                                            UA_QUALIFIEDNAME(g_channelNamespace, channels[i].channel_name),
                                            UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
                                            attr, dataSource, context, NULL);
        if(ret == UA_STATUSCODE_GOOD) {       
            dbg_printf("  ✓ Added OPC UA variable for channel %d: %s (type: %s)\n", 
                   i+1, channels[i].node_id, channels[i].data_type);
            dbg_printf("add_channel_variables: Added channel %d with node ID %s\n", 
                       i+1, channels[i].node_id);
        }
        else {
            dbg_printf("✗ Failed: %s\n", UA_StatusCode_name(ret));
        }
    }
    
    dbg_printf("add_channel_variables: Completed\n");
}

//******************************************************************************
// Security Helper Functions
//******************************************************************************

/**
 * get_security_policy_uri - Map security policy name to URI
 * 
 * This function maps the security policy name from the Web UI to the
 * OPC UA security policy URI required by open62541.
 * 
 * @param policy  Security policy name: "None", "Basic128Rsa15", 
 *                "Basic256", or "Basic256Sha256"
 * 
 * @return Security policy URI string
 * 
 * Policy URIs:
 *     - None: http://opcfoundation.org/UA/SecurityPolicy#None
 *     - Basic128Rsa15: http://opcfoundation.org/UA/SecurityPolicy#Basic128Rsa15
 *     - Basic256: http://opcfoundation.org/UA/SecurityPolicy#Basic256
 *     - Basic256Sha256: http://opcfoundation.org/UA/SecurityPolicy#Basic256Sha256
 */
static const char* get_security_policy_uri(const char* policy) {
    dbg_printf("get_security_policy_uri: Mapping policy: %s\n", policy);
    
    if (strcmp(policy, "None") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#None";
    } else if (strcmp(policy, "Basic128Rsa15") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Basic128Rsa15";
    } else if (strcmp(policy, "Basic256") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Basic256";
    } else if (strcmp(policy, "Basic256Sha256") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Basic256Sha256";
    }
    return "http://opcfoundation.org/UA/SecurityPolicy#None";
}

/**
 * get_security_mode - Map security mode name to open62541 enum
 * 
 * This function maps the security mode name from the Web UI to the
 * open62541 UA_MessageSecurityMode enum value.
 * 
 * @param mode  Security mode name: "None", "Sign", or "SignAndEncrypt"
 * 
 * @return UA_MessageSecurityMode enum value
 * 
 * Mode Values:
 *     - None: UA_MESSAGESECURITYMODE_NONE
 *     - Sign: UA_MESSAGESECURITYMODE_SIGN
 *     - SignAndEncrypt: UA_MESSAGESECURITYMODE_SIGNANDENCRYPT
 */
static UA_MessageSecurityMode get_security_mode(const char* mode) {
    dbg_printf("get_security_mode: Mapping mode: %s\n", mode);
    
    if (strcmp(mode, "None") == 0) {
        return UA_MESSAGESECURITYMODE_NONE;
    } else if (strcmp(mode, "Sign") == 0) {
        return UA_MESSAGESECURITYMODE_SIGN;
    } else if (strcmp(mode, "SignAndEncrypt") == 0) {
        return UA_MESSAGESECURITYMODE_SIGNANDENCRYPT;
    }
    return UA_MESSAGESECURITYMODE_NONE;
}

static UA_ByteString loadFile(const char *path) {
    UA_ByteString fileContents = UA_BYTESTRING_NULL;
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        dbg_printf("Cannot open file: %s\n", path);
        return fileContents;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);
    if (size > 0) {
        UA_Byte *buf = (UA_Byte*)UA_malloc(size);
        if (buf) {
            size_t read = fread(buf, 1, size, fp);
            if (read == (size_t)size) {
                fileContents.length = size;
                fileContents.data = buf;
            } else {
                UA_free(buf);
                dbg_printf("Failed to read full file: %s\n", path);
            }
        } else {
            dbg_printf("Out of memory reading file: %s\n", path);
        }
    }
    fclose(fp);
    return fileContents;
}


static void configure_security(UA_Server *server, server_config_t *config) {
    dbg_printf(">>> configure_security: ENTRY\n");
    UA_ServerConfig *server_config = UA_Server_getConfig(server);

    // --- Map UI settings ---
    const char* security_policy = config->security_policy;
    const char* security_mode   = config->security_mode;
    const char* auth_type       = config->auth_type;
    const char* username        = config->username;
    const char* password        = config->password;
    const char* server_endpoint = config->server_endpoint;
    const char* server_name     = config->server_name;
    const char* server_uri      = config->server_url;
    int cert_available          = config->cert_available;

    // --- Validate combinations ---
    if (strcmp(security_policy, "None") == 0 && strcmp(security_mode, "None") != 0) {
        dbg_printf("WARNING: SecurityPolicyNone cannot be used with Sign/SignAndEncrypt. Forcing mode to None.\n");
        security_mode = "None";
        strcpy(config->security_mode, "None");
    }
    if (strcmp(security_policy, "None") != 0 && !cert_available) {
        dbg_printf("ERROR: Security policy requires certificates. Falling back to None.\n");
        security_policy = "None";
        strcpy(config->security_policy, "None");
        security_mode = "None";
        strcpy(config->security_mode, "None");
    }

    // --- Load certificates if needed ---
    UA_ByteString certificate = UA_BYTESTRING_NULL;
    UA_ByteString privateKey  = UA_BYTESTRING_NULL;
    UA_StatusCode retval      = UA_STATUSCODE_GOOD;

    if (cert_available && strcmp(security_policy, "None") != 0) {
        certificate = loadFile(config->cert_file);
        privateKey  = loadFile(config->key_file);
        if (certificate.length == 0 || privateKey.length == 0) {
            dbg_printf("Certificate or private key loading failed. Falling back to None.\n");
            security_policy = "None";
            strcpy(config->security_policy, "None");
            security_mode = "None";
            strcpy(config->security_mode, "None");
            UA_ByteString_clear(&certificate);
            UA_ByteString_clear(&privateKey);
        } else {
            dbg_printf("✅ Certificate and private key loaded successfully.\n");
        }
    }

    // --- Clear the existing config (safety) ---
    // UA_ServerConfig_clean(server_config);

    if (strcmp(security_policy, "None") == 0) {
        // --- No security: use the basic default config ---
        retval = UA_ServerConfig_setDefault(server_config);
        if (retval != UA_STATUSCODE_GOOD) {
            dbg_printf("ERROR: UA_ServerConfig_setDefault failed: %s\n", UA_StatusCode_name(retval));
            return;
        }

        // Override the endpoint URL and ensure only one endpoint with None
        // The default config creates one endpoint with SecurityPolicy#None.
        if (server_config->endpointsSize > 0) {
            // Replace the endpoint URL
            UA_String_clear(&server_config->endpoints[0].endpointUrl);
            server_config->endpoints[0].endpointUrl = UA_STRING_ALLOC(server_endpoint);
            // Ensure security mode and policy are None
            server_config->endpoints[0].securityMode = UA_MESSAGESECURITYMODE_NONE;
            UA_String_clear(&server_config->endpoints[0].securityPolicyUri);
            server_config->endpoints[0].securityPolicyUri = UA_STRING_ALLOC("http://opcfoundation.org/UA/SecurityPolicy#None");
        }
    } else {
        // --- Security enabled: use the helper with certificates ---
        retval = UA_ServerConfig_setDefaultWithSecurityPolicies(
            server_config,
            4840,
            &certificate,
            &privateKey,
            NULL, 0,   // trust list
            NULL, 0,   // issuer list
            NULL, 0    // revocation list
        );
        UA_ByteString_clear(&certificate);
        UA_ByteString_clear(&privateKey);

        if (retval != UA_STATUSCODE_GOOD) {
            dbg_printf("ERROR: UA_ServerConfig_setDefaultWithSecurityPolicies failed: %s\n", UA_StatusCode_name(retval));
            // Fallback to None? Or abort.
            return;
        }

        // Now we have multiple endpoints (one per policy). We can keep them all,
        // or filter to only the one matching the UI selection.
        // For simplicity, we'll keep all (clients can choose).
        // But we may want to override the application description and other settings.
        // Override application description anyway.
        UA_String_clear(&server_config->applicationDescription.applicationName.text);
        server_config->applicationDescription.applicationName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)server_name);
        UA_String_clear(&server_config->applicationDescription.applicationUri);
        server_config->applicationDescription.applicationUri = UA_STRING_ALLOC(server_uri);
        // Override endpoint URLs to match the user's endpoint
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_String_clear(&server_config->endpoints[i].endpointUrl);
            server_config->endpoints[i].endpointUrl = UA_STRING_ALLOC(server_endpoint);
        }
    }

    // --- Set application description if not already done (for None case) ---
    if (strcmp(security_policy, "None") == 0) {
        server_config->applicationDescription.applicationName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)server_name);
        server_config->applicationDescription.applicationUri = UA_STRING_ALLOC(server_uri);
        server_config->applicationDescription.applicationType = UA_APPLICATIONTYPE_SERVER;
    }

    // --- Set session timeout ---
    server_config->maxSessionTimeout = config->timeout_ms > 0 ? config->timeout_ms : 3600000;

    // --- Configure access control (authentication) ---
    // Clear existing access control (it may have been set by the helper)
    server_config->accessControl.clear(&server_config->accessControl);

    if (strcmp(auth_type, "UserName") == 0) {
        UA_UsernamePasswordLogin login;
        memset(&login, 0, sizeof(UA_UsernamePasswordLogin));
        login.username = UA_STRING_ALLOC(username);
        login.password = UA_STRING_ALLOC(password);
        retval = UA_AccessControl_default(
            server_config,
            false,  // allow_anonymous = false
            NULL,   // default security policy
            1,
            &login
        );
        UA_String_clear(&login.username);
        UA_String_clear(&login.password);
    } else {
        retval = UA_AccessControl_default(
            server_config,
            true,   // allow_anonymous = true
            NULL,
            0,
            NULL
        );
    }
    if (retval != UA_STATUSCODE_GOOD) {
        dbg_printf("ERROR: Failed to set access control: %s\n", UA_StatusCode_name(retval));
    }

    // --- (Optional) Copy user token policies to each endpoint ---
    // The helper already did this for security-enabled config, but for None we may need to.
    // However, UA_AccessControl_default updates the config's userTokenPolicies,
    // and the helper copies them to endpoints. If we are in None case, we manually
    // need to copy them.
    if (strcmp(security_policy, "None") == 0) {
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            // Free existing user token policies
            for (size_t j = 0; j < server_config->endpoints[i].userIdentityTokensSize; j++)
                UA_UserTokenPolicy_clear(&server_config->endpoints[i].userIdentityTokens[j]);
            UA_free(server_config->endpoints[i].userIdentityTokens);

            server_config->endpoints[i].userIdentityTokensSize = server_config->accessControl.userTokenPoliciesSize;
            server_config->endpoints[i].userIdentityTokens = (UA_UserTokenPolicy*)UA_Array_new(
                server_config->accessControl.userTokenPoliciesSize,
                &UA_TYPES[UA_TYPES_USERTOKENPOLICY]);
            for (size_t j = 0; j < server_config->accessControl.userTokenPoliciesSize; j++) {
                UA_UserTokenPolicy_copy(&server_config->accessControl.userTokenPolicies[j],
                                        &server_config->endpoints[i].userIdentityTokens[j]);
            }
        }
    }

    // --- Final summary ---
    dbg_printf("\n========================================\n");
    dbg_printf("Security Configuration Summary:\n");
    dbg_printf("  Endpoint: %s\n", server_endpoint);
    dbg_printf("  Security Policy: %s\n", security_policy);
    dbg_printf("  Security Mode: %s\n", security_mode);
    dbg_printf("  Authentication: %s\n", auth_type);
    if (strcmp(auth_type, "UserName") == 0) {
        dbg_printf("  Username: %s\n", username);
    }
    dbg_printf("  Endpoints count: %zu\n", server_config->endpointsSize);
    dbg_printf("========================================\n");

    dbg_printf(">>> configure_security: EXIT\n");
}


//******************************************************************************
// IO Monitor Thread
//******************************************************************************

/**
 * io_monitor_thread - IO monitoring thread function
 * 
 * This thread continuously monitors the GPIO inputs at the configured
 * scan interval and updates the OPC UA server when channel states change.
 * 
 * Thread Flow:
 * 
 *     Start Thread
 *          |
 *          V
 *     While Server Running
 *          |
 *          V
 *     Read All GPIO Inputs (get_io_status)
 *          |
 *          V
 *     Compare with Previous States
 *          |
 *          V
 *     If Changed:
 *          |
 *          V
 *     Update Internal State
 *          |
 *          V
 *     Update Database
 *          |
 *          V
 *     Update OPC UA Server Variable
 *          |
 *          V
 *     Wait for Next Interval
 * 
 * Data Type Handling:
 * 
 *     The thread converts the integer state to the appropriate data type
 *     before updating the OPC UA variable:
 *         - Boolean: state != 0 -> true/false
 *         - Byte: state -> 0/1
 *         - UInt16: state -> 0/1
 *         - UInt32: state -> 0/1
 *         - UInt64: state -> 0/1
 *         - String: state -> "0"/"1"
 * 
 * Thread Safety:
 * 
 *     - g_channels[] is protected by g_mutex during reads and writes
 *     - Database updates are performed outside the mutex
 *     - OPC UA server updates are performed outside the mutex
 * 
 * @param arg  Pointer to UA_Server instance (passed as void*)
 * 
 * @return NULL when thread exits
 * 
 * Note: The thread runs until g_running is set to false.
 */
void* io_monitor_thread(void *arg) {
    UA_Server *server = (UA_Server*)arg;
    dbg_printf("io_monitor_thread: Started\n");
    
    while (g_running) {
        unsigned char io_status = get_io_status();
        dbg_printf("io_monitor_thread: IO status = 0x%02X\n", io_status);
        
        pthread_mutex_lock(&g_mutex);
        
        for (int i = 0; i < 8; i++) {
            int new_state = (io_status >> i) & 1;
            
            if (g_channels[i].current_state != new_state) {
                dbg_printf("io_monitor_thread: Channel %d changed: %d -> %d\n", 
                           i+1, g_channels[i].current_state, new_state);
                
                g_channels[i].current_state = new_state;
                pthread_mutex_unlock(&g_mutex);  // Unlock for database/OPC UA operations
                
                update_channel_state(i + 1, new_state);
                
                UA_NodeId nodeId;
                UA_NodeId_init(&nodeId);
                nodeId.namespaceIndex = 1;
                nodeId.identifierType = UA_NODEIDTYPE_STRING;
                nodeId.identifier.string = UA_STRING_ALLOC(g_channels[i].node_id);
                
                // Create variant with the correct data type
                UA_Variant variant;
                UA_Variant_init(&variant);
                
                const char* data_type = g_channels[i].data_type;
                
                if (strcmp(data_type, "Boolean") == 0) {
                    UA_Boolean value = (new_state != 0);
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);
                } else if (strcmp(data_type, "Byte") == 0) {
                    UA_Byte value = (UA_Byte)new_state;
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_BYTE]);
                } else if (strcmp(data_type, "UInt16") == 0) {
                    UA_UInt16 value = (UA_UInt16)new_state;
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_UINT16]);
                } else if (strcmp(data_type, "UInt32") == 0) {
                    UA_UInt32 value = (UA_UInt32)new_state;
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_UINT32]);
                } else if (strcmp(data_type, "UInt64") == 0) {
                    UA_UInt64 value = (UA_UInt64)new_state;
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_UINT64]);
                } else if (strcmp(data_type, "String") == 0) {
                    char str_value[64];
                    snprintf(str_value, sizeof(str_value), "%d", new_state);
                    UA_String value = UA_STRING_ALLOC(str_value);
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_STRING]);
                    UA_String_clear(&value);
                } else {
                    // Default to Boolean
                    UA_Boolean value = (new_state != 0);
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);
                }
                
                UA_Server_writeValue(server, nodeId, variant);
                UA_NodeId_clear(&nodeId);
                
                dbg_printf("Channel %d (%s) state changed to %d (type: %s)\n", 
                       i + 1, g_channels[i].channel_name, new_state, g_channels[i].data_type);
                
                dbg_printf("io_monitor_thread: Updated channel %d in OPC UA server\n", i+1);
                
                pthread_mutex_lock(&g_mutex);  // Re-lock for next iteration
            }
        }
        
        pthread_mutex_unlock(&g_mutex);
        dbg_printf("io_monitor_thread: Sleeping for %d ms\n", g_server_config.scan_interval_ms);
        usleep(g_server_config.scan_interval_ms * 1000); 
    }
    
    dbg_printf("io_monitor_thread: Exiting\n");
    return NULL;
}

//******************************************************************************
// Signal Handler
//******************************************************************************

/**
 * stop_handler - Signal handler for graceful shutdown
 * 
 * This function handles SIGINT and SIGTERM signals to perform a
 * graceful shutdown of the OPC UA server.
 * 
 * @param sig  Signal number (SIGINT or SIGTERM)
 * 
 * The handler sets g_running to false, which causes:
 *     - UA_Server_run() to exit
 *     - io_monitor_thread() to exit
 *     - Main program to clean up and exit
 */
static void stop_handler(int sig) {
    (void)sig;
    dbg_printf("\nReceived shutdown signal, stopping...\n");
    dbg_printf("stop_handler: Signal %d received\n", sig);
    g_running = false;
}

//******************************************************************************
// Main Function
//******************************************************************************

/**
 * main - OPC UA Server entry point
 * 
 * This is the main function that initializes and runs the OPC UA server.
 * 
 * Program Flow:
 * 
 *     1. Load server configuration from database
 *     2. Load channel configurations from database
 *     3. Register signal handlers
 *     4. Create OPC UA server instance
 *     5. Configure security settings
 *     6. Add channel variables to address space
 *     7. Start IO monitor thread
 *     8. Run OPC UA server
 *     9. Wait for shutdown
 *     10. Clean up resources
 * 
 * Configuration Summary:
 * 
 *     - Server endpoint: From database
 *     - Security policy: From database
 *     - Security mode: From database
 *     - Authentication: From database
 *     - Session timeout: From database
 *     - Scan interval: From database
 *     - 8 channels with configurable data types
 * 
 * Shutdown:
 * 
 *     Press Ctrl+C to shutdown gracefully.
 *     The server will clean up resources and exit.
 * 
 * @return 0 on success, 1 on failure
 */
int main(void) {
    dbg_printf("\n========================================\n");
    dbg_printf("  OPC UA Server with Security Features\n");
    dbg_printf("  Gateway INPUT Device\n");
    dbg_printf("========================================\n\n");
    
    dbg_printf("main: Starting OPC UA Server\n");
    
    // Load configuration from database
    dbg_printf("main: Loading server configuration\n");
    if (load_server_config(&g_server_config) != 0) {
        fprintf(stderr, "ERROR: Failed to load server configuration\n");
        dbg_printf("main: ERROR: Failed to load server configuration\n");
        return 1;
    }
    
    if (!g_server_config.enabled) {
        dbg_printf("OPC UA Server is disabled in configuration\n");
        dbg_printf("main: Server is disabled in configuration\n");
        return 0;
    }
    
    // Load channel configurations
    dbg_printf("main: Loading channel configurations\n");
    if (load_channel_configs(g_channels) != 0) {
        fprintf(stderr, "ERROR: Failed to load channel configurations\n");
        dbg_printf("main: ERROR: Failed to load channel configurations\n");
        return 1;
    }
    
    // Display configuration summary
    dbg_printf("Configuration loaded from database:\n");
    dbg_printf("  Endpoint: %s\n", g_server_config.server_endpoint);
    dbg_printf("  Server Name: %s\n", g_server_config.server_name);
    dbg_printf("  Application URI: %s\n", g_server_config.server_url);
    dbg_printf("  Security Policy: %s\n", g_server_config.security_policy);
    dbg_printf("  Security Mode: %s\n", g_server_config.security_mode);
    dbg_printf("  Authentication: %s\n", g_server_config.auth_type);
    if (strcmp(g_server_config.auth_type, "UserName") == 0) {
        dbg_printf("  Username: %s\n", g_server_config.username);
        dbg_printf("  Password: %s\n", "********");
    }
    dbg_printf("  Session Timeout: %d ms\n", g_server_config.timeout_ms);
    dbg_printf("  Scan Interval: %d ms\n", g_server_config.scan_interval_ms);
    dbg_printf("  Certificates Available: %s\n", g_server_config.cert_available ? "YES" : "NO");
    dbg_printf("\n  Channels:\n");
    for (int i = 0; i < 8; i++) {
        dbg_printf("    %d: %s (type=%s, invert=%d, node=%s)\n", 
               i+1, g_channels[i].channel_name, g_channels[i].data_type,
               g_channels[i].invert, g_channels[i].node_id);
    }
    dbg_printf("========================================\n");
    
    dbg_printf("main: Configuration loaded successfully\n");
    
    // Register signal handlers for graceful shutdown
    signal(SIGINT, stop_handler);
    signal(SIGTERM, stop_handler);
    dbg_printf("main: Signal handlers registered\n");
    
    // Create OPC UA server instance
    UA_Server *server = UA_Server_new();
    if (!server) {
        fprintf(stderr, "ERROR: Failed to create OPC UA server instance\n");
        dbg_printf("main: ERROR: Failed to create OPC UA server instance\n");
        return 1;
    }
    dbg_printf("main: OPC UA server instance created\n");
    
    // Configure security with database settings
    dbg_printf("main: Configuring security\n");
    configure_security(server, &g_server_config);
    
    // Add channel variables to OPC UA address space
    dbg_printf("main: Adding channel variables\n");
    add_channel_variables(server, g_channels);
    
    // Start IO monitor thread
    dbg_printf("main: Starting IO monitor thread\n");
    pthread_t monitor_thread;
    if (pthread_create(&monitor_thread, NULL, io_monitor_thread, server) != 0) {
        fprintf(stderr, "ERROR: Failed to create IO monitor thread\n");
        dbg_printf("main: ERROR: Failed to create IO monitor thread\n");
        UA_Server_delete(server);
        return 1;
    }
    dbg_printf("main: IO monitor thread started\n");
    
    // Display server running status
    dbg_printf("\n========================================\n");
    dbg_printf("  ✅ OPC UA Server is RUNNING\n");
    dbg_printf("========================================\n");
    dbg_printf("  Connect using: %s\n", g_server_config.server_endpoint);
    dbg_printf("  Security Policy: %s\n", g_server_config.security_policy);
    dbg_printf("  Security Mode: %s\n", g_server_config.security_mode);
    dbg_printf("  Authentication: %s\n", g_server_config.auth_type);
    if (strcmp(g_server_config.auth_type, "UserName") == 0) {
        dbg_printf("  Required Username: %s\n", g_server_config.username);
    }
    dbg_printf("  Press Ctrl+C to stop\n");
    dbg_printf("========================================\n\n");
    
    // Run the OPC UA server (blocks until g_running is false)
    dbg_printf("main: Starting OPC UA server run loop\n");
    UA_StatusCode retval = UA_Server_run(server, &g_running);
    
    if (retval != UA_STATUSCODE_GOOD) {
        fprintf(stderr, "ERROR: OPC UA server stopped with error: %s\n", 
                UA_StatusCode_name(retval));
        dbg_printf("main: Server stopped with error: %s\n", UA_StatusCode_name(retval));
    } else {
        dbg_printf("main: Server stopped successfully\n");
    }
    
    
    return retval == UA_STATUSCODE_GOOD ? 0 : 1;
}