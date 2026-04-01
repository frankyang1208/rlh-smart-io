/*
 * Copyright © Stéphane Raimbault <stephane.raimbault@gmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#ifndef _MSC_VER
#include <unistd.h>
#endif

#include <modbus.h>
#include <mysql.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>   // For non-blocking mode
#include <errno.h>
#include <stdbool.h>
#include <sys/select.h>
#include <unistd.h>
#include <string.h>

#include <chrono>
#include <thread>
#include <atomic>

#define NUM_OUTPUTS    4
#define NUM_INPUTS     4
#define MAX_CONNECTIONS 10
#define MODBUS_TCP_MAX_ADU_LENGTH 260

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
 
#define OUTPUT_1     (74)     //PE10 
#define OUTPUT_2     (62)     //PD14
#define OUTPUT_3     (103)    //PG7 
#define OUTPUT_4     (75)     //PE11 
#define OUTPUT_5     (74)     //PE10 
#define OUTPUT_6     (62)     //PD14
#define OUTPUT_7     (103)    //PG7 
#define OUTPUT_8     (75)     //PE11
#define OUTPUT_9     (74)     //PE10 
#define OUTPUT_10    (62)     //PD14
#define OUTPUT_11    (103)    //PG7 
#define OUTPUT_12    (75)     //PE11

//LED PORT DEFINED  
#define LED_IN1       (116)   //PH4
#define LED_IN2       (135)   //PI7 
#define LED_IN3       (50)    //PD2 
#define LED_IN4       (40)    //PC8
#define LED_IN5       (116)   //PH4
#define LED_IN6       (135)   //PI7 
#define LED_IN7       (50)    //PD2 
#define LED_IN8       (40)    //PC8
#define LED_IN9       (116)   //PH4
#define LED_IN10       (135)   //PI7 
#define LED_IN11       (50)    //PD2 
#define LED_IN12       (40)    //PC8


#define LED_OUT1        (60)    //PD12
#define LED_OUT2        (72)    //PE8
#define LED_OUT3        (128)   //PI0
#define LED_OUT4        (108)   //PG12
#define LED_OUT5        (60)    //PD12
#define LED_OUT6        (72)    //PE8
#define LED_OUT7        (128)   //PI0
#define LED_OUT8        (108)   //PG12
#define LED_OUT9        (60)    //PD12
#define LED_OUT10       (72)    //PE8
#define LED_OUT11       (128)   //PI0
#define LED_OUT12       (108)   //PG12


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
#define INPUT_9S     "PE0" 
#define INPUT_10S    "PD15"
#define INPUT_11S    "PI2"
#define INPUT_12S    "PC13" 

#define OUTPUT_1S     "PE10"
#define OUTPUT_2S     "PD14"
#define OUTPUT_3S     "PG7" 
#define OUTPUT_4S     "PE11" 
#define OUTPUT_5S     "PE10"
#define OUTPUT_6S     "PD14"
#define OUTPUT_7S     "PG7" 
#define OUTPUT_8S     "PE11" 
#define OUTPUT_9S     "PE10"
#define OUTPUT_10S    "PD14"
#define OUTPUT_11S    "PG7" 
#define OUTPUT_12S    "PE11" 

//LED PORT DEFINED  
#define LED_IN1S      "PH4"
#define LED_IN2S      "PI7"  
#define LED_IN3S      "PD2"  
#define LED_IN4S      "PC8"
#define LED_IN5S       "PH4"
#define LED_IN6S       "PI7" 
#define LED_IN7S       "PD2" 
#define LED_IN8S       "PC8"
#define LED_IN9S       "PH4"
#define LED_IN10S      "PI7" 
#define LED_IN11S      "PD2" 
#define LED_IN12S      "PC8"

#define LED_OUT1S      "PD12"
#define LED_OUT2S      "PE8"  
#define LED_OUT3S      "PI0"  
#define LED_OUT4S      "PG12"
#define LED_OUT5S      "PD12"
#define LED_OUT6S      "PE8" 
#define LED_OUT7S      "PI0" 
#define LED_OUT8S      "PG12"
#define LED_OUT9S      "PD12"
#define LED_OUT10S     "PE8"
#define LED_OUT11S     "PI0"
#define LED_OUT12S     "PG12"

#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

#define MAX_INPUT 12
#define MAX_OUTPUT 12
#define MAX_INPUT_OUTPUT 24

#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

const char *gpio_ports[MAX_INPUT_OUTPUT] = {
            INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S,INPUT_9S,INPUT_10S,INPUT_11S,INPUT_12S,
            OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S,OUTPUT_9S,OUTPUT_10S,OUTPUT_11S,OUTPUT_12S};
                            
const char *led_ports[MAX_INPUT_OUTPUT] = {
            LED_IN1S,LED_IN2S,LED_IN3S,LED_IN4S,LED_IN5S,LED_IN6S,LED_IN7S,LED_IN8S,LED_IN9S,LED_IN10S,LED_IN11S,LED_IN12S,
            LED_OUT1S,LED_OUT2S,LED_OUT3S,LED_OUT4S,LED_OUT5S,LED_OUT6S,LED_OUT7S,LED_OUT8S,LED_OUT9S,LED_OUT10S,LED_OUT11S,LED_OUT12S};

  
typedef struct
{
    int enable;
    int port;
    int func_1_address;
    int func_2_address;
    int func_3_address;
    int func_4_address;
    int invert[MAX_INPUT];
} t_modbus;

t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint8_t  parameters_changed = 0;

uint8_t  ut_bits_tab[MAX_INPUT_OUTPUT]; //only one byte (total 8 channels)
uint8_t  ut_input_bits_tab[MAX_INPUT_OUTPUT]; //only one byte (total 8 channels)
uint16_t ut_holding_registers_tab[MAX_INPUT_OUTPUT];
uint16_t ut_input_registers_tab[MAX_INPUT_OUTPUT];

int gpio_set_level(const char *port, bool level);
int gpio_get_level(const char *port, char *level);
uint32_t get_io_status(void);
void get_modbus_parameters(void);
void modbus_server(void);
void set_bit(uint32_t *a, int i);
void clear_bit(uint32_t *a, int i);
bool is_bit_set(uint32_t number, int bit_position);

bool is_bit_set(uint32_t number, int bit_position) {
    return (number & (1UL << bit_position)) != 0;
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

 
// Function to write GPIO state
int gpio_set_level(const char *port, bool level) {
    char path[128];
    snprintf(path, sizeof(path), "/sys/class/gpio/%s/value", port);
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        perror("Failed to open GPIO value file");
        return -1;
    }
    char value = level ? '1' : '0';
    if (write(fd, &value, 1) < 0) {
        perror("Failed to write GPIO value");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

// Update GPIO states for outputs
void update_output_states() {
    static uint8_t ut_bits_tab_pre[3] = {0, 0, 0}; // Coils (discrete outputs) - 24 channels
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        return;
    }

    for (int i = MAX_INPUT; i < MAX_INPUT_OUTPUT; i++) {
        int byte_index = i / 8;
        int bit_index = i % 8;
        uint8_t current_bit = (ut_bits_tab[byte_index] >> bit_index) & 1;
        uint8_t previous_bit = (ut_bits_tab_pre[byte_index] >> bit_index) & 1;
        
        if (current_bit != previous_bit) {
            // Update previous state
            if (current_bit) {
                ut_bits_tab_pre[byte_index] |= (1 << bit_index);
            } else {
                ut_bits_tab_pre[byte_index] &= ~(1 << bit_index);
            }
            
            gpio_set_level(gpio_ports[i], current_bit);
            gpio_set_level(led_ports[i], current_bit);
            
            char sql[200];
            snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('Modbus: Relay %d was triggered by Modbus!')", i - 11);
            mysql_query(&mysql, sql);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
            snprintf(sql, sizeof(sql), "UPDATE output SET status=%d where id=%d", current_bit, i - 12);
            mysql_query(&mysql, sql);
        }
    }
    mysql_close(&mysql);
}

// Update GPIO states for holding register outputs
void update_register_output_states() {
    static uint16_t ut_holding_registers_tab_pre[MAX_INPUT_OUTPUT] = {0}; // Holding registers
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        return;
    }

    for (int i = MAX_INPUT; i < MAX_INPUT_OUTPUT; i++) {
        if (ut_holding_registers_tab[i] != ut_holding_registers_tab_pre[i]) {
            ut_holding_registers_tab_pre[i] = ut_holding_registers_tab[i];
            gpio_set_level(gpio_ports[i], ut_holding_registers_tab[i] != 0);
            gpio_set_level(led_ports[i], ut_holding_registers_tab[i] != 0);
            char sql[100];
            snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('Modbus: Relay %d was triggered by Modbus!')", i - 11);
            mysql_query(&mysql, sql);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
            //mysql_query(&mysql, "UPDATE updated SET status=1");
            snprintf(sql, sizeof(sql), "UPDATE output SET status=%d where id=%d", ut_holding_registers_tab[i] != 0, i - 12);
            mysql_query(&mysql, sql);
        }
    }
    mysql_close(&mysql);
}


void get_modbus_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    int i;
  
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;");

    if (mysql_query(&mysql, "select * from modbus_conf;") == 0)  //sucess return 0
    { 
        res = mysql_store_result(&mysql);
        row = mysql_fetch_row(res);
        if (row[0] != NULL) {
            modbus.enable = atoi(row[0]);
        }
        if (row[1] != NULL) {
            modbus.port = atoi(row[1]);
        }
        mysql_free_result(res);
    }

    if (mysql_query(&mysql, "SELECT * FROM modbus_func_conf;") == 0) // Success returns 0
    { 
        res = mysql_store_result(&mysql);
        if (res)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                int *addresses[] = {
                    &modbus.func_1_address, &modbus.func_2_address, 
                    &modbus.func_3_address, &modbus.func_4_address 
                };
    
                for (int i = 0; i < 4; i++)
                {
                    if (row[i * 2] != NULL) 
                    {
                        *addresses[i] = atoi(row[i * 2]);
                    }
                }
            }
            mysql_free_result(res);
        }
    }
    mysql_close(&mysql);  //close mysql connection
}


void get_input_config(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    int i;
  
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;");

    if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 12;") == 0) { // Success
        res = mysql_store_result(&mysql);
        if (res) {
            int i=0;
            while ((row = mysql_fetch_row(res))) { 
                modbus.invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                i++;
                if (i>11) break;
            }
            mysql_free_result(res);
        }
    } 
    mysql_close(&mysql);  //close mysql connection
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
    for (i=0; i<MAX_INPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_ports[i], &clevel);
        if (ret < 0) {
            continue;
        }
        if (modbus.invert[i] == 0) {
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
    
    for (i = MAX_INPUT; i< MAX_INPUT_OUTPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_ports[i], &clevel);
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


void modbus_server(void)
{
    static int              tempport = -1;
    static int              server_socket = -1;
    static modbus_t         *ctx = NULL;
    static modbus_mapping_t *mb_mapping = NULL;
    
    int                     new_socket, activity, valread;
    uint8_t                 query[MODBUS_TCP_MAX_ADU_LENGTH];
    uint32_t                tmpstatus = 0x0;
    
    static time_t           checkstart;
    struct timeval          timeout = {3, 0};  //初始化超时时间3 seconds
    int                     header_length;
    int                     rc = 0;
    int                     i = 0;
    
    static enum _ModbusState
    {
        //SM_INIT_MYSQL ,
        SM_CREATE_SOCK = 0,
        SM_LISTEN,
        SM_SET_MB_MAPPING,
        SM_GET_APP_VALUE,
        SM_ACCEPT,
        SM_CLOSE_SOCK
        //SM_CLOSE_MODBUS
    } modbusstate = SM_CREATE_SOCK;
    
    
    
    switch (modbusstate)
    {
        case SM_CREATE_SOCK:
            dbg_printf("go to SM_CREATE_SOCK\n");
            //  Initialize modbus TCP context
            if (ctx != NULL) { 
                modbus_close(ctx);
                modbus_free(ctx);
            }
            ctx = modbus_new_tcp(NULL, modbus.port); //return modbus_t *ctx
            if (ctx == NULL) 
                modbusstate = SM_CREATE_SOCK;  
            else {
                modbusstate = SM_LISTEN;  
                checkstart = time(NULL);                
            }
            break;
            
        case SM_LISTEN:    
            // Create and start a TCP Modbus server
            server_socket = modbus_tcp_listen(ctx, MAX_CONNECTIONS);
            if (server_socket == -1) 
            {
                if (time(NULL) - checkstart > 10) 
                {
	      		    dbg_printf("Unable to listen on port: %s\n", modbus_strerror(errno));
                    modbusstate = SM_CREATE_SOCK;
                    checkstart = time(NULL);
	      		}
            }
            else 
            {
                // Set server socket to non-blocking mode
                fcntl(server_socket, F_SETFL, fcntl(server_socket, F_GETFL) | O_NONBLOCK); 
                FD_ZERO(&active_fd_set);
                FD_SET(server_socket, &active_fd_set);
                if (parameters_changed == 0 && mb_mapping != NULL)
                    modbusstate = SM_ACCEPT;
                else 
                    modbusstate = SM_SET_MB_MAPPING;
            }
            break;
            
        case SM_SET_MB_MAPPING:
            if (mb_mapping != NULL) {
                modbus_mapping_free(mb_mapping);
                mb_mapping = NULL;
            }
            // Allocate and initialize modbus mapping
            mb_mapping = modbus_mapping_new_start_address(
                    modbus.func_1_address,  MAX_INPUT_OUTPUT,   // Coils (discrete outputs)
                    modbus.func_2_address,  MAX_INPUT_OUTPUT,   // Discrete inputs
                    modbus.func_3_address,  MAX_INPUT_OUTPUT,   // Holding registers
                    modbus.func_4_address,  MAX_INPUT_OUTPUT    // Input registers
                    );
            
            if (mb_mapping == NULL) {
                modbusstate = SM_CREATE_SOCK;
            }
            else {
                // Initialize coils and registers
                memset(mb_mapping->tab_bits, 0, MAX_INPUT_OUTPUT);
                memset(mb_mapping->tab_input_bits, 0, MAX_INPUT_OUTPUT);
                memset(mb_mapping->tab_registers, 0, MAX_INPUT_OUTPUT * sizeof(uint16_t));
                memset(mb_mapping->tab_input_registers, 0, MAX_INPUT_OUTPUT * sizeof(uint16_t));
                modbusstate = SM_ACCEPT;
            }
            break;        
            
        case SM_ACCEPT:  
            while(1) 
            {
                read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set 
                timeout.tv_sec = 0;  //every loop, we need assign timeout again
                timeout.tv_usec = 100;
                // Wait for activity on any of the sockets (server or client)
                activity = select (FD_SETSIZE, &read_fd_set, NULL, NULL, &timeout);
                if ((activity < 0) && (errno != -1))
                {
                    dbg_perror ("select");
                    modbusstate = SM_CLOSE_SOCK;
                    break;
                }
                else if (activity == -1 ) //|| activity == 0)  // it is not an error
                {
                	break;
                }
                else if (activity == 0 ) //timeout
                {
                	//dbg_printf("Timeout\n");
                	break; //after break, goto check modbus parameters
                }
                // Check if there’s activity on the server socket (new connection)
                for (i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &read_fd_set))
                    {
                        if (i == server_socket)
                        {
                            new_socket = modbus_tcp_accept(ctx, &server_socket);
                            if (new_socket < 0) 
                            {
                                dbg_perror ("accept");
                                break;
                            } 
                            FD_SET (new_socket, &active_fd_set);
                        }
                        else 
                        {
                            memset(query, 0, sizeof(query));
                            valread = modbus_receive(ctx, query);
                            if (valread > 0) 
                            {
                                if (query[7] == MODBUS_FC_READ_COILS ||
                                    query[7] == MODBUS_FC_READ_DISCRETE_INPUTS ||
                                    query[7] == MODBUS_FC_READ_HOLDING_REGISTERS ||
                                    query[7] == MODBUS_FC_READ_INPUT_REGISTERS ||
                                    query[7] == MODBUS_FC_WRITE_AND_READ_REGISTERS
                                ) 
                                {
                                    tmpstatus = get_io_status();
                                    // Extract bytes from uint32_t (LSB first)
                                    ut_bits_tab[0] = tmpstatus & 0x000000FF;           // Bits 0-7
                                    ut_bits_tab[1] = (tmpstatus >> 8) & 0x000000FF;    // Bits 8-15
                                    ut_bits_tab[2] = (tmpstatus >> 16) & 0x000000FF;   // Bits 16-23
                                    
                                    // For discrete inputs as well
                                    memcpy(ut_input_bits_tab, ut_bits_tab, 3);
                                    
                                    for (int i=0; i<MAX_INPUT_OUTPUT; i++) 
                                    {
                                        if (is_bit_set(tmpstatus, i)) 
                                        {                    
                                            ut_holding_registers_tab[i] = 1; 
                                            ut_input_registers_tab[i] = 1;
                                        }
                                        else 
                                        {
                                            ut_holding_registers_tab[i] = 0; 
                                            ut_input_registers_tab[i] = 0;    
                                        }
                                    }
                                    
                                    // Initialize array to store Coils
                                    modbus_set_bits_from_bytes(mb_mapping->tab_bits, 0, MAX_INPUT_OUTPUT, ut_bits_tab);  
                                    // Initialize array to store Discrete Inputs
                                    modbus_set_bits_from_bytes(mb_mapping->tab_input_bits, 0, MAX_INPUT_OUTPUT, ut_input_bits_tab);
                                    //Initialize values of HOLDING REGISTERS 
                                    for (i = 0; i < MAX_INPUT_OUTPUT; i++) {
                                        mb_mapping->tab_registers[i] = ut_holding_registers_tab[i];
                                    }
                                    // Initialize values of INPUT REGISTERS 
                                    for (i = 0; i < MAX_INPUT_OUTPUT; i++) {
                                        mb_mapping->tab_input_registers[i] = ut_input_registers_tab[i];
                                    }
                                    
                                    rc = modbus_reply(ctx, query, MODBUS_TCP_MAX_ADU_LENGTH, mb_mapping);
                                    if (rc == -1) {
                                        break;
                                    }
                                }
                                else 
                                {
                                    if (query[7] == MODBUS_FC_WRITE_SINGLE_COIL || 
                                        query[7] == MODBUS_FC_WRITE_MULTIPLE_COILS) {
                                        
                                        memset(ut_bits_tab, 0, 3);
                                        for (int i = MAX_INPUT; i < MAX_INPUT_OUTPUT; i++) { // only check output
                                            if (mb_mapping->tab_bits[i]) {
                                                ut_bits_tab[i / 8] |= (1 << (i % 8));
                                            }
                                        }
                                        update_output_states();
                                        rc = modbus_reply(ctx, query, valread, mb_mapping);  // Ensure response is sent
                                        if (rc == -1) {
                                            break;
                                        }    
                                    }
                                    
                                    // Update holding registers if needed
                                    if (query[7] == MODBUS_FC_WRITE_SINGLE_REGISTER || 
                                        query[7] == MODBUS_FC_WRITE_MULTIPLE_REGISTERS ||
                                        query[7] == MODBUS_FC_WRITE_AND_READ_REGISTERS) {
                                        memcpy(ut_holding_registers_tab, mb_mapping->tab_registers, MAX_INPUT_OUTPUT * sizeof(uint16_t));
                                        update_register_output_states();
                                        rc = modbus_reply(ctx, query, MODBUS_TCP_MAX_ADU_LENGTH, mb_mapping);  // Ensure response is sent
                                        if (rc == -1) {
                                            dbg_printf("modbus_reply failed for WRITE_SINGLE_COIL\n");
                                            break;
                                        }
                                    }
                                }
                            } 
                            else if (valread == -1 && errno != EAGAIN && errno != EWOULDBLOCK) 
                            {
                                close(i);
                                FD_CLR(i, &active_fd_set);
                                break;
                            }
                        }
                    }    
                }
            }
            modbusstate = SM_ACCEPT;
            break;
        
        case SM_CLOSE_SOCK:
            if (server_socket != -1)
            {
                close(server_socket);
                server_socket = -1;
            }
            if (mb_mapping != NULL) 
            {
                modbus_mapping_free(mb_mapping);
                mb_mapping = NULL;
            }
            if (ctx != NULL) 
            {
                modbus_close(ctx);
                modbus_free(ctx);
                ctx = NULL;
            }
            modbusstate = SM_CREATE_SOCK;
            break;
        
        default:
            modbusstate = SM_CREATE_SOCK;
            mb_mapping = NULL;
            server_socket = -1;
            break;
    }
}

std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void modbus_server_thread()
{
    while (running)
    {
        modbus_server(); 
        usleep(10000);        
    }
}

void get_input_config_thread()
{
    while (running)
    {
        get_input_config();
        sleep(3);
    }
}



int main(void)
{
    get_modbus_parameters();
    std::thread t1(modbus_server_thread);
    std::thread t2(get_input_config_thread);

    t1.join();
    t2.join();
    return 0;   
}

