/****************************************************************************************************
 * DNP3 v3 Outstation — Analog Output Implementation
 *
 * Features:
 * 1. Custom Command Handler:
 *    - Handles AnalogOutputInt32, AnalogOutputInt16, AnalogOutputFloat32, AnalogOutputDouble64
 *    - Supports Select-Before-Operate and Direct Operate commands
 *
 * 2. Analog Output Status:
 *    - Tracks values via Group 40 (static) and Group 42 (event)
 *    - Supports 4 analog output channels
 *
 * 3. State Management:
 *    - Master connection detection
 *    - Parameters loaded from MySQL
 *    - Database write-back on status or connection changes
 ****************************************************************************************************/

#include <opendnp3/ConsoleLogger.h>
#include <opendnp3/DNP3Manager.h>
#include <opendnp3/channel/PrintingChannelListener.h>
#include <opendnp3/logging/LogLevels.h>
#include <opendnp3/outstation/DefaultOutstationApplication.h>
#include <opendnp3/outstation/ICommandHandler.h>
#include <opendnp3/outstation/UpdateBuilder.h>
#include <opendnp3/outstation/OutstationStackConfig.h>
#include <opendnp3/app/AnalogOutput.h>
#include <opendnp3/channel/IChannelListener.h>
#include <opendnp3/outstation/SimpleCommandHandler.h>

#include <mysql/mysql.h>
#include <thread>
#include <chrono>
#include <memory>
#include <array>
#include <iostream>
#include <atomic>
#include <map>
#include <mutex>
#include <cmath>

using namespace std;
using namespace opendnp3;

// ============================================================================
// CONSTANTS
// ============================================================================
#define MAX_ANALOG_CHANNELS 4
#define METHOD_DNP 5   // Source value for DNP control in analog_output table

float analog_output_value[4] = {0.0f};
std::mutex analog_mutex;

struct dnp_parameters_t
{
    bool     enable           = false;
    uint16_t port             = 0;
    bool     tls_tcp          = false;
    uint16_t local_addr       = 0;
    uint16_t remote_addr      = 0;
    uint16_t response_timeout = 5000;
    bool     unsolicited      = false;
};

std::shared_ptr<IOutstationApplication> app = DefaultOutstationApplication::Create();

dnp_parameters_t get_dnp_parameters(void);
void write_connection_state_to_db(bool state);
void update_analog_outputs(std::shared_ptr<IOutstation> outstation);

DatabaseConfig ConfigureDatabase()
{
    DatabaseConfig config;

    for (uint16_t i = 0; i < MAX_ANALOG_CHANNELS; ++i)
    {
        config.analog_output_status[i].clazz = PointClass::Class1;

        // Default static response = Group40 Variation 4 (64-bit float)
        config.analog_output_status[i].svariation =
            StaticAnalogOutputStatusVariation::Group40Var4;

        // Choose the 64-bit float event variation if your enum supports it
        config.analog_output_status[i].evariation =
            EventAnalogOutputStatusVariation::Group42Var8;
            
        // Set deadband for analog output - prevents logging/events on minor changes
        config.analog_output_status[i].deadband = 0.1;  // 0.1 units deadband    
    }

    return config;
}

// TLS Config
TLSConfig tlsConfig(
    "/etc/ssl/dnp/certs/ca.crt",
    "/etc/ssl/dnp/certs/server.crt",
    "/etc/ssl/dnp/certs/server.key"
);

// Query DNP parameters from MySQL
dnp_parameters_t get_dnp_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES* res = nullptr;
    MYSQL_ROW row;
    static dnp_parameters_t db_params{false, 20000, false, 2, 3, 5000};

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return db_params;
    }

    if (mysql_query(&mysql, "SELECT * FROM dnp;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            db_params.enable           = atoi(row[0]);
            db_params.port             = atoi(row[1]);
            db_params.local_addr       = atoi(row[2]);
            db_params.remote_addr      = atoi(row[3]);
            db_params.response_timeout = atoi(row[4]);
            if (mysql_num_fields(res) >= 11 && row[10])
                db_params.tls_tcp = atoi(row[10]);
        }
        mysql_free_result(res);
    }

    mysql_close(&mysql);
    return db_params;
}

// ============================================================================
// CHECK IF CHANNEL IS DNP-CONTROLLED
// ============================================================================
bool isDNPControlled(uint16_t index)
{
    if (index >= MAX_ANALOG_CHANNELS) return false;

    MYSQL mysql;
    MYSQL_RES *res = nullptr;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return false;
    }

    char query[256];
    snprintf(query, sizeof(query), "SELECT source FROM analog_output WHERE id = %d;", index + 1);
    int source = 0;
    if (mysql_query(&mysql, query) == 0)
    {
        res = mysql_store_result(&mysql);
        if (res)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0])
                source = atoi(row[0]);
            mysql_free_result(res);
        }
    }

    mysql_close(&mysql);
    return (source == METHOD_DNP);
}


bool updateAnalogOutputInDb(uint16_t index, double value)
{
    // Static array to store previous values for AO0-AO3
    static double previous_values[4] = {-1.0, -1.0, -1.0, -1.0};
    static bool first_call[4] = {true, true, true, true};
    
    // Validate index range
    if (index > 3) {
        std::cerr << "Invalid AO index: " << index << std::endl;
        return false;
    }
    
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        return false;

    char sql[256];
    
    // Only log if value changed or it's the first call for this AO
    if (first_call[index] || fabs(previous_values[index] - value) > 0.01) {
        snprintf(sql, sizeof(sql),
                 "INSERT INTO event_log (log_text) VALUES ('DNP: AO%d was set to value: %.2f')",
                 index + 1, value);
        if (mysql_query(&mysql, sql) != 0)
            std::cerr << "MySQL INSERT error: " << mysql_error(&mysql) << std::endl;
        
        // Update stored value
        previous_values[index] = value;
        first_call[index] = false;
    }

    const char* trim_sql =
        "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) AS temp);";
    if (mysql_query(&mysql, trim_sql) != 0)
        std::cerr << "MySQL DELETE trim error: " << mysql_error(&mysql) << std::endl;

    snprintf(sql, sizeof(sql),
             "UPDATE analog_output SET set_value=%.3f WHERE id=%d",
             value, index + 1);
    if (mysql_query(&mysql, sql) != 0)
        std::cerr << "MySQL UPDATE error: " << mysql_error(&mysql) << std::endl;

    mysql_close(&mysql);
    return true;
}

class CustomCommandHandler : public SimpleCommandHandler
{
public:
    explicit CustomCommandHandler()
        : SimpleCommandHandler(CommandStatus::SUCCESS)  // Pass the CommandStatus to the base class constructor
    {
    }
    
    CommandStatus Operate(const AnalogOutputInt16& command, uint16_t index, IUpdateHandler& handler,OperateType opType) override {
        return handle(index, static_cast<double>(command.value), "Int16");
    }
    
    CommandStatus Operate(const AnalogOutputInt32& command, uint16_t index, IUpdateHandler& handler,OperateType opType) override {
        return handle(index, static_cast<double>(command.value), "Int32");
    }

    CommandStatus Operate(const AnalogOutputFloat32& command, uint16_t index, IUpdateHandler& handler,OperateType opType) override {
        return handle(index, static_cast<double>(command.value), "Float32");
    }

    CommandStatus Operate(const AnalogOutputDouble64& command, uint16_t index, IUpdateHandler& handler,OperateType opType) override {
        return handle(index, command.value, "Double64");
    }

private:
    CommandStatus handle(uint16_t index, double value, const char* type) {
        if (index >= 4) return CommandStatus::OUT_OF_RANGE;
        
        // --- CHECK SOURCE ---
        // if (!isDNPControlled(index))
        // {
        //     std::cout << "DNP command rejected: AO" << index+1
        //               << " is not configured for DNP (source != " << METHOD_DNP << ")" << std::endl;
        //     return CommandStatus::NOT_SUPPORTED;
        // }

        //std::cout << "Analog " << type << " Command [" << index << "] = " << value << std::endl;

        // Only update the database here — don't modify analog_output_value directly
        if (!updateAnalogOutputInDb(index, value))
            return CommandStatus::HARDWARE_ERROR;

        // Update local cache (will be picked up by fetch thread)
        {
            std::lock_guard<std::mutex> lock(analog_mutex);
            analog_output_value[index] = static_cast<float>(value);
        }

        return CommandStatus::SUCCESS;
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
    MYSQL mysql;
    char query[200];

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }

    mysql_query(&mysql, "USE smart_db;");
    sprintf(query, "UPDATE dnp SET connection=%d", state);
    mysql_query(&mysql, query);
    mysql_close(&mysql);
}

void fetch_analog_outputs(std::shared_ptr<opendnp3::IOutstation> outstation)
{
    MYSQL mysql;
    MYSQL_RES* res = nullptr;
    MYSQL_ROW row;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0))
    {
        std::cerr << "[DNP] MySQL connection failed in fetch_analog_outputs()" << std::endl;
        mysql_close(&mysql);
        return;
    }

    if (mysql_query(&mysql, "SELECT actual_value FROM analog_output LIMIT 4;") == 0 &&
        (res = mysql_store_result(&mysql)))
    {
        int i = 0;
        while ((row = mysql_fetch_row(res)) && i < 4)
        {
            if (row[0])
            {
                float val = static_cast<float>(atof(row[0]));
                {
                    std::lock_guard<std::mutex> lock(analog_mutex);
                    analog_output_value[i] = val;
                }

                //std::cout << "[DNP] Fetched AO[" << i << "] from DB: " << val << std::endl;
            }
            ++i;
        }
        mysql_free_result(res);
    }
    else
    {
        std::cerr << "[DNP] MySQL query failed: " << mysql_error(&mysql) << std::endl;
    }

    mysql_close(&mysql);

    UpdateBuilder builder;
    for (int i = 0; i < MAX_ANALOG_CHANNELS; ++i)
    {
        float value;
        {
            std::lock_guard<std::mutex> lock(analog_mutex);
            value = analog_output_value[i];
        }

        //std::cout << "[DNP] Updating AO Status to Outstation - Index: " << i 
        //          << ", Value: " << value << std::endl;

        builder.Update(
            AnalogOutputStatus(value, Flags(0x01), app->Now()),
            static_cast<uint16_t>(i),
            EventMode::Force
        );
    }

    outstation->Apply(builder.Build());
}



int main()
{
    mysql_library_init(0, nullptr, nullptr);

    bool cur_master_connected = false;
    bool pre_master_connected = true;

    dnp_parameters_t db_result = get_dnp_parameters();

    auto channelListener = std::make_shared<CustomChannelListener>();
    const size_t num_analog_outputs = 4;
    
    auto commandHandler = std::make_shared<CustomCommandHandler>();

    const auto logLevels = levels::NORMAL;
    DNP3Manager manager(1, ConsoleLogger::Create());

    auto channel = std::shared_ptr<IChannel>(nullptr);
    try
    {
        if (!db_result.tls_tcp)
        {
            channel = manager.AddTCPServer("server", logLevels, ServerAcceptMode::CloseExisting,
                                           IPEndpoint("0.0.0.0", db_result.port), channelListener);
        }
        else
        {
            channel = manager.AddTLSServer("tlsserver", logLevels, ServerAcceptMode::CloseExisting,
                                           IPEndpoint("0.0.0.0", db_result.port), tlsConfig, channelListener);
        }
    }
    catch (const std::exception&)
    {
        return 0;
    }

    OutstationStackConfig stackConfig(ConfigureDatabase());
    stackConfig.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
    stackConfig.link.LocalAddr = db_result.local_addr;
    stackConfig.link.RemoteAddr = db_result.remote_addr;

    if (db_result.unsolicited)
    {
        stackConfig.outstation.params.allowUnsolicited = true;
        stackConfig.outstation.params.unsolClassMask = ClassField::AllEventClasses();
        stackConfig.outstation.params.typesAllowedInClass0 = StaticTypeBitField::AllTypes();
        stackConfig.outstation.params.unsolConfirmTimeout = TimeDuration::Seconds(10);
        stackConfig.outstation.params.numUnsolRetries = NumRetries::Infinite();
    }
    else
    {
        stackConfig.outstation.params.allowUnsolicited = false;
    }

    stackConfig.link.KeepAliveTimeout = TimeDuration::Max();
    stackConfig.link.Timeout = TimeDuration::Milliseconds(db_result.response_timeout);
    stackConfig.outstation.params.selectTimeout = TimeDuration::Seconds(5);

    
    auto outstation = channel->AddOutstation("outstation", commandHandler, app, stackConfig);
    
    outstation->Enable();
    
   // Periodically fetch analog output values from DB and update outstation points
    std::thread analogUpdateThread([outstation]() {
        while (true)
        {
            fetch_analog_outputs(outstation);
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    });

    analogUpdateThread.detach();

    using Clock = std::chrono::steady_clock;
    auto last_master_check = Clock::now();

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
                //write_connection_state_to_db(pre_master_connected);
            }
        }
        std::this_thread::sleep_until(next_loop);
    }

    return 0;
}
