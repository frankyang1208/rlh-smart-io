/*
 * Copyright 2013-2022 Step Function I/O, LLC
 *
 * Licensed to Green Energy Corp (www.greenenergycorp.com) and Step Function I/O
 * LLC (https://stepfunc.io) under one or more contributor license agreements.
 * See the NOTICE file distributed with this work for additional information
 * regarding copyright ownership. Green Energy Corp and Step Function I/O LLC license
 * this file to you under the Apache License, Version 2.0 (the "License"); you
 * may not use this file except in compliance with the License. You may obtain
 * a copy of the License at:
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <opendnp3/ConsoleLogger.h>
#include <opendnp3/DNP3Manager.h>
#include <opendnp3/channel/PrintingChannelListener.h>
#include <opendnp3/logging/LogLevels.h>
#include <opendnp3/outstation/DefaultOutstationApplication.h>
#include <opendnp3/outstation/IUpdateHandler.h>
#include <opendnp3/outstation/SimpleCommandHandler.h>
#include <opendnp3/outstation/UpdateBuilder.h>
#include <opendnp3/outstation/ICommandHandler.h>
#include <opendnp3/outstation/UpdateBuilder.h>
#include <opendnp3/outstation/OutstationStackConfig.h>
#include <opendnp3/app/ControlRelayOutputBlock.h>
#include <opendnp3/outstation/IOutstationApplication.h>
#include <opendnp3/channel/IChannelListener.h>


#include <atomic>
#include <mysql/mysql.h>
#include <thread>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <map>
#include <mutex>
#include <utility>

#include <fstream>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>   
#include <ctype.h>    
#include <fcntl.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <sys/time.h>
#include <curses.h>

using namespace std;
using namespace opendnp3;

// #define INPUT_1       (116)   //PH4
// #define INPUT_2       (135)   //PI7
// #define INPUT_3       (50)    //PD2
// #define INPUT_4       (40)    //PC8
// #define INPUT_5       (60)    //PD12 
// #define INPUT_6       (130)   //PI2
// #define INPUT_7       (45)    //PC13  
// #define INPUT_8       (74)    //PE10 
// #define INPUT_9       (72)    //PE8
// #define INPUT_10      (128)   //PI0
// #define INPUT_11      (108)   //PG12
// #define INPUT_12      (59)    //PD11  new added
// #define OUTPUT_1      (77)    //PE13  new added
// #define OUTPUT_2      (103)   //PG7
// #define OUTPUT_3      (62)    //PD14
// #define OUTPUT_4      (63)    //PD15
// #define OUTPUT_5      (64)    //PE0
// #define OUTPUT_6      (49)    //PD1   new added
// #define OUTPUT_7      (111)   //PG15  new added
// #define OUTPUT_8      (58)    //PD10  new added
// #define OUTPUT_9      (79)    //PE15  new added
// #define OUTPUT_10      (15)    //PA15  new added
// #define OUTPUT_11      (81)    //PF1   new added
// #define OUTPUT_12      (52)    //PD4   new added  

// #define INPUT_1S       (116)   //PH4
// #define INPUT_2S       (135)   //PI7
// #define INPUT_3S       (50)    //PD2
// #define INPUT_4S       (40)    //PC8
// #define INPUT_5S       (60)    //PD12 
// #define INPUT_6S       (130)   //PI2
// #define INPUT_7S       (45)    //PC13  
// #define INPUT_8S       (74)    //PE10 
// #define INPUT_9S       (72)    //PE8
// #define INPUT_10S      (128)   //PI0
// #define INPUT_11S      (108)   //PG12
// #define INPUT_12S      (59)    //PD11  new added
// #define OUTPUT_1S      (77)    //PE13  new added
// #define OUTPUT_2S      (103)   //PG7
// #define OUTPUT_3S      (62)    //PD14
// #define OUTPUT_4S      (63)    //PD15
// #define OUTPUT_5S      (64)    //PE0
// #define OUTPUT_6S      (49)    //PD1   new added
// #define OUTPUT_7S      (111)   //PG15  new added
// #define OUTPUT_8S      (58)    //PD10  new added
// #define OUTPUT_9S      (79)    //PE15  new added
// #define OUTPUT_10S      (15)    //PA15  new added
// #define OUTPUT_11S      (81)    //PF1   new added
// #define OUTPUT_12S      (52)    //PD4   new added 


//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
#define INPUT_1     (64)     //PE0    
#define INPUT_2     (63)     //PD15 
#define INPUT_3     (130)    //PI2
#define INPUT_4     (45)     //PC13  

#define INPUT_5     (64)     //PE0    
#define INPUT_6     (63)     //PD15 
#define INPUT_7     (130)    //PI2
#define INPUT_8     (45)     //PC13  

#define INPUT_9     (64)     //PE0    
#define INPUT_10     (63)     //PD15 
#define INPUT_11     (130)    //PI2
#define INPUT_12     (45)     //PC13  

#define OUTPUT_1    (74)     //PE10 
#define OUTPUT_2    (62)     //PD14
#define OUTPUT_3    (103)    //PG7 
#define OUTPUT_4    (75)     //PE11 

#define OUTPUT_5    (74)     //PE10 
#define OUTPUT_6    (62)     //PD14
#define OUTPUT_7    (103)    //PG7 
#define OUTPUT_8    (75)     //PE11 


#define OUTPUT_9    (74)     //PE10 
#define OUTPUT_10    (62)     //PD14
#define OUTPUT_11    (103)    //PG7 
#define OUTPUT_12    (75)     //PE11 


//LED PORT DEFINED  
#define LED_1       (116)   //PH4
#define LED_2       (135)   //PI7 
#define LED_3       (50)    //PD2 
#define LED_4       (40)    //PC8
#define LED_5       (60)    //PD12
#define LED_6       (72)    //PE8
#define LED_7       (128)   //PI0
#define LED_8       (108)   //PG12

#define LED_9       (116)   //PH4
#define LED_10       (135)   //PI7 
#define LED_11       (50)    //PD2 
#define LED_12       (40)    //PC8
#define LED_13       (60)    //PD12
#define LED_14       (72)    //PE8
#define LED_15       (128)   //PI0
#define LED_16       (108)   //PG12

#define LED_17       (116)   //PH4
#define LED_18       (135)   //PI7 
#define LED_19       (50)    //PD2 
#define LED_20       (40)    //PC8
#define LED_21       (60)    //PD12
#define LED_22       (72)    //PE8
#define LED_23       (128)   //PI0
#define LED_24       (108)   //PG12



#define ALARM_PORT  (73)    //PE9
#define SYSTEM_LED  (124)   //PH12
                    
#define INPUT_1S     "PE0" 
#define INPUT_2S     "PD15"
#define INPUT_3S     "PI2"
#define INPUT_4S     "PC13" 

#define INPUT_5S     "PE0" 
#define INPUT_6S     "PD15"
#define INPUT_7S     "PI2"
#define INPUT_8S     "PC13" 

#define INPUT_9S      "PE0" 
#define INPUT_10S     "PD15"
#define INPUT_11S     "PI2"
#define INPUT_12S     "PC13" 

#define OUTPUT_1S    "PE10"
#define OUTPUT_2S    "PD14"
#define OUTPUT_3S    "PG7" 
#define OUTPUT_4S    "PE11" 

#define OUTPUT_5S    "PE10"
#define OUTPUT_6S    "PD14"
#define OUTPUT_7S    "PG7" 
#define OUTPUT_8S    "PE11" 

#define OUTPUT_9S     "PE10"
#define OUTPUT_10S    "PD14"
#define OUTPUT_11S    "PG7" 
#define OUTPUT_12S    "PE11" 

//LED PORT DEFINED  
#define LED_IN1S      "PH4"
#define LED_IN2S      "PI7"  
#define LED_IN3S      "PD2"  
#define LED_IN4S      "PC8"
            
#define LED_IN5S      "PH4"
#define LED_IN6S      "PI7"  
#define LED_IN7S      "PD2"  
#define LED_IN8S      "PC8"

#define LED_IN9S      "PH4"
#define LED_IN10S     "PI7"  
#define LED_IN11S     "PD2"  
#define LED_IN12S     "PC8"

#define LED_OUT1S     "PD12"
#define LED_OUT2S     "PE8"
#define LED_OUT3S     "PI0"
#define LED_OUT4S     "PG12"

#define LED_OUT5S     "PD12"
#define LED_OUT6S     "PE8"
#define LED_OUT7S     "PI0"
#define LED_OUT8S     "PG12"
               
#define LED_OUT9S      "PD12"
#define LED_OUT10S     "PE8"
#define LED_OUT11S     "PI0"
#define LED_OUT12S     "PG12"

#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

const char *gpio_io_s[24] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S,INPUT_9S,INPUT_10S,INPUT_11S,INPUT_12S,
                           OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S,OUTPUT_9S,OUTPUT_10S,OUTPUT_11S,OUTPUT_12S};
const char *gpio_led_s[24] = {LED_IN1S,LED_IN2S,LED_IN3S,LED_IN4S,LED_IN5S,LED_IN6S,LED_IN7S,LED_IN8S,LED_IN9S,LED_IN10S,LED_IN11S,LED_IN12S,
                            LED_OUT1S,LED_OUT2S,LED_OUT3S,LED_OUT4S,LED_OUT5S,LED_OUT6S,LED_OUT7S,LED_OUT8S,LED_OUT9S,LED_OUT10S,LED_OUT11S,LED_OUT12S};

#define METHOD_DNP   5

struct State
{
    uint32_t count = 0;
    double value = 0;
    std::array<bool, 24> binary = {false};  // Array to hold the states of 24 binary channels
    std::array<DoubleBit, 24> dbit = {DoubleBit::DETERMINED_OFF};  // For double-bit if needed
    uint8_t octetStringValue = 1;
};


void          set_bit(uint32_t *a, int i);
void          clear_bit(uint32_t *a, int i);
bool          is_bit_set(uint32_t number, int bit_position);
int           gpio_get_level(const char *port, char *level);
uint32_t      get_io_status(void);
int           gpio_set_level(const char *port, int level);
//void          AddUpdates(UpdateBuilder& builder, State& state);
void          fetch_input_invert_output_control(void);

int input_invert[12]        = {0}; // Initialize all to 0
int output_control[12]        = {-1}; // Initialize all to -1 (invalid)

struct DNPParameters
{
    bool     enable           = false;
    uint16_t port             = 0;
    bool     tls_tcp          = false;
    uint16_t local_addr       = 0;
    uint16_t remote_addr      = 0;
    uint16_t bi_static_type   = 0;
    uint16_t bi_event_type    = 0;
    uint16_t bi_class         = 0;
    uint16_t response_timeout = 5000;
    bool     unsolicited      = false;
  //bool     changed          = false;
  //bool     time_sync        = false;  
    
     // Overload the == operator
    bool operator==(const DNPParameters& other) const 
    {
        return enable == other.enable && 
               port == other.port && 
               tls_tcp == other.tls_tcp && 
               local_addr == other.local_addr && 
               remote_addr == other.remote_addr && 
               bi_static_type == other.bi_static_type && 
               bi_event_type == other.bi_event_type && 
               bi_class == other.bi_class && 
               response_timeout == other.response_timeout && 
               unsolicited == other.unsolicited;
    }

    // Overload the != operator
    bool operator !=(const DNPParameters& other) const 
    {
        return !(*this == other);
    }
};

TLSConfig tlsConfig(
    "/etc/ssl/dnp/certs/ca.crt",
    "/etc/ssl/dnp/certs/server.crt",
    "/etc/ssl/dnp/certs/server.key"
);

DNPParameters get_dnp_params(void);
DatabaseConfig ConfigureDatabase(const DNPParameters& pre);

auto app = DefaultOutstationApplication::Create();

//****************************************************************************
//  Function:
//       void set_bit(uint32_t *a, int i)
//    void clear_bit(uint32_t *a, int i)
//    char is_set(const uint32_t a, int i)
//  Summary:    Bitwise operation.
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;   // protect range
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}

uint8_t is_set(uint32_t a, int i)
{
    if (i < 0 || i >= 24) return 0;
    return (a >> i) & 1U;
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
    int  ret = 0;
    int  fd;
    char value_path[255] = { '\0' };

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        //dbg_perror("open gpio value");
        return -1;
    }

    ret = read(fd, level, 1);
    if ( ret < 1) {
        //dbg_perror("read value back");
        close(fd);
        return -1;
    }
    close(fd);
    return ret;
}

//****************************************************************************
//  Function:
//      int    gpio_set_level
// 
//  Summary:    set the gpio level         
//  Input:          number        --  gpio number integer value. eg.gpio3_7 = 3*32+7
//                  level         --  set gpio level. 1: high; 0: low. 
//  Output:          
//  Return:         int           --  return the result
//  Others:         NONE
// *************************************************************************
int gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  fd;
    char value_path[255] = { '\0' };
    char value;
    char value_verify;
    //dbg_printf("gpio_set_level\n");
    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        //dbg_perror("open gpio value");
        return -1;
    }
    if(level == 1){
        value = '1';
    }
    else if(level == 0){
        value = '0';
    }

    write(fd, &value, 1);
    if (ret < 0) {
        //dbg_perror("write gpio level");
        return -1;
    }

    close(fd);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        //dbg_perror("open gpio value");
        return -1;
    }

    if (read(fd, &value_verify, 1) < 1) {
        close(fd);
        return -1;
    }

    if ((value - value_verify)!=0) {
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}


//******************************************************************************
//  Function:       void get_io_status(void)
//  Description:    Get input sensor status by reading the GPIOs
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//******************************************************************************
uint32_t get_io_status(void)
{
    int  i;
    int  ret;
    uint32_t currentvalue = 0;
    // read back level '0': low; '1': high
    char clevel = 0;
    currentvalue = 0;
    for (i=0; i<12; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_io_s[i], &clevel);
        if (ret < 0) {
            continue;
        }
        if (input_invert[i] == 0) {
            if(clevel == '0')  // physical ON
            {
                set_bit(&currentvalue, i);
            }
            else if (clevel == '1') //physical OFF
            {
                clear_bit(&currentvalue, i);
            }
        }
        else {
            if(clevel == '0')  // physical ON
            {
                clear_bit(&currentvalue, i);
            }
            else if (clevel == '1') //physical OFF
            {
                set_bit(&currentvalue, i);
            }
        }
    }
    
    for (i=12; i<24; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_io_s[i], &clevel);
        if (ret < 0) {
            continue;
        }
        if(clevel == '1')  // physical ON
        {
            set_bit(&currentvalue, i);
        }
        else if (clevel == '0') //physical OFF
        {
            clear_bit(&currentvalue, i);
        }
    }
    return currentvalue;
}

DatabaseConfig ConfigureDatabase(const DNPParameters& dnp_parameters)
{
    DatabaseConfig config;  // Default constructor initializes everything

    // Initialize 12 binary inputs by inserting them into the map
    for (size_t i = 0; i < 12; ++i)
    {
        config.binary_input[i].svariation = (dnp_parameters.bi_static_type == 0) ? StaticBinaryVariation::Group1Var1 : StaticBinaryVariation::Group1Var2;
        config.binary_input[i].evariation = static_cast<EventBinaryVariation>(dnp_parameters.bi_event_type);
        switch (dnp_parameters.bi_class) {
            case 0:
               config.binary_input[i].clazz = PointClass::Class0; 
               break;
            case 1:
               config.binary_input[i].clazz = PointClass::Class1; 
               break;
            case 2:
               config.binary_input[i].clazz = PointClass::Class2; 
               break;
            case 3:
               config.binary_input[i].clazz = PointClass::Class3; 
               break;
            default:
               config.binary_input[i].clazz = PointClass::Class1; 
               break;
        }
        //config.binary_input[i].clazz = PointClass::Class1;
    }

    for (size_t i = 0; i < 12; ++i)
    {
        config.binary_output_status[i].clazz = PointClass::Class1;
        config.binary_output_status[i].svariation = StaticBinaryOutputStatusVariation::Group10Var2;
        config.binary_output_status[i].evariation = EventBinaryOutputStatusVariation::Group11Var2;
    }

    return config;
}

//***************************************************************************
//  Function:
// 	  void get_dnp_params(MYSQL mysql)
//  Summary:	check recent dhp parameter changed
//  Description: None	
//  PreCondition: None
//  parameters: None
//  Remarks:  check and update DNP parameters from MySQL
// ************************************************************************
DNPParameters get_dnp_params(void)
{
    MYSQL      mysql;
    MYSQL_RES* res;
    MYSQL_ROW  row;

    static DNPParameters db_parameters{false, 20000, false, 2, 3, 0, 0, 0, 5000, false};

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        mysql_close(&mysql);
        return db_parameters;
    }

    mysql_query(&mysql, "USE smart_db;");

    if (mysql_query(&mysql, "SELECT * FROM dnp;") == 0) {
        res = mysql_store_result(&mysql);
        if (res) {
            row = mysql_fetch_row(res);
            if (row) {
                if (row[0]) db_parameters.enable = atoi(row[0]);
                if (row[1]) db_parameters.port = atoi(row[1]);
                if (row[2]) db_parameters.local_addr = atoi(row[2]);
                if (row[3]) db_parameters.remote_addr = atoi(row[3]);
                if (row[4]) db_parameters.response_timeout = atoi(row[4]);
                if (row[5]) db_parameters.bi_class = atoi(row[5]);
                if (row[6]) db_parameters.unsolicited = atoi(row[6]);
                if (row[8]) db_parameters.bi_static_type = atoi(row[8]);
                if (row[9]) db_parameters.bi_event_type = atoi(row[9]);
                if (row[10]) db_parameters.tls_tcp = atoi(row[10]);
            }
            mysql_free_result(res);
        }
    }

    mysql_close(&mysql);
    return db_parameters;
}


void fetch_input_invert_output_control(void) 
{
    MYSQL     mysql;
	MYSQL_RES *res;
    MYSQL_ROW row;
    static time_t  checkstart   = 0;
    
    if (time(NULL) - checkstart > 3)
    {        
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
	    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
	    {
	       mysql_close(&mysql);  //close mysql connection
           return;
	    }
         
        if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 12;") == 0) { // Success
            res = mysql_store_result(&mysql);
            if (res) {
                int i=0;
                while ((row = mysql_fetch_row(res))) { 
                    input_invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                    i++;
                    if (i > 11)
                        break;
                }
                mysql_free_result(res);
            }
        } 
        
        if (mysql_query(&mysql, "SELECT control FROM output LIMIT 12;") == 0) { // Success
            res = mysql_store_result(&mysql);
            if (res) {
                int i=0;
                while ((row = mysql_fetch_row(res))) { 
                    output_control[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                    i++;
                    if (i > 11)
                        break;
                }
                mysql_free_result(res);
            }
        }
        
        mysql_close(&mysql);  //close mysql connection
        checkstart = time(NULL); 
    }        
}

// Define a custom command handler for binary outputs
class CustomCommandHandler : public SimpleCommandHandler
{
public:
    explicit CustomCommandHandler(size_t num_outputs)
        : SimpleCommandHandler(CommandStatus::SUCCESS),  // Pass the CommandStatus to the base class constructor
          binary_outputs(num_outputs, false)              // Initialize binary outputs as OFF
    {
    }

    // Override for ControlRelayOutputBlock
    CommandStatus Select(const ControlRelayOutputBlock& command, uint16_t index) override
    {
        if (index >= binary_outputs.size())
        {
            return CommandStatus::OUT_OF_RANGE; // Index out of range
        }
        return CommandStatus::SUCCESS;
    }

    CommandStatus Operate(const ControlRelayOutputBlock& command, 
                          uint16_t index, 
                          IUpdateHandler& handler,
                          OperateType opType) override
    {
        MYSQL  mysql;
        
        if (index >= binary_outputs.size())
        {
            return CommandStatus::OUT_OF_RANGE; // Index out of range
        }
        
        if (output_control[index] != METHOD_DNP)
        {
            return CommandStatus::NOT_SUPPORTED; // Unsupported command
        }
        
        // Lock the mutex to ensure thread-safe access to binary_outputs
        std::lock_guard<std::mutex> lock(mutex);
        
        mysql_init(&mysql); 
	    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
	    {
	       mysql_close(&mysql);  //close mysql connection
           return CommandStatus::NOT_SUPPORTED; // Unsupported command
	    }
         
	    mysql_query(&mysql, "use smart_db;"); 
        
        char query[200];
        
        // Handle commands
        if (command.opType ==  OperationType::LATCH_ON)
        {
            binary_outputs[index] = true;
            gpio_set_level(gpio_led_s[index + 12], 1) ;  //setup Channel LED
            gpio_set_level(gpio_io_s[index + 12], 1) ;  //setup Relay
            snprintf(query, sizeof(query),  "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched ON by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            snprintf(query, sizeof(query),  "UPDATE output SET status=1 WHERE id=%d",index);
            mysql_query(&mysql, query);
            mysql_query(&mysql, "UPDATE updated SET status=1;");
        }
        else if (command.opType ==  OperationType::LATCH_OFF)
        {
            binary_outputs[index] = false;
            gpio_set_level(gpio_led_s[index + 12], 0) ;  //setup Channel LED
            gpio_set_level(gpio_io_s[index + 12], 0) ;  //setup Relay
            snprintf(query, sizeof(query),  "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched OFF by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            snprintf(query, sizeof(query),  "UPDATE output SET status=0 WHERE id=%d",index);
            mysql_query(&mysql, query);
            mysql_query(&mysql, "UPDATE updated SET status=1;");
        }
        else if (command.opType ==  OperationType::PULSE_ON)
        {
            HandlePulse(index, true, command.onTimeMS);
            snprintf(query, sizeof(query),  "INSERT INTO event_log (log_text) VALUES ('Relay %d was pulsed On by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
        }
        else if (command.opType ==  OperationType::PULSE_OFF)
        {
            HandlePulse(index, false, command.offTimeMS);
            snprintf(query, sizeof(query),  "INSERT INTO event_log (log_text) VALUES ('Relay %d was pulsed Off by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
        }
        else
        {
            mysql_close(&mysql);  //close mysql connection
            return CommandStatus::NOT_SUPPORTED; // Unsupported command
        }
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
        mysql_close(&mysql);
        
        return CommandStatus::SUCCESS;
    }

    // Provide access to binary outputs
    const vector<bool>& GetBinaryOutputs() const
    {
        std::lock_guard<std::mutex> lock(mutex);  // Ensure thread safety
        if (firsttime)
        {
            MYSQL mysql;
            MYSQL_RES* res;
            MYSQL_ROW row;
            mysql_init(&mysql);
            if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
            {
                mysql_close(&mysql);
                return binary_outputs;  // Return current state if DB connection fails
            } 
            
            if (mysql_query(&mysql, "SELECT status FROM output LIMIT 12;") == 0)
            {
                res = mysql_store_result(&mysql);
                if (res)
                {
                    size_t i = 0;
                    while ((row = mysql_fetch_row(res)) && i < binary_outputs.size())
                    {
                        binary_outputs[i] = (row[0] != NULL) ? (atoi(row[0]) != 0) : false;
                        i++;
                        if (i>11) break;
                    }
                    mysql_free_result(res);
                }
            }
    
            mysql_close(&mysql);                
            firsttime = false;  // Mark as initialized  
        }
        return binary_outputs;
    }

private:
    mutable vector<bool> binary_outputs;
    mutable std::mutex mutex; // Mutex to ensure thread-safe access
    mutable bool firsttime = true;  // **Define `firsttime` properly**

    void HandlePulse(uint16_t index, bool state, uint32_t duration_ms)
    {
        // Set the state and schedule a reset after the pulse duration
        binary_outputs[index] = state;
        
        gpio_set_level(gpio_led_s[index + 12], state) ;  //setup Channel LED
        gpio_set_level(gpio_io_s[index + 12], state) ;  //setup Relay
        
        std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
        
        binary_outputs[index] = !state;
        gpio_set_level(gpio_led_s[index + 12], !state) ;  //setup Channel LED
        gpio_set_level(gpio_io_s[index + 12], !state) ;  //setup Relay
    }
};

class CustomChannelListener : public opendnp3::IChannelListener
{
public:
    CustomChannelListener() : isMasterConnected(false) {}

    void OnStateChange(opendnp3::ChannelState state) override
    {
        if (state == opendnp3::ChannelState::OPEN)
        {
            isMasterConnected.store(true);
        }
        else
        {
            isMasterConnected.store(false);
        }
    }

    bool IsMasterConnected() const
    {
        return isMasterConnected.load();
    }

private:
    std::atomic<bool> isMasterConnected;
};


int main()
{
    bool cur_master_connected = false, pre_master_connected = true;
    // Initialize struct with designated initializers
    
    DNPParameters dnp_params{false, 20000, false, 2, 3, 0, 0, 0, 5000, false};
    
    State state;
    
    uint32_t pre_io_status=0x00fff000, cur_io_status=0x00fff000;
    
    dnp_params =  get_dnp_params();
    
    auto channelListener = std::make_shared<CustomChannelListener>();
    
    // Number of binary outputs
    const size_t num_binary_outputs = 12;
    // Create a custom command handler
    auto commandHandler = std::make_shared<CustomCommandHandler>(num_binary_outputs);
    
    while (true)
    {
        const auto logLevels = levels::NORMAL | levels::ALL_COMMS;
        
        DNP3Manager manager(1, ConsoleLogger::Create());
        
        // Create a TCP server (listener)
        auto channel = std::shared_ptr<IChannel>(nullptr);
        if (!dnp_params.tls_tcp)
        {
            try
            {
                channel = manager.AddTCPServer("server", 
                                               logLevels, 
                                               ServerAcceptMode::CloseExisting, 
                                               IPEndpoint("0.0.0.0", dnp_params.port),
                                               channelListener
                                               );
            }
            catch(const std::exception& e)
            {
                break;
            }
        }
        else 
        {
            try
            {
                channel = manager.AddTLSServer("tlsserver", 
                                               logLevels, 
                                               ServerAcceptMode::CloseExisting, 
                                               IPEndpoint("0.0.0.0", dnp_params.port),
                                               tlsConfig,
                                               channelListener
                                               );
            }
            catch(const std::exception& e)
            {
                break;
            }    
        }
        
        // The main object for a outstation. The defaults are useable,
        // but understanding the options are important.
        OutstationStackConfig stackConfig(ConfigureDatabase(dnp_params));
        
        // Configure the event buffer size for binary input events
        // If you want a dedicated event buffer for binary inputs, use BinaryOnly with desired size
        //You can also use EventBufferConfig::AllTypes() if you have multiple event types (e.g., analog, counters, etc.), but since you are using binary inputs, BinaryOnly() might be sufficient.

        //stackConfig.outstation.eventBufferConfig = EventBufferConfig(100,0,0,0,0,0,0,0);
        stackConfig.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
        
        if (dnp_params.unsolicited) {
            stackConfig.outstation.params.allowUnsolicited = true;
            stackConfig.outstation.params.unsolClassMask = ClassField::AllEventClasses();
            stackConfig.outstation.params.typesAllowedInClass0 = StaticTypeBitField::AllTypes();
            stackConfig.outstation.params.unsolConfirmTimeout = TimeDuration::Seconds(10);
            stackConfig.outstation.params.numUnsolRetries = NumRetries::Infinite();
        }
        else {
            stackConfig.outstation.params.allowUnsolicited = false;    
        }
        
        // You can override the default link layer settings here
        // in this example we've changed the default link layer addressing
        stackConfig.link.LocalAddr = dnp_params.local_addr;
        stackConfig.link.RemoteAddr = dnp_params.remote_addr;
        stackConfig.link.KeepAliveTimeout = TimeDuration::Max();
        stackConfig.link.Timeout = TimeDuration::Milliseconds(dnp_params.response_timeout);
        
        stackConfig.outstation.params.selectTimeout = TimeDuration::Seconds(5);
        
        // Create the outstation, Link the custom command handler to the outstation
        auto outstation = channel->AddOutstation(
            "outstation",
            commandHandler,
            app,
            stackConfig
        );                                             

        outstation->Enable();
        
        using Clock = std::chrono::steady_clock;
        auto last_master_check = Clock::now();
        
        while (true)
        {
            auto loop_start = Clock::now();
            fetch_input_invert_output_control();
            cur_io_status = get_io_status();
            if (cur_io_status != pre_io_status) {
                UpdateBuilder builder;
                if ((cur_io_status & 0x00000FFF) != (pre_io_status & 0x00000FFF)) {
                    
                    for (size_t i = 0; i < 12; ++i)
                    {
                        state.binary[i] = (cur_io_status & (1 << i)) != 0;  // Set binary state based on bit position
                        builder.Update(Binary(state.binary[i], Flags(0x01), app->Now()), i, EventMode::Detect);  // 'i' is the index of the binary input
                    }
                }
                
                if (((cur_io_status >> 12) & 0x0FFF) != ((pre_io_status >> 12) & 0x0FFF)) {
                    for (size_t i = 0; i < 12; ++i)
                    {
                        state.binary[i+12] = (cur_io_status & (1 << (i+12))) != 0;  // Set binary state based on bit position
                        //builder.Update(BinaryOutputStatus(commandHandler->GetBinaryOutputs()[i], Flags(0x01), app->Now()), i, EventMode::Detect);
                        builder.Update(BinaryOutputStatus(state.binary[i+12], Flags(0x01), app->Now()), i, EventMode::Detect);

                    }
                }  
                pre_io_status = cur_io_status;                    
                outstation->Apply(builder.Build());
            }
            
            std::this_thread::sleep_until(loop_start + std::chrono::milliseconds(300));
        }
        
        outstation->Shutdown();
        channel->Shutdown();
        manager.Shutdown(); // Shutdown DNP3Manager
    }

    return 0;
}
