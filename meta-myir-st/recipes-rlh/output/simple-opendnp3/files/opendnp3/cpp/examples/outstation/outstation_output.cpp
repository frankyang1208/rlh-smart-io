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


#define OUTPUT_1     (64)     //PE0   
#define OUTPUT_2     (63)     //PD15  
#define OUTPUT_3     (130)    //PI2 
#define OUTPUT_4     (45)     //PC13 
#define OUTPUT_5     (74)     //PE10 
#define OUTPUT_6     (62)     //PD14
#define OUTPUT_7     (103)    //PG7 
#define OUTPUT_8     (75)     //PE11 

//LED PORT DEFINED
#define LED_1       (116)   //PH4
#define LED_2       (50)    //PD2
#define LED_3       (60)    //PD12 
#define LED_4       (128)   //PI0
#define LED_5       (135)    //PI7
#define LED_6       (40)    //PC8
#define LED_7       (72)   //PE8
#define LED_8       (108)   //PG12

#define ALARM_PORT   (73)    //PE9
#define SYSTEM_LED   (124)   //PH12

#define OUTPUT_1S     "PE0" 
#define OUTPUT_2S     "PD15"  
#define OUTPUT_3S     "PI2"
#define OUTPUT_4S     "PC13"
#define OUTPUT_5S     "PE10" 
#define OUTPUT_6S     "PD14" 
#define OUTPUT_7S     "PG7" 
#define OUTPUT_8S     "PE11"

//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PD2"  
#define LED_3S      "PD12"  
#define LED_4S      "PI0"
#define LED_5S      "PI7"
#define LED_6S      "PC8"
#define LED_7S      "PE8"
#define LED_8S      "PG12"
#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

#define METHOD_DNP   5

const char *gpio_out_s[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

struct State
{
    uint32_t count = 0;
    double value = 0;
    std::array<bool, 8> binary = {false};  // Array to hold the states of 8 binary channels
    std::array<DoubleBit, 8> dbit = {DoubleBit::DETERMINED_OFF};  // For double-bit if needed
    uint8_t octetStringValue = 1;
    
    std::array<uint32_t, 9> counters = {0};  // 8 output counters + 1 system counter
};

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

std::pair<DNPParameters,bool> check_dnp_updated(const DNPParameters& pre);

DatabaseConfig ConfigureDatabase(const DNPParameters& pre);

TLSConfig tlsConfig(
    "/etc/ssl/dnp/certs/ca.crt",
    "/etc/ssl/dnp/certs/server.crt",
    "/etc/ssl/dnp/certs/server.key"
);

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
        //dbg_perror("read value back");
        close(fd);
        return -1;
    }

    if ((value - value_verify)!=0) {
        //dbg_printf("set value failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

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
    for (i=0; i<8; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_out_s[i], &clevel);
        if (ret < 0) {
            continue;
        }
        
        if(clevel == '0')  //physical OFF
        {
            clear_bit(&currentvalue, i);
        }
        else if (clevel == '1') //physical ON
        {
            set_bit(&currentvalue, i);
        }
    }
    return currentvalue;
}

// Configure the database for 8 binary outputs
DatabaseConfig ConfigureDatabase(size_t num_outputs)
{
    DatabaseConfig config;
    for (size_t i = 0; i < num_outputs; ++i)
    {
        config.binary_input[i].svariation = StaticBinaryVariation::Group1Var2;
        config.binary_input[i].evariation = EventBinaryVariation:: Group2Var2;
        
        config.binary_input[i].clazz = PointClass::Class1;
    }
    

    for (size_t i = 0; i < num_outputs; ++i)
    {
        config.binary_output_status[i].clazz = PointClass::Class1;
        config.binary_output_status[i].svariation = StaticBinaryOutputStatusVariation::Group10Var2;
        config.binary_output_status[i].evariation = EventBinaryOutputStatusVariation::Group11Var2;
    }
    
    // Add counter configuration (8 counters)
    for (size_t i = 0; i < num_outputs; ++i)
    {
        config.counter[i].svariation = StaticCounterVariation::Group20Var5;  // 32-bit with flag
        config.counter[i].evariation = EventCounterVariation::Group22Var5;   // 32-bit with flag
        config.counter[i].clazz = PointClass::Class1;
    }
    
    // Additional counter for system events
    config.counter[num_outputs].svariation = StaticCounterVariation::Group20Var5;
    config.counter[num_outputs].evariation = EventCounterVariation::Group22Var5;
    config.counter[num_outputs].clazz = PointClass::Class1;
    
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

class CustomCommandHandler : public SimpleCommandHandler
{
public:
    explicit CustomCommandHandler(size_t num_outputs)
        : SimpleCommandHandler(CommandStatus::SUCCESS),
          binary_outputs(num_outputs, false),
          output_counters(num_outputs, 0),
          system_counter(0)
    {
        // Load only active counters from database (no frozen counters in DB)
        LoadCountersFromDatabase();
    }

    CommandStatus Select(const ControlRelayOutputBlock& command, uint16_t index) override
    {
        if (index >= binary_outputs.size())
        {
            return CommandStatus::OUT_OF_RANGE;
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
            return CommandStatus::OUT_OF_RANGE;
        }

        std::lock_guard<std::mutex> lock(mutex);
        
        MYSQL mysql;
        MYSQL_RES *res;
        mysql_init(&mysql); 
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);
            return CommandStatus::HARDWARE_ERROR;
        }
        
        char query[256];  
        // unsigned int output_control = -1;
        // snprintf(query, sizeof(query), "SELECT control FROM output WHERE id = %d;", index); 
        // 
        // if (mysql_query(&mysql, query) == 0) {
        //     res = mysql_store_result(&mysql);
        //     if (res) {
        //         MYSQL_ROW row = mysql_fetch_row(res);
        //         if (row) {
        //             output_control = (row[0] != NULL) ? atoi(row[0]) : 0;
        //         }
        //         mysql_free_result(res);
        //     }
        // }
        // 
        // if (output_control != METHOD_DNP)
        // {
        //     mysql_close(&mysql);
        //     return CommandStatus::NOT_SUPPORTED;
        // }
        
        // Handle commands and increment counter
        bool state_changed = false;
        
        if (command.opType == OperationType::LATCH_ON)
        {
            binary_outputs[index] = true;
            gpio_set_level(gpio_led_s[index], 1);
            gpio_set_level(gpio_out_s[index], 1);
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched ON by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            sprintf(query, "UPDATE output SET status=1 WHERE id=%d", index+1);
            mysql_query(&mysql, query);
            state_changed = true;
        }
        else if (command.opType == OperationType::LATCH_OFF)
        {
            binary_outputs[index] = false;
            gpio_set_level(gpio_led_s[index], 0);
            gpio_set_level(gpio_out_s[index], 0);
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched OFF by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            sprintf(query, "UPDATE output SET status=0 WHERE id=%d", index+1);
            mysql_query(&mysql, query);
            state_changed = true;
        }
        else if (command.opType == OperationType::PULSE_ON)
        {
            HandlePulse(index, true, command.onTimeMS);
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was pulsed On by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            state_changed = true;
        }
        else if (command.opType == OperationType::PULSE_OFF)
        {
            HandlePulse(index, false, command.offTimeMS);
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was pulsed Off by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            state_changed = true;
        }
        else
        {
            mysql_close(&mysql);
            return CommandStatus::NOT_SUPPORTED;
        }
        
        // Increment counter for this output
        if (state_changed) {
            IncrementCounter(index + 1, mysql);
        }
        
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
        mysql_close(&mysql);
        
        return CommandStatus::SUCCESS;
    }

    // Get counter values
    std::vector<uint32_t> GetCounters() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return output_counters;
    }

    // Get system counter
    uint32_t GetSystemCounter() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return system_counter;
    }

    void IncrementSystemCounter()
    {
        std::lock_guard<std::mutex> lock(mutex);
        system_counter++;
        UpdateSystemCounterInDatabase();
    }

private:
    mutable std::vector<bool> binary_outputs;
    mutable std::mutex mutex;
    mutable bool firsttime = true;
    std::vector<uint32_t> output_counters;      // 8 output counters (stored in DB)
    uint32_t system_counter = 0;                // System counter (stored in DB)

    void LoadCountersFromDatabase()
    {
        MYSQL mysql;
        MYSQL_RES* res;
        MYSQL_ROW row;
        
        mysql_init(&mysql);
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);
            output_counters.assign(8, 0);
            system_counter = 0;
            return;
        }
        
        // Load output counters (no frozen counters in DB)
        output_counters.assign(8, 0);
        if (mysql_query(&mysql, "SELECT id, counter FROM output ORDER BY id;") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res)
            {
                while ((row = mysql_fetch_row(res)))
                {
                    if (row[0])
                    {
                        int id = atoi(row[0]);
                        if (id >= 1 && id <= 8)
                        {
                            output_counters[id - 1] = row[1] ? atoi(row[1]) : 0;
                        }
                    }
                }
                mysql_free_result(res);
            }
        }
        
        // Load system counter (no frozen in DB)
        system_counter = 0;
        if (mysql_query(&mysql, "SELECT value FROM system_counter WHERE id = 1;") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res)
            {
                row = mysql_fetch_row(res);
                if (row)
                {
                    system_counter = row[0] ? atoi(row[0]) : 0;
                }
                mysql_free_result(res);
            }
        }
        
        mysql_close(&mysql);
    }

    void IncrementCounter(uint16_t output_id, MYSQL& mysql)
    {
        if (output_id < 1 || output_id > 8)
            return;
            
        size_t index = output_id - 1;
        output_counters[index]++;
        
        char query[256];
        snprintf(query, sizeof(query), "UPDATE output SET counter = %u WHERE id = %d;", 
                output_counters[index], output_id);
        mysql_query(&mysql, query);
    }

    void UpdateSystemCounterInDatabase()
    {
        MYSQL mysql;
        mysql_init(&mysql);
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);
            return;
        }
        
        char query[256];
        snprintf(query, sizeof(query), 
                "UPDATE system_counter SET value = %u WHERE id = 1;", 
                system_counter);
        mysql_query(&mysql, query);
        
        mysql_close(&mysql);
    }

    void HandlePulse(uint16_t index, bool state, uint32_t duration_ms)
    {
        binary_outputs[index] = state;
        gpio_set_level(gpio_led_s[index], state);
        gpio_set_level(gpio_out_s[index], state);
        
        std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
        
        binary_outputs[index] = !state;
        gpio_set_level(gpio_led_s[index], !state);
        gpio_set_level(gpio_out_s[index], !state);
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


// Add this function before main()
void ClearAllCountersOnStartup()
{
    MYSQL mysql;
    mysql_init(&mysql);
    
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        std::cout << "Warning: Could not connect to database to reset counters on startup" << std::endl;
        return;
    }
    
    // Reset all output counters
    if (mysql_query(&mysql, "UPDATE output SET counter = 0;") == 0) {
        std::cout << "Output counters reset on startup" << std::endl;
    }
    
    // Reset system counter
    if (mysql_query(&mysql, "UPDATE system_counter SET value = 0 WHERE id = 1;") == 0) {
        std::cout << "System counter reset on startup" << std::endl;
    }
    // Log the startup reset
    mysql_query(&mysql, "INSERT INTO event_log (log_text) VALUES ('DNP outstation started - counters reset');");
    
    mysql_close(&mysql);
}


int main()
{
     // Reset counters on startup
    ClearAllCountersOnStartup();
    
    bool cur_master_connected = false, pre_master_connected = true;
    // Initialize struct with designated initializers
    DNPParameters pre_params{false, 20000, false, 3, 1, 5000, false};
    std::pair<DNPParameters,bool> db_result;
    
    auto channelListener = std::make_shared<CustomChannelListener>();
    State state;
    
    // Number of binary outputs
    const size_t num_binary_outputs = 8;
    // Create a custom command handler
    auto commandHandler = std::make_shared<CustomCommandHandler>(num_binary_outputs);

    // Application and database configurations
    auto application = DefaultOutstationApplication::Create();
    auto config = ConfigureDatabase(num_binary_outputs);
    
    unsigned char pre_io_status=0xff, cur_io_status=0xff;
    
    db_result =  check_dnp_updated(pre_params);
    pre_params = db_result.first;
    
        // Set log levels
    //const auto logLevels = levels::NORMAL | levels::ALL_COMMS;
    const auto logLevels = levels::NORMAL;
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
            return 0;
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
            return 0;
        }    
    }
    
    
    // Configure the outstation stack
    OutstationStackConfig stackConfig(config);
    // Configure the stack with event buffer specific to output types
    stackConfig.outstation.eventBufferConfig.maxBinaryOutputStatusEvents = 10; // For binary output events
    //stackConfig.outstation.eventBufferConfig = EventBufferConfig::AllTypes(10);
    stackConfig.outstation.eventBufferConfig = EventBufferConfig::AllTypes(100);
    
    stackConfig.link.LocalAddr = db_result.first.local_addr;; // Local DNP3 address
    stackConfig.link.RemoteAddr = db_result.first.remote_addr; // Remote DNP3 address
    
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
    using Clock = std::chrono::steady_clock;
    auto last_param_check = Clock::now();
    auto last_master_check = Clock::now();
    
    auto last_counter_update = Clock::now();
    auto last_system_counter_update = Clock::now();
    
    while (true)
    {
        auto loop_start = Clock::now();
        
        cur_io_status = get_io_status();
        if (cur_io_status != pre_io_status) {
            pre_io_status= cur_io_status;
            UpdateBuilder builder;
            for (size_t i = 0; i < 8; ++i)
            {
                state.binary[i] = (cur_io_status & (1 << i)) != 0;  // Set binary state based on bit position
                // Binary Output Status (commanded state)
                //builder.Update(BinaryOutputStatus(commandHandler->GetBinaryOutputs()[i], Flags(0x01), application->Now()), i, EventMode::Detect);
                
                // Update Binary Output Status (Group10/11) with ACTUAL physical state
                builder.Update(BinaryOutputStatus(state.binary[i], Flags(0x01), application->Now()), i, EventMode::Detect);
                
                // Binary Input (hardware state)
                builder.Update(Binary(state.binary[i], Flags(0x01),application->Now()), i, EventMode::Detect);
            }
            
            // Update counters
            auto counters = commandHandler->GetCounters();
            
            for (size_t i = 0; i < counters.size() && i < 8; ++i)
            {
                builder.Update(Counter(counters[i], Flags(0x01), application->Now()), i, EventMode::Detect);
                // For frozen counters, the outstation framework automatically:
               // 1. Maintains frozen values when FreezeCounter() is called
               // 2. Reports frozen values to the master
               // 3. Handles freeze-and-clear operations
            }
            
            outstation->Apply(builder.Build());
        }
        else {
            std::this_thread::sleep_for(std::chrono::milliseconds(300)); // Adjust the duration as needed
        } 
        
        // Update system counter every 60 seconds
        if (Clock::now() - last_system_counter_update >= std::chrono::seconds(60))
        {
            commandHandler->IncrementSystemCounter();
            
            // Update system counter in outstation (index 8)
            UpdateBuilder builder;
            builder.Update(Counter(commandHandler->GetSystemCounter(), Flags(0x01), application->Now()), 8, EventMode::Detect);
            outstation->Apply(builder.Build());
            
            last_system_counter_update = Clock::now();
        }
        
        std::this_thread::sleep_until(loop_start + std::chrono::milliseconds(100));
    }
    
    outstation->Shutdown();
    channel->Shutdown();
    manager.Shutdown(); // Shutdown DNP3Manager
    return 0;
}

