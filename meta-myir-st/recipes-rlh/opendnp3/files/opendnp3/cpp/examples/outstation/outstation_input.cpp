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
#include <mysql/mysql.h>
#include <iostream>
#include <string>
#include <thread>


using namespace std;
using namespace opendnp3;

//using namespace asiopal;
//using namespace openpal;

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

std::pair<DNPParameters,bool> checkdnpupdated(const DNPParameters& pre);
void AddUpdates(UpdateBuilder& builder, State& state);
DatabaseConfig ConfigureDatabase(const DNPParameters& pre);

TLSConfig tlsConfig(
    "/etc/ssl/certs/ca.crt",
    "/etc/ssl/certs/server.crt",
    "/etc/ssl/certs/server.key"
);

auto app = DefaultOutstationApplication::Create();

DatabaseConfig ConfigureDatabase(const DNPParameters& dnp_parameters)
{
    // Manually initialize a DatabaseConfig object that only configures 8 binary inputs
    DatabaseConfig config;  // Default constructor
    
    // Initialize 8 binary inputs by inserting them into the map
    for (size_t i = 0; i < 8; ++i)
    {
        BinaryConfig binaryConfig;
        binaryConfig.clazz = static_cast<PointClass>(dnp_parameters.bi_class);
        binaryConfig.svariation = (dnp_parameters.bi_static_type == 0) ? StaticBinaryVariation::Group1Var1 : StaticBinaryVariation::Group1Var2;
        binaryConfig.evariation = static_cast<EventBinaryVariation>(dnp_parameters.bi_event_type);
        // Insert the configuration for each binary input into the map
        config.binary_input[i] = binaryConfig;
    }
    
    // No need to configure other types (double_binary, analog_input, etc.)
    return config;
}

//***************************************************************************
//  Function:
// 	  void checkdnpupdated(MYSQL mysql)
//  Summary:	check recent dhp parameter changed
//  Description: None	
//  PreCondition: None
//  parameters: None
//  Remarks:  check and update DNP parameters from MySQL
// ************************************************************************
std::pair<DNPParameters,bool> checkdnpupdated(const DNPParameters& pre)
{
	MYSQL     mysql;
	MYSQL_RES *res;
    MYSQL_ROW row;
    
    int            db_changed   = 0;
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
        
        if (mysql_query(&mysql, "select dnp from updated for update;") == 0) 
        { 
            res = mysql_store_result(&mysql);
            row = mysql_fetch_row(res);
            if (row[0] != NULL) 
            {
                db_changed = atoi(row[0]);
            }
            mysql_free_result(res);
        }
         
        if (db_changed == 1) 
        {
		    mysql_query(&mysql, "UPDATE updated set dnp=0;");
        }
            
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

void AddUpdates(UpdateBuilder& builder, State& state)
{
    for (size_t i = 0; i < 8; ++i)
    {
        // Update each binary input with its corresponding state
        builder.Update(Binary(state.binary[i], Flags(0x01), app->Now()), i);  // 'i' is the index of the binary input

        // Toggle the state of the binary input (just for example, you can change logic as needed)
        state.binary[i] = !state.binary[i];
    }
}

int main()
{
    // Initialize struct with designated initializers
    DNPParameters pre_params{false, 20000, false, 2, 3, 0, 0, 0, 5000, false};
    std::pair<DNPParameters,bool> db_result;
    
    State state;
    
    db_result =  checkdnpupdated(pre_params);
    pre_params = db_result.first;
    
    //cout << "pre_params port:" << pre_params.port << endl;
    //cout << "pre_params local_addr:" << pre_params.local_addr << endl;
    //cout << "pre_params remote_addr:" << pre_params.remote_addr << endl;
    //cout << "pre_params response_timeout:" << pre_params.response_timeout << endl;
    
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
                                                   PrintingChannelListener::Create());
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
                                                   PrintingChannelListener::Create());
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

            config.outstation.eventBufferConfig = EventBufferConfig(100,0,0,0,0,0,0,0);
            //config.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
            
            // you can override an default outstation parameters here
            // in this example, we've enabled the oustation to use unsolicted reporting
            // if the master enables it
            config.outstation.params.allowUnsolicited = db_result.first.unsolicited;
            
            // You can override the default link layer settings here
            // in this example we've changed the default link layer addressing
            config.link.LocalAddr = db_result.first.local_addr;
            config.link.RemoteAddr = db_result.first.remote_addr;
            config.link.KeepAliveTimeout = TimeDuration::Max();
            config.link.Timeout = TimeDuration::Milliseconds(db_result.first.response_timeout);
            
            config.outstation.params.selectTimeout = TimeDuration::Seconds(5);
            

            //auto outstation = channel->AddOutstation("outstation", SuccessCommandHandler::Create(),
            //                                         DefaultOutstationApplication::Create(), config);
                                                     
            // Create a new outstation with a log level, command handler, and
            // config info this	returns a thread-safe interface used for
            // updating the outstation's database.
            auto outstation = channel->AddOutstation("outstation", SuccessCommandHandler::Create(),
                                             app, config);                                                     

            outstation->Enable();
            
            while (true)
            {
                // update measurement values based on input string
                UpdateBuilder builder;
                AddUpdates(builder, state);
                outstation->Apply(builder.Build());
                db_result = checkdnpupdated(pre_params);
                if (db_result.second)  //parameters changed, need to reconfigure outstation ans restart
                {
                    pre_params = db_result.first;
                    //cout << "params changed! shutdown outstation!" << endl;
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Adjust the duration as needed
            }
            
            outstation->Shutdown();
            channel->Shutdown();
            manager.Shutdown(); // Shutdown DNP3Manager
        }
    }

    return 0;
}
