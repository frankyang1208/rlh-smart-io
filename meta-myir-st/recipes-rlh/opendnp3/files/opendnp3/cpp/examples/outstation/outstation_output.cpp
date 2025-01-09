/********************************************************************************************************
This implementation allows the outstation to operate binary outputs based on commands from a DNP3 master
Key Changes:
1. Custom Command Handler:
  (1) Implemented in CustomCommandHandler.
  (2) Handles operations for ControlRelayOutputBlock (Binary Outputs).
  (3) Supports LATCH_ON, LATCH_OFF, PULSE_ON, and PULSE_OFF.

2. Binary Output Updates:
   (1) Added functionality to toggle binary output states in Operate method.
   (2) Prints the state of the binary outputs after each operation.

3. Integrated with Outstation:
   (1) Replaced the default command handler with CustomCommandHandler.
   (2) Integrated the custom outstation application (CustomOutstationApplication) for future extensibility.

4. State Management:
   (1) Uses the State structure to keep track of binary output states.

Usage:
  (1) When a DNP3 master sends a Select, the outstation will respond with success.
  (2) On "Operate" or "DirectOperate", the binary output state will change as per the command.
  (3) The state changes are printed to the console for debugging.
************************************************************************************************************/
#include <opendnp3/ConsoleLogger.h>
#include <opendnp3/DNP3Manager.h>
#include <opendnp3/channel/PrintingChannelListener.h>
#include <opendnp3/logging/LogLevels.h>
#include <opendnp3/outstation/DefaultOutstationApplication.h>
#include <opendnp3/outstation/ICommandHandler.h>
#include <opendnp3/outstation/SimpleCommandHandler.h>
#include <opendnp3/outstation/UpdateBuilder.h>
#include <opendnp3/outstation/OutstationStackConfig.h>
#include <opendnp3/app/ControlRelayOutputBlock.h>
#include <opendnp3/outstation/IOutstationApplication.h>
#include <mysql/mysql.h>
#include <thread>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <map>
#include <mutex>
#include <utility>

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
    uint16_t response_timeout = 5000;
    bool     unsolicited      = false;
   
    // Overload the == operator
    bool operator==(const DNPParameters& other) const 
    {
        return enable == other.enable && port == other.port && local_addr == other.local_addr && remote_addr == other.remote_addr  
               && response_timeout == other.response_timeout && unsolicited == other.unsolicited;
    }

    // Overload the != operator
    bool operator !=(const DNPParameters& other) const 
    {
        return !(*this == other);
    }
};

std::pair<DNPParameters,bool> checkdnpupdated(const DNPParameters& pre);

DatabaseConfig ConfigureDatabase(const DNPParameters& pre);

TLSConfig tlsConfig(
    "/etc/ssl/certs/ca.crt",
    "/etc/ssl/certs/server.crt",
    "/etc/ssl/certs/server.key"
);

// Configure the database for 8 binary outputs
DatabaseConfig ConfigureDatabase(size_t num_outputs)
{
    DatabaseConfig config;

    for (size_t i = 0; i < num_outputs; ++i)
    {
        config.binary_output_status[i].clazz = PointClass::Class1;
        config.binary_output_status[i].svariation = StaticBinaryOutputStatusVariation::Group10Var2;
        config.binary_output_status[i].evariation = EventBinaryOutputStatusVariation::Group11Var2;
    }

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
    static DNPParameters db_parameters{false, 20000, false, 3, 1, 5000, false};
                        
	
    if (time(NULL) - checkstart > 2  || firsttime == true)
    {        
	    mysql_init(&mysql); 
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
			    if (row[0] != NULL)    { db_parameters.enable           = atoi(row[0]);}
			    if (row[1] != NULL)    { db_parameters.port             = atoi(row[1]); }
			    if (row[2] != NULL)    { db_parameters.local_addr       = atoi(row[2]); }
			    if (row[3] != NULL)    { db_parameters.remote_addr      = atoi(row[3]); }
			    if (row[4] != NULL)    { db_parameters.response_timeout = atoi(row[4]); }
		        if (row[6] != NULL)    { db_parameters.unsolicited      = atoi(row[6]); }
                if (row[10] != NULL)   { db_parameters.tls_tcp          = atoi(row[10]); }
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
        if (index >= binary_outputs.size())
        {
            return CommandStatus::OUT_OF_RANGE; // Index out of range
        }

        // Lock the mutex to ensure thread-safe access to binary_outputs
        std::lock_guard<std::mutex> lock(mutex);

        // Handle commands
        if (command ==  OperationType::LATCH_ON)
        {
            binary_outputs[index] = true;
        }
        else if (command ==  OperationType::LATCH_OFF)
        {
            binary_outputs[index] = false;
        }
        else if (command ==  OperationType::PULSE_ON)
        {
            HandlePulse(index, true, command.onTimeMS);
        }
        else if (command ==  OperationType::PULSE_OFF)
        {
            HandlePulse(index, false, command.onTimeMS);
        }
        else
        {
            return CommandStatus::NOT_SUPPORTED; // Unsupported command
        }

        //cout << "Binary output [" << index << "] set to " << (binary_outputs[index] ? "ON" : "OFF") << endl;
        
        // Call handler to notify about the change (if necessary)
        //handler.Update(index);

        return CommandStatus::SUCCESS;
    }

    // Provide access to binary outputs
    const vector<bool>& GetBinaryOutputs() const
    {
        return binary_outputs;
    }

private:
    vector<bool> binary_outputs;
    mutable std::mutex mutex; // Mutex to ensure thread-safe access

    void HandlePulse(uint16_t index, bool state, uint32_t duration_ms)
    {
        // Set the state and schedule a reset after the pulse duration
        binary_outputs[index] = state;
        std::thread([this, index, state, duration_ms]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));

            // Lock the mutex to ensure thread-safe reset
            std::lock_guard<std::mutex> lock(mutex);
            binary_outputs[index] = !state;

            //cout << "Binary output [" << index << "] pulse completed, reset to " << (binary_outputs[index] ? "ON" : "OFF") << endl;
        }).detach();
    }
};

/*****
class CustomOutstationApplication : public IOutstationApplication {
public:
    CustomOutstationApplication() {
        for (uint16_t i = 0; i < 8; ++i) {
            binaryOutputStatus[i] = BinaryOutputStatus(false, Flags(0x01), DNPTime(0));
        }
    }

    bool SupportsWriteAbsoluteTime() override { return false; }
    bool SupportsWriteTimeAndInterval() override { return false; }
    bool SupportsAssignClass() override { return false; }

    CommandStatus Select(const ControlRelayOutputBlock& command, uint16_t index) override {
        if (index >= 8) {
            return CommandStatus::OUT_OF_RANGE;
        }

        if (!IsSupportedCommand(command)) {
            return CommandStatus::NOT_SUPPORTED;
        }

        std::cout << "Select received for index: " << index << " with command: " << CommandModeToString(command.functionCode) << "\n";
        selectedCommands[index] = command;
        return CommandStatus::SUCCESS;
    }

    CommandStatus Operate(const ControlRelayOutputBlock& command, uint16_t index) override {
        auto it = selectedCommands.find(index);
        if (it == selectedCommands.end() || it->second != command) {
            return CommandStatus::NO_SELECT;
        }

        if (index >= 8) {
            return CommandStatus::OUT_OF_RANGE;
        }

        ExecuteCommand(command, index);
        selectedCommands.erase(index);
        return CommandStatus::SUCCESS;
    }

    void ExecuteCommand(const ControlRelayOutputBlock& command, uint16_t index) {
        bool status = binaryOutputStatus[index].value;
        switch (command.functionCode) {
            case OperationType::LATCH_ON:
                status = true;
                break;
            case OperationType::LATCH_OFF:
                status = false;
                break;
            case OperationType::PULSE_ON:
                status = true;
                SchedulePulseOff(index, command.onTimeMS);
                break;
            case OperationType::PULSE_OFF:
                status = false;
                SchedulePulseOn(index, command.offTimeMS);
                break;
            default:
                break;
        }

        binaryOutputStatus[index] = BinaryOutputStatus(status, Flags(0x01), DNPTime(0));
        UpdateBinaryOutputStatus(index);
        std::cout << "Operate executed for index: " << index << " with status: " << status << "\n";
    }

    void SchedulePulseOff(uint16_t index, uint32_t delay) {
        std::thread(this, index, delay {
            std::this_thread::sleep_for(std::chrono::milliseconds(delay));
            binaryOutputStatus[index] = BinaryOutputStatus(false, Flags(0x01), DNPTime(0));
            UpdateBinaryOutputStatus(index);
            std::cout << "Pulse Off executed for index: " << index << " after delay: " << delay << "ms\n";
        }).detach();
    }

    void SchedulePulseOn(uint16_t index, uint32_t delay) {
        std::thread(this, index, delay {
            std::this_thread::sleep_for(std::chrono::milliseconds(delay));
            binaryOutputStatus[index] = BinaryOutputStatus(true, Flags(0x01), DNPTime(0));
            UpdateBinaryOutputStatus(index);
            std::cout << "Pulse On executed for index: " << index << " after delay: " << delay << "ms\n";
        }).detach();
    }

    void UpdateBinaryOutputStatus(uint16_t index) {
        UpdateBuilder builder;
        builder.Update(binaryOutputStatus[index], index);
        if (outstation) {
            outstation->Apply(builder.Build());
        }
    }

    void SetOutstation(Outstation* out) { outstation = out; }

private:
    bool IsSupportedCommand(const ControlRelayOutputBlock& command) {
        switch (command.functionCode) {
            case OperationType::LATCH_ON:
            case OperationType::LATCH_OFF:
            case OperationType::PULSE_ON:
            case OperationType::PULSE_OFF:
                return true;
            default:
                return false;
        }
    }

    std::string CommandModeToString(OperationType mode) {
        switch (mode) {
            case OperationType::LATCH_ON:
                return "LATCH_ON";
            case OperationType::LATCH_OFF:
                return "LATCH_OFF";
            case OperationType::PULSE_ON:
                return "PULSE_ON";
            case OperationType::PULSE_OFF:
                return "PULSE_OFF";
            default:
                return "UNKNOWN";
        }
    }

    std::map<uint16_t, ControlRelayOutputBlock> selectedCommands;
    std::map<uint16_t, BinaryOutputStatus> binaryOutputStatus;
    Outstation* outstation = nullptr;
};
****/
int main()
{
    // Initialize struct with designated initializers
    DNPParameters pre_params{false, 20000, false, 3, 1, 5000, false};
    std::pair<DNPParameters,bool> db_result;
    
    // Number of binary outputs
    const size_t num_binary_outputs = 8;
    // Create a custom command handler
    auto commandHandler = std::make_shared<CustomCommandHandler>(num_binary_outputs);

    // Application and database configurations
    auto application = DefaultOutstationApplication::Create();
    auto config = ConfigureDatabase(num_binary_outputs);
    
    db_result =  checkdnpupdated(pre_params);
    pre_params = db_result.first;
    
    while (true)
    {
        if (db_result.first.enable) //DNP is enabled
        {
            // Set log levels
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
                                                   PrintingChannelListener::Create());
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
                                                   PrintingChannelListener::Create());
                }
                catch(const std::exception& e)
                {
                    break;
                }    
            }
            
            
            // Configure the outstation stack
            OutstationStackConfig stackConfig(config);
            // Configure the stack with event buffer specific to output types
            stackConfig.outstation.eventBufferConfig.maxBinaryOutputStatusEvents = 10; // For binary output events
            //stackConfig.outstation.eventBufferConfig = EventBufferConfig::AllTypes(10);
            stackConfig.outstation.params.allowUnsolicited = db_result.first.unsolicited;
            stackConfig.link.LocalAddr = db_result.first.local_addr;; // Local DNP3 address
            stackConfig.link.RemoteAddr = db_result.first.remote_addr; // Remote DNP3 address

            // You can override the default link layer settings here
            // in this example we've changed the default link layer addressing
            stackConfig.link.KeepAliveTimeout = TimeDuration::Max();
            stackConfig.link.Timeout = TimeDuration::Milliseconds(db_result.first.response_timeout);
            stackConfig.outstation.params.selectTimeout = TimeDuration::Seconds(5);
            
            // Create the outstation, Link the custom command handler to the outstation
            auto outstation = channel->AddOutstation(
                "outstation",
                commandHandler,
                application,
                stackConfig
            );
            
            outstation->Enable();
            
            //cout << "DNP3 outstation running with " << num_binary_outputs << " binary outputs..." << endl;
            
            while (true)
            {
               this_thread::sleep_for(chrono::seconds(1));
               
               // Optionally send updates (e.g., binary output status)
               UpdateBuilder builder;
               for (size_t i = 0; i < num_binary_outputs; ++i)
               {
                   builder.Update(BinaryOutputStatus(commandHandler->GetBinaryOutputs()[i], Flags(0x01), application->Now()), static_cast<uint16_t>(i));
               }
               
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


