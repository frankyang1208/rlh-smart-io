/*
 * Distributed under the OpenDDS License.
 * See: http://www.opendds.org/license.html
 */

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
#include <dds/DdsDcpsPublicationC.h>

#include <ace/Log_Msg.h>
#include <ace/OS_NS_unistd.h>

// Fixed domain ID for the application
#define DOMAIN_ID 42


#include <mysql/mysql.h>
#include <string>
#include <sstream>
#include <memory>
#include <cstring>
#include <thread>
#include <chrono>

// INPUT PORT DEFINED
// 0  16  32  48  64  80  96  112  128
// A   B  C   D   E   F   G   H    I
#define INPUT_1 (64)   // PE0
#define INPUT_2 (63)   // PD15
#define INPUT_3 (130)  // PI2
#define INPUT_4 (45)   // PC13
#define INPUT_5 (64)   // PE0
#define INPUT_6 (63)   // PD15
#define INPUT_7 (130)  // PI2
#define INPUT_8 (45)   // PC13
#define INPUT_9 (64)   // PE0
#define INPUT_10 (63)  // PD15
#define INPUT_11 (130) // PI2
#define INPUT_12 (45)  // PC13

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

// Configuration structure
struct DDSConfig
{
    int id;
    bool enable;
    int domain_id;
    std::string topic;
    std::string data_type;
    std::string reliability;
    std::string durability;
    int deadline; // milliseconds
    std::string pub_participant;
    std::string pub_default_payload;
    int pub_publish_rate;  // ms
    std::string transport; // RTPS_UDP only
    int invert[MAX_INPUT_PORT];
    uint32_t mapping_mask;
};

const char *gpio_ports[MAX_INPUT_PORT] = {
    INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, INPUT_5S, INPUT_6S, INPUT_7S, INPUT_8S, INPUT_9S, INPUT_10S, INPUT_11S, INPUT_12S};

bool is_bit_set(uint32_t number, int bit_position);

bool is_bit_set(uint32_t number, int bit_position)
{
    return (number & (1UL << bit_position)) != 0;
}

//****************************************************************************
//  Function:
//       void set_bit(char *a, int i)
//    void clear_bit(char *a, int i)
//    char is_set(const char a, int i)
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

//******************************************************************************
//  Function:       gpio_get_level
//  Description:    get the gpio level
//  Input:          number --  gpio number integer value. eg. gpio3_7 = 3*32+7
//                  level  --  1: high; 0: low.
//  Output:
//  Return:         int    --  return the result
//  Others:         NONE
//*******************************************************************************
int gpio_get_level(const char *port, char *level)
{
    int ret = 0;
    int fd;
    char value_path[255] = {'\0'};

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0)
    {
        // dbg_perror("open gpio value");
        return -1;
    }

    ret = read(fd, level, 1);
    if (ret < 1)
    {
        // dbg_perror("read value back");
        close(fd);
        return -1;
    }
    close(fd);
    return ret;
}

//******************************************************************************
//  Function:       void get_input_status(void)
//  Description:    Get input sensor status by reading the GPIOs
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//******************************************************************************
uint32_t get_input_status(const DDSConfig &config)
{
    int i;
    int ret;
    uint32_t currentvalue = 0;

    // read back level '0': low; '1': high
    char clevel = 0;
    currentvalue = 0;
    for (i = 0; i < MAX_INPUT_PORT; i++)
    {
        clevel = '0';
        ret = gpio_get_level(gpio_ports[i], &clevel);
        if (ret < 0)
        {
            continue;
        }
        if (config.invert[i] == 0)
        {
            if (clevel == '0') // physical ON
            {
                set_bit(&currentvalue, i);
            }
            else if (clevel == '1') // physical OFF
            {
                clear_bit(&currentvalue, i);
            }
        }
        else
        {
            if (clevel == '0') // physical ON
            {
                clear_bit(&currentvalue, i);
            }
            else if (clevel == '1') // physical OFF
            {
                set_bit(&currentvalue, i);
            }
        }
    }
    return currentvalue;
}

// Convert 32-bit value to binary string
std::string bits_to_string(uint32_t value)
{
    std::string s;
    s.reserve(32);
    for (int i = 31; i >= 0; --i)
    { // MSB first
        s += (value & (1 << i)) ? '1' : '0';
    }
    return s;
}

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
        config.pub_participant = row[8] ? row[8] : "PublisherParticipant";
        // config.pub_default_payload = row[10] ? row[10] : "0";
        config.pub_publish_rate = atoi(row[11]);
        config.transport = row[12] ? row[12] : "RTPS_UDP";

        ACE_DEBUG((LM_DEBUG, "Loaded config: ID=%d, Topic=%s, Participant=%s\n",
                   config.id, config.topic.c_str(), config.pub_participant.c_str()));
    }
    else
    {
        ACE_DEBUG((LM_DEBUG, "No enabled configuration found\n"));
        config.enable = false;
    }

    mysql_free_result(result);

    config.mapping_mask = 0;

    if (mysql_query(conn, "SELECT invert, pair FROM input LIMIT 12;") == 0)
    { // Success
        result = mysql_store_result(conn);
        if (result)
        {
            int i = 0;
            while ((row = mysql_fetch_row(result)))
            {
                config.invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0;
                // fetch mapping
                if (row[1] != NULL && atoi(row[1]) == 1)
                {
                    set_bit(&config.mapping_mask, i); // set the i-th bit
                }
                i++;
                if (i > 11)
                    break;
            }
            mysql_free_result(result);
        }
    }

    mysql_close(conn);
    return config;
}


int ACE_TMAIN(int argc, ACE_TCHAR* argv[])
{
    try {
        DDSConfig config = loadConfigFromDB();
        if (!config.enable)
        {
            ACE_DEBUG((LM_DEBUG, "Publisher is disabled, exiting\n"));
            return 0;
        }
        
        ACE_DEBUG((LM_DEBUG, "\n=== Starting DDS Publisher ===\n"));   
        // Initialize DomainParticipantFactory
        DDS::DomainParticipantFactory_var dpf =
            TheParticipantFactoryWithArgs(argc, argv);
        
        // Configure participant QoS with a name using property policy
        DDS::DomainParticipantQos participant_qos;
        dpf->get_default_participant_qos(participant_qos);
        
        // Set the participant name using property (OpenDDS 3.30.0 style)
        DDS::PropertySeq& properties = participant_qos.property.value;
        properties.length(properties.length() + 1);
        properties[properties.length() - 1].name = CORBA::string_dup("dds.participant.name");
        // properties[properties.length() - 1].value = CORBA::string_dup("PublisherParticipant");
        properties[properties.length() - 1].value = CORBA::string_dup(config.pub_participant.c_str());
        properties[properties.length() - 1].propagate = true;
        
        // Create DomainParticipant with fixed domain ID and custom QoS
        DDS::DomainParticipant_var participant =
          dpf->create_participant(config.domain_id,
                                  participant_qos,
                                  0,
                                  OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!participant) {
            ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_participant on domain %d failed!\n"), config.domain_id),
                           1);
        }
        
        //ACE_DEBUG((LM_DEBUG,
        //           ACE_TEXT("Created participant 'PublisherParticipant' on fixed domain ID: %d\n"), config.domain_id));
        ACE_DEBUG((LM_DEBUG, ACE_TEXT("Created participant '%s' on fixed domain ID: %d\n"), 
                        config.pub_participant.c_str(), config.domain_id));              
        
        // Register TypeSupport (Messenger::Message)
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
          participant->create_topic(config.topic.c_str(),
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
        
        // Create Publisher
        DDS::Publisher_var publisher =
          participant->create_publisher(PUBLISHER_QOS_DEFAULT,
                                        0,
                                        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!publisher) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_publisher failed!\n")),
                           1);
        }
        
        // Create DataWriter
        DDS::DataWriter_var writer =
          publisher->create_datawriter(topic,
                                       DATAWRITER_QOS_DEFAULT,
                                       0,
                                       OpenDDS::DCPS::DEFAULT_STATUS_MASK);
        
        if (!writer) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" create_datawriter failed!\n")),
                           1);
        }
        
        Messenger::MessageDataWriter_var message_writer =
          Messenger::MessageDataWriter::_narrow(writer);
        
        if (!message_writer) {
          ACE_ERROR_RETURN((LM_ERROR,
                            ACE_TEXT("ERROR: %N:%l: main() -")
                            ACE_TEXT(" _narrow failed!\n")),
                           1);
        }
        
        // Block until Subscriber is available
        DDS::StatusCondition_var condition = writer->get_statuscondition();
        condition->set_enabled_statuses(DDS::PUBLICATION_MATCHED_STATUS);
        
        DDS::WaitSet_var ws = new DDS::WaitSet;
        ws->attach_condition(condition);
        
        ACE_DEBUG((LM_DEBUG,
                   ACE_TEXT("Block until subscriber is available on domain %d\n"), DOMAIN_ID));
        
        while (true) {
            DDS::PublicationMatchedStatus matches;
            if (writer->get_publication_matched_status(matches) != ::DDS::RETCODE_OK) {
              ACE_ERROR_RETURN((LM_ERROR,
                                ACE_TEXT("ERROR: %N:%l: main() -")
                                ACE_TEXT(" get_publication_matched_status failed!\n")),
                               1);
            }
            
            if (matches.current_count >= 1) {
              break;
            }
        }
        
        ACE_DEBUG((LM_DEBUG,
                   ACE_TEXT("Subscriber is available on domain %d\n"), DOMAIN_ID));
        
        ws->detach_condition(condition);
        
        // Calculate sleep duration based on publish rate (Hz)
        // sleep_duration = 1.0 / pub_publish_rate (seconds)
        ACE_Time_Value sleep_duration(0, static_cast<long>(1000000.0 / config.pub_publish_rate));
        
        // Write samples continuously
        Messenger::Message message;
        message.from = CORBA::string_dup(config.pub_participant.c_str());
        message.subject = CORBA::string_dup(config.topic.c_str());
        message.count      = 0;
        
        ACE_DEBUG((LM_DEBUG,
                   ACE_TEXT("Starting to publish messages continuously on domain %d. Press Ctrl+C to stop.\n"), DOMAIN_ID));
        
        while (true) {
            uint32_t port_status = get_input_status(config);
            message.subject_id = port_status;
            
            std::string state_str = bits_to_string(port_status);        // e.g., "101100101011"
            std::string mask_str = bits_to_string(config.mapping_mask); // e.g., "111111000000"
            std::string combined = state_str + "|" + mask_str;
            
            // Assign to message.text (CORBA string)
            message.text = CORBA::string_dup(combined.c_str());
            
            DDS::ReturnCode_t error = message_writer->write(message, DDS::HANDLE_NIL);
            
            if (error != DDS::RETCODE_OK) {
              ACE_ERROR((LM_ERROR,
                         ACE_TEXT("ERROR: %N:%l: main() -")
                         ACE_TEXT(" write returned %d!\n"), error));
            } else {
              ACE_DEBUG((LM_DEBUG,
                         ACE_TEXT("[PublisherParticipant] Published message %d: subject_id=%d, from=%s, subject=%s\n"),
                         message.count, message.subject_id, message.from.in(), message.subject.in()));
            }
            
            ++message.count;
            
            ACE_OS::sleep(sleep_duration);
        }
    } catch (const CORBA::Exception& e) {
        e._tao_print_exception("Exception caught in main():");
        return 1;
    }

    return 0;
}