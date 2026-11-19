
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
 
#define MAX_ANALOG_CHANNELS 4

  
typedef struct
{
    int enable;
    int port;
    int display_format;
    int holding_reg_address;
    int input_reg_address;
} t_modbus;


t_modbus modbus, pre_modbus;

float analog_value[MAX_ANALOG_CHANNELS];

fd_set active_fd_set, read_fd_set;

uint16_t ut_holding_registers_tab[2 * MAX_ANALOG_CHANNELS];
uint16_t ut_input_registers_tab[2 * MAX_ANALOG_CHANNELS];

void check_modbus_parameters(void);
void modbus_server(void);

void update_analog_inputs(void) 
{
    MYSQL mysql;
    MYSQL_RES* res = nullptr;
    MYSQL_ROW row;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        fprintf(stderr, "MySQL connection error: %s\n", mysql_error(&mysql));
        return;
    }

    if (mysql_query(&mysql, "SELECT decimal_value FROM analog_input LIMIT 4;") != 0) {
        fprintf(stderr, "Query error: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    if ((res = mysql_store_result(&mysql))) {
        int i = 0;
        while ((row = mysql_fetch_row(res)) && i < MAX_ANALOG_CHANNELS) {
            // Improved float handling with error checking
            if (row[0] != NULL) {
                char* endptr;
                analog_value[i] = strtof(row[0], &endptr);
                
                if (*endptr != '\0') {
                    fprintf(stderr, "Warning: Invalid float value in channel %d: '%s'\n", i, row[0]);
                    analog_value[i] = 0.0f;
                }
                
                #ifdef DEBUG
                printf("Channel %d: DB value '%s' -> float %.6f\n", i, row[0], analog_value[i]);
                #endif
            } else {
                analog_value[i] = 0.0f;
            }
            ++i;
        }
        mysql_free_result(res);
    } else {
        fprintf(stderr, "Store result error: %s\n", mysql_error(&mysql));
    }

    mysql_close(&mysql);
}

void check_modbus_parameters(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
  
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    if (mysql_query(&mysql, "select * from modbus_conf;") == 0)  //sucess return 0
    { 
        res = mysql_store_result(&mysql);
        row = mysql_fetch_row(res);
        if (row[0] != NULL) {
            modbus.enable = atoi(row[0]);
        }
        else {
            modbus.enable = 0;    
        }
        
        if (row[1] != NULL) {
            modbus.port = atoi(row[1]);
        }
        else {
            modbus.port = 502;    
        }
        
        if (row[4] != NULL) {
            modbus.input_reg_address = atoi(row[4]);
        }
        else {
            modbus.input_reg_address = 400;    
        }
        
        if (row[5] != NULL) {
            modbus.holding_reg_address = atoi(row[5]);
        }
        else {
            modbus.holding_reg_address = 300;    
        }
        
        if (row[6] != NULL) {
            modbus.display_format = atoi(row[6]);
        }
        else {
            modbus.display_format = 0;
        }
        
        mysql_free_result(res);
    }
    
    mysql_close(&mysql);  //close mysql connection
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
                memset(mb_mapping->tab_registers, 0, 8 * sizeof(uint16_t));
                memset(mb_mapping->tab_input_registers, 0, 8 * sizeof(uint16_t));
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
                                    query[7] == MODBUS_FC_WRITE_AND_READ_REGISTERS ||
                                    query[7] == MODBUS_FC_WRITE_SINGLE_REGISTER ||
                                    query[7] == MODBUS_FC_WRITE_MULTIPLE_REGISTERS
                                ) 
                                {
                                    update_analog_inputs();
                                    
                                    uint16_t temp_registers[2];  // buffer for one float
                                    
                                    for (int i = 0; i < MAX_ANALOG_CHANNELS; ++i) {
                                        float value = analog_value[i]; 
                                        uint16_t regs[2];
    
                                        // 根据配置选择字节序
                                        switch (modbus.display_format) {
                                            case 0: modbus_set_float_badc(value, regs); break;  
                                            case 1: modbus_set_float_abcd(value, regs); break;  
                                            case 2: modbus_set_float_cdab(value, regs); break;  
                                            case 3: modbus_set_float_dcba(value, regs); break;  
                                            default: modbus_set_float_badc(value, regs);break;
                                        }
                                        
                                        // 2. 更新Holding Registers（功能码03读取）
                                        mb_mapping->tab_registers[i * 2] = regs[0];      // 高位
                                        mb_mapping->tab_registers[i * 2 + 1] = regs[1]; // 低位
                                        
                                        // 3. 更新Input Registers（功能码04读取）
                                        mb_mapping->tab_input_registers[i * 2] = regs[0];      // 高位  
                                        mb_mapping->tab_input_registers[i * 2 + 1] = regs[1];  // 低位
                                        
                                        #ifdef DEBUG
                                        printf("Channel %d: %.2f → Holding[%d]=0x%04X[%d]=0x%04X | Input[%d]=0x%04X[%d]=0x%04X\n",
                                              i, value,
                                              i*2, mb_mapping->tab_registers[i*2],
                                              i*2+1, mb_mapping->tab_registers[i*2+1],
                                              i*2, mb_mapping->tab_input_registers[i*2],
                                              i*2+1, mb_mapping->tab_input_registers[i*2+1]);
                                        #endif
                                    }
                                    
                                    rc = modbus_reply(ctx, query, valread, mb_mapping);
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
    std::thread t1(modbus_server_thread);
    t1.join();

    return 0;   
}

