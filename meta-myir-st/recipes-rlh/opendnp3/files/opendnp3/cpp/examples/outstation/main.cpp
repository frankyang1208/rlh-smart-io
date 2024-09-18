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

#include <iostream>
#include <string>
#include <thread>

#include <mysql/mysql.h>

using namespace std;
using namespace opendnp3;

DatabaseConfig ConfigureDatabase()
{
    DatabaseConfig config(10); // 10 of each type with default settings

    config.analog_input[0].clazz = PointClass::Class2;
    config.analog_input[0].svariation = StaticAnalogVariation::Group30Var5;
    config.analog_input[0].evariation = EventAnalogVariation::Group32Var7;
            
    return config;
}

struct State
{
    uint32_t count = 0;
    double value = 0;
    bool binary = false;
    DoubleBit dbit = DoubleBit::DETERMINED_OFF;
    uint8_t octetStringValue = 1;
};

auto app = DefaultOutstationApplication::Create();

void AddUpdates(UpdateBuilder& builder, State& state, const std::string& arguments);

int main(int argc, char* argv[])
{
     MYSQL mysql;
     MYSQL_RES *res;
     MYSQL_ROW row;
     mysql_init(&mysql);  //Before connect mysql, initialize the handler first
     if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
     {
	 return -1;
     }
     mysql_query(&mysql, "use smart_db;"); 
    
    
    
    // Specify what log levels to use. NORMAL is warning and above
    // You can add all the comms logging by uncommenting below.
    const auto logLevels = levels::NORMAL | levels::ALL_COMMS;

    // This is the main point of interaction with the stack
    // Allocate a single thread to the pool since this is a single outstation
    // Log messages to the console
    DNP3Manager manager(1, ConsoleLogger::Create());

    // Create a TCP server (listener)
    auto channel = std::shared_ptr<IChannel>(nullptr);
    try
    {
        channel = manager.AddTCPServer("server", logLevels, ServerAcceptMode::CloseExisting, IPEndpoint("0.0.0.0", 20000),
                                       PrintingChannelListener::Create());
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return -1;
    }

    // The main object for a outstation. The defaults are useable,
    // but understanding the options are important.
    OutstationStackConfig config(ConfigureDatabase());

    // Specify the maximum size of the event buffers
    config.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);

    // you can override an default outstation parameters here
    // in this example, we've enabled the oustation to use unsolicted reporting
    // if the master enables it
    config.outstation.params.allowUnsolicited = true;

    // You can override the default link layer settings here
    // in this example we've changed the default link layer addressing
    config.link.LocalAddr = 10;
    config.link.RemoteAddr = 1;
    config.link.KeepAliveTimeout = TimeDuration::Max();

    // Create a new outstation with a log level, command handler, and
    // config info this	returns a thread-safe interface used for
    // updating the outstation's database.
    auto outstation = channel->AddOutstation("outstation", SuccessCommandHandler::Create(),
                                             app, config);

    // Enable the outstation and start communications
    outstation->Enable();

    // variables used in example loop
    string input;
    State state;

    while (true)
    {
        std::cout << "Enter one or more measurement changes then press <enter>" << std::endl;
        std::cout << "c = counter, b = binary, d = doublebit, a = analog, o = octet string, 'quit' = exit" << std::endl;
        std::cin >> input;

        if (input == "quit")
            return 0; // DNP3Manager destructor cleanups up everything automatically
        else
        {
            // update measurement values based on input string
            UpdateBuilder builder;
            AddUpdates(builder, state, input);
            outstation->Apply(builder.Build());
        }
    }

    return 0;
}

void AddUpdates(UpdateBuilder& builder, State& state, const std::string& arguments)
{
    for (const char& c : arguments)
    {
        switch (c)
        {
        case ('c'):
        {
            builder.Update(Counter(state.count), 0);
            ++state.count;
            break;
        }
        case ('f'):
        {
            builder.FreezeCounter(0, false);
            break;
        }
        case ('a'):
        {
            builder.Update(Analog(state.value), 0);
            state.value += 1;
            break;
        }
        case ('b'):
        {
            builder.Update(Binary(state.binary, Flags(0x01), app->Now()), 0);
            state.binary = !state.binary;
            break;
        }
        case ('d'):
        {
            builder.Update(DoubleBitBinary(state.dbit), 0);
            state.dbit
                = (state.dbit == DoubleBit::DETERMINED_OFF) ? DoubleBit::DETERMINED_ON : DoubleBit::DETERMINED_OFF;
            break;
        }
        case ('o'):
        {
            OctetString value(Buffer(&state.octetStringValue, 1));
            builder.Update(value, 0);
            state.octetStringValue += 1;
            break;
        }
        default:
            break;
        }
    }
}

// File: src/main.cpp

#include <opendnp3/outstation/OutstationStackConfig.h>
#include <opendnp3/outstation/SimpleOutstationApplication.h>
#include <opendnp3/logging/LogLevels.h>
#include <asiodnp3/DefaultOutstationApplication.h>
#include <asiodnp3/OutstationStack.h>
#include <asiopal/LogRoot.h>
#include <asiopal/IOServiceThreadPool.h>
#include <asiopal/tls/TLSConfig.h>
#include <asiopal/tls/TLSContext.h>
#include <asiopal/tls/TLSServer.h>
#include <openpal/executor/TimeDuration.h>
#include <openpal/logging/LogLevels.h>

#include <iostream>
#include <memory>
#include <vector>
#include <chrono>
#include <thread>

using namespace opendnp3;
using namespace asiodnp3;
using namespace asiopal;
using namespace openpal;

// Handler to manage binary inputs
class BinaryInputHandler
{
public:
    BinaryInputHandler(IDatabase& database)
        : database(database)
    {
        // Initialize 8 binary inputs to OFF
        for (uint16_t i = 0; i < 8; ++i)
        {
            database.Update(Binary(i, false, Time::Utc()));
        }
    }

    // Toggle binary input states periodically
    void Run()
    {
        bool state = false;
        while (running)
        {
            state = !state;
            for (uint16_t i = 0; i < 8; ++i)
            {
                database.Update(Binary(i, state, Time::Utc()));
            }
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    void Stop()
    {
        running = false;
    }

private:
    IDatabase& database;
    bool running = true;
};

int main(int argc, char* argv[])
{
    // Configure logging
    auto logLevels = levels::NORMAL;
    LogRoot log("Outstation", logLevels, levels::NORMAL);
    
    // TLS configuration paths
    const std::string certPath = "certs/outstation.crt";
    const std::string keyPath = "certs/outstation.key";
    const std::string caPath = "certs/ca.crt";
    const std::string keyPassword = ""; // Set if your key is password protected

    // Initialize TLS configuration
    TLSConfig tlsConfig(
        certPath,  // Certificate file
        keyPath,   // Private key file
        caPath,    // CA certificate file
        keyPassword, // Key password (empty if not needed)
        TLSVersions::TLSv12  // Minimum TLS version
    );

    // Create an I/O service thread pool with 1 thread
    auto threads = std::make_shared<IOServiceThreadPool>(1);
    threads->Start();

    // Create TLS server context
    auto tlsContext = std::make_shared<TLSServer>(threads->GetIOService(), log, tlsConfig);
    if (!tlsContext->IsValid())
    {
        std::cerr << "Failed to create TLS context." << std::endl;
        return -1;
    }

    // Configure Outstation
    OutstationStackConfig stackConfig = OutstationStackConfig::Default();
    stackConfig.link.LocalAddr = 10;    // Outstation address
    stackConfig.link.RemoteAddr = 1;    // Master address
    stackConfig.link.numRetry = 3;
    stackConfig.link.timeout = TimeDuration::Seconds(3);
    
    // Configure database sizes (only binary inputs)
    stackConfig.database.binaryInputs = 8;
    stackConfig.database.maxBinaryInputs = 8;

    // Configure event buffer sizes
    stackConfig.outstation.eventBufferConfig.maxBinaryEvents = 10;

    // Create the outstation application
    auto application = DefaultOutstationApplication::Create();

    // Create the outstation stack
    auto outstation = OutstationStack::Create(
        log,
        threads->GetIOService(),
        application,
        stackConfig
    );

    if (!outstation)
    {
        std::cerr << "Failed to create Outstation stack." << std::endl;
        return -1;
    }

    // Create Binary Input Handler
    auto handler = std::make_shared<BinaryInputHandler>(outstation->GetDatabase());

    // Start accepting TLS connections
    tlsContext->StartAcceptingConnections(outstation);

    std::cout << "TLS-enabled OpenDNP3 Outstation is running with 8 Binary Inputs." << std::endl;

    // Start the Binary Input state toggling in a separate thread
    std::thread handlerThread(&BinaryInputHandler::Run, handler);

    // Keep the main thread running
    threads->Run();

    // Cleanup
    handler->Stop();
    handlerThread.join();

    return 0;
}

