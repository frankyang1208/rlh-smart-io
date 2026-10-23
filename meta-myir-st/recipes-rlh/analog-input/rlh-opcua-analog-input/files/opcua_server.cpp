/**
 * =============================================================================
 * OPC UA Server Implementation - Gateway ANALOG Device
 * =============================================================================
 * 
 * This module implements an OPC UA server that publishes 4 analog input 
 * channels (AI1..AI4) with configurable data types. The server reads
 * analog values from the database (analog_input table, id=1..4) and 
 * makes them available to OPC UA clients.
 * 
 * Key Features:
 *   - 4 configurable analog input channels
 *   - Multiple data type support (Boolean, Byte, UInt16, UInt32, UInt64, 
 *     Float, Double, String)
 *   - Security policy support (None, Basic128Rsa15, Basic256, Basic256Sha256)
 *   - Security mode support (None, Sign, SignAndEncrypt)
 *   - Authentication (Anonymous, Username/Password)
 *   - Configurable scan interval and session timeout
 *   - Certificate-based security
 *   - Proactive client health monitoring
 * 
 * =============================================================================
 */

#include <open62541/server.h>
#include <open62541/server_config_default.h>
#include <open62541/plugin/accesscontrol_default.h>
#include <open62541/plugin/log_stdout.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <mysql/mysql.h>
#include <cmath>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <openssl/x509.h>
#include <openssl/x509v3.h> 
#include <openssl/pem.h>
#include <openssl/err.h>
#include <dirent.h>
#include <sys/stat.h>

#define LOG_DIR "/var/log/opcua"
#define LOG_FILE "opcua_server.log"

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

// Function pointer variables for callback chaining
static UA_StatusCode (*original_activateSession)(UA_Server*, UA_AccessControl*,
    const UA_EndpointDescription*, const UA_ByteString*,
    const UA_NodeId*, const UA_ExtensionObject*, void**);

static void (*original_closeSession)(UA_Server*, UA_AccessControl*,
    const UA_NodeId*, void*);

/**
 * =============================================================================
 * Data Structures
 * =============================================================================
 */

/**
 * Server Configuration Structure
 */
typedef struct {
    int enabled;                    /**< Server enabled/disabled flag */
    char server_endpoint[256];      /**< Endpoint URL */
    char server_name[256];          /**< Server display name */
    char server_url[256];           /**< Application URI */
    char security_policy[50];       /**< Security policy */
    char security_mode[50];         /**< Security mode */
    char auth_type[50];             /**< Authentication type */
    char username[100];             /**< Username for authentication */
    char password[100];             /**< Password for authentication */
    int timeout_ms;                 /**< Session timeout in milliseconds */
    int scan_interval_ms;           /**< Scan interval for reading analog values */
    char ca_file[256];              /**< Path to CA certificate file */
    char cert_file[256];            /**< Path to certificate file */
    char key_file[256];             /**< Path to private key file */
    int cert_available;             /**< Certificate availability flag */
} server_config_t;

/**
 * Channel Configuration Structure
 */
typedef struct {
    int channel_number;             /**< Channel number (1-4) */
    char channel_name[50];          /**< Human-readable channel name */
    char node_id[256];              /**< OPC UA Node ID */
    char data_type[20];             /**< Data type */
    double current_value;           /**< Current analog value */
    double default_value;           /**< Default value on startup */
    int pair;                       /**< Include in address space (1=yes) */
    char description[256];          /**< Channel description */
} channel_config_t;

/* Session context to store client identifiers */
typedef struct {
    char *session_id;          /**< Unique session ID (string) */
    char *username;            /**< Username from UserIdentityToken (if any) */
    char *client_application;  /**< Application name from client description */
} session_context_t;

/* Enhanced client session tracking for health monitoring */
#define MAX_CLIENTS 32
#define HEALTH_CHECK_INTERVAL_MS 5000   /* Check every 5 seconds */
#define MAX_HEALTH_FAILURES 3           /* Max consecutive failures */
#define SESSION_TIMEOUT_MS 30000        /* 30 seconds timeout */

typedef struct {
    char *client_application;
    UA_NodeId sessionId;
    UA_DateTime lastActivity;
    int is_active;
    int health_check_failures;
} client_session_t;

// Global variables
static server_config_t g_server_config;
static channel_config_t g_channels[4];   /* 4 analog channels */
static UA_Boolean g_running = true;
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

// Client tracking globals
static client_session_t g_clients[MAX_CLIENTS];
static pthread_mutex_t g_clients_mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_client_count = 0;
static pthread_mutex_t g_count_mutex = PTHREAD_MUTEX_INITIALIZER;
static UA_Boolean g_health_check_running = true;

// ============================================================================
//  FUNCTION PROTOTYPES
// ============================================================================

// Database helpers
MYSQL* db_connect(void);
int load_server_config(server_config_t *config);
int load_channel_configs(channel_config_t *channels);
int update_channel_value(int channel_number, double new_value);
static void update_client_online(const char *client_application);
static void update_client_offline(const char *client_application);
static void update_opcua_bitmask(int online_count);
static void reset_client_connections(void);

// OPC UA callbacks and setup
UA_NodeId parse_node_id_from_string(const char *str, UA_UInt16 default_ns);
static const UA_DataType* get_data_type(const char* data_type_str);
static void set_variant_value(UA_Variant *variant, double value, const char* data_type_str);
static UA_StatusCode readChannel(UA_Server *server, const UA_NodeId *sessionId, void *sessionContext,
                                  const UA_NodeId *nodeId, void *nodeContext,
                                  UA_Boolean includeSourceTimeStamp, const UA_NumericRange *range,
                                  UA_DataValue *dataValue);
static void add_channel_variables(UA_Server *server, channel_config_t *channels);

// Security helpers
static const char* get_security_policy_uri(const char* policy);
static UA_MessageSecurityMode get_security_mode(const char* mode);
static UA_ByteString loadFile(const char *path);
static void configure_security(UA_Server *server, server_config_t *config);

// Client tracking
static char* get_client_application_name(UA_Server *server, const UA_NodeId *sessionId);
static void sessionClosed(UA_Server *server, UA_AccessControl *ac,
                          const UA_NodeId *sessionId, void *sessionContext);
static UA_StatusCode sessionActivated(UA_Server *server, UA_AccessControl *ac,
                                      const UA_EndpointDescription *endpointDescription,
                                      const UA_ByteString *secureChannelRemoteCertificate,
                                      const UA_NodeId *sessionId,
                                      const UA_ExtensionObject *userIdentityToken,
                                      void **sessionContext);
static void check_client_alive(UA_Server *server, int client_index);
void* health_check_thread(void *arg);

// Thread and signal handling
void* analog_monitor_thread(void *arg);
static void stop_handler(int sig);

// Certificate validation
static void init_openssl(void);
static int is_trustlist_directory_empty(void);
static int is_valid_trust_anchor(const char *filepath);
static int load_trustlist_certs(UA_ByteString **trustList, size_t *trustListSize);

// Logging
static int redirect_output(void);
static void write_log_header(void);

// ============================================================================
//  END OF FUNCTION PROTOTYPES
// ============================================================================

/**
 * redirect_output - Redirect stdout and stderr to log file
 */
static int redirect_output(void) {
    struct stat st;
    memset(&st, 0, sizeof(st));
    
    if (stat(LOG_DIR, &st) == -1) {
        if (mkdir(LOG_DIR, 0755) != 0) {
            fprintf(stderr, "Failed to create log directory: %s\n", LOG_DIR);
            return -1;
        }
    }
    
    char log_path[512];
    snprintf(log_path, sizeof(log_path), "%s/%s", LOG_DIR, LOG_FILE);
    
    int log_fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (log_fd < 0) {
        fprintf(stderr, "Failed to open log file: %s\n", log_path);
        return -1;
    }
    
    if (dup2(log_fd, STDOUT_FILENO) < 0) {
        fprintf(stderr, "Failed to redirect stdout\n");
        close(log_fd);
        return -1;
    }
    
    if (dup2(log_fd, STDERR_FILENO) < 0) {
        fprintf(stderr, "Failed to redirect stderr\n");
        close(log_fd);
        return -1;
    }
    
    close(log_fd);
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);
    
    return 0;
}

/**
 * write_log_header - Write a header entry to the log file
 */
static void write_log_header(void) {
    time_t now;
    struct tm *tm_info;
    char timestamp[64];
    
    time(&now);
    tm_info = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    printf("========================================\n");
    printf("[%s] OPC UA Server Process Starting\n", timestamp);
    printf("[%s] PID: %d\n", timestamp, getpid());
    printf("========================================\n");
    fflush(stdout);
}

// Initialize OpenSSL once at program startup
static void init_openssl(void) {
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
}

// Validate certificate using OpenSSL
static int is_valid_trust_anchor(const char *filepath) {
    FILE *fp = fopen(filepath, "rb");
    if (!fp) return 0;
    
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    if (file_size <= 0) {
        fclose(fp);
        return 0;
    }
    
    unsigned char *data = (unsigned char *)malloc(file_size);
    if (!data) {
        fclose(fp);
        return 0;
    }
    
    size_t read_len = fread(data, 1, file_size, fp);
    fclose(fp);
    
    if (read_len != (size_t)file_size) {
        free(data);
        return 0;
    }
    
    int valid = 0;
    const unsigned char *p = data;
    X509 *cert = d2i_X509(NULL, &p, (long)file_size);
    
    if (cert) {
        if (X509_get_subject_name(cert) && X509_get_issuer_name(cert)) {
            valid = 1;
        }
        X509_free(cert);
    } else {
        // Try PEM format
        BIO *bio = BIO_new_mem_buf(data, (int)file_size);
        if (bio) {
            cert = PEM_read_bio_X509(bio, NULL, NULL, NULL);
            BIO_free(bio);
            
            if (cert) {
                if (X509_get_subject_name(cert) && X509_get_issuer_name(cert)) {
                    valid = 1;
                }
                X509_free(cert);
            }
        }
    }
    
    free(data);
    return valid;
}

// Function to delete a file
static void delete_cert_file(const char *filepath) {
    if (remove(filepath) != 0) {
        fprintf(stderr, "Failed to delete invalid cert: %s (error: %s)\n", 
                filepath, strerror(errno));
    } else {
        printf("Deleted invalid cert: %s\n", filepath);
    }
}

/**
 * load_trustlist_certs - Load valid certificates from trustlist directory
 * (unchanged from original)
 */
static int load_trustlist_certs(UA_ByteString **trustList, size_t *trustListSize) {
    const char *trust_dir = "/etc/ssl/opcua/certs/trustlist/";
    DIR *dir;
    struct dirent *entry;
    struct stat statbuf;
    char filepath[1024];
    UA_ByteString *certs = NULL;
    size_t count = 0;
    
    init_openssl();
    
    dir = opendir(trust_dir);
    if (!dir) {
        fprintf(stderr, "Warning: Cannot open trustlist directory: %s\n", trust_dir);
        *trustList = NULL;
        *trustListSize = 0;
        return 0;
    }
    
    // First pass: count valid certs
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(filepath, sizeof(filepath), "%s%s", trust_dir, entry->d_name);
        
        if (stat(filepath, &statbuf) != 0 || !S_ISREG(statbuf.st_mode)) {
            continue;
        }
        
        if (is_valid_trust_anchor(filepath)) {
            count++;
        } else {
            delete_cert_file(filepath);
        }
    }
    
    // Allocate array for valid certs
    if (count > 0) {
        certs = (UA_ByteString *)UA_malloc(count * sizeof(UA_ByteString));
        if (!certs) {
            fprintf(stderr, "Failed to allocate memory for trustlist\n");
            closedir(dir);
            *trustList = NULL;
            *trustListSize = 0;
            return -1;
        }
        
        for (size_t i = 0; i < count; i++) {
            UA_ByteString_init(&certs[i]);
        }
    }
    
    // Second pass: load valid certs
    rewinddir(dir);
    size_t index = 0;
    
    while ((entry = readdir(dir)) != NULL && index < count) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(filepath, sizeof(filepath), "%s%s", trust_dir, entry->d_name);
        
        if (stat(filepath, &statbuf) != 0 || !S_ISREG(statbuf.st_mode)) {
            continue;
        }
        
        if (!is_valid_trust_anchor(filepath)) {
            delete_cert_file(filepath);
            continue;
        }
        
        FILE *fp = fopen(filepath, "rb");
        if (!fp) {
            fprintf(stderr, "Warning: Cannot open cert file: %s\n", filepath);
            continue;
        }
        
        fseek(fp, 0, SEEK_END);
        long file_size = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        
        if (file_size <= 0) {
            fprintf(stderr, "Warning: Empty cert file: %s\n", filepath);
            fclose(fp);
            delete_cert_file(filepath);
            continue;
        }
        
        certs[index].data = (UA_Byte *)UA_malloc(file_size);
        if (!certs[index].data) {
            fprintf(stderr, "Failed to allocate memory for cert: %s\n", filepath);
            fclose(fp);
            continue;
        }
        
        size_t read_len = fread(certs[index].data, 1, file_size, fp);
        fclose(fp);
        
        if (read_len != (size_t)file_size) {
            fprintf(stderr, "Failed to read complete cert file: %s\n", filepath);
            UA_free(certs[index].data);
            certs[index].data = NULL;
            delete_cert_file(filepath);
            continue;
        }
        
        certs[index].length = (size_t)file_size;
        index++;
    }
    
    closedir(dir);
    
    *trustList = certs;
    *trustListSize = index;
    
    return 0;
}

// Function to check if trustlist directory is empty
static int is_trustlist_directory_empty(void) {
    const char *trust_dir = "/etc/ssl/opcua/certs/trustlist/";
    DIR *dir = opendir(trust_dir);
    
    if (!dir) {
        return 1;
    }
    
    struct dirent *entry;
    int has_files = 0;
    
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        char filepath[1024];
        snprintf(filepath, sizeof(filepath), "%s%s", trust_dir, entry->d_name);
        
        struct stat statbuf;
        if (stat(filepath, &statbuf) == 0 && S_ISREG(statbuf.st_mode)) {
            has_files = 1;
            break;
        }
    }
    
    closedir(dir);
    return !has_files;
}

//******************************************************************************
// Database Functions
//******************************************************************************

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
        
        snprintf(config->cert_file, sizeof(config->cert_file), 
                 "/etc/ssl/opcua/certs/server_cert.der");
        snprintf(config->key_file, sizeof(config->key_file), 
                 "/etc/ssl/opcua/certs/server_key.der");
                 
        int cert_files_exist = (access(config->cert_file, F_OK) == 0 && 
                                access(config->key_file, F_OK) == 0);
        int trustlist_has_certs = !is_trustlist_directory_empty();
        config->cert_available = (cert_files_exist && trustlist_has_certs) ? 1 : 0;        
    } 
    
    mysql_free_result(result);
    mysql_close(conn);
    return 0;
}

/**
 * load_channel_configs - Load analog channel configurations from database
 * 
 * This function retrieves configuration for up to 4 analog channels from the
 * opcua_server_channels table and joins with analog_input on matching id (1-4).
 */
int load_channel_configs(channel_config_t *channels) {
    MYSQL *conn = db_connect();
    if (!conn) {
        return -1;
    }
    
    // Join on analog_input.id = channel_number (both 1-based)
    const char *query = "SELECT c.channel_number, c.channel_name, c.node_id, c.data_type, "
                        "COALESCE(a.decimal_value, 0.0) as current_value, "
                        "COALESCE(a.pair, 0) as pair, "
                        "c.description "
                        "FROM opcua_server_channels c "
                        "LEFT JOIN analog_input a ON a.id = c.channel_number "
                        "WHERE c.channel_number BETWEEN 1 AND 4 "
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
    for (int i = 0; i < 4; i++) {
        channels[i].channel_number = i + 1;
        snprintf(channels[i].channel_name, sizeof(channels[i].channel_name), "AI%d", i+1);
        snprintf(channels[i].node_id, sizeof(channels[i].node_id), "ns=2;s=AI%d", i+1);
        snprintf(channels[i].data_type, sizeof(channels[i].data_type), "Double");
        channels[i].current_value = 0.0;
        channels[i].default_value = 0.0;
        channels[i].pair = 0;
        snprintf(channels[i].description, sizeof(channels[i].description), "Analog Input %d", i+1);
    }
    
    // Override with DB values
    int num_rows = mysql_num_rows(result);
    
    for (int i = 0; i < num_rows && i < 4; i++) {
        MYSQL_ROW row = mysql_fetch_row(result);
        if (row) {
            int ch = (row[0] ? atoi(row[0]) : i+1) - 1;  // convert 1-based to 0-based index
            if (ch >= 0 && ch < 4) {
                if (row[1]) snprintf(channels[ch].channel_name, sizeof(channels[ch].channel_name), "%s", row[1]);
                if (row[2]) snprintf(channels[ch].node_id, sizeof(channels[ch].node_id), "%s", row[2]);
                if (row[3]) snprintf(channels[ch].data_type, sizeof(channels[ch].data_type), "%s", row[3]);
                channels[ch].current_value = (row[4] ? atof(row[4]) : 0.0);
                channels[ch].default_value = channels[ch].current_value;
                channels[ch].pair = (row[5] ? atoi(row[5]) : 0);
                if (row[6]) snprintf(channels[ch].description, sizeof(channels[ch].description), "%s", row[6]);
                
                dbg_printf("load_channel_configs: Channel %d: name=%s, node=%s, type=%s, pair=%d, value=%.3f\n",
                           ch+1, channels[ch].channel_name, channels[ch].node_id, 
                           channels[ch].data_type, channels[ch].pair, channels[ch].current_value);
            }
        }
    }
    
    mysql_free_result(result);
    mysql_close(conn);
    dbg_printf("load_channel_configs: Completed\n");
    return 0;
}

/**
 * update_channel_value - Update the analog value in the database
 */
int update_channel_value(int channel_number, double new_value) {
    MYSQL *conn = db_connect();
    if (!conn) {
        return -1;
    }
    
    char query[512];
    snprintf(query, sizeof(query), "UPDATE analog_input SET decimal_value = %.6f WHERE id = %d", 
             new_value, channel_number);
    
    if (mysql_query(conn, query)) {
        mysql_close(conn);
        return -1;
    }
    
    mysql_close(conn);
    dbg_printf("update_channel_value: Channel %d updated to %.3f\n", channel_number, new_value);
    return 0;
}

/**
 * update_client_online - Record client connection in database (unchanged)
 */
static void update_client_online(const char *client_application) {
    if (!client_application) return;
    MYSQL *conn = db_connect();
    if (!conn) return;

    char query[1024], esc_app[256];
    mysql_real_escape_string(conn, esc_app, client_application, strlen(client_application));

    snprintf(query, sizeof(query),
             "INSERT INTO opcua_client_connections (client_application, status, first_seen, last_seen) "
             "VALUES ('%s', 'online', NOW(), NOW()) "
             "ON DUPLICATE KEY UPDATE status = 'online', last_seen = NOW()",
             esc_app);

    if (mysql_query(conn, query)) {
        dbg_printf("DB online update failed: %s\n", mysql_error(conn));
    }
    mysql_close(conn);
}

/**
 * update_client_offline - Record client disconnection in database (unchanged)
 */
static void update_client_offline(const char *client_application) {
    if (!client_application) return;
    MYSQL *conn = db_connect();
    if (!conn) return;

    char query[512], esc_app[256];
    mysql_real_escape_string(conn, esc_app, client_application, strlen(client_application));
    snprintf(query, sizeof(query),
             "UPDATE opcua_client_connections SET status = 'offline' WHERE client_application = '%s'",
             esc_app);

    if (mysql_query(conn, query)) {
        dbg_printf("DB offline update failed: %s\n", mysql_error(conn));
    }
    mysql_close(conn);
}

// static void update_opcua_bitmask(int online_count) {
//     MYSQL *conn = db_connect();
//     if (!conn) return;
// 
//     int opcua_bit = (online_count > 0) ? 1 : 0;
// 
//     char query[256];
//     snprintf(query, sizeof(query),
//              "UPDATE connection_status SET opcua_bitmask = %d WHERE id = 1",
//              opcua_bit);
// 
//     mysql_query(conn, query);
//     mysql_close(conn);
// }

static void update_opcua_bitmask(int online_count) {
    MYSQL *conn = db_connect();
    if (!conn) {
        dbg_printf("❌ update_opcua_bitmask: db_connect() failed!\n");
        return;
    }

    int opcua_bit = (online_count > 0) ? 1 : 0;
    
    dbg_printf("📊 update_opcua_bitmask: online_count=%d, opcua_bit=%d (thread: %lu)\n", 
               online_count, opcua_bit, pthread_self());

    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE connection_status SET opcua_bitmask = %d WHERE id = 1",
             opcua_bit);

    if (mysql_query(conn, query) != 0) {
        dbg_printf("❌ MySQL error: %s\n", mysql_error(conn));
    } else {
        dbg_printf("✅ Updated opcua_bitmask to %d (affected rows: %lu)\n", 
                   opcua_bit, mysql_affected_rows(conn));
    }
    
    mysql_close(conn);
}

static void reset_client_connections(void) {
    MYSQL *conn = db_connect();
    if (!conn) return;
    
    //const char *query = "UPDATE opcua_client_connections SET status = 'offline' WHERE status = 'online'";
    //if (mysql_query(conn, query)) {
    //    dbg_printf("Failed to mark dead clients offline: %s\n", mysql_error(conn));
    //} else {
    //    dbg_printf("Marked all previous clients as offline on startup\n");
    //}
    
    // Wipe all rows: none can be valid at this point in the process lifetime.
    const char *truncate_query = "TRUNCATE TABLE opcua_client_connections";
    if (mysql_query(conn, truncate_query)) {
        dbg_printf("Failed to clear opcua_client_connections: %s\n",
                   mysql_error(conn));
    } else {
        dbg_printf("Cleared stale client records from opcua_client_connections\n");
    }
    
    const char *bitmask_query = "UPDATE connection_status SET opcua_bitmask = 0 WHERE id = 1";
    mysql_query(conn, bitmask_query);
    
    mysql_close(conn);
}

#if 0
static void mark_dead_clients_offline(void) {
    MYSQL *conn = db_connect();
    if (!conn) return;
    
    const char *query = "UPDATE opcua_client_connections SET status = 'offline' WHERE status = 'online'";
    if (mysql_query(conn, query)) {
        dbg_printf("Failed to mark dead clients offline: %s\n", mysql_error(conn));
    } else {
        dbg_printf("Marked all previous clients as offline on startup\n");
    }
    
    query = "UPDATE connection_status SET opcua_bitmask = 0 WHERE id = 1";
    mysql_query(conn, query);
    
    mysql_close(conn);
}
#endif



//******************************************************************************
// Data Type Helper Functions
//******************************************************************************

static const UA_DataType* get_data_type(const char* data_type_str) {
    if (strcmp(data_type_str, "Boolean") == 0) {
        return &UA_TYPES[UA_TYPES_BOOLEAN];
    } else if (strcmp(data_type_str, "Byte") == 0) {
        return &UA_TYPES[UA_TYPES_BYTE];
    } else if (strcmp(data_type_str, "UInt16") == 0) {
        return &UA_TYPES[UA_TYPES_UINT16];
    } else if (strcmp(data_type_str, "UInt32") == 0) {
        return &UA_TYPES[UA_TYPES_UINT32];
    } else if (strcmp(data_type_str, "UInt64") == 0) {
        return &UA_TYPES[UA_TYPES_UINT64];
    } else if (strcmp(data_type_str, "Float") == 0) {
        return &UA_TYPES[UA_TYPES_FLOAT];
    } else if (strcmp(data_type_str, "Double") == 0) {
        return &UA_TYPES[UA_TYPES_DOUBLE];
    } else if (strcmp(data_type_str, "String") == 0) {
        return &UA_TYPES[UA_TYPES_STRING];
    }
    return &UA_TYPES[UA_TYPES_DOUBLE];  // default to Double
}

static void set_variant_value(UA_Variant *variant, double value, const char* data_type_str) {
    UA_Variant_clear(variant);

    if(strcmp(data_type_str, "Boolean") == 0) {
        UA_Boolean val = (value != 0.0);
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_BOOLEAN]);
    }
    else if(strcmp(data_type_str, "Byte") == 0) {
        UA_Byte val = (UA_Byte)value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_BYTE]);
    }
    else if(strcmp(data_type_str, "UInt16") == 0) {
        UA_UInt16 val = (UA_UInt16)value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_UINT16]);
    }
    else if(strcmp(data_type_str, "UInt32") == 0) {
        UA_UInt32 val = (UA_UInt32)value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_UINT32]);
    }
    else if(strcmp(data_type_str, "UInt64") == 0) {
        UA_UInt64 val = (UA_UInt64)value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_UINT64]);
    }
    else if(strcmp(data_type_str, "Float") == 0) {
        UA_Float val = (UA_Float)value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_FLOAT]);
    }
    else if(strcmp(data_type_str, "Double") == 0) {
        UA_Double val = value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_DOUBLE]);
    }
    else if(strcmp(data_type_str, "String") == 0) {
        char str_value[64];
        snprintf(str_value, sizeof(str_value), "%.3f", value);
        UA_String val = UA_STRING_ALLOC(str_value);
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_STRING]);
        UA_String_clear(&val);
    }
    else {
        UA_Double val = value;
        UA_Variant_setScalarCopy(variant, &val, &UA_TYPES[UA_TYPES_DOUBLE]);
    }
}

//******************************************************************************
// OPC UA Callbacks
//******************************************************************************
/**
 * @brief OPC UA server read callback for a custom channel variable.
 *
 * This function is registered as the read callback for a variable node representing
 * a channel in the server's address space. It retrieves the current value and
 * data type of the specified channel from a shared global array, constructs a
 * `UA_DataValue` with the appropriate variant, and sets the server timestamp.
 *
 * The callback is invoked by the server whenever a client performs a read request
 * targeting this variable node. It must fill the `dataValue` structure with the
 * current value, metadata, and status code.
 *
 * @param server             The OPC UA server instance (unused in this implementation).
 * @param sessionId          The ID of the session making the request (unused).
 * @param sessionContext     The session context (unused).
 * @param nodeId             The node ID of the variable being read (unused, as
 *                           the nodeContext identifies the channel).
 * @param nodeContext        User-defined context attached to the node. Must be a
 *                           pointer to an `int` that holds the index of the channel
 *                           in the global `g_channels` array. The caller must ensure
 *                           this pointer is valid and the index is within bounds.
 * @param includeSourceTimeStamp   Flag indicating whether the source timestamp
 *                                 should be included (unused; only server timestamp
 *                                 is provided).
 * @param range              Numeric range for array indexing (unused; this implementation
 *                           does not support partial reads of arrays).
 * @param dataValue          Output parameter that must be filled with the current
 *                           value, status code, and timestamps. The function sets
 *                           `hasValue`, `hasServerTimestamp`, and populates the
 *                           variant with the channel's current value and data type.
 *
 * @return UA_STATUSCODE_GOOD on successful read, or an appropriate error code
 *         if the read fails (though this implementation always returns GOOD).
 *
 * @note Thread safety:
 *       - The global `g_mutex` is used to protect access to `g_channels` while
 *         reading the current value and data type. The mutex is locked only
 *         for the minimal duration needed to copy the scalar value and type string.
 *       - The `dataValue` is filled after releasing the lock, so the timestamp
 *         is set outside the critical section.
 *
 * @pre `nodeContext` must be a valid pointer to an integer channel index.
 * @pre The global arrays `g_channels` and `g_mutex` must be properly initialized
 *      before any read callbacks occur.
 * @pre `set_variant_value` must be a function that correctly converts the given
 *      value and type string into a `UA_Variant` stored in `dataValue->value`.
 *
 * @warning The function does not validate the channel index; accessing an out-of-bounds
 *          index would lead to undefined behavior. The server must ensure the
 *          nodeContext corresponds to a valid channel.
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
    
    pthread_mutex_lock(&g_mutex);
    double value = g_channels[channel_index].current_value;
    const char* data_type = g_channels[channel_index].data_type;
    pthread_mutex_unlock(&g_mutex);
    
    set_variant_value(&dataValue->value, value, data_type);
    dataValue->hasValue = true;
    dataValue->hasServerTimestamp = true;
    dataValue->serverTimestamp = UA_DateTime_now();
    
    return UA_STATUSCODE_GOOD;
}

UA_NodeId parse_node_id_from_string(const char *str, UA_UInt16 default_ns) {
    UA_NodeId nodeId = UA_NODEID_NULL;
    
    if (!str || !str[0]) return nodeId;
    
    int ns = default_ns;
    char type = 's';
    char identifier[256] = {0};
    
    if (sscanf(str, "ns=%d;%c=%255s", &ns, &type, identifier) >= 2) {
        // Successfully parsed
    } else {
        type = 's';
        strncpy(identifier, str, sizeof(identifier)-1);
    }
    
    nodeId.namespaceIndex = (UA_UInt16)ns;
    
    if (type == 's') {
        nodeId.identifierType = UA_NODEIDTYPE_STRING;
        nodeId.identifier.string = UA_STRING_ALLOC(identifier);
        if (!nodeId.identifier.string.data) {
            return UA_NODEID_NULL;
        }
    } else if (type == 'i') {
        nodeId.identifierType = UA_NODEIDTYPE_NUMERIC;
        nodeId.identifier.numeric = (UA_UInt32)atoi(identifier);
    } else {
        return UA_NODEID_NULL;
    }
    
    return nodeId;
}

static UA_UInt16 g_channelNamespace = 0;

static void add_channel_variables(UA_Server *server, channel_config_t *channels) {
    dbg_printf("add_channel_variables: Adding analog variables\n");
    
    if (g_channelNamespace == 0) {
        g_channelNamespace = UA_Server_addNamespace(server, g_server_config.server_url);
        dbg_printf("Added channel namespace with index %d\n", g_channelNamespace);
    }
    
    UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
    
    for (int i = 0; i < 4; i++) {
        // Only add if pair == 1
        if (channels[i].pair != 1) {
            dbg_printf("Skipping channel %d (pair=0)\n", i+1);
            continue;
        }
        
        UA_NodeId nodeId = parse_node_id_from_string(channels[i].node_id, g_channelNamespace);
        if (UA_NodeId_isNull(&nodeId)) {
            dbg_printf("Error: Failed to parse node ID for channel %d\n", i+1);
            continue;
        }
        
        UA_VariableAttributes attr = UA_VariableAttributes_default;
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en-US", channels[i].channel_name);
        attr.accessLevel = UA_ACCESSLEVELMASK_READ;
        
        const UA_DataType* data_type = get_data_type(channels[i].data_type);
        set_variant_value(&attr.value, channels[i].default_value, channels[i].data_type);
        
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
                                            
        UA_String_clear(&nodeId.identifier.string);  
        
        if(ret == UA_STATUSCODE_GOOD) {       
            dbg_printf("  ✓ Added OPC UA variable for analog channel %d: %s (type: %s)\n", 
                   i+1, channels[i].node_id, channels[i].data_type);
        }
        else {
            dbg_printf("✗ Failed: %s\n", UA_StatusCode_name(ret));
            UA_free(context);
        }
    }
}

//******************************************************************************
// Security Helper Functions (unchanged)
//******************************************************************************

static const char* get_security_policy_uri(const char* policy) {
    if (strcmp(policy, "None") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#None";
    } else if (strcmp(policy, "Basic256Sha256") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Basic256Sha256";
    } else if (strcmp(policy, "Aes128_Sha256_RsaOaep") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Aes128_Sha256_RsaOaep";
    } else if (strcmp(policy, "Aes256_Sha256_RsaPss") == 0) {
        return "http://opcfoundation.org/UA/SecurityPolicy#Aes256_Sha256_RsaPss";
    }
    return "http://opcfoundation.org/UA/SecurityPolicy#None";
}

static UA_MessageSecurityMode get_security_mode(const char* mode) {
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

    const char* security_policy = config->security_policy;
    const char* security_mode   = config->security_mode;
    const char* auth_type       = config->auth_type;
    const char* username        = config->username;
    const char* password        = config->password;
    const char* server_endpoint = config->server_endpoint;
    const char* server_name     = config->server_name;
    const char* server_uri      = config->server_url;
    int cert_available          = config->cert_available;
    
    UA_UInt16 port = 4840;
    const char *colon = strrchr(server_endpoint, ':');
    if (colon) {
        port = (UA_UInt16)atoi(colon + 1);
    }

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

    UA_ByteString certificate   = UA_BYTESTRING_NULL;
    UA_ByteString privateKey    = UA_BYTESTRING_NULL;
    UA_StatusCode retval        = UA_STATUSCODE_GOOD;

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
    
    const char* expected_policy_uri = get_security_policy_uri(security_policy);
    UA_MessageSecurityMode expected_mode = get_security_mode(security_mode);
    
    UA_ByteString *trustList = NULL;
    size_t trustListSize = 0;
    
    if (cert_available && strcmp(security_policy, "None") != 0) {
        if (load_trustlist_certs(&trustList, &trustListSize) != 0) {
            dbg_printf("Warning: Failed to load trustlist certificates\n");
        } else {
            dbg_printf("Loaded %zu certificate(s) from trustlist directory\n", trustListSize);
            
            if (trustListSize == 0) {
                dbg_printf("No certificates found in trustlist. Falling back to None.\n");
                security_policy = "None";
                strcpy(config->security_policy, "None");
                security_mode = "None";
                strcpy(config->security_mode, "None");
                
                UA_ByteString_clear(&certificate);
                UA_ByteString_clear(&privateKey);
            }
        }
    }
    
    const UA_ByteString *issuerList = NULL;
    size_t issuerListSize = 0;

    retval = UA_ServerConfig_setDefaultWithSecurityPolicies(
        server_config,
        port,
        &certificate,
        &privateKey,
        trustList, trustListSize,
        issuerList, issuerListSize,
        NULL, 0
    );
    
    if (retval == UA_STATUSCODE_GOOD) {
        UA_ByteString_clear(&certificate);
        UA_ByteString_clear(&privateKey);
    }

    if (retval != UA_STATUSCODE_GOOD) {
        dbg_printf("ERROR: UA_ServerConfig_setDefaultWithSecurityPolicies failed: %s\n", UA_StatusCode_name(retval));
        return;
    }

    UA_String_clear(&server_config->applicationDescription.applicationName.text);
    server_config->applicationDescription.applicationName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)server_name);
    
    UA_String_clear(&server_config->applicationDescription.applicationUri);
    server_config->applicationDescription.applicationUri = UA_STRING_ALLOC(server_uri);

    // Filter endpoints to match requested security
    size_t new_size = 0;
    UA_EndpointDescription *new_endpoints = NULL;

    for (size_t i = 0; i < server_config->endpointsSize; i++) {
        UA_EndpointDescription *ep = &server_config->endpoints[i];
        
        UA_String expected_policy_string = UA_STRING_ALLOC(expected_policy_uri);
        int policy_match = UA_String_equal(&ep->securityPolicyUri, &expected_policy_string);
        UA_String_clear(&expected_policy_string);
        
        int mode_match = (ep->securityMode == expected_mode);

        if (policy_match && mode_match) {
            UA_EndpointDescription *new_ep = 
                (UA_EndpointDescription*)UA_realloc(new_endpoints, 
                                                     (new_size + 1) * sizeof(UA_EndpointDescription));
            if (!new_ep) {
                dbg_printf("ERROR: Memory allocation failed.\n");
                return;
            }
            new_endpoints = new_ep;
            UA_EndpointDescription_init(&new_endpoints[new_size]);
            UA_EndpointDescription_copy(ep, &new_endpoints[new_size]);
            new_size++;
        }
    }

    if (new_size == 0) {
        dbg_printf("❌ ERROR: No matching endpoint found! Keeping all endpoints as fallback.\n");
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_String_clear(&server_config->endpoints[i].endpointUrl);
            server_config->endpoints[i].endpointUrl = UA_STRING_ALLOC(server_endpoint);
        }
    } else {
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_EndpointDescription_clear(&server_config->endpoints[i]);
        }
        UA_free(server_config->endpoints);
        
        server_config->endpoints = new_endpoints;
        server_config->endpointsSize = new_size;

        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_String_clear(&server_config->endpoints[i].endpointUrl);
            server_config->endpoints[i].endpointUrl = UA_STRING_ALLOC(server_endpoint);
        }
    }

    server_config->maxSessionTimeout = config->timeout_ms > 0 ? config->timeout_ms : 3600000;

    server_config->accessControl.clear(&server_config->accessControl);
    
    if (strcmp(auth_type, "UserName") == 0) {
        UA_UsernamePasswordLogin login;
        memset(&login, 0, sizeof(UA_UsernamePasswordLogin));
        login.username = UA_STRING_ALLOC(username);
        login.password = UA_STRING_ALLOC(password);
        
        if (strcmp(security_mode, "None") != 0) {
            UA_String userTokenPolicy =  UA_STRING((char *)expected_policy_uri);    
            retval = UA_AccessControl_default(server_config, false, &userTokenPolicy, 1, &login);
        }
        else {
            retval = UA_AccessControl_default(server_config, false, NULL, 1, &login);    
        }
        
        UA_String_clear(&login.username);
        UA_String_clear(&login.password);
    } else {
        retval = UA_AccessControl_default(server_config, true, NULL, 0, NULL);
    }

    if (retval != UA_STATUSCODE_GOOD) {
        dbg_printf("ERROR: Failed to set access control: %s\n", UA_StatusCode_name(retval));
    }

    for (size_t i = 0; i < server_config->endpointsSize; i++) {
        for (size_t j = 0; j < server_config->endpoints[i].userIdentityTokensSize; j++) {
            UA_UserTokenPolicy_clear(&server_config->endpoints[i].userIdentityTokens[j]);
        }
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

//******************************************************************************
// Client Health Monitoring Functions (unchanged)
//******************************************************************************

static char* get_client_application_name(UA_Server *server, const UA_NodeId *sessionId) {
    UA_QualifiedName key = UA_QUALIFIEDNAME(0, (char*)"clientDescription");
    UA_Variant value;
    UA_Variant_init(&value);
    UA_StatusCode ret = UA_Server_getSessionAttributeCopy(server, sessionId, key, &value);
    if (ret != UA_STATUSCODE_GOOD || !UA_Variant_isScalar(&value))
        return NULL;

    UA_ApplicationDescription *appDesc = (UA_ApplicationDescription*)value.data;
    if (!appDesc || appDesc->applicationName.text.length == 0) {
        UA_Variant_clear(&value);
        return NULL;
    }

    UA_LocalizedText *text = &appDesc->applicationName;
    char *name = (char*)UA_malloc(text->text.length + 1);
    if (name) {
        memcpy(name, text->text.data, text->text.length);
        name[text->text.length] = '\0';
    }
    UA_Variant_clear(&value);
    return name;
}

static void sessionClosed(UA_Server *server, UA_AccessControl *ac,
                          const UA_NodeId *sessionId, void *sessionContext) {
    if (original_closeSession)
        original_closeSession(server, ac, sessionId, sessionContext);
    
    // Find and cleanup client entry
    pthread_mutex_lock(&g_clients_mutex);
    
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (g_clients[i].is_active && 
            UA_NodeId_equal(sessionId, &g_clients[i].sessionId)) {
            
            char *appName = g_clients[i].client_application;
            
            if (appName) {
                update_client_offline(appName);
                UA_free(appName);
            }
            
            UA_NodeId_clear(&g_clients[i].sessionId);
            g_clients[i].is_active = 0;
            g_clients[i].health_check_failures = 0;
            
            dbg_printf("❌ Client disconnected: %s\n", appName ? appName : "unknown");
            break;
        }
    }
    
    pthread_mutex_unlock(&g_clients_mutex);
    
    pthread_mutex_lock(&g_count_mutex);
    if (g_client_count > 0) g_client_count--;
    pthread_mutex_unlock(&g_count_mutex);
    update_opcua_bitmask(g_client_count);
    
    if (sessionContext) {
        session_context_t *ctx = (session_context_t*)sessionContext;
        if (ctx->client_application) {
            UA_free(ctx->client_application);
        }
        UA_free(ctx);
    }
}

static UA_StatusCode sessionActivated(UA_Server *server, UA_AccessControl *ac,
                                      const UA_EndpointDescription *endpointDescription,
                                      const UA_ByteString *secureChannelRemoteCertificate,
                                      const UA_NodeId *sessionId,
                                      const UA_ExtensionObject *userIdentityToken,
                                      void **sessionContext) {
    
    UA_StatusCode ret = original_activateSession(server, ac, endpointDescription,
                                                   secureChannelRemoteCertificate,
                                                   sessionId, userIdentityToken,
                                                   sessionContext);
    if (ret != UA_STATUSCODE_GOOD)
        return ret;

    char *appName = get_client_application_name(server, sessionId);
    if (!appName) {
        dbg_printf("Warning: No client application name; using placeholder\n");
        appName = (char*)UA_malloc(strlen("unknown_client") + 1);
        if (appName) {
            strcpy(appName, "unknown_client");
        } else {
            // If we can't allocate memory, use a static string
            appName = (char*)"unknown_client";
        }
    }

    pthread_mutex_lock(&g_clients_mutex);
    
    // Find empty slot
    int slot = -1;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!g_clients[i].is_active) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        dbg_printf("ERROR: Maximum clients reached\n");
        pthread_mutex_unlock(&g_clients_mutex);
        if (appName && appName != (char*)"unknown_client") {
            UA_free(appName);
        }
        return ret;
    }
    
    // Clean up existing entry if any
    if (g_clients[slot].client_application) {
        UA_free(g_clients[slot].client_application);
    }
    
    // Copy application name
    if (appName == (char*)"unknown_client") {
        // Use static string - allocate a copy
        g_clients[slot].client_application = (char*)UA_malloc(strlen("unknown_client") + 1);
        if (g_clients[slot].client_application) {
            strcpy(g_clients[slot].client_application, "unknown_client");
        }
    } else {
        g_clients[slot].client_application = appName;
    }
    
    UA_NodeId_copy(sessionId, &g_clients[slot].sessionId);
    g_clients[slot].lastActivity = UA_DateTime_now();
    g_clients[slot].is_active = 1;
    g_clients[slot].health_check_failures = 0;
    
    pthread_mutex_unlock(&g_clients_mutex);
    
    if (g_clients[slot].client_application) {
        update_client_online(g_clients[slot].client_application);
    }
    
    pthread_mutex_lock(&g_count_mutex);
    g_client_count++;
    pthread_mutex_unlock(&g_count_mutex);
    update_opcua_bitmask(g_client_count);
    
    dbg_printf("✅ Client connected: %s (Total: %d)\n", 
               g_clients[slot].client_application ? g_clients[slot].client_application : "unknown", 
               g_client_count);
    
    session_context_t *ctx = (session_context_t*)UA_malloc(sizeof(session_context_t));
    if (ctx) {
        ctx->client_application = g_clients[slot].client_application;
        ctx->session_id = NULL;
        ctx->username = NULL;
        *sessionContext = ctx;
    }
    
    return ret;
}

static void check_client_alive(UA_Server *server, int client_index) {
    UA_StatusCode ret;
    UA_NodeId sessionId = g_clients[client_index].sessionId;
    
    // Check if we can get session attributes - this verifies session is alive
    UA_QualifiedName key = UA_QUALIFIEDNAME(0, (char*)"clientDescription");
    UA_Variant value;
    UA_Variant_init(&value);
    
    ret = UA_Server_getSessionAttributeCopy(server, &sessionId, key, &value);
    
    if (ret == UA_STATUSCODE_GOOD) {
        // Session still alive
        UA_Variant_clear(&value);
        g_clients[client_index].health_check_failures = 0;
        g_clients[client_index].lastActivity = UA_DateTime_now();
    } else if (ret == UA_STATUSCODE_BADSESSIONIDINVALID || 
               ret == UA_STATUSCODE_BADSESSIONNOTACTIVATED) {
        // Session is dead - cleanup
        dbg_printf("⚠️ Client session timeout detected: %s\n", 
                   g_clients[client_index].client_application);
        
        g_clients[client_index].health_check_failures++;
        
        if (g_clients[client_index].health_check_failures >= MAX_HEALTH_FAILURES) {
            // Client is considered dead
            char *appName = g_clients[client_index].client_application;
            
            if (appName) {
                update_client_offline(appName);
                dbg_printf("💀 Client marked offline due to inactivity: %s\n", appName);
                UA_free(appName);
            }
            
            UA_NodeId_clear(&g_clients[client_index].sessionId);
            g_clients[client_index].is_active = 0;
            g_clients[client_index].health_check_failures = 0;
            
            pthread_mutex_lock(&g_count_mutex);
            if (g_client_count > 0) g_client_count--;
            pthread_mutex_unlock(&g_count_mutex);
            update_opcua_bitmask(g_client_count);
        }
    }
}

void* health_check_thread(void *arg) {
    UA_Server *server = (UA_Server*)arg;
    dbg_printf("Health check thread started\n");
    
    while (g_running && g_health_check_running) {
        usleep(HEALTH_CHECK_INTERVAL_MS * 1000);
        
        if (!g_running) break;
        
        pthread_mutex_lock(&g_clients_mutex);
        
        int active_clients = 0;
        UA_DateTime now = UA_DateTime_now();
        
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (g_clients[i].is_active) {
                active_clients++;
                
                // Check inactivity timeout
                UA_Double diff_ms = (UA_Double)(now - g_clients[i].lastActivity) / 10000.0;
                
                if (diff_ms > SESSION_TIMEOUT_MS) {
                    dbg_printf("⏰ Client session timed out: %s (inactive for %.0f ms)\n",
                               g_clients[i].client_application ? g_clients[i].client_application : "unknown",
                               diff_ms);
                    
                    // Force cleanup
                    char *appName = g_clients[i].client_application;
                    if (appName) {
                        update_client_offline(appName);
                        UA_free(appName);
                    }
                    UA_NodeId_clear(&g_clients[i].sessionId);
                    g_clients[i].is_active = 0;
                    g_clients[i].health_check_failures = 0;
                    
                    pthread_mutex_lock(&g_count_mutex);
                    if (g_client_count > 0) g_client_count--;
                    pthread_mutex_unlock(&g_count_mutex);
                    update_opcua_bitmask(g_client_count);
                } else {
                    // Verify responsiveness
                    check_client_alive(server, i);
                }
            }
        }
        
        pthread_mutex_unlock(&g_clients_mutex);
        
        if (active_clients > 0) {
            dbg_printf("📊 Health check: %d active clients\n", active_clients);
        }
    }
    
    dbg_printf("Health check thread exiting\n");
    return NULL;
}

//******************************************************************************
// Analog Monitor Thread
//******************************************************************************

/**
 * analog_monitor_thread - Thread that periodically reads analog values from database
 * 
 * This thread reads the `analog_input` table (id=1..4) at the configured scan interval
 * and updates the OPC UA variables when values change. Only channels with pair=1 are updated.
 */
#if 0 
void* analog_monitor_thread(void *arg) {
    UA_Server *server = (UA_Server*)arg;
    dbg_printf("Analog monitor thread started (scan interval: %d ms)\n", g_server_config.scan_interval_ms);
    
    while (g_running) {
        MYSQL *conn = db_connect();
        if (!conn) {
            dbg_printf("Failed to connect to DB for analog read\n");
            usleep(g_server_config.scan_interval_ms * 1000);
            continue;
        }
        
        // Read all analog values (id 1..4)
        if (mysql_query(conn, "SELECT id, decimal_value FROM analog_input ORDER BY id")) {
            dbg_printf("Failed to query analog_input: %s\n", mysql_error(conn));
            mysql_close(conn);
            usleep(g_server_config.scan_interval_ms * 1000);
            continue;
        }
        
        MYSQL_RES *result = mysql_store_result(conn);
        if (!result) {
            dbg_printf("No result from analog_input query\n");
            mysql_close(conn);
            usleep(g_server_config.scan_interval_ms * 1000);
            continue;
        }
        
        int rows = mysql_num_rows(result);
        for (int i = 0; i < rows && i < 4; i++) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (!row) break;
            
            int id = atoi(row[0]);          // 1..4
            double new_value = atof(row[1]);
            int ch = id - 1;                // convert to 0-based index
            
            if (ch >= 0 && ch < 4) {
                pthread_mutex_lock(&g_mutex);
                // Only update if pair == 1 (channel is active in OPC UA)
                if (g_channels[ch].pair == 1 && g_channels[ch].current_value != new_value) {
                    g_channels[ch].current_value = new_value;
                    pthread_mutex_unlock(&g_mutex);
                    
                    dbg_printf("Analog channel %d changed to %.3f\n", ch+1, new_value);
                    
                    // Update OPC UA variable
                    UA_NodeId nodeId;
                    UA_NodeId_init(&nodeId);
                    nodeId.namespaceIndex = 1;  // Assuming namespace index 1
                    nodeId.identifierType = UA_NODEIDTYPE_STRING;
                    nodeId.identifier.string = UA_STRING_ALLOC(g_channels[ch].node_id);
                    
                    UA_Variant variant;
                    UA_Variant_init(&variant);
                    set_variant_value(&variant, new_value, g_channels[ch].data_type);
                    
                    UA_Server_writeValue(server, nodeId, variant);
                    UA_NodeId_clear(&nodeId);
                    
                    // Optionally update database (if write-back is needed)
                    // update_channel_value(ch+1, new_value);
                } else {
                    pthread_mutex_unlock(&g_mutex);
                }
            }
        }
        
        mysql_free_result(result);
        mysql_close(conn);
        
        usleep(g_server_config.scan_interval_ms * 1000);
    }
    
    dbg_printf("Analog monitor thread exiting\n");
    return NULL;
}
#endif

void* analog_monitor_thread(void *arg) {
    UA_Server *server = (UA_Server*)arg;
    dbg_printf("Analog monitor thread started (scan interval: %d ms)\n", g_server_config.scan_interval_ms);
    
    // Initialize last_published_values array to track previous published values
    static double last_published_values[4] = {0.0, 0.0, 0.0, 0.0};
    static bool first_run[4] = {true, true, true, true};
    
    while (g_running) {
        MYSQL *conn = db_connect();
        if (!conn) {
            dbg_printf("Failed to connect to DB for analog read\n");
            usleep(g_server_config.scan_interval_ms * 1000);
            continue;
        }
        
        // Read all analog values (id 1..4)
        if (mysql_query(conn, "SELECT id, decimal_value FROM analog_input ORDER BY id LIMIT 4")) {
            dbg_printf("Failed to query analog_input: %s\n", mysql_error(conn));
            mysql_close(conn);
            usleep(g_server_config.scan_interval_ms * 1000);
            continue;
        }
        
        MYSQL_RES *result = mysql_store_result(conn);
        if (!result) {
            dbg_printf("No result from analog_input query\n");
            mysql_close(conn);
            usleep(g_server_config.scan_interval_ms * 1000);
            continue;
        }
        
        int rows = mysql_num_rows(result);
        for (int i = 0; i < rows && i < 4; i++) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (!row) break;
            
            int id = atoi(row[0]);          // 1..4
            double new_value = atof(row[1]);
            int ch = id - 1;                // convert to 0-based index
            
            if (ch >= 0 && ch < 4) {
                pthread_mutex_lock(&g_mutex);
                // Only update if pair == 1 (channel is active in OPC UA)
                if (g_channels[ch].pair == 1) {
                    double value_to_publish;
                    
                    // Check if this is first run
                    if (first_run[ch]) {
                        value_to_publish = new_value;
                        last_published_values[ch] = new_value;
                        first_run[ch] = false;
                    }
                    // Check if difference > 0.1
                    else if (fabs(new_value - last_published_values[ch]) > 0.1) {
                        value_to_publish = new_value;
                        last_published_values[ch] = new_value;
                    }
                    else {
                        // Use last published value (sticky)
                        value_to_publish = last_published_values[ch];
                    }
                    
                    // Apply rounding for integer types
                    const char* data_type = g_channels[ch].data_type;
                    //double rounded_value = value_to_publish;
                    
                    if (strcmp(data_type, "Byte") == 0 ||
                        strcmp(data_type, "UInt16") == 0 ||
                        strcmp(data_type, "UInt32") == 0 ||
                        strcmp(data_type, "UInt64") == 0) {
                        // Round to nearest integer using lround()
                        value_to_publish = (double)lround(value_to_publish);
                    }
                    
                    g_channels[ch].current_value = value_to_publish;
                    
                    pthread_mutex_unlock(&g_mutex);
                    
                    // Update OPC UA variable
                    UA_NodeId nodeId;
                    UA_NodeId_init(&nodeId);
                    nodeId.namespaceIndex = 1;  // Assuming namespace index 1
                    nodeId.identifierType = UA_NODEIDTYPE_STRING;
                    nodeId.identifier.string = UA_STRING_ALLOC(g_channels[ch].node_id);
                    
                    UA_Variant variant;
                    UA_Variant_init(&variant);
                    set_variant_value(&variant, value_to_publish, g_channels[ch].data_type);
                    
                    UA_Server_writeValue(server, nodeId, variant);
                    UA_NodeId_clear(&nodeId);
                } else {
                    pthread_mutex_unlock(&g_mutex);
                }
            }
        }
        
        mysql_free_result(result);
        mysql_close(conn);
        
        usleep(g_server_config.scan_interval_ms * 1000);
    }
    
    dbg_printf("Analog monitor thread exiting\n");
    return NULL;
}
//******************************************************************************
// Signal Handler
//******************************************************************************

static void stop_handler(int sig) {
    (void)sig;
    dbg_printf("\nReceived shutdown signal, stopping...\n");
    g_running = false;
}

//******************************************************************************
// Main Function
//******************************************************************************

int main(void) {
    dbg_printf("\n========================================\n");
    dbg_printf("  OPC UA Server with Security Features\n");
    dbg_printf("  Gateway ANALOG Device\n");
    dbg_printf("  with Proactive Client Health Monitoring\n");
    dbg_printf("========================================\n\n");
    
    dbg_printf("main: Starting OPC UA Server\n");
    
    // Mark any stale clients as offline on startup
    reset_client_connections();
    
    // Load configuration from database
    dbg_printf("main: Loading server configuration\n");
    if (load_server_config(&g_server_config) != 0) {
        fprintf(stderr, "ERROR: Failed to load server configuration\n");
        return 1;
    }
    
    if (!g_server_config.enabled) {
        dbg_printf("OPC UA Server is disabled in configuration\n");
        return 0;
    }
    
    // Load channel configurations
    dbg_printf("main: Loading channel configurations\n");
    if (load_channel_configs(g_channels) != 0) {
        fprintf(stderr, "ERROR: Failed to load channel configurations\n");
        return 1;
    }
    
    // Initialize client tracking
    memset(g_clients, 0, sizeof(g_clients));
    for (int i = 0; i < MAX_CLIENTS; i++) {
        UA_NodeId_init(&g_clients[i].sessionId);
        g_clients[i].is_active = 0;
        g_clients[i].health_check_failures = 0;
    }
    
    // Display configuration summary
    dbg_printf("Configuration loaded from database:\n");
    dbg_printf("  Endpoint: %s\n", g_server_config.server_endpoint);
    dbg_printf("  Server Name: %s\n", g_server_config.server_name);
    dbg_printf("  Application URI: %s\n", g_server_config.server_url);
    dbg_printf("  Security Policy: %s\n", g_server_config.security_policy);
    dbg_printf("  Security Mode: %s\n", g_server_config.security_mode);
    dbg_printf("  Authentication: %s\n", g_server_config.auth_type);
    dbg_printf("  Session Timeout: %d ms\n", g_server_config.timeout_ms);
    dbg_printf("  Scan Interval: %d ms\n", g_server_config.scan_interval_ms);
    dbg_printf("  Certificates Available: %s\n", g_server_config.cert_available ? "YES" : "NO");
    dbg_printf("  Health Check Interval: %d ms\n", HEALTH_CHECK_INTERVAL_MS);
    dbg_printf("  Max Health Failures: %d\n", MAX_HEALTH_FAILURES);
    dbg_printf("========================================\n");
    
    // Register signal handlers for graceful shutdown
    signal(SIGINT, stop_handler);
    signal(SIGTERM, stop_handler);
    dbg_printf("main: Signal handlers registered\n");
    
    // Create OPC UA server instance
    UA_Server *server = UA_Server_new();
    if (!server) {
        fprintf(stderr, "ERROR: Failed to create OPC UA server instance\n");
        return 1;
    }
    dbg_printf("main: OPC UA server instance created\n");
    
    // Configure security with database settings
    dbg_printf("main: Configuring security\n");
    configure_security(server, &g_server_config);
    
    // Add channel variables
    add_channel_variables(server, g_channels);
    
    // Set up session callbacks
    UA_ServerConfig *config = UA_Server_getConfig(server);
    original_activateSession = config->accessControl.activateSession;
    original_closeSession = config->accessControl.closeSession;
    config->accessControl.activateSession = sessionActivated;
    config->accessControl.closeSession = sessionClosed;
    
    // Start analog monitor thread
    dbg_printf("main: Starting analog monitor thread\n");
    pthread_t monitor_thread;
    if (pthread_create(&monitor_thread, NULL, analog_monitor_thread, server) != 0) {
        fprintf(stderr, "ERROR: Failed to create analog monitor thread\n");
        UA_Server_delete(server);
        return 1;
    }
    
    // Start health check thread
    dbg_printf("main: Starting health check thread\n");
    pthread_t health_thread;
    if (pthread_create(&health_thread, NULL, health_check_thread, server) != 0) {
        fprintf(stderr, "ERROR: Failed to create health check thread\n");
        // Continue anyway - server will still work but with limited cleanup
    }
    
    // Run the OPC UA server (blocks until g_running is false)
    dbg_printf("main: Starting OPC UA server run loop\n");
    UA_StatusCode retval = UA_Server_run(server, &g_running);
    
    // Wait for threads to finish
    dbg_printf("main: Waiting for analog monitor thread to finish\n");
    pthread_join(monitor_thread, NULL);
    
    g_health_check_running = false;
    dbg_printf("main: Waiting for health check thread to finish\n");
    pthread_join(health_thread, NULL);
    
    // Clean up
    dbg_printf("main: Cleaning up server\n");
    UA_Server_delete(server);
    
    dbg_printf("main: Server shutdown complete\n");
    
    return retval == UA_STATUSCODE_GOOD ? 0 : 1;
}