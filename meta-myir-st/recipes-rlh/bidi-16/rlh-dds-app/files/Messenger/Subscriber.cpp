/*
 * Distributed under the OpenDDS License.
 * See: http://www.opendds.org/license.html
 */

#include "DataReaderListenerImpl.h"
#include "MessengerTypeSupportImpl.h"

#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/WaitSet.h>
#include <dds/DCPS/StaticIncludes.h>
#include <dds/DCPS/security/framework/Properties.h>

#if OPENDDS_DO_MANUAL_STATIC_INCLUDES
#  include <dds/DCPS/RTPS/RtpsDiscovery.h>
#  include <dds/DCPS/transport/rtps_udp/RtpsUdp.h>
#endif

#include <dds/DdsDcpsInfrastructureC.h>
#include <dds/DdsDcpsSubscriptionC.h>

#include <ace/Log_Msg.h>
#include <ace/OS_NS_unistd.h>

#include <mysql/mysql.h>
#include <string>
#include <sstream>
#include <memory>
#include <cstring>
#include <thread>
#include <chrono>
#include <fstream> 

#include "config_shared.h"

// #define SECURITY_CERTS_PATH "/etc/ssl/dds/certs/subscriber/"

// DDS Security property names (from OpenDDS documentation)
// Using string literals directly as per OpenDDS best practices[citation:5][citation:8][citation:10]
// const char DDS_SEC_PROP_IDENTITY_CA[] = "dds.sec.auth.identity_ca";
// const char DDS_SEC_PROP_IDENTITY_CERT[] = "dds.sec.auth.identity_certificate";
// const char DDS_SEC_PROP_IDENTITY_PRIVKEY[] = "dds.sec.auth.private_key";
// const char DDS_SEC_PROP_PERM_CA[] = "dds.sec.access.permissions_ca";
// const char DDS_SEC_PROP_PERM_GOV_DOC[] = "dds.sec.access.governance";
// const char DDS_SEC_PROP_PERM_DOC[] = "dds.sec.access.permissions";

/*********************
module Messenger {

  @topic
  struct Message {
    string from;        //will hold device participant_name
    string subject;     //topic
    @key long subject_id;
    string text;
    long count;
  };
};
*********************/

#define OUTPUT_1S "PE10"
#define OUTPUT_2S "PD14"
#define OUTPUT_3S "PG7"
#define OUTPUT_4S "PE11"
#define OUTPUT_5S "PE10"
#define OUTPUT_6S "PD14"
#define OUTPUT_7S "PG7"
#define OUTPUT_8S "PE11"
#define OUTPUT_9S "PE10"
#define OUTPUT_10S "PD14"
#define OUTPUT_11S "PG7"
#define OUTPUT_12S "PE11"

#define LED_OUT1S "PD12"
#define LED_OUT2S "PE8"
#define LED_OUT3S "PI0"
#define LED_OUT4S "PG12"
#define LED_OUT5S "PD12"
#define LED_OUT6S "PE8"
#define LED_OUT7S "PI0"
#define LED_OUT8S "PG12"
#define LED_OUT9S "PD12"
#define LED_OUT10S "PE8"
#define LED_OUT11S "PI0"
#define LED_OUT12S "PG12"

#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

#define MAX_INPUT_PORT 12
#define MAX_OUTPUT_PORT 12
#define MAX_INPUT_OUTPUT 24

#define METHOD_MAPPING 7
#define METHOD_MAPPING_DDS 3

const char *gpio_ports[MAX_OUTPUT_PORT] = {
    OUTPUT_1S, OUTPUT_2S, OUTPUT_3S, OUTPUT_4S, OUTPUT_5S, OUTPUT_6S, OUTPUT_7S, OUTPUT_8S, OUTPUT_9S, OUTPUT_10S, OUTPUT_11S, OUTPUT_12S};

const char *led_ports[MAX_OUTPUT_PORT] = {
    LED_OUT1S, LED_OUT2S, LED_OUT3S, LED_OUT4S, LED_OUT5S, LED_OUT6S, LED_OUT7S, LED_OUT8S, LED_OUT9S, LED_OUT10S, LED_OUT11S, LED_OUT12S};

// Configuration structure
//struct DDSConfig
//{
//    int id;
//    bool enable;
//    int domain_id;
//    std::string topic;
//    std::string data_type;
//    std::string reliability;
//    std::string durability;
//    int deadline; // milliseconds
//    std::string sub_participant;
//    std::string transport; // RTPS_UDP only
//    int control[MAX_OUTPUT_PORT];
//    int mapping_protocol[MAX_OUTPUT_PORT];
//    std::string mapping_device[MAX_OUTPUT_PORT];
//    int selected_input[MAX_OUTPUT_PORT];
//};

DDSConfig g_config;

// ==================== FUNCTION PROTOTYPES ====================

// Bit manipulation functions
void set_bit(uint32_t *a, int i);
void clear_bit(uint32_t *a, int i);
bool is_bit_set(uint32_t number, int bit_position);

// GPIO functions
int gpio_set_level(const char *port, bool level);

// String/Binary conversion functions
uint32_t binaryStringToUint32(const std::string &bin);
std::string bits_to_string(uint32_t value);
bool parseTextToMaskValue(const std::string &text, uint32_t &value, uint32_t &mask);

// DDS message processing
void parseIncomingMessage(const std::string &from, const std::string &text, const DDSConfig &config);

// Database functions
DDSConfig loadConfigFromDB();
void updatePublisherStatusInDB(const std::string& publisher_name, uint32_t port_status, uint32_t mapping_mask);
void markPublisherOffline(const std::string& publisher_name, const std::string& status);

// Discovery functions
void printDiscoveryStatus(int current_count, const std::set<std::string>& publishers);
void checkStalePublishers();

// QoS configuration functions (if used)
void setDomainParticipantQoS(DDS::DomainParticipantQos &qos, const DDSConfig &config);
void setSubscriberQoS(DDS::SubscriberQos &qos, const DDSConfig &config);
void setDataReaderQoS(DDS::DataReaderQos &qos, const DDSConfig &config);                              

uint32_t  pre_relay_status = 0;

// Track discovered publishers
std::set<std::string> discovered_publishers;
std::map<std::string, std::chrono::steady_clock::time_point> publisher_last_seen;

//****************************************************************************
//  Function:
//       void set_bit(uint32_t *a, int i)
//       void clear_bit(uint32_t *a, int i)
//       bool is_bit_set(uint32_t number, int bit_position)
//  Summary:    Bitwise operation.
//  Description:
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24)
        return; // protect range
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24)
        return;
    *a &= ~(1UL << i);
}

bool is_bit_set(uint32_t number, int bit_position)
{
    return (number & (1UL << bit_position)) != 0;
}

// Function to write GPIO state
int gpio_set_level(const char *port, bool level)
{
    char path[128];
    snprintf(path, sizeof(path), "/sys/class/gpio/%s/value", port);
    int fd = open(path, O_WRONLY);
    if (fd < 0)
    {
        perror("Failed to open GPIO value file");
        return -1;
    }
    char value = level ? '1' : '0';
    if (write(fd, &value, 1) < 0)
    {
        perror("Failed to write GPIO value");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

uint32_t binaryStringToUint32(const std::string &bin)
{
    uint32_t value = 0;
    for (size_t i = 0; i < bin.length(); i++)
    {
        value <<= 1;
        if (bin[i] == '1')
        {
            value |= 1;
        }
    }
    return value;
}

bool parseTextToMaskValue(const std::string &text,
                          uint32_t &value,
                          uint32_t &mask)
{
    size_t pos = text.find('|');
    if (pos == std::string::npos)
        return false;

    std::string state_str = text.substr(0, pos);
    std::string mask_str = text.substr(pos + 1);

    value = binaryStringToUint32(state_str);
    mask = binaryStringToUint32(mask_str);

    return true;
}



void parseIncomingMessage(const std::string &from,
                          const std::string &text,
                          const DDSConfig &config)
{
    uint32_t current_relay_status = 0x0;
    uint32_t bitchanged = 0;
    uint32_t value = 0;
    uint32_t mask = 0;
    
    // Update publisher last seen time
    publisher_last_seen[from] = std::chrono::steady_clock::now();
    
    // Add to discovered publishers if new
    if (discovered_publishers.find(from) == discovered_publishers.end()) {
        discovered_publishers.insert(from);
        ACE_DEBUG((LM_DEBUG, "🔍 NEW PUBLISHER DISCOVERED: %s (Total: %zu)\n", 
                   from.c_str(), discovered_publishers.size()));
    }

    // (1) parse text → value + mask
    if (!parseTextToMaskValue(text, value, mask))
    {
        ACE_DEBUG((LM_DEBUG, "Invalid text format: %C\n", text.c_str()));
        return;
    }
    
    // ===== UPDATE DATABASE WITH PUBLISHER STATUS =====
    updatePublisherStatusInDB(from, value, mask);

    ACE_DEBUG((LM_DEBUG,
               "[DDS] Parsed value=0x%X mask=0x%X from=%C\n",
               value, mask, from.c_str()));

    // Loop each output i
    current_relay_status = 0x0;
    for (int i = 0; i < MAX_OUTPUT_PORT; i++)
    {
        
        // (2) Check control + protocol
        ACE_DEBUG((LM_DEBUG,
               "[CONFIG] config.control[%d] = %d, config.mapping_protocol[%d] = %d\n", 
               i, config.control[i], i, config.mapping_protocol[i]));
               
        if (!(config.control[i] == METHOD_MAPPING && config.mapping_protocol[i] == METHOD_MAPPING_DDS))
        {
            continue;
        }

        // (3) Check device match
        if (!config.mapping_device[i].empty() &&
            config.mapping_device[i] != from)
        {
            continue;
        }

        // (4) Get selected input bit
        int input_bit = config.selected_input[i];

        if (input_bit < 0 || input_bit >= 32)
        {
            continue;
        }

        // Check mask bit
        if ((mask & (1 << input_bit)) == 0)
        {
            continue; // mask = 0 → ignore
        }

        // Get value bit
        bool bit_val = (value & (1 << input_bit)) != 0;
        gpio_set_level(gpio_ports[i], bit_val);
        gpio_set_level(led_ports[i], bit_val);

        if (bit_val)
            set_bit(&current_relay_status, i);

        ACE_DEBUG((LM_DEBUG,
                   "[DDS] Output[%d] <= Input[%d] (%d)\n",
                   i, input_bit, bit_val));
    }

    if (current_relay_status != pre_relay_status)
    {
        MYSQL mysql;
        mysql_init(&mysql);
        char s[100];
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql); // close mysql connection
            return;
        }

        bitchanged = current_relay_status ^ pre_relay_status;
        pre_relay_status = current_relay_status;
        for (int i = 0; i < MAX_OUTPUT_PORT; i++)
        {
            if (is_bit_set(bitchanged, i))
            {
                if (is_bit_set(current_relay_status, i))
                    snprintf(s, sizeof(s), "UPDATE output SET status=1 WHERE id=%d;", i);
                else
                    snprintf(s, sizeof(s), "UPDATE output SET status=0 WHERE id=%d;", i);
                mysql_query(&mysql, s);
                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES ('Relay %d status changed by Input mapping via DDS.');", i + 1);
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            }
        }

        mysql_query(&mysql, "UPDATE updated SET status=1;");
        mysql_close(&mysql); // close mysql connection
    }
}

#if 0
// Helper function to append security properties
void append_security_property(DDS::PropertySeq& props, const char* name, const char* value)
{
    if (!value || strlen(value) == 0) return;
    
    const DDS::Property_t prop = {name, value, false /*propagate*/};
    const unsigned int len = props.length();
    props.length(len + 1);
    props[len] = prop;
}

// Helper function to check if a file exists
bool file_exists(const std::string& path)
{
    std::ifstream f(path.c_str());
    return f.good();
}

// Initialize security configuration with fixed paths
void init_security_config(SecurityConfig& security)
{
    security.enable = false;
    security.secure_port_start = 11400;
    
    // Set fixed security paths with file: URI scheme as required by OpenDDS[citation:5][citation:10]
    security.auth_ca_file = std::string("file:") + SECURITY_CERTS_PATH + "auth_ca.pem";
    security.id_cert_file = std::string("file:") + SECURITY_CERTS_PATH + "id_cert.pem";
    security.id_key_file = std::string("file:") + SECURITY_CERTS_PATH + "id_key.pem";
    security.perm_ca_file = std::string("file:") + SECURITY_CERTS_PATH + "permissions_ca_cert.pem";
    security.governance_file = std::string("file:") + SECURITY_CERTS_PATH + "governance.smime";
    security.permissions_file = std::string("file:") + SECURITY_CERTS_PATH + "permissions.smime";
    
    // ACE_DEBUG((LM_DEBUG, "Security certificates path: %s\n", SECURITY_CERTS_PATH));
    // ACE_DEBUG((LM_DEBUG, "  Auth CA: %s\n", security.auth_ca_file.c_str()));
    // ACE_DEBUG((LM_DEBUG, "  ID Cert: %s\n", security.id_cert_file.c_str()));
    // ACE_DEBUG((LM_DEBUG, "  ID Key: %s\n", security.id_key_file.c_str()));
    // ACE_DEBUG((LM_DEBUG, "  Perm CA: %s\n", security.perm_ca_file.c_str()));
    // ACE_DEBUG((LM_DEBUG, "  Governance: %s\n", security.governance_file.c_str()));
    // ACE_DEBUG((LM_DEBUG, "  Permissions: %s\n", security.permissions_file.c_str()));
}

// Function to check if security should be enabled
bool should_enable_security(const DDSConfig& config)
{
    // Security is enabled if either:
    // 1. transport is explicitly set to "RTPS_SECURE", OR
    // 2. security.enable flag is true
    return (config.transport == "RTPS_SECURE" || config.security.enable);
}

// Function to validate security configuration
bool validate_security_config(const SecurityConfig& security)
{
    if (!security.enable) return true;
    
    bool valid = true;
    
    // Check if OpenDDS has security support
    if (!TheServiceParticipant->get_security()) {
        ACE_DEBUG((LM_ERROR, "ERROR: OpenDDS was not built with security support\n"));
        return false;
    }
    
    // Strip file:// prefix for file existence check
    auto strip_uri = [](const std::string& path) -> std::string {
        if (path.find("file://") == 0) return path.substr(7);
        return path;
    };
    
    if (!file_exists(strip_uri(security.auth_ca_file))) {
        ACE_DEBUG((LM_ERROR, "ERROR: Auth CA file not found: %s\n", strip_uri(security.auth_ca_file).c_str()));
        valid = false;
    }
    if (!file_exists(strip_uri(security.id_cert_file))) {
        ACE_DEBUG((LM_ERROR, "ERROR: Identity certificate not found: %s\n", strip_uri(security.id_cert_file).c_str()));
        valid = false;
    }
    if (!file_exists(strip_uri(security.id_key_file))) {
        ACE_DEBUG((LM_ERROR, "ERROR: Private key not found: %s\n", strip_uri(security.id_key_file).c_str()));
        valid = false;
    }
    if (!file_exists(strip_uri(security.perm_ca_file))) {
        ACE_DEBUG((LM_ERROR, "ERROR: Permissions CA file not found: %s\n", strip_uri(security.perm_ca_file).c_str()));
        valid = false;
    }
    if (!file_exists(strip_uri(security.governance_file))) {
        ACE_DEBUG((LM_ERROR, "ERROR: Governance file not found: %s\n", strip_uri(security.governance_file).c_str()));
        valid = false;
    }
    if (!file_exists(strip_uri(security.permissions_file))) {
        ACE_DEBUG((LM_ERROR, "ERROR: Permissions file not found: %s\n", strip_uri(security.permissions_file).c_str()));
        valid = false;
    }
    
    return valid;
}


// ==================== IMPORTANT FIX FOR OpenDDS 3.30.0 ====================
// The correct way to configure security in OpenDDS 3.30.0 is to use the
// built-in security plugins and set the property names as string literals.
// Reference: OpenDDS Developer's Guide - DDS Security Configuration
// =========================================================================
bool configure_security_if_needed(DDS::DomainParticipantQos& qos, const DDSConfig& config)
{
    //if (!should_enable_security(config)) {
    //    ACE_DEBUG((LM_DEBUG, "Security not required (transport=%s, security.enable=%d)\n", 
    //               config.transport.c_str(), config.security.enable));
    //    return true;
    //}
    
    if (!config.security.enable)
        return true;
    
    ACE_DEBUG((LM_DEBUG, "Security is REQUIRED (transport=%s)\n", config.transport.c_str()));
    
    if (!validate_security_config(config.security)) {
        ACE_DEBUG((LM_ERROR, "Security validation failed! Cannot enable RTPS_SECURE\n"));
        return false;
    }
    
    ACE_DEBUG((LM_DEBUG, "Configuring security for DomainParticipant\n"));
    
    DDS::PropertySeq& props = qos.property.value;
    
    // Register the built-in security plugins (this is critical for OpenDDS 3.30.0)
    append_security_property(props, "OpenDDS.Security.AuthenticationPlugin", "BuiltinPlugin");
    append_security_property(props, "OpenDDS.Security.AccessControlPlugin", "BuiltinPlugin");
    append_security_property(props, "OpenDDS.Security.CryptographicPlugin", "BuiltinPlugin");
    
    // Add all required security properties
    append_security_property(props, DDS_SEC_PROP_IDENTITY_CA, config.security.auth_ca_file.c_str());
    append_security_property(props, DDS_SEC_PROP_PERM_CA, config.security.perm_ca_file.c_str());
    append_security_property(props, DDS_SEC_PROP_PERM_GOV_DOC, config.security.governance_file.c_str());
    append_security_property(props, DDS_SEC_PROP_IDENTITY_CERT, config.security.id_cert_file.c_str());
    append_security_property(props, DDS_SEC_PROP_IDENTITY_PRIVKEY, config.security.id_key_file.c_str());
    append_security_property(props, DDS_SEC_PROP_PERM_DOC, config.security.permissions_file.c_str());
    
    ACE_DEBUG((LM_DEBUG, "Security configuration applied:\n"));
    ACE_DEBUG((LM_DEBUG, "  Identity CA: %s\n", config.security.auth_ca_file.c_str()));
    ACE_DEBUG((LM_DEBUG, "  Identity Cert: %s\n", config.security.id_cert_file.c_str()));
    ACE_DEBUG((LM_DEBUG, "  Governance: %s\n", config.security.governance_file.c_str()));
    
    return true;
}

// Function to configure security for DomainParticipant
bool configure_security(DDS::DomainParticipantQos& qos, const SecurityConfig& security)
{
    if (!security.enable) {
        return true;
    }
    
    ACE_DEBUG((LM_DEBUG, "Configuring security for DomainParticipant\n"));
    
    DDS::PropertySeq& props = qos.property.value;
    
    // Use string literals directly - these are the correct property names for OpenDDS 3.30.0
    const char* identity_ca = "dds.sec.auth.identity_ca";
    const char* identity_cert = "dds.sec.auth.identity_certificate";
    const char* private_key = "dds.sec.auth.private_key";
    const char* permissions_ca = "dds.sec.access.permissions_ca";
    const char* governance = "dds.sec.access.governance";
    const char* permissions = "dds.sec.access.permissions";
    
    // Add security properties
    append_security_property(props, identity_ca, security.auth_ca_file.c_str());
    append_security_property(props, identity_cert, security.id_cert_file.c_str());
    append_security_property(props, private_key, security.id_key_file.c_str());
    append_security_property(props, permissions_ca, security.perm_ca_file.c_str());
    append_security_property(props, governance, security.governance_file.c_str());
    append_security_property(props, permissions, security.permissions_file.c_str());
    
    ACE_DEBUG((LM_DEBUG, "Security configuration applied successfully\n"));
    return true;
}
#endif 

// Print discovery status with detailed publisher list
void printDiscoveryStatus(int current_count, const std::set<std::string>& publishers)
{
    static int last_count = -1;
    
    if (current_count != last_count) {
        last_count = current_count;
        
        if (current_count > 0) {
            ACE_DEBUG((LM_DEBUG, "\n🔗 ===== DISCOVERY STATUS =====\n"));
            ACE_DEBUG((LM_DEBUG, "Connected to %d publisher(s):\n", current_count));
            int idx = 1;
            for (const auto& pub : publishers) {
                ACE_DEBUG((LM_DEBUG, "  %d. %s\n", idx++, pub.c_str()));
            }
            ACE_DEBUG((LM_DEBUG, "==============================\n\n"));
        } else {
            ACE_DEBUG((LM_DEBUG, "🔍 No publishers connected. Waiting for discovery...\n"));
        }
    }
}

void checkStalePublishers()
{
    auto now = std::chrono::steady_clock::now();
    auto stale_threshold = std::chrono::seconds(30);
    std::vector<std::string> stale_publishers;
    
    for (const auto& pair : publisher_last_seen) {
        if (now - pair.second > stale_threshold) {
            stale_publishers.push_back(pair.first);
        }
    }
    
    for (const auto& stale : stale_publishers) {
        discovered_publishers.erase(stale);
        publisher_last_seen.erase(stale);
        // Mark as stale/offline in database
        markPublisherOffline(stale, "stale");
        ACE_DEBUG((LM_DEBUG, "⚠️ Publisher %s removed (stale - no messages for 30 seconds)\n", stale.c_str()));
    }
}


// Load configuration from MySQL database
DDSConfig loadConfigFromDB()
{
    DDSConfig config{};
    MYSQL *conn = mysql_init(nullptr);

    if (!conn)
    {
        ACE_ERROR((LM_ERROR, "mysql_init() failed\n"));
        config.enable = false;
        return config;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0))
    {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        config.enable = false;
        return config;
    }

    if (mysql_query(conn, "SELECT * FROM dds_config WHERE enable = 1 LIMIT 1"))
    {
        ACE_ERROR((LM_ERROR, "SELECT failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        config.enable = false;
        return config;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (!result)
    {
        ACE_ERROR((LM_ERROR, "mysql_store_result() failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        config.enable = false;
        return config;
    }

    MYSQL_ROW row = mysql_fetch_row(result);
    if (row)
    {
        config.id = atoi(row[0]);
        config.enable = (atoi(row[1]) != 0);
        config.domain_id = atoi(row[2]);
        config.topic = row[3] ? row[3] : "default_topic";
        config.data_type = row[4] ? row[4] : "int";
        config.reliability = row[5] ? row[5] : "RELIABLE";
        config.durability = row[6] ? row[6] : "TRANSIENT_LOCAL";
        config.deadline = atoi(row[7]);
        config.sub_participant = row[9] ? row[9] : "SubscriberParticipant";
        config.transport = row[12] ? row[12] : "RTPS_UDP";
        
        // In loadConfigFromDB() - after loading config.transport
        config.transport = row[12] ? row[12] : "RTPS_UDP";
        
        // Check if RTPS_SECURE is specified
        //if (config.transport == "RTPS_SECURE") {
        //    config.security.enable = true;
        //    
        //    // Check if OpenDDS was built with security
        //    if (!TheServiceParticipant->get_security()) {
        //        config.transport = "RTPS_UDP";
        //        config.security.enable = false;
        //    } 
        //    else {
        //        ACE_DEBUG((LM_DEBUG, "RTPS_SECURE transport configured with security\n"));
        //        
        //        // Validate security files exist
        //        if (!file_exists(config.security.auth_ca_file)) {
        //            ACE_DEBUG((LM_DEBUG, "Auth CA file not found: %s\n", config.security.auth_ca_file.c_str()));
        //            config.security.enable = false;
        //        }
        //        if (!file_exists(config.security.id_cert_file)) {
        //            ACE_DEBUG((LM_DEBUG, "Identity certificate not found: %s\n", config.security.id_cert_file.c_str()));
        //            config.security.enable = false;
        //        }
        //        if (!file_exists(config.security.id_key_file)) {
        //            ACE_DEBUG((LM_DEBUG, "Private key not found: %s\n", config.security.id_key_file.c_str()));
        //            config.security.enable = false;
        //        }
        //        if (!file_exists(config.security.governance_file)) {
        //            ACE_DEBUG((LM_DEBUG, "Governance file not found: %s\n", config.security.governance_file.c_str()));
        //            config.security.enable = false;
        //        }
        //        if (!file_exists(config.security.permissions_file)) {
        //            ACE_DEBUG((LM_DEBUG, "Permissions file not found: %s\n", config.security.permissions_file.c_str()));
        //            config.security.enable = false;
        //        }
        //        
        //        if (!config.security.enable) {
        //            ACE_DEBUG((LM_DEBUG, "Security files missing, falling back to RTPS_UDP\n"));
        //            config.transport = "RTPS_UDP";
        //        }
        //    }
        //}

        ACE_DEBUG((LM_DEBUG, "Loaded config: ID=%d, Topic=%s, Participant=%s, Transport=%s, Security=%s\n",
                   config.id, config.topic.c_str(), config.sub_participant.c_str(),
                   config.transport.c_str(), config.security.enable ? "ENABLED" : "DISABLED")); 
    }
    else
    {
        ACE_DEBUG((LM_DEBUG, "No enabled configuration found\n"));
        config.enable = false;
    }

    mysql_free_result(result);

    if (mysql_query(conn, "SELECT control, mapping_protocol, mapping_device,selected_input, status FROM output LIMIT 12"))
    {
        ACE_ERROR((LM_ERROR, "SELECT failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        config.enable = false;
        return config;
    }

    result = mysql_store_result(conn);
    if (result)
    {
        int i = 0;
        while ((row = mysql_fetch_row(result)) && i < 12)
        {
            // Handle control (tinyint)
            config.control[i] = (row[0] != NULL) ? atoi(row[0]) : 0;

            // Handle mapping_protocol (tinyint)
            config.mapping_protocol[i] = (row[1] != NULL) ? atoi(row[1]) : 1;

            // Handle mapping_device (varchar(30))
            if (row[2])
            {
                config.mapping_device[i] = row[2];
            }
            else
            {
                config.mapping_device[i].clear();
            }

            // Handle selected_input (tinyint)
            config.selected_input[i] = (row[3] != NULL) ? atoi(row[3]) : 0;

            if (row[4] != NULL)
            {
                int value = atoi(row[4]);
                if (value == 1)
                    set_bit(&pre_relay_status, i);
            }
            i++;
        }
        mysql_free_result(result);
    }

    mysql_close(conn);
    return config;
}

std::string bits_to_string(uint32_t value)
{
    std::string s;
    s.reserve(32);
    for (int i = 31; i >= 0; --i) {
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

// Helper function to get local time as string with proper DST handling
std::string getLocalTimeString() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    
    // Use localtime which automatically handles DST
    struct tm* local_time = std::localtime(&now_time);
    
    // Format as YYYY-MM-DD HH:MM:SS
    char time_buffer[64];
    strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", local_time);
    
    return std::string(time_buffer);
}

// Helper function to get local time as time_t (Unix timestamp in local timezone)
std::time_t getLocalTimeT() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    
    // Get local time offset
    struct tm* local_tm = std::localtime(&now_time);
    std::time_t local_time = std::mktime(local_tm); // mktime assumes local timezone
    
    return local_time;
}

// Add this function to update publisher status in database
void updatePublisherStatusInDB(const std::string& publisher_name, 
                                uint32_t port_status, 
                                uint32_t mapping_mask)
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        ACE_ERROR((LM_ERROR, "mysql_init() failed for status update\n"));
        return;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return;
    }

    // Get local time with proper DST handling
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    struct tm* local_time = std::localtime(&now_time);  // This handles DST automatically
    
    char time_buffer[64];
    strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", local_time);
    
    // Convert to binary string for display
    std::string port_status_bin = bits_to_string(port_status);
    std::string mapping_mask_bin = bits_to_string(mapping_mask);
    
    // Escape strings for SQL
    char escaped_publisher[255];
    char escaped_port_bin[64];
    char escaped_mask_bin[64];
    char escaped_time[64];
    
    mysql_real_escape_string(conn, escaped_publisher, publisher_name.c_str(), publisher_name.length());
    mysql_real_escape_string(conn, escaped_port_bin, port_status_bin.c_str(), port_status_bin.length());
    mysql_real_escape_string(conn, escaped_mask_bin, mapping_mask_bin.c_str(), mapping_mask_bin.length());
    mysql_real_escape_string(conn, escaped_time, time_buffer, strlen(time_buffer));
    
    // UPSERT - Insert or update using local time instead of NOW()
    char query[1024];
    snprintf(query, sizeof(query),
        "INSERT INTO dds_publisher_status "
        "(publisher_name, domain_id, topic, port_status, mapping_mask, status, last_seen, messages_received, last_port_status_bin, last_mapping_mask_bin) "
        "VALUES ('%s', %d, '%s', %u, %u, 'online', '%s', 1, '%s', '%s') "
        "ON DUPLICATE KEY UPDATE "
        "port_status = %u, "
        "mapping_mask = %u, "
        "status = 'online', "
        "last_seen = '%s', "
        "messages_received = messages_received + 1, "
        "last_port_status_bin = '%s', "
        "last_mapping_mask_bin = '%s'",
        escaped_publisher, g_config.domain_id, g_config.topic.c_str(),
        port_status, mapping_mask, escaped_time, escaped_port_bin, escaped_mask_bin,
        port_status, mapping_mask, escaped_time, escaped_port_bin, escaped_mask_bin);
    
    if (mysql_query(conn, query)) {
        ACE_ERROR((LM_ERROR, "Failed to update publisher status: %s\n", mysql_error(conn)));
    }
    
    mysql_close(conn);
}

// Function to mark publisher as offline/stale
void markPublisherOffline(const std::string& publisher_name, const std::string& status)
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) return;

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        mysql_close(conn);
        return;
    }

    char escaped_publisher[255];
    mysql_real_escape_string(conn, escaped_publisher, publisher_name.c_str(), publisher_name.length());
    
    char query[512];
    snprintf(query, sizeof(query),
        "UPDATE dds_publisher_status SET status = '%s', last_seen = NOW() "
        "WHERE publisher_name = '%s'",
        status.c_str(), escaped_publisher);
    
    mysql_query(conn, query);
    mysql_close(conn);
}

// Function to get all online publishers (for web UI)
// This would be called by a separate PHP script, not from subscriber
// But we'll keep it here for reference
/*
SELECT publisher_name, port_status, mapping_mask, 
       last_port_status_bin, last_mapping_mask_bin, 
       messages_received, last_seen 
FROM dds_publisher_status 
WHERE status = 'online' 
ORDER BY last_seen DESC
*/


int ACE_TMAIN(int argc, ACE_TCHAR* argv[])
{
    try {
        g_config = loadConfigFromDB();
        if (!g_config.enable)
        {
            ACE_DEBUG((LM_DEBUG, "Subscriber is disabled, exiting\n"));
            return 0;
        }

        ACE_DEBUG((LM_DEBUG, "\n=== Starting DDS Subscriber ===\n"));
        ACE_DEBUG((LM_DEBUG, "Transport mode: %s\n", g_config.transport.c_str()));
        
        // Enable security globally if needed
        if (g_config.transport == "RTPS_SECURE") {
            TheServiceParticipant->set_security(true);
            ACE_DEBUG((LM_DEBUG, "Global security enabled\n"));
        }
        
        // Initialize DomainParticipantFactory
        DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);
        
        // Configure participant QoS with name
        DDS::DomainParticipantQos participant_qos;
        dpf->get_default_participant_qos(participant_qos);
        
        // Set participant name
        DDS::PropertySeq& properties = participant_qos.property.value;
        properties.length(properties.length() + 1);
        properties[properties.length() - 1].name = CORBA::string_dup("dds.participant.name");
        properties[properties.length() - 1].value = CORBA::string_dup(g_config.sub_participant.c_str());
        properties[properties.length() - 1].propagate = true;
        
        // Configure security if enabled
        //if (g_config.security.enable) {
        //    if (!configure_security(participant_qos, g_config.security)) {
        //        ACE_ERROR((LM_ERROR, "Failed to configure security, falling back to RTPS_UDP\n"));
        //        g_config.transport = "RTPS_UDP";
        //        g_config.security.enable = false;
        //    }
        //}
        
        // Create DomainParticipant
        DDS::DomainParticipant_var participant =
          dpf->create_participant(g_config.domain_id,
                                  participant_qos,
                                  0,
                                  OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!participant) {
          ACE_ERROR_RETURN((LM_ERROR, "create_participant failed!\n"), 1);
        }
        
        // Report security status
        if (g_config.security.enable && g_config.transport == "RTPS_SECURE") {
            ACE_DEBUG((LM_DEBUG, "✓ RTPS_SECURE mode ACTIVE - Communications are encrypted and authenticated\n"));
        } else {
            ACE_DEBUG((LM_DEBUG, "✓ RTPS_UDP mode ACTIVE - Unsecured communication\n"));
        }
        
        // Register Type (Messenger::Message)
        Messenger::MessageTypeSupport_var ts = new Messenger::MessageTypeSupportImpl;
        
        if (ts->register_type(participant, "") != DDS::RETCODE_OK) {
          ACE_ERROR_RETURN((LM_ERROR, "register_type failed!\n"), 1);
        }
        
        // Create Topic
        CORBA::String_var type_name = ts->get_type_name();
        DDS::Topic_var topic = participant->create_topic(g_config.topic.c_str(),
                                    type_name,
                                    TOPIC_QOS_DEFAULT,
                                    0,
                                    OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!topic) {
          ACE_ERROR_RETURN((LM_ERROR, "create_topic failed!\n"), 1);
        }
        
        // Create Subscriber
        DDS::Subscriber_var subscriber = participant->create_subscriber(SUBSCRIBER_QOS_DEFAULT,
                                         0,
                                         OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!subscriber) {
          ACE_ERROR_RETURN((LM_ERROR, "create_subscriber failed!\n"), 1);
        }
        
        // Create DataReader with listener
        DDS::DataReaderListener_var listener(new DataReaderListenerImpl);
        
        DDS::DataReaderQos reader_qos;
        subscriber->get_default_datareader_qos(reader_qos);
        reader_qos.reliability.kind = DDS::RELIABLE_RELIABILITY_QOS;
        
        DDS::DataReader_var reader = subscriber->create_datareader(topic,
                                        reader_qos,
                                        listener,
                                        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!reader) {
          ACE_ERROR_RETURN((LM_ERROR, "create_datareader failed!\n"), 1);
        }
        
        Messenger::MessageDataReader_var reader_i = Messenger::MessageDataReader::_narrow(reader);
        
        if (!reader_i) {
          ACE_ERROR_RETURN((LM_ERROR, "_narrow failed!\n"), 1);
        }
        
        // ACE_DEBUG((LM_DEBUG,
        //            ACE_TEXT("\n========================================\n")
        //            ACE_TEXT("Subscriber is running and ready to accept\n")
        //            ACE_TEXT("messages from ANY publisher on:\n")
        //            ACE_TEXT("  - Domain ID: %d\n")
        //            ACE_TEXT("  - Topic: '%s'\n")
        //            ACE_TEXT("  - Type: Messenger::Message\n")
        //            ACE_TEXT("  - Security: %s\n")
        //            ACE_TEXT("========================================\n")
        //            ACE_TEXT("Press Ctrl+C to stop\n\n"),
        //            g_config.domain_id, g_config.topic.c_str(),
        //            g_config.security.enable ? "ENABLED" : "DISABLED"));
        // 
        // // Track connected publishers
        // int last_publisher_count = 0;
        // 
        // // Keep running indefinitely
        // while (true) {
        //     DDS::SubscriptionMatchedStatus matches;
        //     if (reader->get_subscription_matched_status(matches) == DDS::RETCODE_OK) {
        //       if (matches.current_count != last_publisher_count) {
        //         last_publisher_count = matches.current_count;
        //         if (matches.current_count > 0) {
        //             ACE_DEBUG((LM_DEBUG, "Connected to %d publisher(s). Listening for messages...\n", matches.current_count));
        //         } else {
        //             ACE_DEBUG((LM_DEBUG, "No publishers connected. Waiting for publishers...\n"));
        //         }
        //       }
        //     }
        //     
        //     ACE_OS::sleep(1);
        // }
        
        ACE_DEBUG((LM_DEBUG,
                   ACE_TEXT("\n========================================\n")
                   ACE_TEXT("Subscriber is running and ready to accept\n")
                   ACE_TEXT("messages from ANY publisher on:\n")
                   ACE_TEXT("  - Domain ID: %d\n")
                   ACE_TEXT("  - Topic: '%s'\n")
                   ACE_TEXT("  - Type: Messenger::Message\n")
                   ACE_TEXT("  - Security: DISABLED\n")
                   ACE_TEXT("========================================\n")
                   ACE_TEXT("RTPS Discovery is ACTIVE - Will auto-detect\n")
                   ACE_TEXT("publishers on the same domain/topic\n")
                   ACE_TEXT("Press Ctrl+C to stop\n\n"),
                   g_config.domain_id, g_config.topic.c_str()));
                   
        // Track connected publishers
        int last_publisher_count = 0;
        int discovery_check_counter = 0;
        
        // Keep running indefinitely
        while (true) {
            DDS::SubscriptionMatchedStatus matches;
            if (reader->get_subscription_matched_status(matches) == DDS::RETCODE_OK) {
              if (matches.current_count != last_publisher_count) {
                last_publisher_count = matches.current_count;
                printDiscoveryStatus(last_publisher_count, discovered_publishers);
              }
            }
            
            // Every 10 seconds, check for stale publishers and log discovery status
            discovery_check_counter++;
            if (discovery_check_counter >= 10) {
                discovery_check_counter = 0;
                checkStalePublishers();
                
                // Log current discovery status if no publishers
                if (discovered_publishers.empty()) {
                    static int no_pub_counter = 0;
                    no_pub_counter++;
                    if (no_pub_counter % 6 == 0) {  // Every 60 seconds
                        ACE_DEBUG((LM_DEBUG, "🔍 Discovery active: Waiting for publishers on domain %d, topic '%s'\n",
                                   g_config.domain_id, g_config.topic.c_str()));
                    }
                }
            }
            
            ACE_OS::sleep(1);
        }
    
    } catch (const CORBA::Exception& e) {
      e._tao_print_exception("Exception caught in main():");
      return 1;
    }
    
    return 0;
}