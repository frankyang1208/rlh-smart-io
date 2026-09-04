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
#include <cmath>
#include <iomanip>
#include <algorithm>

// ============================================================================
// Constants
// ============================================================================

/**
 * @def MAX_ANALOG_CHANNELS
 * @brief Number of analog input channels (AI1..AI4)
 */
#define MAX_ANALOG_CHANNELS 4

// Comment out ACE_DEBUG to disable debug output
#ifdef ACE_DEBUG
#undef ACE_DEBUG
#endif
#define ACE_DEBUG(x) ((void)0)

// ============================================================================
// DDS Security Configuration
// ============================================================================

const char auth_ca_file[] = "file:///etc/ssl/dds/certs/identity_ca_cert.pem";
const char perm_ca_file[] = "file:///etc/ssl/dds/certs/permissions_ca_cert.pem";
const char id_cert_file[] = "file:///etc/ssl/dds/certs/publisher_part_cert.pem";
const char id_key_file[] = "file:///etc/ssl/dds/certs/publisher_part_private_key.pem";
const char governance_file[] = "file:///etc/ssl/dds/certs/governance_signed.p7s";
const char permissions_file[] = "file:///etc/ssl/dds/certs/permissions_publisher_signed.p7s";

const char DDSSEC_PROP_IDENTITY_CA[] = "dds.sec.auth.identity_ca";
const char DDSSEC_PROP_IDENTITY_CERT[] = "dds.sec.auth.identity_certificate";
const char DDSSEC_PROP_IDENTITY_PRIVKEY[] = "dds.sec.auth.private_key";
const char DDSSEC_PROP_PERM_CA[] = "dds.sec.access.permissions_ca";
const char DDSSEC_PROP_PERM_GOV_DOC[] = "dds.sec.access.governance";
const char DDSSEC_PROP_PERM_DOC[] = "dds.sec.access.permissions";

using OpenDDS::DCPS::String;

// ============================================================================
// DDS Bitmask Configuration
// ============================================================================

const int DDS_BITMASK_START_BIT = 0;
const int DDS_BITMASK_END_BIT = 7;

// ============================================================================
// Data Structures
// ============================================================================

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

/**
 * @struct DDSConfig
 * @brief DDS runtime configuration (adapted for analog inputs)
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
    int pub_publish_rate;          // Hz
    std::string transport;
    // Analog specific fields
    std::vector<int> pair;         // pair flag per channel (1=include)
    std::vector<double> values;    // current analog values
    uint32_t mapping_mask;         // bitmask of active channels (pair=1)
    SecurityConfig security;
};

// ============================================================================
// Bit Manipulation Functions (unchanged)
// ============================================================================

void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 32) return;
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 32) return;
    *a &= ~(1UL << i);
}

bool is_bit_set(uint32_t number, int bit_position)
{
    return (number & (1UL << bit_position)) != 0;
}

// ============================================================================
// Utility Functions
// ============================================================================

/**
 * @brief Format a double value as "00.000" (zero-padded integer part)
 */
std::string format_ain_value(double value)
{
    int int_part = static_cast<int>(value);
    double frac_part = value - int_part;
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%02d.%03d", int_part, static_cast<int>(frac_part * 1000 + 0.5));
    return std::string(buffer);
}

/**
 * @brief Convert a value to a binary string representation (for logging)
 */
std::string bits_to_string(uint32_t value, int bits = 8)
{
    std::string s;
    s.reserve(bits);
    for (int i = bits - 1; i >= 0; --i) {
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
// Database Connection Status Functions (unchanged)
// ============================================================================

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
    
    uint32_t dds_bitmask = has_subscribers ? 0xff : 0x00;
    
    std::string query = "UPDATE connection_status SET dds_bitmask = " + std::to_string(dds_bitmask) + " WHERE id = 1";
    mysql_query(conn, query.c_str());
    
    mysql_close(conn);
    return true;
}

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
    
    if (mysql_query(conn, "SELECT id FROM connection_status WHERE id = 1")) {
        ACE_ERROR((LM_ERROR, "Failed to query connection_status: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return;
    }
    
    MYSQL_RES *result = mysql_store_result(conn);
    if (!result || mysql_num_rows(result) == 0) {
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
// Subscriber Tracking Listener (unchanged)
// ============================================================================

class SubscriberTrackingListener : public DDS::DataWriterListener {
private:
    std::atomic<bool> has_subscribers;
    std::atomic<int> subscriber_count;
    std::atomic<int64_t> last_update_time;
    
    int64_t get_current_time_ms() {
        struct timeval tv;
        gettimeofday(&tv, nullptr);
        return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
    }
    
    void updateDatabase() {
        bool current_has = has_subscribers.load();
        int current_count = subscriber_count.load();
        if (updateDDSBitmask(current_has, current_count)) {
            last_update_time = get_current_time_ms();
        }
    }
    
public:
    SubscriberTrackingListener() : has_subscribers(false), subscriber_count(0), last_update_time(0) {
        initConnectionStatusTable();
        updateDDSBitmask(false, 0);
        ACE_DEBUG((LM_DEBUG, "Subscriber Tracking Listener created and database initialized\n"));
    }
    
    virtual ~SubscriberTrackingListener() {}
    
    virtual void on_publication_matched(
        DDS::DataWriter* writer,
        const DDS::PublicationMatchedStatus& status) override {
        
        int old_count = subscriber_count.load();
        int new_count = status.current_count;
        
        subscriber_count = new_count;
        has_subscribers = (new_count > 0);
        
        if (new_count > old_count) {
            ACE_DEBUG((LM_NOTICE, "✓ DDS Subscriber connected! Total: %d\n", new_count));
            updateDatabase();
        } 
        else if (new_count < old_count) {
            ACE_DEBUG((LM_NOTICE, "✗ DDS Subscriber disconnected! Remaining: %d\n", new_count));
            updateDatabase();
        }
        
        ACE_DEBUG((LM_DEBUG, "Publication Match Status:\n"));
        ACE_DEBUG((LM_DEBUG, "  - Current subscribers: %d\n", status.current_count));
        ACE_DEBUG((LM_DEBUG, "  - Total cumulative: %d\n", status.total_count));
        ACE_DEBUG((LM_DEBUG, "  - DDS bitmask will be %s\n", 
                   has_subscribers ? "set" : "cleared"));
    }
    
    virtual void on_offered_deadline_missed(
        DDS::DataWriter* writer,
        const DDS::OfferedDeadlineMissedStatus& status) override {
        ACE_DEBUG((LM_WARNING, "Offered deadline missed! Total count: %d, Missed count: %d\n",
                   status.total_count, status.total_count_change));
    }
    
    virtual void on_offered_incompatible_qos(
        DDS::DataWriter* writer,
        const DDS::OfferedIncompatibleQosStatus& status) override {
        ACE_DEBUG((LM_WARNING, "Offered incompatible QoS! Last policy: %d, Count: %d\n",
                   status.last_policy_id, status.total_count));
    }
    
    virtual void on_liveliness_lost(
        DDS::DataWriter* writer,
        const DDS::LivelinessLostStatus& status) override {
        ACE_DEBUG((LM_WARNING, "Liveliness lost! Total count: %d\n", status.total_count));
    }
    
    bool has_subscriber() const { return has_subscribers.load(); }
    int get_subscriber_count() const { return subscriber_count.load(); }
};

// ============================================================================
// Analog Configuration Functions
// ============================================================================

/**
 * @brief Fetch analog input configuration from database
 * 
 * Reads the `analog_input` table (ordered by id) and fills the pair and values
 * vectors. Also computes the mapping_mask (bits set for channels with pair=1).
 * 
 * @param config Reference to DDSConfig to update
 * @param conn Active MySQL connection
 */
void reloadAnalogConfig(DDSConfig &config, MYSQL *conn)
{
    // Initialize vectors
    config.pair.assign(MAX_ANALOG_CHANNELS, 0);
    config.values.assign(MAX_ANALOG_CHANNELS, 0.0);
    config.mapping_mask = 0;
    
    if (mysql_query(conn, "SELECT pair, decimal_value FROM analog_input ORDER BY id;") == 0) {
        MYSQL_RES *result = mysql_store_result(conn);
        if (result) {
            int i = 0;
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result)) && i < MAX_ANALOG_CHANNELS) {
                config.pair[i] = (row[0] != NULL) ? atoi(row[0]) : 0;
                config.values[i] = (row[1] != NULL) ? atof(row[1]) : 0.0;
                if (config.pair[i] == 1) {
                    set_bit(&config.mapping_mask, i);
                }
                i++;
            }
            mysql_free_result(result);
            
            ACE_DEBUG((LM_DEBUG, "Analog configuration reloaded: mask=0x%X\n", config.mapping_mask));
            for (int j = 0; j < MAX_ANALOG_CHANNELS; j++) {
                ACE_DEBUG((LM_DEBUG, "  AI%d: pair=%d, value=%.3f\n", 
                          j+1, config.pair[j], config.values[j]));
            }
        }
    }
}

/**
 * @brief Load DDS configuration from database (adapted for analog)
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
        config.pub_publish_rate = 2;  // Fixed rate for stability
        config.transport = row[12] ? row[12] : "RTPS_UDP";
    }
    else {
        ACE_DEBUG((LM_DEBUG, "No enabled configuration found\n"));
        config.enable = false;
    }

    mysql_free_result(result);
    reloadAnalogConfig(config, conn);
    mysql_close(conn);
    
    return config;
}

// ============================================================================
// Main Function
// ============================================================================

int ACE_TMAIN(int argc, ACE_TCHAR* argv[])
{
    try {
        // Load configuration from database
        DDSConfig config = loadConfigFromDB();
        
        if (!config.enable) {
            ACE_DEBUG((LM_DEBUG, "Publisher is disabled, exiting\n"));
            return 0;
        }
        
        if (config.transport == "RTPS_SECURE") {
            TheServiceParticipant->set_security(true);
        }
        
        // Initialize DomainParticipantFactory
        DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);
        
        DDS::DomainParticipantQos participant_qos;
        dpf->get_default_participant_qos(participant_qos);
        
        DDS::PropertySeq& properties = participant_qos.property.value;
        
        // Configure security if enabled
        if (config.transport == "RTPS_SECURE") {
            config.security.enable = true;
            if (TheServiceParticipant->get_security()) {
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
        
        // Set participant name
        properties.length(properties.length() + 1);
        properties[properties.length() - 1].name = CORBA::string_dup("dds.participant.name");
        properties[properties.length() - 1].value = CORBA::string_dup(config.pub_participant.c_str());
        properties[properties.length() - 1].propagate = true;
        
        // Create DomainParticipant
        DDS::DomainParticipant_var participant = dpf->create_participant(
            config.domain_id, participant_qos, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!participant) {
            ACE_ERROR_RETURN((LM_ERROR, "create_participant on domain %d failed!\n", config.domain_id), 1);
        }
        
        // Register Message type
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
        
        // Create DataWriter with subscriber listener
        SubscriberTrackingListener* tracking_listener = new SubscriberTrackingListener();
        DDS::DataWriterListener_var listener_var = tracking_listener;
        
        DDS::DataWriter_var writer = publisher->create_datawriter(
            topic, DATAWRITER_QOS_DEFAULT, listener_var, DDS::PUBLICATION_MATCHED_STATUS);
        if (!writer) {
            ACE_ERROR_RETURN((LM_ERROR, "create_datawriter failed!\n"), 1);
        }
        
        Messenger::MessageDataWriter_var message_writer = Messenger::MessageDataWriter::_narrow(writer);
        if (!message_writer) {
            ACE_ERROR_RETURN((LM_ERROR, "_narrow failed!\n"), 1);
        }
        
        // Wait for subscribers (optional)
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
                break;
            }
            ACE_OS::sleep(ACE_Time_Value(0, 500000));
        }
        ws->detach_condition(condition);
        
        // Initialize timing
        const int ANALOG_CHECK_INTERVAL_US = 500000;   // 500 ms
        const int CONFIG_RELOAD_INTERVAL_SEC = 10;
        const int PUBLISH_RATE_HZ = config.pub_publish_rate;
        const int PUBLISH_INTERVAL_US = 1000000 / PUBLISH_RATE_HZ;
        const int HEARTBEAT_INTERVAL_US = 10000000;    // 10 seconds
        const double STABILITY_THRESHOLD = 0.1;         // Same as change threshold
        const int STABILITY_SAMPLES_REQUIRED = 3;       // Number of consecutive stable samples need
        
        ACE_DEBUG((LM_DEBUG, "Publisher started: Check analog every %dms, Reload config every %ds, Publish at %dHz\n",
                   ANALOG_CHECK_INTERVAL_US/1000, CONFIG_RELOAD_INTERVAL_SEC, PUBLISH_RATE_HZ));
        
        struct timeval last_check = {0, 0};
        struct timeval last_publish = {0, 0};
        struct timeval last_config_reload = {0, 0};
        struct timeval last_heartbeat = {0, 0};
        struct timeval now;
        
        uint32_t last_published_mask = config.mapping_mask;
        std::vector<double> last_published_values = config.values; // copy
        int message_count = 0;
        bool just_published = false;
        
        gettimeofday(&last_check, NULL);
        gettimeofday(&last_publish, NULL);
        gettimeofday(&last_config_reload, NULL);
        gettimeofday(&last_heartbeat, NULL);
        
        Messenger::Message message;
        
        while (true) {
            gettimeofday(&now, NULL);
            
            long check_elapsed = (now.tv_sec - last_check.tv_sec) * 1000000L + 
                                 (now.tv_usec - last_check.tv_usec);
            long publish_elapsed = (now.tv_sec - last_publish.tv_sec) * 1000000L + 
                                   (now.tv_usec - last_publish.tv_usec);
            long config_reload_elapsed = (now.tv_sec - last_config_reload.tv_sec) * 1000000L + 
                                          (now.tv_usec - last_config_reload.tv_usec);
            long heartbeat_elapsed = (now.tv_sec - last_heartbeat.tv_sec) * 1000000L + 
                                     (now.tv_usec - last_heartbeat.tv_usec);
            
            // Read analog values every 500ms
            if (check_elapsed >= ANALOG_CHECK_INTERVAL_US) {
                MYSQL *conn = mysql_init(nullptr);
                if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", 
                                               "smart_db", 3306, nullptr, 0)) {
                    // Refresh values only (pair and mask are reloaded separately)
                    if (mysql_query(conn, "SELECT pair, decimal_value FROM analog_input ORDER BY id;") == 0) {
                        MYSQL_RES *res = mysql_store_result(conn);
                        if (res) {
                            int i = 0;
                            MYSQL_ROW row;
                            while ((row = mysql_fetch_row(res)) && i < MAX_ANALOG_CHANNELS) {
                                config.pair[i] = (row[0] != NULL) ? atoi(row[0]) : 0;
                                config.values[i] = (row[1] != NULL) ? atof(row[1]) : 0.0;
                                if (config.pair[i] == 1)
                                    set_bit(&config.mapping_mask, i);
                                else
                                    clear_bit(&config.mapping_mask, i);
                                i++;
                            }
                            mysql_free_result(res);
                        }
                    }
                    mysql_close(conn);
                }
                last_check = now;
                just_published = false;
            }
            
            // Reload full configuration every 10 seconds
            if (config_reload_elapsed >= (CONFIG_RELOAD_INTERVAL_SEC * 1000000L)) {
                MYSQL *conn = mysql_init(nullptr);
                if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", 
                                               "smart_db", 3306, nullptr, 0)) {
                    reloadAnalogConfig(config, conn);
                    mysql_close(conn);
                    ACE_DEBUG((LM_DEBUG, "Configuration reloaded\n"));
                }
                last_config_reload = now;
            }
            
            // Check if state changed (values or mask)
            bool state_changed = false;
            if (config.mapping_mask != last_published_mask) {
                state_changed = true;
            } else {
                for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
                    // if (config.values[i] != last_published_values[i]) {
                    //     state_changed = true;
                    //     break;
                    // }
                    // Only consider change significant if difference > 0.1
                    if (fabs(config.values[i] - last_published_values[i]) > 0.1) {
                        state_changed = true;
                        break;
                    }
                }
            }
            
            bool should_publish = false;
            const char* publish_reason = "";
            
            if (state_changed && !just_published) {
                should_publish = true;
                publish_reason = "state change";
                last_publish = now;
                last_heartbeat = now;
                just_published = true;
            } else if (publish_elapsed >= PUBLISH_INTERVAL_US) {
                should_publish = true;
                publish_reason = "rate";
                last_publish = now;
            } else if (heartbeat_elapsed >= HEARTBEAT_INTERVAL_US) {
                should_publish = true;
                publish_reason = "heartbeat";
                last_heartbeat = now;
            }
            
            bool significant_change = false;

            // Build JSON and check for significant changes
            for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
                if (config.pair[i] == 1) {
                    if (fabs(config.values[i] - last_published_values[i]) > 0.1) {
                        significant_change = true;
                    }
                }
            }
            
            if (should_publish && tracking_listener->has_subscriber()) {
                // Build JSON message with source and AI fields
                std::string json_message = "{\"source\":\"" + std::string(config.pub_participant) + "\"";
                for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
                    if (config.pair[i] == 1) {
                        //std::string formatted = format_ain_value(config.values[i]);
                        // Use current value if change > 0.1, otherwise use last published value
                        std::string formatted;
                        if (fabs(config.values[i] - last_published_values[i]) > 0.1) {
                            formatted = format_ain_value(config.values[i]);
                        } else {
                            formatted = format_ain_value(last_published_values[i]);
                        }
                        json_message += ",\"AI" + std::to_string(i+1) + "\":\"" + formatted + "\"";
                    }
                }
                json_message += "}";
                
                message.text = CORBA::string_dup(json_message.c_str());
                DDS::ReturnCode_t error = message_writer->write(message, DDS::HANDLE_NIL);
                
                if (error == DDS::RETCODE_OK) {
                    ACE_DEBUG((LM_DEBUG, "Published #%d: reason=%s, subscribers=%d, message=%s\n", 
                               ++message_count, publish_reason,
                               tracking_listener->get_subscriber_count(), json_message.c_str()));
                    // ONLY update if there was a significant change
                    if (significant_change) {
                        last_published_mask = config.mapping_mask;
                        last_published_values = config.values;
                    }
                } else {
                    ACE_ERROR((LM_ERROR, "Write failed with error: %d\n", error));
                }
            } else if (should_publish && !tracking_listener->has_subscriber()) {
                ACE_DEBUG((LM_DEBUG, "Skipped publish (no subscribers)\n"));
                last_published_mask = config.mapping_mask;
                last_published_values = config.values;
            }
            
            usleep(1000); // 1ms throttle
        }
        
    } catch (const CORBA::Exception& e) {
        e._tao_print_exception("Exception caught in main():");
        return 1;
    }

    return 0;
}