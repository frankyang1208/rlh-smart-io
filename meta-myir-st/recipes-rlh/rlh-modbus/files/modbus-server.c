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

#define NUM_OUTPUTS    8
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

// GPIO ports for outputs (LEDs)
const char *output_ports[NUM_OUTPUTS] = {
    "PD0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7" , "PE11" 
};

// GPIO ports for outputs (LEDs)
const char *led_ports[NUM_OUTPUTS] = {
    "PH4", "PI7" , "PD2" , "PC8","PD12", "PE8","PI0","PG12"
};

  
typedef struct
{
    int enable;
    int port;
    int func_5_address;
    int func_6_address;
} t_modbus;

t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint8_t  functions_changed = 0;

uint8_t  ut_bits_tab[NUM_OUTPUTS]; // Coils (discrete outputs)
uint16_t ut_holding_registers_tab[NUM_OUTPUTS]; // Holding registers
int gpio_set_level(const char *port, bool level);
void check_modbus_parameters(void);
void modbus_server(void);

 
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
    for (int i = 0; i < NUM_OUTPUTS; i++) {
        gpio_set_level(output_ports[i], ut_bits_tab[i]);
        gpio_set_level(led_ports[i], ut_bits_tab[i]);
    }
}

// Update GPIO states for holding register outputs
void update_register_output_states() {
    for (int i = 0; i < NUM_OUTPUTS; i++) {
        gpio_set_level(output_ports[i], ut_holding_registers_tab[i] != 0);
        gpio_set_level(led_ports[i], ut_holding_registers_tab[i] != 0);
    }
}


void check_modbus_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    int i;
    int changed = 0;
  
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

        if (mysql_query(&mysql, "select modbus from updated;") == 0) 
        { 
            res = mysql_store_result(&mysql);
            row = mysql_fetch_row(res);
            if (row[0] != NULL) {
                changed = atoi(row[0]);
            }
            mysql_free_result(res);
        }
         
        if (changed == 1 || firsttime == true) 
        {
            mysql_query(&mysql, "UPDATE updated set modbus=0;");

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
                if (row[8] != NULL) 
                {
                    modbus.func_5_address = atoi(row[8]);
                    if (modbus.func_5_address != pre_modbus.func_5_address) 
                        functions_changed = 1;
                }
                
                if (row[10] != NULL) 
                {
                    modbus.func_6_address = atoi(row[10]);
                    if (modbus.func_6_address != pre_modbus.func_6_address) 
                        functions_changed = 1;
                }
               
                mysql_free_result(res);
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
                            modbusstate = SM_ACCEPT;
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
                    modbusstate = SM_ACCEPT;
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
                    modbus.func_5_address,  NUM_OUTPUTS,   // Coils (discrete outputs)
                    0, 0,                                  // Discrete inputs
                    modbus.func_6_address,  NUM_OUTPUTS,   // Holding registers
                    0, 0                                   // Input registers
                    );
            if (mb_mapping == NULL) 
                modbusstate = SM_PREPARE;
            else {
                // Initialize coils and registers
                memset(mb_mapping->tab_bits, 0, NUM_OUTPUTS);
                memset(mb_mapping->tab_registers, 0, NUM_OUTPUTS * sizeof(uint16_t));
                //modbusstate = SM_GET_APP_VALUE;
                modbusstate = SM_ACCEPT;
            }
            break;        
            
        //case SM_GET_APP_VALUE:
        //    //tmpstatus = get_input_status();
        //    tmpstatus            = 0xff;  //for debug
        //    ut_bits_tab[0] = tmpstatus; // only one byte (total 8 channels)
        //    ut_holding_registers_tab[0] = tmpstatus; // only one byte (total 8 channels)
        //    
        //    modbusstate = SM_ACCEPT;
        //    //break;             
            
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
                                    // Update GPIO states based on coil writes
                                    if (query[1] == MODBUS_FC_WRITE_SINGLE_COIL || 
                                        query[1] == MODBUS_FC_WRITE_MULTIPLE_COILS) {
                                        memcpy(ut_bits_tab, mb_mapping->tab_bits, NUM_OUTPUTS);
                                        update_output_states();
                                    }
                                    
                                    // Update holding registers if needed
                                    if (query[1] == MODBUS_FC_WRITE_SINGLE_REGISTER || 
                                        query[1] == MODBUS_FC_WRITE_MULTIPLE_REGISTERS) {
                                        memcpy(ut_holding_registers_tab, mb_mapping->tab_registers, NUM_OUTPUTS * sizeof(uint16_t));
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
        modbus_server();
    } 
    return 0;   
}

