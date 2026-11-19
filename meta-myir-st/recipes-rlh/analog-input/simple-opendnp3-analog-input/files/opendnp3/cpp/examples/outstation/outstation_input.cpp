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
#include <cstdint>  // instead of <stdint.h>
#include <cstdlib>  // instead of <stdlib.h>
#include <cstdio>
#include <cstring>


using namespace std;
using namespace opendnp3;

struct dnp_parameters_t
{
    bool     enable           = false;
    uint16_t port             = 0;
    bool     tls_tcp          = false;
    uint16_t local_addr       = 0;
    uint16_t remote_addr      = 0;
    uint16_t response_timeout = 5000;
};

float analog_input_value[4] = {0.0};
std::mutex analog_mutex;

TLSConfig tlsConfig(
    "/etc/ssl/dnp/certs/ca.crt",
    "/etc/ssl/dnp/certs/server.crt",
    "/etc/ssl/dnp/certs/server.key"
);

dnp_parameters_t get_dnp_parameters(void);
DatabaseConfig ConfigureDatabase(void);
void write_connection_state_to_db(bool state);
void update_Analog_Inputs(std::shared_ptr<IOutstation> outstation);


auto app = DefaultOutstationApplication::Create();

DatabaseConfig ConfigureDatabase(void)
{
    DatabaseConfig config(4);
    for (uint16_t i = 0; i < 4; ++i)
    {
        config.analog_input[i].clazz = PointClass::Class1;
        config.analog_input[i].svariation = StaticAnalogVariation::Group30Var6;
        config.analog_input[i].evariation = EventAnalogVariation::Group32Var7;
        config.analog_input[i].deadband = 0.1;  // Set deadband to 0.1
    }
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
	MYSQL_RES *res = nullptr;
    MYSQL_ROW row;
    
    char query[50];
    
	mysql_init(&mysql); 
	if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
	{
	   mysql_close(&mysql);  //close mysql connection
       return;  // Return valid struct and true
	}
     
    snprintf(query, sizeof(query), "UPDATE dnp SET connection=%d", state);    
    mysql_query(&mysql,query);
    mysql_close(&mysql);  //close mysql connection
}


//***************************************************************************
//  Function:
// 	  void get_dnp_parameters(void)
//  Summary:	check recent dhp parameter changed
//  Description: None	
//  PreCondition: None
//  parameters: None
//  Remarks:  Check and update recent DNP parameters from database
// ************************************************************************
dnp_parameters_t get_dnp_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES* res = nullptr;
    MYSQL_ROW row;

    static dnp_parameters_t db_parameters{false, 20000, false, 2, 3, 5000};

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return db_parameters;
    }

    if (mysql_query(&mysql, "SELECT * FROM dnp;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            unsigned int num_fields = mysql_num_fields(res);
            if (row != NULL)
            {
                if (row[0]) db_parameters.enable = atoi(row[0]);
                if (row[1]) db_parameters.port = atoi(row[1]);
                if (row[2]) db_parameters.local_addr = atoi(row[2]);
                if (row[3]) db_parameters.remote_addr = atoi(row[3]);
                if (row[4]) db_parameters.response_timeout = atoi(row[4]);
                if (num_fields >= 11 && row[10]) {
                    db_parameters.tls_tcp = atoi(row[10]);
                }
            }
            mysql_free_result(res);
        }
    }

    mysql_close(&mysql);
    return db_parameters;
}

void update_Analog_Inputs(std::shared_ptr<IOutstation> outstation)
{
    MYSQL mysql;
    MYSQL_RES* res = nullptr;
    MYSQL_ROW row;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        return;
    }

    // Get analog input rows
    if (mysql_query(&mysql, "SELECT decimal_value FROM analog_input LIMIT 4;") == 0 &&
        (res = mysql_store_result(&mysql)))
    {
        int i = 0;
        while ((row = mysql_fetch_row(res)) && i < 4)
        {
            if (row[0]) {
                std::lock_guard<std::mutex> lock(analog_mutex);
                analog_input_value[i] = static_cast<float>(atof(row[0]));  // ❗ Use atof, not atoi
            }
            ++i;
        }
        mysql_free_result(res);
    }

    mysql_close(&mysql);

    // Apply to DNP3 outstation
    UpdateBuilder builder;

    for (int i = 0; i < 4; ++i)
    {
        float value;
        {
            std::lock_guard<std::mutex> lock(analog_mutex);
            value = analog_input_value[i];
        }
        builder.Update(Analog(value, Flags(0x01), app->Now()), i); // Group32Var7
    }
    
    outstation->Apply(builder.Build());
}

int main()
{
    mysql_library_init(0, nullptr, nullptr); // Optional but recommended for thread safety
    bool cur_master_connected = false, pre_master_connected = true;
    // Initialize struct with designated initializers
    dnp_parameters_t db_result =  get_dnp_parameters();
    
    auto channelListener = std::make_shared<CustomChannelListener>();
    
    // Specify what log levels to use. NORMAL is warning and above
    // You can add all the comms logging by uncommenting below.
    const auto logLevels = levels::NORMAL | levels::ALL_COMMS;
    
    // This is the main point of interaction with the stack
    // Allocate a single thread to the pool since this is a single outstation
    // Log messages to the console
    DNP3Manager manager(1, ConsoleLogger::Create());
    
    // Create a TCP server (listener)
    auto channel = std::shared_ptr<IChannel>(nullptr);
    
    if (!db_result.tls_tcp)
    {
        try
        {
            channel = manager.AddTCPServer("server", 
                                           logLevels, 
                                           ServerAcceptMode::CloseExisting, 
                                           IPEndpoint("0.0.0.0", db_result.port),
                                           channelListener
                                           );
        }
        catch(const std::exception& e)
        {
            std::cerr << e.what() << '\n';
            return -1;
        }
    }
    else 
    {
        try
        {
            channel = manager.AddTLSServer("tlsserver", 
                                           logLevels, 
                                           ServerAcceptMode::CloseExisting, 
                                           IPEndpoint("0.0.0.0", db_result.port),
                                           tlsConfig,
                                           channelListener
                                           );
        }
        catch(const std::exception& e)
        {
            std::cerr << e.what() << '\n';
            return -1;
        }    
    }
    
    // The main object for a outstation. The defaults are useable,
    // but understanding the options are important.
    OutstationStackConfig config(ConfigureDatabase());
    
    config.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
    
    //config.outstation.params.allowUnsolicited = false;  
    config.outstation.params.allowUnsolicited = true; 
    
    config.link.LocalAddr = db_result.local_addr;
    config.link.RemoteAddr = db_result.remote_addr;
    config.link.KeepAliveTimeout = TimeDuration::Max();
    config.link.Timeout = TimeDuration::Milliseconds(db_result.response_timeout);
    
    config.outstation.params.selectTimeout = TimeDuration::Seconds(5);
    
    auto outstation = channel->AddOutstation("outstation", 
                                             SuccessCommandHandler::Create(),
                                             app,
                                             config
                                            );
    
    // When the outstation starts, static values are typically not reported unless a class 0 read is issued. 
    //To proactively populate static values (Group30Var6),you can issue a startup update: 
    UpdateBuilder startup_builder;
    for (int i = 0; i < 4; ++i)
    {
        float value;
        {
            std::lock_guard<std::mutex> lock(analog_mutex);
            value = analog_input_value[i];
        }
        startup_builder.Update(Analog(value, Flags(0x01)), i); // Static analog: Group30Var6
    }
    outstation->Apply(startup_builder.Build());                                        

    outstation->Enable();
    
    using Clock = std::chrono::steady_clock;
    auto last_param_check = Clock::now();
    auto last_master_check = Clock::now();
    
    std::thread analogUpdateThread([outstation]() {
        while (true)
        {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            update_Analog_Inputs(outstation);
        }
    });
    
    analogUpdateThread.detach();

    while (true)
    {
        auto next_loop = Clock::now() + std::chrono::milliseconds(100);
        if (Clock::now() - last_master_check > std::chrono::seconds(5))
        {
            last_master_check = Clock::now();
            cur_master_connected = channelListener->IsMasterConnected();
            if (cur_master_connected != pre_master_connected)
            {
                pre_master_connected = cur_master_connected;
                write_connection_state_to_db(pre_master_connected);
            }
        }

        std::this_thread::sleep_until(next_loop);
    }
    
    outstation->Shutdown();
    channel->Shutdown();
    manager.Shutdown(); // Shutdown DNP3Manager
    mysql_library_end();
    return 0;
}
