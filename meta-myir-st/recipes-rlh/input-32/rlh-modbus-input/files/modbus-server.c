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

#define MAX_CONNECTIONS 10
#define MODBUS_TCP_MAX_ADU_LENGTH 260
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


//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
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
//LED PORT DEFINED  
#define LED_1       (116)   //PH4
#define LED_2       (135)   //PI7 
#define LED_3       (50)    //PD2 
#define LED_4       (40)    //PC8
#define LED_5       (60)    //PD12
#define LED_6       (72)    //PE8
#define LED_7       (128)   //PI0
#define LED_8       (108)   //PG12

#define LED_9       (116)   //PH4
#define LED_10       (135)   //PI7 
#define LED_11       (50)    //PD2 
#define LED_12       (40)    //PC8
#define LED_13       (60)    //PD12
#define LED_14       (72)    //PE8
#define LED_15       (128)   //PI0
#define LED_16       (108)   //PG12

#define LED_17       (116)   //PH4
#define LED_18       (135)   //PI7 
#define LED_19       (50)    //PD2 
#define LED_20       (40)    //PC8
#define LED_21       (60)    //PD12
#define LED_22       (72)    //PE8
#define LED_23       (128)   //PI0
#define LED_24       (108)   //PG12
#define ALARM_PORT  (73)    //PE9
#define SYSTEM_LED  (124)   //PH12
                    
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
//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PI7"  
#define LED_3S      "PD2"  
#define LED_4S      "PC8"
#define LED_5S      "PD12"
#define LED_6S      "PE8"
#define LED_7S      "PI0"
#define LED_8S      "PG12"

#define LED_9S      "PH4"
#define LED_10S      "PI7"  
#define LED_11S      "PD2"  
#define LED_12S      "PC8"
#define LED_13S      "PD12"
#define LED_14S      "PE8"
#define LED_15S      "PI0"
#define LED_16S      "PG12"

#define LED_17S      "PH4"
#define LED_18S      "PI7"  
#define LED_19S      "PD2"  
#define LED_20S      "PC8"
#define LED_21S      "PD12"
#define LED_22S      "PE8"
#define LED_23S      "PI0"
#define LED_24S      "PG12"

#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

//#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

const char *gpio_ports[24] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S,
                              INPUT_9S,INPUT_10S,INPUT_11S,INPUT_12S,INPUT_13S,INPUT_14S,INPUT_15S,INPUT_16S,
                              INPUT_17S,INPUT_18S,INPUT_19S,INPUT_20S,INPUT_21S,INPUT_22S,INPUT_23S,INPUT_24S
};
const char *led_ports[26] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,
                             LED_9S,LED_10S,LED_11S,LED_12S,LED_13S,LED_14S,LED_15S,LED_16S,
                             LED_17S,LED_18S,LED_19S,LED_20S,LED_21S,LED_22S,LED_23S,LED_24S,
                             ALARM_PORTS,SYSTEM_LEDS};

  
typedef struct
{
    int enable;
    int port;
    int func_1_address;
    int func_2_address;
    int func_3_address;
    int func_4_address;
    int invert[24];
} t_modbus;

t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint8_t  parameters_changed = 0;

uint8_t  ut_bits_tab[24]; //only one byte (total 8 channels)
uint8_t  ut_input_bits_tab[24]; //only one byte (total 8 channels)
uint16_t ut_holding_registers_tab[24];
uint16_t ut_input_registers_tab[24];

int gpio_get_level(const char *port, char *level);
uint32_t get_io_status(void);
void check_modbus_parameters(void);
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
    
    if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 24;") == 0) { // Success
        res = mysql_store_result(&mysql);
        if (res) {
            int i=0;
            while ((row = mysql_fetch_row(res))) { 
                modbus.invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                i++;
                if (i>24) break;
            }
            mysql_free_result(res);
        }
    } 
    
    mysql_close(&mysql);  //close mysql connection
}


void check_input_parameters(void)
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
    
    if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 24;") == 0) { // Success
        res = mysql_store_result(&mysql);
        if (res) {
            int i=0;
            while ((row = mysql_fetch_row(res))) { 
                modbus.invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                i++;
                if (i>24) break;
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
    uint32_t currentvalue = 0xffff;
    
    // read back level '0': low; '1': high
    char clevel = 0;
    for (i=0; i<24; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_ports[i], &clevel);
        if (ret < 0) {
            continue;
        }
        if (modbus.invert[i] == 0) 
        {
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
            if(clevel == '1')  // physical OFF
            {
                set_bit(&currentvalue, i);
            }
            else if (clevel == '0') //physical ON
            {
                clear_bit(&currentvalue, i);
            }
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
    uint32_t  value;
    
    //check_modbus_parameters();
    
    switch (modbusstate)
    {
        case SM_PREPARE:
            sleep(2);  ////have to wait the main app (systemd) to initilize the IO port first.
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
                // Set server socket to non-blocking mode
                //fcntl(server_socket, F_SETFL, fcntl(server_socket, F_GETFL) | O_NONBLOCK); 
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
                                dbg_printf("RECEIVED REQUEST valread = %d\n", valread);
                                for (int i=0; i<valread; i++) {
                                    dbg_printf("%d ",  query[i]);
                                }
                                dbg_printf("\n");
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
                                    
                                    rc = modbus_reply(ctx, query, MODBUS_TCP_MAX_ADU_LENGTH, mb_mapping);
                                    if (rc == -1) {
                                        break;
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
            modbusstate = SM_PREPARE;
            break;
        
        default:
            modbusstate = SM_PREPARE;
            mb_mapping = NULL;
            server_socket = -1;
            break;
    }
}


std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void check_input_parameter_thread()
{
    while (running)
    {
        check_input_parameters();
        sleep(3);
    }
}

void modbus_server_thread()
{
    while (running)
    {
        modbus_server();
        usleep(10000);
    }
}



int main(void)
{
    check_modbus_parameters();
    std::thread t1(check_input_parameter_thread);
    std::thread t2(modbus_server_thread);
    t1.join();
    t2.join();

    return 0;   
}

