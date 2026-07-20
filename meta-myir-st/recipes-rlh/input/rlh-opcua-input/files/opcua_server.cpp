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

// Function pointer variables for callback chaining (declared here, defined later)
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
    char ca_file[256];     /**< Path to DER certificate file */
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

/* Session context to store client identifiers */
typedef struct {
    char *session_id;          /* Unique session ID (string) */
    char *username;            /* Username from UserIdentityToken (if any) */
    char *client_application;  /* Application name from client description */
} session_context_t;

// Global variables
static server_config_t g_server_config;     /**< Global server configuration */
static channel_config_t g_channels[8];      /**< Global channel configurations */
static UA_Boolean g_running = true;         /**< Server running flag */
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;  /**< Mutex for thread safety */

// ============================================================================
//  FUNCTION PROTOTYPES  (all functions declared before use)
// ============================================================================

// Database helpers
MYSQL* db_connect(void);
int load_server_config(server_config_t *config);
int load_channel_configs(channel_config_t *channels);
int update_channel_state(int channel_number, int new_state);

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
static void update_client_online(const char *client_application);
static void update_client_offline(const char *client_application);
static void update_opcua_bitmask(int online_count);
static void sessionClosed(UA_Server *server, UA_AccessControl *ac,
                          const UA_NodeId *sessionId, void *sessionContext);
static UA_StatusCode sessionActivated(UA_Server *server, UA_AccessControl *ac,
                                      const UA_EndpointDescription *endpointDescription,
                                      const UA_ByteString *secureChannelRemoteCertificate,
                                      const UA_NodeId *sessionId,
                                      const UA_ExtensionObject *userIdentityToken,
                                      void **sessionContext);

// Thread and signal handling
void* io_monitor_thread(void *arg);
static void stop_handler(int sig);


static void init_openssl(void);
static int is_trustlist_directory_empty(void);


// ============================================================================
//  END OF FUNCTION PROTOTYPES
// ============================================================================
/**
 * redirect_output - Redirect stdout and stderr to log file
 * 
 * This redirects all output (printf, fprintf, and open62541's default logs)
 * to /var/log/opcua/opcua_server.log
 * 
 * @return 0 on success, -1 on failure
 */
static int redirect_output(void) {
    // Create log directory if it doesn't exist
    struct stat st = {0};
    if (stat(LOG_DIR, &st) == -1) {
        if (mkdir(LOG_DIR, 0755) != 0) {
            fprintf(stderr, "Failed to create log directory: %s\n", LOG_DIR);
            return -1;
        }
    }
    
    char log_path[512];
    snprintf(log_path, sizeof(log_path), "%s/%s", LOG_DIR, LOG_FILE);
    
    // Open log file for appending
    int log_fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (log_fd < 0) {
        fprintf(stderr, "Failed to open log file: %s\n", log_path);
        return -1;
    }
    
    // Redirect stdout to log file
    if (dup2(log_fd, STDOUT_FILENO) < 0) {
        fprintf(stderr, "Failed to redirect stdout\n");
        close(log_fd);
        return -1;
    }
    
    // Redirect stderr to log file
    if (dup2(log_fd, STDERR_FILENO) < 0) {
        fprintf(stderr, "Failed to redirect stderr\n");
        close(log_fd);
        return -1;
    }
    
    // Close the original file descriptor (dup2 made a copy)
    close(log_fd);
    
    // Make stdout and stderr line buffered for real-time logging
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

// Initialize OpenSSL once at program startup (call this in main)
static void init_openssl(void) {
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
}

// Function to check if a file is a valid DER X.509 certificate using OpenSSL
#if 0
static int is_valid_der_cert(const char *filepath) {
    FILE *fp = fopen(filepath, "rb");
    if (!fp) return 0;
    
    // Read the entire file into memory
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
    
    // Try to parse as DER X.509 certificate using OpenSSL
    const unsigned char *p = data;
    X509 *cert = d2i_X509(NULL, &p, (long)file_size);
    
    int valid = 0;
    if (cert) {
        // Additional validation: check if it's a valid certificate
        // (not expired, basic constraints, etc. - optional)
        
        // Check if it has a subject and issuer
        if (X509_get_subject_name(cert) && X509_get_issuer_name(cert)) {
            valid = 1;
        }
        
        X509_free(cert);
    } else {
        // Log the specific OpenSSL error for debugging
        unsigned long err = ERR_get_error();
        char err_buf[256];
        ERR_error_string_n(err, err_buf, sizeof(err_buf));
        fprintf(stderr, "Invalid DER cert: %s - %s\n", filepath, err_buf);
    }
    
    free(data);
    return valid;
}
#endif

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
        // Check if it has subject and issuer
        if (X509_get_subject_name(cert) && X509_get_issuer_name(cert)) {
            // Check if it's a CA certificate (basic constraints)
            int is_ca = 0;
            
            // Use the correct OpenSSL 1.1.x API
            BASIC_CONSTRAINTS *bc = (BASIC_CONSTRAINTS *)X509_get_ext_d2i(
                cert, NID_basic_constraints, NULL, NULL);
            
            if (bc) {
                is_ca = bc->ca;
                BASIC_CONSTRAINTS_free(bc);
            }
            
            // Accept both CA and non-CA certs
            valid = 1;
            
            if (!is_ca) {
                fprintf(stderr, "Warning: Non-CA certificate in trustlist: %s\n", filepath);
            }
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

// Function to load all valid certificates from trustlist directory
static int load_trustlist_certs(UA_ByteString **trustList, size_t *trustListSize) {
    const char *trust_dir = "/etc/ssl/opcua/certs/trustlist/";
    DIR *dir;
    struct dirent *entry;
    struct stat statbuf;
    char filepath[1024];
    UA_ByteString *certs = NULL;
    size_t count = 0;
    
    // Initialize OpenSSL (call this once at program startup)
    init_openssl();
    
    // Open directory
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
        
        // Use the most thorough validation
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
        
        // Load the certificate file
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


// Function to check if trustlist directory is empty (or doesn't exist)
static int is_trustlist_directory_empty(void) {
    const char *trust_dir = "/etc/ssl/opcua/certs/trustlist/";
    DIR *dir = opendir(trust_dir);
    
    if (!dir) {
        // Directory doesn't exist - treat as empty
        return 1;
    }
    
    struct dirent *entry;
    int has_files = 0;
    
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Check if it's a regular file
        char filepath[1024];
        snprintf(filepath, sizeof(filepath), "%s%s", trust_dir, entry->d_name);
        
        struct stat statbuf;
        if (stat(filepath, &statbuf) == 0 && S_ISREG(statbuf.st_mode)) {
            has_files = 1;
            break;
        }
    }
    
    closedir(dir);
    return !has_files; // Returns 1 if empty, 0 if has files
}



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
                 
        // Check if certificate files exist on disk AND trustlist directory has certificates
        int cert_files_exist = (access(config->cert_file, F_OK) == 0 && 
                                access(config->key_file, F_OK) == 0);
        
        // Check if trustlist directory is not empty (has at least one certificate)
        int trustlist_has_certs = !is_trustlist_directory_empty();
        
        // cert_available is true only if both server cert/key exist AND trustlist has certs
        config->cert_available = (cert_files_exist && trustlist_has_certs) ? 1 : 0;        
        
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
    // dbg_printf("set_variant_value: state=%d, type=%s\n",
    //            state, data_type_str);

    /* Clear any existing content first */
    UA_Variant_clear(variant);

    if(strcmp(data_type_str, "Boolean") == 0) {
        UA_Boolean value = (state != 0);

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_BOOLEAN]);

        //dbg_printf("set_variant_value: Set Boolean: %d\n", value);
    }
    else if(strcmp(data_type_str, "Byte") == 0) {
        UA_Byte value = (UA_Byte)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_BYTE]);

        //dbg_printf("set_variant_value: Set Byte: %u\n", value);
    }
    else if(strcmp(data_type_str, "UInt16") == 0) {
        UA_UInt16 value = (UA_UInt16)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_UINT16]);

        //dbg_printf("set_variant_value: Set UInt16: %u\n", value);
    }
    else if(strcmp(data_type_str, "UInt32") == 0) {
        UA_UInt32 value = (UA_UInt32)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_UINT32]);

        //dbg_printf("set_variant_value: Set UInt32: %u\n", value);
    }
    else if(strcmp(data_type_str, "UInt64") == 0) {
        UA_UInt64 value = (UA_UInt64)state;

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_UINT64]);

        //dbg_printf("set_variant_value: Set UInt64: %llu\n",
        //           (unsigned long long)value);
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

        //dbg_printf("set_variant_value: Set String: %s\n",
        //           str_value);
    }
    else {
        UA_Boolean value = (state != 0);

        UA_Variant_setScalarCopy(
            variant,
            &value,
            &UA_TYPES[UA_TYPES_BOOLEAN]);

        //dbg_printf("set_variant_value: Unknown type, default Boolean: %d\n",
        //           value);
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
    //dbg_printf("readChannel: Reading channel index %d\n", channel_index);
    
    pthread_mutex_lock(&g_mutex);
    int state = g_channels[channel_index].current_state;
    const char* data_type = g_channels[channel_index].data_type;
    pthread_mutex_unlock(&g_mutex);
    
    //dbg_printf("readChannel: Channel %d state=%d, type=%s\n", 
    //           channel_index+1, state, data_type);
    
    // Set the variant value based on data type
    set_variant_value(&dataValue->value, state, data_type);
    dataValue->hasValue = true;
    dataValue->hasServerTimestamp = true;
    dataValue->serverTimestamp = UA_DateTime_now();
    
    //dbg_printf("readChannel: Completed successfully\n");
    return UA_STATUSCODE_GOOD;
}


/**
 * parse_node_id_from_string - Parse a node ID string like "ns=2;s=Channel2" or "ns=2;i=1001"
 * 
 * @param str  The full node ID string (e.g., "ns=2;s=Channel2")
 * @param default_ns  Namespace index to use if not specified in the string
 * 
 * @return UA_NodeId  The parsed node ID, or UA_NODEID_NULL on error.
 */
UA_NodeId parse_node_id_from_string(const char *str, UA_UInt16 default_ns) {
    UA_NodeId nodeId = UA_NODEID_NULL;
    
    if (!str || !str[0]) return nodeId;
    
    int ns = default_ns;
    char type = 's';
    char identifier[256] = {0};
    
    // Try to parse "ns=X;Y=..." format
    if (sscanf(str, "ns=%d;%c=%255s", &ns, &type, identifier) >= 2) {
        // Successfully parsed
    } else {
        // No "ns=..." prefix – treat the whole string as a string identifier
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
        // Unsupported type – return null
        return UA_NODEID_NULL;
    }
    
    return nodeId;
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
        
        UA_NodeId nodeId = parse_node_id_from_string(channels[i].node_id, g_channelNamespace);
        if (UA_NodeId_isNull(&nodeId)) {
            dbg_printf("Error: Failed to parse node ID for channel %d\n", i+1);
            continue;
        }
        
        // nodeId.identifier.string = UA_STRING_ALLOC(channels[i].node_id);
        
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
                                            
        UA_String_clear(&nodeId.identifier.string);  
        
        if(ret == UA_STATUSCODE_GOOD) {       
            dbg_printf("  ✓ Added OPC UA variable for channel %d: %s (type: %s)\n", 
                   i+1, channels[i].node_id, channels[i].data_type);
            dbg_printf("add_channel_variables: Added channel %d with node ID %s\n", 
                       i+1, channels[i].node_id);
        }
        else {
            dbg_printf("✗ Failed: %s\n", UA_StatusCode_name(ret));
            UA_free(context);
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

/**
 * @brief Load a binary file into a UA_ByteString.
 *
 * This function reads the entire content of a file specified by `path` into a
 * newly allocated `UA_ByteString`. It is typically used to load DER‑encoded
 * certificates or private keys for OPC UA security.
 *
 * @param path  The file system path to the file to be read.
 *
 * @return A `UA_ByteString` containing the file data. If the file cannot be
 *         opened, the size is zero, or memory allocation fails, the returned
 *         `UA_ByteString` will be empty (`.data` = `NULL`, `.length` = 0).
 *
 * @note The caller is responsible for freeing the returned `UA_ByteString`
 *       using `UA_ByteString_clear()` to avoid memory leaks.
 *
 * @warning The function does not check whether the file content is valid
 *          DER‑encoded data; it only reads raw bytes.
 *
 * @sa UA_ByteString_clear
 */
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

/**
 * @brief Configure the OPC UA server security parameters and create a single endpoint.
 *
 * This function applies the security settings retrieved from the database
 * (via `server_config_t`) to the OPC UA server. It takes care of:
 *
 * - Extracting the listening port from the endpoint URL.
 * - Validating the compatibility of the selected security policy and mode.
 * - Loading the server certificate and private key (if required).
 * - Generating all possible endpoints via `UA_ServerConfig_setDefaultWithSecurityPolicies`.
 * - Filtering the endpoints to keep **exactly one** that matches the chosen
 *   `security_policy` and `security_mode`.
 * - Overriding the application description, session timeout, and access control
 *   settings (Anonymous or UserName authentication).
 * - Ensuring the remaining endpoint has the correct user token policies.
 *
 * @param server  Pointer to the OPC UA server instance.
 * @param config  Pointer to the server configuration structure that holds
 *                the desired security, authentication and endpoint settings.
 *
 * @note The certificate and private key are loaded only when a non‑"None"
 *       security policy is selected and the files are available. If loading
 *       fails, the function falls back to the "None" policy.
 *
 * @note Endpoint filtering discards all endpoints that do not exactly match
 *       the user‑selected policy and mode. This guarantees that the server
 *       exposes only a single endpoint with the desired security level.
 *
 * @warning If the security policy is not "None", the server certificate and
 *          private key must be present and valid. Otherwise the fallback to
 *          "None" occurs.
 *
 * @return The function does not return a value. It logs errors and warnings
 *         via the `dbg_printf` macro.
 */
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
    
    // --- 解析端口 ---
    UA_UInt16 port = 4840;
    const char *colon = strrchr(server_endpoint, ':');
    if (colon) {
        port = (UA_UInt16)atoi(colon + 1);
    }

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
    
    // --- 获取期望的策略 URI 和模式 ---
    const char* expected_policy_uri = get_security_policy_uri(security_policy);
    UA_MessageSecurityMode expected_mode = get_security_mode(security_mode);
    
    // Prepare the trust list (array of one CA cert)
    UA_ByteString *trustList = NULL;
    size_t trustListSize = 0;
    
     // Load all certificates from trustlist directory
    if (cert_available && strcmp(security_policy, "None") != 0) {
        if (load_trustlist_certs(&trustList, &trustListSize) != 0) {
            dbg_printf("Warning: Failed to load trustlist certificates\n");
        } else {
            dbg_printf("Loaded %zu certificate(s) from trustlist directory\n", trustListSize);
            
            // If no certificates were loaded, disable security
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

    // --- 使用 setDefaultWithSecurityPolicies 创建所有端点（包括 None） ---
    retval = UA_ServerConfig_setDefaultWithSecurityPolicies(
        server_config,
        port,
        &certificate,
        &privateKey,
        trustList, trustListSize,
        issuerList, issuerListSize,
        NULL, 0
    );
    
    // Clear certificates AFTER server config is set (only if successful)
    if (retval == UA_STATUSCODE_GOOD) {
        UA_ByteString_clear(&certificate);
        UA_ByteString_clear(&privateKey);
    }

    if (retval != UA_STATUSCODE_GOOD) {
        dbg_printf("ERROR: UA_ServerConfig_setDefaultWithSecurityPolicies failed: %s\n", UA_StatusCode_name(retval));
        return;
    }

    // --- Debug: Print all created endpoints ---
    dbg_printf("\n📋 All created endpoints from open62541:\n");
#ifdef DEBUG    
    for (size_t i = 0; i < server_config->endpointsSize; i++) {
        UA_EndpointDescription *ep = &server_config->endpoints[i];
        dbg_printf("  [%zu] Mode=%d, Policy='%.*s' (len=%zu)\n", 
                   i, 
                   ep->securityMode,
                   (int)ep->securityPolicyUri.length,
                   ep->securityPolicyUri.data,
                   ep->securityPolicyUri.length);
    }
#endif
    // --- 覆盖应用描述 ---
    UA_String_clear(&server_config->applicationDescription.applicationName.text);
    server_config->applicationDescription.applicationName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)server_name);
    
    UA_String_clear(&server_config->applicationDescription.applicationUri);
    server_config->applicationDescription.applicationUri = UA_STRING_ALLOC(server_uri);

    // ---------- 过滤端点：只保留与用户配置匹配的一个 ----------
    size_t new_size = 0;
    UA_EndpointDescription *new_endpoints = NULL;

    dbg_printf("\n🔍 Filtering endpoints:\n");
    dbg_printf("  Expected policy: %s\n", expected_policy_uri);
    dbg_printf("  Expected mode: %d\n", expected_mode);
    dbg_printf("  Total endpoints: %zu\n", server_config->endpointsSize);

    for (size_t i = 0; i < server_config->endpointsSize; i++) {
        UA_EndpointDescription *ep = &server_config->endpoints[i];

        // ✅ FIX: Use length-aware comparison with UA_String_equal
        UA_String expected_policy_string = UA_STRING_ALLOC(expected_policy_uri);
        int policy_match = UA_String_equal(&ep->securityPolicyUri, &expected_policy_string);
        UA_String_clear(&expected_policy_string);
        
        int mode_match = (ep->securityMode == expected_mode);

        dbg_printf("  Endpoint %zu: policy='%.*s' (len=%zu), mode=%d → match=%d\n", 
                   i,
                   (int)ep->securityPolicyUri.length,
                   ep->securityPolicyUri.data,
                   ep->securityPolicyUri.length,
                   ep->securityMode,
                   policy_match && mode_match);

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

    // Check if any endpoints were found
    if (new_size == 0) {
        dbg_printf("❌ ERROR: No matching endpoint found! Keeping all endpoints as fallback.\n");
        dbg_printf("  Requested policy: %s\n", expected_policy_uri);
        dbg_printf("  Requested mode: %d\n", expected_mode);
        // Don't filter - keep all endpoints to ensure server works
        // Just update the endpoint URLs
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_String_clear(&server_config->endpoints[i].endpointUrl);
            server_config->endpoints[i].endpointUrl = UA_STRING_ALLOC(server_endpoint);
        }
    } else {
        // Replace endpoints with filtered list
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_EndpointDescription_clear(&server_config->endpoints[i]);
        }
        UA_free(server_config->endpoints);
        
        server_config->endpoints = new_endpoints;
        server_config->endpointsSize = new_size;

        dbg_printf("✅ Filtered to %zu endpoint(s)\n", new_size);

        // 覆盖所有端点的 URL
        for (size_t i = 0; i < server_config->endpointsSize; i++) {
            UA_String_clear(&server_config->endpoints[i].endpointUrl);
            server_config->endpoints[i].endpointUrl = UA_STRING_ALLOC(server_endpoint);
        }
    }

    // --- 设置会话超时 ---
    server_config->maxSessionTimeout = config->timeout_ms > 0 ? config->timeout_ms : 3600000;

    // --- 配置访问控制 ---
    server_config->accessControl.clear(&server_config->accessControl);
    
    if (strcmp(auth_type, "UserName") == 0) {
        UA_UsernamePasswordLogin login;
        memset(&login, 0, sizeof(UA_UsernamePasswordLogin));
        login.username = UA_STRING_ALLOC(username);
        login.password = UA_STRING_ALLOC(password);
        
        if (strcmp(security_mode, "None") != 0) {
            UA_String userTokenPolicy =  UA_STRING((char *)expected_policy_uri);    
            retval = UA_AccessControl_default(server_config, false,  &userTokenPolicy, 1, &login);
        }
        else {
            retval = UA_AccessControl_default(server_config, false,  NULL, 1, &login);    
        }
        
        //retval = UA_AccessControl_default(server_config, false,  &userTokenPolicy, 1, &login);
        
        UA_String_clear(&login.username);
        UA_String_clear(&login.password);
        dbg_printf("AccessControl userTokenPoliciesSize = %zu\n", server_config->accessControl.userTokenPoliciesSize);
#ifdef DEBUG
        for(size_t i = 0; i < server_config->accessControl.userTokenPoliciesSize; i++) {
            UA_UserTokenPolicy *p = &server_config->accessControl.userTokenPolicies[i];
            dbg_printf("Policy[%zu]: type=%d policyUri='%.*s'\n", i, p->tokenType, (int)p->securityPolicyUri.length, p->securityPolicyUri.data);
        }
#endif        
    } else {
        retval = UA_AccessControl_default(server_config, true, NULL, 0, NULL);
    }

    if (retval != UA_STATUSCODE_GOOD) {
        dbg_printf("ERROR: Failed to set access control: %s\n", UA_StatusCode_name(retval));
    }

    // --- 复制用户令牌策略 ---
    for (size_t i = 0; i < server_config->endpointsSize; i++) {
        // Clear existing token policies
        for (size_t j = 0; j < server_config->endpoints[i].userIdentityTokensSize; j++) {
            UA_UserTokenPolicy_clear(&server_config->endpoints[i].userIdentityTokens[j]);
        }
        UA_free(server_config->endpoints[i].userIdentityTokens);
        
        // Copy from access control
        server_config->endpoints[i].userIdentityTokensSize = server_config->accessControl.userTokenPoliciesSize;
        server_config->endpoints[i].userIdentityTokens = (UA_UserTokenPolicy*)UA_Array_new(
            server_config->accessControl.userTokenPoliciesSize,
            &UA_TYPES[UA_TYPES_USERTOKENPOLICY]);
        for (size_t j = 0; j < server_config->accessControl.userTokenPoliciesSize; j++) {
            UA_UserTokenPolicy_copy(&server_config->accessControl.userTokenPolicies[j],
                                    &server_config->endpoints[i].userIdentityTokens[j]);
        }
    }
#ifdef DEBUG    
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
    dbg_printf("  Listening port: %d\n", port);
    dbg_printf("========================================\n");

    dbg_printf(">>> configure_security: EXIT\n");
    
    for (size_t i = 0; i < server_config->endpointsSize; i++) {
        UA_EndpointDescription *ep = &server_config->endpoints[i];
        dbg_printf("  [%zu] Mode=%d, Policy='%.*s' (len=%zu)\n", 
                   i, 
                   ep->securityMode,
                   (int)ep->securityPolicyUri.length,
                   ep->securityPolicyUri.data,
                   ep->securityPolicyUri.length);
    }
#endif
    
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
    // dbg_printf("io_monitor_thread: Started\n");
    
    // Add a counter for 10-second interval
    int cycle_counter = 0;
    // Calculate how many scan intervals make 10 seconds
    int intervals_per_10s = 10000 / g_server_config.scan_interval_ms; // 10 seconds in ms / scan interval
    
    while (g_running) {
        unsigned char io_status = get_io_status();
        //dbg_printf("io_monitor_thread: IO status = 0x%02X\n", io_status);
        
        pthread_mutex_lock(&g_mutex);
        
        for (int i = 0; i < 8; i++) {
            int new_state = (io_status >> i) & 1;
            
            //if (g_channels[i].current_state != new_state) {
                //dbg_printf("io_monitor_thread: Channel %d changed: %d -> %d\n", 
                //           i+1, g_channels[i].current_state, new_state);
                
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
                    UA_Variant_setScalarCopy(&variant, &value, &UA_TYPES[UA_TYPES_STRING]);
                    UA_String_clear(&value);
                } else {
                    // Default to Boolean
                    UA_Boolean value = (new_state != 0);
                    UA_Variant_setScalar(&variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);
                }
                
                UA_Server_writeValue(server, nodeId, variant);
                UA_NodeId_clear(&nodeId);
                
                // dbg_printf("Channel %d (%s) state changed to %d (type: %s)\n", 
                //        i + 1, g_channels[i].channel_name, new_state, g_channels[i].data_type);
                // 
                // dbg_printf("io_monitor_thread: Updated channel %d in OPC UA server\n", i+1);
                
                pthread_mutex_lock(&g_mutex);  // Re-lock for next iteration
            //}
        }
        
        pthread_mutex_unlock(&g_mutex);
        //dbg_printf("io_monitor_thread: Sleeping for %d ms\n", g_server_config.scan_interval_ms);
        usleep(g_server_config.scan_interval_ms * 1000); 
    }
    
    //dbg_printf("io_monitor_thread: Exiting\n");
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

/* ============================================================
 *  Client counting via session callbacks (open62541 1.4)
 * ============================================================ */
static int g_client_count = 0;
static pthread_mutex_t g_count_mutex = PTHREAD_MUTEX_INITIALIZER;

static void update_opcua_bitmask(int online_count) {
    MYSQL *conn = db_connect();
    if (!conn) return;

    // Set opcua_bitmask: 1 if at least one client online, else 0
    int opcua_bit = (online_count > 0) ? 1 : 0;

    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE connection_status SET opcua_bitmask = %d WHERE id = 1",
             opcua_bit);

    mysql_query(conn, query);
    
    mysql_close(conn);
}


static void
sessionClosed(UA_Server *server,
              UA_AccessControl *ac,
              const UA_NodeId *sessionId,
              void *sessionContext) {
    if (original_closeSession)
        original_closeSession(server, ac, sessionId, sessionContext);

    pthread_mutex_lock(&g_count_mutex);
    if (g_client_count > 0) g_client_count--;
    pthread_mutex_unlock(&g_count_mutex);
    
    update_opcua_bitmask(g_client_count); 
    dbg_printf("❌ Client disconnected. Total: %d\n", g_client_count);

    if (sessionContext) {
        session_context_t *ctx = (session_context_t*)sessionContext;
        if (ctx->client_application) {
            update_client_offline(ctx->client_application);
            UA_free(ctx->client_application); 
        }
        UA_free(ctx);
    }
}

static UA_StatusCode
sessionActivated(UA_Server *server,
                 UA_AccessControl *ac,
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

    pthread_mutex_lock(&g_count_mutex);
    g_client_count++;
    pthread_mutex_unlock(&g_count_mutex);
    dbg_printf("✅ Client connected. Total: %d\n", g_client_count);
    
    update_opcua_bitmask(g_client_count); 
    // Extract application name
    char *appName = get_client_application_name(server, sessionId);
    if (appName) {
        dbg_printf("Client application: %s\n", appName);
        update_client_online(appName);
    } else {
        dbg_printf("Warning: No client application name; skipping DB entry\n");
    }

    // Store appName in session context for offline update
    session_context_t *ctx = (session_context_t*)UA_malloc(sizeof(session_context_t));
    if (ctx) {
        ctx->client_application = appName;   // transfer ownership
        *sessionContext = ctx;
    } else {
        if (appName) UA_free(appName);
    }

    return ret;
}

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

    if (mysql_query(conn, query))
        dbg_printf("DB online update failed: %s\n", mysql_error(conn));
    mysql_close(conn);
}


static void update_client_offline(const char *client_application) {
    if (!client_application) return;
    MYSQL *conn = db_connect();
    if (!conn) return;

    char query[512], esc_app[256];
    mysql_real_escape_string(conn, esc_app, client_application, strlen(client_application));
    snprintf(query, sizeof(query),
             "UPDATE opcua_client_connections SET status = 'offline' WHERE client_application = '%s'",
             esc_app);

    if (mysql_query(conn, query))
        dbg_printf("DB offline update failed: %s\n", mysql_error(conn));
    mysql_close(conn);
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
    
    // Redirect all output to log file FIRST
#if 0    
    if (redirect_output() != 0) {
        fprintf(stderr, "Warning: Failed to redirect output to log file\n");
        // Continue anyway - logs will go to console
    }
    
    // Write startup header to log
    write_log_header();
#endif    
    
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
#ifdef DEBUG    
    if (strcmp(g_server_config.auth_type, "UserName") == 0) {
        dbg_printf("  Username: %s\n", g_server_config.username);
        dbg_printf("  Password: %s\n", "********");
    }
#endif    
    dbg_printf("  Session Timeout: %d ms\n", g_server_config.timeout_ms);
    dbg_printf("  Scan Interval: %d ms\n", g_server_config.scan_interval_ms);
    dbg_printf("  Certificates Available: %s\n", g_server_config.cert_available ? "YES" : "NO");
    dbg_printf("\n  Channels:\n");
#ifdef DEBUG    
    for (int i = 0; i < 8; i++) {
        dbg_printf("    %d: %s (type=%s, invert=%d, node=%s)\n", 
               i+1, g_channels[i].channel_name, g_channels[i].data_type,
               g_channels[i].invert, g_channels[i].node_id);
    }
#endif    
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
    
    add_channel_variables(server, g_channels);
    
    UA_ServerConfig *config = UA_Server_getConfig(server);
    
    // Save the original callbacks (set by UA_AccessControl_default)
    original_activateSession = config->accessControl.activateSession;
    original_closeSession = config->accessControl.closeSession;
    
    // Override with your chained versions
    config->accessControl.activateSession = sessionActivated;
    config->accessControl.closeSession = sessionClosed;
    
    // Start IO monitor thread
    dbg_printf("main: Starting IO monitor thread\n");
    pthread_t monitor_thread;
    if (pthread_create(&monitor_thread, NULL, io_monitor_thread, server) != 0) {
        fprintf(stderr, "ERROR: Failed to create IO monitor thread\n");
        dbg_printf("main: ERROR: Failed to create IO monitor thread\n");
        UA_Server_delete(server);
        return 1;
    }
    
#ifdef DEBUG    
    if (strcmp(g_server_config.auth_type, "UserName") == 0) {
        dbg_printf("  Required Username: %s\n", g_server_config.username);
    }
#endif    
    
    // Run the OPC UA server (blocks until g_running is false)
    dbg_printf("main: Starting OPC UA server run loop\n");
    UA_StatusCode retval = UA_Server_run(server, &g_running);

#ifdef DEBUG    
    if (retval != UA_STATUSCODE_GOOD) {
        fprintf(stderr, "ERROR: OPC UA server stopped with error: %s\n", 
                UA_StatusCode_name(retval));
        dbg_printf("main: Server stopped with error: %s\n", UA_StatusCode_name(retval));
    } else {
        dbg_printf("main: Server stopped successfully\n");
    }
#endif    
    
    return retval == UA_STATUSCODE_GOOD ? 0 : 1;
}