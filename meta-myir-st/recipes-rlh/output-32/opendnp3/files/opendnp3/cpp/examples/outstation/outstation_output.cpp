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

// #define OUTPUT_1       (116)   //PH4
// #define OUTPUT_2       (135)   //PI7
// #define OUTPUT_3       (50)    //PD2
// #define OUTPUT_4       (40)    //PC8
// #define OUTPUT_5       (60)    //PD12 
// #define OUTPUT_6       (130)   //PI2
// #define OUTPUT_7       (45)    //PC13  
// #define OUTPUT_8       (74)    //PE10 
// #define OUTPUT_9       (72)    //PE8
// #define OUTPUT_10      (128)   //PI0
// #define OUTPUT_11      (108)   //PG12
// #define OUTPUT_12      (59)    //PD11  new added
// #define OUTPUT_13      (77)    //PE13  new added
// #define OUTPUT_14      (103)   //PG7
// #define OUTPUT_15      (62)    //PD14
// #define OUTPUT_16      (63)    //PD15
// #define OUTPUT_17      (64)    //PE0
// #define OUTPUT_18      (49)    //PD1   new added
// #define OUTPUT_19      (111)   //PG15  new added
// #define OUTPUT_20      (58)    //PD10  new added
// #define OUTPUT_21      (79)    //PE15  new added
// #define OUTPUT_22      (15)    //PA15  new added
// #define OUTPUT_23      (81)    //PF1   new added
// #define OUTPUT_24      (52)    //PD4   new added  
// 
// #define OUTPUT_1S       "PH4"
// #define OUTPUT_2S       "PI7"
// #define OUTPUT_3S       "PD2"
// #define OUTPUT_4S       "PC8"
// #define OUTPUT_5S       "PD12" 
// #define OUTPUT_6S       "PI2"
// #define OUTPUT_7S       "PC13"  
// #define OUTPUT_8S       "PE10" 
// #define OUTPUT_9S       "PE8"
// #define OUTPUT_10S      "PI0"
// #define OUTPUT_11S      "PG12"
// #define OUTPUT_12S      "PD11"  //  new added
// #define OUTPUT_13S      "PE13"  //  new added
// #define OUTPUT_14S      "PG7"
// #define OUTPUT_15S      "PD14"
// #define OUTPUT_16S      "PD15"
// #define OUTPUT_17S      "PE0"
// #define OUTPUT_18S      "PD1"   // new added
// #define OUTPUT_19S      "PG15"  // new added
// #define OUTPUT_20S      "PD10"  // new added
// #define OUTPUT_21S      "PE15"  // new added
// #define OUTPUT_22S      "PA15"  // new added
// #define OUTPUT_23S      "PF1"   // new added
// #define OUTPUT_24S      "PD4"   // new added  


#define OUTPUT_1     (64)     //PE0   
#define OUTPUT_2     (63)     //PD15  
#define OUTPUT_3     (130)    //PI2 
#define OUTPUT_4     (45)     //PC13 
#define OUTPUT_5     (74)     //PE10 
#define OUTPUT_6     (62)     //PD14
#define OUTPUT_7     (103)    //PG7 
#define OUTPUT_8     (75)     //PE11 

#define OUTPUT_9      (64)     //PE0   
#define OUTPUT_10     (63)     //PD15  
#define OUTPUT_11     (130)    //PI2 
#define OUTPUT_12     (45)     //PC13 
#define OUTPUT_13     (74)     //PE10 
#define OUTPUT_14     (62)     //PD14
#define OUTPUT_15     (103)    //PG7 
#define OUTPUT_16     (75)     //PE11

#define OUTPUT_17     (64)     //PE0   
#define OUTPUT_18     (63)     //PD15  
#define OUTPUT_19     (130)    //PI2 
#define OUTPUT_20     (45)     //PC13 
#define OUTPUT_21     (74)     //PE10 
#define OUTPUT_22     (62)     //PD14
#define OUTPUT_23     (103)    //PG7 
#define OUTPUT_24     (75)     //PE11

//LED PORT DEFINED
#define LED_1       (116)   //PH4
#define LED_2       (50)    //PD2
#define LED_3       (60)    //PD12 
#define LED_4       (128)   //PI0
#define LED_5       (135)    //PI7
#define LED_6       (40)    //PC8
#define LED_7       (72)   //PE8
#define LED_8       (108)   //PG12

#define LED_9       (116)   //PH4
#define LED_10       (50)    //PD2
#define LED_11       (60)    //PD12 
#define LED_12       (128)   //PI0
#define LED_13       (135)    //PI7
#define LED_14       (40)    //PC8
#define LED_15       (72)   //PE8
#define LED_16       (108)   //PG12

#define LED_17       (116)   //PH4
#define LED_18       (50)    //PD2
#define LED_19       (60)    //PD12 
#define LED_20       (128)   //PI0
#define LED_21       (135)    //PI7
#define LED_22       (40)    //PC8
#define LED_23       (72)   //PE8
#define LED_24       (108)   //PG12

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

#define OUTPUT_9S     "PE0" 
#define OUTPUT_10S     "PD15"  
#define OUTPUT_11S     "PI2"
#define OUTPUT_12S     "PC13"
#define OUTPUT_13S     "PE10" 
#define OUTPUT_14S     "PD14" 
#define OUTPUT_15S     "PG7" 
#define OUTPUT_16S     "PE11"

#define OUTPUT_17S     "PE0" 
#define OUTPUT_18S     "PD15"  
#define OUTPUT_19S     "PI2"
#define OUTPUT_20S     "PC13"
#define OUTPUT_21S     "PE10" 
#define OUTPUT_22S     "PD14" 
#define OUTPUT_23S     "PG7" 
#define OUTPUT_24S     "PE11"

//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PD2"  
#define LED_3S      "PD12"  
#define LED_4S      "PI0"
#define LED_5S      "PI7"
#define LED_6S      "PC8"
#define LED_7S      "PE8"
#define LED_8S      "PG12"

#define LED_9S      "PH4"
#define LED_10S      "PD2"  
#define LED_11S      "PD12"  
#define LED_12S      "PI0"
#define LED_13S      "PI7"
#define LED_14S      "PC8"
#define LED_15S      "PE8"
#define LED_16S      "PG12"

#define LED_17S      "PH4"
#define LED_18S      "PD2"  
#define LED_19S      "PD12"  
#define LED_20S      "PI0"
#define LED_21S      "PI7"
#define LED_22S      "PC8"
#define LED_23S      "PE8"
#define LED_24S      "PG12"

#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

const char *gpio_out_s[24] = {OUTPUT_1S, OUTPUT_2S, OUTPUT_3S, OUTPUT_4S, OUTPUT_5S, OUTPUT_6S, OUTPUT_7S, OUTPUT_8S,
                              OUTPUT_9S, OUTPUT_10S,OUTPUT_11S,OUTPUT_12S,OUTPUT_13S,OUTPUT_14S,OUTPUT_15S,OUTPUT_16S,
                              OUTPUT_17S,OUTPUT_18S,OUTPUT_19S,OUTPUT_20S,OUTPUT_21S,OUTPUT_22S,OUTPUT_23S,OUTPUT_24S
                             };
const char *gpio_led_s[26] = {LED_1S, LED_2S, LED_3S, LED_4S, LED_5S, LED_6S, LED_7S, LED_8S,
                              LED_9S, LED_10S,LED_11S,LED_12S,LED_13S,LED_14S,LED_15S,LED_16S,
                              LED_17S,LED_18S,LED_19S,LED_20S,LED_21S,LED_22S,LED_23S,LED_24S,
                              ALARM_PORTS,SYSTEM_LEDS
                             };

struct State
{
    uint32_t count = 0;
    double value = 0;
    std::array<bool, 24> binary = {false};  // Array to hold the states of 8 binary channels
    std::array<DoubleBit, 24> dbit = {DoubleBit::DETERMINED_OFF};  // For double-bit if needed
    uint8_t octetStringValue = 1;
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
    if (i < 0 || i >= 32) return;   // protect range
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 32) return;
    *a &= ~(1UL << i);
}

uint8_t is_set(uint32_t a, int i)
{
    if (i < 0 || i >= 32) return 0;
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

//******************************************************************************
//  Function:       uint32_t get_io_status(void)
//  Description:    Get input sensor status by reading the GPIOs (24-bit)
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
        //switch (dnp_parameters.bi_class) {
        //    case 0:
        //       config.binary_input[i].clazz = PointClass::Class0; 
        //       break;
        //    case 1:
        //       config.binary_input[i].clazz = PointClass::Class1; 
        //       break;
        //    case 2:
        //       config.binary_input[i].clazz = PointClass::Class2; 
        //       break;
        //    case 3:
        //       config.binary_input[i].clazz = PointClass::Class3; 
        //       break;
        //    default:
        //       config.binary_input[i].clazz = PointClass::Class1; 
        //       break;
        //}
        config.binary_input[i].clazz = PointClass::Class1;
    }
    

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
        MYSQL     mysql;
        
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
           return CommandStatus::HARDWARE_ERROR; // Unsupported command
	    }
         
	    mysql_query(&mysql, "use smart_db;"); 
        
        char query[200];
        
        // Handle commands
        if (command.opType ==  OperationType::LATCH_ON)
        {
            binary_outputs[index] = true;
            gpio_set_level(gpio_led_s[index], 1) ;  //setup Channel LED
            gpio_set_level(gpio_out_s[index], 1) ;  //setup Relay
            sprintf(query, "INSERT INTO event_log (log_text) VALUES ('Relay %d was latched ON by DNP3 Master');", index+1);
            mysql_query(&mysql, query);
            sprintf(query, "UPDATE output SET status=1 WHERE id=%d",index);
            mysql_query(&mysql, query);
            mysql_query(&mysql, "UPDATE updated SET status=1;");
        }
        else if (command.opType ==  OperationType::LATCH_OFF)
        {
            binary_outputs[index] = false;
            gpio_set_level(gpio_led_s[index], 0) ;  //setup Channel LED
            gpio_set_level(gpio_out_s[index], 0) ;  //setup Relay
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
        //cout << "Binary output [" << index << "] set to " << (binary_outputs[index] ? "ON" : "OFF") << endl;
        // Call handler to notify about the change (if necessary)
        //handler.Update(index);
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
        
        gpio_set_level(gpio_led_s[index], state) ;  //setup Channel LED
        gpio_set_level(gpio_out_s[index], state) ;  //setup Relay
        
        std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
        
        binary_outputs[index] = !state;
        gpio_set_level(gpio_led_s[index], !state) ;  //setup Channel LED
        gpio_set_level(gpio_out_s[index], !state) ;  //setup Relay

        //cout << "Binary output [" << index << "] pulse completed, reset to " << (binary_outputs[index] ? "ON" : "OFF") << endl;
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


int main()
{
    bool cur_master_connected = false, pre_master_connected = true;
    // Initialize struct with designated initializers
    DNPParameters pre_params{false, 20000, false, 3, 1, 5000, false};
    std::pair<DNPParameters,bool> db_result;
    
    auto channelListener = std::make_shared<CustomChannelListener>();
    State state;
    
    // Number of binary outputs
    const size_t num_binary_outputs = 24;
    // Create a custom command handler
    auto commandHandler = std::make_shared<CustomCommandHandler>(num_binary_outputs);

    // Application and database configurations
    auto application = DefaultOutstationApplication::Create();
    auto config = ConfigureDatabase(num_binary_outputs);
    
    uint32_t  pre_io_status=0xffffff, cur_io_status=0xffffff;
    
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
    while (true)
    {
        auto loop_start = Clock::now();
        
        cur_io_status = get_io_status();
        if (cur_io_status != pre_io_status) {
            pre_io_status = cur_io_status;
            UpdateBuilder builder;
            for (size_t i = 0; i < 24; ++i)
            {
                state.binary[i] = (cur_io_status & (1 << i)) != 0;  // Set binary state based on bit position
                // Binary Output Status (commanded state)
                //builder.Update(BinaryOutputStatus(commandHandler->GetBinaryOutputs()[i], Flags(0x01), application->Now()), i, EventMode::Detect);
                
                // Update Binary Output Status (Group10/11) with ACTUAL physical state
                builder.Update(BinaryOutputStatus(state.binary[i], Flags(0x01), application->Now()), i, EventMode::Detect);
                
                // Binary Input (hardware state)
                builder.Update(Binary(state.binary[i], Flags(0x01),application->Now()), i, EventMode::Detect);
            }
            outstation->Apply(builder.Build());
        }
        else {
            std::this_thread::sleep_for(std::chrono::milliseconds(300)); // Adjust the duration as needed
        } 
        
        std::this_thread::sleep_until(loop_start + std::chrono::milliseconds(100));
    }
    
    outstation->Shutdown();
    channel->Shutdown();
    manager.Shutdown(); // Shutdown DNP3Manager
    return 0;
}

