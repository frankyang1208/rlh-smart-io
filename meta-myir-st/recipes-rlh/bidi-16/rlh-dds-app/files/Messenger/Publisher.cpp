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

#include <cstdlib>

// INPUT PORT DEFINED
#define INPUT_1S "PE0"
#define INPUT_2S "PD15"
#define INPUT_3S "PI2"
#define INPUT_4S "PC13"
#define INPUT_5S "PE0"
#define INPUT_6S "PD15"
#define INPUT_7S "PI2"
#define INPUT_8S "PC13"
#define INPUT_9S "PE0"
#define INPUT_10S "PD15"
#define INPUT_11S "PI2"
#define INPUT_12S "PC13"

#define MAX_INPUT_PORT 12
#define MAX_OUTPUT 12
#define MAX_INPUT_OUTPUT 24

// Comment out ACE_DEBUG - uncomment the following line to disable
#ifdef ACE_DEBUG
#undef ACE_DEBUG
#endif
#define ACE_DEBUG(x) ((void)0)

// DDS Security artifact file locations
// const char auth_ca_file[] = "file:identity_ca_cert.pem";
// const char perm_ca_file[] = "file:permissions_ca_cert.pem";
// const char id_cert_file[] = "file:test_participant_01_cert.pem";
// const char id_key_file[] = "file:test_participant_01_private_key.pem";
// const char governance_file[] = "file:governance_signed.p7s";
// const char permissions_file[] = "file:permissions_01_signed.p7s";

const char auth_ca_file[] = "file:///etc/ssl/dds/certs/identity_ca_cert.pem";
const char perm_ca_file[] = "file:///etc/ssl/dds/certs/permissions_ca_cert.pem";
const char id_cert_file[] = "file:///etc/ssl/dds/certs/publisher_part_cert.pem";
const char id_key_file[] = "file:///etc/ssl/dds/certs/publisher_part_private_key.pem";
const char governance_file[] = "file:///etc/ssl/dds/certs/governance_signed.p7s";
const char permissions_file[] = "file:///etc/ssl/dds/certs/permissions_publisher_signed.p7s";

// DDS Security property names
const char DDSSEC_PROP_IDENTITY_CA[] = "dds.sec.auth.identity_ca";
const char DDSSEC_PROP_IDENTITY_CERT[] = "dds.sec.auth.identity_certificate";
const char DDSSEC_PROP_IDENTITY_PRIVKEY[] = "dds.sec.auth.private_key";
const char DDSSEC_PROP_PERM_CA[] = "dds.sec.access.permissions_ca";
const char DDSSEC_PROP_PERM_GOV_DOC[] = "dds.sec.access.governance";
const char DDSSEC_PROP_PERM_DOC[] = "dds.sec.access.permissions";

using OpenDDS::DCPS::String;

/**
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
 *
 * Fields:
 *
 * - enable              : Enables/disables DDS security features
 * - secure_port_start   : Starting port range for secure RTPS communication
 *
 * Certificate / identity files:
 * - auth_ca_file        : CA certificate used to validate identity chain
 * - id_cert_file        : Participant identity certificate
 * - id_key_file         : Private key corresponding to identity certificate
 *
 * Permission enforcement:
 * - perm_ca_file        : CA certificate used for permissions validation
 * - governance_file     : Governance document defining security rules
 * - permissions_file    : Permissions document defining access rights
 */
struct SecurityConfig
{
    bool enable;
    int secure_port_start;
    std::string auth_ca_file;
    std::string id_cert_file;
    std::string id_key_file;
    std::string perm_ca_file;
    std::string governance_file;
    std::string permissions_file;
};

// DiscoveryConfig structure for RTPS discovery
#if 0
struct DiscoveryConfig
{
    bool use_rtps_discovery;
    bool disable_multicast;
    std::string peer_addresses;  // Comma-separated list of peer addresses
    int resend_period;           // Discovery resend period in seconds
};
#endif

/**
 * @brief DDS runtime configuration structure
 *
 * This structure holds all runtime parameters used to configure and control
 * a DDS publisher instance, including communication settings, transport mode,
 * input mapping, and optional security/discovery features.
 *
 * Key components:
 *
 * - General control:
 *   - id           : Database configuration ID
 *   - enable       : Enables/disables DDS publisher runtime
 *   - domain_id    : DDS domain identifier
 *
 * - Topic & QoS configuration:
 *   - topic        : DDS topic name
 *   - data_type    : DDS message type name
 *   - reliability  : Reliability QoS policy (e.g., RELIABLE / BEST_EFFORT)
 *   - durability   : Durability QoS policy
 *   - deadline     : Deadline QoS value (if used)
 *
 * - Publisher settings:
 *   - pub_participant       : DDS participant name
 *   - pub_default_payload   : Default payload content
 *   - pub_publish_rate      : Publish frequency in Hz
 *
 * - Transport:
 *   - transport : DDS transport type (e.g., RTPS_UDP, RTPS_SECURE)
 *
 * - GPIO / Input mapping:
 *   - invert[MAX_INPUT_PORT] : Per-input inversion flags
 *   - mapping_mask           : Bitmask defining active input-output mapping
 *
 * - Security:
 *   - security : DDS security configuration (certificates, permissions, etc.)
 *
 * - Discovery:
 *   - discovery : DDS discovery configuration (RTPS behavior, multicast settings, etc.)
 */
struct DDSConfig
{
    int id;
    bool enable;
    int domain_id;
    std::string topic;
    std::string data_type;
    std::string reliability;
    std::string durability;
    int deadline;
    std::string pub_participant;
    std::string pub_default_payload;
    int pub_publish_rate;
    std::string transport;
    int invert[MAX_INPUT_PORT];
    uint32_t mapping_mask;
    SecurityConfig security;
#if 0    
    DiscoveryConfig discovery;  // Add discovery config
#endif    
};

const char *gpio_ports[MAX_INPUT_PORT] = {
    INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, INPUT_5S, INPUT_6S, 
    INPUT_7S, INPUT_8S, INPUT_9S, INPUT_10S, INPUT_11S, INPUT_12S};

// Bit operations
void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}

bool is_bit_set(uint32_t number, int bit_position)
{
    return (number & (1UL << bit_position)) != 0;
}

// GPIO functions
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

/**
 * @brief Read GPIO input states and convert to bitmask
 *
 * This function reads the hardware GPIO levels for all configured input ports
 * and converts them into a 32-bit bitmask representation.
 *
 * Behavior:
 * 1. Iterates through all input ports (MAX_INPUT_PORT)
 * 2. Reads GPIO level using gpio_get_level()
 * 3. Applies inversion logic from configuration:
 *    - If invert[i] == 0: normal mapping
 *    - If invert[i] == 1: inverted logic
 * 4. Sets or clears corresponding bit in the returned bitmask
 *
 * Bitmask format:
 * - Bit i = 1 → input i is considered ACTIVE
 * - Bit i = 0 → input i is considered INACTIVE
 *
 * Error handling:
 * - If GPIO read fails (ret < 0), that input is skipped
 *
 * @param config Reference to DDSConfig containing invert settings
 * @return uint32_t Bitmask representing current input states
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

std::string bits_to_string(uint32_t value)
{
    std::string s;
    s.reserve(32);
    for (int i = 31; i >= 0; --i) {
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

void append(DDS::PropertySeq& props, const String& name, const String& value, bool propagate = false)
{
  const DDS::Property_t prop = {name.c_str(), value.c_str(), propagate};
  const unsigned int len = props.length();
  props.length(len + 1);
  props[len] = prop;
}


bool file_exists(const std::string& path)
{
    std::ifstream f(path.c_str());
    return f.good();
}

/**
 * @brief Reload GPIO/input mapping configuration from database
 *
 * This function refreshes runtime input configuration from the MySQL table `input`.
 * It updates per-input settings used by the DDS publisher for state mapping.
 *
 * Behavior:
 * 1. Clears existing `mapping_mask`
 * 2. Queries up to MAX_INPUT_PORT rows from `input` table
 * 3. For each row:
 *    - Loads inversion flag (invert[i])
 *    - Loads pairing flag and updates mapping_mask bitset
 * 4. Logs updated configuration for debugging purposes
 *
 * Database fields mapping:
 * - row[0] : invert flag (0/1)
 * - row[1] : pair flag (0/1) indicating input-output mapping
 *
 * @param config Reference to DDSConfig structure to update
 * @param conn   Active MySQL connection handle (must already be connected)
 */
void reloadInputConfig(DDSConfig &config, MYSQL *conn)
{
    // Clear current mapping_mask before rebuilding
    config.mapping_mask = 0;
    
    // Query input configuration
    if (mysql_query(conn, "SELECT invert, pair FROM input LIMIT 12;") == 0) {
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_INPUT_PORT) {
                // Reload invert setting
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
 * It performs the following steps:
 * 1. Initialize MySQL connection
 * 2. Connect to database (smart_db)
 * 3. Query enabled DDS configuration (enable = 1)
 * 4. Parse result row into DDSConfig structure
 * 5. Apply default values if fields are NULL or missing
 * 6. Load additional input configuration via reloadInputConfig()
 * 7. Clean up MySQL resources
 *
 * Database fields mapping:
 * - row[0]  : id
 * - row[1]  : enable flag
 * - row[2]  : domain_id
 * - row[3]  : topic name
 * - row[8]  : publisher participant name
 * - row[11] : publish rate (currently overridden to 2 Hz)
 * - row[12] : transport type (RTPS_UDP / RTPS_SECURE / etc.)
 *
 * Error handling:
 * - On any MySQL failure, returns config.enable = false
 * - Logs errors using ACE_ERROR / ACE_DEBUG
 *
 * @return DDSConfig Fully populated configuration structure
 *                  (or disabled config if DB access fails)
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
        //config.pub_publish_rate = atoi(row[11]);
        config.pub_publish_rate = 2; //atoi(row[11]);
        config.transport = row[12] ? row[12] : "RTPS_UDP";
        // Configure discovery based on transport type
        //if (config.transport == "RTPS_UDP_DISCOVERY") {
        //    config.discovery.use_rtps_discovery = true;
        //    config.discovery.disable_multicast = false;  // Can be configured
        //    config.discovery.resend_period = 2;          // Default 2 seconds
        //    ACE_DEBUG((LM_DEBUG, "RTPS_UDP with RTPS Discovery enabled\n"));
        //} else {
        //    config.discovery.use_rtps_discovery = true;  // DEFAULT_RTPS also uses RTPS discovery
        //    config.discovery.disable_multicast = false;
        //    config.discovery.resend_period = 2;
        //}
        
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

/**
 * @brief DDS Publisher main entry point (ACE_TMAIN)
 *
 * This application implements a DDS-based publisher with optional RTPS security,
 * dynamic configuration loading from a database, and high-frequency state publishing.
 *
 * Key responsibilities:
 * 1. Load runtime configuration from database (enable/disable, topic, rates, etc.)
 * 2. Initialize DDS DomainParticipant and configure QoS
 * 3. Optionally enable DDS Security (RTPS_SECURE mode with certificates)
 * 4. Create Topic, Publisher, and DataWriter for message publishing
 * 5. Wait for subscriber discovery before publishing
 * 6. Continuously:
 *    - Poll GPIO/input status every 5ms
 *    - Reload configuration every 10 seconds
 *    - Publish data:
 *        - Immediately on state change
 *        - Periodically based on configured rate
 *        - Heartbeat every 10 seconds
 *
 * Security:
 * - Supports RTPS_SECURE mode using identity and governance/permissions files
 * - Falls back to RTPS_UDP if security initialization fails
 *
 * Timing model:
 * - GPIO scan: 5ms
 * - Config reload: 10s
 * - Publish rate: configurable (Hz)
 * - Heartbeat: 10s
 *
 * @param argc Command-line argument count
 * @param argv Command-line arguments
 * @return int Exit status (0 = success, non-zero = error)
 */
int ACE_TMAIN(int argc, ACE_TCHAR* argv[])
{
    static uint32_t pre_port_status = 0;
    
    try {
        // ===== STEP 1: Load configuration from database =====
        DDSConfig config = loadConfigFromDB();
        
        if (!config.enable) {
            ACE_DEBUG((LM_DEBUG, "Publisher is disabled, exiting\n"));
            return 0;
        }
        
        if (config.transport == "RTPS_SECURE") {
            TheServiceParticipant->set_security(true);
        }
        
        // ===== STEP 2: Initialize DomainParticipantFactory =====
        DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);
        
        // Configure participant QoS
        DDS::DomainParticipantQos participant_qos;
        dpf->get_default_participant_qos(participant_qos);
        
        DDS::PropertySeq& properties = participant_qos.property.value;
        
        // ===== STEP 3: Check if security should be used =====
        // ===== DDS Security Configuration via Property Qos Policy ====
        if (config.transport == "RTPS_SECURE") {
            config.security.enable = true;
            //Enable OpenDDS security-features, which can be done two ways:
            //Via API: TheServiceParticipant->set_security(true); or
            //Via config file: setting DCPSSecurity to 1.
            
            if (TheServiceParticipant->get_security()) {
                append(properties, DDSSEC_PROP_IDENTITY_CA, auth_ca_file);
                append(properties, DDSSEC_PROP_IDENTITY_CERT, id_cert_file);
                append(properties, DDSSEC_PROP_IDENTITY_PRIVKEY, id_key_file);
                append(properties, DDSSEC_PROP_PERM_CA, perm_ca_file);
                //append(properties, DDSSEC_PROP_PERM_CA, auth_ca_file);
                append(properties, DDSSEC_PROP_PERM_GOV_DOC, governance_file);
                append(properties, DDSSEC_PROP_PERM_DOC, permissions_file);
                ACE_DEBUG((LM_DEBUG, "RTPS_SECURE transport configured with security (confirmed)\n"));
            } 
            else {
                ACE_DEBUG((LM_WARNING, "WARNING: Security requested but not available, falling back to RTPS_UDP\n"));
                config.transport = "RTPS_UDP";
                config.security.enable = false;
            }
        }
        
        properties.length(properties.length() + 1);
        properties[properties.length() - 1].name = CORBA::string_dup("dds.participant.name");
        properties[properties.length() - 1].value = CORBA::string_dup(config.pub_participant.c_str());
        properties[properties.length() - 1].propagate = true;
        
        ACE_DEBUG((LM_DEBUG, "AUTH CA: %s\n", auth_ca_file));
        ACE_DEBUG((LM_DEBUG, "GOV FILE: %s\n", governance_file));
        ACE_DEBUG((LM_DEBUG, "PERM FILE: %s\n", permissions_file));
        
        // Create DomainParticipant
        DDS::DomainParticipant_var participant = dpf->create_participant(
            config.domain_id, participant_qos, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!participant) {
            ACE_ERROR_RETURN((LM_ERROR, "create_participant on domain %d failed!\n", config.domain_id), 1);
        }
        
        // Report security status
        //if (config.security.enable && config.transport == "RTPS_SECURE") {
        //    ACE_DEBUG((LM_DEBUG, "✓ RTPS_SECURE mode ACTIVE - All communications are encrypted and authenticated\n"));
        //} else {
        //    ACE_DEBUG((LM_DEBUG, "✓ RTPS_UDP mode ACTIVE - Unsecured communication\n"));
        //}
        
        // Register TypeSupport
        Messenger::MessageTypeSupport_var ts = new Messenger::MessageTypeSupportImpl;
        
        if (ts->register_type(participant, "") != DDS::RETCODE_OK) {
            ACE_ERROR_RETURN((LM_ERROR, "register_type failed!\n"), 1);
        }
        
        // Create Topic
        CORBA::String_var type_name = ts->get_type_name();
        DDS::Topic_var topic = participant->create_topic(
            config.topic.c_str(), type_name, TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!topic) {
            ACE_ERROR_RETURN((LM_ERROR, "create_topic failed!\n"), 1);
        }
        
        // Create Publisher
        DDS::Publisher_var publisher = participant->create_publisher(
            PUBLISHER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!publisher) {
            ACE_ERROR_RETURN((LM_ERROR, "create_publisher failed!\n"), 1);
        }
        
        // Create DataWriter
        DDS::DataWriter_var writer = publisher->create_datawriter(
            topic, DATAWRITER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!writer) {
            ACE_ERROR_RETURN((LM_ERROR, "create_datawriter failed!\n"), 1);
        }
        
        Messenger::MessageDataWriter_var message_writer = Messenger::MessageDataWriter::_narrow(writer);
        
        if (!message_writer) {
            ACE_ERROR_RETURN((LM_ERROR, "_narrow failed!\n"), 1);
        }
        
        // Wait for subscriber
        DDS::StatusCondition_var condition = writer->get_statuscondition();
        condition->set_enabled_statuses(DDS::PUBLICATION_MATCHED_STATUS);
        
        DDS::WaitSet_var ws = new DDS::WaitSet;
        ws->attach_condition(condition);
        
        ACE_DEBUG((LM_DEBUG, "Waiting for subscriber to become available...\n"));
        
        int max_wait_seconds = 30;
        ACE_Time_Value timeout(ACE_OS::gettimeofday() + ACE_Time_Value(max_wait_seconds, 0));
        
        int reload_counter = 0;
        const int RELOAD_INTERVAL_SECONDS = 10;
        const int LOOP_ITERATIONS_PER_SECOND = 10; // Since we sleep 100ms
        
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
        
        // Publishing loop variables
        Messenger::Message message;
        message.from = CORBA::string_dup(config.pub_participant.c_str());
        message.subject = CORBA::string_dup(config.topic.c_str());
        message.count = 0;
        
        // Calculate timing values
        const int INPUT_STATE_CHECK_INTERVAL_US = 5000; // 5ms = 5000 microseconds
        const int CONFIG_RELOAD_INTERVAL_SEC = 10; // 10 seconds
        const int PUBLISH_RATE_HZ = config.pub_publish_rate;
        const int PUBLISH_INTERVAL_US = 1000000 / PUBLISH_RATE_HZ;
        
        ACE_DEBUG((LM_DEBUG, "Publisher started: Check GPIO every 5ms, Reload config every %ds, Publish at %dHz\n",
                   CONFIG_RELOAD_INTERVAL_SEC, PUBLISH_RATE_HZ));
        
        // Timing variables
        struct timeval last_state_check = {0, 0};
        struct timeval last_publish = {0, 0};
        struct timeval last_config_reload = {0, 0};
        struct timeval last_heartbeat = {0, 0};
        struct timeval now;
        
        uint32_t current_status = 0;
        uint32_t last_published_status = 0;
        int message_count = 0;
        bool just_published = false;  // Flag to prevent multiple publishes in same state change
        
        gettimeofday(&last_state_check, NULL);
        gettimeofday(&last_publish, NULL);
        gettimeofday(&last_config_reload, NULL);
        gettimeofday(&last_heartbeat, NULL);
        
        while (true) {
            gettimeofday(&now, NULL);
            
            // Calculate elapsed times in microseconds
            long state_check_elapsed = (now.tv_sec - last_state_check.tv_sec) * 1000000 + 
                                        (now.tv_usec - last_state_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000 + 
                                   (now.tv_usec - last_publish.tv_usec);
            long config_reload_elapsed = (now.tv_sec - last_config_reload.tv_sec) * 1000000 + 
                                          (now.tv_usec - last_config_reload.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000 + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            // TASK 1: Check GPIO states every 5ms
            if (state_check_elapsed >= INPUT_STATE_CHECK_INTERVAL_US) {
                current_status = get_input_status(config);
                last_state_check = now;
                just_published = false;  // Reset flag after state check
                
                if (current_status != last_published_status) {
                    ACE_DEBUG((LM_DEBUG, "GPIO changed: 0x%X -> 0x%X\n", last_published_status, current_status));
                }
            }
            
            // TASK 2: Reload config every 10 seconds
            if (config_reload_elapsed >= (CONFIG_RELOAD_INTERVAL_SEC * 1000000)) {
                MYSQL *conn = mysql_init(nullptr);
                if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
                    reloadInputConfig(config, conn);
                    mysql_close(conn);
                    ACE_DEBUG((LM_DEBUG, "Config reloaded (every %ds)\n", CONFIG_RELOAD_INTERVAL_SEC));
                }
                last_config_reload = now;
            }
            
            // TASK 3: Send messages at configured rate OR on state change
            bool should_publish = false;
            bool state_changed = (current_status != last_published_status);
            
            // Publish immediately on state change (highest priority)
            if (state_changed && !just_published) {
                should_publish = true;
                last_publish = now;      // Reset rate timer
                last_heartbeat = now;    // Reset heartbeat timer
                just_published = true;   // Mark that we published for this state change
                ACE_DEBUG((LM_DEBUG, "State change detected - sending immediate message\n"));
            }
            // Otherwise, publish at configured rate
            else if (publish_elapsed >= PUBLISH_INTERVAL_US) {
                should_publish = true;
                last_publish = now;
                ACE_DEBUG((LM_DEBUG, "Rate publish (every %d us)\n", PUBLISH_INTERVAL_US));
            }
            // Or heartbeat every 10 seconds
            else if (heartbeat_elapsed >= 10000000) {
                should_publish = true;
                last_heartbeat = now;
                ACE_DEBUG((LM_DEBUG, "Heartbeat publish (10 seconds)\n"));
            }
            
            if (should_publish) {
                message.subject_id = current_status;
                std::string state_str = bits_to_string(current_status);
                std::string mask_str = bits_to_string(config.mapping_mask);
                std::string combined = state_str + "|" + mask_str;
                message.text = CORBA::string_dup(combined.c_str());
                
                DDS::ReturnCode_t error = message_writer->write(message, DDS::HANDLE_NIL);
                
                if (error == DDS::RETCODE_OK) {
                    const char* reason = state_changed ? "state change" : 
                                        (publish_elapsed >= PUBLISH_INTERVAL_US ? "rate" : "heartbeat");
                    ACE_DEBUG((LM_DEBUG, "Published #%d: status=0x%X (%s), reason=%s\n", 
                               message_count, current_status, 
                               bits_to_string(current_status).c_str(), reason));
                    last_published_status = current_status;
                    message_count++;
                } else {
                    ACE_ERROR((LM_ERROR, "Write failed with error: %d\n", error));
                }
            }
            
            // Sleep for 1ms to prevent CPU spinning
            usleep(1000);
        }
    } catch (const CORBA::Exception& e) {
        e._tao_print_exception("Exception caught in main():");
        return 1;
    }

    return 0;
}