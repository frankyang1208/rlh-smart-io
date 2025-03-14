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
//LED PORT DEFINED  
#define LED_1       (116)   //PH4
#define LED_2       (135)   //PI7 
#define LED_3       (50)    //PD2 
#define LED_4       (40)    //PC8
#define LED_5       (60)    //PD12
#define LED_6       (72)    //PE8
#define LED_7       (128)   //PI0
#define LED_8       (108)   //PG12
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
//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PI7"  
#define LED_3S      "PD2"  
#define LED_4S      "PC8"
#define LED_5S      "PD12"
#define LED_6S      "PE8"
#define LED_7S      "PI0"
#define LED_8S      "PG12"
#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"


#define NUM_INPUT    8
#define MAX_CONNECTIONS 10
#define MODBUS_TCP_MAX_ADU_LENGTH 260

//#define DEBUG 1

#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

typedef struct
{
    int enable;
    int port;
    int func_1_address;
    int func_1_quantity;
    int func_2_address;
    int func_2_quantity;
    int func_3_address;
    int func_3_quantity;
    int func_4_address;
    int func_4_quantity;
    int invert[8];
} t_modbus;

t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint8_t  functions_changed = 0;

uint8_t  ut_bits_tab[NUM_INPUT]; //only one byte (total 8 channels)
uint8_t  ut_input_bits_tab[NUM_INPUT]; //only one byte (total 8 channels)
uint16_t ut_holding_registers_tab[NUM_INPUT];
uint16_t ut_input_registers_tab[NUM_INPUT];

bool is_bit_set(int number, int bit_position);
void set_bit(char *a, int i);
void clear_bit(char *a, int i);
int gpio_get_level(char *port, char *level);
unsigned char get_input_status(void);
void check_modbus_parameters(void);
void modbusdaemon(void);

 
//******************************************************************************
//  Function:       gpio_get_level
//  Description:    get the gpio level
//  Input:          number --  gpio number integer value. eg. gpio3_7 = 3*32+7
//                  level  --  1: high; 0: low. 
//  Output:          
//  Return:         int    --  return the result
//  Others:         NONE
//*******************************************************************************
int gpio_get_level(char *port, char *level)
{
    int  ret = 0;
    int  fd;
    char value_path[8] = { '\0' };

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
//  Function:       void get_input_status(void)
//  Description:    Get input sensor status by reading the GPIOs
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//******************************************************************************
unsigned char get_input_status(void)
{
    int  i;
    int  ret;
    unsigned char currentvalue = 0;
    
    // read back level '0': low; '1': high
    char clevel = 0;
    char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S};
  
    currentvalue = 0;
    for (i=0; i<8; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_in_s[i], &clevel);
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
    return currentvalue;
}


bool is_bit_set(int number, int bit_position) {
    return (number & (1 << bit_position)) != 0;
}

void set_bit(char *a, int i)
{
    *a |= (1<<i);
}

void clear_bit(char *a, int i)
{
    *a &= (~(1<<i));
}


void check_modbus_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    int i;
    int modbus_changed = 0;
    int input_changed = 0;
  
    static time_t checkstart = 0;
    static bool firsttime = true;
 
    if (time(NULL) - checkstart > 2)
    {
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");

        if (mysql_query(&mysql, "select modbus,input from updated;") == 0) 
        { 
            res = mysql_store_result(&mysql);
            row = mysql_fetch_row(res);
            if (row[0] != NULL) {
                modbus_changed = atoi(row[0]);
            }
            if (row[1] != NULL) {
                input_changed = atoi(row[1]);
            }
            mysql_free_result(res);
        }
         
        if (modbus_changed == 1 || input_changed == 1 || firsttime == true) 
        {
            mysql_query(&mysql, "UPDATE updated set modbus=0,input=0;");

            if (mysql_query(&mysql, "select * from modbus_conf for update;") == 0)  //sucess return 0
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

            if (mysql_query(&mysql, "select * from modbus_func_conf for update;") == 0)  //sucess return 0
            { 
                res = mysql_store_result(&mysql);
                row = mysql_fetch_row(res);
                if (row[0] != NULL) 
                {
                    modbus.func_1_address = atoi(row[0]);
                    if (modbus.func_1_address != pre_modbus.func_1_address) 
                        functions_changed = 1;
                }
                if (row[1] != NULL) 
                {
                    modbus.func_1_quantity = atoi(row[1]);
                    if (modbus.func_1_quantity != pre_modbus.func_1_quantity) 
                        functions_changed = 1;
                }
                
                if (row[2] != NULL) 
                {
                    modbus.func_2_address = atoi(row[2]);
                    if (modbus.func_2_address != pre_modbus.func_2_address) 
                        functions_changed = 1;
                }
                if (row[3] != NULL) 
                {
                    modbus.func_2_quantity = atoi(row[3]);
                    if (modbus.func_2_quantity != pre_modbus.func_2_quantity) 
                        functions_changed = 1;
                }
                
                if (row[4] != NULL) 
                {
                    modbus.func_3_address = atoi(row[4]);
                    if (modbus.func_3_address != pre_modbus.func_3_address) 
                        functions_changed = 1;
                }
                if (row[5] != NULL) 
                {
                    modbus.func_3_quantity = atoi(row[5]);
                    if (modbus.func_3_quantity != pre_modbus.func_3_quantity) 
                        functions_changed = 1;
                }
                
                if (row[6] != NULL) 
                {
                    modbus.func_4_address = atoi(row[6]);
                    if (modbus.func_4_address != pre_modbus.func_4_address) 
                        functions_changed = 1;
                }
                if (row[7] != NULL) 
                {
                    modbus.func_4_quantity = atoi(row[7]);
                    if (modbus.func_4_quantity != pre_modbus.func_4_quantity) 
                        functions_changed = 1;
                }
                
                mysql_free_result(res);
            }
            
            if (mysql_query(&mysql, "SELECT invert FROM input LIMIT 8;") == 0) { // Success
                res = mysql_store_result(&mysql);
                if (res) {
                    int i=0;
                    while ((row = mysql_fetch_row(res))) { 
                        modbus.invert[i] = (row[0] != NULL) ? atoi(row[0]) : 0; 
                        i++;
                    }
                    mysql_free_result(res);
                }
            } 
            pre_modbus = modbus;
        }
        if (firsttime == true) 
        {
            functions_changed = 1;
        }
        firsttime = false;
        mysql_close(&mysql);  //close mysql connection
        checkstart = time(NULL);
    }
}


void modbusdaemon(void)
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
    int                     rc;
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
    
    unsigned char  tmpstatus;
    unsigned char  value;
    
    switch (modbusstate)
    {
        case SM_PREPARE:
            sleep(2);  ////have to wait the main app (systemd) to initilize the IO port first.
            modbusstate = SM_CHECK_UPDATED;
            //break;
            
        case SM_CHECK_UPDATED:
            //check_modbus_parameters();
            if (modbus.enable) 
            {
                if (tempport != modbus.port) 
                {
                    if (server_socket != -1) 
                    {
                        close(server_socket);
                        server_socket = -1;
                    }
                    
                    if (ctx != NULL) 
                    {
                        modbus_close(ctx);
                        modbus_free(ctx);
                        ctx = NULL;
                    }
                    tempport = modbus.port;
                    modbusstate = SM_CREATE_SOCK;
                    dbg_printf("go to SM_CREATE_SOCK\n");
                }
                else 
                {  //modbus.enable and modbus.port are same as before.
                    if (server_socket == -1) 
                    {
                        modbusstate = SM_CREATE_SOCK;
                        dbg_printf("go to SM_CREATE_SOCK\n");
                    }
                    else 
                    { 
                        if (functions_changed == 0 && mb_mapping != NULL)
                            modbusstate = SM_GET_APP_VALUE;
                        else 
                            modbusstate = SM_SET_MB_MAPPING;
                    }
                }
            }
            else 
            {
                if (server_socket != -1)
                    modbusstate = SM_CLOSE_SOCK;
                else 
                    modbusstate = SM_PREPARE;
            }
            break;
  
        case SM_CREATE_SOCK:
            //  Initialize modbus TCP context
            if (ctx != NULL) { 
                modbus_close(ctx);
                modbus_free(ctx);
            }
            ctx = modbus_new_tcp(NULL, modbus.port); //return modbus_t *ctx
            if (ctx == NULL) 
            {
                modbusstate = SM_PREPARE;    
            }
            else {
                modbusstate = SM_LISTEN;    
            }
            dbg_printf("created sock!\n");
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
                fcntl(server_socket, F_SETFL, fcntl(server_socket, F_GETFL) | O_NONBLOCK); 
                FD_ZERO(&active_fd_set);
                FD_SET(server_socket, &active_fd_set);
                if (functions_changed == 0 && mb_mapping != NULL)
                    modbusstate = SM_GET_APP_VALUE;
                else 
                    modbusstate = SM_SET_MB_MAPPING;
            }
            break;
            
        case SM_SET_MB_MAPPING:
            functions_changed = 0;
            if (mb_mapping != NULL) {
                modbus_mapping_free(mb_mapping);
                mb_mapping = NULL;
            }
            //header_length = modbus_get_header_length(ctx);
            //modbus_set_debug(ctx, TRUE);
            // Allocate and initialize modbus mapping
            mb_mapping = modbus_mapping_new_start_address(
                    modbus.func_1_address, 
                    modbus.func_1_quantity,
                    modbus.func_2_address, 
                    modbus.func_2_quantity,
                    modbus.func_3_address, 
                    modbus.func_3_quantity,
                    modbus.func_4_address,
                    modbus.func_4_quantity); 
            if (mb_mapping == NULL) 
                modbusstate = SM_PREPARE;
            else 
                modbusstate = SM_GET_APP_VALUE;
            break;        
            
        case SM_GET_APP_VALUE:
            tmpstatus = get_input_status();
            //tmpstatus            = 0xff;  //for debug
            ut_bits_tab[0]       = tmpstatus; //only one byte (total 8 channels)
            ut_input_bits_tab[0] = tmpstatus; //only one byte (total 8 channels)
            //dbg_printf("Modbus TCP step-1\n");
            for (int i=0; i<NUM_INPUT; i++) 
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
            modbus_set_bits_from_bytes(
                mb_mapping->tab_bits, 0, modbus.func_1_quantity, ut_bits_tab);  
            // Initialize array to store Discrete Inputs
            modbus_set_bits_from_bytes(
                mb_mapping->tab_input_bits, 0, modbus.func_2_quantity, ut_input_bits_tab);
            //Initialize values of HOLDING REGISTERS 
            for (i = 0; i < modbus.func_4_quantity; i++) {
                mb_mapping->tab_registers[i] = ut_holding_registers_tab[i];
            }
            // Initialize values of INPUT REGISTERS 
            for (i = 0; i < modbus.func_4_quantity; i++) {
                mb_mapping->tab_input_registers[i] = ut_input_registers_tab[i];
            }
            modbusstate = SM_ACCEPT;
            //break;             
            
        case SM_ACCEPT:    
            while(1) 
            {
                read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set 
                timeout.tv_sec = 0;  //every loop, we need assign timeout again
                timeout.tv_usec = 1000;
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
                            valread = modbus_receive(ctx, query);
                            if (valread > 0) 
                            {
                                rc = modbus_reply(ctx, query, rc, mb_mapping);
                                if (rc == -1) {
                                    break;
                                }
                            } 
                            else if (valread == -1 && errno != EAGAIN && errno != EWOULDBLOCK) 
                            {
                                dbg_printf("Client disconnected\n");
                                close(i);
                                FD_CLR(i, &active_fd_set);
                                break;
                            }
                        }
                    }    
                }
            }
            modbusstate = SM_CHECK_UPDATED;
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
    functions_changed = 1;
    
    while(1) 
    { 
    	//dbg_printf("modbus.enable : %d\n", modbus.enable);
        //dbg_printf("modbus.port : %d\n", modbus.port);
        check_modbus_parameters();
        modbusdaemon();
    } 
    return 0;   
}

