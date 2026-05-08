#include "MessengerTypeSupportImpl.h"

#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/WaitSet.h>
#include <dds/DCPS/StaticIncludes.h>
#include <dds/DCPS/security/framework/Properties.h>
#include <dds/DCPS/security/BuiltInPlugins.h>

#if OPENDDS_DO_MANUAL_STATIC_INCLUDES
#include <dds/DCPS/RTPS/RtpsDiscovery.h>
#include <dds/DCPS/transport/rtps_udp/RtpsUdp.h>
#endif

#include <dds/OpenDDSConfigWrapper.h>

#include <dds/DCPS/DCPS_Utils.h>
#include <dds/DCPS/PublisherImpl.h>

#if OPENDDS_CONFIG_SECURITY
#  include <dds/DCPS/security/framework/Properties.h>
#endif

#if OPENDDS_DO_MANUAL_STATIC_INCLUDES
#  ifndef OPENDDS_SAFETY_PROFILE
#    include <dds/DCPS/transport/udp/Udp.h>
#    include <dds/DCPS/transport/multicast/Multicast.h>
#    include <dds/DCPS/RTPS/RtpsDiscovery.h>
#    include <dds/DCPS/transport/shmem/Shmem.h>
#    if OPENDDS_CONFIG_SECURITY
#      include <dds/DCPS/security/BuiltInPlugins.h>
#    endif
#  endif
#  include <dds/DCPS/transport/rtps_udp/RtpsUdp.h>
#endif

#include <dds/DdsDcpsInfrastructureC.h>
#include <dds/DdsDcpsPublicationC.h>

#include <ace/Get_Opt.h>
#include <ace/Log_Msg.h>
#include <ace/OS_NS_stdlib.h>
#include <ace/OS_NS_unistd.h>

#include <mysql/mysql.h>
#include <string>
#include <sstream>
#include <memory>
#include <cstring>
#include <thread>
#include <chrono>
#include <fstream>
#include <atomic>
#include <cstdlib>

// ============================================================================
// GPIO Pin Definitions
// ============================================================================

/**
 * @def INPUT_1S
 * @brief GPIO port name for input channel 1 (PE0)
 */
#define INPUT_1S "PE0"

/**
 * @def INPUT_2S
 * @brief GPIO port name for input channel 2 (PD15)
 */
#define INPUT_2S "PD15"

/**
 * @def INPUT_3S
 * @brief GPIO port name for input channel 3 (PI2)
 */
#define INPUT_3S "PI2"

/**
 * @def INPUT_4S
 * @brief GPIO port name for input channel 4 (PC13)
 */
#define INPUT_4S "PC13"

/**
 * @def INPUT_5S
 * @brief GPIO port name for input channel 5 (PE0)
 */
#define INPUT_5S "PE0"

/**
 * @def INPUT_6S
 * @brief GPIO port name for input channel 6 (PD15)
 */
#define INPUT_6S "PD15"

/**
 * @def INPUT_7S
 * @brief GPIO port name for input channel 7 (PI2)
 */
#define INPUT_7S "PI2"

/**
 * @def INPUT_8S
 * @brief GPIO port name for input channel 8 (PC13)
 */
#define INPUT_8S "PC13"

/**
 * @def INPUT_9S
 * @brief GPIO port name for input channel 9 (PE0)
 */
#define INPUT_9S "PE0"

/**
 * @def INPUT_10S
 * @brief GPIO port name for input channel 10 (PD15)
 */
#define INPUT_10S "PD15"

/**
 * @def INPUT_11S
 * @brief GPIO port name for input channel 11 (PI2)
 */
#define INPUT_11S "PI2"

/**
 * @def INPUT_12S
 * @brief GPIO port name for input channel 12 (PC13)
 */
#define INPUT_12S "PC13"

/**
 * @def MAX_INPUT_PORT
 * @brief Maximum number of input ports (12 channels)
 */
#define MAX_INPUT_PORT 12

/**
 * @def MAX_OUTPUT
 * @brief Maximum number of output ports (12 channels)
 */
#define MAX_OUTPUT 12

/**
 * @def MAX_INPUT_OUTPUT
 * @brief Total number of input+output ports (24 channels)
 */
#define MAX_INPUT_OUTPUT 24

// Comment out ACE_DEBUG to disable debug output
#ifdef ACE_DEBUG
#undef ACE_DEBUG
#endif
#define ACE_DEBUG(x) ((void)0)

// ============================================================================
// DDS Security Configuration
// ============================================================================

/**
 * @brief Path to DDS Security Identity CA certificate file
 * 
 * This certificate is used to validate the identity certificates of other
 * participants in the DDS domain. It establishes the root of trust for
 * the authentication chain.
 */
const char auth_ca_file[] = "file:///etc/ssl/dds/certs/identity_ca_cert.pem";

/**
 * @brief Path to DDS Security Permissions CA certificate file
 * 
 * This certificate is used to validate signed governance and permissions
 * documents. It ensures that only authorized security policies are applied.
 */
const char perm_ca_file[] = "file:///etc/ssl/dds/certs/permissions_ca_cert.pem";

/**
 * @brief Path to this publisher's identity certificate file
 * 
 * This X.509 certificate uniquely identifies this publisher participant
 * in the DDS domain. It is presented during the authentication handshake.
 */
const char id_cert_file[] = "file:///etc/ssl/dds/certs/publisher_part_cert.pem";

/**
 * @brief Path to this publisher's private key file
 * 
 * This private key corresponds to the identity certificate and is used
 * to prove ownership of the certificate during authentication. It must
 * be kept secure and never shared.
 */
const char id_key_file[] = "file:///etc/ssl/dds/certs/publisher_part_private_key.pem";

/**
 * @brief Path to the DDS Security governance document
 * 
 * The governance document defines the overall security configuration for
 * the DDS domain, including which security mechanisms are enabled and
 * how they should be applied to different topics and endpoints.
 */
const char governance_file[] = "file:///etc/ssl/dds/certs/governance_signed.p7s";

/**
 * @brief Path to the DDS Security permissions document
 * 
 * The permissions document defines which operations (read, write, etc.)
 * this specific participant is allowed to perform. It is enforced by
 * the DDS security plugin after successful authentication.
 */
const char permissions_file[] = "file:///etc/ssl/dds/certs/permissions_publisher_signed.p7s";

// ============================================================================
// DDS Security Property Names
// ============================================================================

/**
 * @brief Property name for Identity CA certificate
 * 
 * Used to configure DDS security with the certificate authority that
 * validates participant identities.
 */
const char DDSSEC_PROP_IDENTITY_CA[] = "dds.sec.auth.identity_ca";

/**
 * @brief Property name for Identity certificate file
 * 
 * Used to configure DDS security with this participant's identity certificate.
 */
const char DDSSEC_PROP_IDENTITY_CERT[] = "dds.sec.auth.identity_certificate";

/**
 * @brief Property name for Identity private key file
 * 
 * Used to configure DDS security with this participant's private key.
 */
const char DDSSEC_PROP_IDENTITY_PRIVKEY[] = "dds.sec.auth.private_key";

/**
 * @brief Property name for Permissions CA certificate
 * 
 * Used to configure DDS security with the certificate authority that
 * validates permissions documents.
 */
const char DDSSEC_PROP_PERM_CA[] = "dds.sec.access.permissions_ca";

/**
 * @brief Property name for Governance document file
 * 
 * Used to configure DDS security with the signed governance document.
 */
const char DDSSEC_PROP_PERM_GOV_DOC[] = "dds.sec.access.governance";

/**
 * @brief Property name for Permissions document file
 * 
 * Used to configure DDS security with the signed permissions document
 * for this participant.
 */
const char DDSSEC_PROP_PERM_DOC[] = "dds.sec.access.permissions";

using OpenDDS::DCPS::String;

// ============================================================================
// DDS Bitmask Configuration for Connection Status
// ============================================================================

/**
 * @def DDS_BITMASK_START_BIT
 * @brief Starting bit position for DDS connection status in bitmask (bit 13)
 * 
 * Bits 13-23 are used to represent DDS subscriber connection status:
 * - Bit 13 set = At least 1 DDS subscriber connected (Channel 1)
 * - Bit 14 set = At least 2 DDS subscribers connected (Channel 2)
 * - Bit 15 set = At least 3 DDS subscribers connected (Channel 3)
 * - ... up to bit 23 for 11 or more subscribers (Channel 11)
 */
const int DDS_BITMASK_START_BIT = 13;

/**
 * @def DDS_BITMASK_END_BIT
 * @brief Ending bit position for DDS connection status in bitmask (bit 23)
 * 
 * This defines the last bit used for DDS connection status, providing
 * up to 11 possible channels of subscriber count indication.
 */
const int DDS_BITMASK_END_BIT = 23;

// ============================================================================
// GPIO Port Mapping Table
// ============================================================================

/**
 * @brief Array mapping input channel numbers to GPIO port names
 * 
 * Index in this array corresponds to input channel number (0-11):
 * - gpio_ports[0] = INPUT_1S (PE0) - Channel 1
 * - gpio_ports[1] = INPUT_2S (PD15) - Channel 2
 * - ... up to channel 12
 * 
 * This mapping allows runtime iteration over all input channels
 * without hardcoding individual port names in the read logic.
 */
const char *gpio_ports[MAX_INPUT_PORT] = {
    INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, INPUT_5S, INPUT_6S, 
    INPUT_7S, INPUT_8S, INPUT_9S, INPUT_10S, INPUT_11S, INPUT_12S};

// ============================================================================
// Data Structures
// ============================================================================

/**
 * @struct SecurityConfig
 * @brief DDS Security configuration structure
 *
 * This structure defines all parameters required to enable and configure
 * DDS Security (RTPS_SECURE mode), including identity, authentication,
 * and access control policies.
 *
 * Security model:
 * - Identity (authentication): certificate-based identity verification
 * - Permissions: governs read/write access control
 * - Governance: defines overall security policy for the DDS domain
 */
struct SecurityConfig
{
    bool enable;                    /**< Enables/disables DDS security features */
    int secure_port_start;          /**< Starting port range for secure RTPS communication */
    std::string auth_ca_file;       /**< CA certificate used to validate identity chain */
    std::string id_cert_file;       /**< Participant identity certificate */
    std::string id_key_file;        /**< Private key corresponding to identity certificate */
    std::string perm_ca_file;       /**< CA certificate used for permissions validation */
    std::string governance_file;    /**< Governance document defining security rules */
    std::string permissions_file;   /**< Permissions document defining access rights */
};

/**
 * @struct DDSConfig
 * @brief DDS runtime configuration structure
 *
 * This structure holds all runtime parameters used to configure and control
 * a DDS publisher instance, including communication settings, transport mode,
 * input mapping, and optional security/discovery features.
 */
struct DDSConfig
{
    int id;                         /**< Database configuration ID */
    bool enable;                    /**< Enables/disables DDS publisher runtime */
    int domain_id;                  /**< DDS domain identifier */
    std::string topic;              /**< DDS topic name */
    std::string data_type;          /**< DDS message type name */
    std::string reliability;        /**< Reliability QoS policy (RELIABLE/BEST_EFFORT) */
    std::string durability;         /**< Durability QoS policy */
    int deadline;                   /**< Deadline QoS value (in milliseconds) */
    std::string pub_participant;    /**< DDS participant name */
    std::string pub_default_payload;/**< Default payload content */
    int pub_publish_rate;           /**< Publish frequency in Hertz (Hz) */
    std::string transport;          /**< DDS transport type (RTPS_UDP, RTPS_SECURE, etc.) */
    int invert[MAX_INPUT_PORT];     /**< Per-input inversion flags (0=normal, 1=inverted) */
    uint32_t mapping_mask;          /**< Bitmask defining active input-output mapping */
    SecurityConfig security;        /**< DDS security configuration */
};

// ============================================================================
// Bit Manipulation Functions
// ============================================================================

/**
 * @brief Set a specific bit in a 32-bit unsigned integer
 * 
 * This function sets the bit at position 'i' to 1 (logical high).
 * It includes bounds checking to prevent out-of-range access.
 * 
 * @param a Pointer to the 32-bit integer to modify
 * @param i Bit position to set (0-31, with 0 being the least significant bit)
 * 
 * @note If i is out of range (less than 0 or greater than 23 for this application),
 *       the function returns immediately without modifying the value.
 * 
 * @warning The function assumes 'a' is a valid pointer. Passing null will cause
 *          undefined behavior.
 * 
 * @see clear_bit()
 * @see is_bit_set()
 */
void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a |= (1UL << i);
}

/**
 * @brief Clear a specific bit in a 32-bit unsigned integer
 * 
 * This function sets the bit at position 'i' to 0 (logical low).
 * It includes bounds checking to prevent out-of-range access.
 * 
 * @param a Pointer to the 32-bit integer to modify
 * @param i Bit position to clear (0-31, with 0 being the least significant bit)
 * 
 * @note If i is out of range (less than 0 or greater than 23 for this application),
 *       the function returns immediately without modifying the value.
 * 
 * @warning The function assumes 'a' is a valid pointer. Passing null will cause
 *          undefined behavior.
 * 
 * @see set_bit()
 * @see is_bit_set()
 */
void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}

/**
 * @brief Check if a specific bit is set in a 32-bit unsigned integer
 * 
 * This function tests whether the bit at position 'bit_position' is 1.
 * 
 * @param number The 32-bit integer to test
 * @param bit_position Bit position to check (0-31, with 0 being LSB)
 * 
 * @return bool true if the bit is set (1), false if the bit is cleared (0)
 * 
 * @note No bounds checking is performed for performance reasons. Caller should
 *       ensure bit_position is within valid range (0-31).
 * 
 * @see set_bit()
 * @see clear_bit()
 */
bool is_bit_set(uint32_t number, int bit_position)
{
    return (number & (1UL << bit_position)) != 0;
}

// ============================================================================
// GPIO Hardware Interface Functions
// ============================================================================

/**
 * @brief Read the current logic level of a GPIO pin
 * 
 * This function reads the current value of a GPIO pin through the sysfs
 * interface (standard Linux GPIO access). The GPIO must have been previously
 * exported and configured as an input.
 * 
 * @param port The GPIO port name (e.g., "PE0", "PD15") as appears in /sys/class/gpio/
 * @param level Output parameter that receives the read value:
 *              - '0' for logic low (0V)
 *              - '1' for logic high (3.3V/5V depending on hardware)
 * 
 * @return int Returns 1 on success (character successfully read), 
 *             0 on partial read, 
 *             -1 on error (file open failed or read failed)
 * 
 * The function constructs the sysfs path: /sys/class/gpio/{port}/value
 * 
 * @note The GPIO must already be exported. If the file doesn't exist,
 *       the function returns -1.
 * 
 * @warning This function blocks during the file read operation. For high-frequency
 *          polling (every 5ms), ensure the GPIO read latency is acceptable.
 * 
 * @see get_input_status()
 */
int gpio_get_level(const char *port, char *level)
{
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

// ============================================================================
// Input Status Reading Functions
// ============================================================================

/**
 * @brief Read GPIO input states and convert to bitmask
 *
 * This function reads the hardware GPIO levels for all configured input ports
 * and converts them into a 32-bit bitmask representation.
 *
 * Process:
 * 1. Iterates through all input ports (MAX_INPUT_PORT = 12)
 * 2. Reads GPIO level using gpio_get_level()
 * 3. Applies inversion logic from configuration:
 *    - If invert[i] == 0: normal mapping ('0' = 0, '1' = 1)
 *    - If invert[i] == 1: inverted logic ('0' = 1, '1' = 0)
 * 4. Sets or clears corresponding bit in the returned bitmask
 *
 * Bitmask format:
 * - Bit i (0-11) = 1 → input i is considered ACTIVE
 * - Bit i (0-11) = 0 → input i is considered INACTIVE
 * - Bits 12-31 are unused and always 0
 *
 * Error handling:
 * - If GPIO read fails (ret < 0), that input is skipped and retains its
 *   previous state? Actually it's left as 0 (default cleared).
 *
 * @param config Reference to DDSConfig containing invert settings for each input
 * @return uint32_t Bitmask representing current input states (bits 0-11 valid)
 *
 * @note This function is called every 5ms in the main loop, so it must be efficient.
 *       Each GPIO read involves a sysfs file open/read/close cycle.
 *
 * @see gpio_get_level()
 * @see reloadInputConfig()
 */
uint32_t get_input_status(const DDSConfig &config)
{
    int i;
    int ret;
    uint32_t currentvalue = 0;
    char clevel = 0;
    
    currentvalue = 0;
    for (i = 0; i < MAX_INPUT_PORT; i++)
    {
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

// ============================================================================
// Debug/Logging Utility Functions
// ============================================================================

/**
 * @brief Convert a 32-bit value to a binary string representation
 * 
 * This function converts a 32-bit unsigned integer into a string of 32
 * characters, each being '0' or '1', representing the binary value from
 * most significant bit (bit 31) to least significant bit (bit 0).
 * 
 * @param value The 32-bit integer to convert
 * @return std::string Binary string of length 32 (e.g., "0000...1111")
 * 
 * Example:
 * - Input: 0x0000000F
 * - Output: "00000000000000000000000000001111"
 * 
 * @note The string is always 32 characters long, with leading zeros preserved.
 * 
 * @see get_input_status()
 * @see ACE_DEBUG macro
 */
std::string bits_to_string(uint32_t value)
{
    std::string s;
    s.reserve(32);
    for (int i = 31; i >= 0; --i) {
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

// ============================================================================
// DDS Security Configuration Helper Functions
// ============================================================================

/**
 * @brief Append a property to the DDS property sequence
 * 
 * This helper function adds a new property (name-value pair) to the DDS
 * property sequence used for configuring DomainParticipant QoS, particularly
 * for DDS Security settings.
 * 
 * @param props Reference to the DDS::PropertySeq to modify
 * @param name The property name (e.g., "dds.sec.auth.identity_ca")
 * @param value The property value (e.g., certificate file path)
 * @param propagate Flag indicating if the property should be propagated to
 *                  child entities (default: false)
 * 
 * @note The property name and value are duplicated using CORBA::string_dup
 *       to ensure proper memory management in the CORBA environment.
 * 
 * @see DDS::Property_t
 * @see DDS::PropertySeq
 */
void append(DDS::PropertySeq& props, const String& name, const String& value, bool propagate = false)
{
  const DDS::Property_t prop = {name.c_str(), value.c_str(), propagate};
  const unsigned int len = props.length();
  props.length(len + 1);
  props[len] = prop;
}

// ============================================================================
// File System Utility Functions
// ============================================================================

/**
 * @brief Check if a file exists in the filesystem
 * 
 * This function attempts to open the specified file to determine if it exists
 * and is readable. It's used to verify the presence of certificate files
 * before attempting to use them for DDS Security.
 * 
 * @param path The full path to the file to check
 * @return bool true if the file exists and can be opened for reading,
 *              false otherwise (file missing, no permissions, etc.)
 * 
 * @note This function uses std::ifstream which may be slower than stat()
 *       but is more portable and provides better error handling.
 * 
 * @warning The function may return false if the file exists but the process
 *          lacks read permissions.
 * 
 * @see loadConfigFromDB()
 */
bool file_exists(const std::string& path)
{
    std::ifstream f(path.c_str());
    return f.good();
}

// ============================================================================
// Database Connection Status Functions
// ============================================================================

/**
 * @brief Update DDS bitmask in connection_status table
 * 
 * This function updates the dds_bitmask field in the connection_status table
 * based on the current number of connected DDS subscribers.
 * 
 * Bit assignment logic:
 * - When at least 1 subscriber is connected: Set bit 13 (represents Channel 1)
 * - When at least 2 subscribers are connected: Set bit 14 (represents Channel 2)
 * - When at least 3 subscribers are connected: Set bit 15 (represents Channel 3)
 * - ... up to bit 23 for 11 or more subscribers (Channel 11)
 * - When no subscribers are connected: Clear all bits 13-23
 * 
 * The function also updates overall_connection_bitmask by OR-ing all connection
 * bitmasks. Currently only DDS bitmask is used; TCP and MQTT bitmasks would
 * be read from the database and OR-ed if they exist.
 * 
 * @param has_subscribers true if at least one DDS subscriber is connected
 * @param subscriber_count Number of connected DDS subscribers (used to determine
 *                         how many bits 13-23 to set)
 * 
 * @return bool true on successful database update, false on failure
 * 
 * Database schema:
 * - Table: connection_status
 * - Fields: id (default 1), dds_bitmask, overall_connection_bitmask
 * - Query: UPDATE connection_status SET dds_bitmask = ?, overall_connection_bitmask = ? WHERE id = 1
 * 
 * @note The function establishes a new MySQL connection each call. For performance
 *       reasons, this is acceptable because connection changes occur infrequently
 *       (only when subscribers connect/disconnect).
 * 
 * @warning If the connection_status table doesn't exist or row id=1 is missing,
 *          the update will fail. Call initConnectionStatusTable() first.
 * 
 * @see initConnectionStatusTable()
 * @see SubscriberTrackingListener::on_publication_matched()
 */
#if 0 
bool updateDDSBitmask(bool has_subscribers, int subscriber_count)
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        ACE_ERROR((LM_ERROR, "mysql_init() failed for connection_status update\n"));
        return false;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed for connection_status: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return false;
    }
    
    uint32_t dds_bitmask = 0;
    
    if (has_subscribers) {
        // Set bits 13-23 based on subscriber count (max 11 channels)
        // Channel 1 = bit 13, Channel 2 = bit 14, ..., Channel 11 = bit 23
        int channels_to_set = (subscriber_count > 11) ? 11 : subscriber_count;
        
        for (int i = 0; i < channels_to_set; i++) {
            set_bit(&dds_bitmask, DDS_BITMASK_START_BIT + i);
        }
        
        ACE_DEBUG((LM_DEBUG, "Setting DDS bitmask: 0x%X (subscribers=%d, channels=%d)\n", 
                   dds_bitmask, subscriber_count, channels_to_set));
    } else {
        // No subscribers - clear all DDS bits
        for (int i = DDS_BITMASK_START_BIT; i <= DDS_BITMASK_END_BIT; i++) {
            clear_bit(&dds_bitmask, i);
        }
        ACE_DEBUG((LM_DEBUG, "Clearing DDS bitmask (no subscribers)\n"));
    }
    
    // Update overall_connection_bitmask as OR of all three (for now just DDS)
    // If you have TCP and MQTT bitmasks from other sources, you'd read them first
    std::string query = "UPDATE connection_status SET dds_bitmask = " + 
                        std::to_string(dds_bitmask) + 
                        ", overall_connection_bitmask = " + std::to_string(dds_bitmask) + 
                        " WHERE id = 1";
    
    if (mysql_query(conn, query.c_str())) {
        ACE_ERROR((LM_ERROR, "Failed to update connection_status: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return false;
    }
    
    mysql_close(conn);
    return true;
}
#endif

#define DDS_INPUT_BITMASK_START_BIT  0   // Channel 1 input starts at bit 0
#define DDS_INPUT_BITMASK_END_BIT    11  // Channel 12 input ends at bit 11

bool updateDDSBitmask(bool has_subscribers, int subscriber_count)
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        ACE_ERROR((LM_ERROR, "mysql_init() failed for connection_status update\n"));
        return false;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed for connection_status: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return false;
    }
    
    // Read current DDS bitmask first
    std::string read_query = "SELECT dds_bitmask FROM connection_status WHERE id = 1";
    uint32_t dds_bitmask = 0;
    
    if (mysql_query(conn, read_query.c_str())) {
        ACE_ERROR((LM_ERROR, "Failed to read current dds_bitmask: %s\n", mysql_error(conn)));
    } else {
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row && row[0]) {
                dds_bitmask = (uint32_t)atoi(row[0]);
            }
            mysql_free_result(result);
        }
    }
    
    if (has_subscribers) {
        // ONLY set input bits (bits 11-0) for enabled input channels
        // DO NOT modify output bits (bits 23-12) - they are managed by another app
        
        std::string input_query = "SELECT id FROM input WHERE pair = 1 AND id BETWEEN 0 AND 11 ORDER BY id";
        if (mysql_query(conn, input_query.c_str())) {
            ACE_ERROR((LM_ERROR, "Failed to query input channels: %s\n", mysql_error(conn)));
        } else {
            MYSQL_RES *result = mysql_store_result(conn);
            if (result) {
                MYSQL_ROW row;
                while ((row = mysql_fetch_row(result))) {
                    int channel_id = atoi(row[0]);
                    // Input bits start at bit 0 (channel 1)
                    dds_bitmask |= (1 << channel_id);
                }
                mysql_free_result(result);
            }
        }
        
        ACE_DEBUG((LM_DEBUG, "Setting DDS input bits: has_subscribers=%d, dds_bitmask=0x%X (output bits preserved: 0x%X)\n", 
                   has_subscribers, dds_bitmask, (dds_bitmask >> 12) & 0xFFF));
    } else {
        // No subscribers - clear INPUT DDS bits ONLY (bits 11-0)
        // Output bits (bits 23-12) are NOT touched - they are managed by another app
        for (int i = 0; i <= 11; i++) {
            dds_bitmask &= ~(1 << i);
        }
        
        ACE_DEBUG((LM_DEBUG, "Clearing DDS input bits only (no subscribers). Output bits preserved: 0x%X, dds_bitmask=0x%X\n", 
                   (dds_bitmask >> 12) & 0xFFF, dds_bitmask));
    }
    
    // Read current TCP and MQTT bitmasks to preserve them
    std::string read_all_query = "SELECT tcp_bitmask, mqtt_bitmask FROM connection_status WHERE id = 1";
    uint32_t tcp_bitmask = 0;
    uint32_t mqtt_bitmask = 0;
    
    if (mysql_query(conn, read_all_query.c_str())) {
        ACE_ERROR((LM_ERROR, "Failed to read TCP/MQTT bitmasks: %s\n", mysql_error(conn)));
    } else {
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                if (row[0]) tcp_bitmask = (uint32_t)atoi(row[0]);
                if (row[1]) mqtt_bitmask = (uint32_t)atoi(row[1]);
            }
            mysql_free_result(result);
        }
    }
    
    // Calculate overall_bitmask as OR of all three
    uint32_t overall_bitmask = tcp_bitmask | mqtt_bitmask | dds_bitmask;
    
    // Update connection_status table
    std::string query = "UPDATE connection_status SET " +
                        std::string("dds_bitmask = ") + std::to_string(dds_bitmask) + 
                        ", overall_bitmask = " + std::to_string(overall_bitmask) + 
                        " WHERE id = 1";
    
    if (mysql_query(conn, query.c_str())) {
        ACE_ERROR((LM_ERROR, "Failed to update connection_status: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return false;
    }
    
    ACE_DEBUG((LM_DEBUG, "DDS bitmask updated: 0x%X (Output bits: 0x%X, Input bits: 0x%X)\n", 
               dds_bitmask, 
               (dds_bitmask >> 12) & 0xFFF,  // Output bits (bits 23-12)
               dds_bitmask & 0xFFF));        // Input bits (bits 11-0)
    
    mysql_close(conn);
    return true;
}
/**
 * @brief Initialize the connection_status table with default row
 * 
 * This function ensures that the connection_status table exists and contains
 * a row with id=1. If the row doesn't exist, it's inserted with default values
 * (all bitmasks set to 0).
 * 
 * Table structure expected:
 * - id INT DEFAULT 1 PRIMARY KEY
 * - tcp_bitmask INT UNSIGNED DEFAULT 0
 * - mqtt_bitmask INT UNSIGNED DEFAULT 0
 * - dds_bitmask INT UNSIGNED DEFAULT 0
 * - overall_connection_bitmask INT UNSIGNED DEFAULT 0
 * - last_update TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
 * 
 * Process:
 * 1. Connect to the database
 * 2. Query for row with id=1
 * 3. If no row exists, insert a default row with all bitmasks = 0
 * 
 * @note This function is called once during publisher initialization in the
 *       SubscriberTrackingListener constructor.
 * 
 * @warning If the table doesn't exist at all, the query will fail and this
 *          function will log an error but not create the table. The table
 *          must be created beforehand using the provided CREATE TABLE statement.
 * 
 * @see updateDDSBitmask()
 * @see SubscriberTrackingListener::SubscriberTrackingListener()
 */
void initConnectionStatusTable()
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        ACE_ERROR((LM_ERROR, "mysql_init() failed for initConnectionStatusTable\n"));
        return;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed for init: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return;
    }
    
    // Check if row exists, if not insert default row
    if (mysql_query(conn, "SELECT id FROM connection_status WHERE id = 1")) {
        ACE_ERROR((LM_ERROR, "Failed to query connection_status: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return;
    }
    
    MYSQL_RES *result = mysql_store_result(conn);
    if (!result || mysql_num_rows(result) == 0) {
        // Insert default row
        std::string query = "INSERT INTO connection_status (id, dds_bitmask) VALUES (1, 0)";
        if (mysql_query(conn, query.c_str())) {
            ACE_ERROR((LM_ERROR, "Failed to insert default connection_status: %s\n", mysql_error(conn)));
        } else {
            ACE_DEBUG((LM_DEBUG, "Initialized connection_status table with default row\n"));
        }
    }
    
    if (result) mysql_free_result(result);
    mysql_close(conn);
}

// ============================================================================
// Subscriber Tracking Listener Class
// ============================================================================

/**
 * @class SubscriberTrackingListener
 * @brief DDS DataWriterListener that tracks subscriber connections in real-time
 * 
 * This listener is attached to a DDS DataWriter and receives notifications
 * whenever the publication match status changes (i.e., when subscribers
 * subscribe or unsubscribe from the topic).
 * 
 * Key features:
 * - Tracks the current number of connected subscribers
 * - Logs subscriber connect/disconnect events
 * - Updates the database connection_status table with current subscriber count
 * - Provides thread-safe access to subscriber status via atomic variables
 * 
 * The listener updates the dds_bitmask in the connection_status table as follows:
 * - 0 subscribers: bits 13-23 = 0 (all cleared)
 * - 1 subscriber: bit 13 = 1 (channel 1 active)
 * - 2 subscribers: bits 13-14 = 1 (channels 1-2 active)
 * - 3 subscribers: bits 13-15 = 1 (channels 1-3 active)
 * - ... up to 11+ subscribers: bits 13-23 = 1 (channels 1-11 active)
 * 
 * @note This class is thread-safe because all member variables are atomic
 *       and database updates occur within the callback context (which is
 *       serialized by the DDS middleware).
 * 
 * @see DDS::DataWriterListener
 * @see on_publication_matched()
 */
// ============================================================================
// Subscriber Tracking Listener Class
// ============================================================================

/**
 * @class SubscriberTrackingListener
 * @brief DDS DataWriterListener that tracks subscriber connections in real-time
 * 
 * This listener is attached to a DDS DataWriter and receives notifications
 * whenever the publication match status changes (i.e., when subscribers
 * subscribe or unsubscribe from the topic).
 * 
 * Key features:
 * - Tracks the current number of connected subscribers
 * - Logs subscriber connect/disconnect events
 * - Updates the database connection_status table with current subscriber count
 * - Provides thread-safe access to subscriber status via atomic variables
 * 
 * The listener updates the dds_bitmask in the connection_status table as follows:
 * - 0 subscribers: bits 11-0 = 0 (all cleared)
 * - Has subscribers: sets input bits (bits 11-0) for enabled input channels
 * 
 * @note This class is thread-safe because all member variables are atomic
 *       and database updates occur within the callback context (which is
 *       serialized by the DDS middleware).
 * 
 * @see DDS::DataWriterListener
 * @see on_publication_matched()
 */
class SubscriberTrackingListener : public DDS::DataWriterListener {
private:
    std::atomic<bool> has_subscribers;      /**< Currently has at least 1 subscriber? */
    std::atomic<int> subscriber_count;      /**< Current number of connected subscribers */
    std::atomic<int64_t> last_update_time;  /**< Timestamp of last database update (ms) */
    
    /**
     * @brief Get current system time in milliseconds since epoch
     * 
     * This helper function uses gettimeofday() to obtain the current time
     * with millisecond precision (microseconds are truncated).
     * 
     * @return int64_t Current timestamp in milliseconds since Unix epoch
     * 
     * @note Used for tracking database update timing and debugging.
     */
    int64_t get_current_time_ms() {
        struct timeval tv;
        gettimeofday(&tv, nullptr);
        return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
    }
    
    /**
     * @brief Update the database with current subscriber status
     * 
     * This function calls updateDDSBitmask() with the current subscriber
     * count and updates the last_update_time timestamp on success.
     * 
     * @note This function is called automatically when subscriber count changes.
     */
    void updateDatabase() {
        bool current_has = has_subscribers.load();
        int current_count = subscriber_count.load();
        
        if (updateDDSBitmask(current_has, current_count)) {
            last_update_time = get_current_time_ms();
        }
    }
    
public:
    /**
     * @brief Constructor - Initializes tracking state and database
     * 
     * Sets initial state: no subscribers, count=0.
     * Initializes the connection_status table and ensures DDS bitmask starts at 0.
     */
    SubscriberTrackingListener() : has_subscribers(false), subscriber_count(0), last_update_time(0) {
        // Initialize database on startup
        initConnectionStatusTable();
        // Ensure DDS bitmask starts as 0
        updateDDSBitmask(false, 0);
        ACE_DEBUG((LM_DEBUG, "Subscriber Tracking Listener created and database initialized\n"));
    }
    
    /**
     * @brief Destructor - Virtual for proper cleanup
     */
    virtual ~SubscriberTrackingListener() {}
    
    /**
     * @brief Callback invoked when publication match status changes
     * 
     * This is the core callback function called by the DDS middleware whenever:
     * - A new subscriber subscribes to this topic
     * - An existing subscriber unsubscribes or disconnects
     * 
     * The callback:
     * 1. Updates internal atomic counters with the new subscriber count
     * 2. Detects whether subscribers were added or removed
     * 3. Logs appropriate connect/disconnect messages
     * 4. Updates the database connection_status table
     * 
     * @param writer Pointer to the DataWriter that has a status change
     * @param status Structure containing publication match details:
     *               - current_count: Number of current matching subscriptions
     *               - total_count: Total cumulative matches over time
     *               - total_count_change: Change since last callback
     *               - last_subscription_handle: Handle of the last changed subscription
     * 
     * @note This callback runs in the DDS middleware thread context. Do not block.
     * @note The status information is read-only and only valid during the callback.
     * 
     * @implements DDS::DataWriterListener::on_publication_matched()
     */
    virtual void on_publication_matched(
        DDS::DataWriter* writer,
        const DDS::PublicationMatchedStatus& status) override {
        
        int old_count = subscriber_count.load();
        int new_count = status.current_count;
        
        subscriber_count = new_count;
        has_subscribers = (new_count > 0);
        
        if (new_count > old_count) {
            ACE_DEBUG((LM_NOTICE, "✓ DDS Subscriber connected! Total: %d\n", new_count));
            updateDatabase();  // Update database with new subscriber count
        } 
        else if (new_count < old_count) {
            ACE_DEBUG((LM_NOTICE, "✗ DDS Subscriber disconnected! Remaining: %d\n", new_count));
            updateDatabase();  // Update database with new subscriber count
        }
        
        // Log detailed status for debugging
        ACE_DEBUG((LM_DEBUG, "Publication Match Status:\n"));
        ACE_DEBUG((LM_DEBUG, "  - Current subscribers: %d\n", status.current_count));
        ACE_DEBUG((LM_DEBUG, "  - Total cumulative: %d\n", status.total_count));
        ACE_DEBUG((LM_DEBUG, "  - DDS bitmask will be %s\n", 
                   has_subscribers ? "set" : "cleared"));
    }
    
    /**
     * @brief Callback invoked when an offered deadline is missed
     * 
     * This callback is triggered when the DataWriter fails to publish data
     * within the deadline period specified in the QoS.
     * 
     * @param writer Pointer to the DataWriter that missed the deadline
     * @param status Structure containing deadline miss details
     * 
     * @implements DDS::DataWriterListener::on_offered_deadline_missed()
     */
    virtual void on_offered_deadline_missed(
        DDS::DataWriter* writer,
        const DDS::OfferedDeadlineMissedStatus& status) override {
        
        ACE_DEBUG((LM_WARNING, "Offered deadline missed! Total count: %d, Missed count: %d\n",
                   status.total_count, status.total_count_change));
    }
    
    /**
     * @brief Callback invoked when offered QoS is incompatible
     * 
     * This callback is triggered when a subscriber's requested QoS is
     * incompatible with the DataWriter's offered QoS.
     * 
     * @param writer Pointer to the DataWriter with incompatible QoS
     * @param status Structure containing QoS incompatibility details
     * 
     * @implements DDS::DataWriterListener::on_offered_incompatible_qos()
     */
    virtual void on_offered_incompatible_qos(
        DDS::DataWriter* writer,
        const DDS::OfferedIncompatibleQosStatus& status) override {
        
        ACE_DEBUG((LM_WARNING, "Offered incompatible QoS! Last policy: %d, Count: %d\n",
                   status.last_policy_id, status.total_count));
    }
    
    /**
     * @brief Callback invoked when liveliness is lost
     * 
     * This callback is triggered when the DataWriter fails to assert its
     * liveliness within the liveliness lease duration.
     * 
     * @param writer Pointer to the DataWriter that lost liveliness
     * @param status Structure containing liveliness loss details
     * 
     * @implements DDS::DataWriterListener::on_liveliness_lost()
     */
    virtual void on_liveliness_lost(
        DDS::DataWriter* writer,
        const DDS::LivelinessLostStatus& status) override {
        
        ACE_DEBUG((LM_WARNING, "Liveliness lost! Total count: %d\n", status.total_count));
    }
    
    /**
     * @brief Check if there are any connected subscribers
     * 
     * @return bool true if at least one subscriber is connected, false otherwise
     * 
     * @note Thread-safe due to atomic variable.
     */
    bool has_subscriber() const { return has_subscribers.load(); }
    
    /**
     * @brief Get the current number of connected subscribers
     * 
     * @return int Number of active subscribers (0 to N)
     * 
     * @note Thread-safe due to atomic variable.
     */
    int get_subscriber_count() const { return subscriber_count.load(); }
};

// ============================================================================
// Configuration Management Functions
// ============================================================================

/**
 * @brief Reload GPIO/input mapping configuration from database
 *
 * This function refreshes runtime input configuration from the MySQL table `input`.
 * It updates per-input settings used by the DDS publisher for state mapping.
 *
 * Process:
 * 1. Clear existing mapping_mask (set to 0)
 * 2. Query up to MAX_INPUT_PORT rows from `input` table
 * 3. For each row (index i from 0 to MAX_INPUT_PORT-1):
 *    - Load inversion flag (invert[i]) from row[0]
 *    - Load pairing flag from row[1]
 *    - If pairing flag = 1, set the corresponding bit in mapping_mask
 * 4. Log the updated configuration for debugging
 *
 * Database fields mapping:
 * - row[0] : invert flag (0 = normal, 1 = invert logic)
 * - row[1] : pair flag (0 = not paired, 1 = paired - input affects output)
 *
 * @param config Reference to DDSConfig structure to update
 * @param conn Active MySQL connection handle (must already be connected and authentic)
 * 
 * @note This function establishes a new MySQL connection each call. For performance,
 *       it's acceptable because reload occurs only every 10 seconds.
 * 
 * @warning The connection handle 'conn' must be valid and already connected.
 *          Passing an uninitialized or closed connection will cause undefined behavior.
 * 
 * @see loadConfigFromDB()
 * @see get_input_status()
 */
void reloadInputConfig(DDSConfig &config, MYSQL *conn)
{
    // Clear current mapping_mask before rebuilding
    config.mapping_mask = 0;
    
    // Query input configuration - get invert and pair settings for all inputs
    if (mysql_query(conn, "SELECT invert, pair FROM input LIMIT 12;") == 0) {
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_INPUT_PORT) {
                // Reload invert setting (0=normal, 1=inverted logic)
                config.invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0;
                
                // Reload pair mapping (which inputs are mapped to outputs)
                if (row[1] != NULL && atoi(row[1]) == 1) {
                    set_bit(&config.mapping_mask, i);
                }
                i++;
            }
            mysql_free_result(result);
            
            ACE_DEBUG((LM_DEBUG, "Input configuration reloaded: mapping_mask=0x%X\n", config.mapping_mask));
            for (int j = 0; j < MAX_INPUT_PORT; j++) {
                ACE_DEBUG((LM_DEBUG, "  Input %d: invert=%d, paired=%d\n", 
                          j, config.invert[j], is_bit_set(config.mapping_mask, j) ? 1 : 0));
            }
        }
    }
}

/**
 * @brief Load DDS runtime configuration from MySQL database
 *
 * This function connects to the local MySQL database and retrieves the
 * active DDS configuration from the `dds_config` table.
 *
 * Process:
 * 1. Initialize MySQL connection
 * 2. Connect to database (smart_db) with credentials (root/rlh@admin)
 * 3. Query enabled DDS configuration (enable = 1)
 * 4. Parse result row into DDSConfig structure
 * 5. Apply default values if fields are NULL or missing
 * 6. Load additional input configuration via reloadInputConfig()
 * 7. Clean up MySQL resources
 *
 * Database fields mapping (from dds_config table):
 * - row[0]  : id (configuration ID)
 * - row[1]  : enable flag (0=disabled, 1=enabled)
 * - row[2]  : domain_id (DDS domain to join)
 * - row[3]  : topic name (e.g., "MessageTopic")
 * - row[8]  : publisher participant name
 * - row[11] : publish rate in Hz (currently overridden to 2 Hz in code)
 * - row[12] : transport type (RTPS_UDP, RTPS_SECURE, etc.)
 *
 * Error handling:
 * - On any MySQL failure, returns config.enable = false
 * - Logs errors using ACE_ERROR / ACE_DEBUG macros
 *
 * @return DDSConfig Fully populated configuration structure
 *                  (or disabled configuration if database access fails)
 * 
 * @note This function is called once at startup. Configuration changes after
 *       startup are handled by the periodic reloadInputConfig() calls.
 * 
 * @warning The database credentials and table structure are hardcoded. Ensure
 *          the database schema matches expectations.
 * 
 * @see reloadInputConfig()
 * @see DDSConfig structure
 */
DDSConfig loadConfigFromDB()
{
    DDSConfig config{};
    MYSQL *conn = mysql_init(nullptr);

    if (!conn) {
        ACE_ERROR((LM_ERROR, "mysql_init() failed\n"));
        config.enable = false;
        return config;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        config.enable = false;
        return config;
    }
    
    if (mysql_query(conn, "SELECT * FROM dds_config WHERE enable = 1 LIMIT 1")) {
        mysql_close(conn);
        config.enable = false;
        return config;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) {
        mysql_close(conn);
        config.enable = false;
        return config;
    }

    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        config.id = atoi(row[0]);
        config.enable = (atoi(row[1]) != 0);
        config.domain_id = atoi(row[2]);
        config.topic = row[3] ? row[3] : "default_topic";
        config.pub_participant = row[8] ? row[8] : "PublisherParticipant";
        config.pub_publish_rate = 2;  // Fixed rate for stability (original: atoi(row[11]))
        config.transport = row[12] ? row[12] : "RTPS_UDP";
    }
    else {
        ACE_DEBUG((LM_DEBUG, "No enabled configuration found\n"));
        config.enable = false;
    }

    mysql_free_result(result);
    reloadInputConfig(config, conn);
    mysql_close(conn);
    
    return config;
}

// ============================================================================
// Main Function
// ============================================================================

/**
 * @brief DDS Publisher main entry point (ACE_TMAIN)
 *
 * This application implements a DDS-based publisher with optional RTPS security,
 * dynamic configuration loading from a database, high-frequency state publishing,
 * and real-time subscriber tracking with database status updates.
 *
 * Key responsibilities:
 * 1. Load runtime configuration from database (enable/disable, topic, rates, etc.)
 * 2. Initialize DDS DomainParticipant and configure QoS
 * 3. Optionally enable DDS Security (RTPS_SECURE mode with certificates)
 * 4. Create Topic, Publisher, and DataWriter with subscriber tracking listener
 * 5. Wait for subscriber discovery before publishing (with 30s timeout)
 * 6. Continuously in main loop:
 *    - Poll GPIO/input status every 5ms
 *    - Reload configuration every 10 seconds
 *    - Publish data when:
 *        - Immediate on state change (highest priority)
 *        - Periodically based on configured rate
 *        - Heartbeat every 10 seconds (lowest priority)
 *    - Only publish if at least one subscriber is connected
 *    - Update connection_status table when subscriber count changes
 *
 * Security features:
 * - Supports RTPS_SECURE mode using identity and governance/permissions files
 * - Falls back to RTPS_UDP if security initialization fails
 * - Uses X.509 certificate-based authentication
 *
 * Timing model:
 * - GPIO scan: 5ms (200Hz)
 * - Config reload: 10 seconds
 * - Publish rate: configurable (default 2 Hz)
 * - Heartbeat: 10 seconds
 * - Subscriber check: Real-time via DDS listener
 *
 * Database tables used:
 * - dds_config: Main configuration (enable, topic, rate, transport)
 * - input: Input pin configuration (invert, pair settings)
 * - connection_status: Real-time connection status (updated on subscriber changes)
 *
 * @param argc Command-line argument count (passed to ACE/DDS)
 * @param argv Command-line arguments (passed to ACE/DDS)
 * @return int Exit status: 0 = success, 1 = fatal error
 * 
 * @note The application runs indefinitely until terminated by signal or crash.
 * @note ACE_DEBUG macros are disabled by default for performance. Enable by
 *       commenting out the #undef ACE_DEBUG line at the top.
 * 
 * @see SubscriberTrackingListener
 * @see DDSConfig
 * @see get_input_status()
 */
int ACE_TMAIN(int argc, ACE_TCHAR* argv[])
{
    static uint32_t pre_port_status = 0;
    
    try {
        // ===== STEP 1: Load configuration from database =====
        // Retrieves all runtime parameters from MySQL database
        DDSConfig config = loadConfigFromDB();
        
        if (!config.enable) {
            ACE_DEBUG((LM_DEBUG, "Publisher is disabled, exiting\n"));
            return 0;
        }
        
        // Enable DDS security if RTPS_SECURE transport is configured
        if (config.transport == "RTPS_SECURE") {
            TheServiceParticipant->set_security(true);
        }
        
        // ===== STEP 2: Initialize DomainParticipantFactory =====
        // Creates the factory that will create DomainParticipants
        DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);
        
        // Configure participant QoS (Quality of Service)
        DDS::DomainParticipantQos participant_qos;
        dpf->get_default_participant_qos(participant_qos);
        
        DDS::PropertySeq& properties = participant_qos.property.value;
        
        // ===== STEP 3: Configure DDS Security (if enabled) =====
        if (config.transport == "RTPS_SECURE") {
            config.security.enable = true;
            
            // Check if security is actually available
            if (TheServiceParticipant->get_security()) {
                // Set security properties for authentication
                append(properties, DDSSEC_PROP_IDENTITY_CA, auth_ca_file);
                append(properties, DDSSEC_PROP_IDENTITY_CERT, id_cert_file);
                append(properties, DDSSEC_PROP_IDENTITY_PRIVKEY, id_key_file);
                append(properties, DDSSEC_PROP_PERM_CA, perm_ca_file);
                append(properties, DDSSEC_PROP_PERM_GOV_DOC, governance_file);
                append(properties, DDSSEC_PROP_PERM_DOC, permissions_file);
                ACE_DEBUG((LM_DEBUG, "RTPS_SECURE transport configured with security\n"));
            } 
            else {
                ACE_DEBUG((LM_WARNING, "WARNING: Security requested but not available, falling back to RTPS_UDP\n"));
                config.transport = "RTPS_UDP";
                config.security.enable = false;
            }
        }
        
        // Set participant name property for identification
        properties.length(properties.length() + 1);
        properties[properties.length() - 1].name = CORBA::string_dup("dds.participant.name");
        properties[properties.length() - 1].value = CORBA::string_dup(config.pub_participant.c_str());
        properties[properties.length() - 1].propagate = true;
        
        ACE_DEBUG((LM_DEBUG, "AUTH CA: %s\n", auth_ca_file));
        ACE_DEBUG((LM_DEBUG, "GOV FILE: %s\n", governance_file));
        ACE_DEBUG((LM_DEBUG, "PERM FILE: %s\n", permissions_file));
        
        // Create DomainParticipant - joins the specified DDS domain
        DDS::DomainParticipant_var participant = dpf->create_participant(
            config.domain_id, participant_qos, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!participant) {
            ACE_ERROR_RETURN((LM_ERROR, "create_participant on domain %d failed!\n", config.domain_id), 1);
        }
        
        // ===== STEP 4: Register Message Type =====
        // Register the Message type with the participant
        Messenger::MessageTypeSupport_var ts = new Messenger::MessageTypeSupportImpl;
        
        if (ts->register_type(participant, "") != DDS::RETCODE_OK) {
            ACE_ERROR_RETURN((LM_ERROR, "register_type failed!\n"), 1);
        }
        
        // ===== STEP 5: Create Topic =====
        // Create the DDS topic that will be used for publishing
        CORBA::String_var type_name = ts->get_type_name();
        DDS::Topic_var topic = participant->create_topic(
            config.topic.c_str(), type_name, TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!topic) {
            ACE_ERROR_RETURN((LM_ERROR, "create_topic failed!\n"), 1);
        }
        
        // ===== STEP 6: Create Publisher =====
        // Create the publisher entity that will send data
        DDS::Publisher_var publisher = participant->create_publisher(
            PUBLISHER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!publisher) {
            ACE_ERROR_RETURN((LM_ERROR, "create_publisher failed!\n"), 1);
        }
        
        // ===== STEP 7: Create DataWriter with Subscriber Listener =====
        // Create subscriber tracking listener to monitor connections
        SubscriberTrackingListener* tracking_listener = new SubscriberTrackingListener();
        DDS::DataWriterListener_var listener_var = tracking_listener;
        
        // Create DataWriter with the listener attached
        DDS::DataWriter_var writer = publisher->create_datawriter(
            topic, DATAWRITER_QOS_DEFAULT, listener_var, DDS::PUBLICATION_MATCHED_STATUS);
        
        if (!writer) {
            ACE_ERROR_RETURN((LM_ERROR, "create_datawriter failed!\n"), 1);
        }
        
        // Narrow to the specific MessageDataWriter type
        Messenger::MessageDataWriter_var message_writer = Messenger::MessageDataWriter::_narrow(writer);
        
        if (!message_writer) {
            ACE_ERROR_RETURN((LM_ERROR, "_narrow failed!\n"), 1);
        }
        
        // ===== STEP 8: Wait for Initial Subscribers (Optional) =====
        // Wait up to 30 seconds for at least one subscriber to connect
        DDS::StatusCondition_var condition = writer->get_statuscondition();
        condition->set_enabled_statuses(DDS::PUBLICATION_MATCHED_STATUS);
        
        DDS::WaitSet_var ws = new DDS::WaitSet;
        ws->attach_condition(condition);
        
        ACE_DEBUG((LM_DEBUG, "Waiting for subscriber to become available...\n"));
        
        int max_wait_seconds = 30;
        ACE_Time_Value timeout(ACE_OS::gettimeofday() + ACE_Time_Value(max_wait_seconds, 0));
        
        while (true) {
            DDS::PublicationMatchedStatus matches;
            if (writer->get_publication_matched_status(matches) != ::DDS::RETCODE_OK) {
                ACE_ERROR_RETURN((LM_ERROR, "get_publication_matched_status failed!\n"), 1);
            }
            
            if (matches.current_count >= 1) {
                ACE_DEBUG((LM_DEBUG, "Subscriber discovered! Total matches: %d\n", matches.current_count));
                break;
            }
            
            ACE_Time_Value now(ACE_OS::gettimeofday());
            if (now > timeout) {
                ACE_DEBUG((LM_WARNING, "Timeout waiting for subscriber (after %d seconds)\n", max_wait_seconds));
                ACE_DEBUG((LM_DEBUG, "Continuing anyway... (will retry discovery)\n"));
                break;
            }
            
            ACE_OS::sleep(ACE_Time_Value(0, 500000)); // Sleep 500ms
        }
        
        ACE_DEBUG((LM_DEBUG, "Subscriber is available\n"));
        ws->detach_condition(condition);
        
        // ===== STEP 9: Initialize Publishing Variables =====
        Messenger::Message message;
        message.from = CORBA::string_dup(config.pub_participant.c_str());
        message.subject = CORBA::string_dup(config.topic.c_str());
        message.count = 0;
        
        // Calculate timing intervals based on configuration
        const int INPUT_STATE_CHECK_INTERVAL_US = 5000;     // 5ms = 5000 microseconds (200Hz)
        const int CONFIG_RELOAD_INTERVAL_SEC = 10;         // 10 seconds between config reloads
        const int PUBLISH_RATE_HZ = config.pub_publish_rate; // Publish frequency in Hz
        const int PUBLISH_INTERVAL_US = 1000000 / PUBLISH_RATE_HZ; // Convert Hz to microseconds
        const int HEARTBEAT_INTERVAL_US = 10000000;        // 10 seconds between heartbeats
        
        ACE_DEBUG((LM_DEBUG, "Publisher started: Check GPIO every 5ms, Reload config every %ds, Publish at %dHz\n",
                   CONFIG_RELOAD_INTERVAL_SEC, PUBLISH_RATE_HZ));
        
        // ===== STEP 10: Initialize Timing Variables =====
        struct timeval last_state_check = {0, 0};     // Last GPIO read time
        struct timeval last_publish = {0, 0};         // Last data publication time
        struct timeval last_config_reload = {0, 0};   // Last configuration reload time
        struct timeval last_heartbeat = {0, 0};       // Last heartbeat message time
        struct timeval now;                            // Current time
        
        uint32_t current_status = 0;                   // Current GPIO status
        uint32_t last_published_status = 0;            // Last status that was published
        int message_count = 0;                         // Total messages published counter
        bool just_published = false;                   // Prevent multiple publishes on same state change
        
        gettimeofday(&last_state_check, NULL);
        gettimeofday(&last_publish, NULL);
        gettimeofday(&last_config_reload, NULL);
        gettimeofday(&last_heartbeat, NULL);
        
        // ===== STEP 11: Main Publishing Loop =====
        // This loop runs indefinitely until the program is terminated
        while (true) {
            gettimeofday(&now, NULL);
            
            // Calculate elapsed times in microseconds since last operations
            long state_check_elapsed = (now.tv_sec - last_state_check.tv_sec) * 1000000L + 
                                        (now.tv_usec - last_state_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000L + 
                                   (now.tv_usec - last_publish.tv_usec);
            long config_reload_elapsed = (now.tv_sec - last_config_reload.tv_sec) * 1000000L + 
                                          (now.tv_usec - last_config_reload.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000L + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            // ===== TASK 1: Read GPIO States (Every 5ms) =====
            if (state_check_elapsed >= INPUT_STATE_CHECK_INTERVAL_US) {
                current_status = get_input_status(config);
                last_state_check = now;
                just_published = false;  // Reset flag for next state change
                
                if (current_status != last_published_status) {
                    ACE_DEBUG((LM_DEBUG, "GPIO changed: 0x%X -> 0x%X\n", 
                              last_published_status, current_status));
                }
            }
            
            // ===== TASK 2: Reload Configuration (Every 10 seconds) =====
            if (config_reload_elapsed >= (CONFIG_RELOAD_INTERVAL_SEC * 1000000L)) {
                MYSQL *conn = mysql_init(nullptr);
                if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", 
                                               "smart_db", 3306, nullptr, 0)) {
                    reloadInputConfig(config, conn);
                    mysql_close(conn);
                    ACE_DEBUG((LM_DEBUG, "Configuration reloaded (every %ds)\n", 
                              CONFIG_RELOAD_INTERVAL_SEC));
                }
                last_config_reload = now;
            }
            
            // ===== TASK 3: Determine if Publishing is Required =====
            bool should_publish = false;
            bool state_changed = (current_status != last_published_status);
            const char* publish_reason = "";
            
            // Priority 1: Publish immediately on state change (highest priority)
            if (state_changed && !just_published) {
                should_publish = true;
                publish_reason = "state change";
                last_publish = now;      // Reset rate timer
                last_heartbeat = now;    // Reset heartbeat timer
                just_published = true;   // Mark that we published for this state change
            }
            // Priority 2: Publish at configured rate (e.g., 2 Hz = every 500ms)
            else if (publish_elapsed >= PUBLISH_INTERVAL_US) {
                should_publish = true;
                publish_reason = "rate";
                last_publish = now;
            }
            // Priority 3: Send heartbeat (lowest priority, every 10 seconds)
            else if (heartbeat_elapsed >= HEARTBEAT_INTERVAL_US) {
                should_publish = true;
                publish_reason = "heartbeat";
                last_heartbeat = now;
            }
            
            // ===== TASK 4: Publish Message (if conditions met and subscribers exist) =====
            if (should_publish) {
                // Check if there are any subscribers before publishing
                if (tracking_listener->has_subscriber()) {
                    // Prepare the message
                    message.subject_id = current_status;
                    std::string state_str = bits_to_string(current_status);
                    std::string mask_str = bits_to_string(config.mapping_mask);
                    std::string combined = state_str + "|" + mask_str;
                    message.text = CORBA::string_dup(combined.c_str());
                    message.count = message_count;  // Add sequence number
                    
                    // Publish the message to all subscribed readers
                    DDS::ReturnCode_t error = message_writer->write(message, DDS::HANDLE_NIL);
                    
                    if (error == DDS::RETCODE_OK) {
                        ACE_DEBUG((LM_DEBUG, "Published #%d: status=0x%X (%s), reason=%s, subscribers=%d\n", 
                                   message_count, current_status, 
                                   bits_to_string(current_status).c_str(), publish_reason,
                                   tracking_listener->get_subscriber_count()));
                        last_published_status = current_status;
                        message_count++;
                    } else {
                        ACE_ERROR((LM_ERROR, "Write failed with error: %d\n", error));
                    }
                } else {
                    // No subscribers connected - skip publishing to avoid wasting resources
                    // Still update last_published_status to avoid repeated publish attempts
                    ACE_DEBUG((LM_DEBUG, "Skipped publish (no subscribers): status=0x%X, reason=%s\n", 
                               current_status, publish_reason));
                    last_published_status = current_status;
                }
            }
            
            // ===== TASK 5: Throttle CPU Usage =====
            // Sleep for 1ms to prevent CPU spinning (1000Hz check rate)
            // The actual work (GPIO reads) happens at 200Hz (5ms intervals)
            usleep(1000);
        }
    } catch (const CORBA::Exception& e) {
        e._tao_print_exception("Exception caught in main():");
        return 1;
    }

    return 0;
}