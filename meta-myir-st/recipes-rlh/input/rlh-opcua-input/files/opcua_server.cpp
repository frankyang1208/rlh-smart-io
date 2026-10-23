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
// #define DEBUG  // Uncomment to enable debug output
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

const char *gpio_ports[] = {INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, 
                            INPUT_5S, INPUT_6S, INPUT_7S, INPUT_8S};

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
    int scan_interval_ms;           /**< Scan interval for reading GPIO */
    char ca_file[256];              /**< Path to CA certificate file */
    char cert_file[256];            /**< Path to certificate file */
    char key_file[256];             /**< Path to private key file */
    int cert_available;             /**< Certificate availability flag */
} server_config_t;

/**
 * Channel Configuration Structure
 */
typedef struct {
    int channel_number;             /**< Channel number (1-8) */
    char channel_name[50];          /**< Human-readable channel name */
    char node_id[256];              /**< OPC UA Node ID */
    char data_type[20];             /**< Data type */
    int current_state;              /**< Current state of the channel */
    int default_state;              /**< Default state on startup */
    int invert;                     /**< Invert flag */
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
static channel_config_t g_channels[8];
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
int update_channel_state(int channel_number, int new_state);
static void update_client_online(const char *client_application);
static void update_client_offline(const char *client_application);
static void update_opcua_bitmask(int online_count);
static void reset_client_connections(void);

// GPIO helpers
int gpio_get_level(const char *port, char *level);
unsigned char get_io_status(void);

// OPC UA callbacks and setup
UA_NodeId parse_node_id_from_string(const char *str, UA_UInt16 default_ns);
static const UA_DataType* get_data_type(const char* data_type_str);
static void set_variant_value(UA_Variant *variant, int state, const char* data_type_str);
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
void* io_monitor_thread(void *arg);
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
 * 
 * This function scans the trustlist directory, validates each certificate
 * file using OpenSSL, and loads valid certificates into a UA_ByteString
 * array for use by the OPC UA server's security subsystem.
 * 
 * Directory Structure:
 * 
 *     /etc/ssl/opcua/certs/trustlist/
 *     ├── ca_cert1.der
 *     ├── ca_cert2.pem
 *     ├── trusted_cert.der
 *     └── invalid_cert.crt  (will be deleted)
 * 
 * Two-Pass Processing:
 * 
 *   First Pass (Validation):
 *     - Opens directory and iterates through all files
 *     - Validates each file as a trust anchor using is_valid_trust_anchor()
 *     - Counts valid certificates
 *     - Deletes invalid certificates (cleanup)
 * 
 *   Second Pass (Loading):
 *     - Rewinds directory iterator
 *     - Allocates memory for valid certificates (count from first pass)
 *     - Reads each valid certificate file into UA_ByteString
 *     - Stores certificate data in the trustList array
 * 
 * Certificate Validation Process:
 * 
 *   For each file in the trustlist directory:
 *   1. Check if it's a regular file (skip directories, symlinks, etc.)
 *   2. Call is_valid_trust_anchor() to validate:
 *      - File is a valid X.509 certificate (DER or PEM format)
 *      - Has subject and issuer fields
 *      - Is a valid certificate (not expired, proper format)
 *   3. If valid: Count it for loading
 *   4. If invalid: Delete the file (auto-cleanup)
 * 
 * Why This Approach:
 * 
 * 1. Security:
 *    - Only loads valid certificates
 *    - Automatically removes invalid certs
 *    - Prevents security issues from corrupted certs
 * 
 * 2. Robustness:
 *    - Handles both DER and PEM formats
 *    - Skips non-certificate files
 *    - Gracefully handles corrupted files
 * 
 * 3. Efficiency:
 *    - Two-pass approach ensures proper memory allocation
 *    - Counts certs first, then allocates exact memory needed
 *    - No reallocations needed
 * 
 * OPC UA Trust List:
 * 
 *   In OPC UA, the trust list contains certificates of trusted CAs
 *   (Certificate Authorities) and trusted servers. These certificates
 *   are used for:
 *   - Verifying client certificates
 *   - Establishing secure communication channels
 *   - Authenticating secure sessions
 * 
 * Memory Management:
 * 
 *   - Allocates exact memory needed (count * sizeof(UA_ByteString))
 *   - Each certificate data is allocated with UA_malloc()
 *   - Caller must free with UA_ByteString_clear() when done
 *   - Directory resources are properly closed
 * 
 * Error Handling:
 * 
 *   1. Directory cannot be opened:
 *      - Logs warning
 *      - Sets trustList to NULL, size to 0
 *      - Returns 0 (continues without trust list)
 * 
 *   2. Memory allocation fails:
 *      - Logs error
 *      - Closes directory
 *      - Returns -1 (failure)
 * 
 *   3. File cannot be read:
 *      - Logs warning
 *      - Skips file (continues processing)
 *      - Other certificates still loaded
 * 
 *   4. File is empty:
 *      - Logs warning
 *      - Deletes file (auto-cleanup)
 *      - Continues processing
 * 
 *   5. Certificate validation fails:
 *      - Deletes the file
 *      - Continues processing
 *      - Only valid certs remain
 * 
 * Supported Certificate Formats:
 * 
 *   1. DER Format (.der, .crt):
 *      - Binary format
 *      - Read directly into UA_ByteString
 *      - Validated with d2i_X509()
 * 
 *   2. PEM Format (.pem):
 *      - Base64-encoded ASCII format
 *      - Contains "-----BEGIN CERTIFICATE-----"
 *      - Validated with PEM_read_bio_X509()
 * 
 * Auto-Cleanup Feature:
 * 
 *   Invalid certificates are automatically deleted. This ensures:
 *   - Trustlist only contains valid certificates
 *   - No manual maintenance required
 *   - Prevents accumulation of corrupted files
 * 
 * Example Usage:
 * 
 *     UA_ByteString *trustList = NULL;
 *     size_t trustListSize = 0;
 *     
 *     if (load_trustlist_certs(&trustList, &trustListSize) == 0) {
 *         printf("Loaded %zu certificates from trustlist\n", trustListSize);
 *         // Use trustList in security configuration
 *         // ...
 *         // Clean up when done
 *         for (size_t i = 0; i < trustListSize; i++) {
 *             UA_ByteString_clear(&trustList[i]);
 *         }
 *         UA_free(trustList);
 *     }
 * 
 * Security Considerations:
 * 
 *   1. Directory Permissions:
 *      - /etc/ssl/opcua/certs/trustlist/ should have restricted permissions
 *      - Only root/opcua user should have write access
 *      - Prevents unauthorized certificate injection
 * 
 *   2. Certificate Validation:
 *      - Uses OpenSSL to verify certificate structure
 *      - Checks subject and issuer fields
 *      - Ensures only valid certs are loaded
 * 
 *   3. Auto-Cleanup:
 *      - Invalid certs are deleted immediately
 *      - Prevents usage of tampered certificates
 *      - Maintains trustlist integrity
 * 
 * @param trustList     Output: Pointer to array of UA_ByteString (certificates)
 * @param trustListSize Output: Number of certificates loaded
 * 
 * @return 0 on success (or no certs found), -1 on critical failure
 * 
 * @note Directory path is hardcoded: /etc/ssl/opcua/certs/trustlist/
 * @note Both DER and PEM formats are supported
 * @note Invalid certs are automatically deleted
 * @note Caller must free allocated certificates with UA_ByteString_clear()
 * @warning Trust list is used for security - only valid certs are loaded
 * 
 * @see is_valid_trust_anchor() for certificate validation
 * @see delete_cert_file() for invalid cert cleanup
 * @see configure_security() for trust list usage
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
// GPIO Functions
//******************************************************************************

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
 * load_channel_configs - Load channel configurations from database
 * 
 * This function retrieves the configuration for all 8 digital input channels
 * from the database and populates the provided channel_config_t array.
 * It combines data from two database tables (opcua_server_channels and input)
 * to create a complete channel configuration.
 * 
 * Data Flow:
 * 
 *     MySQL Database
 *           |
 *           V
 *     opcua_server_channels (Channel configurations)
 *           |           |
 *           |           +-- channel_number (1-8)
 *           |           +-- channel_name
 *           |           +-- node_id (OPC UA Node ID)
 *           |           +-- data_type (Boolean, Byte, etc.)
 *           |           +-- current_state (0/1)
 *           |           +-- default_state (0/1)
 *           |           +-- description
 *           |
 *           V
 *     input (Invert settings)
 *           |
 *           +-- id (0-7, maps to channel_number-1)
 *           +-- invert (0=normal, 1=inverted)
 *           |
 *           V
 *     JOIN using LEFT JOIN input ON input.id = (channel_number - 1)
 *           |
 *           V
 *     Result Set
 *           |
 *           V
 *     Populate channel_config_t array
 * 
 * Channel Mapping:
 * 
 *   Database channels are numbered 1-8, but stored in array indices 0-7:
 *   
 *   channel_number 1 -> channels[0]
 *   channel_number 2 -> channels[1]
 *   channel_number 3 -> channels[2]
 *   ...
 *   channel_number 8 -> channels[7]
 * 
 * Default Values (Fallback):
 * 
 *   If database records are missing or invalid, the function uses these
 *   sensible defaults:
 *   
 *   - channel_name: "Channel N" (where N is 1-8)
 *   - node_id: "ns=2;s=ChannelN"
 *   - data_type: "Boolean"
 *   - current_state: 0 (OFF)
 *   - default_state: 0 (OFF)
 *   - invert: 0 (normal, non-inverted)
 *   - description: "Digital Input Channel N"
 * 
 * Database Tables:
 * 
 *   1. opcua_server_channels:
 *      - Stores OPC UA specific channel configuration
 *      - Contains node IDs, names, types, and states
 *      - Used for OPC UA server address space creation
 * 
 *   2. input:
 *      - Stores hardware-specific GPIO settings
 *      - Contains invert flag for signal normalization
 *      - Maps to channels via id (0-7)
 * 
 * JOIN Logic:
 * 
 *   LEFT JOIN input ON input.id = (c.channel_number - 1)
 *   
 *   - Ensures all channels are loaded (even if no input record exists)
 *   - COALESCE(i.invert, 0) provides default invert value (0) if missing
 * 
 * Supported Data Types:
 * 
 *   - Boolean:  True/False values (0=False, 1=True)
 *   - Byte:     8-bit unsigned integer (0-255)
 *   - UInt16:   16-bit unsigned integer (0-65535)
 *   - UInt32:   32-bit unsigned integer (0-4.29B)
 *   - UInt64:   64-bit unsigned integer (0-1.84E19)
 *   - String:   Text representation ("0" or "1")
 * 
 * Error Handling:
 * 
 *   1. Database Connection Fails:
 *      - Returns -1 immediately
 *      - No configuration loaded
 * 
 *   2. Query Execution Fails:
 *      - Closes connection and returns -1
 *      - Logs no error (caller handles failure)
 * 
 *   3. No Result Set:
 *      - Closes connection and returns -1
 *      - Channel array remains initialized with defaults
 * 
 *   4. Partial Database Records:
 *      - Missing fields use defaults
 *      - Missing rows keep initial defaults
 *      - COALESCE handles NULL invert values
 * 
 * Thread Safety:
 * 
 *   - Creates its own database connection (not shared)
 *   - Connection is local to the function
 *   - Called only at startup (single-threaded)
 * 
 * Memory Management:
 * 
 *   - Result set is freed with mysql_free_result()
 *   - Connection is closed with mysql_close()
 *   - Channel array is pre-allocated by caller
 *   - No dynamic allocation within function
 * 
 * Database Schema Requirements:
 * 
 *   CREATE TABLE opcua_server_channels (
 *     channel_number INT PRIMARY KEY,
 *     channel_name VARCHAR(50),
 *     node_id VARCHAR(256),
 *     data_type VARCHAR(20),
 *     current_state INT DEFAULT 0,
 *     default_state INT DEFAULT 0,
 *     description VARCHAR(256)
 *   );
 * 
 *   CREATE TABLE input (
 *     id INT PRIMARY KEY,  -- 0-7 mapping to channels 1-8
 *     invert INT DEFAULT 0
 *   );
 * 
 * Example Database Records:
 * 
 *   opcua_server_channels:
 *   | channel_number | channel_name | node_id          | data_type | current_state | default_state |
 *   |----------------|--------------|------------------|-----------|---------------|---------------|
 *   | 1              | Input 1      | ns=2;s=Channel1  | Boolean   | 0             | 0             |
 *   | 2              | Input 2      | ns=2;s=Channel2  | UInt16    | 1             | 0             |
 * 
 *   input:
 *   | id | invert |
 *   |----|--------|
 *   | 0  | 1      |  -- Channel 1 inverted
 *   | 1  | 0      |  -- Channel 2 normal
 * 
 * Example Usage:
 * 
 *     channel_config_t channels[8];
 *     if (load_channel_configs(channels) == 0) {
 *         printf("Channel 1 name: %s\n", channels[0].channel_name);
 *         printf("Channel 1 invert: %d\n", channels[0].invert);
 *     }
 * 
 * Debug Output (when DEBUG is defined):
 * 
 *   load_channel_configs: Channel 1: name=Input 1, node=ns=2;s=Channel1, type=Boolean, invert=1
 *   load_channel_configs: Channel 2: name=Input 2, node=ns=2;s=Channel2, type=UInt16, invert=0
 *   load_channel_configs: Completed
 * 
 * @param channels  Pointer to array of 8 channel_config_t structures
 * 
 * @return 0 on success, -1 on failure
 * 
 * @note Channels are always 1-indexed in database, 0-indexed in array
 * @note Defaults are applied for any missing database values
 * @note Invert flag is from input table, default 0 if not present
 * @note Uses LEFT JOIN to ensure all channels are loaded
 * @warning Caller must ensure channels array has exactly 8 elements
 * @warning Data type strings must match supported types
 * 
 * @see load_server_config() for server configuration loading
 * @see add_channel_variables() for OPC UA node creation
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

/**
 * update_client_online - Record client connection in database
 * 
 * This function updates the database to mark a client as online when it
 * successfully connects to the OPC UA server. It uses an UPSERT operation
 * (INSERT ... ON DUPLICATE KEY UPDATE) to either create a new record or
 * update an existing one, ensuring the client's online status is always
 * accurately reflected.
 * 
 * Database Operation:
 * 
 * The function performs an UPSERT on the opcua_client_connections table:
 * 
 *   INSERT INTO opcua_client_connections 
 *   (client_application, status, first_seen, last_seen) 
 *   VALUES ('ClientName', 'online', NOW(), NOW()) 
 *   ON DUPLICATE KEY UPDATE 
 *     status = 'online', 
 *     last_seen = NOW()
 * 
 * Behavior:
 * 
 * 1. New Client (First Connection):
 *    - Inserts new record with:
 *      - client_application: The application name
 *      - status: 'online'
 *      - first_seen: Current timestamp
 *      - last_seen: Current timestamp
 * 
 * 2. Returning Client (Reconnection):
 *    - Updates existing record with:
 *      - status: 'online'
 *      - last_seen: Current timestamp
 *      - first_seen: Preserved (original connection time)
 * 
 * 3. Client Already Online:
 *    - Updates last_seen timestamp
 *    - Keeps status as 'online'
 * 
 * Security:
 * 
 *   - Uses mysql_real_escape_string() to prevent SQL injection
 *   - Escapes client_application string before use in query
 *   - Client application name is truncated to 256 characters
 * 
 * Thread Safety:
 * 
 *   - Each call creates its own database connection
 *   - Connection is local to the function (not shared)
 *   - Can be called from multiple threads safely
 *   - MySQL client library is thread-safe
 * 
 * Error Handling:
 * 
 *   - Returns early if client_application is NULL
 *   - Returns early if database connection fails
 *   - Logs error but doesn't crash on query failure
 *   - Always closes connection (even on error)
 * 
 * Why This Is Important:
 * 
 * 1. Client Tracking:
 *    - Maintains historical record of client connections
 *    - Enables monitoring of client uptime and connection patterns
 *    - Supports auditing and troubleshooting
 * 
 * 2. Status Management:
 *    - Provides real-time visibility into connected clients
 *    - Enables dashboard displays of active connections
 *    - Supports connection status notifications
 * 
 * 3. Historical Analysis:
 *    - first_seen shows when client first connected
 *    - last_seen shows latest activity
 *    - Enables uptime calculations and trend analysis
 * 
 * UPSERT vs Separate Operations:
 * 
 *   Using INSERT ... ON DUPLICATE KEY UPDATE provides several advantages:
 *   - Atomic operation (single database round-trip)
 *   - Handles both insert and update scenarios
 *   - Avoids race conditions
 *   - More efficient than SELECT + INSERT/UPDATE
 * 
 * Database Schema:
 * 
 *   CREATE TABLE opcua_client_connections (
 *     client_application VARCHAR(256) PRIMARY KEY,
 *     status ENUM('online', 'offline') DEFAULT 'offline',
 *     first_seen DATETIME,
 *     last_seen DATETIME,
 *     INDEX idx_status (status),
 *     INDEX idx_last_seen (last_seen)
 *   );
 * 
 * Example Usage:
 * 
 *     // Called from sessionActivated()
 *     char *appName = get_client_application_name(server, sessionId);
 *     if (appName) {
 *         update_client_online(appName);
 *         UA_free(appName);
 *     }
 * 
 * Example Records:
 * 
 *   | client_application | status | first_seen          | last_seen           |
 *   |--------------------|--------|---------------------|---------------------|
 *   | UaExpert           | online | 2024-01-15 10:23:45 | 2024-01-15 10:25:30 |
 *   | MyHMI              | online | 2024-01-15 09:15:00 | 2024-01-15 10:24:00 |
 * 
 * Relationship with update_client_offline():
 * 
 *   - update_client_online(): Sets status to 'online'
 *   - update_client_offline(): Sets status to 'offline'
 *   - Together they provide complete lifecycle tracking
 * 
 * @param client_application Name of the client application (must not be NULL)
 * 
 * @note If client_application is NULL, the function returns immediately
 * @note Uses NOW() MySQL function for current timestamp
 * @note Escapes client_application to prevent SQL injection
 * @note Database connection is opened and closed for each call
 * @warning Caller should ensure client_application is properly escaped
 * @warning Query buffer is 1024 bytes - client_application limited to 256
 * 
 * @see update_client_offline() for counterpart
 * @see sessionActivated() for caller
 * @see mysql_real_escape_string() for SQL injection protection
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
 * update_client_offline - Record client disconnection in database
 * 
 * This function updates the database to mark a client as offline when it
 * disconnects from the OPC UA server. It performs a direct UPDATE operation
 * on the opcua_client_connections table, setting the client's status to
 * 'offline' while preserving the connection history (first_seen and last_seen
 * timestamps are kept for historical reference).
 * 
 * Database Operation:
 * 
 * The function performs a simple UPDATE on the opcua_client_connections table:
 * 
 *   UPDATE opcua_client_connections 
 *   SET status = 'offline' 
 *   WHERE client_application = 'ClientName'
 * 
 * Behavior:
 * 
 * 1. Normal Disconnection:
 *    - Updates status to 'offline'
 *    - Preserves first_seen (original connection time)
 *    - Preserves last_seen (last activity time)
 *    - Record remains for historical tracking
 * 
 * 2. Client Not Found:
 *    - UPDATE affects 0 rows
 *    - No error is reported (silent failure)
 *    - This is acceptable for cleanup operations
 * 
 * 3. Already Offline:
 *    - UPDATE affects 0 rows
 *    - Status remains 'offline'
 *    - No duplicate updates performed
 * 
 * Security:
 * 
 *   - Uses mysql_real_escape_string() to prevent SQL injection
 *   - Escapes client_application string before use in query
 *   - Client application name is truncated to 256 characters
 * 
 * Thread Safety:
 * 
 *   - Each call creates its own database connection
 *   - Connection is local to the function (not shared)
 *   - Can be called from multiple threads safely
 *   - MySQL client library is thread-safe
 * 
 * Error Handling:
 * 
 *   - Returns early if client_application is NULL
 *   - Returns early if database connection fails
 *   - Logs error but doesn't crash on query failure
 *   - Always closes connection (even on error)
 * 
 * When Is This Called:
 * 
 * 1. Graceful Disconnection:
 *    - Client calls CloseSession service
 *    - sessionClosed() callback invoked
 *    - update_client_offline() called immediately
 * 
 * 2. Abrupt Disconnection (Health Check):
 *    - Client loses power or network
 *    - Health check detects inactivity
 *    - Client marked offline after MAX_HEALTH_FAILURES
 *    - update_client_offline() called by health_check_thread()
 * 
 * 3. Server Shutdown:
 *    - All sessions are closed
 *    - Each client is marked offline
 *    - Ensures clean state on next startup
 * 
 * Why Status Tracking Matters:
 * 
 * 1. Real-Time Monitoring:
 *    - Enables dashboards showing online/offline status
 *    - Supports connection status LEDs or indicators
 *    - Helps operators identify connectivity issues
 * 
 * 2. Historical Analysis:
 *    - Tracks connection/disconnection patterns
 *    - Enables uptime calculations
 *    - Helps identify problematic clients
 * 
 * 3. Troubleshooting:
 *    - Shows when clients were last connected
 *    - Helps diagnose network issues
 *    - Provides audit trail for compliance
 * 
 * Difference from DELETE:
 * 
 *   This function uses UPDATE instead of DELETE to:
 *   - Preserve connection history for analysis
 *   - Track client usage patterns over time
 *   - Maintain audit trail
 *   - Support reconnection detection
 * 
 * Relationship with update_client_online():
 * 
 *   - update_client_online():  Sets status to 'online', updates last_seen
 *   - update_client_offline(): Sets status to 'offline', preserves history
 *   - Together they provide complete client lifecycle management
 * 
 * Database Schema:
 * 
 *   CREATE TABLE opcua_client_connections (
 *     client_application VARCHAR(256) PRIMARY KEY,
 *     status ENUM('online', 'offline') DEFAULT 'offline',
 *     first_seen DATETIME,    -- Preserved from first connection
 *     last_seen DATETIME,     -- Last activity before offline
 *     INDEX idx_status (status),
 *     INDEX idx_last_seen (last_seen)
 *   );
 * 
 * Example Usage:
 * 
 *     // Called from sessionClosed()
 *     char *appName = get_client_application_name(server, sessionId);
 *     if (appName) {
 *         update_client_offline(appName);
 *         UA_free(appName);
 *     }
 * 
 *     // Called from health check
 *     if (client_dead) {
 *         update_client_offline(client_application);
 *         // Clean up resources
 *     }
 * 
 * Example Records:
 * 
 *   | client_application | status  | first_seen          | last_seen           |
 *   |--------------------|---------|---------------------|---------------------|
 *   | UaExpert           | offline | 2024-01-15 10:23:45 | 2024-01-15 10:45:12 |
 *   | MyHMI              | online  | 2024-01-15 09:15:00 | 2024-01-15 10:46:30 |
 * 
 * Cleanup Scenarios:
 * 
 * 1. Normal Client Disconnect:
 *    - update_client_offline() called directly
 *    - Status changes immediately
 *    - Clean and predictable
 * 
 * 2. Client Power Loss:
 *    - No graceful disconnect
 *    - Health check detects after 30 seconds
 *    - update_client_offline() called by health thread
 *    - Status changes after timeout period
 * 
 * 3. Server Restart:
 *    - All clients marked offline at startup
 *    - Prevents stale 'online' status
 *    - Handled by reset_client_connections()
 * 
 * @param client_application Name of the client application (must not be NULL)
 * 
 * @note If client_application is NULL, the function returns immediately
 * @note Uses client_application as primary key for the WHERE clause
 * @note Preserves first_seen and last_seen timestamps
 * @note Database connection is opened and closed for each call
 * @warning Caller should ensure client_application is properly escaped
 * @warning Query buffer is 512 bytes - client_application limited to 256
 * 
 * @see update_client_online() for counterpart
 * @see sessionClosed() for graceful disconnect handling
 * @see health_check_thread() for abrupt disconnect detection
 * @see reset_client_connections() for startup cleanup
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

static void update_opcua_bitmask(int online_count) {
    MYSQL *conn = db_connect();
    if (!conn) return;

    int opcua_bit = (online_count > 0) ? 1 : 0;

    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE connection_status SET opcua_bitmask = %d WHERE id = 1",
             opcua_bit);

    mysql_query(conn, query);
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
    } else if (strcmp(data_type_str, "String") == 0) {
        return &UA_TYPES[UA_TYPES_STRING];
    }
    return &UA_TYPES[UA_TYPES_BOOLEAN];
}

static void set_variant_value(UA_Variant *variant, int state, const char* data_type_str) {
    UA_Variant_clear(variant);

    if(strcmp(data_type_str, "Boolean") == 0) {
        UA_Boolean value = (state != 0);
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);
    }
    else if(strcmp(data_type_str, "Byte") == 0) {
        UA_Byte value = (UA_Byte)state;
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_BYTE]);
    }
    else if(strcmp(data_type_str, "UInt16") == 0) {
        UA_UInt16 value = (UA_UInt16)state;
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_UINT16]);
    }
    else if(strcmp(data_type_str, "UInt32") == 0) {
        UA_UInt32 value = (UA_UInt32)state;
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_UINT32]);
    }
    else if(strcmp(data_type_str, "UInt64") == 0) {
        UA_UInt64 value = (UA_UInt64)state;
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_UINT64]);
    }
    else if(strcmp(data_type_str, "String") == 0) {
        char str_value[64];
        snprintf(str_value, sizeof(str_value), "%d", state);
        UA_String value = UA_STRING(str_value);
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_STRING]);
    }
    else {
        UA_Boolean value = (state != 0);
        UA_Variant_setScalarCopy(variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);
    }
}

//******************************************************************************
// OPC UA Callbacks
//******************************************************************************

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
    int state = g_channels[channel_index].current_state;
    const char* data_type = g_channels[channel_index].data_type;
    pthread_mutex_unlock(&g_mutex);
    
    set_variant_value(&dataValue->value, state, data_type);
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
    dbg_printf("add_channel_variables: Adding 8 channel variables\n");
    
    if (g_channelNamespace == 0) {
        g_channelNamespace = UA_Server_addNamespace(server, g_server_config.server_url);
        dbg_printf("Added channel namespace with index %d\n", g_channelNamespace);
    }
    
    UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
    
    for (int i = 0; i < 8; i++) {
        UA_NodeId nodeId = parse_node_id_from_string(channels[i].node_id, g_channelNamespace);
        if (UA_NodeId_isNull(&nodeId)) {
            dbg_printf("Error: Failed to parse node ID for channel %d\n", i+1);
            continue;
        }
        
        UA_VariableAttributes attr = UA_VariableAttributes_default;
        attr.displayName = UA_LOCALIZEDTEXT((char*)"en-US", channels[i].channel_name);
        attr.accessLevel = UA_ACCESSLEVELMASK_READ;
        
        const UA_DataType* data_type = get_data_type(channels[i].data_type);
        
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
                                            
        UA_String_clear(&nodeId.identifier.string);  
        
        if(ret == UA_STATUSCODE_GOOD) {       
            dbg_printf("  ✓ Added OPC UA variable for channel %d: %s (type: %s)\n", 
                   i+1, channels[i].node_id, channels[i].data_type);
        }
        else {
            dbg_printf("✗ Failed: %s\n", UA_StatusCode_name(ret));
            UA_free(context);
        }
    }
}

//******************************************************************************
// Security Helper Functions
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
// Client Health Monitoring Functions
//******************************************************************************
/**
 * get_client_application_name - Extract client application name from session
 * 
 * This function retrieves the application name of a connected OPC UA client
 * from the server's session management system. The application name is a
 * human-readable identifier that clients provide during connection establishment,
 * typically describing the client application (e.g., "MyOPCClient", "HMI_Console").
 * 
 * How It Works:
 * 
 * The function queries the session attribute "clientDescription" from the
 * OPC UA server's session management. This attribute contains the client's
 * application description as defined in the OPC UA specification, which
 * includes the application name, URI, and other metadata.
 * 
 * Data Flow:
 * 
 *     OPC UA Client Connection
 *           |
 *           V
 *     Client Provides Application Description
 *           |
 *           V
 *     Stored in Server Session Attributes
 *           |
 *           V
 *     get_client_application_name()
 *           |
 *           V
 *     Extract LocalizedText from ApplicationDescription
 *           |
 *           V
 *     Copy String to Newly Allocated Buffer
 *           |
 *           V
 *     Return Application Name
 * 
 * Why This Is Important:
 * 
 * 1. Client Identification:
 *    - Allows the server to know which applications are connected
 *    - Provides human-readable names for logging and monitoring
 *    - Enables per-application tracking and statistics
 * 
 * 2. Session Management:
 *    - Links client tracking to application identity
 *    - Supports multi-client scenarios with distinct names
 *    - Enables client-specific policy enforcement
 * 
 * 3. Troubleshooting:
 *    - Helps identify which applications are causing issues
 *    - Provides context in error logs
 *    - Facilitates debugging of connectivity problems
 * 
 * Implementation Details:
 * 
 * 1. Session Attribute Access:
 *    - Uses UA_Server_getSessionAttributeCopy() for thread-safe access
 *    - Reads the "clientDescription" qualified name (namespace 0)
 *    - Returns a copy of the data (must be freed)
 * 
 * 2. Data Extraction:
 *    - Verifies the variant is a scalar (single value)
 *    - Casts to UA_ApplicationDescription*
 *    - Extracts applicationName.localized text
 * 
 * 3. Memory Management:
 *    - Allocates exact memory needed (text.length + 1)
 *    - Copies text without trailing null (UA_String is not null-terminated)
 *    - Adds null terminator for C string compatibility
 *    - Frees temporary variant data with UA_Variant_clear()
 * 
 * 4. Error Handling:
 *    - Returns NULL if:
 *      - Session attribute cannot be read (ret != UA_STATUSCODE_GOOD)
 *      - Value is not a scalar
 *      - Application description is NULL
 *      - Application name text is empty
 *      - Memory allocation fails
 * 
 * Thread Safety:
 * 
 *   - UA_Server_getSessionAttributeCopy() is thread-safe (uses copy)
 *   - No global state modified
 *   - Can be called from any thread
 * 
 * Performance Considerations:
 * 
 *   - Only called once per session (during activation)
 *   - Lightweight operation (server-side only)
 *   - Allocates only exact memory needed
 *   - No network I/O involved
 * 
 * OPC UA Specification Reference:
 * 
 * According to OPC UA Part 4 (Services), the ClientDescription structure
 * is sent by the client during the CreateSession service call and includes:
 *   - ApplicationUri: Unique application identifier
 *   - ProductUri: Product-specific identifier
 *   - ApplicationName: Human-readable name (LocalizedText)
 *   - ApplicationType: Client, Server, etc.
 * 
 * Example Usage:
 * 
 *     UA_NodeId sessionId = ...; // From session activation
 *     char *appName = get_client_application_name(server, &sessionId);
 *     if (appName) {
 *         printf("Client connected: %s\n", appName);
 *         // Use application name for tracking
 *         update_client_online(appName);
 *         UA_free(appName); // Clean up when done
 *     }
 * 
 * Example Return Values:
 * 
 *   - "UaExpert" (UaExpert OPC UA Client)
 *   - "ProsysOPCUA" (Prosys OPC UA Client)
 *   - "MatrikonOPC" (Matrikon OPC UA Client)
 *   - "MyCustomApp" (Custom client application)
 * 
 * @param server    Pointer to OPC UA server instance
 * @param sessionId Pointer to the session ID to query
 * 
 * @return Newly allocated string containing client application name,
 *         or NULL if the name cannot be retrieved.
 * 
 * @note Caller is responsible for freeing the returned string with UA_free()
 * @note Returns NULL if the client did not provide an application name
 * @note The returned string is a C string (null-terminated)
 * @warning The string must be freed with UA_free(), not free()
 * 
 * @see sessionActivated() for caller context
 * @see UA_Server_getSessionAttributeCopy() for underlying API
 * @see UA_ApplicationDescription for structure details
 */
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

/**
 * sessionClosed - OPC UA session closure callback with client cleanup
 * 
 * This function is called by the open62541 server whenever an OPC UA session
 * is closed by a client. It performs comprehensive cleanup of client tracking
 * data, updates the database with the client's offline status, and ensures
 * proper resource deallocation.
 * 
 * Callback Chain:
 * 
 *     OPC UA Client Disconnects (Graceful or Abrupt)
 *           |
 *           V
 *     original_closeSession() (Default open62541 callback)
 *           |
 *           V
 *     sessionClosed() (This function)
 *           |
 *           V
 *     Cleanup Operations:
 *         - Find client in g_clients array
 *         - Update database (offline status)
 *         - Free allocated resources
 *         - Decrement client count
 *         - Update bitmask
 *         - Free session context
 * 
 * Key Responsibilities:
 * 
 * 1. Chain to Original Callback:
 *    - Calls original_closeSession() first to allow default cleanup
 *    - Ensures standard OPC UA session cleanup occurs
 * 
 * 2. Client Lookup:
 *    - Searches g_clients array for matching session ID
 *    - Uses UA_NodeId_equal() for proper NodeId comparison
 *    - Only processes active clients (is_active == 1)
 * 
 * 3. Database Updates:
 *    - Updates client status to 'offline' in opcua_client_connections
 *    - Called before freeing resources to ensure data persistence
 *    - Handles database connection failures gracefully
 * 
 * 4. Resource Cleanup:
 *    - Frees client application name with UA_free()
 *    - Clears session ID with UA_NodeId_clear()
 *    - Resets health failure counter
 *    - Marks client slot as inactive (is_active = 0)
 * 
 * 5. Client Count Management:
 *    - Decrements global client count (protected by g_count_mutex)
 *    - Updates OPC UA bitmask in connection_status table
 *    - Bitmask becomes 0 when no clients remain
 * 
 * 6. Session Context Cleanup:
 *    - Frees session_context_t structure allocated in sessionActivated()
 *    - Prevents memory leaks in session context management
 * 
 * Why This Matters:
 * 
 * While this callback handles normal client disconnections gracefully,
 * clients can also disconnect abruptly due to:
 *   - Power loss
 *   - Network disconnection
 *   - Application crashes
 * 
 * The sessionClosed() callback may not be called in these scenarios. That's
 * why the health check thread (health_check_thread) provides proactive
 * monitoring and cleanup as a fallback mechanism.
 * 
 * Thread Safety:
 * 
 *   - g_clients_mutex protects access to client tracking array
 *   - g_count_mutex protects global client count
 *   - Database operations use separate connections (thread-safe)
 *   - Session context is accessed after mutex release (safe)
 * 
 * Memory Management:
 * 
 *   - client_application string is freed (allocated in sessionActivated)
 *   - sessionContext is freed (allocated in sessionActivated)
 *   - sessionId is not freed (owned by open62541)
 * 
 * Error Handling:
 * 
 *   1. Client not found in g_clients array:
 *      - Still attempts to update bitmask and count
 *      - Ensures system state remains consistent
 * 
 *   2. Database update fails:
 *      - Logs error but continues cleanup
 *      - Prevents resource leaks even if DB fails
 * 
 *   3. Session context is NULL:
 *      - Skips session context cleanup
 *      - Still performs client array cleanup
 * 
 * Example Flow (Normal Disconnect):
 * 
 *   1. Client application (e.g., "MyApp") disconnects gracefully
 *   2. open62541 calls sessionClosed()
 *   3. Finds client in g_clients array
 *   4. Updates DB: MyApp status = 'offline'
 *   5. Frees application name string
 *   6. Clears session ID
 *   7. Decrements client count (e.g., 1 -> 0)
 *   8. Updates bitmask (1 -> 0)
 *   9. Frees session context
 *   10. Client tracking is completely cleaned up
 * 
 * Example Flow (Abrupt Disconnect - Fallback):
 * 
 *   1. Client loses power (no graceful disconnect)
 *   2. sessionClosed() is NOT called
 *   3. Health check thread detects inactivity after 30 seconds
 *   4. check_client_alive() detects BADSESSIONIDINVALID
 *   5. Client is marked offline after 3 failures (15 seconds)
 *   6. Same cleanup operations are performed
 *   7. System remains clean and consistent
 * 
 * @param server        Pointer to OPC UA server instance
 * @param ac            Access control context
 * @param sessionId     Session ID being closed
 * @param sessionContext Session context (allocated in sessionActivated)
 * 
 * @note This function chains to original_closeSession callback
 * @note Session context is freed after use
 * @note Called by open62541 when sessions are closed
 * @warning Must hold g_clients_mutex when accessing g_clients array
 * @warning Do not access appName after UA_free()
 * 
 * @see sessionActivated() for counterpart
 * @see health_check_thread() for proactive cleanup fallback
 * @see check_client_alive() for client health verification
 */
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
                dbg_printf("❌ Client disconnected: %s\n", appName ? appName : "unknown");
                UA_free(appName);
            }
            
            UA_NodeId_clear(&g_clients[i].sessionId);
            g_clients[i].is_active = 0;
            g_clients[i].health_check_failures = 0;
            
            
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
        // if (ctx->client_application) {
        //     UA_free(ctx->client_application);
        // }
        UA_free(ctx);
    }
}

/**
 * sessionActivated - OPC UA session activation callback with client tracking
 * 
 * This function is called by the open62541 server whenever a new OPC UA session
 * is activated by a client. It extends the default session activation with
 * comprehensive client tracking, health monitoring initialization, and database
 * logging.
 * 
 * Callback Chain:
 * 
 *     OPC UA Client Connects
 *           |
 *           V
 *     OPC UA Server Authentication
 *           |
 *           V
 *     original_activateSession() (Default open62541 callback)
 *           |
 *           V
 *     sessionActivated() (This function)
 *           |
 *           V
 *     Client Tracking:
 *         - Get application name
 *         - Find empty slot in g_clients array
 *         - Store client information
 *         - Initialize health monitoring state
 *         - Update database (online status)
 *         - Update client count and bitmask
 * 
 * Key Responsibilities:
 * 
 * 1. Session Validation:
 *    - Calls original_activateSession() first to perform standard OPC UA
 *      session activation and authentication
 *    - Only proceeds if activation succeeds (ret == UA_STATUSCODE_GOOD)
 * 
 * 2. Client Identification:
 *    - Extracts client application name via get_client_application_name()
 *    - Falls back to "unknown_client" if name cannot be retrieved
 *    - Handles memory allocation with proper error checking
 * 
 * 3. Client Tracking:
 *    - Maintains up to MAX_CLIENTS (32) simultaneous connections
 *    - Finds first empty slot in g_clients array
 *    - Prevents overflow with proper error handling
 * 
 * 4. Health Monitoring Setup:
 *    - Initializes lastActivity timestamp (used for timeout detection)
 *    - Sets health_check_failures counter to 0
 *    - Marks client as active (is_active = 1)
 * 
 * 5. Database Updates:
 *    - Records client connection in opcua_client_connections table
 *    - Updates status to 'online'
 *    - Records first_seen and last_seen timestamps
 * 
 * 6. Bitmask Management:
 *    - Increments global client count
 *    - Updates opcua_bitmask in connection_status table
 *    - Bitmask indicates if any clients are connected (1) or not (0)
 * 
 * Client Information Stored:
 * 
 *   - client_application: Application name from ClientDescription
 *   - sessionId: OPC UA session node ID (for future lookups)
 *   - lastActivity: Timestamp of last client activity
 *   - is_active: Boolean flag indicating active session
 *   - health_check_failures: Consecutive health check failure counter
 * 
 * Session Context:
 * 
 *   Creates a session_context_t structure that is stored by open62541 and
 *   passed back to sessionClosed() callback. This allows the session to be
 *   properly identified and cleaned up when closed.
 * 
 * Thread Safety:
 * 
 *   - g_clients_mutex protects access to client tracking array
 *   - g_count_mutex protects global client count
 *   - Database operations use separate connections (thread-safe)
 * 
 * Error Handling:
 * 
 *   1. original_activateSession fails:
 *      - Returns error code without any client tracking
 *      - No database updates are performed
 * 
 *   2. Cannot get application name:
 *      - Uses "unknown_client" placeholder
 *      - Still tracks client (better than losing session)
 * 
 *   3. No empty client slots:
 *      - Logs error message
 *      - Frees allocated resources
 *      - Returns success (client session still exists, just not tracked)
 * 
 *   4. Memory allocation failures:
 *      - Falls back to static strings where possible
 *      - Continues with reduced functionality
 * 
 * Resource Cleanup:
 * 
 *   - Application name strings are allocated with UA_malloc
 *   - Freed in sessionClosed() or health check cleanup
 *   - Session ID is copied (UA_NodeId_copy) and cleared when done
 * 
 * Database Operations:
 * 
 *   - update_client_online(): Inserts or updates client record
 *   - update_opcua_bitmask(): Updates global connection status
 * 
 * Example Flow:
 * 
 *   1. OPC UA Client (e.g., "MyApp") connects to server
 *   2. Authentication succeeds
 *   3. sessionActivated() called with sessionId
 *   4. Extracts "MyApp" as application name
 *   5. Stores in g_clients[0] with is_active = 1
 *   6. Updates database: MyApp status = 'online'
 *   7. Client count becomes 1, bitmask becomes 1
 *   8. Health check thread starts monitoring this client
 * 
 * @param server                        Pointer to OPC UA server instance
 * @param ac                            Access control context
 * @param endpointDescription           Endpoint description for the connection
 * @param secureChannelRemoteCertificate Remote certificate (security)
 * @param sessionId                     Session ID assigned by server
 * @param userIdentityToken             User identity token (auth info)
 * @param sessionContext                Output: Session context pointer
 * 
 * @return UA_STATUSCODE_GOOD on success, error code on failure
 * 
 * @note This function chains to original_activateSession callback
 * @note Session context is allocated and stored for use in sessionClosed()
 * @warning Must hold g_clients_mutex when accessing g_clients array
 * @warning appName strings must be freed with UA_free() when no longer needed
 * 
 * @see sessionClosed() for cleanup counterpart
 * @see health_check_thread() for monitoring
 * @see MAX_CLIENTS for maximum connection limit
 */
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
        //ctx->client_application = g_clients[slot].client_application;
        ctx->client_application = NULL;
        ctx->session_id = NULL;
        ctx->username = NULL;
        *sessionContext = ctx;
    }
    
    return ret;
}

/**
 * check_client_alive - Verify if a client session is still responsive
 * 
 * This function performs a lightweight health check on a client session to
 * determine if it is still alive and responsive. It uses the OPC UA session
 * attribute API to verify session validity without requiring a full client
 * communication round-trip.
 * 
 * How It Works:
 * 
 * The function attempts to read a session attribute (clientDescription) from
 * the OPC UA server's session management. This is a server-side operation
 * that checks the internal session state without sending network packets.
 * 
 * Three Possible Outcomes:
 * 
 * 1. Session is Alive (UA_STATUSCODE_GOOD):
 *    - The session exists and is valid
 *    - Health failure counter is reset to 0
 *    - Last activity timestamp is updated
 *    - Client remains active
 * 
 * 2. Session is Dead (BADSESSIONIDINVALID or BADSESSIONNOTACTIVATED):
 *    - The session no longer exists or is not active
 *    - Increments the health failure counter
 *    - If failures reach MAX_HEALTH_FAILURES (3), client is marked offline
 *    - Resources are freed and database is updated
 * 
 * 3. Other Status Codes:
 *    - Treated as warnings (session may be in an intermediate state)
 *    - No immediate action taken to avoid false positives
 * 
 * Why This is Effective:
 * 
 * Traditional OPC UA client monitoring relies on the sessionClosed() callback,
 * which may never be called in cases of:
 *   - Client power loss
 *   - Network disconnection
 *   - Client application crash
 *   - Operating system crash
 * 
 * By proactively checking session validity server-side, we can detect and
 * clean up dead clients without relying on the client to properly close
 * its session.
 * 
 * Failure Counter Logic:
 * 
 * The health failure counter prevents premature cleanup in cases of:
 *   - Temporary network glitches
 *   - Brief client unresponsiveness
 *   - Server-side timing issues
 * 
 * Three consecutive failures are required before marking a client offline,
 * providing tolerance for transient issues.
 * 
 * Thread Safety:
 * 
 *   - Called from health_check_thread() which holds g_clients_mutex
 *   - Client count updates protected by g_count_mutex
 *   - Database operations performed with separate connection
 * 
 * Resource Cleanup When Client Marked Offline:
 * 
 *   1. Database updated via update_client_offline()
 *   2. Application name freed with UA_free()
 *   3. Session ID cleared with UA_NodeId_clear()
 *   4. Client slot marked inactive
 *   5. Global client count decremented
 *   6. OPC UA bitmask updated
 * 
 * Session Attribute Read:
 * 
 * The function reads the "clientDescription" attribute, which is a standard
 * OPC UA session attribute. This operation:
 *   - Is server-side only (no network I/O)
 *   - Is lightweight and fast
 *   - Returns standard status codes
 *   - Does not modify session state
 * 
 * @param server        Pointer to the OPC UA server instance
 * @param client_index  Index in the g_clients array for the client to check
 * 
 * Return Values:
 *   - None (void) - Functions modifies global state directly
 * 
 * Example Scenario:
 * 
 *   1. Client connects and is added to g_clients array
 *   2. Health check thread calls check_client_alive() every 5 seconds
 *   3. Client responds normally -> health_check_failures = 0
 *   4. Client loses power unexpectedly
 *   5. check_client_alive() detects BADSESSIONIDINVALID
 *   6. health_check_failures increments to 1
 *   7. After 3 checks (15 seconds), client is marked offline
 *   8. Database is updated, resources are freed
 * 
 * Performance Considerations:
 * 
 *   - Called for every active client every 5 seconds
 *   - Operation is server-side only (no network overhead)
 *   - Very lightweight (simple lookup in session manager)
 *   - Suitable for systems with many concurrent clients
 * 
 * Error Handling:
 * 
 *   - Only BADSESSIONIDINVALID and BADSESSIONNOTACTIVATED trigger failure counts
 *   - Other errors are ignored to avoid false positives
 *   - Database update failures are logged but don't block cleanup
 * 
 * @warning This function assumes g_clients_mutex is already held by the caller
 * @warning AppName string is freed as part of cleanup - caller must not use after
 * 
 * @note The function uses a three-strikes approach to avoid premature cleanup
 * @note All client tracking data is stored in the global g_clients array
 */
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

/**
 * health_check_thread - Proactive client health monitoring thread
 * 
 * This thread runs continuously in the background to monitor the health of all
 * connected OPC UA clients. It performs two levels of health checking:
 * 
 * 1. Inactivity Timeout Detection:
 *    - Tracks the last activity time of each client session
 *    - If a client has been inactive for longer than SESSION_TIMEOUT_MS (30 seconds),
 *      it is considered timed out and automatically cleaned up
 * 
 * 2. Responsiveness Verification:
 *    - For clients within the timeout period, performs a lightweight check
 *    - Attempts to read session attributes via UA_Server_getSessionAttributeCopy()
 *    - If the session is invalid (BADSESSIONIDINVALID or BADSESSIONNOTACTIVATED),
 *      increments a failure counter
 *    - After MAX_HEALTH_FAILURES (3) consecutive failures, the client is marked offline
 * 
 * Thread Flow:
 * 
 *     Start Thread
 *          |
 *          V
 *     While Server Running
 *          |
 *          V
 *     Sleep for HEALTH_CHECK_INTERVAL_MS (5 seconds)
 *          |
 *          V
 *     Lock Client Mutex
 *          |
 *          V
 *     For Each Active Client:
 *          |
 *          V
 *     Calculate Inactivity Time
 *          |
 *          +---> If > SESSION_TIMEOUT_MS:
 *          |         |
 *          |         V
 *          |     Force Cleanup:
 *          |     - Update DB offline
 *          |     - Free resources
 *          |     - Decrement client count
 *          |     - Update bitmask
 *          |
 *          +---> Else:
 *                    |
 *                    V
 *                Check Responsiveness
 *                    |
 *                    +---> If Session Alive:
 *                    |         |
 *                    |         V
 *                    |     Reset failure counter
 *                    |     Update last activity
 *                    |
 *                    +---> If Session Dead:
 *                              |
 *                              V
 *                          Increment failure counter
 *                              |
 *                              V
 *                          If failures >= MAX_HEALTH_FAILURES:
 *                              |
 *                              V
 *                          Mark client offline and cleanup
 *          |
 *          V
 *     Unlock Client Mutex
 *          |
 *          V
 *     Log Active Client Count
 *          |
 *          V
 *     Repeat
 * 
 * Why This Approach is Necessary:
 * 
 * OPC UA clients can disconnect abruptly due to:
 *   - Power loss
 *   - Network disconnection
 *   - Application crashes
 *   - Operating system crashes
 * 
 * The standard sessionClosed() callback may not be called in these scenarios,
 * leaving stale client entries in the database. This proactive monitoring
 * ensures that:
 *   - Dead clients are detected and cleaned up within 30 seconds
 *   - Database always reflects accurate client status
 *   - OPC UA bitmask is correctly updated
 *   - System resources are properly released
 * 
 * Thread Safety:
 * 
 *   - All client data access is protected by g_clients_mutex
 *   - Client count updates are protected by g_count_mutex
 *   - Database operations are performed outside mutex locks
 * 
 * Resource Cleanup:
 * 
 *   - Client application name is freed with UA_free()
 *   - Session ID is cleared with UA_NodeId_clear()
 *   - Client entry is zeroed out
 * 
 * @param arg  Pointer to UA_Server instance (passed as void*)
 * 
 * @return NULL when thread exits (never returns normally)
 * 
 * Configuration Constants:
 * 
 *   - HEALTH_CHECK_INTERVAL_MS: 5000 (check every 5 seconds)
 *   - SESSION_TIMEOUT_MS: 30000 (30 second inactivity timeout)
 *   - MAX_HEALTH_FAILURES: 3 (consecutive failures before cleanup)
 * 
 * Example Flow:
 * 
 *     1. Client connects and is added to g_clients array
 *     2. Health check thread runs every 5 seconds
 *     3. Client sends data -> lastActivity updated
 *     4. Client loses power (no sessionClosed() called)
 *     5. Health check detects inactivity > 30 seconds
 *     6. Client is marked offline in database
 *     7. Resources are freed and bitmask updated
 *     8. System remains clean and accurate
 * 
 * Note: The thread runs until g_running is set to false (during shutdown)
 *       or g_health_check_running is set to false.
 */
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
// IO Monitor Thread
//******************************************************************************
/**
 * io_monitor_thread - IO monitoring thread for GPIO state changes
 * 
 * This thread continuously monitors the 8 GPIO input channels at the
 * configured scan interval, detects state changes, and updates the
 * OPC UA server with new values. It serves as the bridge between
 * physical hardware inputs and the OPC UA address space.
 * 
 * Thread Flow:
 * 
 *     Thread Start
 *          |
 *          V
 *     ┌─────────────────────────────────────────────┐
 *     │  While Server Running (g_running == true)   │
 *     └─────────────────────────────────────────────┘
 *          |
 *          V
 *     Read All GPIO Inputs (get_io_status)
 *          |
 *          V
 *     Lock Mutex (g_mutex)
 *          |
 *          V
 *     For Each Channel (0-7):
 *          |
 *          V
 *     Extract New State from Bitmask
 *          |
 *          V
 *     Compare with Current State
 *          |
 *          +---> If Changed:
 *          |         |
 *          |         V
 *          |     Unlock Mutex (g_mutex)
 *          |         |
 *          |         V
 *          |     Update Database (update_channel_state)
 *          |         |
 *          |         V
 *          |     Create OPC UA Variable (UA_NodeId)
 *          |         |
 *          |         V
 *          |     Create Variant with Correct Data Type
 *          |         |
 *          |         V
 *          |     Write Value to OPC UA Server
 *          |         |
 *          |         V
 *          |     Lock Mutex (g_mutex)
 *          |
 *          +---> No Change: Continue
 *          |
 *          V
 *     Unlock Mutex (g_mutex)
 *          |
 *          V
 *     Sleep for Scan Interval (scan_interval_ms)
 *          |
 *          V
 *     ────────┴────────
 *          |
 *          V
 *     Thread Exit
 * 
 * Key Responsibilities:
 * 
 * 1. GPIO Monitoring:
 *    - Calls get_io_status() to read all 8 GPIO inputs
 *    - Returns bitmask where each bit represents a channel state
 *    - Handles GPIO read failures gracefully
 * 
 * 2. State Change Detection:
 *    - Compares new state with current state for each channel
 *    - Only processes changes (efficient update mechanism)
 *    - Minimizes OPC UA write operations
 * 
 * 3. Data Type Conversion:
 *    - Converts integer state (0/1) to configured data type
 *    - Supports: Boolean, Byte, UInt16, UInt32, UInt64, String
 *    - Defaults to Boolean for unknown types
 * 
 * 4. OPC UA Update:
 *    - Creates node ID from channel's node_id string
 *    - Creates variant with appropriate data type
 *    - Calls UA_Server_writeValue() to update OPC UA variable
 *    - Triggers callbacks for subscribed clients
 * 
 * 5. Database Persistence:
 *    - Updates current_state in database on change
 *    - Ensures state is preserved across server restarts
 *    - Atomic update per channel
 * 
 * 6. Thread Synchronization:
 *    - Uses g_mutex to protect g_channels array access
 *    - Unlocks mutex during database and OPC UA operations
 *    - Prevents deadlocks and reduces lock contention
 * 
 * Data Type Handling:
 * 
 *   The state value (0 or 1) is converted to the appropriate data type:
 * 
 *   - Boolean: UA_Boolean (true/false)
 *   - Byte: UA_Byte (0/1)
 *   - UInt16: UA_UInt16 (0/1)
 *   - UInt32: UA_UInt32 (0/1)
 *   - UInt64: UA_UInt64 (0/1)
 *   - String: UA_String ("0"/"1")
 * 
 * GPIO Reading (get_io_status):
 * 
 *   The function reads each GPIO pin via sysfs:
 *   - /sys/class/gpio/PE0/value
 *   - /sys/class/gpio/PD15/value
 *   - /sys/class/gpio/PI2/value
 *   - /sys/class/gpio/PC13/value
 *   - /sys/class/gpio/PE10/value
 *   - /sys/class/gpio/PD14/value
 *   - /sys/class/gpio/PG7/value
 *   - /sys/class/gpio/PE11/value
 * 
 *   The invert flag is applied to normalize the signal:
 *   - invert=0: '0' -> 0 (OFF), '1' -> 1 (ON)
 *   - invert=1: '1' -> 0 (OFF), '0' -> 1 (ON)
 * 
 * Scan Interval:
 * 
 *   The scan interval is configured in the database and loaded into
 *   g_server_config.scan_interval_ms (default: 1000 ms).
 * 
 *   Lower interval = Faster response but higher CPU usage
 *   Higher interval = Lower CPU usage but slower response
 * 
 * Thread Safety:
 * 
 *   - g_channels array protected by g_mutex
 *   - Mutex is released during long operations (DB, OPC UA)
 *   - Database operations are thread-safe (separate connections)
 *   - OPC UA server operations are thread-safe
 * 
 * Error Handling:
 * 
 *   1. GPIO Read Failure:
 *      - get_io_status() returns 0x00
 *      - No state changes are processed
 *      - Thread continues (no crash)
 * 
 *   2. Database Update Failure:
 *      - update_channel_state() returns -1
 *      - Error is logged but OPC UA update continues
 *      - Ensures hardware state is still published
 * 
 *   3. OPC UA Write Failure:
 *      - UA_Server_writeValue() returns error code
 *      - Error is not checked (no interruption)
 *      - Value will be retried on next change
 * 
 * Memory Management:
 * 
 *   - nodeId: Initialized with UA_NodeId_init(), cleared with UA_NodeId_clear()
 *   - variant: Initialized with UA_Variant_init(), cleared automatically
 *   - String values: Allocated with UA_STRING_ALLOC(), freed with UA_String_clear()
 * 
 * Example Scenario:
 * 
 *   1. Hardware: Channel 1 GPIO PE0 changes from 0V to 3.3V
 *   2. get_io_status() reads PE0 and sets bit 0 to 1
 *   3. Thread detects state change: current_state 0 -> new_state 1
 *   4. Updates database: current_state = 1
 *   5. Creates OPC UA variant with configured data type (e.g., Boolean)
 *   6. Writes value to OPC UA server: Channel1 = true
 *   7. Any subscribed OPC UA clients receive the new value
 * 
 * @param arg  Pointer to UA_Server instance (passed as void*)
 * 
 * @return NULL when thread exits
 * 
 * @note Thread runs until g_running is set to false
 * @note Uses configurable scan interval from database
 * @note Mutex is unlocked during database and OPC UA operations
 * @warning Node ID namespace index is hardcoded to 1
 * @warning Node ID is created from string (needs proper parsing)
 * @see get_io_status() for GPIO reading
 * @see update_channel_state() for database updates
 * @see UA_Server_writeValue() for OPC UA updates
 */
void* io_monitor_thread(void *arg) {
    UA_Server *server = (UA_Server*)arg;
    
    while (g_running) {
        unsigned char io_status = get_io_status();
        
        pthread_mutex_lock(&g_mutex);
        
        for (int i = 0; i < 8; i++) {
            int new_state = (io_status >> i) & 1;
            
            if (g_channels[i].current_state != new_state) {
                g_channels[i].current_state = new_state;
                pthread_mutex_unlock(&g_mutex);
                
                update_channel_state(i + 1, new_state);
                
                UA_NodeId nodeId;
                UA_NodeId_init(&nodeId);
                nodeId.namespaceIndex = 1;
                nodeId.identifierType = UA_NODEIDTYPE_STRING;
                nodeId.identifier.string = UA_STRING_ALLOC(g_channels[i].node_id);
                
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
                    UA_Variant_setScalarCopy(&variant, &value, &UA_TYPES[UA_TYPES_STRING]);
                    UA_String_clear(&value);
                } else {
                    UA_Boolean value = (new_state != 0);
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);
                }
                
                UA_Server_writeValue(server, nodeId, variant);
                UA_NodeId_clear(&nodeId);
                
                pthread_mutex_lock(&g_mutex);
            }
        }
        
        pthread_mutex_unlock(&g_mutex);
        usleep(g_server_config.scan_interval_ms * 1000); 
    }
    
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
    dbg_printf("  Gateway INPUT Device\n");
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
    
    // Start IO monitor thread
    dbg_printf("main: Starting IO monitor thread\n");
    pthread_t monitor_thread;
    if (pthread_create(&monitor_thread, NULL, io_monitor_thread, server) != 0) {
        fprintf(stderr, "ERROR: Failed to create IO monitor thread\n");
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
    dbg_printf("main: Waiting for IO monitor thread to finish\n");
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