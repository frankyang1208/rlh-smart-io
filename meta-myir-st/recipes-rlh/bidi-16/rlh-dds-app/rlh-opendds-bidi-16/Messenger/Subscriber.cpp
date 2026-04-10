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

#include <dds/DdsDcpsInfrastructureC.h>
#include <dds/DdsDcpsSubscriptionC.h>

#include <ace/Log_Msg.h>
#include <ace/OS_NS_unistd.h>

#include <ace/Log_Msg.h>
#include <mysql/mysql.h>
#include <string>
#include <memory>
#include <cstring>

#include "config_shared.h"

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
#define METHOD_MAPPING_DDS 2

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

void set_bit(uint32_t *a, int i);
void clear_bit(uint32_t *a, int i);
bool is_bit_set(uint32_t number, int bit_position);
int gpio_set_level(const char *port, bool level);
uint32_t binaryStringToUint32(const std::string &bin);
bool parseTextToMaskValue(const std::string &text, uint32_t &value, uint32_t &mask);
void parseIncomingMessage(const std::string &from, const std::string &text, const DDSConfig &config);
DDSConfig loadConfigFromDB();
void setDomainParticipantQoS(DDS::DomainParticipantQos &qos, const DDSConfig &config);
void setSubscriberQoS(DDS::SubscriberQos &qos, const DDSConfig &config);
void setDataReaderQoS(DDS::DataReaderQos &qos, const DDSConfig &config);

uint32_t pre_relay_status = 0;

bool is_bit_set(uint32_t number, int bit_position)
{
    return (number & (1UL << bit_position)) != 0;
}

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

    // (1) parse text → value + mask
    if (!parseTextToMaskValue(text, value, mask))
    {
        ACE_DEBUG((LM_DEBUG, "Invalid text format: %C\n", text.c_str()));
        return;
    }

    ACE_DEBUG((LM_DEBUG,
               "[DDS] Parsed value=0x%X mask=0x%X from=%C\n",
               value, mask, from.c_str()));

    // Loop each output i
    current_relay_status = 0x0;
    for (int i = 0; i < MAX_OUTPUT_PORT; i++)
    {

        // (2) Check control + protocol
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

        ACE_DEBUG((LM_DEBUG, "Loaded config: ID=%d, Topic=%s, Participant=%s\n",
                   config.id, config.topic.c_str(), config.sub_participant.c_str()));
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


int ACE_TMAIN(int argc, ACE_TCHAR* argv[])
{
    try {
         // DDSConfig config = loadConfigFromDB();
        g_config = loadConfigFromDB();
        if (!g_config.enable)
        {
            ACE_DEBUG((LM_DEBUG, "Subscriber is disabled, exiting\n"));
            return 0;
        }

        ACE_DEBUG((LM_DEBUG, "\n=== Starting DDS Subscriber ===\n"));
        // Initialize DomainParticipantFactory
        DDS::DomainParticipantFactory_var dpf =
          TheParticipantFactoryWithArgs(argc, argv);
        
        // Create DomainParticipant
        DDS::DomainParticipant_var participant =
          dpf->create_participant(g_config.domain_id,
                                  PARTICIPANT_QOS_DEFAULT,
                                  0,
                                  OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!participant) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_participant failed!\n")),
                           1);
        }
        
        // Register Type (Messenger::Message)
        Messenger::MessageTypeSupport_var ts =
          new Messenger::MessageTypeSupportImpl;
        
        if (ts->register_type(participant, "") != DDS::RETCODE_OK) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" register_type failed!\n")),
                           1);
        }
        
        // Create Topic (Movie Discussion List)
        CORBA::String_var type_name = ts->get_type_name();
        DDS::Topic_var topic =
          participant->create_topic(g_config.topic.c_str(),
                                    type_name,
                                    TOPIC_QOS_DEFAULT,
                                    0,
                                    OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!topic) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_topic failed!\n")),
                           1);
        }
        
        // Create Subscriber
        DDS::Subscriber_var subscriber =
          participant->create_subscriber(SUBSCRIBER_QOS_DEFAULT,
                                         0,
                                         OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!subscriber) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_subscriber failed!\n")),
                           1);
        }
        
        // Create DataReader with listener
        DDS::DataReaderListener_var listener(new DataReaderListenerImpl);
        
        DDS::DataReaderQos reader_qos;
        subscriber->get_default_datareader_qos(reader_qos);
        reader_qos.reliability.kind = DDS::RELIABLE_RELIABILITY_QOS;
        
        // Optional: Set durability to receive from late-joining publishers
        // reader_qos.durability.kind = DDS::TRANSIENT_LOCAL_DURABILITY_QOS;
        
        DDS::DataReader_var reader =
          subscriber->create_datareader(topic,
                                        reader_qos,
                                        listener,
                                        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!reader) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_datareader failed!\n")),
                           1);
        }
        
        Messenger::MessageDataReader_var reader_i =
          Messenger::MessageDataReader::_narrow(reader);
        
        if (!reader_i) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" _narrow failed!\n")),
                           1);
        }
        
        ACE_DEBUG((LM_DEBUG,
                   ACE_TEXT("\n========================================\n")
                   ACE_TEXT("Subscriber is running and ready to accept\n")
                   ACE_TEXT("messages from ANY publisher on:\n")
                   ACE_TEXT("  - Domain ID: 42\n")
                   ACE_TEXT("  - Topic: 'Movie Discussion List'\n")
                   ACE_TEXT("  - Type: Messenger::Message\n")
                   ACE_TEXT("========================================\n")
                   ACE_TEXT("Press Ctrl+C to stop\n\n")));
        
        // Track connected publishers
        int last_publisher_count = 0;
        
        // Keep running indefinitely - accept messages from any publisher
        while (true) {
            // Optional: Monitor how many publishers are connected
            DDS::SubscriptionMatchedStatus matches;
            if (reader->get_subscription_matched_status(matches) == DDS::RETCODE_OK) {
              if (matches.current_count != last_publisher_count) {
                last_publisher_count = matches.current_count;
                if (matches.current_count > 0) {
                  ACE_DEBUG((LM_DEBUG,
                             ACE_TEXT("Connected to %d publisher(s). Listening for messages...\n"),
                             matches.current_count));
                } else {
                  ACE_DEBUG((LM_DEBUG,
                             ACE_TEXT("No publishers connected. Waiting for publishers...\n")));
                }
              }
            }
            
            // Sleep to prevent busy waiting
            // The actual message processing happens in DataReaderListenerImpl::on_data_available()
            ACE_OS::sleep(1);
        }
    
    } catch (const CORBA::Exception& e) {
      e._tao_print_exception("Exception caught in main():");
      return 1;
    }
    
    return 0;
}