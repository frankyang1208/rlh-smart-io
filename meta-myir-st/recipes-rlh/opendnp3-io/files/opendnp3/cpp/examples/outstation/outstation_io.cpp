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

//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
#define INPUT_1     (64)     //PE0    
#define INPUT_2     (63)     //PD15 
#define INPUT_3     (130)    //PI2
#define INPUT_4     (45)     //PC13  
#define OUTPUT_1    (74)     //PE10 
#define OUTPUT_2    (62)     //PD14
#define OUTPUT_3    (103)    //PG7 
#define OUTPUT_4    (75)     //PE11 
//LED PORT DEFINED  
#define LED_1       (116)   //PH4
#define LED_2       (135)   //PI7 
#define LED_3       (50)    //PD2 
#define LED_4       (40)    //PC8
#define LED_5       (60)    //PD12
#define LED_6       (72)    //PE8
#define LED_7       (128)   //PI0
#define LED_8       (108)   //PG12
#define ALARM_PORT  (73)    //PE9
#define SYSTEM_LED  (124)   //PH12
                    
#define INPUT_1S     "PE0" 
#define INPUT_2S     "PD15"
#define INPUT_3S     "PI2"
#define INPUT_4S     "PC13" 
#define OUTPUT_1S    "PE10"
#define OUTPUT_2S    "PD14"
#define OUTPUT_3S    "PG7" 
#define OUTPUT_4S    "PE11" 
//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PI7"  
#define LED_3S      "PD2"  
#define LED_4S      "PC8"
#define LED_5S      "PD12"
#define LED_6S      "PE8"
#define LED_7S      "PI0"
#define LED_8S      "PG12"
#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

const char *gpio_io_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S};
const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};


struct State
{
    uint32_t count = 0;
    double value = 0;
    std::array<bool, 8> binary = {false};  // Array to hold the states of 8 binary channels
    std::array<DoubleBit, 8> dbit = {DoubleBit::DETERMINED_OFF};  // For double-bit if needed
    uint8_t octetStringValue = 1;
};


void          set_bit(unsigned char *a, int i);
void          clear_bit(unsigned char *a, int i);
bool          is_bit_set(int number, int bit_position);
int           gpio_get_level(const char *port, char *level);
unsigned char get_io_status(void);
int           gpio_set_level(const char *port, int level);
void          write_connection_state_to_db(bool state);
//void          AddUpdates(UpdateBuilder& builder, State& state);
void          fetch_input_invert(void);

int input_invert[4]        = {0}; // Initialize all to 0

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

std::pair<DNPParameters,bool> check_dnp_updated(const DNPParameters& pre);
DatabaseConfig ConfigureDatabase(const DNPParameters& pre);

auto app = DefaultOutstationApplication::Create();

bool is_bit_set(int number, int bit_position) {
    return (number & (1 << bit_position)) != 0;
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
void set_bit(unsigned char *a, int i)
{
    *a |= (1<<i);
}


void clear_bit(unsigned char *a, int i)
{   
    *a &= (~(1<<i));    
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

    sprintf(value_path, "/sys/class/gpio/%s/value", port);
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
    sprintf(value_path, "/sys/class/gpio/%s/value", port);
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
unsigned char get_io_status(void)
{
    int  i;
    int  ret;
    unsigned char currentvalue = 0;
    // read back level '0': low; '1': high
    char clevel = 0;
    currentvalue = 0;
    for (i=0; i<4; i++) 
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
    
    for (i=4; i<8; i++) 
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

    // Initialize 8 binary inputs by inserting them into the map, the last 4 bits is for output
    for (size_t i = 0; i < 4; ++i)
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

    for (size_t i = 0; i < 4; ++i)
    {
        config.binary_output_status[i].clazz = PointClass::Class1;
        config.binary_output_status[i].svariation = StaticBinaryOutputStatusVariation::Group10Var2;
        config.binary_output_status[i].evariation = EventBinaryOutputStatusVariation::Group11Var2;
    }

    return config;
}

//***************************************************************************
//  Function:
// 	  void check_dnp_updated(MYSQL mysql)
//  Summary:	check recent dhp parameter changed
//  Description: None	
//  PreCondition: None
//  parameters: None
//  Remarks:  check and update DNP parameters from MySQL
// ************************************************************************
std::pair<DNPParameters,bool> check_dnp_updated(const DNPParameters& pre)
{
	MYSQL     mysql;
	MYSQL_RES *res;
    MYSQL_ROW row;
    
    int            dnp_changed   = 0;
    bool           para_changed = false;
    static time_t  checkstart   = 0;
    static bool    firsttime    = true;
    static DNPParameters db_parameters{false, 20000, false, 2, 3, 0, 0, 0, 5000, false};
                        
    if (time(NULL) - checkstart > 2  || firsttime == true)
    {        
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
	    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
	    {
	       mysql_close(&mysql);  //close mysql connection
           return std::make_pair(db_parameters, false);  // Return valid struct and true
	    }
         
	    mysql_query(&mysql, "use smart_db;"); 
        
        if (mysql_query(&mysql, "select dnp from updated;") == 0) 
        { 
            res = mysql_store_result(&mysql);
            row = mysql_fetch_row(res);
            if (row[0] != NULL) 
            {
                dnp_changed = atoi(row[0]);
            }
            mysql_free_result(res);
        }
         
        if (dnp_changed == 1 || firsttime == true) 
        {
		    mysql_query(&mysql, "UPDATE updated set dnp=0;");
            if (mysql_query(&mysql, "select * from dnp;") == 0) 
	  	    { //sucess return 0
		    	res = mysql_store_result(&mysql);
		    	if (res != NULL)
		    	{
		    	    row = mysql_fetch_row(res);
		    	    if (row[0] != NULL) {
		    	    	db_parameters.enable = atoi(row[0]);
		    	    }
		    	    if (row[1] != NULL) {
		    	    	db_parameters.port = atoi(row[1]);
		    	    }
		    	    if (row[2] != NULL) {
		    	    	db_parameters.local_addr = atoi(row[2]);
		    	    }
		    	    if (row[3] != NULL) {
		    	    	db_parameters.remote_addr = atoi(row[3]);
		    	    }
		    	    if (row[4] != NULL) {
		    	    	db_parameters.response_timeout = atoi(row[4]);
		    	    }
		            if (row[5] != NULL) {
		            	db_parameters.bi_class = atoi(row[5]);
		            }
		            if (row[6] != NULL) {
		            	db_parameters.unsolicited = atoi(row[6]);
		            }
		            //if (row[7] != NULL) {
		            //	db_parameters.time_sync = atoi(row[7]);
		            //}
                    if (row[8] != NULL) {
		            	db_parameters.bi_static_type = atoi(row[8]);
		            }
                    if (row[9] != NULL) {
		            	db_parameters.bi_event_type = atoi(row[9]);
		            }
                    if (row[10] != NULL) {
		            	db_parameters.tls_tcp = atoi(row[10]);
		            }
		            mysql_free_result(res);
		        }
		    }
        }
        mysql_close(&mysql);  //close mysql connection
        
        checkstart = time(NULL);
        firsttime  = false;
        if (db_parameters != pre) 
            para_changed = true;        
        else 
            para_changed = false;
    }
    else 
    {
        para_changed = false;    
    }
    return std::make_pair(db_parameters, para_changed);  // Return valid struct and true
}

void fetch_input_invert(void) 
{
    MYSQL     mysql;
	MYSQL_RES *res;
    MYSQL_ROW row;
    static time_t  checkstart   = 0;
    
    if (time(NULL) - checkstart > 3)
    {        
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
	    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
	    {
	       mysql_close(&mysql);  //close mysql connection
	    }
         
	    mysql_query(&mysql, "use smart_db;"); 
        if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 4;") == 0) { // Success
            res = mysql_store_result(&mysql);
            if (res) {
                int i=0;
                while ((row = mysql_fetch_row(res))) { 
                    input_invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                    i++;
                    if (i > 3)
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
            gpio_set_level(gpio_led_s[index+4], 1) ;  //setup Channel LED
            gpio_set_level(gpio_io_s[index+4], 1) ;  //setup Relay
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched ON by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            sprintf(query, "UPDATE output SET status=1 WHERE id=%d",index);
            mysql_query(&mysql, query);
            mysql_query(&mysql, "UPDATE updated SET status=1;");
        }
        else if (command.opType ==  OperationType::LATCH_OFF)
        {
            binary_outputs[index] = false;
            gpio_set_level(gpio_led_s[index+4], 0) ;  //setup Channel LED
            gpio_set_level(gpio_io_s[index+4], 0) ;  //setup Relay
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched OFF by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            sprintf(query, "UPDATE output SET status=0 WHERE id=%d",index);
            mysql_query(&mysql, query);
            mysql_query(&mysql, "UPDATE updated SET status=1;");
        }
        else if (command.opType ==  OperationType::PULSE_ON)
        {
            HandlePulse(index, true, command.onTimeMS);
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was pulsed On by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
        }
        else if (command.opType ==  OperationType::PULSE_OFF)
        {
            HandlePulse(index, false, command.offTimeMS);
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was pulsed Off by DNP3 Master');", index+1);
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
            
            if (mysql_query(&mysql, "SELECT status FROM output;") == 0)
            {
                res = mysql_store_result(&mysql);
                if (res)
                {
                    size_t i = 0;
                    while ((row = mysql_fetch_row(res)) && i < binary_outputs.size())
                    {
                        binary_outputs[i] = (row[0] != NULL) ? (atoi(row[0]) != 0) : false;
                        i++;
                        if (i>3) break;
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
        
        gpio_set_level(gpio_led_s[index+4], state) ;  //setup Channel LED
        gpio_set_level(gpio_io_s[index+4], state) ;  //setup Relay
        
        std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
        
        binary_outputs[index] = !state;
        gpio_set_level(gpio_led_s[index+4], !state) ;  //setup Channel LED
        gpio_set_level(gpio_io_s[index+4], !state) ;  //setup Relay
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

void write_connection_state_to_db(bool state)
{
	MYSQL     mysql;
    
    char query[200];
	mysql_init(&mysql); 
	if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
	{
	   mysql_close(&mysql);  //close mysql connection
       return;  // Return valid struct and true
	}
     
	mysql_query(&mysql, "use smart_db;");
    sprintf(query,"UPDATE dnp SET connection=%d", state);    
    mysql_query(&mysql,query);
    mysql_close(&mysql);  //close mysql connection
}


//oid AddUpdates(UpdateBuilder& builder, State& state)
//{
//    unsigned char io_status = get_io_status();
//    for (size_t i = 0; i < 8; ++i)
//    {
//        state.binary[i] = (io_status & (1 << i)) != 0;  // Set binary state based on bit position
//        builder.Update(Binary(state.binary[i], Flags(0x01), app->Now()), i);  // 'i' is the index of the binary input
//    }
//}

int main()
{
    bool cur_master_connected = false, pre_master_connected = true;
    // Initialize struct with designated initializers
    
    DNPParameters pre_params{false, 20000, false, 2, 3, 0, 0, 0, 5000, false};
    std::pair<DNPParameters,bool> db_result;
    
    State state;
    
    unsigned char pre_io_status=0xf0, cur_io_status=0xf0;
    
    db_result =  check_dnp_updated(pre_params);
    pre_params = db_result.first;
    
    auto channelListener = std::make_shared<CustomChannelListener>();
    
    // Number of binary outputs
    const size_t num_binary_outputs = 4;
    // Create a custom command handler
    auto commandHandler = std::make_shared<CustomCommandHandler>(num_binary_outputs);
    
    while (true)
    {
        if (db_result.first.enable)
        {
            const auto logLevels = levels::NORMAL | levels::ALL_COMMS;
            
            DNP3Manager manager(1, ConsoleLogger::Create());
            
            // Create a TCP server (listener)
            auto channel = std::shared_ptr<IChannel>(nullptr);
            if (!db_result.first.tls_tcp)
            {
                try
                {
                    channel = manager.AddTCPServer("server", 
                                                   logLevels, 
                                                   ServerAcceptMode::CloseExisting, 
                                                   IPEndpoint("0.0.0.0", db_result.first.port),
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
                                                   IPEndpoint("0.0.0.0", db_result.first.port),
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
            OutstationStackConfig stackConfig(ConfigureDatabase(db_result.first));
            
            // Configure the event buffer size for binary input events
            // If you want a dedicated event buffer for binary inputs, use BinaryOnly with desired size
            //You can also use EventBufferConfig::AllTypes() if you have multiple event types (e.g., analog, counters, etc.), but since you are using binary inputs, BinaryOnly() might be sufficient.

            //stackConfig.outstation.eventBufferConfig = EventBufferConfig(100,0,0,0,0,0,0,0);
            stackConfig.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
            
            if (db_result.first.unsolicited) {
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
            stackConfig.link.LocalAddr = db_result.first.local_addr;
            stackConfig.link.RemoteAddr = db_result.first.remote_addr;
            stackConfig.link.KeepAliveTimeout = TimeDuration::Max();
            stackConfig.link.Timeout = TimeDuration::Milliseconds(db_result.first.response_timeout);
            
            stackConfig.outstation.params.selectTimeout = TimeDuration::Seconds(5);
            
            // Create the outstation, Link the custom command handler to the outstation
            auto outstation = channel->AddOutstation(
                "outstation",
                commandHandler,
                app,
                stackConfig
            );                                             

            outstation->Enable();
            
            while (true)
            {
                fetch_input_invert();
                cur_io_status = get_io_status();
                if (cur_io_status != pre_io_status) {
                    UpdateBuilder builder;
                    if ((cur_io_status & 0x0F) != (pre_io_status & 0x0F)) {
                        
                        for (size_t i = 0; i < 4; ++i)
                        {
                            state.binary[i] = (cur_io_status & (1 << i)) != 0;  // Set binary state based on bit position
                            builder.Update(Binary(state.binary[i], Flags(0x80 | state.binary[i]), app->Now()), i, EventMode::Detect);  // 'i' is the index of the binary input
                        }
                    }
                    
                    if (((cur_io_status >> 4) & 0x0F) != ((pre_io_status >> 4) & 0x0F)) {
                        for (size_t i = 0; i < 4; ++i)
                        {
                            state.binary[i+4] = (cur_io_status & (1 << (i+4))) != 0;  // Set binary state based on bit position
                            builder.Update(BinaryOutputStatus(commandHandler->GetBinaryOutputs()[i], Flags(0x80 | state.binary[i+4]), app->Now()), i, EventMode::Force);
                        }
                    }  
                    pre_io_status = cur_io_status;                    
                    outstation->Apply(builder.Build());
                }
                else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Adjust the duration as needed
                }
                
                db_result = check_dnp_updated(pre_params);
                
                if (db_result.second)  //parameters changed, need to reconfigure outstation ans restart
                {
                    pre_params = db_result.first;
                    //cout << "params changed! shutdown outstation!" << endl;
                    break;
                }
                
                if (channelListener->IsMasterConnected())
                {
                    //std::cout << "Master is currently connected!" << std::endl;
                    cur_master_connected = true;
                }
                else
                {
                    //std::cout << "No master connection." << std::endl;
                    cur_master_connected = false;
                }
                if (cur_master_connected != pre_master_connected) 
                {
                    pre_master_connected = cur_master_connected;
                    write_connection_state_to_db(pre_master_connected);
                }
                
                
            }
            
            outstation->Shutdown();
            channel->Shutdown();
            manager.Shutdown(); // Shutdown DNP3Manager
        }
    }

    return 0;
}
