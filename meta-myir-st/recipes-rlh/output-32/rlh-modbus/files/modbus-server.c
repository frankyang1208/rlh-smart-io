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

#define MAX_CONNECTIONS 10
#define MODBUS_TCP_MAX_ADU_LENGTH 260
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



//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
#define OUTPUT_1     (64)     //PE0    
#define OUTPUT_2     (63)     //PD15 
#define OUTPUT_3     (130)    //PI2
#define OUTPUT_4     (45)     //PC13  
#define OUTPUT_5     (74)     //PE10 
#define OUTPUT_6     (62)     //PD14
#define OUTPUT_7     (103)    //PG7 
#define OUTPUT_8     (75)     //PE11 

#define OUTPUT_9     (64)     //PE0    
#define OUTPUT_10    (63)     //PD15 
#define OUTPUT_11    (130)    //PI2
#define OUTPUT_12    (45)     //PC13  
#define OUTPUT_13    (74)     //PE10 
#define OUTPUT_14    (62)     //PD14
#define OUTPUT_15    (103)    //PG7 
#define OUTPUT_16    (75)     //PE11 

#define OUTPUT_17    (64)     //PE0    
#define OUTPUT_18    (63)     //PD15 
#define OUTPUT_19    (130)    //PI2
#define OUTPUT_20    (45)     //PC13  
#define OUTPUT_21    (74)     //PE10 
#define OUTPUT_22    (62)     //PD14
#define OUTPUT_23    (103)    //PG7 
#define OUTPUT_24    (75)     //PE11 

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

#define ALARM_PORT  (73)    //PE9
#define SYSTEM_LED  (124)   //PH12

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

#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

const char *gpio_ports[24] = {OUTPUT_1S,  OUTPUT_2S,  OUTPUT_3S,  OUTPUT_4S,  OUTPUT_5S,  OUTPUT_6S,  OUTPUT_7S,  OUTPUT_8S,
                            OUTPUT_9S,  OUTPUT_10S, OUTPUT_11S, OUTPUT_12S, OUTPUT_13S, OUTPUT_14S, OUTPUT_15S, OUTPUT_16S,
                            OUTPUT_17S, OUTPUT_18S, OUTPUT_19S, OUTPUT_20S, OUTPUT_21S, OUTPUT_22S, OUTPUT_23S, OUTPUT_24S
                           };
const char *led_ports[26] = {LED_1S,  LED_2S,  LED_3S,  LED_4S,  LED_5S,  LED_6S,  LED_7S,  LED_8S,
                           LED_9S,  LED_10S, LED_11S, LED_12S, LED_13S, LED_14S, LED_15S, LED_16S,
                           LED_17S, LED_18S, LED_19S, LED_20S, LED_21S, LED_22S, LED_23S, LED_24S,
                           ALARM_PORTS,SYSTEM_LEDS
                          };
  
typedef struct
{
    int enable;
    int port;
    int func_1_address;
    int func_2_address;
    int func_3_address;
    int func_4_address;
} t_modbus;

t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint8_t  parameters_changed = 0;

// Updated arrays to support 24 channels (3 bytes for bits)
uint8_t  ut_bits_tab[3];      // 24 channels = 3 bytes         
uint8_t  ut_input_bits_tab[3];  // 24 channels = 3 bytes
uint16_t ut_holding_registers_tab[24];  // 24 holding registers
uint16_t ut_input_registers_tab[24];    // 24 input registers

int gpio_set_level(const char *port, bool level);
int gpio_get_level(const char *port, char *level);
uint32_t get_io_status(void);
void check_modbus_parameters(void);
void modbus_server(void);
void set_bit(uint32_t  *a, int i);
void clear_bit(uint32_t  *a, int i);
bool is_bit_set(uint32_t a, int bit_position);

bool is_bit_set(uint32_t number, int bit_position) {
    return (number & (1UL << bit_position)) != 0;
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
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        return;
    }

    if (mysql_query(&mysql, "use smart_db;")) {
        mysql_close(&mysql);
        return;
    }
    
    for (int i = 0; i < 24; i++) {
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
            snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('Modbus: Relay %d was triggered by Modbus!')", i+1);
            mysql_query(&mysql, sql);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
            snprintf(sql, sizeof(sql), "UPDATE output SET status=%d where id=%d", current_bit, i);
            mysql_query(&mysql, sql);
        }
    }
    mysql_close(&mysql);
}

// Update GPIO states for holding register outputs
void update_register_output_states() {
    static uint16_t ut_holding_registers_tab_pre[24] = {0}; // Holding registers
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        return;
    }

    if (mysql_query(&mysql, "use smart_db;")) {
        mysql_close(&mysql);
        return;
    }
    
    for (int i = 0; i < 24; i++) {
        if (ut_holding_registers_tab[i] != ut_holding_registers_tab_pre[i]) {
            ut_holding_registers_tab_pre[i] = ut_holding_registers_tab[i];
            gpio_set_level(gpio_ports[i], ut_holding_registers_tab[i] != 0);
            gpio_set_level(led_ports[i], ut_holding_registers_tab[i] != 0);
            char sql[100];
            snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('Modbus: Relay %d was triggered by Modbus!')", i+1);
            mysql_query(&mysql, sql);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
            //mysql_query(&mysql, "UPDATE updated SET status=1");
            snprintf(sql, sizeof(sql), "UPDATE output SET status=%d where id=%d", ut_holding_registers_tab[i] != 0, i);
            mysql_query(&mysql, sql);
        }
    }
    mysql_close(&mysql);
}


void check_modbus_parameters(void)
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
        //parameters_changed = 1;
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

//******************************************************************************
//  Function:       uint32_t get_io_status(void)
//  Description:    Get input sensor status by reading the GPIOs (24-bit)
//******************************************************************************
uint32_t get_io_status(void)
{
    int i;
    int ret;
    uint32_t currentvalue = 0;

    char clevel = 0;

    for (i = 0; i < 24; i++) 
    {
        clevel = '0';

        ret = gpio_get_level(gpio_ports[i], &clevel);
        if (ret < 0) {
            continue;
        }

        if (clevel == '1')  // physical ON
        {
            currentvalue |= (1UL << i);
        }
        else  // '0' → OFF
        {
            currentvalue &= ~(1UL << i);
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
    
    static time_t           checkstart;
    struct timeval          timeout = {3, 0};  //初始化超时时间3 seconds
    int                     header_length;
    int                     rc = 0;
    int                     i;
    
    static enum _ModbusState
    {
        //SM_INIT_MYSQL ,
        SM_PREPARE = 0,
        SM_CHECK_UPDATED,
        SM_CREATE_SOCK,
        SM_LISTEN,
        SM_SET_MB_MAPPING,
        SM_GET_APP_VALUE,
        SM_ACCEPT,
        SM_CLOSE_SOCK
        //SM_CLOSE_MODBUS
    } modbusstate = SM_PREPARE;
    
    uint32_t  tmpstatus;
    unsigned char  value;
    
    //check_modbus_parameters();
    
    switch (modbusstate)
    {
        case SM_PREPARE:
            modbusstate = SM_CREATE_SOCK;

        case SM_CREATE_SOCK:
            //  Initialize modbus TCP context
            if (ctx != NULL) { 
                modbus_close(ctx);
                modbus_free(ctx);
            }
            ctx = modbus_new_tcp(NULL, modbus.port); //return modbus_t *ctx
            if (ctx == NULL) 
                modbusstate = SM_PREPARE;    
            else
                modbusstate = SM_LISTEN;    
            break;
            
        case SM_LISTEN:    
            // Create and start a TCP Modbus server
            server_socket = modbus_tcp_listen(ctx, MAX_CONNECTIONS);
            if (server_socket == -1) 
            {
                if (time(NULL) - checkstart > 10) 
                {
	      		    dbg_printf("Unable to listen on port: %s\n", modbus_strerror(errno));
                    modbusstate = SM_PREPARE;
                    checkstart = time(NULL);
	      		}
            }
            else 
            {
                FD_ZERO(&active_fd_set);
                FD_SET(server_socket, &active_fd_set);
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
                    modbus.func_1_address,  24,   // Coils (discrete outputs)
                    modbus.func_2_address,  24,   // Discrete inputs
                    modbus.func_3_address,  24,   // Holding registers
                    modbus.func_4_address,  24    // Input registers
                    );
            
            if (mb_mapping == NULL) {
                modbusstate = SM_PREPARE;
            }
            else {
                // Initialize coils and registers
                memset(mb_mapping->tab_bits, 0, 24);
                memset(mb_mapping->tab_input_bits, 0, 24);
                memset(mb_mapping->tab_registers, 0, 24 * sizeof(uint16_t));
                memset(mb_mapping->tab_input_registers, 0, 24 * sizeof(uint16_t));
                modbusstate = SM_ACCEPT;
            }
            break;        
            
        case SM_ACCEPT:  
            while(1) 
            {
                read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set 
                timeout.tv_sec = 1;  //every loop, we need assign timeout again
                timeout.tv_usec = 5000;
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
                    usleep(10000); // Sleep 10ms on timeout to prevent spinning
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
                                    ut_bits_tab[0] = tmpstatus & 0xFF;           // Bits 0-7
                                    ut_bits_tab[1] = (tmpstatus >> 8) & 0xFF;    // Bits 8-15
                                    ut_bits_tab[2] = (tmpstatus >> 16) & 0xFF;   // Bits 16-23
                                    
                                    // For discrete inputs as well
                                    memcpy(ut_input_bits_tab, ut_bits_tab, 3);
                                    
                                    for (int i=0; i<24; i++) 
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
                                    modbus_set_bits_from_bytes(mb_mapping->tab_bits, 0, 24, ut_bits_tab);  
                                    // Initialize array to store Discrete Inputs
                                    modbus_set_bits_from_bytes(mb_mapping->tab_input_bits, 0, 24, ut_input_bits_tab);
                                    //Initialize values of HOLDING REGISTERS 
                                    for (i = 0; i < 24; i++) {
                                        mb_mapping->tab_registers[i] = ut_holding_registers_tab[i];
                                    }
                                    // Initialize values of INPUT REGISTERS 
                                    for (i = 0; i < 24; i++) {
                                        mb_mapping->tab_input_registers[i] = ut_input_registers_tab[i];
                                    }
                                    
                                    rc = modbus_reply(ctx, query, valread, mb_mapping);
                                    if (rc == -1) {
                                        break;
                                    }
                                }
                                else 
                                {
                                    if (query[7] == MODBUS_FC_WRITE_SINGLE_COIL || 
                                        query[7] == MODBUS_FC_WRITE_MULTIPLE_COILS) {
                                        //memcpy(ut_bits_tab, mb_mapping->tab_bits, 3);
                                        memset(ut_bits_tab, 0, 3);
                                        for (int i = 0; i < 24; i++) {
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
                                        memcpy(ut_holding_registers_tab, mb_mapping->tab_registers, 24 * sizeof(uint16_t));
                                        update_register_output_states();
                                        rc = modbus_reply(ctx, query, valread, mb_mapping);  // Ensure response is sent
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
                            else if (valread == 0) {
                                close(i);
                                FD_CLR(i, &active_fd_set);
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
            modbusstate = SM_PREPARE;
            break;
        
        default:
            modbusstate = SM_PREPARE;
            mb_mapping = NULL;
            server_socket = -1;
            break;
    }
}



int main(void)
{
    
    check_modbus_parameters();
    while(1) 
    { 
        modbus_server();
        usleep(10000);
    } 
    return 0;   
}

