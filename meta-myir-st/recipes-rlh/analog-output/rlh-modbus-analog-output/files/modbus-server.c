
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

//#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

#define METHOD_MODBUS       4   // Source value for DNP control in analog_output table
#define MAX_ANALOG_CHANNELS 4

  
typedef struct
{
    int enable;
    int port;
    int display_format;
    int holding_reg_address;
    int input_reg_address;
    int method[MAX_ANALOG_CHANNELS];
} t_modbus;


t_modbus modbus, pre_modbus;

fd_set active_fd_set, read_fd_set;

uint16_t ut_holding_registers_tab[2 * MAX_ANALOG_CHANNELS];
uint16_t ut_input_registers_tab[2 * MAX_ANALOG_CHANNELS];

void check_modbus_parameters(void);
void modbus_server(void);

void check_analog_output_source(void);
void check_analog_output_source_thread();
bool get_actual_value_of_analog_outputs(float analog_values[MAX_ANALOG_CHANNELS]);

bool get_actual_value_of_analog_outputs(float analog_values[MAX_ANALOG_CHANNELS]) {
    MYSQL mysql;
    MYSQL_RES* res = NULL;
    MYSQL_ROW row;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        fprintf(stderr, "MySQL connection error: %s\n", mysql_error(&mysql));
        return false;
    }

    if (mysql_query(&mysql, "SELECT actual_value FROM analog_output LIMIT 4;") != 0) {
        fprintf(stderr, "Query error: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }

    res = mysql_store_result(&mysql);
    if (!res) {
        fprintf(stderr, "Store result error: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }

    int i = 0;
    while ((row = mysql_fetch_row(res)) && i < MAX_ANALOG_CHANNELS) {
        if (row[0] != NULL) {
            char* endptr;
            analog_values[i] = strtof(row[0], &endptr);
            if (*endptr != '\0') {
                fprintf(stderr, "Warning: Invalid float in channel %d: '%s'\n", i, row[0]);
                analog_values[i] = 0.0f;
            }
        } else {
            analog_values[i] = 0.0f;
        }

#ifdef DEBUG
        printf("Channel %d: DB='%s' -> float=%.6f\n", i, row[0], analog_values[i]);
#endif
        i++;
    }

    // Fill any remaining slots with 0.0f
    for (; i < MAX_ANALOG_CHANNELS; ++i) {
        analog_values[i] = 0.0f;
    }

    mysql_free_result(res);
    mysql_close(&mysql);
    return true;
}


void check_modbus_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES *res = NULL;
    MYSQL_ROW row;

    mysql_init(&mysql);  // Initialize MySQL handler

    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        fprintf(stderr, "MySQL connection failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    if (mysql_query(&mysql, "SELECT * FROM modbus_conf LIMIT 1;") != 0) {
        fprintf(stderr, "MySQL query failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    res = mysql_store_result(&mysql);
    if (res == NULL) {
        fprintf(stderr, "Failed to store MySQL result: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    row = mysql_fetch_row(res);
    if (row) {
        modbus.enable              = (row[0] != NULL) ? atoi(row[0]) : 0;
        modbus.port                = (row[1] != NULL) ? atoi(row[1]) : 502;
        modbus.input_reg_address   = (row[4] != NULL) ? atoi(row[4]) : 400;
        modbus.holding_reg_address = (row[5] != NULL) ? atoi(row[5]) : 300;
        modbus.display_format      = (row[6] != NULL) ? atoi(row[6]) : 0;
    } else {
        fprintf(stderr, "No configuration row found in modbus_conf.\n");
    }

    mysql_free_result(res);
    
    if (mysql_query(&mysql, "SELECT source FROM analog_output LIMIT 4;") != 0) {
        fprintf(stderr, "MySQL query failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }
    
    res = mysql_store_result(&mysql);
    if (res) {
        MYSQL_ROW row;
        int id = 1;
        while ((row = mysql_fetch_row(res))) {
            int src = atoi(row[0]);      // source value
            if (id >= 1 && id <= MAX_ANALOG_CHANNELS) {
                modbus.method[id - 1] = src;
            }
            id++;
        }
        mysql_free_result(res);
    }
    
    char sql[256];
    for (int i = 0; i< MAX_ANALOG_CHANNELS; i++) {
        if  (modbus.method[i] == METHOD_MODBUS) {
            // Update the analog_output table
            snprintf(sql, sizeof(sql), "UPDATE analog_output SET set_value=%.3f WHERE id=%d", 0, i+1);
            mysql_query(&mysql, sql);       
        }
    }
    
    mysql_close(&mysql);
}


void check_analog_output_source(void)
{
    MYSQL mysql;
    MYSQL_RES *res = NULL;
    MYSQL_ROW row;

    mysql_init(&mysql);  // Initialize MySQL handler

    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        fprintf(stderr, "MySQL connection failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    if (mysql_query(&mysql, "SELECT source FROM analog_output LIMIT 4;") != 0) {
        fprintf(stderr, "MySQL query failed: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }
    
    res = mysql_store_result(&mysql);
    if (res) {
        MYSQL_ROW row;
        int id = 1;
        while ((row = mysql_fetch_row(res))) {
            int src = atoi(row[0]);      // source value
            if (id >= 1 && id <= MAX_ANALOG_CHANNELS) {
                modbus.method[id - 1] = src;
            }
            id++;
        }
        mysql_free_result(res);
    }
    
    mysql_close(&mysql);
}


// Update analog output for holding registers
void update_holding_register_analog_output() {
    
    static uint16_t ut_holding_registers_tab_pre[2 * MAX_ANALOG_CHANNELS] = {0};  // Previous holding register values
    static time_t last_forced_write_time = 0;   // last time we did a forced write

    MYSQL mysql;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        printf("MySQL connection failed!\n");
        return;
    }
    //printf("MySQL connected successfully.\n");
    
    // Check if 10 seconds have elapsed since the last forced write
    time_t now = time(NULL);
    int force_write_all = (difftime(now, last_forced_write_time) >= 10) ? 1 : 0;

    for (int i = 0; i < MAX_ANALOG_CHANNELS; i++) {
        if (modbus.method[i] != METHOD_MODBUS) 
            continue;
        int index = 2 * i;
        // Check if value changed OR it's time for a forced write
        int value_changed = (ut_holding_registers_tab[index] != ut_holding_registers_tab_pre[index] ||
                             ut_holding_registers_tab[index + 1] != ut_holding_registers_tab_pre[index + 1]);
        
        if (value_changed || force_write_all) {                      
            // Update the cached values
            ut_holding_registers_tab_pre[index]     = ut_holding_registers_tab[index];
            ut_holding_registers_tab_pre[index + 1] = ut_holding_registers_tab[index + 1];

            // Get float value from two 16-bit registers
            uint16_t regs[2] = {
                ut_holding_registers_tab[index],
                ut_holding_registers_tab[index + 1]
            };

            float value;
            switch (modbus.display_format) {
                case 0: value = modbus_get_float_abcd(regs); printf("Format: ABCD\n"); break;
                case 1: value = modbus_get_float_badc(regs); printf("Format: BADC\n"); break;
                case 2: value = modbus_get_float_dcba(regs); printf("Format: DCBA\n"); break;
                case 3: value = modbus_get_float_cdab(regs); printf("Format: CDAB\n"); break;
                default: value = modbus_get_float_abcd(regs); printf("Format: ABCD (default)\n"); break;
            }

            //printf("Decoded float value: %.3f\n", value);

            // ONLY LOG if the value actually changed (not just forced write)
            if (value_changed) {
                // Log the analog output change
                char sql[256];
                snprintf(sql, sizeof(sql),
                         "INSERT INTO event_log (log_text) VALUES ('Modbus: AO%d was set to value: %.2f')",
                         i + 1, value);
                if (mysql_query(&mysql, sql) != 0) {
                    printf("MySQL INSERT error: %s\n", mysql_error(&mysql));
                }

                // Keep only the latest 150 log entries
                if (mysql_query(&mysql,
                    "DELETE FROM event_log WHERE id NOT IN "
                    "(SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) AS temp);") != 0) {
                    printf("MySQL DELETE trim error: %s\n", mysql_error(&mysql));
                }
            }

            // Update the analog_output table (always update on forced write or value change)
            char sql[256];
            snprintf(sql, sizeof(sql),
                     "UPDATE analog_output SET set_value=%.3f WHERE id=%d",
                     value, i+1);
            mysql_query(&mysql, sql);         
        }
    }

    // Update the last forced write time only if we actually did a forced write
    if (force_write_all) {
        last_forced_write_time = now;
    }

    mysql_close(&mysql);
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
    int                     rc = 0;
    //int                     i;
    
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
                if (mb_mapping != NULL)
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
                    0,  0,   // No Coils
                    0,  0,   // No Discrete Inputs
                    modbus.holding_reg_address,  2 * MAX_ANALOG_CHANNELS,   // Holding registers
                    modbus.input_reg_address,  2 * MAX_ANALOG_CHANNELS    // Input registers
                    );
            
            if (mb_mapping == NULL) {
                modbusstate = SM_PREPARE;
            }
            else {
                // Initialize coils and registers
                memset(mb_mapping->tab_registers, 0, 2 * MAX_ANALOG_CHANNELS * sizeof(uint16_t));
                memset(mb_mapping->tab_input_registers, 0, 2 * MAX_ANALOG_CHANNELS * sizeof(uint16_t));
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
                for (int i = 0; i < FD_SETSIZE; i++)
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
                                if (query[7] == MODBUS_FC_READ_HOLDING_REGISTERS ||
                                    query[7] == MODBUS_FC_READ_INPUT_REGISTERS ||
                                    query[7] == MODBUS_FC_WRITE_AND_READ_REGISTERS) {
                                        
                                    float analog_values[MAX_ANALOG_CHANNELS];
                                    
                                    if (get_actual_value_of_analog_outputs(analog_values)) {
                                        for (int i = 0; i < MAX_ANALOG_CHANNELS; ++i) {
                                            float value = analog_values[i];
                                            uint16_t regs[2];
                                        
                                            // Choose byte order format based on configuration
                                            switch (modbus.display_format) {
                                                case 0: modbus_set_float_badc(value, regs); break;  //32-bit float Big-Endian
                                                case 1: modbus_set_float_abcd(value, regs); break;  //32-bit float Big-Endian (AB CD)
                                                case 2: modbus_set_float_cdab(value, regs); break;  //32-bit float Little-Endian  word Swap (cd ab)
                                                case 3: modbus_set_float_dcba(value, regs); break;  //32-bit float Little-Endian (DC BA)
                                                default: modbus_set_float_abcd(value, regs); break;
                                            }
                                            
                                            // Update Holding Registers (Function code 03)
                                            mb_mapping->tab_registers[i * 2]     = regs[0];  // High word
                                            mb_mapping->tab_registers[i * 2 + 1] = regs[1];  // Low word
                                            
                                            // Update Input Registers (Function code 04)
                                            mb_mapping->tab_input_registers[i * 2]     = regs[0];  // High word
                                            mb_mapping->tab_input_registers[i * 2 + 1] = regs[1];  // Low word
                                        }
                                    
                                        rc = modbus_reply(ctx, query, valread, mb_mapping);
                                        if (rc == -1) {
                                            break;
                                        }
                                    }
                                }
                                
                                else 
                                {
                                    // Update holding registers if needed
                                    if (query[7] == MODBUS_FC_WRITE_SINGLE_REGISTER || 
                                        query[7] == MODBUS_FC_WRITE_MULTIPLE_REGISTERS ||
                                        query[7] == MODBUS_FC_WRITE_AND_READ_REGISTERS) {
                                        memcpy(ut_holding_registers_tab, mb_mapping->tab_registers, 8 * sizeof(uint16_t));
                                        update_holding_register_analog_output();
                                        rc = modbus_reply(ctx, query, valread, mb_mapping);  // Ensure response is sent
                                        if (rc == -1) {
                                            dbg_printf("modbus_reply failed for WRITE_SINGLE_COIL\n");
                                            break;
                                        }
                                    }
                                }
                                //else 
                                //{
                                //    // Update holding registers if needed
                                //    if (query[7] == MODBUS_FC_WRITE_SINGLE_REGISTER || 
                                //        query[7] == MODBUS_FC_WRITE_MULTIPLE_REGISTERS) {
                                //
                                //        printf("Modbus write request received (Function: 0x%02X)\n", query[7]);
                                //
                                //        // Show all 4 float values (8 registers)
                                //        printf("New holding registers (4 floats / 8 regs):\n");
                                //        for (int i = 0; i < 4; ++i) {
                                //            uint16_t reg0 = mb_mapping->tab_registers[i * 2];
                                //            uint16_t reg1 = mb_mapping->tab_registers[i * 2 + 1];
                                //            uint16_t regs[2] = {reg0, reg1};
                                //            float value;
                                //
                                //            switch (modbus.display_format) {
                                //                case 0: value = modbus_get_float_abcd(regs); break;
                                //                case 1: value = modbus_get_float_badc(regs); break;
                                //                case 2: value = modbus_get_float_dcba(regs); break;
                                //                case 3: value = modbus_get_float_cdab(regs); break;
                                //                default: value = modbus_get_float_abcd(regs); break;
                                //            }
                                //
                                //            printf("  Float[%d]: 0x%04X 0x%04X => %.3f\n", i, reg0, reg1, value);
                                //        }
                                //
                                //        // Copy all 8 registers (4 floats)
                                //        memcpy(ut_holding_registers_tab, mb_mapping->tab_registers, 8 * sizeof(uint16_t));
                                //        printf("Holding register shadow updated (4 floats).\n");
                                //
                                //        // Trigger database + log update
                                //        update_holding_register_analog_output();
                                //
                                //        // Send reply
                                //        rc = modbus_reply(ctx, query, valread, mb_mapping);
                                //        if (rc == -1) {
                                //            dbg_printf("modbus_reply failed for WRITE_SINGLE_REGISTER/MULTIPLE/READ_WRITE\n");
                                //            break;
                                //        } else {
                                //            printf("modbus_reply succeeded for Function Code 0x%02X\n", query[7]);
                                //        }
                                //    }
                                //}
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

void modbus_server_thread()
{
    while (running)
    {
        modbus_server();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}


void check_analog_output_source_thread()
{
    while (running)
    {
        check_analog_output_source();
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}

int main(void)
{
    check_modbus_parameters();
    
    std::thread t1(modbus_server_thread);
    std::thread t2(check_analog_output_source_thread);
    t1.join();
    t2.join();

    return 0;   
}

