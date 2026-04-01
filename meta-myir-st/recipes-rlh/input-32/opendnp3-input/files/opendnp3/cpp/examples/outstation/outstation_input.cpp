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
// #define INPUT_13      (77)    //PE13  new added
// #define INPUT_14      (103)   //PG7
// #define INPUT_15      (62)    //PD14
// #define INPUT_16      (63)    //PD15
// #define INPUT_17      (64)    //PE0
// #define INPUT_18      (49)    //PD1   new added
// #define INPUT_19      (111)   //PG15  new added
// #define INPUT_20      (58)    //PD10  new added
// #define INPUT_21      (79)    //PE15  new added
// #define INPUT_22      (15)    //PA15  new added
// #define INPUT_23      (81)    //PF1   new added
// #define INPUT_24      (52)    //PD4   new added  
// 
// #define INPUT_1S       "PH4"
// #define INPUT_2S       "PI7"
// #define INPUT_3S       "PD2"
// #define INPUT_4S       "PC8"
// #define INPUT_5S       "PD12" 
// #define INPUT_6S       "PI2"
// #define INPUT_7S       "PC13"  
// #define INPUT_8S       "PE10" 
// #define INPUT_9S       "PE8"
// #define INPUT_10S      "PI0"
// #define INPUT_11S      "PG12"
// #define INPUT_12S      "PD11"  //  new added
// #define INPUT_13S      "PE13"  //  new added
// #define INPUT_14S      "PG7"
// #define INPUT_15S      "PD14"
// #define INPUT_16S      "PD15"
// #define INPUT_17S      "PE0"
// #define INPUT_18S      "PD1"   // new added
// #define INPUT_19S      "PG15"  // new added
// #define INPUT_20S      "PD10"  // new added
// #define INPUT_21S      "PE15"  // new added
// #define INPUT_22S      "PA15"  // new added
// #define INPUT_23S      "PF1"   // new added
// #define INPUT_24S      "PD4"   // new added 


#define INPUT_1     (64)     //PE0    
#define INPUT_2     (63)     //PD15 
#define INPUT_3     (130)    //PI2
#define INPUT_4     (45)     //PC13  
#define INPUT_5     (74)     //PE10 
#define INPUT_6     (62)     //PD14
#define INPUT_7     (103)    //PG7 
#define INPUT_8     (75)     //PE11 

#define INPUT_9     (64)     //PE0    
#define INPUT_10     (63)     //PD15 
#define INPUT_11     (130)    //PI2
#define INPUT_12     (45)     //PC13  
#define INPUT_13     (74)     //PE10 
#define INPUT_14     (62)     //PD14
#define INPUT_15     (103)    //PG7 
#define INPUT_16     (75)     //PE11 

#define INPUT_17     (64)     //PE0    
#define INPUT_18     (63)     //PD15 
#define INPUT_19     (130)    //PI2
#define INPUT_20     (45)     //PC13  
#define INPUT_21     (74)     //PE10 
#define INPUT_22     (62)     //PD14
#define INPUT_23     (103)    //PG7 
#define INPUT_24     (75)     //PE11 
                    
#define INPUT_1S     "PE0" 
#define INPUT_2S     "PD15"
#define INPUT_3S     "PI2"
#define INPUT_4S     "PC13" 
#define INPUT_5S     "PE10"
#define INPUT_6S     "PD14"
#define INPUT_7S     "PG7" 
#define INPUT_8S     "PE11" 

#define INPUT_9S     "PE0" 
#define INPUT_10S     "PD15"
#define INPUT_11S     "PI2"
#define INPUT_12S     "PC13" 
#define INPUT_13S     "PE10"
#define INPUT_14S     "PD14"
#define INPUT_15S     "PG7" 
#define INPUT_16S     "PE11" 

#define INPUT_17S     "PE0" 
#define INPUT_18S     "PD15"
#define INPUT_19S     "PI2"
#define INPUT_20S     "PC13" 
#define INPUT_21S     "PE10"
#define INPUT_22S     "PD14"
#define INPUT_23S     "PG7" 
#define INPUT_24S     "PE11" 

const char *gpio_io_s[24] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S,
                           INPUT_9S,INPUT_10S,INPUT_11S,INPUT_12S,INPUT_13S,INPUT_14S,INPUT_15S,INPUT_16S,
                           INPUT_17S,INPUT_18S,INPUT_19S,INPUT_20S,INPUT_21S,INPUT_22S,INPUT_23S,INPUT_24S};

void set_bit(uint32_t *a, int i);
void clear_bit(uint32_t *a, int i);
uint8_t is_bit_set(const uint32_t number, uint8_t bit_position);
uint32_t get_io_status(void);
int gpio_get_level(const char *port, char *level);
void write_connection_state_to_db(bool state);
void fetch_input_invert(void) ;

//using namespace asiopal;
//using namespace openpal;

int input_invert[24] = {0};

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
    
    // Overload the == operator
    bool operator==(const DNPParameters& other) const 
    {
        return enable == other.enable && port == other.port && local_addr == other.local_addr && remote_addr == other.remote_addr && bi_static_type == other.bi_static_type 
               && bi_event_type == other.bi_event_type && bi_class == other.bi_class && response_timeout == other.response_timeout && unsolicited == other.unsolicited;
    }

    // Overload the != operator
    bool operator !=(const DNPParameters& other) const 
    {
        return !(*this == other);
    }
};

struct State
{
    uint32_t count = 0;
    double value = 0;
    std::array<bool, 8> binary = {false};  // Array to hold the states of 8 binary channels
    std::array<DoubleBit, 8> dbit = {DoubleBit::DETERMINED_OFF};  // For double-bit if needed
    uint8_t octetStringValue = 1;
};

std::pair<DNPParameters,bool> check_dnp_updated(const DNPParameters& pre);
//void AddUpdates(UpdateBuilder& builder, State& state);
DatabaseConfig ConfigureDatabase(const DNPParameters& pre);

auto app = DefaultOutstationApplication::Create();

TLSConfig tlsConfig(
    "/etc/ssl/dnp/certs/ca.crt",
    "/etc/ssl/dnp/certs/server.crt",
    "/etc/ssl/dnp/certs/server.key"
);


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

uint8_t is_bit_set(const uint32_t number, uint8_t bit_position)
{
    if (bit_position >= 32)
        return 0;  // prevent undefined behavior

    return (number >> bit_position) & 0x01;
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
    for (i=0; i<24; i++) 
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
    return currentvalue;
}

DatabaseConfig ConfigureDatabase(const DNPParameters& dnp_parameters)
{
    // Manually initialize a DatabaseConfig object that only configures 8 binary inputs
    DatabaseConfig config;  // Default constructor
    
    // Initialize 8 binary inputs by inserting them into the map
    // Initialize 8 binary inputs by inserting them into the map, the last 4 bits is for output
    for (size_t i = 0; i < 24; ++i)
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
    // No need to configure other types (double_binary, analog_input, etc.)
    return config;
}


class CustomChannelListener : public opendnp3::IChannelListener
{
public:
    CustomChannelListener() : isMasterConnected(false) {}

    void OnStateChange(opendnp3::ChannelState state) override
    {
        if (state == opendnp3::ChannelState::OPEN)
        {
            isMasterConnected.store(true);
            std::cout << "Master Connected!" << std::endl;
        }
        else
        {
            isMasterConnected.store(false);
            std::cout << "Master Disconnected!" << std::endl;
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
	MYSQL_RES *res;
    MYSQL_ROW row;
    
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
    
    if (firsttime) 
    {
	    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
	    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
	    {
	       mysql_close(&mysql);  //close mysql connection
           return std::make_pair(db_parameters, false);  // Return valid struct and true
	    }
         
	    mysql_query(&mysql, "use smart_db;"); 
        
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
        mysql_close(&mysql);  //close mysql connection
        firsttime  = false;
        return std::make_pair(db_parameters, true);  // Return valid struct and true
    }
    
    if (time(NULL) - checkstart > 3)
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
         
        if (dnp_changed == 1) 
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
        if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 24;") == 0) { // Success
            res = mysql_store_result(&mysql);
            if (res) {
                int i=0;
                while ((row = mysql_fetch_row(res))) { 
                    input_invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                    i++;
                }
                mysql_free_result(res);
            }
        } 
        
        mysql_close(&mysql);  //close mysql connection
        checkstart = time(NULL); 
    }        
}


// Custom outstation application to handle time sync and other operations
//class CustomOutstationApp : public DefaultOutstationApplication
//{
//public:
//    bool WriteAbsoluteTime(const UTCTimestamp &timestamp) override
//    {
//        std::cout << "Time sync received: " << timestamp.msSinceEpoch << " ms since epoch." << std::endl;
//
//        struct timeval tv;
//        tv.tv_sec = timestamp.msSinceEpoch / 1000;
//        tv.tv_usec = (timestamp.msSinceEpoch % 1000) * 1000;
//
//        if (settimeofday(&tv, nullptr) == 0)
//        {
//            std::cout << "System time successfully updated." << std::endl;
//            return true;
//        }
//        else
//        {
//            perror("Error setting system time");
//            return false;
//        }
//    }
//};

//void AddUpdates(UpdateBuilder& builder, State& state)
//{
//    unsigned char io_status = get_io_status();
//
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
    
    auto channelListener = std::make_shared<CustomChannelListener>();
    
    State state;
    
    uint32_t pre_io_status=0xffffff, cur_io_status=0xffffff;
    
    db_result =  check_dnp_updated(pre_params);
    pre_params = db_result.first;
    
    while (true)
    {
        if (db_result.first.enable)
        {
            // Specify what log levels to use. NORMAL is warning and above
            // You can add all the comms logging by uncommenting below.
            const auto logLevels = levels::NORMAL | levels::ALL_COMMS;
            
            // This is the main point of interaction with the stack
            // Allocate a single thread to the pool since this is a single outstation
            // Log messages to the console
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
                    //std::cerr << e.what() << '\n';
                    //return -1;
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
                    //std::cerr << e.what() << '\n';
                    break;
                    //return -1;
                }    
            }
            
            // The main object for a outstation. The defaults are useable,
            // but understanding the options are important.
            OutstationStackConfig config(ConfigureDatabase(db_result.first));
            
            // Configure the event buffer size for binary input events
            // If you want a dedicated event buffer for binary inputs, use BinaryOnly with desired size
            //You can also use EventBufferConfig::AllTypes() if you have multiple event types (e.g., analog, counters, etc.), but since you are using binary inputs, BinaryOnly() might be sufficient.

            //config.outstation.eventBufferConfig = EventBufferConfig(100,0,0,0,0,0,0,0);
            //config.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
            config.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
            
            if (db_result.first.unsolicited) {
                config.outstation.params.allowUnsolicited = true;
                config.outstation.params.unsolClassMask = ClassField::AllEventClasses();
                config.outstation.params.typesAllowedInClass0 = StaticTypeBitField::AllTypes();
                config.outstation.params.unsolConfirmTimeout = TimeDuration::Seconds(10);
                config.outstation.params.numUnsolRetries = NumRetries::Infinite();
            }
            else {
                config.outstation.params.allowUnsolicited = false;    
            }
            
            // You can override the default link layer settings here
            // in this example we've changed the default link layer addressing
            config.link.LocalAddr = db_result.first.local_addr;
            config.link.RemoteAddr = db_result.first.remote_addr;
            config.link.KeepAliveTimeout = TimeDuration::Max();
            config.link.Timeout = TimeDuration::Milliseconds(db_result.first.response_timeout);
            
            config.outstation.params.selectTimeout = TimeDuration::Seconds(5);
            

            //auto outstation = channel->AddOutstation("outstation", SuccessCommandHandler::Create(),
            //                                         DefaultOutstationApplication::Create(), config);
                                                     
            auto outstation = channel->AddOutstation("outstation", 
                                                     SuccessCommandHandler::Create(),
                                                     app,
                                                     config
                                                    ); 

            outstation->Enable();
            
            using Clock = std::chrono::steady_clock;
            auto last_param_check = Clock::now();
            auto last_master_check = Clock::now();
            
            while (true)
            {
                auto loop_start = Clock::now();
                fetch_input_invert();
                cur_io_status = get_io_status();
                if (cur_io_status != pre_io_status) {
                    pre_io_status= cur_io_status;
                    UpdateBuilder builder;
                    for (size_t i = 0; i < 24; ++i)
                    {
                        state.binary[i] = (cur_io_status & (1 << i)) != 0;  // Set binary state based on bit position
                        builder.Update(Binary(state.binary[i], Flags(0x01), app->Now()), i, EventMode::Detect);
                    }
                    outstation->Apply(builder.Build());
                }
                else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(300)); // Adjust the duration as needed
                }
                
                //auto now = Clock::now();
                // === Check master connection every 5 seconds ===
                //if (now - last_master_check > std::chrono::seconds(5)) {
                //    last_master_check = now;
                //    cur_master_connected = channelListener->IsMasterConnected();
                //    if (cur_master_connected != pre_master_connected) 
                //    {
                //        pre_master_connected = cur_master_connected;
                //        write_connection_state_to_db(pre_master_connected);
                //    }
                //}
                // Sleep remaining time to keep 100ms loop cycle
                std::this_thread::sleep_until(loop_start + std::chrono::milliseconds(100));
            }
            
            outstation->Shutdown();
            channel->Shutdown();
            manager.Shutdown(); // Shutdown DNP3Manager
        }
    }

    return 0;
}
