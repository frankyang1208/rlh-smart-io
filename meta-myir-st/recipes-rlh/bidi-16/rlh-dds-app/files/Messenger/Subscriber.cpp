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

#if OPENDDS_DO_MANUAL_STATIC_INCLUDES
#  include <dds/DCPS/RTPS/RtpsDiscovery.h>
#  include <dds/DCPS/transport/rtps_udp/RtpsUdp.h>
#endif

#if OPENDDS_CONFIG_SECURITY
#  include <dds/DCPS/security/framework/Properties.h>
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

/*** ==================== Function Call Hierarchy ======== 
ACE_TMAIN()
├── loadConfigFromDB()
│   ├── mysql_init()
│   ├── mysql_real_connect()
│   ├── mysql_query()
│   ├── mysql_store_result()
│   ├── mysql_fetch_row()
│   ├── mysql_free_result()
│   └── reloadRelayConfig()
│       ├── mysql_query()
│       ├── mysql_store_result()
│       ├── mysql_fetch_row()
│       ├── set_bit()
│       └── mysql_free_result()
├── TheParticipantFactoryWithArgs()
├── TheServiceParticipant->set_security()
├── append() (multiple times for security config)
├── create_participant()
├── register_type()
├── create_topic()
├── create_subscriber()
├── create_datareader()
├── _narrow()
└── Main Event Loop (while true)
    ├── get_subscription_matched_status()
    ├── printDiscoveryStatus()
    ├── checkStalePublishers()
    │   ├── markPublisherOffline()
    │   │   ├── mysql_init()
    │   │   ├── mysql_real_connect()
    │   │   ├── mysql_real_escape_string()
    │   │   ├── mysql_query()
    │   │   └── mysql_close()
    │   ├── mysql_init()
    │   ├── mysql_real_connect()
    │   ├── mysql_query()
    │   ├── mysql_store_result()
    │   ├── mysql_fetch_row()
    │   ├── set_bit() (for bits_to_set)
    │   ├── set_bit() (for bits_to_clear)
    │   ├── mysql_query() (UPDATE)
    │   └── mysql_close()
    ├── reloadRelayConfig() (periodic)
    └── ACE_OS::sleep()

DataReaderListenerImpl::on_data_available() [called by DDS infrastructure]
└── parseIncomingMessage()
    ├── parseTextToMaskValue()
    │   └── binaryStringToUint32() (called twice)
    ├── updatePublisherStatusInDB()
    │   ├── mysql_init()
    │   ├── mysql_real_connect()
    │   ├── std::localtime() (time handling)
    │   ├── bits_to_string() (called twice)
    │   ├── mysql_real_escape_string() (multiple times)
    │   ├── mysql_query() (UPSERT)
    │   └── mysql_close()
    ├── set_bit() (for relay state)
    ├── clear_bit() (for relay state)
    ├── gpio_set_level() (for relay)
    │   └── open() / write() / close()
    ├── gpio_set_level() (for LED)
    │   └── open() / write() / close()
    └── Database update on state change
        ├── mysql_init()
        ├── mysql_real_connect()
        ├── is_bit_set() (for each changed bit)
        ├── mysql_query() (UPDATE output)
        ├── mysql_query() (INSERT event_log)
        ├── mysql_query() (DELETE old events)
        ├── mysql_query() (UPDATE updated)
        └── mysql_close()

Supporting Functions (not in main call chain):
├── bits_to_string()
├── binaryStringToUint32()
├── is_bit_set()
├── initConnectionCache() [defined but never called]
└── setDomainParticipantQoS() [prototype only]
└── setSubscriberQoS() [prototype only]
└── setDataReaderQoS() [prototype only]

Note: 
- initConnectionCache() is defined but never called (dead code)
- Multiple QoS configuration functions are declared but never implemented
- Database connections are opened/closed frequently (performance consideration)
- GPIO operations use sysfs interface (deprecated, should use libgpiod)
 ====================================================== */  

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

// Comment out ACE_DEBUG - uncomment the following line to disable
#ifdef ACE_DEBUG
#undef ACE_DEBUG
#endif
#define ACE_DEBUG(x) ((void)0)

const char auth_ca_file[] = "file:///etc/ssl/dds/certs/identity_ca_cert.pem";
const char perm_ca_file[] = "file:///etc/ssl/dds/certs/permissions_ca_cert.pem";
const char id_cert_file[] = "file:///etc/ssl/dds/certs/subscriber_part_cert.pem";
const char id_key_file[] = "file:///etc/ssl/dds/certs/subscriber_part_private_key.pem";
const char governance_file[] = "file:///etc/ssl/dds/certs/governance_signed.p7s";
const char permissions_file[] = "file:///etc/ssl/dds/certs/permissions_subscriber_signed.p7s";

// DDS Security property names
const char DDSSEC_PROP_IDENTITY_CA[] = "dds.sec.auth.identity_ca";
const char DDSSEC_PROP_IDENTITY_CERT[] = "dds.sec.auth.identity_certificate";
const char DDSSEC_PROP_IDENTITY_PRIVKEY[] = "dds.sec.auth.private_key";
const char DDSSEC_PROP_PERM_CA[] = "dds.sec.access.permissions_ca";
const char DDSSEC_PROP_PERM_GOV_DOC[] = "dds.sec.access.governance";
const char DDSSEC_PROP_PERM_DOC[] = "dds.sec.access.permissions";

using OpenDDS::DCPS::String;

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
void checkStalePublishers(const DDSConfig& config);

// QoS configuration functions (if used)
void setDomainParticipantQoS(DDS::DomainParticipantQos &qos, const DDSConfig &config);
void setSubscriberQoS(DDS::SubscriberQos &qos, const DDSConfig &config);
void setDataReaderQoS(DDS::DataReaderQos &qos, const DDSConfig &config);  


void initConnectionCache(void);                            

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

/**
 * @brief Convert a binary string into a 32-bit unsigned integer.
 *
 * This function parses a string containing a binary number (e.g., "10101")
 * and converts it into its corresponding `uint32_t` value.
 *
 * The conversion is performed left-to-right, where each character shifts
 * the accumulated value by 1 bit and sets the least significant bit if
 * the current character is '1'.
 *
 * Example:
 * - "101" → 5
 * - "0001" → 1
 * - "1111" → 15
 *
 * @param bin Input binary string consisting of characters '0' and '1'
 *
 * @return uint32_t Numeric representation of the binary string
 *
 * @note
 * - No validation is performed on input characters
 * - Non-'1' characters are treated as '0'
 * - Leading bits beyond 32 are silently truncated due to uint32_t overflow
 *
 * @warning
 * - Invalid input (e.g., "10a01") will produce incorrect results without error
 * - No length check is performed; strings longer than 32 bits will overflow
 *
 * @see parseTextToMaskValue()
 */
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

/**
 * @brief Parse a DDS text payload into value and mask bitmasks.
 *
 * This function extracts and converts a structured text message into two
 * 32-bit unsigned integers: `value` and `mask`. The expected input format is:
 *
 *     "<binary_state>|<binary_mask>"
 *
 * Where:
 * - `binary_state` represents the input state bits
 * - `binary_mask` defines which bits are valid and should be processed
 *
 * The function performs the following steps:
 *
 * 1. Locates the separator character ('|') in the input string.
 * 2. Splits the string into:
 *    - state_str (left side)
 *    - mask_str (right side)
 * 3. Converts both binary strings into 32-bit unsigned integers.
 * 4. Returns the parsed values via reference parameters.
 *
 * @param text  Input message in format "state|mask" (binary string format)
 * @param value Output parameter holding parsed state bitmask
 * @param mask  Output parameter holding parsed validity bitmask
 *
 * @return true if parsing succeeds, false if format is invalid
 *
 * @note
 * - Both fields must be valid binary strings (e.g., "101010", "11110000")
 * - No whitespace trimming is performed
 * - Conversion relies on `binaryStringToUint32()`
 *
 * @warning
 * - Invalid or non-binary characters in input may produce incorrect results
 * - No range validation beyond 32 bits is performed
 *
 * @see binaryStringToUint32()
 */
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

// Function to initialize cache from DB
#if 0
void initConnectionCache(void) {
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql); // close mysql connection
        return;
    }
    const char* select_query = "SELECT connection FROM pair_io LIMIT 1";
    if (mysql_query(conn, select_query) == 0) {
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row && row[0]) {
                cached_connection_value = atoi(row[0]);
                connection_cache_initialized = true;
            }
            mysql_free_result(result);
        }
    }
    mysql_close(&mysql);
}
#endif

/**
 * @brief Parse incoming DDS message, update relay states, and synchronize system status.
 *
 * This function processes an incoming DDS message from a publisher, updates the
 * publisher activity tracking, and applies input-to-output mapping logic to control
 * relay states. Each message contains a value and mask, where:
 *
 * - value: represents the current state of input bits
 * - mask: indicates which input bits are valid and should be processed
 *
 * The function performs the following steps:
 *
 * 1. Updates the last-seen timestamp for the publisher and adds it to the discovered
 *    publisher set if it is newly detected.
 *
 * 2. Parses the incoming text payload into a bitmask (`value`) and a validity mask (`mask`).
 *    Invalid messages are ignored.
 *
 * 3. Updates the publisher’s status in the database for monitoring and diagnostics.
 *
 * 4. Iterates through all configured output channels and applies mapping rules:
 *    - Only channels configured for DDS mapping are processed
 *    - If a specific publisher is configured, only messages from that publisher are used
 *    - If a wildcard mapping is used, any publisher can drive the channel
 *    - Input bits are mapped to output channels using `selected_input[]`
 *    - Only bits enabled in the mask are considered
 *
 * 5. Updates relay outputs:
 *    - Sets or clears the corresponding output bit in the relay status bitmask
 *    - Drives physical GPIO and LED states accordingly
 *
 * 6. Detects changes in relay state and updates the database:
 *    - Writes new relay status to the `output` table
 *    - Logs events to the `event_log` table
 *    - Maintains a rolling log size (last 150 entries)
 *    - Signals system update via the `updated` table
 *
 * The function ensures that only actual changes trigger database writes, reducing
 * unnecessary operations.
 *
 * @param from   Identifier of the publisher sending the message
 * @param text   Raw DDS message payload (encoded value + mask)
 * @param config DDS configuration containing mapping rules and channel settings
 *
 * @note
 * - Uses a 32-bit relay status bitmask (`uint32_t`) where each bit represents one output channel
 * - Bit position corresponds directly to output index (bit 0 → channel 0)
 * - Mask bits determine which input bits are valid for processing
 * - Retain flag is logged but not enforced in this function
 *
 * @warning
 * - Not thread-safe due to shared global structures (publisher_last_seen, discovered_publishers, pre_relay_status)
 * - Database operations are performed synchronously and may impact performance under high message rates
 * - Multiple snprintf() calls overwrite the same buffer before execution (potential logic issue)
 * - Uses plain text database credentials (security risk)
 *
 * @see parseTextToMaskValue()
 * @see updatePublisherStatusInDB()
 */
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
    bool is_new_publisher = false;
    if (discovered_publishers.find(from) == discovered_publishers.end()) {
        discovered_publishers.insert(from);
        is_new_publisher = true;
        ACE_DEBUG((LM_DEBUG, "🔍 NEW PUBLISHER DISCOVERED: %s (Total: %zu)\n", 
                   from.c_str(), discovered_publishers.size()));
        
        // When a new publisher appears, check if we need to initialize any relays
        // This ensures any relays that were previously cleared can be re-activated
        // by the new publisher if needed
        ACE_DEBUG((LM_DEBUG, "New publisher %s discovered - ready to accept mappings\n", from.c_str()));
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
    current_relay_status = pre_relay_status; // Start with current state
    
    for (int i = 0; i < MAX_OUTPUT_PORT; i++)
    {
        // (2) Check control + protocol
        ACE_DEBUG((LM_DEBUG,
               "[CONFIG] config.control[%d] = %d, config.mapping_protocol[%d] = %d, config.retain[%d] = %d\n", 
               i, config.control[i], i, config.mapping_protocol[i], i, config.retain[i]));
               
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
        
        // Update the relay state based on the mapping
        if (bit_val) {
            set_bit(&current_relay_status, i);
            gpio_set_level(gpio_ports[i], true);
            gpio_set_level(led_ports[i], true);
        } else {
            clear_bit(&current_relay_status, i);
            gpio_set_level(gpio_ports[i], false);
            gpio_set_level(led_ports[i], false);
        }

        ACE_DEBUG((LM_DEBUG,
                   "[DDS] Output[%d] <= Input[%d] (%d) \n",
                   i, input_bit, bit_val));
    }

    // Update database if relay states changed
    if (current_relay_status != pre_relay_status)
    {
        MYSQL mysql;
        mysql_init(&mysql);
        char s[200];
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);
            return;
        }

        bitchanged = current_relay_status ^ pre_relay_status;
        
        for (int i = 0; i < MAX_OUTPUT_PORT; i++)
        {
            if (is_bit_set(bitchanged, i))
            {
                if (is_bit_set(current_relay_status, i)) {
                    snprintf(s, sizeof(s), "UPDATE output SET status=1 WHERE id=%d;", i);
                    snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES ('Relay %d status changed to ON via DDS from publisher %s.');", 
                             i + 1, from.c_str());
                } else {
                    snprintf(s, sizeof(s), "UPDATE output SET status=0 WHERE id=%d;", i);
                    snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES ('Relay %d status changed to OFF via DDS from publisher %s.');", 
                             i + 1, from.c_str());
                }
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            }
        }

        pre_relay_status = current_relay_status;
        mysql_query(&mysql, "UPDATE updated SET status=1;");
        mysql_close(&mysql);
    }
}

void append(DDS::PropertySeq& props, const String& name, const String& value, bool propagate = false)
{
  const DDS::Property_t prop = {name.c_str(), value.c_str(), propagate};
  const unsigned int len = props.length();
  props.length(len + 1);
  props[len] = prop;
}


/**
 * @brief Load relay/output mapping configuration from the database into DDSConfig.
 *
 * This function retrieves relay (output channel) configuration from the `output`
 * table and populates the corresponding fields in the provided DDSConfig structure.
 * It also initializes the global relay status bitmask (`pre_relay_status`) based
 * on the stored output states.
 *
 * The function performs the following steps:
 *
 * 1. Executes a query to fetch relay configuration fields:
 *    - control: mapping control mode
 *    - mapping_protocol: protocol type (e.g., DDS)
 *    - mapping_device: specific publisher name (or empty for wildcard)
 *    - selected_input: input bit index mapped to this relay
 *    - status: current relay state (ON/OFF)
 *
 * 2. Iterates through up to 12 output channels and updates:
 *    - config.control[i]
 *    - config.mapping_protocol[i]
 *    - config.mapping_device[i]
 *    - config.selected_input[i]
 *
 * 3. Initializes the relay state bitmask:
 *    - If status == 1, sets the corresponding bit in `pre_relay_status`
 *
 * 4. Applies safe defaults for NULL database fields.
 *
 * @param config Reference to DDSConfig structure to populate
 * @param conn   Active MySQL connection (must already be initialized and connected)
 *
 * @note
 * - Processes a maximum of 12 output channels (LIMIT 12)
 * - Assumes database row order corresponds to relay index (0–11)
 * - Uses `pre_relay_status` as a global/shared bitmask for relay states
 *
 * @warning
 * - No explicit ORDER BY clause; row order from database is not guaranteed
 * - `pre_relay_status` is not cleared before setting bits (may retain stale values)
 * - Uses fixed column indices (row[x]), which are fragile if schema changes
 * - No error logging if mysql_query() fails
 * - Not thread-safe due to shared global state (`pre_relay_status`)
 *
 * @see loadConfigFromDB()
 */
void reloadRelayConfig(DDSConfig &config, MYSQL *conn)
{
    if (mysql_query(conn, "SELECT control, mapping_protocol, mapping_device,selected_input, status FROM output LIMIT 12") == 0)
    {
        MYSQL_RES *result = mysql_store_result(conn);
        if (result)
        {
            int i = 0;
            MYSQL_ROW row;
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
    }
    
}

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

#if 0
/**
 * @brief Monitor publisher activity, detect stale publishers, and update connection bitmask.
 *
 * This function periodically checks all discovered DDS publishers and determines whether
 * they are still active based on a fixed timeout threshold (30 seconds). Publishers that
 * have not sent updates within this interval are marked as stale, removed from internal
 * tracking structures, and flagged as offline in the database.
 *
 * Based on the current publisher activity and the provided DDS mapping configuration,
 * the function computes a 32-bit connection bitmask where each bit represents the
 * connection state of a corresponding relay/output channel:
 *
 * - Bit = 1 → Channel is connected (active publisher present)
 * - Bit = 0 → Channel is disconnected (no active publisher)
 *
 * Two mapping modes are supported:
 * - Wildcard mapping: Channel is considered connected if any publisher is active
 * - Specific mapping: Channel is connected only if the mapped publisher is active
 *
 * The function minimizes database writes by:
 * - Caching the current connection value (read once from the database)
 * - Computing only the required bit changes (set/clear)
 * - Updating the database only if changes are detected
 *
 * The updated connection bitmask is stored in the `pair_io.connection` column
 * (INT UNSIGNED), where each bit corresponds to one output channel.
 *
 * @param config DDS configuration structure containing channel-to-publisher mappings
 *
 * @note
 * - Uses a fixed stale timeout of 30 seconds
 * - Assumes MAX_OUTPUT_PORT ≤ 32 (fits in uint32_t)
 * - Bit operations use LSB (bit 0) as channel 0
 * - Database access is performed via MySQL C API
 *
 * @warning
 * - The connection value is cached statically and only initialized once; external
 *   database changes will not be reflected unless the process restarts
 * - Not thread-safe if called concurrently without external synchronization
 * - Uses plain text database credentials (security risk in production)
 *
 * @see markPublisherOffline()
 */
void checkStalePublishers(const DDSConfig& config)
{
    auto now = std::chrono::steady_clock::now();
    auto stale_threshold = std::chrono::seconds(30);
    std::vector<std::string> stale_publishers;
    
    // First identify stale publishers
    for (const auto& pair : publisher_last_seen) {
        if (now - pair.second > stale_threshold) {
            stale_publishers.push_back(pair.first);
        }
    }
    
    // Process each stale publisher
    if (!stale_publishers.empty()) {
        for (const auto& stale : stale_publishers) {
            // Mark as stale/offline in database first
            markPublisherOffline(stale, "stale");
            
            // Remove from discovered sets
            discovered_publishers.erase(stale);
            publisher_last_seen.erase(stale);
            
            ACE_DEBUG((LM_DEBUG, "⚠️ Publisher %s marked as stale\n", stale.c_str()));
        }
    }
    
    uint32_t bits_to_set = 0;
    uint32_t bits_to_clear = 0;
    
    static bool connection_cache_initialized = false;
    static uint32_t current_connection = 0;
    
    if (!connection_cache_initialized) {
        // Read current connection value from database
        connection_cache_initialized = true;
        
        MYSQL mysql;
        mysql_init(&mysql);
        
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            mysql_close(&mysql);
            return;
        }
    
        const char* select_query = "SELECT connection FROM pair_io LIMIT 1";
        if (mysql_query(&mysql, select_query) == 0) {
            MYSQL_RES* result = mysql_store_result(&mysql);
            if (result) {
                MYSQL_ROW row = mysql_fetch_row(result);
                if (row && row[0]) {
                    current_connection = atoi(row[0]);
                }
                mysql_free_result(result);
            }
        } else {
            ACE_DEBUG((LM_ERROR, "Failed to read connection from pair_io table\n"));
            mysql_close(&mysql);
            return;
        }
        mysql_close(&mysql);
    }
    
    ACE_DEBUG((LM_DEBUG, "Current connection value: 0x%08X (%u)\n", current_connection, current_connection));
    
    // Determine which bits need to be set or cleared based on publisher status
    for (int i = 0; i < MAX_OUTPUT_PORT; i++) {
        // Only consider relays mapped via DDS
        if (!(config.control[i] == METHOD_MAPPING && config.mapping_protocol[i] == METHOD_MAPPING_DDS)) {
            continue;
        }
        
        if (config.mapping_device[i].empty()) {
            // Wildcard mapping: set bit if there are ANY active publishers, clear if NONE
            if (!discovered_publishers.empty()) {
                // At least one active publisher exists
                if (!(current_connection & (1 << i))) {
                    set_bit(&bits_to_set, i);
                    ACE_DEBUG((LM_DEBUG, "Relay %d (wildcard): Active publishers exist, will SET bit %d\n", i, i));
                }
            } else {
                // No active publishers
                if (current_connection & (1 << i)) {
                    set_bit(&bits_to_clear, i);
                    ACE_DEBUG((LM_DEBUG, "Relay %d (wildcard): No active publishers, will CLEAR bit %d\n", i, i));
                }
            }
        } else {
            // Specific publisher mapping
            std::string publisher_name = config.mapping_device[i];
            
            // Check if this specific publisher is still active (in publisher_last_seen and not stale)
            bool is_publisher_active = false;
            
            auto it = publisher_last_seen.find(publisher_name);
            if (it != publisher_last_seen.end()) {
                // Publisher exists in last_seen map, check if it's not stale
                if (now - it->second <= stale_threshold) {
                    is_publisher_active = true;
                }
            }
            
            if (is_publisher_active) {
                // Publisher is active, set the bit
                if (!(current_connection & (1 << i))) {
                    set_bit(&bits_to_set, i);
                    ACE_DEBUG((LM_DEBUG, "Relay %d (mapped to %s): Publisher is active, will SET bit %d\n", 
                               i, publisher_name.c_str(), i));
                }
            } else {
                // Publisher is not active (stale or never seen), clear the bit
                if (current_connection & (1 << i)) {
                    set_bit(&bits_to_clear, i);
                    ACE_DEBUG((LM_DEBUG, "Relay %d (mapped to %s): Publisher is not active, will CLEAR bit %d\n", 
                               i, publisher_name.c_str(), i));
                }
            }
        }
    }
    
    // Update the connection value if there are changes
    if ((bits_to_set != 0) || (bits_to_clear != 0)) {
        // Calculate new connection value: first clear the bits, then set the new bits
        uint32_t new_connection = current_connection;
        new_connection &= ~bits_to_clear;  // Clear the specified bits
        new_connection |= bits_to_set;      // Set the specified bits
        
        ACE_DEBUG((LM_DEBUG, "Updating connection: 0x%08X -> 0x%08X (clearing bits: 0x%08X, setting bits: 0x%08X)\n", 
                   current_connection, new_connection, bits_to_clear, bits_to_set));
                   
        MYSQL mysql;
        mysql_init(&mysql);
        
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            mysql_close(&mysql);
            return;
        }           
        
        // Update the database with the new connection value
        char update_query[256];
        snprintf(update_query, sizeof(update_query), 
                 "UPDATE pair_io SET connection = %u WHERE 1=1 LIMIT 1;", 
                 new_connection);
        
        if (mysql_query(&mysql, update_query) == 0) {
            ACE_DEBUG((LM_DEBUG, "Successfully updated connection in pair_io table to %u\n", new_connection));
        } else {
            ACE_DEBUG((LM_ERROR, "Failed to update connection in pair_io table: %s\n", mysql_error(&mysql)));
        }
        mysql_close(&mysql);
        
    } else {
        ACE_DEBUG((LM_DEBUG, "No connection bits need to be changed\n"));
    }
    
}
#endif


/**
 * @brief Monitor publisher activity, detect stale publishers, and update DDS output bitmask.
 *
 * This function periodically checks all discovered DDS publishers and determines whether
 * they are still active based on a fixed timeout threshold (30 seconds). Publishers that
 * have not sent updates within this interval are marked as stale, removed from internal
 * tracking structures, and flagged as offline in the database.
 *
 * Based on the current publisher activity and the provided DDS mapping configuration,
 * the function computes a 32-bit connection bitmask where each bit represents the
 * connection state of a corresponding output channel (bits 23-12):
 *
 * - Bit = 1 → Channel is connected (active publisher present)
 * - Bit = 0 → Channel is disconnected (no active publisher)
 *
 * Two mapping modes are supported:
 * - Wildcard mapping: Channel is considered connected if any publisher is active
 * - Specific mapping: Channel is connected only if the mapped publisher is active
 *
 * The function minimizes database writes by:
 * - Caching the current DDS bitmask value (read once from the database)
 * - Computing only the required bit changes (set/clear)
 * - Updating the database only if changes are detected
 *
 * The updated DDS output bitmask is stored in the `connection_status.dds_bitmask` column
 * (INT UNSIGNED), where bits 23-12 correspond to output channels 1-12.
 *
 * @param config DDS configuration structure containing channel-to-publisher mappings
 *
 * @note
 * - Uses a fixed stale timeout of 30 seconds
 * - Assumes MAX_OUTPUT_PORT ≤ 12 (bits 23-12)
 * - Bit operations use LSB (bit 12) for output channel 0
 * - Input bits (bits 11-0) are preserved and never modified by this function
 * - Database access is performed via MySQL C API
 *
 * @warning
 * - The dds_bitmask value is cached statically and only initialized once; external
 *   database changes will not be reflected unless the process restarts
 * - Not thread-safe if called concurrently without external synchronization
 * - Uses plain text database credentials (security risk in production)
 *
 * @see markPublisherOffline()
 */
// DDS bit position definitions
#define DDS_OUTPUT_BIT_START 12  // Output channel 0 starts at bit 12
 
void checkStalePublishers(const DDSConfig& config)
{
    auto now = std::chrono::steady_clock::now();
    auto stale_threshold = std::chrono::seconds(30);
    std::vector<std::string> stale_publishers;
    
    // First identify stale publishers
    for (const auto& pair : publisher_last_seen) {
        if (now - pair.second > stale_threshold) {
            stale_publishers.push_back(pair.first);
        }
    }
    
    // Process each stale publisher
    if (!stale_publishers.empty()) {
        for (const auto& stale : stale_publishers) {
            // Mark as stale/offline in database first
            markPublisherOffline(stale, "stale");
            
            // Remove from discovered sets
            discovered_publishers.erase(stale);
            publisher_last_seen.erase(stale);
            
            ACE_DEBUG((LM_DEBUG, "⚠️ Publisher %s marked as stale\n", stale.c_str()));
        }
    }
    
    uint32_t bits_to_set = 0;    // Bits to set in output positions (12-23)
    uint32_t bits_to_clear = 0;  // Bits to clear in output positions (12-23)
    
    static bool dds_bitmask_cache_initialized = false;
    static uint32_t current_dds_bitmask = 0;
    
    if (!dds_bitmask_cache_initialized) {
        // Read current DDS bitmask from connection_status table
        dds_bitmask_cache_initialized = true;
        
        MYSQL mysql;
        mysql_init(&mysql);
        
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            ACE_DEBUG((LM_ERROR, "Failed to connect to database for reading dds_bitmask\n"));
            mysql_close(&mysql);
            return;
        }
    
        const char* select_query = "SELECT dds_bitmask FROM connection_status WHERE id = 1";
        if (mysql_query(&mysql, select_query) == 0) {
            MYSQL_RES* result = mysql_store_result(&mysql);
            if (result) {
                MYSQL_ROW row = mysql_fetch_row(result);
                if (row && row[0]) {
                    current_dds_bitmask = (uint32_t)atoi(row[0]);
                    ACE_DEBUG((LM_DEBUG, "Initialized current_dds_bitmask from database: 0x%08X\n", current_dds_bitmask));
                }
                mysql_free_result(result);
            }
        } else {
            ACE_DEBUG((LM_ERROR, "Failed to read dds_bitmask from connection_status table: %s\n", mysql_error(&mysql)));
            mysql_close(&mysql);
            return;
        }
        mysql_close(&mysql);
    }
    
    ACE_DEBUG((LM_DEBUG, "Current DDS bitmask: 0x%08X (output bits: 0x%03X, input bits: 0x%03X)\n", 
               current_dds_bitmask, 
               (current_dds_bitmask >> 12) & 0xFFF,  // Output bits (bits 23-12)
               current_dds_bitmask & 0xFFF));        // Input bits (bits 11-0)
    
    // Determine which output bits need to be set or cleared based on publisher status
    // Output bits are in positions 12-23 (channel 0 = bit 12, channel 11 = bit 23)
    for (int i = 0; i < MAX_OUTPUT_PORT; i++) {
        // Only consider relays mapped via DDS
        if (!(config.control[i] == METHOD_MAPPING && config.mapping_protocol[i] == METHOD_MAPPING_DDS)) {
            continue;
        }
        
        int output_bit_position = DDS_OUTPUT_BIT_START + i;  // bit 12 for channel 0, bit 23 for channel 11
        
        if (config.mapping_device[i].empty()) {
            // Wildcard mapping: set bit if there are ANY active publishers, clear if NONE
            if (!discovered_publishers.empty()) {
                // At least one active publisher exists
                if (!(current_dds_bitmask & (1 << output_bit_position))) {
                    set_bit(&bits_to_set, output_bit_position);
                    ACE_DEBUG((LM_DEBUG, "Output channel %d (wildcard): Active publishers exist, will SET bit %d\n", 
                               i, output_bit_position));
                }
            } else {
                // No active publishers
                if (current_dds_bitmask & (1 << output_bit_position)) {
                    set_bit(&bits_to_clear, output_bit_position);
                    ACE_DEBUG((LM_DEBUG, "Output channel %d (wildcard): No active publishers, will CLEAR bit %d\n", 
                               i, output_bit_position));
                }
            }
        } else {
            // Specific publisher mapping
            std::string publisher_name = config.mapping_device[i];
            
            // Check if this specific publisher is still active (in publisher_last_seen and not stale)
            bool is_publisher_active = false;
            
            auto it = publisher_last_seen.find(publisher_name);
            if (it != publisher_last_seen.end()) {
                // Publisher exists in last_seen map, check if it's not stale
                if (now - it->second <= stale_threshold) {
                    is_publisher_active = true;
                }
            }
            
            if (is_publisher_active) {
                // Publisher is active, set the bit
                if (!(current_dds_bitmask & (1 << output_bit_position))) {
                    set_bit(&bits_to_set, output_bit_position);
                    ACE_DEBUG((LM_DEBUG, "Output channel %d (mapped to %s): Publisher is active, will SET bit %d\n", 
                               i, publisher_name.c_str(), output_bit_position));
                }
            } else {
                // Publisher is not active (stale or never seen), clear the bit
                if (current_dds_bitmask & (1 << output_bit_position)) {
                    set_bit(&bits_to_clear, output_bit_position);
                    ACE_DEBUG((LM_DEBUG, "Output channel %d (mapped to %s): Publisher is not active, will CLEAR bit %d\n", 
                               i, publisher_name.c_str(), output_bit_position));
                }
            }
        }
    }
    
    // Update the DDS bitmask if there are changes
    if ((bits_to_set != 0) || (bits_to_clear != 0)) {
        // Calculate new DDS bitmask: first clear the bits, then set the new bits
        uint32_t new_dds_bitmask = current_dds_bitmask;
        new_dds_bitmask &= ~bits_to_clear;  // Clear the specified bits
        new_dds_bitmask |= bits_to_set;      // Set the specified bits
        
        ACE_DEBUG((LM_DEBUG, "Updating DDS bitmask: 0x%08X -> 0x%08X (clearing bits: 0x%08X, setting bits: 0x%08X)\n", 
                   current_dds_bitmask, new_dds_bitmask, bits_to_clear, bits_to_set));
        
        // Read current TCP and MQTT bitmasks to calculate overall_bitmask
        MYSQL mysql;
        mysql_init(&mysql);
        
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            ACE_DEBUG((LM_ERROR, "Failed to connect to database for updating dds_bitmask\n"));
            mysql_close(&mysql);
            return;
        }
        
        // Get current TCP and MQTT bitmasks
        uint32_t tcp_bitmask = 0;
        uint32_t mqtt_bitmask = 0;
        const char* read_query = "SELECT tcp_bitmask, mqtt_bitmask FROM connection_status WHERE id = 1";
        if (mysql_query(&mysql, read_query) == 0) {
            MYSQL_RES* result = mysql_store_result(&mysql);
            if (result) {
                MYSQL_ROW row = mysql_fetch_row(result);
                if (row) {
                    if (row[0]) tcp_bitmask = (uint32_t)atoi(row[0]);
                    if (row[1]) mqtt_bitmask = (uint32_t)atoi(row[1]);
                }
                mysql_free_result(result);
            }
        } else {
            ACE_DEBUG((LM_ERROR, "Failed to read TCP/MQTT bitmasks: %s\n", mysql_error(&mysql)));
        }
        
        // Calculate overall_bitmask as OR of all three
        uint32_t overall_bitmask = tcp_bitmask | mqtt_bitmask | new_dds_bitmask;
        
        // Update the database with the new DDS bitmask and overall bitmask
        char update_query[512];
        snprintf(update_query, sizeof(update_query), 
                 "UPDATE connection_status SET dds_bitmask = %u, overall_bitmask = %u WHERE id = 1", 
                 new_dds_bitmask, overall_bitmask);
        
        if (mysql_query(&mysql, update_query) == 0) {
            ACE_DEBUG((LM_DEBUG, "Successfully updated dds_bitmask in connection_status table to 0x%08X\n", new_dds_bitmask));
            // Update cached value
            current_dds_bitmask = new_dds_bitmask;
        } else {
            ACE_DEBUG((LM_ERROR, "Failed to update dds_bitmask in connection_status table: %s\n", mysql_error(&mysql)));
        }
        mysql_close(&mysql);
        
    } else {
        ACE_DEBUG((LM_DEBUG, "No DDS output bits need to be changed\n"));
    }
}


/**
 * @brief Load DDS configuration from the database into a DDSConfig structure.
 *
 * This function retrieves the active DDS configuration from the `dds_config`
 * table and populates a DDSConfig structure with the retrieved values.
 * Only the first enabled configuration (`enable = 1`) is loaded.
 *
 * The function performs the following steps:
 *
 * 1. Initializes and establishes a connection to the MySQL database.
 *
 * 2. Executes a query to fetch one enabled DDS configuration:
 *    - If no configuration is found, the returned config is marked as disabled
 *
 * 3. Maps database fields to the DDSConfig structure, including:
 *    - Basic identifiers (id, domain_id)
 *    - Topic name
 *    - Subscriber participant name
 *    - Transport type (e.g., RTPS_UDP)
 *
 * 4. Applies default values for missing or NULL fields to ensure a valid configuration.
 *
 * 5. Calls `reloadRelayConfig()` to load additional relay/channel mapping
 *    configuration using the same database connection.
 *
 * 6. Closes the database connection and returns the populated configuration.
 *
 * @return DDSConfig structure containing the loaded configuration.
 *         If any error occurs or no enabled configuration is found,
 *         `config.enable` will be set to false.
 *
 * @note
 * - Only a single active configuration is supported (LIMIT 1)
 * - Default values are used when database fields are NULL
 * - Database connection is reused for `reloadRelayConfig()` for efficiency
 *
 * @warning
 * - Relies on fixed column indexes (row[x]), which may break if table schema changes
 * - No validation of field ranges (e.g., domain_id)
 * - Opens a new database connection on each call (performance overhead)
 * - Uses plain text database credentials (security risk)
 * - Duplicate assignment of `config.transport` exists in the code
 *
 * @see reloadRelayConfig()
 */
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
        //config.data_type = row[4] ? row[4] : "int";
        //config.reliability = row[5] ? row[5] : "RELIABLE";
        //config.durability = row[6] ? row[6] : "TRANSIENT_LOCAL";
        //config.deadline = atoi(row[7]);
        config.sub_participant = row[9] ? row[9] : "SubscriberParticipant";
        config.transport = row[12] ? row[12] : "RTPS_UDP";
        
        // In loadConfigFromDB() - after loading config.transport
        config.transport = row[12] ? row[12] : "RTPS_UDP";
        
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
    
    reloadRelayConfig(config, conn);
    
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

/**
 * @brief Insert or update DDS publisher runtime status in the database.
 *
 * This function records the latest state of a DDS publisher into the
 * `dds_publisher_status` table using an UPSERT operation
 * (`INSERT ... ON DUPLICATE KEY UPDATE`). It tracks both raw bitmask values
 * and their human-readable binary string representations for diagnostics.
 *
 * The function performs the following:
 *
 * 1. Establishes a connection to the MySQL database.
 *
 * 2. Generates a local timestamp (with DST handling) to represent the
 *    publisher's last activity time.
 *
 * 3. Converts the publisher's port status and mapping mask into binary
 *    string format for easier debugging and logging.
 *
 * 4. Escapes all string inputs to prevent SQL injection.
 *
 * 5. Executes an UPSERT query that:
 *    - Inserts a new publisher record if it does not exist
 *    - Otherwise updates the existing record:
 *        - port_status and mapping_mask (numeric bitmasks)
 *        - last_seen timestamp
 *        - status set to "online"
 *        - increments messages_received counter
 *        - updates binary string representations
 *
 * This ensures that publisher activity is continuously tracked and
 * reflected in the database with minimal query overhead.
 *
 * @param publisher_name Unique identifier of the DDS publisher
 * @param port_status    32-bit bitmask representing publisher output states
 * @param mapping_mask   32-bit bitmask indicating valid/active bits
 *
 * @note
 * - Uses local system time instead of MySQL NOW() for timestamp consistency
 * - Assumes a UNIQUE or PRIMARY KEY exists on `publisher_name` for UPSERT
 * - Binary string fields (`last_port_status_bin`, `last_mapping_mask_bin`)
 *   are intended for debugging/visibility only
 *
 * @warning
 * - `g_config.topic` is not escaped before use (potential SQL injection risk)
 * - Uses `std::localtime()` which is not thread-safe
 * - Opens and closes a database connection on each call (performance overhead)
 * - Fixed-size buffers may truncate long strings if limits are exceeded
 * - No retry logic on database failure
 *
 * @see parseIncomingMessage()
 * @see markPublisherOffline()
 */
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

/**
 * @brief Mark a DDS publisher as offline (or update its status) in the database.
 *
 * This function updates the status of a specific DDS publisher in the
 * `dds_publisher_status` table. It sets the publisher's status string
 * (e.g., "stale", "offline") and refreshes the `last_seen` timestamp
 * to the current database time.
 *
 * The function establishes a MySQL connection, safely escapes the publisher
 * name to prevent SQL injection, constructs an UPDATE query, and executes it.
 *
 * @param publisher_name Name/identifier of the DDS publisher
 * @param status         New status string (e.g., "stale", "offline", "active")
 *
 * @note
 * - Uses `NOW()` from MySQL to update the timestamp
 * - Assumes the publisher already exists in the table (no INSERT fallback)
 * - Publisher name is escaped using `mysql_real_escape_string()` for safety
 *
 * @warning
 * - The `status` parameter is NOT escaped before being used in the query,
 *   which introduces a potential SQL injection risk if it originates from
 *   untrusted input
 * - Opens and closes a database connection on each call (performance overhead)
 * - No error handling or logging for failed queries
 * - Fixed-size buffers may truncate long publisher names
 *
 * @see checkStalePublishers()
 */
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


/**
 * @brief Main entry point for the DDS subscriber application.
 *
 * This function initializes the DDS subscriber system, loads runtime configuration
 * from the database, configures security and transport settings, and enters the
 * main event loop to receive and process DDS messages.
 *
 * The initialization process includes:
 *
 * 1. Loading DDS configuration from the database using `loadConfigFromDB()`.
 *    - If disabled, the application exits immediately.
 *
 * 2. Configuring DDS transport:
 *    - RTPS_UDP for unsecured communication
 *    - RTPS_SECURE for encrypted/authenticated communication
 *
 * 3. Setting up DDS security (if enabled):
 *    - Identity CA, certificate, private key
 *    - Governance and permissions documents
 *    - Enables OpenDDS security via ServiceParticipant API
 *
 * 4. Creating DDS entities:
 *    - DomainParticipantFactory and DomainParticipant
 *    - TypeSupport registration (Messenger::Message)
 *    - Topic creation
 *    - Subscriber and DataReader with listener
 *
 * 5. Configuring DataReader QoS:
 *    - Reliable reliability mode enabled
 *
 * After initialization, the function enters an infinite loop performing:
 *
 * - Monitoring subscription matches (publisher discovery tracking)
 * - Detecting stale publishers and cleaning them up
 * - Periodically reloading relay configuration from database
 * - Logging discovery status for diagnostics
 *
 * The system relies on RTPS discovery to automatically detect publishers
 * within the same domain and topic.
 *
 * @param argc Command-line argument count
 * @param argv Command-line argument values
 *
 * @return int Returns 0 on clean shutdown, 1 on fatal error or exception
 *
 * @note
 * - Runs indefinitely until interrupted (Ctrl+C)
 * - Configuration is reloaded every 10 seconds from database
 * - Publisher stale detection runs every 2 seconds
 * - Uses global state for discovered publishers and relay status
 *
 * @warning
 * - Database credentials are hardcoded (security risk)
 * - Uses blocking infinite loop with 1-second sleep (no event-driven exit)
 * - Multiple MySQL connections are created periodically (performance overhead)
 * - Security is conditionally enabled based on transport type
 *
 * @see loadConfigFromDB()
 * @see checkStalePublishers()
 * @see reloadRelayConfig()
 * @see DataReaderListenerImpl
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
        
        DDS::PropertySeq& properties = participant_qos.property.value;
        
        // ===== DDS Security Configuration via Property Qos Policy ====
        if (g_config.transport == "RTPS_SECURE") {
            g_config.security.enable = true;
            //Enable OpenDDS security-features, which can be done two ways:
            //Via API: TheServiceParticipant->set_security(true); or
            //Via g_config file: setting DCPSSecurity to 1.
            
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
                g_config.transport = "RTPS_UDP";
                g_config.security.enable = false;
            }
        }
        
        
        
        properties.length(properties.length() + 1);
        properties[properties.length() - 1].name = CORBA::string_dup("dds.participant.name");
        properties[properties.length() - 1].value = CORBA::string_dup(g_config.sub_participant.c_str());
        properties[properties.length() - 1].propagate = true;
        
        ACE_DEBUG((LM_DEBUG, "AUTH CA: %s\n", auth_ca_file));
        ACE_DEBUG((LM_DEBUG, "GOV FILE: %s\n", governance_file));
        ACE_DEBUG((LM_DEBUG, "PERM FILE: %s\n", permissions_file));
        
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
        const int DISCOVERY_INTERVAL_SECONDS = 2;
        
        int config_reload_counter = 0;
        const int CONFIG_RELOAD_INTERVAL_SEC = 10;
        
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
            if (discovery_check_counter >= DISCOVERY_INTERVAL_SECONDS) {
                discovery_check_counter = 0;
                checkStalePublishers(g_config);
                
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
            
            config_reload_counter++;
            if (config_reload_counter >= CONFIG_RELOAD_INTERVAL_SEC) {
                MYSQL *conn = mysql_init(nullptr);
                if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
                    reloadRelayConfig(g_config, conn);
                    config_reload_counter = 0;
                    mysql_close(conn);
                    ACE_DEBUG((LM_DEBUG, "Config reloaded (every %ds)\n", CONFIG_RELOAD_INTERVAL_SEC));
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