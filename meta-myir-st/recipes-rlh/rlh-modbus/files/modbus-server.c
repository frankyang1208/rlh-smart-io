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

#define OUTPUT_1S     "PG7" 
#define OUTPUT_2S     "PE11"
#define OUTPUT_3S     "PE0"
#define OUTPUT_4S     "PD15" 
#define OUTPUT_5S     "PI2"
#define OUTPUT_6S     "PC13"
#define OUTPUT_7S     "PE10" 
#define OUTPUT_8S     "PD14" 
//LED PORT DEFINED
#define LED_1S        "PH4"
#define LED_2S        "PD2"  
#define LED_3S        "PD12"  
#define LED_4S        "PI0"
#define LED_5S        "PI7"
#define LED_6S        "PC8"
#define LED_7S        "PE8"
#define LED_8S        "PG12"
#define ALARM_PORTS   "PE9"
#define SYSTEM_LEDS   "PH12"

#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

const char *output_ports[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
const char *led_ports[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

  
typedef struct
{
    int enable;
    int port;
    int func_5_address;
    int func_6_address;
} t_modbus;

t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint8_t  parameters_changed = 0;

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
    static uint8_t  ut_bits_tab_pre[NUM_OUTPUTS] = {0}; // Coils (discrete outputs)
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        return;
    }

    if (mysql_query(&mysql, "use smart_db;")) {
        mysql_close(&mysql);
        return;
    }
    
    for (int i = 0; i < NUM_OUTPUTS; i++) {
        if (ut_bits_tab[i] != ut_bits_tab_pre[i]) {
            ut_bits_tab_pre[i] = ut_bits_tab[i];
            gpio_set_level(output_ports[i], ut_bits_tab[i]);
            gpio_set_level(led_ports[i], ut_bits_tab[i]);
            char sql[100];
            snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('Modbus: Relay %d was triggered by Modbus!')", i+1);
            mysql_query(&mysql, sql);
            mysql_query(&mysql, "UPDATE updated SET status=1");
            snprintf(sql, sizeof(sql), "UPDATE output SET status=%d where id=%d", ut_bits_tab[i], i);
            mysql_query(&mysql, sql);
        }
    }
    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
    mysql_close(&mysql);
}

// Update GPIO states for holding register outputs
void update_register_output_states() {
    static uint16_t ut_holding_registers_tab_pre[NUM_OUTPUTS] = {0}; // Holding registers
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        return;
    }

    if (mysql_query(&mysql, "use smart_db;")) {
        mysql_close(&mysql);
        return;
    }
    
    for (int i = 0; i < NUM_OUTPUTS; i++) {
        if (ut_holding_registers_tab[i] != ut_holding_registers_tab_pre[i]) {
            ut_holding_registers_tab_pre[i] = ut_holding_registers_tab[i];
            gpio_set_level(output_ports[i], ut_holding_registers_tab[i] != 0);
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
    int changed = 0;
  
    static time_t checkstart = 0;
    static bool firsttime = true;
 
    if (time(NULL) - checkstart > 2 || firsttime == true)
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
            mysql_query(&mysql, "UPDATE updated SET modbus=0;");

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

            if (mysql_query(&mysql, "select * from modbus_func_conf;") == 0)  //sucess return 0
            { 
                res = mysql_store_result(&mysql);
                row = mysql_fetch_row(res);
                if (row[8] != NULL) 
                {
                    modbus.func_5_address = atoi(row[8]);
                }
                
                if (row[10] != NULL) 
                {
                    modbus.func_6_address = atoi(row[10]);
                }
               
                mysql_free_result(res);
            }
            parameters_changed = 1;
            firsttime = false;
        }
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
    
    unsigned char  tmpstatus;
    unsigned char  value;
    
    check_modbus_parameters();
    
    switch (modbusstate)
    {
        case SM_PREPARE:
            sleep(2);  ////have to wait the main app (systemd) to initilize the IO port first.
            modbusstate = SM_CHECK_UPDATED;
            //break;
            
        case SM_CHECK_UPDATED:
            if (parameters_changed == 1) {
                //dbg_printf("parameters_changed\n");
                //dbg_printf("modbus.enable: %d\n", modbus.enable);
                parameters_changed = 0;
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
            }
        
            if (modbus.enable) 
            {
                if (server_socket == -1) 
                {
                    modbusstate = SM_CREATE_SOCK;
                    dbg_printf("go to SM_CREATE_SOCK\n");
                }
                else 
                { 
                    if (mb_mapping != NULL)
                        modbusstate = SM_ACCEPT;
                    else 
                        modbusstate = SM_SET_MB_MAPPING;
                }
            }
            else 
                modbusstate = SM_CHECK_UPDATED;
            break;
  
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
                    modbus.func_5_address,  NUM_OUTPUTS,   // Coils (discrete outputs)
                    0, 0,                                  // Discrete inputs
                    modbus.func_6_address,  NUM_OUTPUTS,   // Holding registers
                    0, 0                                   // Input registers
                    );
            /* The first value of each array is accessible from the 0 address. */
            //mb_mapping = modbus_mapping_new(
            //    modbus.func_5_address + NUM_OUTPUTS,
            //    modbus.func_5_address + NUM_OUTPUTS,
            //    modbus.func_6_address + NUM_OUTPUTS,
            //    modbus.func_6_address + NUM_OUTPUTS
            //);        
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
            
        case SM_ACCEPT:  
            while(1) 
            {
                check_modbus_parameters();
                if (parameters_changed == 1) 
                    break;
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
                            memset(query, 0, sizeof(query));
                            valread = modbus_receive(ctx, query);
                            if (valread > 0) 
                            {
                                rc = modbus_reply(ctx, query, rc, mb_mapping);
                                if (rc == -1) {
                                    break;
                                }
                                // Update GPIO states based on coil writes
                                if (query[7] == MODBUS_FC_WRITE_SINGLE_COIL || 
                                    query[7] == MODBUS_FC_WRITE_MULTIPLE_COILS) {
                                    memcpy(ut_bits_tab, mb_mapping->tab_bits, NUM_OUTPUTS);
                                    update_output_states();
                                }
                                
                                // Update holding registers if needed
                                if (query[7] == MODBUS_FC_WRITE_SINGLE_REGISTER || 
                                    query[7] == MODBUS_FC_WRITE_MULTIPLE_REGISTERS) {
                                    memcpy(ut_holding_registers_tab, mb_mapping->tab_registers, NUM_OUTPUTS * sizeof(uint16_t));
                                    update_register_output_states();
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
    
    //dbg_printf("start Modbus server ...\n");
    //dbg_printf("Modbus enable: %d   Port = %d\n", modbus.enable, modbus.port);
    //dbg_printf("modbus.func_5_address: %d   modbus.func_6_address = %d\n", modbus.func_5_address, modbus.func_6_address);
    while(1) 
    { 
        modbus_server();
    } 
    return 0;   
}

