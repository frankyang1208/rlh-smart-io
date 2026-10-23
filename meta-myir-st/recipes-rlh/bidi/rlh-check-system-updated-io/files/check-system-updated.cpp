/********************************************************
FileName:		check-system-updated.cpp
Date:       	2024/08/01
Description:	reconfig system when it is changed
Author:         Frank Yang
********************************************************/
/*--------------------------- C++ Standard Headers ---------------------------*/
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <thread>
#include <chrono>

/*--------------------------- C Standard Headers ---------------------------*/
#include <cstring>
#include <string.h>
#include <cstdlib>
#include <cstdio>
#include <cctype>

/*--------------------------- POSIX / System Headers ---------------------------*/
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <pthread.h>
#include <getopt.h>
#include <errno.h>
#include <glob.h>
#include <curses.h>

/*--------------------------- Networking Headers ---------------------------*/
#include <arpa/inet.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <netinet/in.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <resolv.h>
#include <linux/if.h>
#include <linux/sockios.h>

/*--------------------------- Third-Party / Library Headers ---------------------------*/
#include <mysql.h>

/*--------------------------- Project Macros / Constants ---------------------------*/
#define WPA_SUPPLICANT_WAIT_SECONDS  10



// using namespace std;
/* ============================================================
 *  Debug Macros
 * ============================================================ */
// #define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif


/* ============================================================
 *  GPIO Definitions
 * ============================================================ */
#define RESET_DEFAULT     (77)     //PE13 
#define RESET_DEFAULT_S   "PE13"

#define APP_LED           (24)     //PB8 
#define APP_LED_S         "PB8"

/* ============================================================
 *  Function Prototypes
 * ============================================================ */
int         gpio_get_level(const char *port, char *level);
int         gpio_set_level(const char *port, int level);

void        exe_shell_cmd(const char *cmd); //, char *result);  
bool        is_valid_ipv4(const std::string& ip);
bool        is_valid_ipv6(const std::string& ip);
int         netmask_to_cidr(const std::string& netmask);

static void fetch_dhcp_result(const char *interface);
bool        is_cable_plugged_in(const std::string& interface);
void        read_line_from_file(const char* fileName, int lineNum, char* data);
std::string char_2_string(const char * contentChar);
void        delete_line_in_file(const char* fileName, int lineNum);
void        modify_line_in_file(const char* fileName, int lineNum, const char* lineData);
void        config_port_speed(void);
bool        config_network_eth0(int time_run);
bool        config_network_eth1(int time_run);
void        config_hostname(void);
void        config_snmp_trap(void);
int         config_trap(void);
void        config_httpd(void);
void        config_wpa_supplicant(bool *connected);
void        config_mac_address(void);
void        config_self_certs(void);
void        config_upload_certs(void);
void        get_ip_and_netmask(const char *interface, char *ip, char *netmask);
int         get_mac(char *mac, int len_limit, char* inf);
void        get_default_gateway(char *gateway);
void        get_dns_servers(char dns[][INET_ADDRSTRLEN], int *dns_count) ;
bool        waitForConnection();
bool        isConnectionCompleted();
int         is_app_running(const char *app_name);
void        restore_factory_settings(void);
void        settings_by_upload(void);
void        config_mqtt_broker(void);
void        config_mqtt_publisher(void);
void        config_mqtt_subscriber(void);
void        config_dds_pub(void);
void        config_dds_sub(void);
void        config_opcua_client(void);
void        config_opcua_server(void);
void        thread_check_database_table_crash(void);
void        thread_mysql_monitor(void);
void        thread_check_rreset_button(void);
void        thread_app_led_blink(void);
void        get_eth_ips(char ips[][20], int *count);
void        get_hostname_from_db(MYSQL *mysql, char *hostname, size_t size);
void        get_opcua_client_application_uri(MYSQL *mysql, char *uri, size_t uri_size);
void        get_opcua_server_application_uri(MYSQL *mysql, char *uri, size_t uri_size);
void        generate_opcua_client_certificates(MYSQL *mysql);
void        generate_opcua_server_certificates(MYSQL *mysql);


/**
 * @brief Executes a shell command without capturing its output.
 *
 * This function runs the specified shell command using `popen` in read mode (`"r"`),
 * but does not process or store the output. The `FILE*` stream is immediately closed.
 *
 * @param cmd The shell command to execute (as a null-terminated string).
 *
 * @note This function is intended for commands where the output is not needed.
 *       It performs no error handling or logging if the command fails.
 *       Use with caution—shell command injection risks apply if `cmd` is user-controlled.
 */
void exe_shell_cmd(const char *cmd)
{
    char ps[1024] = {0};
    FILE *ptr;

    // Ensure `cmd` is not null to prevent undefined behavior
    if (cmd == nullptr)
    {
        fprintf(stderr, "Command is null.\n");
        return;
    }

    // Limit the string copy to avoid buffer overflow
    if (strlen(cmd) >= sizeof(ps))
    {
        fprintf(stderr, "Command is too long.\n");
        return;
    }
    
    strcpy(ps, cmd);

    // Open a pipe to execute the shell command
    if ((ptr = popen(ps, "r")) != NULL)
    {
        // Optional: Read the output of the command
        char buffer[128];
        while (fgets(buffer, sizeof(buffer), ptr) != NULL)
        {
            printf("%s", buffer); // Print command output (or process it)
        }

        pclose(ptr);
        ptr = NULL;
    }
    else
    {
        fprintf(stderr, "Failed to execute command.\n");
    }
}

//******************************************************************************
/**
 * @brief  Reads the current logic level of a specified GPIO port.
 *
 * This function opens the sysfs GPIO value file corresponding to the given
 * GPIO port, reads a single byte representing the level, and returns it.
 *
 * @param[in]  port   Pointer to a string specifying the GPIO port (e.g., "gpio3_7").
 * @param[out] level  Pointer to a char where the GPIO level will be stored.
 *                    1: high; 0: low
 *
 * @return int
 *         Number of bytes read on success (should be 1), or -1 on error.
 *
 * @note  The caller is responsible for providing a valid buffer for `level`.
 *        The function opens and closes the file descriptor internally.
 */
//******************************************************************************
int gpio_get_level(const char *port, char *level)
{
    int  ret = 0;
    int  fd;
    char value_path[255] = { '\0' };
    //dbg_printf("gpio_get_level\n");
    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    ret = read(fd, level, 1);
    if ( ret < 1) {
        dbg_perror("read value back");
        close(fd);
        return -1;
    }
    close(fd);
    return ret;
}

/**
 * @brief Sets the logic level (0 or 1) of a specified GPIO pin via the sysfs interface.
 *
 * Constructs the sysfs path `/sys/class/gpio/<port>/value`, opens it, writes the desired
 * logic level, and then re-reads it to verify that the level was correctly applied.
 *
 * @param port The GPIO port name as a string (e.g., "gpio23").
 * @param level Logic level to set: `0` for low, `1` for high.
 * @return 0 on success, -1 on failure (e.g., file open/write/read error or mismatch on verification).
 *
 * @note This function uses the legacy sysfs GPIO interface. It assumes the GPIO port is
 *       already exported and configured for output mode. For error output, it relies on
 *       `dbg_perror` and `dbg_printf` for diagnostic messages.
 */
int  gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  fd;
    char value_path[220] = { '\0' };
    char value;
    char value_verify;
    //dbg_printf("gpio_set_level\n");
    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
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
        dbg_perror("write gpio level");
        return -1;
    }

    close(fd);
    fd = open(value_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    if (read(fd, &value_verify, 1) < 1) {
        dbg_perror("read value back");
        close(fd);
        return -1;
    }

    if ((value - value_verify)!=0) {
        dbg_printf("set value failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}


/**
 * @brief Converts a null-terminated C-style string (char array) to a C++ std::string.
 *
 * This function iterates through each character of the input C-style string
 * until it encounters the null terminator '\0', appending each character
 * to a std::string which is then returned.
 *
 * @param contentChar Pointer to the input null-terminated char array.
 * @return std::string A std::string containing the same characters as the input.
 *
 * @note If contentChar is a nullptr, the behavior is undefined.
 */
std::string char_2_string(const char * contentChar)
{
    std::string tempStr;
    for (int i=0;contentChar[i]!='\0';i++)
    {
       tempStr+=contentChar[i];
    }
    return tempStr;
}

/**
 * @brief Deletes a specific line from a text file.
 *
 * This function reads the entire file into memory, removes the specified line,
 * and then writes the modified content back to the file.
 *
 * @param fileName The path to the file to modify.
 * @param lineNum The line number to delete (1-based index).
 *
 * @note If the specified line number does not exist, the file is left unchanged
 *       except for rewriting it.
 * @note Uses in-memory string storage; may not be suitable for very large files.
 */
void delete_line_in_file(const char* fileName, int lineNum)
{
    std::ifstream in;
    in.open(fileName);
    std::string strFileData = "";
    int line = 1;
    char lineData[1024] = {0};
    while(in.getline(lineData, sizeof(lineData)))
    {
        if (line == lineNum)
        {
            strFileData += "\n";
        }
        else
        {
            strFileData += char_2_string(lineData);
            strFileData += "\n";
        }
        line++;
    }
    in.close();
    //Write to file
    std::ofstream out;
    out.open(fileName);
    out.flush();
    out << strFileData;
    out.close();
}

/**
 * @brief Converts a null-terminated C-style string (char array) to a C++ std::string.
 *
 * This function iterates through each character of the input C-style string
 * until it encounters the null terminator '\0', appending each character
 * to a std::string which is then returned.
 *
 * @param contentChar Pointer to the input null-terminated char array.
 * @return std::string A std::string containing the same characters as the input.
 *
 * @note If contentChar is a nullptr, the behavior is undefined.
 */
std::string CharToStr(const char * contentChar)
{
    std::string tempStr;
    for (int i=0;contentChar[i]!='\0';i++)
    {
        tempStr+=contentChar[i];
    }
    return tempStr;
}

 
/**
 * @brief Modifies a specific line in a text file.
 *
 * This function reads the entire file into memory, replaces the content of
 * the specified line number with the provided new line data, and then
 * writes the modified content back to the same file.
 *
 * @param fileName Pointer to a null-terminated string containing the path of the file to modify.
 * @param lineNum The 1-based line number to be replaced.
 * @param lineData Pointer to a null-terminated string containing the new line content.
 *
 * @note If the specified line number exceeds the total number of lines,
 *       no modification occurs.
 * @note The function reads the whole file into memory; avoid using it for very large files.
 */
void modify_line_in_file(const char* fileName, int lineNum, const char* lineData)
{
    std::ifstream in;
    in.open(fileName);
    std::string strFileData = "";
    int line = 1;
    char tmpLineData[1024] = {0};
    while(in.getline(tmpLineData, sizeof(tmpLineData)))
    {
        if (line == lineNum)
        {
            strFileData += CharToStr(lineData);
            //strFileData = std::string() + lineData + "\n";
            strFileData += "\n";
        }
        else
        {
            strFileData += CharToStr(tmpLineData);
            //strFileData = std::string() + tmpLineData + "\n";
            strFileData += "\n";
        }
        line++;
    }
    in.close();
    std::ofstream out;
    out.open(fileName);
    out.flush();
    out<<strFileData;
    out.close();
}

//Auth: Group using the authNoPriv Security Model
//Noauth: Group using the noAuthNoPriv Security Model
//Priv: Group using the authPriv Security Model

typedef struct {
    int id;
    char name[50];
    unsigned char type;
    char oid[100];
} TableViews;

typedef struct {
    int id;
    char name[100];
    unsigned char acl;
    unsigned char auth;
    char auth_pass[250];
    unsigned char priv;
    char priv_pass[250];
    unsigned char level;
    char views[250];
} TableUsers;

/**
 * @brief Configure the SNMP agent and trap settings on system startup.
 *
 * This function initializes and configures SNMPv2, SNMPv3, and SNMP trap
 * settings based on entries in the MySQL database "smart_db". It supports
 * multiple trap servers, community strings for SNMPv2, and user-based 
 * authentication for SNMPv3.
 *
 * The function performs the following steps:
 *   - Connects to the MySQL database using root credentials.
 *   - Retrieves SNMP agent configuration from the "snmp" table:
 *       - Enable/disable SNMPv2 and SNMPv3.
 *       - Agent listening port.
 *   - Retrieves trap server configuration from the "trap" table:
 *       - Enable/disable SNMPv2 and SNMPv3 traps.
 *       - Trap server IPs, ports, community strings, and SNMPv3 credentials.
 *   - Retrieves SNMPv3 views and user information from "snmpv3_view" and 
 *     "snmpv3_user" tables.
 *   - Validates retrieved data and disables SNMP versions if configurations 
 *     are invalid.
 *   - Generates the SNMP agent configuration file at "/etc/snmp/snmpd.conf",
 *     including:
 *       - Agent address and port.
 *       - Views and access control for SNMPv3 users.
 *       - SNMPv2 read/write communities.
 *       - SNMPv2 and SNMPv3 trap sinks.
 *       - Master agentX setting.
 *   - Starts or restarts SNMP services: "snmpd" and "subagent".
 *   - Creates SNMPv3 users using "net-snmp-create-v3-user" if needed, 
 *     including noAuthNoPriv, authNoPriv, and authPriv users.
 *
 * @note This function should be executed during system restart when SNMP or
 *       trap services are enabled.
 * @note Requires appropriate system permissions to write "/etc/snmp/snmpd.conf"
 *       and execute systemctl commands.
 * @note If the database connection fails or there are no valid configurations,
 *       the function stops SNMP services using "killall".
 */
void config_snmp_trap(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char      s[250];  
    int       view_count=0, user_count=0;
    
    char            snmpv2_rdcomm[20];
    char            snmpv2_wdcomm[20];
    char            snmpv2_views[100];
    
    unsigned char   trap_snmpv2_en;
    unsigned char   trap_snmpv3_en;
    char            trap2_server[2][100];
    int             trapv2_server_port[2];
    char            trap_comm[2][20];
    
    char            trapv3_server[100];
    char            trapv3_engineid[20];
    int             trapv3_port;
    char            trap_usm_user[100];
    unsigned char   trap_security_level;
    unsigned char   trap_auth_algorithm;
    char            trap_auth_pass[250];
    unsigned char   trap_priv_algorithm;
    char            trap_priv_pass[250];
    
    TableViews viewitems[10];
    int max_rows = 10;
    
    TableUsers useritems[10];
    
    const char *auth[2] ={"MD5", "SHA"};
    const char *priv[2] = {"DES", "AES"};
    const char *acl_level[2] ={"rouser", "rwuser"};
    time_t     checktime;
    
    char server1valid = 1;
    char server2valid = 1;
       
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        printf("Fail to connect mysql\n");
        fprintf(stderr, " %s\n", mysql_error(&mysql));
        return;
    }

    if (mysql_query(&mysql, "select * from snmp;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query snmp!\n");
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    int snmpv2_en = atoi(row[0]);
    int snmpv3_en = atoi(row[1]);
    int port = atoi(row[2]);
    
    mysql_free_result(res);
    
    if (mysql_query(&mysql, "select * from trap;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query trap!\n");
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    trap_snmpv2_en = atoi(row[0]);
    trap_snmpv3_en = atoi(row[1]);
    
    
    if (trap_snmpv2_en) 
    {
        if (row[2] != NULL && strlen(row[2])< 99) 
            strcpy(trap2_server[0],row[2]);
        else 
            server1valid = 0;
        
        if (row[3] != NULL) 
           trapv2_server_port[0] = atoi(row[3]);
        else 
           trapv2_server_port[0] = 162;
        
        if (row[4] != NULL && strlen(row[4])< 99)
            strcpy(trap2_server[1],row[4]);
        else 
            server2valid = 0;
        
        
        if (row[5] != NULL) 
           trapv2_server_port[1] = atoi(row[5]);
        else 
           trapv2_server_port[1] = 162;
       
        if (server1valid == 1) 
        {
            if (row[6] != NULL && strlen(row[6])< 19) 
                strcpy(trap_comm[0],row[6]);
            else 
                server1valid = 0;
        }
        
        if (server2valid == 1) 
        {
            if (row[7] != NULL && strlen(row[7])< 19) 
                strcpy(trap_comm[1],row[7]);
            else 
                server2valid = 0;;
        }
        
        if (server1valid == 0 && server2valid == 0)
            trap_snmpv2_en = 0;
    }
    
    if (trap_snmpv3_en) 
    {
        if (row[8] != NULL && strlen(row[8])< 99) 
            strcpy(trap_usm_user,row[8]);
        else 
            trap_snmpv3_en = 0;
        
        trap_security_level = atoi(row[9]);
        
        if (row[10] != NULL) 
            trap_auth_algorithm = atoi(row[10]);
        else 
            trap_auth_algorithm = 0;
        
        if (row[11] != NULL && strlen(row[11])< 249)  
            strcpy(trap_auth_pass, row[11]);
        else 
            strcpy(trap_auth_pass," ");
        
        if (row[12] != NULL)
            trap_priv_algorithm = atoi(row[12]);
        else 
            trap_priv_algorithm = 0;
        if (row[13] != NULL && strlen(row[13])< 249)
            strcpy(trap_priv_pass, row[13]);
        else 
            strcpy(trap_priv_pass," ");
        
        if (row[14] != NULL && strlen(row[14])< 99) 
            strcpy(trapv3_server, row[14]);
        else 
            trap_snmpv3_en = 0;
        
        if (row[15] != NULL)
            trapv3_port = atoi(row[15]);
        else 
            trapv3_port = 162;
        
        if (row[16] != NULL && strlen(row[16])< 19)
            strcpy(trapv3_engineid, row[16]);
        else 
            strcpy(trapv3_engineid, "8000000201098401");
    }
    mysql_free_result(res);
    
    view_count = 0;
    
    //retrive views
    if (mysql_query(&mysql, "select * from snmpv3_view;") == 0)  //sucess return 0
    {
        // Store the result
        res = mysql_store_result(&mysql);
       
        if (res != NULL) 
        {
            while ((row = mysql_fetch_row(res)) && view_count < 10)
            {
                viewitems[view_count].id = atoi(row[0]);
                if (row[1] != NULL && strlen(row[1])< 49)             
                    strcpy(viewitems[view_count].name, row[1]);
                else 
                    continue;
                viewitems[view_count].type = atoi(row[2]);
                if (row[3] != NULL && strlen(row[3])< 99) 
                    strcpy(viewitems[view_count].oid, row[3]);
                else 
                    continue;
                view_count++;
            }
            mysql_free_result(res);
        }
        else 
        {
            viewitems[0].id = 1;
            strcpy(viewitems[0].name, "rlhinput");
            viewitems[0].type = 0;
            strcpy(viewitems[0].oid, ".1.3.6.1.4.1.38714");
            view_count = 1; 
        }
    }    
    
    if (snmpv2_en)
    {
        //retrive snmpv2
        if (mysql_query(&mysql, "select * from snmpv2;") == 0)  //sucess return 0
        {
            // Store the result
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                row = mysql_fetch_row(res);
                if (row[0] != NULL && strlen(row[0])< 19)
                    strcpy( snmpv2_rdcomm, row[0]);
                else                 
                    snmpv2_en = 0;
                if (row[1] != NULL && strlen(row[1])< 19) 
                    strcpy( snmpv2_wdcomm, row[1]);
                else                 
                    snmpv2_en = 0;
                if (row[2] != NULL && strlen(row[2]) < 99) 
                    strcpy( snmpv2_views, row[2]);
                else                 
                    snmpv2_en = 0;
                mysql_free_result(res);
            }
        }    
    }
    
    if (snmpv3_en) 
    {
        //retrive user
        if (mysql_query(&mysql, "select * from snmpv3_user;") == 0)  //sucess return 0
        {
            // Store the result
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                user_count = 0;
                while ((row = mysql_fetch_row(res)) && user_count < max_rows)
                {
                    if (row[1] != NULL && strlen(row[1])< 99) 
                        strcpy(useritems[user_count].name, row[1]);
                    else 
                        continue; //invalid the current user retrive if username is empty
                    useritems[user_count].level = atoi(row[7]);
                    
                    useritems[user_count].acl = atoi(row[2]); 
                    
                    if (row[3] != NULL) 
                        useritems[user_count].auth = atoi(row[3]);
                    else 
                        useritems[user_count].auth = 0;
                    
                    if (row[4] != NULL && strlen(row[4])< 249) 
                        strcpy(useritems[user_count].auth_pass, row[4]);
                    else 
                        strcpy(useritems[user_count].auth_pass, "88888888");
                    
                    if (row[5] != NULL) 
                        useritems[user_count].priv = atoi(row[5]);
                    
                    if (row[6] != NULL && strlen(row[6])< 249) 
                        strcpy(useritems[user_count].priv_pass, row[6]);
                    else 
                        strcpy(useritems[user_count].priv_pass, "88888888");
                    
                    if (row[8] != NULL && strlen(row[8])< 99)
                        strcpy(useritems[user_count].views, row[8]);
                    else 
                        continue; //invalid the current user retrive if views is empty
                    user_count++;
                }
                mysql_free_result(res);
            }
            else {
                snmpv3_en = 0;   //there is not a valid user, set snmpv3_en = 0 
                user_count = 0;
            }
        }
    }
    
    mysql_close(&mysql);  //close mysql connection
    
    if (!snmpv2_en && !snmpv3_en && !trap_snmpv2_en && !trap_snmpv3_en) 
    {
        exe_shell_cmd("killall snmpd"); 
        exe_shell_cmd("killall snmp_subagent");   
        return;
    }
    
    //Begin
    //Automate to generate /etc/snmp/snmpd.conf
    const char *file_snmpd = "/etc/snmp/snmpd.conf"; // File path
    if (access(file_snmpd, F_OK) == 0) {
            // File exists, remove it                
            exe_shell_cmd("rm /etc/snmp/snmpd.conf"); 
    }
    FILE *file = fopen(file_snmpd, "w"); // Open file in write mode
    fprintf(file, "# SNMP agent configuration\n");
    // Write content to the file
    fprintf(file, "agentAddress udp:%d\n\n", port);
    //Write views to configuration file
    //format:view    inputview   included     .1.3.6.1.4.1.38714    FF
    for (int i=0; i< view_count; i++)
    {
        if (viewitems[i].type == 0) 
            fprintf(file, "view    %s    included    %s    FF\n", viewitems[i].name, viewitems[i].oid );  
        else 
            fprintf(file, "view    %s    excluded    %s    FF\n", viewitems[i].name, viewitems[i].oid );  
        if (i == view_count-1)
            fprintf(file, "\n");
    }
    
    //Write users to configuration file
    if (snmpv3_en || trap_snmpv3_en)
    {
        fprintf(file, "# Create users\n"); 
    }
    // The below createUser was wrong, when use the createUser, we have to set auth/priv and passwords
    if (snmpv3_en) 
    {
        // Write content to the file
        //format:createUser  user
        //The others will be written to /var/lib/net-snmp/snmpd.conf by "net-snmp-config --create-snmpv3-user"
        for (int i=0; i< user_count; i++) 
        {
            if (useritems[i].level == 0) //noAuthNoPriv 
            {
                fprintf(file, "createUser  %s   \n", useritems[i].name); 
            }
        }
    }
    
    if (trap_snmpv3_en && trap_security_level == 0)  //noAuthNoPriv
    {
        fprintf(file, "createUser  %s\n", trap_usm_user);
    }
    
    fprintf(file, "\n");
    
    if (snmpv3_en)
    {        
        fprintf(file, "# Assign read/write permissions with views\n");
        for (int i=0; i< user_count; i++) 
        {
            //if (useritems[i].level == 0) 
            //format: rwuser      username noauth -V  inputview
            //format: rouser      username noauth -V  inputview            
            //else format as below:
            //format: rwuser      username    -V  inputview
            //format: rouser      username    -V  inputview
            char *token = strtok(useritems[i].views, ",");
            while (token != NULL) 
            {
                int id_view = atoi(token);
                for (int j=0; j<view_count; j++)
                {
                    if (viewitems[j].id == id_view) 
                    { 
                        if (useritems[i].level == 0)
                            fprintf(file, "%s    %s  noauth  -V    %s\n", acl_level[useritems[i].acl], useritems[i].name, viewitems[j].name);
                        else 
                            fprintf(file, "%s    %s   -V    %s\n", acl_level[useritems[i].acl], useritems[i].name, viewitems[j].name); 
                        break;
                    }
                }
                token = strtok(NULL, ",");  // Get next token 
            }
        }
        fprintf(file, "\n");
    }
    if (snmpv2_en) 
    {
        fprintf(file, "# SNMPv2 community-based access\n");
        //format: rocommunity  public   default -V inputview
        char *token = strtok(snmpv2_views, ",");
        while (token != NULL) 
        {
            int id_view = atoi(token);
            for (int j=0; j<view_count; j++)  //retrive the view's name
            {
                if (viewitems[j].id == id_view) 
                { 
                    fprintf(file, "rocommunity    %s   default  -V  %s\n", snmpv2_rdcomm, viewitems[j].name); 
                    fprintf(file, "rwcommunity    %s   default  -V  %s\n", snmpv2_wdcomm, viewitems[j].name);
                    break;
                }
            }
            token = strtok(NULL, ",");  // Get next token 
        }
        fprintf(file, "\n");
    }
    
    if (trap_snmpv2_en) 
    {
        fprintf(file, "# SNMPv2 traps\n");
        //format: trap2sink 192.168.1.206:162 public
        if (server1valid == 1) 
           fprintf(file, "trap2sink    %s:%d  %s\n", trap2_server[0], trapv2_server_port[0], trap_comm[0]);
        if (server2valid == 1)       
           fprintf(file, "trap2sink    %s:%d  %s\n", trap2_server[1], trapv2_server_port[1], trap_comm[1]); 
        fprintf(file,"\n");
    }
    
    if (trap_snmpv3_en) 
    {
        fprintf(file, "# SNMPv3 traps\n");
        //format:
        //trap2sink -v 3 -u trapUser -l authPriv -a SHA -A trapPassword -x AES -X trapKey123 192.168.1.200:162
        if (trap_security_level == 0) //no auth, no priv
        {
            fprintf(file, "trapsess -v 3 -u %s  -e %s -l noAuthNoPriv udp:%s:%d\n", \
                   trap_usm_user, trapv3_engineid,  trapv3_server, trapv3_port);
        }
        else if (trap_security_level == 1) //auth, no priv
        {
            fprintf(file, "trapsess -v 3 -u %s -e %s -a  %s  -A  %s -l authNoPriv udp:%s:%d\n", \
                 trap_usm_user, trapv3_engineid, auth[trap_auth_algorithm],trap_auth_pass, trapv3_server, trapv3_port);    
        }
        else if (trap_security_level == 2) //auth,priv
        {
            fprintf(file, "trapsess -v 3 -u %s -e %s  -a  %s  -A  %s   -x   %s   -X   %s  -l  authNoPriv udp:%s:%d\n", \
                 trap_usm_user, trapv3_engineid, auth[trap_auth_algorithm], trap_auth_pass, priv[trap_priv_algorithm], trap_priv_pass, trapv3_server, trapv3_port);    
        }
        
        fprintf(file, "\n");
    }
    
    fprintf(file, "master agentx\n");
    //fprintf(file, "# Load dynamic modules\n");
    //fprintf(file, "dlmod rlhio /usr/lib/rlhio.so\n\n");
    fclose(file);
    //End of build the file /etc/snmp/snmpd.conf
    //start snmpd
    if (snmpv2_en==1 || snmpv3_en == 1 || trap_snmpv2_en ==1 || trap_snmpv3_en == 1) 
    {
        exe_shell_cmd("systemctl restart snmpd.service"); 
        exe_shell_cmd("systemctl restart subagent.service");
        //checktime = time(NULL);
        //while (time(NULL) - checktime < 5) 
        //{
        //    if (is_app_running("snmpd"))
        //        break;
        //}
        
        // The noAuthNoPriv configuration cannot be created using net-snmp-config --create-snmpv3-user.
         // To set up a noAuthNoPriv user, add the line "rouser username" to /etc/snmp/snmpd.conf.
        if (snmpv3_en) 
        {
            printf("user_count is %d\n", user_count);
            for (int i=0; i< user_count; i++) 
            {
                if (useritems[i].level == 1) //Auth,NoPriv
                {
                    if ( useritems[i].acl == 0)               
                        snprintf(s, sizeof(s), "net-snmp-create-v3-user -ro -A %s -a %s   %s", \
                                      useritems[i].auth_pass, \
                                      auth[useritems[i].auth], \
                                      useritems[i].name);
                    else if ( useritems[i].acl == 1)
                        snprintf(s, sizeof(s), "net-snmp-create-v3-user -A %s -a %s   %s", \
                                    useritems[i].auth_pass, \
                                    auth[useritems[i].auth], \
                                    useritems[i].name);
                }
                else if (useritems[i].level == 2) //Auth,Priv
                {
                    if ( useritems[i].acl == 0)               
                        snprintf(s, sizeof(s), "net-snmp-create-v3-user -ro -A %s -a  %s  -X  %s  -x %s  %s", \
                                     useritems[i].auth_pass,  \
                                     auth[useritems[i].auth], \
                                     useritems[i].priv_pass,  \
                                     priv[useritems[i].priv], \
                                     useritems[i].name);
                    else if ( useritems[i].acl == 1)
                        snprintf(s, sizeof(s), "net-snmp-create-v3-user -A %s -a  %s  -X  %s  -x %s  %s", 
                                     useritems[i].auth_pass, \
                                     auth[useritems[i].auth], \
                                     useritems[i].priv_pass, \
                                     priv[useritems[i].priv], \
                                     useritems[i].name);
                }
                //snprintf(s, sizeof(s), "net-snmp-create-v3-user -ro -A my_authpass -X my_privpass -a SHA -x AES myv3user123"); 
                //dbg_printf("The Command is %s\n", s);
                exe_shell_cmd(s);
            }
        }
        if (trap_snmpv3_en) 
        {
            if (trap_security_level == 1) //Auth,NoPriv
            {
                snprintf(s, sizeof(s), "net-snmp-create-v3-user -ro  -A %s -a %s   %s", 
                              trap_auth_pass, 
                              auth[trap_auth_algorithm], 
                              trap_usm_user);
            }
            else if (trap_security_level == 2) //Auth,Priv
            {
                snprintf(s, sizeof(s), "net-snmp-create-v3-user -ro -A  %s  -a  %s  -X  %s  -x %s  %s", 
                                trap_auth_pass, 
                                auth[trap_auth_algorithm], 
                                trap_priv_pass, 
                                priv[trap_priv_algorithm], 
                                trap_usm_user);
            }
            exe_shell_cmd(s);
        }
    }
}


/**
 * @brief Configure the SNMP trap receiver based on database settings.
 *
 * This function initializes and configures the SNMP trap receiver according
 * to the settings stored in the MySQL database. It supports SNMPv2 and SNMPv3,
 * and can handle both UDP and TCP transport for trap reception.
 *
 * The function performs the following steps:
 *   - Connects to the MySQL database "smart_db" on localhost with root credentials.
 *   - Queries the "trap_conf_analog" table for SNMP trap configuration:
 *       - Enable/disable SNMPv2 traps.
 *       - Enable/disable SNMPv3 traps.
 *       - Trap receiver port and transport type (UDP/TCP).
 *       - SNMPv2 community string.
 *       - SNMPv3 user credentials, security level, authentication, and privacy settings.
 *   - Queries the "trap" table for the SNMP engine ID.
 *   - Generates the SNMP trap configuration file at "/etc/snmp/snmptrapd.conf".
 *   - Starts or restarts the "snmptrapd.service" if any SNMP version is enabled.
 *   - Stops the service if both SNMPv2 and SNMPv3 are disabled.
 *
 * @note The function executes shell commands to remove old configuration files,
 *       restart or stop the SNMP trap daemon, and requires appropriate permissions.
 *       The script "/usr/bin/script.sh" is set as the default trap handler.
 *
 * @warning If the database connection or query fails, the function returns
 *          without modifying the SNMP trap service.
 */
void config_trap_receiver(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char      s[250]; 
    
    int             trap_receiver_port;
    int             trap_tcp_udp;
    unsigned char   trap_receiver_snmpv2_en;
    unsigned char   trap_receiver_snmpv3_en;
    char            trap_receiver_v2_comm[20];
    
    char            trap_receiver_engineid[20];
    char            trap_usm_user[100];
    unsigned char   trap_security_level;
    unsigned char   trap_auth_algorithm;
    char            trap_auth_pass[250];
    unsigned char   trap_priv_algorithm;
    char            trap_priv_pass[250];
    char            trap_engine_id[20];
    
    const char *auth[2] = {"MD5", "SHA"};
    const char *priv[2] = {"DES", "AES"};
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    } 
    if (mysql_query(&mysql, "select * from trap_alarm;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query snmp!\n");
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
        trap_receiver_snmpv2_en = atoi(row[0]);
    else 
        trap_receiver_snmpv2_en = 0;
    
    if (row[1] != NULL)
        trap_receiver_snmpv3_en = atoi(row[1]);
    else 
        trap_receiver_snmpv3_en = 1;
    
    if (row[2] != NULL)
        trap_receiver_port = atoi(row[2]);
    else 
        trap_receiver_port = 162;
    
    if (row[4] != NULL)
        strcpy(trap_receiver_v2_comm, row[4]);
    else 
        strcpy(trap_receiver_v2_comm, "");
    
    if (row[5] != NULL)
        trap_tcp_udp = atoi(row[5]);
    else 
        trap_tcp_udp = 0;
    
    if (row[6] != NULL && strlen(row[6])< 99)
        strcpy(trap_usm_user, row[6]);
    else 
        strcpy(trap_usm_user, "");
    
    if (row[7] != NULL)
        trap_security_level = atoi(row[7]);
    else 
        trap_security_level = 0;
    
    if (row[8] != NULL)
        trap_auth_algorithm = atoi(row[8]);
    else 
        trap_auth_algorithm = 0;
    
    if (row[9] != NULL && strlen(row[9])< 249)
        strcpy(trap_auth_pass, row[9]);
    else 
        strcpy(trap_auth_pass, "");
    
    if (row[10] != NULL)
        trap_priv_algorithm = atoi(row[10]);
    else 
        trap_priv_algorithm = 0;
    
    if (row[11] != NULL && strlen(row[11])< 249)
        strcpy(trap_priv_pass, row[11]);
    else 
        strcpy(trap_priv_pass, "");
    
    
    mysql_free_result(res);
    
    if (mysql_query(&mysql, "select engineid from trap;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query snmp!\n");
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    if (row[0] != NULL && strlen(row[0])< 19)
        strcpy(trap_engine_id, row[0]);
    else 
        strcpy(trap_engine_id, "8000000201098401");
    
    mysql_free_result(res);

    mysql_close(&mysql);  //close mysql connection
    
    if (!trap_receiver_snmpv2_en && !trap_receiver_snmpv3_en) 
    {
        exe_shell_cmd("killall snmptrapd"); 
        return;
    }
    
    //Begin
    //Automate to generate /etc/snmp/snmptrapd.conf
    const char *file_snmptrapd = "/etc/snmp/snmptrapd.conf"; // File path
    if (access(file_snmptrapd, F_OK) == 0) {
         // File exists, remove it                
         exe_shell_cmd("rm /etc/snmp/snmptrapd.conf"); 
    }
    FILE *file = fopen(file_snmptrapd, "w"); // Open file in write mode
    
    // Write content to the file
    if (trap_tcp_udp == 0) //udp
        fprintf(file, "snmpTrapdAddr udp:0.0.0.0:%d\n\n", trap_receiver_port);
    else //tcp
        fprintf(file, "snmpTrapdAddr tcp:0.0.0.0:%d\n\n", trap_receiver_port);
    fprintf(file, "disableAuthorization yes\n");
    
    if (trap_receiver_snmpv2_en) {
        fprintf(file, "authCommunity log,execute,net %s\n", trap_receiver_v2_comm);    
    }
    else {
        fprintf(file, "# authCommunity log,execute,net %s\n", trap_receiver_v2_comm);    
    }
    
    
    if (trap_receiver_snmpv3_en && trap_security_level != 0) {
        if (trap_security_level == 1) {
            fprintf(file, "createUser -e 0x%s  %s  %s  %s\n", trap_engine_id, trap_usm_user, auth[trap_auth_algorithm], trap_auth_pass); 
        }
        else if (trap_security_level == 2) {
            fprintf(file, "createUser -e 0x%s  %s  %s  %s  %s  %s\n", trap_engine_id, trap_usm_user, auth[trap_auth_algorithm], trap_auth_pass, priv[trap_priv_algorithm], trap_priv_pass);    
        }
        fprintf(file, "authUser log,net %s\n", trap_usm_user);
    }
    else {
        fprintf(file, "# createUser -e 0x%s  %s  noauth\n", trap_engine_id, trap_usm_user); 
        fprintf(file, "# authUser log,net %s\n", trap_usm_user);
    }
    
    fprintf(file, "# Trigger application script when a trap is received\n");
    fprintf(file, "traphandle default /usr/bin/script.sh\n");

    fclose(file);
    //End of build the file /etc/snmp/snmptrapd.conf
    //start snmptrapd
    if (trap_receiver_snmpv2_en ==1 || trap_receiver_snmpv3_en == 1) 
    {
        exe_shell_cmd("systemctl restart snmptrapd.service"); 
    }
}

int is_app_running(const char *app_name) 
{
    char command[256];
    snprintf(command, sizeof(command), "pgrep -f %s > /dev/null", app_name);

    int result = system(command);
    return (result == 0); // If system() returns 0, the app is running
}

//void config_snmpv3_user(void) must be executed after starting snmpd or within its runtime context
#if 0
//void config_snmpv3_user(bool isboot)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char      s[250];  
    int       user_count;
    
    unsigned char   trap_snmpv3_en;
    char            trap_comm[2][20];
    char            trap_usm_user[20];
    unsigned char   trap_security_level;
    unsigned char   trap_auth_algorithm;
    char            trap_auth_pass[20];
    unsigned char   trap_priv_algorithm;
    char            trap_priv_pass[20];
    
    int max_rows = 10;
    
    TableUsers useritems[10];
    
    const char *auth[2] ={"MD5", "SHA"};
    const char *priv[2] = {"DES", "AES"};
    
    if (!is_app_running("snmpd"))
        return;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    } 
    if (mysql_query(&mysql, "select * from snmp;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query snmp!\n");
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    int snmpv3_en = atoi(row[1]);
    
    mysql_free_result(res);
    
    if (mysql_query(&mysql, "select * from trap;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query trap!\n");
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    trap_snmpv3_en = atoi(row[1]);
        
    if (row[8] != NULL) 
        strcpy(trap_usm_user,row[8]);
    else 
        trap_snmpv3_en = 0;
    
    trap_security_level = atoi(row[9]);
    
    if (row[10] != NULL) 
        trap_auth_algorithm = atoi(row[10]);
    
    if (row[11] != NULL) 
        strcpy(trap_auth_pass, row[11]);
    else 
        strcpy(trap_auth_pass,"");
    
    if (row[12] != NULL)
        trap_priv_algorithm = atoi(row[12]);
    
    if (row[13] != NULL) 
        strcpy(trap_priv_pass, row[13]);
    else 
        strcpy(trap_priv_pass,"");
    
    mysql_free_result(res);
    
    if (snmpv3_en) 
    {
        //retrive user
        if (mysql_query(&mysql, "select * from snmpv3_user;") == 0)  //sucess return 0
        {
            // Store the result
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                user_count = 0;
                while ((row = mysql_fetch_row(res)) && user_count < max_rows)
                {
                    if (row[1] != NULL) 
                        strcpy(useritems[user_count].name, row[1]);
                    else 
                        continue;
                    useritems[user_count].level = atoi(row[7]);
                    
                    useritems[user_count].acl = atoi(row[2]); 
                    
                    if (row[3] != NULL) 
                        useritems[user_count].auth = atoi(row[3]);
                    
                    if (row[4] != NULL) 
                        strcpy(useritems[user_count].auth_pass, row[4]);
                    else 
                        strcpy(useritems[user_count].auth_pass, "\"\"");
                    
                    if (row[5] != NULL) 
                        useritems[user_count].priv = atoi(row[5]);
                    
                    if (row[6] != NULL) 
                        strcpy(useritems[user_count].priv_pass, row[6]);
                    else 
                        strcpy(useritems[user_count].priv_pass, "\"\"");
                    
                    if (row[8] != NULL)
                        strcpy(useritems[user_count].views, row[8]);
                    else 
                        continue; //invalid the current user retrive if views is empty
                    user_count++;
                }
                mysql_free_result(res);
                dbg_printf("Total User is %d\n", user_count);
            }
        }
    }
    mysql_close(&mysql);  //close mysql connection
    
    //net-snmp-config --create-snmpv3-user automatically add user to the file /var/lib/net-snmp/snmpd.conf
    if (snmpv3_en) 
    {
        if (isboot)   //When system boots, need to load every user
        {
            for (int i=0; i< user_count; i++) 
            {
                if (useritems[i].level == 0) //noAuthNoPriv 
                {
                    if ( useritems[i].acl == 0)               
                        snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro %s", useritems[i].name);
                    else if ( useritems[i].acl == 1)
                        snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user  %s", useritems[i].name);
            
                }
                else if (useritems[i].level == 1) //Auth,NoPriv
                {
                    if ( useritems[i].acl == 0)               
                        snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro %s  -a %s -A %s   %s", \
                                      useritems[i].auth_pass, \
                                      auth[useritems[i].auth], \
                                      useritems[i].name);
                    else if ( useritems[i].acl == 1)
                        snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -a %s -A %s   %s", \
                                    useritems[i].auth_pass, \
                                    auth[useritems[i].auth], \
                                    useritems[i].name);
                }
                else if (useritems[i].level == 2) //Auth,Priv
                {
                    if ( useritems[i].acl == 0)               
                        snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro %s  -a %s -A  %s  -x  %s  -X %s  %s", \
                                     useritems[i].auth_pass,  \
                                     auth[useritems[i].auth], \
                                     useritems[i].priv_pass,  \
                                     priv[useritems[i].priv], \
                                     useritems[i].name);
                    else if ( useritems[i].acl == 1)
                        snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -a %s -A  %s  -x  %s  -X %s  %s", 
                                     useritems[i].auth_pass, \
                                     auth[useritems[i].auth], \
                                     useritems[i].priv_pass, \
                                     priv[useritems[i].priv], \
                                     useritems[i].name);
                }
                exe_shell_cmd(s);
                dbg_printf("command is %s\n", s); 
                dbg_printf("Added a new user: %s to snmpd.conf\n", useritems[i].name);
            }
        }
        else //When add a new user, then add the latest user to the snmpd
        {
            if (useritems[user_count-1].level == 0) //noAuthNoPriv 
            {
                if ( useritems[user_count-1].acl == 0)               
                    snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro  %s", useritems[user_count-1].name);
                else if ( useritems[user_count-1].acl == 1)
                    snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user  %s", useritems[user_count-1].name);
            
            }
            else if (useritems[user_count-1].level == 1) //Auth,NoPriv
            {
                if ( useritems[user_count-1].acl == 0)               
                    snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro -a %s -A %s   %s", \
                                   useritems[user_count-1].auth_pass, \
                                   auth[useritems[user_count-1].auth], \
                                   useritems[user_count-1].name);
                else if ( useritems[user_count-1].acl == 1)
                    snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -a %s -A %s   %s", \
                                    useritems[user_count-1].auth_pass, \
                                    auth[useritems[user_count-1].auth], \
                                    useritems[user_count-1].name);
            }
            else if (useritems[user_count-1].level == 2) //Auth,Priv
            {
                if ( useritems[user_count-1].acl == 0)               
                    snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro -a %s -A  %s  -x  %s  -X %s  %s", \
                                    useritems[user_count-1].auth_pass, \
                                    auth[useritems[user_count-1].auth], \
                                    useritems[user_count-1].priv_pass, \
                                    priv[useritems[user_count-1].priv], \
                                    useritems[user_count-1].name);
                else if ( useritems[user_count-1].acl == 1)
                    snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -a %s -A  %s  -x  %s  -X %s  %s", \
                                    useritems[user_count-1].auth_pass, \
                                    auth[useritems[user_count-1].auth], \
                                    useritems[user_count-1].priv_pass, \
                                    priv[useritems[user_count-1].priv], \
                                    useritems[user_count-1].name);
            }
            exe_shell_cmd(s); 
            dbg_printf("cpmmand is %s\n", s);             
            dbg_printf("Added a new user: %s to snmpd.conf\n", useritems[user_count-1].name);            
        }
    }
    
    if (trap_snmpv3_en && isboot) 
    {
        if (trap_security_level == 0) //noAuthNoPriv 
        {
            snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro  %s", trap_usm_user);
        }
        else if (trap_security_level == 1) //Auth,NoPriv
        {
            snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro  -a %s -A %s   %s", trap_auth_pass, auth[trap_auth_algorithm], trap_usm_user);
        }
        else if (trap_security_level == 2) //Auth,Priv
        {
            snprintf(s, sizeof(s), "net-snmp-config --create-snmpv3-user -ro -a  %s  -A  %s  -x  %s  -X %s  %s", trap_auth_pass, auth[trap_auth_algorithm], trap_priv_pass, priv[trap_priv_algorithm], trap_usm_user);
        }
        exe_shell_cmd(s);
        dbg_printf("Added a trap user: %s to snmpd.conf\n", trap_usm_user);
    }
}
#endif

/**
 * @brief Configure the system email service based on database settings.
 *
 * This function connects to the MySQL database "smart_db" on localhost using
 * the root user. It retrieves the "email" field from the "email_cnf" table
 * to determine whether the email service should be enabled.
 *
 * If the "email" field is 1, the function restarts the "rlh-smtp.service";
 * otherwise, it stops the service.
 *
 * The function handles the following steps:
 *   - Initializes the MySQL handler.
 *   - Connects to the database.
 *   - Executes a query to get the email configuration.
 *   - Reads the query result and determines if email is enabled.
 *   - Closes the MySQL connection.
 *   - Starts or stops the SMTP service based on the configuration.
 *
 * @note If the database connection or query fails, the function returns without
 *       changing the service state.
 */
void config_email(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_email = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }
    if (mysql_query(&mysql, "select email from email_cnf;") != 0)  //sucess return 0
    {
        return;
    }
    
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
       enable_email = atoi(row[0]);
    else 
       enable_email = 0;
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
    if (enable_email == 1) {
        exe_shell_cmd("systemctl restart rlh-smtp.service");    
    }
    else {
        exe_shell_cmd("systemctl stop rlh-smtp.service");     
    }
}

typedef struct
{
    unsigned char pair;
    unsigned char type;
    unsigned char crypto;
    char remoteip[20];
    int  tcpport;
    unsigned char connection;
    unsigned char alarm;
} t_pairio;

t_pairio pairio;

void config_pairing(void)
{
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) return;

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        mysql_close(conn);
        return;
    }

    // Delete all entries from the table
    if (mysql_query(conn, "DELETE FROM tcp_connector_status")) {
        //dbg_printf("Failed to delete connectors from DB: %s\n", mysql_error(conn));
    } else {
        //dbg_printf("Deleted all connectors from database\n");
    }
    
    mysql_close(conn);
}

/**
 * @brief Enable or disable the Modbus service based on database configuration.
 *
 * This function retrieves the Modbus enable flag from the MySQL database
 * (table: modbus_conf) and controls the Modbus systemd service accordingly.
 *
 * The function performs the following actions:
 *   - Connects to the local MySQL database and reads the `modbus` field
 *     from the modbus_conf table.
 *   - Restarts the Modbus service when Modbus is enabled.
 *   - Stops the Modbus service when Modbus is disabled.
 *
 * @note
 *        This function executes shell commands and requires administrative
 *        privileges. Database and service management errors are handled on
 *        a best-effort basis without returning an explicit status.
 */
void config_modbus(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_modbus = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }
    
    if (mysql_query(&mysql, "SELECT modbus FROM modbus_conf") != 0)  //sucess return 0
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
       enable_modbus = atoi(row[0]);
    else 
       enable_modbus = 0;
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
    if (enable_modbus == 1) {
        exe_shell_cmd("systemctl restart modbus.service");    
    }
    else {
        exe_shell_cmd("systemctl stop modbus.service");   
    }
}

/**
 * @brief Enable or disable the DNP3 outstation service based on database configuration.
 *
 * This function reads the DNP3 link enable flag from the MySQL database
 * (table: dnp) and controls the OpenDNP3 outstation systemd service
 * accordingly.
 *
 * The function performs the following actions:
 *   - Connects to the local MySQL database and retrieves the `link`
 *     field from the dnp table.
 *   - Restarts the OpenDNP3 outstation service when the link is enabled.
 *   - Stops the OpenDNP3 outstation service when the link is disabled.
 *
 * @note
 *        This function executes shell commands and requires
 *        administrative privileges. Database and service control
 *        errors are handled on a best-effort basis without returning
 *        an explicit status.
 */
void config_dnp(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_dnp = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    } 
    if (mysql_query(&mysql, "select link from dnp;") != 0)  //sucess return 0
    {
        return;
    }
    
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
       enable_dnp = atoi(row[0]);
    else 
       enable_dnp = 0;
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
    if (enable_dnp == 1) {
        exe_shell_cmd("systemctl restart opendnp3-outstation.service");    
    }
    else {
        exe_shell_cmd("systemctl stop opendnp3-outstation.service");     
    }
}

/**
 * @brief Configure and control the MQTT broker service using database settings.
 *
 * This function reads MQTT broker configuration parameters from the
 * MySQL database (table: mqtt_broker) and applies them to the Mosquitto
 * broker configuration file. Based on the enable flag, it generates a
 * new configuration file and starts the broker, or stops the service
 * if the broker is disabled.
 *
 * The function performs the following actions:
 *   - Retrieves broker enable flag, listener port, maximum connections,
 *     anonymous access setting, TLS enable flag, and optional username
 *     and password from the database.
 *   - Generates /etc/mosquitto/mosquitto.conf with the retrieved settings.
 *   - Creates or updates the Mosquitto password file when anonymous
 *     access is disabled.
 *   - Enables optional TLS support using predefined certificate paths.
 *   - Restarts the mosquitto service to apply configuration changes,
 *     or stops the service if the broker is disabled.
 *
 * @note
 *        This function relies on fixed configuration paths and executes
 *        shell commands. Administrative privileges are required, and
 *        errors are handled on a best-effort basis without explicit
 *        return status.
 */
void config_mqtt_broker(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char      s[450];
    int enable_mqtt_broker = 0;
    int listener_port;
    int allow_anonymous ;
    int max_connections ;
    int tls;
    char username[100];
    char password[250];
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    } 
    if (mysql_query(&mysql, "select * from mqtt_broker;") != 0)  //sucess return 0
    {
        return;
    }
    
    res = mysql_store_result(&mysql);
    if (!res) {
        mysql_close(&mysql);
        return;
    }
    row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }
    if (row[1] != NULL)
       enable_mqtt_broker = atoi(row[1]);
    else 
       enable_mqtt_broker = 0;
    
    listener_port = (row[2] != NULL)? atoi(row[2]) : 1883;
    max_connections = (row[3] != NULL)? atoi(row[3]) : 100;
    allow_anonymous = (row[4] != NULL)? atoi(row[4]) : 0;
    
    if (row[5] != NULL && strlen(row[5])< 100)
        strcpy(username, row[5]);
    else 
        strcpy(username,"");
    
    if (row[6] != NULL && strlen(row[6]) < 250)
        strcpy(password, row[6]);
    
    tls = (row[7] != NULL)? atoi(row[7]) : 0;
    
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
    
    if (enable_mqtt_broker == 1) {
        //Begin
        //Automate to generate /etc/snmp/snmpd.conf
        const char *file_mosquitto = "/etc/mosquitto/mosquitto.conf"; // File path
        if (access(file_mosquitto, F_OK) == 0) {
            // File exists, remove it                
            exe_shell_cmd("rm /etc/mosquitto/mosquitto.conf"); 
        }
        FILE *file = fopen(file_mosquitto, "w"); // Open file in write mode
        fprintf(file, "# Mosquitto Broker configuration\n");
        // Write content to the file
        fprintf(file, "pid_file /run/mosquitto/mosquitto.pid\n"); 
        fprintf(file, "listener %d\n", listener_port);
        fprintf(file, "max_connections  %d\n", max_connections );
        
        if (allow_anonymous == 0) {
            snprintf(s, sizeof(s), "mosquitto_passwd -b -c /etc/mosquitto/passwd %s %s", username, password);
            exe_shell_cmd(s);
            fprintf(file, "allow_anonymous false\n");
            fprintf(file, "password_file /etc/mosquitto/passwd\n");            
        }
        else {
            fprintf(file, "allow_anonymous true\n");    
        }
        
        if (tls == 1) {
            fprintf(file, "protocol mqtt\n");  
            fprintf(file, "cafile /etc/ssl/mqtt/certs/broker/ca.crt\n");
            fprintf(file, "certfile /etc/ssl/mqtt/certs/broker/broker-server.crt\n"); 
            fprintf(file, "keyfile /etc/ssl/mqtt/certs/broker/server.key\n"); 
            fprintf(file, "require_certificate false\n");            
        }
        
        fclose(file);
        exe_shell_cmd("systemctl restart mosquitto.service"); 
    }
    else {
        exe_shell_cmd("systemctl stop mosquitto.service");     
    }
}

/**
 * @brief Enable or disable the MQTT publisher service based on database configuration.
 *
 * This function reads the MQTT publisher enable flag from the MySQL
 * database (table: mqtt_sub_conf) and controls the corresponding
 * systemd service accordingly.
 *
 * The function performs the following actions:
 *   - Connects to the local MySQL database and retrieves the
 *     `enable` field from the mqtt_sub_conf table.
 *   - Restarts the MQTT publisher service if the feature is enabled.
 *   - Stops the MQTT publisher service if the feature is disabled.
 *
 * @note
 *        This function executes shell commands and requires
 *        administrative privileges. Errors during database access
 *        or service control are handled on a best-effort basis.
 */
void config_mqtt_publisher(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_mqtt_pub = 0;
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);
        return;
    }
    if (mysql_query(&mysql, "select enable from mqtt_pub_conf;") != 0)  //sucess return 0
    {
        mysql_close(&mysql);
        return;
    }
    
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
       enable_mqtt_pub = atoi(row[0]);
    else 
       enable_mqtt_pub = 0;
    mysql_free_result(res);
    
    if (mysql_query(&mysql,
                    "UPDATE connection_status "
                    "SET mqtt_bitmask = mqtt_bitmask & 0x0F "
                    "WHERE id = 1") != 0)
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    mysql_close(&mysql);  //close mysql connection
    if (enable_mqtt_pub == 1) {
        exe_shell_cmd("systemctl restart rlh-mqtt-publisher.service"); 
    }
    else {
        exe_shell_cmd("systemctl stop rlh-mqtt-publisher.service");     
    }
}

/**
 * @brief Enable or disable the MQTT subscriber service based on database configuration.
 *
 * This function reads the MQTT subscriber enable flag from the MySQL
 * database (table: mqtt_sub_conf) and controls the corresponding
 * systemd service accordingly.
 *
 * The function performs the following actions:
 *   - Connects to the local MySQL database and retrieves the
 *     `enable` field from the mqtt_sub_conf table.
 *   - Restarts the MQTT subscriber service if the feature is enabled.
 *   - Stops the MQTT subscriber service if the feature is disabled.
 *
 * @note
 *        This function executes shell commands and requires
 *        administrative privileges. Errors during database access
 *        or service control are handled on a best-effort basis.
 */
void config_mqtt_subscriber(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_mqtt_sub = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);
        return;
    }
    if (mysql_query(&mysql, "select enable from mqtt_sub_conf;") != 0)  //sucess return 0
    {
        mysql_close(&mysql);
        return;
    }
    
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
       enable_mqtt_sub = atoi(row[0]);
    else 
       enable_mqtt_sub = 0;
    mysql_free_result(res);
    
    mysql_query(&mysql, "TRUNCATE TABLE mqtt_publisher_status;");
    if (mysql_query(&mysql,
                    "UPDATE connection_status "
                    "SET mqtt_bitmask = mqtt_bitmask & 0xF0 "
                    "WHERE id = 1") != 0)
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    mysql_close(&mysql);  //close mysql connection
    if (enable_mqtt_sub == 1) {
        exe_shell_cmd("systemctl restart rlh-mqtt-subscriber.service");    
    }
    else {
        exe_shell_cmd("systemctl stop rlh-mqtt-subscriber.service");     
    }
}

/**
 * @brief Configure DDS (Data Distribution Service) based on database enable flag
 * 
 * This function reads DDS configuration from the MySQL database table 'dds_config',
 * which contains the 'enable' flag. Based on this value, it stops all running DDS 
 * services and restarts them if DDS is enabled.
 * 
 * @details
 * **Database Schema Expected:**
 * - Table: dds_config
 * - Fields: enable (INT)
 * - Value meaning: 0 = disabled, 1 = enabled
 * 
 * **Service Management:**
 * The function manages two systemd services:
 * - rlh-dds-publisher.service
 * 
 * **Execution Flow:**
 * 1. Connects to MySQL database 'smart_db' on localhost
 * 2. Queries the 'enable' field from 'dds_config' table
 * 3. Parses the retrieved value (uses default if query fails or no data)
 * 4. Stops both DDS services to ensure a clean state
 * 5. If DDS is enabled (enable = 1):
 *    - Restarts both subscriber and publisher services
 * 6. If DDS is disabled (enable = 0), no services are started
 * 
 * **Default Behavior:**
 * - enable_dds defaults to 0 (disabled) if no configuration is found
 * 
 * **Return Value:**
 * - None (void function)
 * - Exits early without modifying services if database connection or query fails
 * 
 * **Error Handling:**
 * - Returns immediately if MySQL connection fails
 * - Returns immediately if SQL query fails
 * - Returns immediately if result set is NULL
 * - Uses default value (disabled) if row is NULL or enable field is NULL
 * 
 * **Notes:**
 * - All service commands use 'systemctl stop/restart'
 * - Services are unconditionally stopped before starting new ones
 * - Transport type is no longer configurable via database (uses default/system configuration)
 * 
 * @warning Database credentials are hardcoded (root/rlh@admin) - consider using config file
 * @warning Assumes MySQL server is running on localhost:3306
 * 
 * @see exe_shell_cmd() External function that executes system commands
 */
void config_dds_pub(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_dds = 0;
    
    mysql_init(&mysql);  // Initialize MySQL handler before connecting
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        return;  // Connection failed
    }

    if (mysql_query(&mysql, "SELECT enable FROM dds_pub_config;") != 0)  // Success returns 0
    {
        mysql_close(&mysql);
        return;  // Query failed
    }
    
    res = mysql_store_result(&mysql);
    if (res == NULL)
    {
        mysql_close(&mysql);
        return;  // No result set
    }
    
    row = mysql_fetch_row(res);
    if (row != NULL)
    {
        // Parse 'enable' field (0 = disabled, 1 = enabled)
        enable_dds = (row[0] != NULL) ? atoi(row[0]) : 0;
    }
    else
    {
        enable_dds = 0;
    }
    
    mysql_free_result(res);
    
    mysql_query(&mysql, "TRUNCATE TABLE dds_publisher_status;");

    mysql_query(&mysql, "UPDATE connection_status SET dds_bitmask = dds_bitmask & 0x0F;");
    
    mysql_close(&mysql);
    
    // Stop all DDS services first to ensure clean state
    exe_shell_cmd("systemctl stop rlh-dds-publisher.service");
    
    // Start appropriate services based on configuration
    if (enable_dds == 1)
    {
        exe_shell_cmd("systemctl restart rlh-dds-publisher.service");
    }
}

/**
 * @brief Configure DDS (Data Distribution Service) based on database enable flag
 * 
 * This function reads DDS configuration from the MySQL database table 'dds_config',
 * which contains the 'enable' flag. Based on this value, it stops all running DDS 
 * services and restarts them if DDS is enabled.
 * 
 * @details
 * **Database Schema Expected:**
 * - Table: dds_config
 * - Fields: enable (INT)
 * - Value meaning: 0 = disabled, 1 = enabled
 * 
 * **Service Management:**
 * The function manages two systemd services:
 * - rlh-dds-subscriber.service
 * - rlh-dds-publisher.service
 * 
 * **Execution Flow:**
 * 1. Connects to MySQL database 'smart_db' on localhost
 * 2. Queries the 'enable' field from 'dds_config' table
 * 3. Parses the retrieved value (uses default if query fails or no data)
 * 4. Stops both DDS services to ensure a clean state
 * 5. If DDS is enabled (enable = 1):
 *    - Restarts both subscriber and publisher services
 * 6. If DDS is disabled (enable = 0), no services are started
 * 
 * **Default Behavior:**
 * - enable_dds defaults to 0 (disabled) if no configuration is found
 * 
 * **Return Value:**
 * - None (void function)
 * - Exits early without modifying services if database connection or query fails
 * 
 * **Error Handling:**
 * - Returns immediately if MySQL connection fails
 * - Returns immediately if SQL query fails
 * - Returns immediately if result set is NULL
 * - Uses default value (disabled) if row is NULL or enable field is NULL
 * 
 * **Notes:**
 * - All service commands use 'systemctl stop/restart'
 * - Services are unconditionally stopped before starting new ones
 * - Transport type is no longer configurable via database (uses default/system configuration)
 * 
 * @warning Database credentials are hardcoded (root/rlh@admin) - consider using config file
 * @warning Assumes MySQL server is running on localhost:3306
 * 
 * @see exe_shell_cmd() External function that executes system commands
 */
void config_dds_sub(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_dds = 0;
    
    mysql_init(&mysql);  // Initialize MySQL handler before connecting
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        return;  // Connection failed
    }

    if (mysql_query(&mysql, "SELECT enable FROM dds_sub_config;") != 0)  // Success returns 0
    {
        mysql_close(&mysql);
        return;  // Query failed
    }
    
    res = mysql_store_result(&mysql);
    if (res == NULL)
    {
        mysql_close(&mysql);
        return;  // No result set
    }
    
    row = mysql_fetch_row(res);
    if (row != NULL)
    {
        // Parse 'enable' field (0 = disabled, 1 = enabled)
        enable_dds = (row[0] != NULL) ? atoi(row[0]) : 0;
    }
    else
    {
        enable_dds = 0;
    }
    
    mysql_free_result(res);
    
    mysql_query(&mysql, "TRUNCATE TABLE dds_publisher_status;");
    mysql_query(&mysql, "UPDATE connection_status SET dds_bitmask = dds_bitmask & 0xF0;");
    
    mysql_close(&mysql);
    
    // Stop all DDS services first to ensure clean state
    exe_shell_cmd("systemctl stop rlh-dds-subscriber.service"); 
    
    // Start appropriate services based on configuration
    if (enable_dds == 1)
    {
        exe_shell_cmd("systemctl restart rlh-dds-subscriber.service"); 
    }
}


/**
 * =============================================================================
 * config_opcua_server - Configure and control OPC UA server service
 * =============================================================================
 * 
 * This function reads the OPC UA server enable/disable setting from the
 * database and controls the systemd service accordingly. It ensures the
 * OPC UA server service is in the correct state based on the configuration.
 * 
 * Function Flow:
 * 
 *     1. Connect to MySQL database
 *     2. Query the 'enabled' field from opcua_server_config table
 *     3. Parse the value (0 = disabled, 1 = enabled)
 *     4. Stop the OPC UA server service (to ensure clean state)
 *     5. If enabled, restart the OPC UA server service
 *     6. If disabled, leave the service stopped
 * 
 * Database Operations:
 * 
 *     - Table: opcua_server_config
 *     - Query: SELECT enabled FROM opcua_server_config
 *     - Expected: Single row with 'enabled' field (0 or 1)
 * 
 * Service Management:
 * 
 *     - Service name: rlh-opcua-server.service
 *     - Uses systemctl commands to control the service
 *     - Always stops the service first to ensure clean state
 *     - Only restarts if enabled in configuration
 * 
 * Error Handling:
 * 
 *     - On database connection failure: Returns without action
 *     - On query failure: Returns without action
 *     - On no result set: Defaults to disabled (0)
 *     - On empty row: Defaults to disabled (0)
 * 
 * Thread Safety:
 * 
 *     - This function is not thread-safe
 *     - Should be called from a single thread or with proper synchronization
 *     - MySQL operations are blocking
 * 
 * @note
 *     This function uses exe_shell_cmd() which executes system commands.
 *     The caller must have appropriate permissions to manage systemd services.
 * 
 * @warning
 *     This function stops the OPC UA service before restarting. This may
 *     cause temporary disconnection of OPC UA clients.
 * 
 * Example:
 *     // Called from main initialization or configuration change
 *     config_opcua_server();
 * 
 * Dependencies:
 *     - MySQL client library (libmysqlclient)
 *     - systemd (systemctl command)
 *     - rlh-opcua-server.service (systemd service file)
 * 
 * =============================================================================
 */
void config_opcua_server(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_opcua_server = 0;
    
    mysql_init(&mysql);  // Initialize MySQL handler before connecting
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;  // Connection failed
    }

    if (mysql_query(&mysql, "SELECT enabled FROM opcua_server_config;") != 0)  // Success returns 0
    {
        mysql_close(&mysql);
        return;  // Query failed
    }
    
    res = mysql_store_result(&mysql);
    if (res == NULL)
    {
        mysql_close(&mysql);
        return;  // No result set
    }
    
    row = mysql_fetch_row(res);
    if (row != NULL)
    {
        // Parse 'enable' field (0 = disabled, 1 = enabled)
        enable_opcua_server = (row[0] != NULL) ? atoi(row[0]) : 0;
    }
    else
    {
        enable_opcua_server = 0;
    }
    
    mysql_free_result(res);
    //mysql_query(&mysql, "TRUNCATE TABLE dds_publisher_status;");
    mysql_query(&mysql, "UPDATE connection_status SET opcua_bitmask = opcua_bitmask & 0x0F;");
    
    // Wipe all rows: none can be valid at this point in the process lifetime.
    const char *truncate_query = "TRUNCATE TABLE opcua_client_connections";
    if (mysql_query(&mysql, truncate_query)) {
        dbg_printf("Failed to clear opcua_client_connections: %s\n",
                   mysql_error(&mysql));
    } else {
        dbg_printf("Cleared stale client records from opcua_client_connections\n");
    }
    
    mysql_close(&mysql);
    
    // Stop the OPC UA service first to ensure clean state
    exe_shell_cmd("systemctl stop rlh-opcua-server.service");
    
    // Start appropriate services based on configuration
    if (enable_opcua_server == 1)
    {
        exe_shell_cmd("systemctl restart rlh-opcua-server.service");
    }
}


/**
 * @brief Configure and control OPC UA client service based on database settings
 * 
 * This function reads the OPC UA client configuration from the database and 
 * starts or stops the OPC UA client service accordingly. It checks the 
 * 'enabled' flag in the 'opcua_config' table and controls the systemd service
 * 'rlh-opcua-client.service'.
 * 
 * @details The function performs the following steps:
 *          1. Connects to the MySQL database
 *          2. Selects the 'smart_db' database
 *          3. Queries the 'enabled' field from 'opcua_config' table
 *          4. If enabled=1, restarts the OPC UA client service
 *          5. If enabled=0, stops the OPC UA client service
 *          6. Cleans up database connection
 * 
 * @note The function uses 'exe_shell_cmd()' to execute systemctl commands
 * @note Database credentials are hardcoded (localhost, root, rlh@admin)
 * @note No return value - exits silently on database connection failures
 * 
 * @warning Make sure MySQL server is running before calling this function
 * @warning The OPC UA client service must be properly installed as a systemd service
 * 
 * @see exe_shell_cmd() - Function used to execute system commands
 * @see opcua_config - Database table containing OPC UA configuration
 */
void config_opcua_client(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    int enable_opcua_client = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        return;
    }
    mysql_query(&mysql, "use smart_db;"); 
    if (mysql_query(&mysql, "select enabled from opcua_client_config;") != 0)  //sucess return 0
    {
        return;
    }
    
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    if (row[0] != NULL)
       enable_opcua_client = atoi(row[0]);
    else 
       enable_opcua_client = 0;
    mysql_free_result(res);
    
    // mysql_query(&mysql, "TRUNCATE TABLE mqtt_publisher_status;");
    mysql_query(&mysql, "UPDATE connection_status SET opcua_bitmask = opcua_bitmask & 0xF0;");
    
    mysql_close(&mysql);  //close mysql connection
    if (enable_opcua_client == 1) {
        exe_shell_cmd("systemctl restart rlh-opcua-client.service");    
    }
    else {
        exe_shell_cmd("systemctl stop rlh-opcua-client.service");     
    }
}


/**
 * @brief Configure the HTTP/HTTPS web server using database settings.
 *
 * This function configures the nginx web server based on parameters
 * stored in the MySQL database (table: web). It enables or disables
 * HTTP and HTTPS services, selects the appropriate nginx configuration
 * template, and applies runtime settings such as ports and server name.
 *
 * The function performs the following steps:
 *   - Starts and enables the PHP-FPM service required by the web stack.
 *   - Clears existing nginx access and error logs.
 *   - Retrieves HTTP/HTTPS enable flags, port numbers, and server name
 *     from the database.
 *   - Stops nginx if both HTTP and HTTPS are disabled.
 *   - Selects one of three nginx configuration templates:
 *       - HTTP only
 *       - HTTPS only
 *       - Both HTTP and HTTPS
 *   - Updates listen ports and server_name directives in the selected
 *     configuration file.
 *   - Restarts nginx to apply the new configuration.
 *
 * @note
 *        This function relies on predefined nginx template files
 *        (/etc/http.enable, /etc/https.enable, /etc/http_https.enable)
 *        and fixed line numbers within those templates. Changes to
 *        template structure may require code updates.
 *
 * @warning
 *        This function executes shell commands and requires
 *        administrative privileges. Errors are handled on a
 *        best-effort basis and are not explicitly reported.
 */
void config_httpd(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;

    char s[250];
    char servername[100];
    int https = 0, http = 0, https_port = 443, http_port = 80;

    exe_shell_cmd("systemctl start php-fpm");
    exe_shell_cmd("systemctl enable php-fpm");
    // Clear nginx access and error logs
    exe_shell_cmd("> /var/log/nginx/access.log");
    exe_shell_cmd("> /var/log/nginx/error.log");

    // Initialize and connect to the MySQL database
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    // Query the `web` table for configuration settings
    if (mysql_query(&mysql, "SELECT * FROM web;") != 0) {
        mysql_close(&mysql);
        return;
    }

    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);

    // Parse the configuration values from the row
    if (row[0] != NULL) https      = atoi(row[0]);
    if (row[1] != NULL) http       = atoi(row[1]);
    if (row[3] != NULL) https_port = atoi(row[3]);
    if (row[4] != NULL) http_port  = atoi(row[4]);
    if (row[6] != NULL && strlen(row[6]) > 0) {
        strncpy(servername, row[6], sizeof(servername) - 1);
        servername[sizeof(servername) - 1] = '\0';  // Ensure null-termination
    } else {
        strncpy(servername, "example.com", sizeof(servername) - 1);
        servername[sizeof(servername) - 1] = '\0';  // Ensure null-termination
    }

    mysql_free_result(res);
    mysql_close(&mysql);

    // If both protocols are disabled, stop nginx
    if (http == 0 && https == 0) {
        exe_shell_cmd("systemctl stop nginx");
        return;
    }

    // Select and apply the correct template based on which protocols are enabled
    if (http == 1 && https == 0) {
        // HTTP only
        exe_shell_cmd("cp /etc/http.enable /etc/nginx/sites-available/default_server");
        snprintf(s, sizeof(s), "    listen %d;", http_port);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 3, s);
        snprintf(s, sizeof(s), "    server_name %s;", servername);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 4, s);
    }
    else if (http == 0 && https == 1) {
        // HTTPS only
        exe_shell_cmd("cp /etc/https.enable /etc/nginx/sites-available/default_server");
        snprintf(s, sizeof(s), "    listen %d ssl;", https_port);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 3, s);
        snprintf(s, sizeof(s), "    server_name %s;", servername);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 4, s);
    }
    else if (http == 1 && https == 1) {
        // Both HTTP and HTTPS
        exe_shell_cmd("cp /etc/http_https.enable /etc/nginx/sites-available/default_server");

        // Modify HTTP block
        snprintf(s, sizeof(s), "    listen %d;", http_port);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 3, s);
        snprintf(s, sizeof(s), "    server_name %s;", servername);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 4, s);

        // Modify HTTPS block
        snprintf(s, sizeof(s), "    listen %d ssl;", https_port);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 32, s);
        snprintf(s, sizeof(s), "    server_name %s;", servername);
        modify_line_in_file("/etc/nginx/sites-available/default_server", 33, s);
    }

    // Reload nginx to apply changes
    exe_shell_cmd("systemctl restart nginx");
}

/**
 * @brief Update the PHP timezone configuration.
 *
 * This function updates the PHP configuration file to set the
 * `date.timezone` directive to the specified value. It modifies a
 * predefined line in the php.ini file so that PHP scripts use the
 * correct timezone.
 *
 * @param timezone
 *        String containing the PHP timezone configuration line
 *        (e.g. `date.timezone = "Asia/Shanghai"`).
 *
 * @note
 *        The function assumes a fixed line number in php.ini.
 *        Changes to the PHP configuration file structure may
 *        require updating this line number.
 */
void set_php_timezone(const char *timezone)
{
    // Assuming line 968 in php.ini needs update for timezone setting
    modify_line_in_file("/etc/php/apache2-php8/php.ini", 968, timezone);
}

/**
 * @brief Manually set system date and time.
 *
 * This function disables automatic NTP synchronization, sets the
 * system date and time using `timedatectl`, and synchronizes the
 * hardware clock (RTC) with the updated system time.
 *
 * It is intended for manual time configuration when NTP is disabled.
 *
 * @param date_str
 *        Date string in YYYY-MM-DD format.
 *
 * @param time_str
 *        Time string in HH:MM:SS format.
 *
 * @note
 *        This function requires administrative privileges and
 *        executes shell commands. Errors are not explicitly returned
 *        and are handled on a best-effort basis.
 */
void set_system_date_time(const char *date_str, const char *time_str)
{
    char cmd[256];

    // Disable systemd-timesyncd NTP sync before manual time set
    exe_shell_cmd("systemctl stop systemd-timesyncd.service");
    exe_shell_cmd("timedatectl set-ntp false");

    // Set system time via timedatectl
    snprintf(cmd, sizeof(cmd), "timedatectl set-time \"%s %s\"", date_str, time_str);
    exe_shell_cmd(cmd);

    // Sync hardware clock to system time
    exe_shell_cmd("hwclock --systohc");

    // Optionally restart systemd-timesyncd or enable NTP if needed later
    // exe_shell_cmd("timedatectl set-ntp true");
    // exe_shell_cmd("systemctl start systemd-timesyncd.service");
}


/**
 * @brief Apply system, PHP, and MySQL timezone based on a numeric UTC offset.
 *
 * Maps the configured numeric UTC offset (UTC-12 to UTC+12) to a predefined
 * IANA timezone and applies the timezone to the system, PHP, and MySQL.
 *
 * The selected IANA timezone is applied to:
 *   - System: Updates /etc/localtime to point to the corresponding
 *             /usr/share/zoneinfo file.
 *   - PHP: Updates the PHP date.timezone setting.
 *   - MySQL: Sets both the global and session time_zone variables to the
 *            corresponding IANA timezone name.
 *
 * MySQL uses the IANA timezone name (for example, "America/Los_Angeles")
 * rather than a fixed UTC offset (for example, "-08:00"). This allows MySQL
 * to use the timezone transition tables loaded from tzdata and automatically
 * apply daylight saving time (DST) when applicable.
 *
 * For example, when zone is -8, the function selects:
 *
 *   America/Los_Angeles
 *
 * During standard time, MySQL uses UTC-8 (PST), and during daylight saving
 * time, MySQL automatically uses UTC-7 (PDT).
 *
 * The numeric offset-to-IANA mapping is predefined and therefore represents
 * a default timezone for each UTC offset. It does not allow the user to
 * select between multiple regions that may share the same UTC offset.
 *
 * If the provided offset is outside the supported range, the function falls
 * back to UTC.
 *
 * @param zone
 *        Timezone offset relative to UTC, in hours (e.g. -8 for UTC-8,
 *        0 for UTC, 8 for UTC+8).
 *
 * @note
 *        This function executes shell commands and requires appropriate
 *        system privileges.
 *
 * @note
 *        MySQL/MariaDB timezone tables must be populated with tzdata
 *        transition information for named timezones and DST to work
 *        correctly. The tzdata used by this system should be generated
 *        using the "fat" format for compatibility with mysql_tzinfo_to_sql.
 */
void apply_timezone(int zone)
{
    char cmd[256];
    char php_tz_line[128];
    char mysql_tz[64];

    MYSQL mysql;
    char query[256];

    /*
     * Map the numeric timezone setting to an IANA timezone.
     *
     * IMPORTANT:
     *
     * mysql_tz MUST be an IANA timezone name such as:
     *
     *     America/Los_Angeles
     *
     * NOT:
     *
     *     -08:00
     *
     * because -08:00 is a fixed offset and has no DST rules.
     */
    switch(zone)
    {
        case -12:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Etc/GMT+12 /etc/localtime");
            strcpy(php_tz_line, "date.timezone = \"Etc/GMT+12\"");
            strcpy(mysql_tz, "Etc/GMT+12");
            break;

        case -11:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Pacific/Midway /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Pacific/Midway\"");
            strcpy(mysql_tz,"Pacific/Midway");
            break;

        case -10:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Pacific/Honolulu /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Pacific/Honolulu\"");
            strcpy(mysql_tz,"Pacific/Honolulu");
            break;

        case -9:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/Anchorage /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/Anchorage\"");
            strcpy(mysql_tz,"America/Anchorage");
            break;

        case -8:
            /*
             * California / Pacific Time
             * This is the important one for your device.
             * America/Los_Angeles contains the PST/PDT DST rules.
             */
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/Los_Angeles /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/Los_Angeles\"");
            strcpy(mysql_tz,"America/Los_Angeles");
            break;

        case -7:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/Denver /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/Denver\"");
            strcpy(mysql_tz,"America/Denver");
            break;

        case -6:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/Chicago /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/Chicago\"");
            strcpy(mysql_tz,"America/Chicago");
            break;

        case -5:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/New_York /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/New_York\"");
            strcpy(mysql_tz,"America/New_York");
            break;

        case -4:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/Halifax /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/Halifax\"");
            strcpy(mysql_tz,"America/Halifax");
            break;

        case -3:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/America/Montevideo /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"America/Montevideo\"");
            strcpy(mysql_tz,"America/Montevideo");
            break;

        case 0:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/UTC /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"UTC\"");
            strcpy(mysql_tz,"UTC");
            break;

        case 1:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Europe/Berlin /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Europe/Berlin\"");
            strcpy(mysql_tz,"Europe/Berlin");
            break;

        case 2:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Africa/Cairo /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Africa/Cairo\"");
            strcpy(mysql_tz,"Africa/Cairo");
            break;

        case 3:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Europe/Moscow /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Europe/Moscow\"");
            strcpy(mysql_tz,"Europe/Moscow");
            break;

        case 4:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Asia/Baku /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Asia/Baku\"");
            strcpy(mysql_tz,"Asia/Baku");
            break;

        case 5:
            strcpy(cmd, "ln -sf /usr/share/zoneinfo/Asia/Tashkent /etc/localtime");
            strcpy(php_tz_line, "date.timezone = \"Asia/Tashkent\"");
            strcpy(mysql_tz,"Asia/Tashkent");
            break;

        case 6:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Asia/Dhaka /etc/localtime");

            strcpy(php_tz_line,"date.timezone = \"Asia/Dhaka\"");

            strcpy(mysql_tz,"Asia/Dhaka");
            break;

        case 7:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Asia/Bangkok /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Asia/Bangkok\"");
            strcpy(mysql_tz,"Asia/Bangkok");
            break;

        case 8:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Asia/Shanghai /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Asia/Shanghai\"");
            strcpy(mysql_tz,"Asia/Shanghai");
            break;

        case 9:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Asia/Tokyo /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Asia/Tokyo\"");
            strcpy(mysql_tz,"Asia/Tokyo");
            break;

        case 10:
            strcpy(cmd, "ln -sf /usr/share/zoneinfo/Australia/Sydney /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Australia/Sydney\"");
            strcpy(mysql_tz,"Australia/Sydney");
            break;

        case 11:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Pacific/Noumea /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Pacific/Noumea\"");
            strcpy(mysql_tz,"Pacific/Noumea");
            break;

        case 12:
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/Pacific/Auckland /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"Pacific/Auckland\"");
            strcpy(mysql_tz,"Pacific/Auckland");
            break;

        default:
            /*
             * Invalid timezone -> UTC
             */
            strcpy(cmd,"ln -sf /usr/share/zoneinfo/UTC /etc/localtime");
            strcpy(php_tz_line,"date.timezone = \"UTC\"");
            strcpy(mysql_tz,"UTC");
            break;
    }

    /*
     * ---------------------------------------------------------
     * 1. Apply Linux timezone
     * ---------------------------------------------------------
     */
    exe_shell_cmd(cmd);

    /*
     * ---------------------------------------------------------
     * 2. Apply PHP timezone
     * ---------------------------------------------------------
     */
    set_php_timezone(php_tz_line);

    /*
     * ---------------------------------------------------------
     * 3. Apply MySQL timezone
     * ---------------------------------------------------------
     *
     * Use the IANA timezone name.
     *
     * Example:
     *
     *     SET GLOBAL time_zone = 'America/Los_Angeles';
     *
     * NOT:
     *
     *     SET GLOBAL time_zone = '-08:00';
     *
     * The named timezone allows MySQL to use its
     * time_zone_transition tables for DST.
     */
    mysql_init(&mysql);

    if (!mysql_real_connect(&mysql,
                            "localhost",
                            "root",
                            "rlh@admin",
                            "smart_db",
                            3306,
                            NULL,
                            0))
    {
        fprintf(stderr,"Failed to connect MySQL while applying timezone: %s\n",mysql_error(&mysql));
        return;
    }

    /*
     * Set GLOBAL timezone.
     * This affects NEW MySQL connections.
     */
    snprintf(query,
             sizeof(query),
             "SET GLOBAL time_zone = '%s';",
             mysql_tz);

    if (mysql_query(&mysql, query) != 0)
    {
        fprintf(stderr,
                "Failed to set MySQL GLOBAL timezone to %s: %s\n",
                mysql_tz,
                mysql_error(&mysql));
    }

    ///*
    // * Set SESSION timezone.
    // *
    // * This affects the current connection.
    // */
    //snprintf(query,
    //         sizeof(query),
    //         "SET SESSION time_zone = '%s';",
    //         mysql_tz);
    //
    //if (mysql_query(&mysql, query) != 0)
    //{
    //    fprintf(stderr,
    //            "Failed to set MySQL SESSION timezone to %s: %s\n",
    //            mysql_tz,
    //            mysql_error(&mysql));
    //}
    //
    ///*
    // * Verify what MySQL accepted.
    // */
    //if (mysql_query(&mysql,
    //                "SELECT @@global.time_zone, @@session.time_zone;") == 0)
    //{
    //    MYSQL_RES *tz_res = mysql_store_result(&mysql);
    //
    //    if (tz_res)
    //    {
    //        MYSQL_ROW tz_row = mysql_fetch_row(tz_res);
    //
    //        if (tz_row)
    //        {
    //            dbg_printf("MySQL GLOBAL timezone : %s\n",
    //                   tz_row[0] ? tz_row[0] : "NULL");
    //
    //            dbg_printf("MySQL SESSION timezone: %s\n",
    //                   tz_row[1] ? tz_row[1] : "NULL");
    //        }
    //
    //        mysql_free_result(tz_res);
    //    }
    //}

    mysql_close(&mysql);
}


 /**
  * @brief Configure system time, timezone, and NTP settings using database values.
  *
  * Retrieves NTP and time configuration parameters from the MySQL database
  * (table: ntp) and applies the configuration to the system.
  *
  * The function supports both:
  *   - Automatic time synchronization using NTP
  *   - Manual date/time configuration
  *
  * The function performs the following operations:
  *
  *   - Reads the NTP enable flag, numeric timezone offset, primary and
  *     secondary NTP server addresses, and optional manual date/time values
  *     from the ntp table.
  *
  *   - Stops any running NTP daemon before changing the time configuration.
  *
  *   - If NTP mode is enabled:
  *       - Stops and disables systemd-timesyncd to prevent conflicts with ntpd.
  *       - Stops the existing ntpd service.
  *       - Updates /etc/ntp.conf with the configured primary and secondary
  *         NTP servers.
  *       - Applies the selected system, PHP, and MySQL timezone.
  *       - Enables and starts the ntpd service.
  *       - Waits briefly for the initial NTP synchronization.
  *
  *   - If manual mode is selected:
  *       - Applies the selected system, PHP, and MySQL timezone.
  *       - Sets the system date and time using the values stored in the
  *         database.
  *       - Ensures the ntpd service remains stopped.
  *
  * Timezone handling:
  *
  *   The numeric timezone offset stored in the database is mapped to a
  *   predefined IANA timezone by apply_timezone().
  *
  *   For example:
  *
  *       zone = -8
  *           -> America/Los_Angeles
  *
  *   The IANA timezone name is used for MySQL rather than a fixed UTC offset
  *   such as "-08:00". This allows MySQL/MariaDB to use its timezone
  *   transition tables and automatically apply daylight saving time (DST).
  *
  *   For America/Los_Angeles, MySQL therefore automatically uses:
  *
  *       PST (UTC-8) during standard time
  *       PDT (UTC-7) during daylight saving time
  *
  *   The MySQL timezone tables must be populated with the system tzdata
  *   transition information. The tzdata used by this system should be
  *   generated using the "fat" format so that mysql_tzinfo_to_sql can load
  *   the required transition data.
  *
  * The function does not explicitly reset MySQL's timezone to "SYSTEM" after
  * applying the timezone. apply_timezone() configures MySQL directly with
  * the appropriate IANA timezone name.
  *
  * This function does not return a value. Errors are reported via stderr,
  * and partial configuration may still be applied if individual operations
  * fail.
  */
void config_ntp(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;

    char pri_server[50] = {0};
    char sec_server[50] = {0};
    char s[250];

    int ntp = 0;
    int zone = 0;

    // For manual date/time config
    char manual_date[20] = {0};
    char manual_time[20] = {0};
    
    exe_shell_cmd(
        "if [ \"$(mysql -uroot -prlh@admin -Nse "
        "'SELECT COUNT(*) FROM mysql.time_zone_transition;' "
        "2>/dev/null)\" = \"0\" ]; then "
        "mariadb-tzinfo-to-sql /usr/share/zoneinfo | "
        "mysql -uroot -prlh@admin mysql; "
        "fi"
    );
    
    //exe_shell_cmd("mariadb-tzinfo-to-sql /usr/share/zoneinfo | mysql -uroot -prlh@admin mysql");

    // Initialize and connect to MySQL
    mysql_init(&mysql);

    if (!mysql_real_connect(&mysql,
                            "localhost",
                            "root",
                            "rlh@admin",
                            "smart_db",
                            3306,
                            NULL,
                            0))
    {
        fprintf(stderr, "Fail to connect MySQL: %s\n",
                mysql_error(&mysql));
        return;
    }

    if (mysql_query(&mysql, "SELECT * FROM ntp;") != 0)
    {
        fprintf(stderr, "Failed to query data from DB: %s\n",
                mysql_error(&mysql));

        mysql_close(&mysql);
        return;
    }

    res = mysql_store_result(&mysql);

    if (!res)
    {
        fprintf(stderr, "MySQL store result error: %s\n",
                mysql_error(&mysql));

        mysql_close(&mysql);
        return;
    }

    row = mysql_fetch_row(res);

    if (row != NULL)
    {
        if (row[0] != NULL)
            ntp = atoi(row[0]);

        if (row[1] != NULL)
            zone = atoi(row[1]);

        if (row[2] != NULL)
            strncpy(pri_server,
                    row[2],
                    sizeof(pri_server) - 1);

        if (row[4] != NULL)
            strncpy(sec_server,
                    row[4],
                    sizeof(sec_server) - 1);

        if (row[6] != NULL)
            strncpy(manual_date,
                    row[6],
                    sizeof(manual_date) - 1);

        if (row[7] != NULL)
            strncpy(manual_time,
                    row[7],
                    sizeof(manual_time) - 1);
    }

    mysql_free_result(res);
    mysql_close(&mysql);

    /*
     * Stop any existing NTP process.
     */
    exe_shell_cmd("killall ntpd");

    if (ntp == 1)       // NTP mode
    {
        /*
         * Stop systemd-timesyncd to avoid conflict.
         */
        exe_shell_cmd("systemctl stop systemd-timesyncd.service");
        exe_shell_cmd("systemctl disable systemd-timesyncd.service");
        exe_shell_cmd("systemctl stop ntpd.service");

        /*
         * Configure primary NTP server.
         */
        snprintf(s, sizeof(s),"server %s iburst",pri_server);
        modify_line_in_file("/etc/ntp.conf", 6, s);

        /*
         * Configure secondary NTP server.
         */
        if (sec_server[0] != '\0')
        {
            snprintf(s, sizeof(s),"server %s iburst",sec_server);
        }
        else
        {
            snprintf(s, sizeof(s),"#server placeholder iburst");
        }

        modify_line_in_file("/etc/ntp.conf", 7, s);

        /*
         * Apply Linux + PHP + MySQL timezone.
         *
         * IMPORTANT:
         * apply_timezone() now uses a named IANA timezone
         * for MySQL, e.g. America/Los_Angeles.
         *
         * This allows MySQL to automatically apply DST.
         */
        apply_timezone(zone);
         /*
         * Force MySQL to reload timezone tables without restart
         * This ensures the timezone change takes effect immediately
         */
        {
            MYSQL mysql2;
            mysql_init(&mysql2);
            
            if (mysql_real_connect(&mysql2, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
            {
                // Force MySQL to reload timezone tables
                mysql_query(&mysql2, "FLUSH TABLES mysql.time_zone_name;");
                mysql_query(&mysql2, "FLUSH TABLES mysql.time_zone_transition;");
                mysql_query(&mysql2, "FLUSH TABLES mysql.time_zone_transition_type;");
                
                // Re-apply the timezone to global and session
                // Get the timezone from the last apply_timezone call
                // We need to store mysql_tz from apply_timezone, but for now we'll use zone mapping
                char query_tz[256];
                
                // Map zone to timezone string again (or better, store it globally)
                // For simplicity, we'll use the same mapping as apply_timezone
                const char *tz_names[] = {
                    "Etc/GMT+12", "Pacific/Midway", "Pacific/Honolulu", 
                    "America/Anchorage", "America/Los_Angeles", "America/Denver",
                    "America/Chicago", "America/New_York", "America/Halifax",
                    "America/Montevideo", "UTC", "Europe/Berlin",
                    "Africa/Cairo", "Europe/Moscow", "Asia/Baku",
                    "Asia/Tashkent", "Asia/Dhaka", "Asia/Bangkok",
                    "Asia/Shanghai", "Asia/Tokyo", "Australia/Sydney",
                    "Pacific/Noumea", "Pacific/Auckland"
                };
                
                int tz_index = zone + 12; // -12 maps to index 0
                if (tz_index < 0 || tz_index >= 23) {
                    tz_index = 10; // default to UTC (index 10)
                }
                
                snprintf(query_tz, sizeof(query_tz), "SET GLOBAL time_zone = '%s';", tz_names[tz_index]);
                mysql_query(&mysql2, query_tz);
                
                snprintf(query_tz, sizeof(query_tz), "SET SESSION time_zone = '%s';", tz_names[tz_index]);
                mysql_query(&mysql2, query_tz);
                
                // Also use PERSIST for MySQL 8.0+ to make it survive restarts
                snprintf(query_tz, sizeof(query_tz), "SET PERSIST time_zone = '%s';", tz_names[tz_index]);
                mysql_query(&mysql2, query_tz);
                
                mysql_close(&mysql2);
                
                dbg_printf("MySQL timezone tables reloaded and timezone re-applied successfully\n");
            }
            else
            {
                fprintf(stderr, "Failed to reconnect to MySQL for timezone reload\n");
            }
        }    

        /*
         * Start NTP.
         */
        exe_shell_cmd("systemctl enable ntpd.service");
        exe_shell_cmd("systemctl start ntpd.service");

        /*
         * Give NTP some time to synchronize.
         */
        sleep(2);
    }
    else    // Manual mode
    {
        /*
         * Apply Linux + PHP + MySQL timezone first.
         */
        apply_timezone(zone);
        
        /*
         * Force MySQL to reload timezone tables without restart
         * This ensures the timezone change takes effect immediately
         */
        {
            MYSQL mysql2;
            mysql_init(&mysql2);
            
            if (mysql_real_connect(&mysql2, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
            {
                // Force MySQL to reload timezone tables
                mysql_query(&mysql2, "FLUSH TABLES mysql.time_zone_name;");
                mysql_query(&mysql2, "FLUSH TABLES mysql.time_zone_transition;");
                mysql_query(&mysql2, "FLUSH TABLES mysql.time_zone_transition_type;");
                
                // Re-apply the timezone to global and session
                const char *tz_names[] = {
                    "Etc/GMT+12", "Pacific/Midway", "Pacific/Honolulu", 
                    "America/Anchorage", "America/Los_Angeles", "America/Denver",
                    "America/Chicago", "America/New_York", "America/Halifax",
                    "America/Montevideo", "UTC", "Europe/Berlin",
                    "Africa/Cairo", "Europe/Moscow", "Asia/Baku",
                    "Asia/Tashkent", "Asia/Dhaka", "Asia/Bangkok",
                    "Asia/Shanghai", "Asia/Tokyo", "Australia/Sydney",
                    "Pacific/Noumea", "Pacific/Auckland"
                };
                
                int tz_index = zone + 12;
                if (tz_index < 0 || tz_index >= 23) {
                    tz_index = 10;
                }
                
                char query_tz[256];
                snprintf(query_tz, sizeof(query_tz), "SET GLOBAL time_zone = '%s';", tz_names[tz_index]);
                mysql_query(&mysql2, query_tz);
                
                snprintf(query_tz, sizeof(query_tz), "SET SESSION time_zone = '%s';", tz_names[tz_index]);
                mysql_query(&mysql2, query_tz);
                
                // Use PERSIST for MySQL 8.0+
                snprintf(query_tz, sizeof(query_tz), "SET PERSIST time_zone = '%s';", tz_names[tz_index]);
                mysql_query(&mysql2, query_tz);
                
                mysql_close(&mysql2);
                
                dbg_printf("MySQL timezone tables reloaded and timezone re-applied successfully\n");
            }
            else
            {
                fprintf(stderr, "Failed to reconnect to MySQL for timezone reload\n");
            }
        }
        /*
         * Set the actual system clock.
         */
        if (manual_date[0] && manual_time[0])
        {
            set_system_date_time(manual_date,
                                 manual_time);
        }
        else
        {
            dbg_printf("Manual date/time not set in DB\n");
        }

        /*
         * NTP must remain stopped in manual mode.
         */
        exe_shell_cmd("killall ntpd");
    }
    
    // exe_shell_cmd("systemctl restart mysqld php-fpm");
    
    exe_shell_cmd("mysqladmin -u root -prlh@admin reload");
    exe_shell_cmd("systemctl restart php-fpm");
    /*
     * DO NOT do:
     *
     * SET GLOBAL time_zone = 'SYSTEM'
     *
     * here.
     *
     * apply_timezone() has already configured MySQL
     * with the correct named timezone.
     *
     * Using 'SYSTEM' here is unnecessary and can hide
     * the actual timezone configuration.
     */
}

/****************************************************************************
 * @brief  Retrieve the IP address and subnet mask of a network interface.
 *
 * This function opens a socket and uses ioctl calls to query the IP 
 * address and netmask of the specified network interface.
 *
 * @param interface  Name of the network interface (e.g., "eth0", "wlan0")
 * @param ip         Pointer to a buffer to store the IP address as a string.
 * @param netmask    Pointer to a buffer to store the netmask as a string.
 *
 * @note If the IP or netmask cannot be retrieved, the function sets the 
 *       corresponding buffer to "N/A" and prints an error message to stderr.
 * @note The buffers pointed to by `ip` and `netmask` must be large enough
 *       to hold an IPv4 address string (at least 16 bytes recommended).
 *
 * @return void
 ***************************************************************************/
void get_ip_and_netmask(const char *interface, char *ip, char *netmask) 
{
    int fd;
    struct ifreq ifr;

    // Open a socket for ioctl
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("Socket error");
        exit(EXIT_FAILURE);
    }

    // Set the interface name
    strncpy(ifr.ifr_name, interface, IFNAMSIZ);

    // Get the IP address
    if (ioctl(fd, SIOCGIFADDR, &ifr) == 0) {
        struct sockaddr_in *addr = (struct sockaddr_in *)&ifr.ifr_addr;
        strcpy(ip, inet_ntoa(addr->sin_addr));
    } else {
        perror("Failed to get IP address");
        strcpy(ip, "N/A");
    }

    // Get the Netmask
    if (ioctl(fd, SIOCGIFNETMASK, &ifr) == 0) {
        struct sockaddr_in *netmask_addr = (struct sockaddr_in *)&ifr.ifr_addr;
        strcpy(netmask, inet_ntoa(netmask_addr->sin_addr));
    } else {
        perror("Failed to get Netmask");
        strcpy(netmask, "N/A");
    }

    close(fd);
}


/****************************************************************************
 * @brief  Convert an IPv4 netmask string to CIDR notation.
 *
 * This function takes a standard IPv4 netmask (e.g., "255.255.255.0") 
 * and calculates the corresponding CIDR prefix length (e.g., 24).
 *
 * @param netmask  The IPv4 netmask string in dot-decimal notation.
 *
 * @return The CIDR prefix length as an integer (0–32). Returns 0 if the 
 *         netmask is invalid or all zeros.
 *
 * @note The function expects a valid IPv4 netmask string. Behavior is 
 *       undefined if the input is not a valid IPv4 address.
 ***************************************************************************/
int netmask_to_cidr(const std::string& netmask) 
{
    struct in_addr addr;
    inet_pton(AF_INET, netmask.c_str(), &addr);
    uint32_t mask = ntohl(addr.s_addr);
    int cidr = 0;
    while (mask) {
        cidr += (mask & 1);
        mask >>= 1;
    }
    return cidr;
}

/****************************************************************************
 * @brief  Retrieve the default gateway IP address of the system.
 *
 * This function reads the `/proc/net/route` file to find the default
 * route (destination 0.0.0.0) and extracts the corresponding gateway
 * IP address.
 *
 * @param gateway  Pointer to a buffer where the gateway IP address as
 *                 a string will be stored.
 *
 * @note If the default gateway cannot be found or the `/proc/net/route`
 *       file cannot be opened, the function sets the buffer to "N/A".
 * @note The buffer pointed to by `gateway` must be large enough to hold
 *       an IPv4 address string (at least 16 bytes recommended).
 *
 * @return void
 ***************************************************************************/
void get_default_gateway(char *gateway) 
{
    FILE *fp = fopen("/proc/net/route", "r");
    char line[256];
    char iface[IFNAMSIZ];
    unsigned long dest, gateway_addr;

    if (!fp) {
        perror("Failed to open /proc/net/route");
        strcpy(gateway, "N/A");
        return;
    }

    // Skip the first line (header)
    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp)) {
        sscanf(line, "%s\t%lx\t%lx", iface, &dest, &gateway_addr);
        if (dest == 0) {  // Default route
            struct in_addr gw_addr = {.s_addr = gateway_addr};
            strcpy(gateway, inet_ntoa(gw_addr));
            fclose(fp);
            return;
        }
    }

    strcpy(gateway, "N/A");
    fclose(fp);
}


/****************************************************************************
 * @brief  Check if a string is a valid IPv4 address.
 *
 * Uses inet_pton to validate the format of an IPv4 address string.
 *
 * @param ip  The IP address string to validate.
 *
 * @return true if valid IPv4, false otherwise.
 ***************************************************************************/
bool is_valid_ipv4(const std::string& ip) 
{
    struct sockaddr_in sa;
    int result = inet_pton(AF_INET, ip.c_str(), &(sa.sin_addr));
    return result != 0;
}

/****************************************************************************
 * @brief  Check if a string is a valid IPv6 address.
 *
 * Uses inet_pton to validate the format of an IPv6 address string.
 *
 * @param ip  The IP address string to validate.
 *
 * @return true if valid IPv6, false otherwise.
 ***************************************************************************/
bool is_valid_ipv6(const std::string& ip) 
{
    struct sockaddr_in6 sa;
    int result = inet_pton(AF_INET6, ip.c_str(), &(sa.sin6_addr));
    return result != 0;
}


/****************************************************************************
 * @brief  Fetch DNS server IP addresses from /etc/resolv.conf.
 *
 * Reads the first two "nameserver" entries from /etc/resolv.conf and stores
 * them in the provided array.
 *
 * @param dns         2D array to store DNS IP addresses (up to 2).
 * @param dns_count   Pointer to an integer to store the number of DNS servers found.
 *
 * @note The dns array must have space for at least 2 entries of INET_ADDRSTRLEN.
 * @return void
 ***************************************************************************/
void get_dns_servers(char dns[][INET_ADDRSTRLEN], int *dns_count) 
{
    FILE *fp = fopen("/etc/resolv.conf", "r");
    char line[256];
    int count = 0;

    if (!fp) {
        perror("Failed to open /etc/resolv.conf");
        *dns_count = 0;
        return;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "nameserver", 10) == 0) {
            sscanf(line, "nameserver %s", dns[count]);
            count++;
            if (count >= 2)  // Limit to 2 DNS servers for simplicity
                break;
        }
    }

    *dns_count = count;
    fclose(fp);
}

/****************************************************************************
 * @brief  Fetch DHCP result and update the network table in MySQL.
 *
 * Retrieves IP, netmask, default gateway, and DNS servers for a given
 * interface and updates the corresponding fields in the 'network' table.
 *
 * @param interface  The network interface name (e.g., "eth0", "eth1").
 *
 * @pre Cable must be plugged in for the interface to obtain IP.
 * @pre MySQL server must be running and accessible.
 *
 * @return void
 ***************************************************************************/
static void fetch_dhcp_result(const char *interface)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[200]; 
    char ip[INET_ADDRSTRLEN];
    char netmask[INET_ADDRSTRLEN];
    char gateway[INET_ADDRSTRLEN];
    char dns[2][INET_ADDRSTRLEN];  // Store up to 2 DNS servers
    int  dns_count;
    
    int port;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    } 
    
    // Fetch IP and Netmask
    get_ip_and_netmask(interface, ip, netmask);
    
    // Fetch Gateway
    get_default_gateway(gateway);
    
    // Fetch DNS
    get_dns_servers(dns, &dns_count);
    

    if (strcmp(interface,"eth0") == 0) {  
        port = 1;
    }
    else {
        port = 2;    
    }
    
    snprintf(s, sizeof(s), "UPDATE network SET ip='%s' WHERE id=%d", ip, port);
    mysql_query(&mysql, s);
    snprintf(s, sizeof(s), "UPDATE network SET mask='%s' WHERE id=%d;", netmask, port);
    mysql_query(&mysql, s);
    
    snprintf(s, sizeof(s), "UPDATE network SET gateway='%s' WHERE id=%d;", gateway, port);
    mysql_query(&mysql, s);
    
    snprintf(s, sizeof(s), "UPDATE network SET dns='%s' WHERE id=%d;", dns[0],port);
    mysql_query(&mysql, s);
    mysql_close(&mysql);  //close mysql connection 
}

/****************************************************************************
 * @brief  Check if a network cable is plugged in for a given interface.
 *
 * Reads the 'operstate' file under /sys/class/net/<interface> to determine
 * if the interface is up.
 *
 * @param interface  The network interface name (e.g., "eth0").
 *
 * @return true if the interface is "up", false otherwise.
 ***************************************************************************/
bool is_cable_plugged_in(const std::string& interface) 
{
    std::string path = "/sys/class/net/" + interface + "/operstate";
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Failed to open " << path << std::endl;
        return false;
    }

    std::string state;
    std::getline(file, state);
    file.close();

    return state == "up";
}

/**
 * @brief Convert an IPv4 subnet mask string to CIDR prefix length.
 *
 * This function parses an IPv4 subnet mask expressed in dotted-decimal
 * notation (e.g. "255.255.255.0") and calculates the corresponding
 * prefix length by counting the number of set bits across all octets.
 *
 * Each octet is validated to ensure it is within the valid range
 * (0–255). The total number of bits set to '1' is returned as the
 * subnet mask length.
 *
 * @param subnetMaskStr
 *        Null-terminated string containing the subnet mask in
 *        dotted-decimal format (e.g. "255.255.255.0").
 *
 * @return
 *        The CIDR prefix length (e.g. 24 for "255.255.255.0"),
 *        or -1 if the subnet mask contains an invalid octet.
 */
int get_mask_length(const char *subnetMaskStr) {
    int maskLength = 0;
    int octet;
    
    // Split the subnet mask string using '.' as a delimiter
    char *token = strtok((char *)subnetMaskStr, ".");
    while (token != NULL) {
        octet = atoi(token);
        if (octet < 0 || octet > 255) {
            fprintf(stderr, "Invalid octet value: %d\n", octet);
            return -1; // Error handling
        }
        // Count the number of bits in the current octet
        maskLength += __builtin_popcount(octet);
        token = strtok(NULL, ".");
    }

    return maskLength;
}

#if 0
bool isConnectionCompleted() {
    // Execute the `wpa_cli -i eth0 status` command and capture the output
    const std::string command = "wpa_cli -i eth0 status";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        std::cerr << "Failed to run command." << std::endl;
        return false;
    }

    char buffer[128];
    std::string output;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    pclose(pipe);

    // Search for "wpa_state=COMPLETED" in the output
    return output.find("wpa_state=COMPLETED") != std::string::npos;
}

bool waitForConnection() {
    constexpr int retryIntervalMs = 1000; // Retry every 1000 milliseconds
    constexpr int maxRetries = 10;       // Maximum number of retries

    for (int i = 0; i < maxRetries; ++i) {
        if (isConnectionCompleted()) {
            std::cout << "Connection completed!" << std::endl;
            return true;
        }
        std::cout << "Not connected yet. Retrying..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(retryIntervalMs));
    }

    std::cerr << "Failed to establish connection within the retry limit." << std::endl;
    return false;
}
#endif


// Define states
typedef enum {
    STATE_GENERATE_CONFIG_FILE,
    STATE_RESTART_WPA_SUPPLICANT,
    STATE_CHECK_AUTH_STATUS,
    STATE_WPA_AUTH_DONE,
} WPAAuthState;

/**
 * @brief Configure Ethernet interface eth1 based on database settings.
 *
 * This function configures the eth1 network interface using parameters
 * stored in the MySQL database (table: network, id = 1). It supports both
 * standard IPv4 configuration (DHCP or static) and IEEE 802.1X authentication.
 *
 * The function performs the following major tasks:
 *   - Connects to the local MySQL database and retrieves network settings.
 *   - Handles persistent MAC address management via a local file:
 *       - On first run, reads an existing MAC file (if present) and updates
 *         the database.
 *       - On subsequent runs, ensures the MAC file exists and applies the MAC
 *         address to eth1 if required.
 *   - If IEEE 802.1X is enabled:
 *       - Generates a wpa_supplicant configuration file for eth1 based on
 *         EAP settings (TLS, TTLS, PEAP, MD5, LEAP).
 *       - Restarts the wpa_supplicant service and checks authentication status
 *         using a simple state machine.
 *   - Generates a systemd-networkd configuration file for eth1.
 *       - Supports DHCP or static IPv4 configuration.
 *   - Restarts relevant system services to apply network changes.
 *   - Retrieves and stores DHCP results in the database when DHCP is enabled.
 *
 * @param time_run
 *        Indicates whether this is the first execution of the function.
 *        A value of 0 indicates the first run; non-zero values indicate
 *        subsequent runs and trigger different MAC address handling logic.
 *
 * @return
 *        true  if the network configuration process completes successfully.
 *        false if a database error occurs or IEEE 802.1X authentication fails.
 */
bool config_network_eth0(int time_run)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    char       s[200];
    int        config_method = 0;
    int        dhcp;
    char       ip[17];
    char       mask[17];
    char       gw[17];
    char       dns[17];
    
    char      eap[10];
    char      phase_2[10];
    char      identity[50];
    char      anonymous[50];
    char      passphrase[250];
    char      priv_pass[100];
    char      wpa_status[20];
    char       mac[18]; // Added MAC address storage
    
    int       maskLength;
    int       port_speed;
    
    FILE      *fp;
    char      buffer[128];
    char      wpa_result[50] = "DISCONNECTED";
    time_t    checktime;
    
    FILE *file;
    
    static WPAAuthState wpa_currentState = STATE_GENERATE_CONFIG_FILE;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM network WHERE id=1;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query network!\n");
        return false;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    // ---- Parse columns safely ---- //
    config_method = (row[1] ? atoi(row[1]) : 0);
    dhcp          = (row[2] ? atoi(row[2]) : 0);

    strcpy(ip,   row[3] ? row[3] : "192.168.2.202");
    strcpy(mask, row[4] ? row[4] : "255.255.255.0");
    strcpy(gw,   row[5] ? row[5] : "192.168.2.1");
    strcpy(dns,  row[6] ? row[6] : "192.168.2.15");
    
    strcpy(mac, row[7] ? row[7] : "");
    
    port_speed = (row[8] ? atoi(row[8]) : 5);
    
    // If IEEE 802.1X is enabled
    if (config_method == 1)
    {
        strcpy(eap,         row[9]  ? row[9]  : "MD5");
        strcpy(phase_2,     row[10] ? row[10] : "");
        strcpy(identity,    row[11] ? row[11] : "rlh");
        strcpy(passphrase,  row[12] ? row[12] : "123456789");
        strcpy(anonymous,   row[13] ? row[13] : "");
        strcpy(wpa_status,  row[14] ? row[14] : "");
        strcpy(priv_pass,   row[15] ? row[15] : "clientpassword");
    }
    
    mysql_free_result(res);
    
    // ---- MAC address handling ---- //
    const char *mac_file = "/usr/local/machine-mac/eth0";
    const char *mac_dir  = "/usr/local/machine-mac";

    if (time_run == 0)
    {
        // First run: if file exists, load MAC and update DB
        if (access(mac_file, F_OK) == 0)
        {
            char saved_mac[64] = {0};
            file = fopen(mac_file, "r");
    
            if (file && fgets(saved_mac, sizeof(saved_mac), file))
            {
                saved_mac[strcspn(saved_mac, "\n")] = 0; // trim newline
    
                char sql_update[256];
                snprintf(sql_update, sizeof(sql_update),
                         "UPDATE network SET mac='%s' WHERE id=1;", saved_mac);
    
                if (mysql_query(&mysql, sql_update) != 0)
                {
                    fprintf(stderr, "Failed to update MAC in DB: %s\n",
                            mysql_error(&mysql));
                }
            }
    
            if (file) fclose(file);
        }
    }
    else
    {
        // Not first run: ensure MAC file exists or create one
        if (access(mac_file, F_OK) == 0)
        {
            // Read MAC file and update DB
            char saved_mac[64] = {0};
            file = fopen(mac_file, "r");
    
            if (file && fgets(saved_mac, sizeof(saved_mac), file))
            {
                saved_mac[strcspn(saved_mac, "\n")] = 0;
    
                char sql_update[256];
                snprintf(sql_update, sizeof(sql_update),
                         "UPDATE network SET mac='%s' WHERE id=1;", saved_mac);
    
                if (mysql_query(&mysql, sql_update) != 0)
                {
                    fprintf(stderr, "Failed to update MAC in DB: %s\n",
                            mysql_error(&mysql));
                }
            }
    
            if (file) fclose(file);
        }
        else
        {
            // MAC file does NOT exist → create it using DB MAC value
            if (strlen(mac) > 0)
            {
                // Create directory if missing
                if (access(mac_dir, F_OK) != 0)
                {
                    char cmd[128];
                    snprintf(cmd, sizeof(cmd), "mkdir -p %s", mac_dir);
                    exe_shell_cmd(cmd);
                }
    
                // Create file
                file = fopen(mac_file, "w");
                if (file)
                {
                    fprintf(file, "%s\n", mac);
                    // Force sync to storage
                    fflush(file);  // Flush C library buffer
    
                    // Force sync to storage
                    fsync(fileno(file));
                    
                    fclose(file);
                    
                    // Also sync the directory entry
                    int dir_fd = open(mac_dir, O_RDONLY);
                    if (dir_fd >= 0) {
                        fsync(dir_fd);
                        close(dir_fd);
                    }
                    
                    char cmd[128];
                    // chmod 644
                    snprintf(cmd, sizeof(cmd), "chmod 644 %s", mac_file);
                    exe_shell_cmd(cmd);
    
                    // Apply MAC to eth1
                    char apply_cmd[256];
                    snprintf(apply_cmd, sizeof(apply_cmd),
                             "ip link set dev eth0 down && "
                             "ip link set dev eth0 address %s && "
                             "ip link set dev eth0 up", mac);
                    exe_shell_cmd(apply_cmd);
                }
            }
        }
    }
    
    mysql_close(&mysql);  //close mysql connection
    
    if (config_method == 1) {   //802.1x Security Configure Network, let wpa_supplicant get authentication
        switch (wpa_currentState) 
        {
            case STATE_GENERATE_CONFIG_FILE:
            {
                //Make the eth0 unmanaged, and will not impact other port when run "systemctl restart systemd-networkd"
                if (access("/etc/systemd/network/10-eth0.network", F_OK) == 0) { // F_OK checks for existence  ==0 exist
                    exe_shell_cmd("mv /etc/systemd/network/10-eth0.network /etc/systemd/network/10-eth0.network.bak");
                    exe_shell_cmd("systemctl restart systemd-networkd"); 
                }
                
                //Begin
                //Automate to generate /etc/wpa_supplicant/wpa_supplicant-wired.conf
                const char *file_path = "/etc/wpa_supplicant/wpa_supplicant-wired-eth0.conf"; // File path
                if (access("/etc/wpa_supplicant/wpa_supplicant-wired-eth0.conf", F_OK) == 0) {
                    // File exists, remove it                
                    exe_shell_cmd("rm /etc/wpa_supplicant/wpa_supplicant-wired-eth0.conf"); 
                }
                
                file = fopen(file_path, "w"); // Open file in write mode
                
                if (file == NULL) {
                    return false;
                }
                
                // Write content to the file
                fprintf(file, "ctrl_interface=/var/run/wpa_supplicant\n");
                fprintf(file, "ctrl_interface_group=0\n");
                fprintf(file, "eapol_version=2\n");
                fprintf(file, "ap_scan=0\n\n");
                fprintf(file, "network={\n");
                fprintf(file, "\tkey_mgmt=IEEE8021X\n");
                
                if (strcmp(eap, "TLS") == 0) 
                {
                    fprintf(file, "\teap=TLS\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tphase1=\"\"\n"); 
                    fprintf(file, "\tca_cert=\"/etc/ssl/supplicant/certs/ca.crt\"\n"); 
                    fprintf(file, "\tclient_cert=\"/etc/ssl/supplicant/certs/client.crt\"\n"); 
                    fprintf(file, "\tprivate_key=\"/etc/ssl/supplicant/certs/client.key\"\n");
                    fprintf(file, "\tprivate_key_passwd=\"%s\"\n", priv_pass); 
                    fprintf(file, "\teapol_flags=0\n"); 
                }
                else if (strcmp(eap, "TTLS") == 0) 
                {
                    fprintf(file, "\teap=TTLS\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tanonymous_identity=\"%s\"\n", anonymous); 
                    fprintf(file, "\tca_cert=\"/etc/ssl/supplicant/certs/ca.crt\"\n");
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\tphase2=\"auth=%s\"\n", phase_2);
                    fprintf(file, "\teapol_flags=0\n");      
                }
                else if (strcmp(eap, "PEAP") == 0) 
                {
                    fprintf(file, "\teap=PEAP\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\anonymous_identity=\"%s\"\n", anonymous); 
                    fprintf(file, "\tca_cert=\"/etc/ssl/supplicant/certs/ca.crt\"\n");
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\tphase2=\"auth=%s\"\n", phase_2);
                    fprintf(file, "\teapol_flags=0\n");       
                }
                else if (strcmp(eap, "MD5") == 0)
                {
                    fprintf(file, "\teap=MD5\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\teapol_flags=0\n");     
                }
                else if (strcmp(eap, "LEAP") == 0)
                {
                    fprintf(file, "\teap=LEAP\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\teapol_flags=0\n");      
                }
                fprintf(file, "}\n");
                // Close the file
                fclose(file);
                //End Automate to generate conf file
                
                wpa_currentState = STATE_RESTART_WPA_SUPPLICANT;
                //no break;
                // Fall through
            }
            case STATE_RESTART_WPA_SUPPLICANT:
            {            
                //Start wpa_supplicant to get authentication
                exe_shell_cmd("systemctl restart wpa_supplicant-eth0.service");
                
                // If authentication is successful, execute the following code to configure the eth0 network.
                // This includes IPv4 configuration after wpa_supplicant has successfully authenticated with the server.
                if (access("/etc/systemd/network/10-eth0.network.bak", F_OK) == 0) 
                { // F_OK checks for existence  ==0 exist
                    exe_shell_cmd("mv /etc/systemd/network/10-eth0.network.bak /etc/systemd/network/10-eth0.network");    
                }
                wpa_currentState = STATE_CHECK_AUTH_STATUS;
                //no break;
                // Fall through
            }
            case STATE_CHECK_AUTH_STATUS:
            {
                if (strcmp(wpa_status, "COMPLETED") == 0 )
                {
                    wpa_currentState = STATE_GENERATE_CONFIG_FILE;
                    break;
                }
                else 
                {
                    return false;
                }
            }
            case  STATE_WPA_AUTH_DONE:
                wpa_currentState = STATE_GENERATE_CONFIG_FILE;
                break;
            default:
                wpa_currentState = STATE_GENERATE_CONFIG_FILE;
                break;
        }
    }  
    else {
        exe_shell_cmd("systemctl stop wpa_supplicant-eth0.service");
    }        
    //IPv4 Configuration or after wpa_supplicant got authentication from server successfully
    //Make the eth0 unmanaged, and will not impact other port when run "systemctl restart systemd-networkd"
    
    //Begin
    //Automate to generate /etc/systemd/network/10-eth0.network
    
    const char *network_file = "/etc/systemd/network/10-eth0.network"; // File path
    if (access(network_file, F_OK) == 0) {
        // File exists, remove it                
        exe_shell_cmd("rm /etc/systemd/network/10-eth0.network"); 
    }
    file = fopen(network_file, "w"); // Open file in write mode
    
    // Write content to the file
    fprintf(file, "[Match]\n");
    fprintf(file, "Name=eth0\n\n");
    fprintf(file, "[Network]\n");
    
    if (dhcp == 1)
    {
        fprintf(file, "DHCP=ipv4\n");
    }
    else if (dhcp == 0)
    {
        const char *subnetMaskStr = mask; 
        maskLength = get_mask_length(subnetMaskStr);
        fprintf(file, "Address=%s/%d\n", ip, maskLength);
        fprintf(file, "Gateway=%s\n", gw);
        fprintf(file, "DNS=%s\n", dns);
        fprintf(file, "DHCP=no\n");
    }
    fclose(file);
    //End Automate to generate conf file
    
    exe_shell_cmd("systemctl restart systemd-networkd"); 
    exe_shell_cmd("systemctl restart systemd-resolved.service");  
    if (dhcp == 1) {
        sleep(3);
        fetch_dhcp_result("eth0"); //get ip address and save it to database
    }
    return true;
}

/**
 * @brief Configure Ethernet interface eth1 based on database settings.
 *
 * This function configures the eth1 network interface using parameters
 * stored in the MySQL database (table: network, id = 1). It supports both
 * standard IPv4 configuration (DHCP or static) and IEEE 802.1X authentication.
 *
 * The function performs the following major tasks:
 *   - Connects to the local MySQL database and retrieves network settings.
 *   - Handles persistent MAC address management via a local file:
 *       - On first run, reads an existing MAC file (if present) and updates
 *         the database.
 *       - On subsequent runs, ensures the MAC file exists and applies the MAC
 *         address to eth1 if required.
 *   - If IEEE 802.1X is enabled:
 *       - Generates a wpa_supplicant configuration file for eth1 based on
 *         EAP settings (TLS, TTLS, PEAP, MD5, LEAP).
 *       - Restarts the wpa_supplicant service and checks authentication status
 *         using a simple state machine.
 *   - Generates a systemd-networkd configuration file for eth1.
 *       - Supports DHCP or static IPv4 configuration.
 *   - Restarts relevant system services to apply network changes.
 *   - Retrieves and stores DHCP results in the database when DHCP is enabled.
 *
 * @param time_run
 *        Indicates whether this is the first execution of the function.
 *        A value of 0 indicates the first run; non-zero values indicate
 *        subsequent runs and trigger different MAC address handling logic.
 *
 * @return
 *        true  if the network configuration process completes successfully.
 *        false if a database error occurs or IEEE 802.1X authentication fails.
 */

bool config_network_eth1(int time_run)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    char       s[200];
    int        config_method = 0;
    int        dhcp;
    char       ip[17];
    char       mask[17];
    char       gw[17];
    char       dns[17];
    
    char      eap[10];
    char      phase_2[10];
    char      identity[50];
    char      anonymous[50];
    char      passphrase[250];
    char      priv_pass[100];
    char      wpa_status[20];
    char       mac[18]; // Added MAC address storage
    
    int       maskLength;
    int       port_speed;
    
    FILE      *file;
    char      buffer[128];
    char      wpa_result[50] = "DISCONNECTED";
    time_t    checktime;
    
    static WPAAuthState wpa_currentState = STATE_GENERATE_CONFIG_FILE;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM network WHERE id=2;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query network!\n");
        return false;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    // ---- Parse columns safely ---- //
    config_method = (row[1] ? atoi(row[1]) : 0);
    dhcp          = (row[2] ? atoi(row[2]) : 0);

    strcpy(ip,   row[3] ? row[3] : "192.168.1.203");
    strcpy(mask, row[4] ? row[4] : "255.255.255.0");
    strcpy(gw,   row[5] ? row[5] : "192.168.1.1");
    strcpy(dns,  row[6] ? row[6] : "192.168.1.15");
    
    strcpy(mac, row[7] ? row[7] : "");
    
    port_speed = (row[8] ? atoi(row[8]) : 5);
    
    // If IEEE 802.1X is enabled
    if (config_method == 1)
    {
        strcpy(eap,         row[9]  ? row[9]  : "MD5");
        strcpy(phase_2,     row[10] ? row[10] : "");
        strcpy(identity,    row[11] ? row[11] : "rlh");
        strcpy(passphrase,  row[12] ? row[12] : "123456789");
        strcpy(anonymous,   row[13] ? row[13] : "");
        strcpy(wpa_status,  row[14] ? row[14] : "");
        strcpy(priv_pass,   row[15] ? row[15] : "clientpassword");
    }
    
    mysql_free_result(res);
    
    // ---- MAC address handling ---- //
    const char *mac_file = "/usr/local/machine-mac/eth1";
    const char *mac_dir  = "/usr/local/machine-mac";

    if (time_run == 0)
    {
        // First run: if file exists, load MAC and update DB
        if (access(mac_file, F_OK) == 0)
        {
            char saved_mac[64] = {0};
            file = fopen(mac_file, "r");
    
            if (file && fgets(saved_mac, sizeof(saved_mac), file))
            {
                saved_mac[strcspn(saved_mac, "\n")] = 0; // trim newline
    
                char sql_update[256];
                snprintf(sql_update, sizeof(sql_update),
                         "UPDATE network SET mac='%s' WHERE id=2;", saved_mac);
    
                if (mysql_query(&mysql, sql_update) != 0)
                {
                    fprintf(stderr, "Failed to update MAC in DB: %s\n",
                            mysql_error(&mysql));
                }
            }
    
            if (file) fclose(file);
        }
    }
    else
    {
        // Not first run: ensure MAC file exists or create one
        if (access(mac_file, F_OK) == 0)
        {
            // Read MAC file and update DB
            char saved_mac[64] = {0};
            file = fopen(mac_file, "r");
    
            if (file && fgets(saved_mac, sizeof(saved_mac), file))
            {
                saved_mac[strcspn(saved_mac, "\n")] = 0;
    
                char sql_update[256];
                snprintf(sql_update, sizeof(sql_update),
                         "UPDATE network SET mac='%s' WHERE id=2;", saved_mac);
    
                if (mysql_query(&mysql, sql_update) != 0)
                {
                    fprintf(stderr, "Failed to update MAC in DB: %s\n",
                            mysql_error(&mysql));
                }
            }
    
            if (file) fclose(file);
        }
        else
        {
            // MAC file does NOT exist → create it using DB MAC value
            if (strlen(mac) > 0)
            {
                // Create directory if missing
                if (access(mac_dir, F_OK) != 0)
                {
                    char cmd[128];
                    snprintf(cmd, sizeof(cmd), "mkdir -p %s", mac_dir);
                    exe_shell_cmd(cmd);
                }
    
                // Create file
                file = fopen(mac_file, "w");
                if (file)
                {
                    fprintf(file, "%s\n", mac);
                    fflush(file);  // Flush C library buffer
    
                    // Force sync to storage
                    fsync(fileno(file));
                    
                    fclose(file);
                    
                    // Also sync the directory entry
                    int dir_fd = open(mac_dir, O_RDONLY);
                    if (dir_fd >= 0) {
                        fsync(dir_fd);
                        close(dir_fd);
                    }
    
                    char cmd[128];
    
                    // chmod 644
                    snprintf(cmd, sizeof(cmd), "chmod 644 %s", mac_file);
                    exe_shell_cmd(cmd);
    
                    // Apply MAC to eth1
                    char apply_cmd[256];
                    snprintf(apply_cmd, sizeof(apply_cmd),
                             "ip link set dev eth1 down && "
                             "ip link set dev eth1 address %s && "
                             "ip link set dev eth1 up", mac);
                    exe_shell_cmd(apply_cmd);
                }
            }
        }
    }
    
    mysql_close(&mysql);  //close mysql connection
    
    if (config_method == 1) {   //802.1x Security Configure Network, let wpa_supplicant get authentication
        switch (wpa_currentState) 
        {
            case STATE_GENERATE_CONFIG_FILE:
            {
                // Configure eth0 as unmanaged to prevent it from being affected when running "systemctl restart systemd-networkd" on other ports.
                if (access("/etc/systemd/network/10-eth1.network", F_OK) == 0) { // F_OK checks for existence  ==0 exist
                    exe_shell_cmd("mv /etc/systemd/network/10-eth1.network /etc/systemd/network/10-eth1.network.bak");
                    exe_shell_cmd("systemctl restart systemd-networkd"); 
                }
                
                //Begin
                // Automate the generation of /etc/wpa_supplicant/wpa_supplicant-wired.conf
                const char *file_path = "/etc/wpa_supplicant/wpa_supplicant-wired-eth1.conf"; // File path
                if (access("/etc/wpa_supplicant/wpa_supplicant-wired-eth1.conf", F_OK) == 0) {
                    // File exists, remove it                
                    exe_shell_cmd("rm /etc/wpa_supplicant/wpa_supplicant-wired-eth1.conf"); 
                }
               file = fopen(file_path, "w"); // Open file in write mode
                
                // Write content to the file
                fprintf(file, "ctrl_interface=/var/run/wpa_supplicant\n");
                fprintf(file, "ctrl_interface_group=0\n");
                fprintf(file, "eapol_version=2\n");
                fprintf(file, "ap_scan=0\n\n");
                fprintf(file, "network={\n");
                fprintf(file, "\tkey_mgmt=IEEE8021X\n");
                
                if (strcmp(eap, "TLS") == 0) 
                {
                    fprintf(file, "\teap=TLS\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tphase1=\"\"\n"); 
                    fprintf(file, "\tca_cert=\"/etc/ssl/supplicant/certs/ca.crt\"\n"); 
                    fprintf(file, "\tclient_cert=\"/etc/ssl/supplicant/certs/client.crt\"\n"); 
                    fprintf(file, "\tprivate_key=\"/etc/ssl/supplicant/certs/client.key\"\n");
                    fprintf(file, "\tprivate_key_passwd=\"%s\"\n", priv_pass); 
                    fprintf(file, "\teapol_flags=0\n"); 
                }
                else if (strcmp(eap, "TTLS") == 0) 
                {
                    fprintf(file, "\teap=TTLS\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tanonymous_identity=\"%s\"\n", anonymous); 
                    fprintf(file, "\tca_cert=\"/etc/ssl/supplicant/certs/ca.crt\"\n");
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\tphase2=\"auth=%s\"\n", phase_2);
                    fprintf(file, "\teapol_flags=0\n");      
                }
                else if (strcmp(eap, "PEAP") == 0) 
                {
                    fprintf(file, "\teap=PEAP\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\anonymous_identity=\"%s\"\n", anonymous); 
                    fprintf(file, "\tca_cert=\"/etc/ssl/supplicant/certs/ca.crt\"\n");
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\tphase2=\"auth=%s\"\n", phase_2);
                    fprintf(file, "\teapol_flags=0\n");       
                }
                else if (strcmp(eap, "MD5") == 0)
                {
                    fprintf(file, "\teap=MD5\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\teapol_flags=0\n");     
                }
                else if (strcmp(eap, "LEAP") == 0)
                {
                    fprintf(file, "\teap=LEAP\n"); 
                    fprintf(file, "\tidentity=\"%s\"\n", identity); 
                    fprintf(file, "\tpassword=\"%s\"\n", passphrase);
                    fprintf(file, "\teapol_flags=0\n");      
                }
                fprintf(file, "}\n");
                // Close the file
                fclose(file);
                //End Automate to generate conf file
                wpa_currentState = STATE_RESTART_WPA_SUPPLICANT;
                //no break;
            }
            case STATE_RESTART_WPA_SUPPLICANT: 
            {            
                //Start wpa_supplicant to get authentication
                exe_shell_cmd("systemctl restart wpa_supplicant-eth1.service");
                
                // If authentication is successful, execute the following code to configure the eth0 network.
                // This includes IPv4 configuration after wpa_supplicant has successfully authenticated with the server.
                if (access("/etc/systemd/network/10-eth1.network.bak", F_OK) == 0) 
                { // F_OK checks for existence  ==0 exist
                    exe_shell_cmd("mv /etc/systemd/network/10-eth1.network.bak /etc/systemd/network/10-eth1.network");    
                }
                wpa_currentState = STATE_CHECK_AUTH_STATUS;
                //no break;
            }
            case STATE_CHECK_AUTH_STATUS:
            {
                if (strcmp(wpa_status, "COMPLETED") == 0 )
                {
                    wpa_currentState = STATE_GENERATE_CONFIG_FILE;
                    break;
                }
                else 
                {
                    return false;
                }
                //no break;
            }
            case  STATE_WPA_AUTH_DONE:
                wpa_currentState = STATE_GENERATE_CONFIG_FILE;
                break;
            default:
                wpa_currentState = STATE_GENERATE_CONFIG_FILE;
                break;
        }
    }  
    else {
        exe_shell_cmd("systemctl stop wpa_supplicant-eth1.service");
    }        
    //IPv4 Configuration or after wpa_supplicant got authentication from server successfully
    //Make the eth0 unmanaged, and will not impact other port when run "systemctl restart systemd-networkd"
    
    //Begin
    //Automate to generate /etc/systemd/network/10-eth0.network
    
    const char *network_file = "/etc/systemd/network/10-eth1.network"; // File path
    if (access(network_file, F_OK) == 0) {
        // File exists, remove it                
        exe_shell_cmd("rm /etc/systemd/network/10-eth1.network"); 
    }
    file = fopen(network_file, "w"); // Open file in write mode
    
    // Write content to the file
    fprintf(file, "[Match]\n");
    fprintf(file, "Name=eth1\n\n");
    fprintf(file, "[Network]\n");
    
    if (dhcp == 1)
    {
        fprintf(file, "DHCP=ipv4\n");
    }
    else if (dhcp == 0)
    {
        const char *subnetMaskStr = mask; 
        maskLength = get_mask_length(subnetMaskStr);
        fprintf(file, "Address=%s/%d\n", ip, maskLength);
        fprintf(file, "Gateway=%s\n", gw);
        fprintf(file, "DNS=%s\n", dns);
        fprintf(file, "DHCP=no\n");
    }
    fclose(file);
    //End Automate to generate conf file
    
    exe_shell_cmd("systemctl restart systemd-networkd"); //only impact the eth0 port
    exe_shell_cmd("systemctl restart systemd-resolved.service");  
    if (dhcp == 1) {
        sleep(3);
        fetch_dhcp_result("eth1"); //get ip address and save it to database
    }
    return true;
}

/**
 * @brief Configure Ethernet interface eth1 based on database settings.
 *
 * This function configures the eth1 network interface using parameters
 * stored in the MySQL database (table: network, id = 2). It supports both
 * standard IPv4 configuration (DHCP or static) and IEEE 802.1X authentication.
 *
 * The function performs the following major tasks:
 *   - Connects to the local MySQL database and retrieves network settings.
 *   - Handles persistent MAC address management via a local file:
 *       - On first run, reads an existing MAC file (if present) and updates
 *         the database.
 *       - On subsequent runs, ensures the MAC file exists and applies the MAC
 *         address to eth1 if required.
 *   - If IEEE 802.1X is enabled:
 *       - Generates a wpa_supplicant configuration file for eth1 based on
 *         EAP settings (TLS, TTLS, PEAP, MD5, LEAP).
 *       - Restarts the wpa_supplicant service and checks authentication status
 *         using a simple state machine.
 *   - Generates a systemd-networkd configuration file for eth1.
 *       - Supports DHCP or static IPv4 configuration.
 *   - Restarts relevant system services to apply network changes.
 *   - Retrieves and stores DHCP results in the database when DHCP is enabled.
 *
 * @param time_run
 *        Indicates whether this is the first execution of the function.
 *        A value of 0 indicates the first run; non-zero values indicate
 *        subsequent runs and trigger different MAC address handling logic.
 *
 * @return
 *        true  if the network configuration process completes successfully.
 *        false if a database error occurs or IEEE 802.1X authentication fails.
 */
void config_hostname(void)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    char       s[200];
    char       hostname[100];
    char       ip_eth0[20];
    char       ip_eth1[20];
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }
    
    if (mysql_query(&mysql, "SELECT ip FROM network;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query device_hosts!\n");
        return;
    }
    res = mysql_store_result(&mysql);
    // Fetch the first row (first IP)
    row = mysql_fetch_row(res);
    if (row[0] != NULL) {
        strcpy(ip_eth0, row[0]);
    }
    else {
        strcpy(ip_eth0, "127.0.0.1");
    }
    
    // Fetch the second row (second IP)
    row = mysql_fetch_row(res);
    if (row[0] != NULL) {
        strcpy(ip_eth1, row[0]);
    }
    else {
        strcpy(ip_eth1, "127.0.0.1");
    }
    mysql_free_result(res);
    
    if (mysql_query(&mysql, "SELECT name FROM device_hosts;") != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to query device_hosts!\n");
        return;
    }
    res = mysql_store_result(&mysql);
    // Fetch the first row (first IP)
    row = mysql_fetch_row(res);
    if (row[0] != NULL) {
        strcpy(hostname, row[0]);
    }
    else {
        strcpy(hostname, "rlh");
    }
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
  
    snprintf(s, sizeof(s), "%s     %s",  ip_eth0, hostname); //format: ip1  servername
    modify_line_in_file("/etc/hosts", 2, s);
    snprintf(s, sizeof(s), "%s     %s",  ip_eth1, hostname); //format: ip2  servername
    modify_line_in_file("/etc/hosts", 3, s);
    snprintf(s, sizeof(s), "%s",  hostname);
    modify_line_in_file("/etc/hostname", 1, s);    
    exe_shell_cmd("systemctl restart systemd-resolved");
    //Set hostname
    snprintf(s, sizeof(s), "hostname %s",  hostname);
    exe_shell_cmd(s);
    exe_shell_cmd("systemctl restart avahi-daemon");
}

/****************************************************************************
 * @brief  Get the MAC (hardware) address of a network interface.
 *
 * This function opens a socket and queries the hardware (MAC) address
 * of the specified network interface using ioctl.
 *
 * @param mac        Pointer to a buffer to store the MAC address string
 * @param len_limit  Maximum length of the buffer (should be >=18)
 * @param inf        Name of the network interface (e.g., "eth0")
 *
 * @return Number of characters written to mac on success, -1 on error
 *
 * @remark The MAC address will be formatted as "XX:XX:XX:XX:XX:XX".
 ***************************************************************************/
int get_mac(char *mac, int len_limit, char* inf)
{
    struct ifreq ifreq;
    int sock;

    if ((sock = socket (AF_INET, SOCK_STREAM, 0)) < 0)
    {
      perror ("socket");
      return -1;
    }
  
    strcpy (ifreq.ifr_name, inf);    //Currently, only get eth0

    if (ioctl (sock, SIOCGIFHWADDR, &ifreq) < 0)
    {
        perror ("ioctl");
        return -1;
    }
    
    return snprintf (mac, len_limit, "%02X:%02X:%02X:%02X:%02X:%02X", (unsigned char) ifreq.ifr_hwaddr.sa_data[0], (unsigned char) ifreq.ifr_hwaddr.sa_data[1], (unsigned char) ifreq.ifr_hwaddr.sa_data[2], (unsigned char) ifreq.ifr_hwaddr.sa_data[3], (unsigned char) ifreq.ifr_hwaddr.sa_data[4], (unsigned char) ifreq.ifr_hwaddr.sa_data[5]);
}

/**
 * @brief Reads the MAC addresses of network interfaces eth0 and eth1,
 *        and updates them into the 'network' table in the MySQL database.
 *
 * This function connects to the local MySQL database 'smart_db' using
 * the 'root' user and password 'rlh@admin'. It retrieves the MAC
 * addresses of eth0 and eth1 and updates the 'mac' field for
 * records with id=1 and id=2, respectively.
 *
 * Any errors during database connection, MAC retrieval, or update
 * operations are printed to stderr.
 */
void config_mac_address(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;

    char s[250];
    char szMac[18];
    char s_port[10] = "eth0";
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }
    
    get_mac(szMac, sizeof(szMac), s_port);
    snprintf(s, sizeof(s), "UPDATE network SET mac='%s' WHERE id=1;", szMac);
    if (mysql_query(&mysql, s) != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to update mac1 to network!\n");
    }
    strcpy(s_port, "eth1");
    get_mac(szMac, sizeof(szMac), s_port); 
    snprintf(s, sizeof(s), "UPDATE network SET mac='%s' WHERE id=2;", szMac);
    if (mysql_query(&mysql, s) != 0)  //sucess return 0
    {
        fprintf(stderr, "fail to update mac2 to network!\n");
    }
    
    mysql_close(&mysql);  //close mysql connection
}

// Function to get IPv4 addresses from eth0 and eth1 only
void get_eth_ips(char ips[][20], int *count) {
    struct ifaddrs *ifaddr, *ifa;
    int n = 0;
    
    *count = 0;
    
    // Always include localhost
    strcpy(ips[0], "127.0.0.1");
    (*count)++;
    
    if (getifaddrs(&ifaddr) == -1) {
        return;
    }
    
    for (ifa = ifaddr; ifa != NULL && n < 10; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;
        
        // Only process eth0 and eth1 interfaces
        if (strcmp(ifa->ifa_name, "eth0") != 0 && 
            strcmp(ifa->ifa_name, "eth1") != 0) {
            continue;
        }
        
        // Skip loopback interface
        if (strcmp(ifa->ifa_name, "lo") == 0) continue;
        
        // Only IPv4 addresses
        if (ifa->ifa_addr->sa_family == AF_INET) {
            struct sockaddr_in *addr = (struct sockaddr_in *)ifa->ifa_addr;
            inet_ntop(AF_INET, &addr->sin_addr, ips[n], INET_ADDRSTRLEN);
            n++;
            (*count)++;
        }
    }
    
    freeifaddrs(ifaddr);
}

// Function to get hostname from database
void get_hostname_from_db(MYSQL *mysql, char *hostname, size_t size) {
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    // Initialize with default
    strncpy(hostname, "CLIENT", size - 1);
    hostname[size - 1] = '\0';
    
    if (mysql_query(mysql, "SELECT name FROM device_hosts;") != 0) {
        fprintf(stderr, "fail to query device_hosts!\n");
        return;
    }
    
    res = mysql_store_result(mysql);
    if (res == NULL) {
        return;
    }
    
    row = mysql_fetch_row(res);
    if (row != NULL && row[0] != NULL) {
        strncpy(hostname, row[0], size - 1);
        hostname[size - 1] = '\0';
    }
    
    mysql_free_result(res);
}


// Helper to get the Application URI from opcua_client_config
void get_opcua_client_application_uri(MYSQL *mysql, char *uri, size_t uri_size) {
    const char *default_uri = "urn:opcua:server";
    char query[256];
    snprintf(query, sizeof(query), "SELECT client_url FROM opcua_client_config WHERE id = 1");
    
    if (mysql_query(mysql, query) != 0) {
        dbg_printf("Failed to query server_url: %s\n", mysql_error(mysql));
        strncpy(uri, default_uri, uri_size - 1);
        uri[uri_size - 1] = '\0';
        return;
    }
    
    MYSQL_RES *res = mysql_store_result(mysql);
    if (res == NULL) {
        dbg_printf("No result for server_url\n");
        strncpy(uri, default_uri, uri_size - 1);
        uri[uri_size - 1] = '\0';
        return;
    }
    
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row && row[0] != NULL && strlen(row[0]) > 0) {
        strncpy(uri, row[0], uri_size - 1);
        uri[uri_size - 1] = '\0';
        dbg_printf("Application URI from database: %s\n", uri);
    } else {
        strncpy(uri, default_uri, uri_size - 1);
        uri[uri_size - 1] = '\0';
        dbg_printf("Using default Application URI: %s\n", uri);
    }
    mysql_free_result(res);
}

// Helper to get the Application URI from opcua_server_config
void get_opcua_server_application_uri(MYSQL *mysql, char *uri, size_t uri_size) {
    const char *default_uri = "urn:opcua:server";
    char query[256];
    snprintf(query, sizeof(query), "SELECT server_url FROM opcua_server_config WHERE id = 1");
    
    if (mysql_query(mysql, query) != 0) {
        dbg_printf("Failed to query server_url: %s\n", mysql_error(mysql));
        strncpy(uri, default_uri, uri_size - 1);
        uri[uri_size - 1] = '\0';
        return;
    }
    
    MYSQL_RES *res = mysql_store_result(mysql);
    if (res == NULL) {
        dbg_printf("No result for server_url\n");
        strncpy(uri, default_uri, uri_size - 1);
        uri[uri_size - 1] = '\0';
        return;
    }
    
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row && row[0] != NULL && strlen(row[0]) > 0) {
        strncpy(uri, row[0], uri_size - 1);
        uri[uri_size - 1] = '\0';
        dbg_printf("Application URI from database: %s\n", uri);
    } else {
        strncpy(uri, default_uri, uri_size - 1);
        uri[uri_size - 1] = '\0';
        dbg_printf("Using default Application URI: %s\n", uri);
    }
    mysql_free_result(res);
}

/**
 * Generate OPC UA client certificates.
 *
 * This function copies the existing client certificate and private key from
 * /etc/ssl/certs/ (client.crt and client.key) to the OPC UA directory, then:
 *   - Creates a new CSR using the client key.
 *   - Signs the CSR with the CA (ca.crt / ca.key) to produce a signed client certificate.
 *   - Converts both the certificate and key to DER format.
 *   - Also converts the CA certificate to DER (ca_cert.der) for the client trust store.
 *
 * The resulting DER files (client_cert.der, client_key.der, ca_cert.der) are placed
 * in /etc/ssl/opcua/certs/ and are ready for use by the OPC UA client.
 *
 * The Subject Alternative Name (SAN) is populated with:
 *   - DNS: localhost, GatewayClient, and the hostname from device_hosts.
 *   - URI: the client application URI (client_url from opcua_config).
 *   - IP: 127.0.0.1 (as a fallback).
 *
 * This ensures the certificate matches the client's identity and can be used
 * with security policies (Sign, SignAndEncrypt).
 */

// Function to generate OPCUA server certificates (EXACTLY like the Python script)
void generate_opcua_client_certificates(MYSQL *mysql) {
    char hostname[256] = {0};
    char app_uri[512] = {0};
    char cmd[4096] = {0};
    char ipaddress1[20] = "127.0.0.1";
    char ipaddress2[20] = "127.0.0.1";
    
    dbg_printf("=== Starting OPCUA Certificate Generation ===\n");
    
    // Get hostname from database
    dbg_printf("Getting hostname from database...\n");
    get_hostname_from_db(mysql, hostname, sizeof(hostname));
    dbg_printf("Got hostname: '%s'\n", hostname);
    
    // Get the Application URI from the database (or use default)
    get_opcua_client_application_uri(mysql, app_uri, sizeof(app_uri));
    
    // Get IPv4 addresses from eth0 and eth1
    char ips[20][20];
    int ip_count = 0;
    char sanitized_ips[20][20] = {0};
    int valid_ip_count = 0;
    
    dbg_printf("Getting IP addresses from eth0/eth1...\n");
    get_eth_ips(ips, &ip_count);
    dbg_printf("Got %d IP addresses\n", ip_count);
    
    // Sanitize IP addresses - filter out invalid ones
    for (int i = 0; i < ip_count; i++) {
        dbg_printf("  Raw IP[%d]: '%s'\n", i, ips[i]);
        
        // Check if IP is valid
        bool is_valid = true;
        int len = strlen(ips[i]);
        if (len < 7 || len > 15) {
            is_valid = false;
        } else {
            for (int j = 0; j < len; j++) {
                if (!isdigit(ips[i][j]) && ips[i][j] != '.') {
                    is_valid = false;
                    break;
                }
            }
        }
        
        if (is_valid) {
            strncpy(sanitized_ips[valid_ip_count], ips[i], sizeof(sanitized_ips[valid_ip_count]) - 1);
            sanitized_ips[valid_ip_count][sizeof(sanitized_ips[valid_ip_count]) - 1] = '\0';
            dbg_printf("  ✓ Valid IP[%d]: %s\n", valid_ip_count, sanitized_ips[valid_ip_count]);
            valid_ip_count++;
        } else {
            dbg_printf("  ✗ Invalid IP[%d]: '%s' - skipping\n", i, ips[i]);
        }
    }
    
    dbg_printf("Found %d valid IP addresses\n", valid_ip_count);
    
    // Set IP addresses matching Python script logic
    if (valid_ip_count > 0) {
        strncpy(ipaddress1, sanitized_ips[0], sizeof(ipaddress1) - 1);
        ipaddress1[sizeof(ipaddress1) - 1] = '\0';
    }
    
    if (valid_ip_count > 1) {
        strncpy(ipaddress2, sanitized_ips[1], sizeof(ipaddress2) - 1);
        ipaddress2[sizeof(ipaddress2) - 1] = '\0';
    }
    
    dbg_printf("IPADDRESS1 = %s, IPADDRESS2 = %s\n", ipaddress1, ipaddress2);
    
    // Create OPCUA certificate directory
    dbg_printf("Creating OPCUA certificate directory: /etc/ssl/opcua/\n");
    exe_shell_cmd("sudo -n mkdir -p /etc/ssl/opcua/");
    
    // Create the OpenSSL config file EXACTLY like localhost.cnf
    dbg_printf("Creating OpenSSL config file: /etc/ssl/opcua/localhost.cnf\n");
    std::ofstream config_file;
    config_file.open("/etc/ssl/opcua/localhost.cnf");
    if (config_file.is_open()) {
        dbg_printf("  Config file opened successfully\n");
        
        // EXACT COPY of localhost.cnf from the Python script
        config_file << "#\n";
        config_file << "# OpenSSL example configuration file.\n";
        config_file << "# This is mostly being used for generation of certificate requests.\n";
        config_file << "#\n\n";
        
        config_file << "# This definition stops the following lines choking if HOME isn't\n";
        config_file << "# defined.\n";
        config_file << "HOME\t\t\t= .\n";
        config_file << "#RANDFILE\t\t= $ENV::HOME/.rnd\n\n";
        
        config_file << "# Extra OBJECT IDENTIFIER info:\n";
        config_file << "#oid_file\t\t= $ENV::HOME/.oid\n";
        config_file << "oid_section\t\t= new_oids\n\n";
        
        config_file << "hostname = " << hostname << "\n";
        config_file << "ipaddress1 = " << ipaddress1 << "\n";
        config_file << "ipaddress2 = " << ipaddress2 << "\n";
        config_file << "uri1 = " << app_uri << "\n\n";
        
        config_file << "# To use this configuration file with the \"-extfile\" option of the\n";
        config_file << "# \"openssl x509\" utility, name here the section containing the\n";
        config_file << "# X.509v3 extensions to use:\n";
        config_file << "# extensions\t\t= \n";
        config_file << "# (Alternatively, use a configuration file that has only\n";
        config_file << "# X.509v3 extensions in its main [= default] section.)\n\n";
        
        config_file << "[ new_oids ]\n\n";
        config_file << "# We can add new OIDs in here for use by 'ca', 'req' and 'ts'.\n";
        config_file << "# Add a simple OID like this:\n";
        config_file << "# testoid1=1.2.3.4\n";
        config_file << "# Or use config file substitution like this:\n";
        config_file << "# testoid2=${testoid1}.5.6\n\n";
        
        config_file << "# Policies used by the TSA examples.\n";
        config_file << "tsa_policy1 = 1.2.3.4.1\n";
        config_file << "tsa_policy2 = 1.2.3.4.5.6\n";
        config_file << "tsa_policy3 = 1.2.3.4.5.7\n\n";
        
        config_file << "####################################################################\n";
        config_file << "[ ca ]\n";
        config_file << "default_ca\t= CA_default\t\t# The default ca section\n\n";
        config_file << "####################################################################\n";
        config_file << "[ CA_default ]\n\n";
        config_file << "dir\t\t= ./ca/\t\t\t# Where everything is kept\n";
        config_file << "certs\t\t= $dir/certs\t\t# Where the issued certs are kept\n";
        config_file << "crl_dir\t\t= $dir/crl\t\t# Where the issued crl are kept\n";
        config_file << "database\t= $dir/database.txt\t# database index file.\n";
        config_file << "#unique_subject\t= no\t\t\t# Set to 'no' to allow creation of\n";
        config_file << "\t\t\t\t\t# several ctificates with same subject.\n";
        config_file << "new_certs_dir\t= $dir/newcerts\t\t# default place for new certs.\n\n";
        config_file << "certificate\t= $dir/ca.crt \t\t# The CA certificate\n";
        config_file << "serial\t\t= $dir/serial \t\t# The current serial number\n";
        config_file << "crlnumber\t= $dir/crlnumber\t# the current crl number\n";
        config_file << "\t\t\t\t\t# must be commented out to leave a V1 CRL\n";
        config_file << "crl\t\t= $dir/crl.pem \t\t# The current CRL\n";
        config_file << "private_key\t= $dir/ca.key \t\t# The private key\n";
        config_file << "#RANDFILE\t= $dir/.rand\t\t# private random number file\n\n";
        config_file << "x509_extensions\t= usr_cert\t\t# The extensions to add to the cert\n\n";
        config_file << "# Comment out the following two lines for the \"traditional\"\n";
        config_file << "# (and highly broken) format.\n";
        config_file << "name_opt \t= ca_default\t\t# Subject Name options\n";
        config_file << "cert_opt \t= ca_default\t\t# Certificate field options\n\n";
        config_file << "# Extension copying option: use with caution.\n";
        config_file << "# copy_extensions = copy\n\n";
        config_file << "# Extensions to add to a CRL. Note: Netscape communicator chokes on V2 CRLs\n";
        config_file << "# so this is commented out by default to leave a V1 CRL.\n";
        config_file << "# crlnumber must also be commented out to leave a V1 CRL.\n";
        config_file << "crl_extensions\t= crl_ext\n\n";
        config_file << "default_days\t= 365\t\t\t# how long to certify for\n";
        config_file << "default_crl_days= 30\t\t\t# how long before next CRL\n";
        config_file << "default_md\t= default\t\t# use public key default MD\n";
        config_file << "preserve\t= no\t\t\t# keep passed DN ordering\n\n";
        config_file << "# A few difference way of specifying how similar the request should look\n";
        config_file << "# For type CA, the listed attributes must be the same, and the optional\n";
        config_file << "# and supplied fields are just that :-)\n";
        config_file << "policy\t\t= policy_match\n\n";
        config_file << "# For the CA policy\n";
        config_file << "[ policy_match ]\n";
        config_file << "countryName\t\t= match\n";
        config_file << "stateOrProvinceName\t= match\n";
        config_file << "organizationName\t= match\n";
        config_file << "organizationalUnitName\t= optional\n";
        config_file << "commonName\t\t= supplied\n";
        config_file << "emailAddress\t\t= optional\n\n";
        config_file << "# For the 'anything' policy\n";
        config_file << "# At this point in time, you must list all acceptable 'object'\n";
        config_file << "# types.\n";
        config_file << "[ policy_anything ]\n";
        config_file << "countryName\t\t= optional\n";
        config_file << "stateOrProvinceName\t= optional\n";
        config_file << "localityName\t\t= optional\n";
        config_file << "organizationName\t= optional\n";
        config_file << "organizationalUnitName\t= optional\n";
        config_file << "commonName\t\t= supplied\n";
        config_file << "emailAddress\t\t= optional\n\n";
        
        config_file << "####################################################################\n";
        config_file << "[ req ]\n";
        config_file << "default_bits\t\t= 2048\n";
        config_file << "default_keyfile \t= privkey.pem\n";
        config_file << "distinguished_name\t= req_distinguished_name\n";
        config_file << "attributes\t\t= req_attributes\n";
        config_file << "x509_extensions\t= v3_ca\t# The extensions to add to the self signed cert\n\n";
        config_file << "# Passwords for private keys if not present they will be prompted for\n";
        config_file << "# input_password = secret\n";
        config_file << "# output_password = secret\n\n";
        config_file << "# This sets a mask for permitted string types. There are several options. \n";
        config_file << "# default: PrintableString, T61String, BMPString.\n";
        config_file << "# pkix\t : PrintableString, BMPString (PKIX recommendation before 2004)\n";
        config_file << "# utf8only: only UTF8Strings (PKIX recommendation after 2004).\n";
        config_file << "# nombstr : PrintableString, T61String (no BMPStrings or UTF8Strings).\n";
        config_file << "# MASK:XXXX a literal mask value.\n";
        config_file << "# WARNING: ancient versions of Netscape crash on BMPStrings or UTF8Strings.\n";
        config_file << "string_mask = utf8only\n\n";
        config_file << "req_extensions = v3_req # The extensions to add to a certificate request\n\n";
        
        config_file << "[ req_distinguished_name ]\n";
        config_file << "countryName\t\t\t= Country Name (2 letter code)\n";
        config_file << "countryName_default\t\t= AU\n";
        config_file << "countryName_min\t\t\t= 2\n";
        config_file << "countryName_max\t\t\t= 2\n\n";
        config_file << "stateOrProvinceName\t\t= State or Province Name (full name)\n";
        config_file << "stateOrProvinceName_default\t= Some-State\n\n";
        config_file << "localityName\t\t\t= Locality Name (eg, city)\n\n";
        config_file << "0.organizationName\t\t= Organization Name (eg, company)\n";
        config_file << "0.organizationName_default\t= Internet Widgits Pty Ltd\n\n";
        config_file << "# we can do this but it is not needed normally :-)\n";
        config_file << "#1.organizationName\t\t= Second Organization Name (eg, company)\n";
        config_file << "#1.organizationName_default\t= World Wide Web Pty Ltd\n\n";
        config_file << "organizationalUnitName\t\t= Organizational Unit Name (eg, section)\n";
        config_file << "#organizationalUnitName_default\t=\n\n";
        config_file << "commonName\t\t\t= Common Name (e.g. server FQDN or YOUR name)\n";
        config_file << "commonName_max\t\t\t= 64\n\n";
        config_file << "emailAddress\t\t\t= Email Address\n";
        config_file << "emailAddress_max\t\t= 64\n\n";
        config_file << "# SET-ex3\t\t\t= SET extension number 3\n\n";
        
        config_file << "[ req_attributes ]\n";
        config_file << "challengePassword\t\t= A challenge password\n";
        config_file << "challengePassword_min\t\t= 4\n";
        config_file << "challengePassword_max\t\t= 20\n\n";
        config_file << "unstructuredName\t\t= An optional company name\n\n";
        
        config_file << "[ usr_cert ]\n\n";
        config_file << "# These extensions are added when 'ca' signs a request.\n\n";
        config_file << "# This goes against PKIX guidelines but some CAs do it and some software\n";
        config_file << "# requires this to avoid interpreting an end user certificate as a CA.\n\n";
        config_file << "basicConstraints=CA:FALSE\n\n";
        config_file << "# Here are some examples of the usage of nsCertType. If it is omitted\n";
        config_file << "# the certificate can be used for anything *except* object signing.\n\n";
        config_file << "# This is OK for an SSL server.\n";
        config_file << "# nsCertType\t\t\t= server\n\n";
        config_file << "# For an object signing certificate this would be used.\n";
        config_file << "# nsCertType = objsign\n\n";
        config_file << "# For normal client use this is typical\n";
        config_file << "# nsCertType = client, email\n\n";
        config_file << "# and for everything including object signing:\n";
        config_file << "# nsCertType = client, email, objsign\n\n";
        config_file << "# This is typical in keyUsage for a client certificate.\n";
        config_file << "# keyUsage = nonRepudiation, digitalSignature, keyEncipherment\n\n";
        config_file << "# This will be displayed in Netscape's comment listbox.\n";
        config_file << "nsComment\t\t\t= \"OpenSSL Generated Certificate\"\n\n";
        config_file << "# PKIX recommendations harmless if included in all certificates.\n";
        config_file << "subjectKeyIdentifier=hash\n";
        config_file << "authorityKeyIdentifier=keyid,issuer\n\n";
        config_file << "# This stuff is for subjectAltName and issuerAltname.\n";
        config_file << "# Import the email address.\n";
        config_file << "# subjectAltName=email:copy\n";
        config_file << "# An alternative to produce certificates that aren't\n";
        config_file << "# deprecated according to PKIX.\n";
        config_file << "# subjectAltName=email:move\n\n";
        config_file << "# Copy subject details\n";
        config_file << "# issuerAltName=issuer:copy\n\n";
        config_file << "#nsCaRevocationUrl\t\t= http://www.domain.dom/ca-crl.pem\n";
        config_file << "#nsBaseUrl\n";
        config_file << "#nsRevocationUrl\n";
        config_file << "#nsRenewalUrl\n";
        config_file << "#nsCaPolicyUrl\n";
        config_file << "#nsSslServerName\n\n";
        config_file << "# This is required for TSA certificates.\n";
        config_file << "extendedKeyUsage = critical,timeStamping\n\n";
        
        config_file << "[ v3_req ]\n\n";
        config_file << "# Extensions to add to a certificate request\n\n";
        config_file << "basicConstraints = CA:FALSE\n";
        config_file << "keyUsage = nonRepudiation, digitalSignature, keyEncipherment\n";
        config_file << "subjectAltName = @alt_names\n\n";
        
        config_file << "[ alt_names ]\n";
        config_file << "DNS.1 = " << hostname << "\n";
        config_file << "DNS.2 = " << hostname << "\n";
        config_file << "IP.1 = " << ipaddress1 << "\n";
        config_file << "IP.2 = " << ipaddress2 << "\n";
        config_file << "URI.1 = " << app_uri << "\n\n";
        
        config_file << "[ v3_ca ]\n\n";
        config_file << "# Extensions for a typical CA\n\n";
        config_file << "# PKIX recommendation.\n\n";
        config_file << "subjectKeyIdentifier=hash\n\n";
        config_file << "authorityKeyIdentifier=keyid:always,issuer\n\n";
        config_file << "# This is what PKIX recommends but some broken software chokes on critical\n";
        config_file << "# extensions.\n";
        config_file << "#basicConstraints = critical,CA:true\n";
        config_file << "# So we do this instead.\n";
        config_file << "basicConstraints = CA:false\n\n";
        config_file << "# Key usage: this is typical for a CA certificate. However since it will\n";
        config_file << "# prevent it being used as an test self-signed certificate it is best\n";
        config_file << "# left out by default.\n";
        config_file << "# keyUsage = cRLSign, keyCertSign\n\n";
        config_file << "keyUsage = nonRepudiation, digitalSignature, keyEncipherment, dataEncipherment, keyCertSign\n";
        config_file << "extendedKeyUsage = TLS Web Server Authentication, TLS Web Client Authentication\n\n";
        config_file << "# Some might want this also\n";
        config_file << "# nsCertType = sslCA, emailCA\n\n";
        config_file << "# Include email address in subject alt name: another PKIX recommendation\n";
        config_file << "# subjectAltName=email:copy\n";
        config_file << "# Copy issuer details\n";
        config_file << "# issuerAltName=issuer:copy\n\n";
        config_file << "# DER hex encoding of an extension: beware experts only!\n";
        config_file << "# obj=DER:02:03\n";
        config_file << "# Where 'obj' is a standard or added object\n";
        config_file << "# You can even override a supported extension:\n";
        config_file << "# basicConstraints= critical, DER:30:03:01:01:FF\n\n";
        config_file << "subjectAltName         = @alt_names\n\n";
        
        config_file << "[ crl_ext ]\n\n";
        config_file << "# CRL extensions.\n";
        config_file << "# Only issuerAltName and authorityKeyIdentifier make any sense in a CRL.\n\n";
        config_file << "# issuerAltName=issuer:copy\n";
        config_file << "authorityKeyIdentifier=keyid:always\n\n";
        
        config_file << "[ proxy_cert_ext ]\n";
        config_file << "# These extensions should be added when creating a proxy certificate\n\n";
        config_file << "# This goes against PKIX guidelines but some CAs do it and some software\n";
        config_file << "# requires this to avoid interpreting an end user certificate as a CA.\n\n";
        config_file << "basicConstraints=CA:FALSE\n\n";
        config_file << "# Here are some examples of the usage of nsCertType. If it is omitted\n";
        config_file << "# the certificate can be used for anything *except* object signing.\n\n";
        config_file << "# This is OK for an SSL server.\n";
        config_file << "# nsCertType\t\t\t= server\n\n";
        config_file << "# For an object signing certificate this would be used.\n";
        config_file << "# nsCertType = objsign\n\n";
        config_file << "# For normal client use this is typical\n";
        config_file << "# nsCertType = client, email\n\n";
        config_file << "# and for everything including object signing:\n";
        config_file << "# nsCertType = client, email, objsign\n\n";
        config_file << "# This is typical in keyUsage for a client certificate.\n";
        config_file << "# keyUsage = nonRepudiation, digitalSignature, keyEncipherment\n\n";
        config_file << "# This will be displayed in Netscape's comment listbox.\n";
        config_file << "nsComment\t\t\t= \"OpenSSL Generated Certificate\"\n\n";
        config_file << "# PKIX recommendations harmless if included in all certificates.\n";
        config_file << "subjectKeyIdentifier=hash\n";
        config_file << "authorityKeyIdentifier=keyid,issuer\n\n";
        config_file << "# This stuff is for subjectAltName and issuerAltname.\n";
        config_file << "# Import the email address.\n";
        config_file << "# subjectAltName=email:copy\n";
        config_file << "# An alternative to produce certificates that aren't\n";
        config_file << "# deprecated according to PKIX.\n";
        config_file << "# subjectAltName=email:move\n\n";
        config_file << "# Copy subject details\n";
        config_file << "# issuerAltName=issuer:copy\n\n";
        config_file << "#nsCaRevocationUrl\t\t= http://www.domain.dom/ca-crl.pem\n";
        config_file << "#nsBaseUrl\n";
        config_file << "#nsRevocationUrl\n";
        config_file << "#nsRenewalUrl\n";
        config_file << "#nsCaPolicyUrl\n";
        config_file << "#nsSslServerName\n\n";
        config_file << "# This really needs to be in place for it to be a proxy certificate.\n";
        config_file << "proxyCertInfo=critical,language:id-ppl-anyLanguage,pathlen:3,policy:foo\n\n";
        
        config_file << "####################################################################\n";
        config_file << "[ tsa ]\n\n";
        config_file << "default_tsa = tsa_config1\t# the default TSA section\n\n";
        config_file << "[ tsa_config1 ]\n\n";
        config_file << "# These are used by the TSA reply generation only.\n";
        config_file << "dir\t\t= ./demoCA\t\t# TSA root directory\n";
        config_file << "serial\t\t= $dir/tsaserial\t# The current serial number (mandatory)\n";
        config_file << "crypto_device\t= builtin\t\t# OpenSSL engine to use for signing\n";
        config_file << "signer_cert\t= $dir/tsacert.pem \t# The TSA signing certificate\n";
        config_file << "\t\t\t\t\t# (optional)\n";
        config_file << "certs\t\t= $dir/cacert.pem\t# Certificate chain to include in reply\n";
        config_file << "\t\t\t\t\t# (optional)\n";
        config_file << "signer_key\t= $dir/private/tsakey.pem # The TSA private key (optional)\n\n";
        config_file << "default_policy\t= tsa_policy1\t\t# Policy if request did not specify it\n";
        config_file << "\t\t\t\t\t# (optional)\n";
        config_file << "other_policies\t= tsa_policy2, tsa_policy3\t# acceptable policies (optional)\n";
        config_file << "digests\t\t= md5, sha1\t\t# Acceptable message digests (mandatory)\n";
        config_file << "accuracy\t= secs:1, millisecs:500, microsecs:100\t# (optional)\n";
        config_file << "clock_precision_digits  = 0\t# number of digits after dot. (optional)\n";
        config_file << "ordering\t\t= yes\t# Is ordering defined for timestamps?\n";
        config_file << "\t\t\t\t# (optional, default: no)\n";
        config_file << "tsa_name\t\t= yes\t# Must the TSA name be included in the reply?\n";
        config_file << "\t\t\t\t# (optional, default: no)\n";
        config_file << "ess_cert_id_chain\t= no\t# Must the ESS cert id chain be included?\n";
        config_file << "\t\t\t\t# (optional, default: no)\n";
        
        config_file.close();
        dbg_printf("  Config file closed\n");
    } else {
        dbg_printf("  ERROR: Failed to open config file!\n");
        return;
    }
    
    // Verify config file was created
    if (access("/etc/ssl/opcua/localhost.cnf", F_OK) == 0) {
        dbg_printf("Config file verified: /etc/ssl/opcua/localhost.cnf exists\n");
    } else {
        dbg_printf("ERROR: Config file NOT found!\n");
        return;
    }
    
    // Change to output directory (like os.chdir in Python)
    // exe_shell_cmd("cd /etc/ssl/opcua/certs");
    
    // Generate the certificate EXACTLY like the Python script
    dbg_printf("Generating certificate with OpenSSL (exactly matching Python script)...\n");
    snprintf(cmd, sizeof(cmd), 
             "sudo -n /usr/bin/openssl req \\\n"
             "     -config /etc/ssl/opcua/localhost.cnf \\\n"
             "     -new \\\n"
             "     -nodes \\\n"
             "     -x509 -sha256 \\\n"
             "     -newkey rsa:2048 \\\n"
             "     -keyout /etc/ssl/opcua/localhost.key \\\n"
             "     -days 365 \\\n"
             "     -subj \"/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=SERVER/emailAddress=admin@fiberoptic.com\" \\\n"
             "     -out /etc/ssl/opcua/localhost.crt");
    exe_shell_cmd(cmd);
    
    // Convert certificate to DER format (matching Python script)
    dbg_printf("Converting certificate to DER format...\n");
    exe_shell_cmd("sudo -n /usr/bin/openssl x509 -in /etc/ssl/opcua/localhost.crt -outform DER -out /etc/ssl/opcua/client_cert.der");
    
    // Convert private key to DER format (matching Python script)
    dbg_printf("Converting private key to DER format...\n");
    exe_shell_cmd("sudo -n /usr/bin/openssl rsa -inform PEM -in /etc/ssl/opcua/localhost.key -outform DER -out /etc/ssl/opcua/client_key.der");
    
    // Clean up intermediate files (matching Python script)
    dbg_printf("Cleaning up intermediate files...\n");
    exe_shell_cmd("sudo -n rm -f /etc/ssl/opcua/localhost.key");
    exe_shell_cmd("sudo -n rm -f /etc/ssl/opcua/localhost.crt");
    
    exe_shell_cmd("sudo cp /etc/ssl/opcua/client_cert.der /etc/ssl/opcua/certs/client");
    exe_shell_cmd("sudo cp /etc/ssl/opcua/client_key.der /etc/ssl/opcua/certs/client");
    
    // Set proper permissions
    dbg_printf("Setting file permissions...\n");
    exe_shell_cmd("sudo -n chmod 644 /etc/ssl/opcua/certs/client/client_cert.der");
    exe_shell_cmd("sudo -n chmod 644 /etc/ssl/opcua/certs/client/client_key.der");
}

// Function to generate OPCUA server certificates (EXACTLY like the Python script)
void generate_opcua_server_certificates(MYSQL *mysql) {
    char hostname[256] = {0};
    char app_uri[512] = {0};
    char cmd[4096] = {0};
    char ipaddress1[20] = "127.0.0.1";
    char ipaddress2[20] = "127.0.0.1";
    
    dbg_printf("=== Starting OPCUA Certificate Generation ===\n");
    
    // Get hostname from database
    dbg_printf("Getting hostname from database...\n");
    get_hostname_from_db(mysql, hostname, sizeof(hostname));
    dbg_printf("Got hostname: '%s'\n", hostname);
    
    // Get the Application URI from the database (or use default)
    get_opcua_server_application_uri(mysql, app_uri, sizeof(app_uri));
    
    // Get IPv4 addresses from eth0 and eth1
    char ips[20][20];
    int ip_count = 0;
    char sanitized_ips[20][20] = {0};
    int valid_ip_count = 0;
    
    dbg_printf("Getting IP addresses from eth0/eth1...\n");
    get_eth_ips(ips, &ip_count);
    dbg_printf("Got %d IP addresses\n", ip_count);
    
    // Sanitize IP addresses - filter out invalid ones
    for (int i = 0; i < ip_count; i++) {
        dbg_printf("  Raw IP[%d]: '%s'\n", i, ips[i]);
        
        // Check if IP is valid
        bool is_valid = true;
        int len = strlen(ips[i]);
        if (len < 7 || len > 15) {
            is_valid = false;
        } else {
            for (int j = 0; j < len; j++) {
                if (!isdigit(ips[i][j]) && ips[i][j] != '.') {
                    is_valid = false;
                    break;
                }
            }
        }
        
        if (is_valid) {
            strncpy(sanitized_ips[valid_ip_count], ips[i], sizeof(sanitized_ips[valid_ip_count]) - 1);
            sanitized_ips[valid_ip_count][sizeof(sanitized_ips[valid_ip_count]) - 1] = '\0';
            dbg_printf("  ✓ Valid IP[%d]: %s\n", valid_ip_count, sanitized_ips[valid_ip_count]);
            valid_ip_count++;
        } else {
            dbg_printf("  ✗ Invalid IP[%d]: '%s' - skipping\n", i, ips[i]);
        }
    }
    
    dbg_printf("Found %d valid IP addresses\n", valid_ip_count);
    
    // Set IP addresses matching Python script logic
    if (valid_ip_count > 0) {
        strncpy(ipaddress1, sanitized_ips[0], sizeof(ipaddress1) - 1);
        ipaddress1[sizeof(ipaddress1) - 1] = '\0';
    }
    
    if (valid_ip_count > 1) {
        strncpy(ipaddress2, sanitized_ips[1], sizeof(ipaddress2) - 1);
        ipaddress2[sizeof(ipaddress2) - 1] = '\0';
    }
    
    dbg_printf("IPADDRESS1 = %s, IPADDRESS2 = %s\n", ipaddress1, ipaddress2);
    
    // Create OPCUA certificate directory
    // dbg_printf("Creating OPCUA certificate directory: /etc/ssl/opcua/\n");
    // exe_shell_cmd("sudo -n mkdir -p /etc/ssl/opcua/");
    
    // Create the OpenSSL config file EXACTLY like localhost.cnf
    dbg_printf("Creating OpenSSL config file: /etc/ssl/opcua/localhost.cnf\n");
    std::ofstream config_file;
    config_file.open("/etc/ssl/opcua/localhost.cnf");
    if (config_file.is_open()) {
        dbg_printf("  Config file opened successfully\n");
        
        // EXACT COPY of localhost.cnf from the Python script
        config_file << "#\n";
        config_file << "# OpenSSL example configuration file.\n";
        config_file << "# This is mostly being used for generation of certificate requests.\n";
        config_file << "#\n\n";
        
        config_file << "# This definition stops the following lines choking if HOME isn't\n";
        config_file << "# defined.\n";
        config_file << "HOME\t\t\t= .\n";
        config_file << "#RANDFILE\t\t= $ENV::HOME/.rnd\n\n";
        
        config_file << "# Extra OBJECT IDENTIFIER info:\n";
        config_file << "#oid_file\t\t= $ENV::HOME/.oid\n";
        config_file << "oid_section\t\t= new_oids\n\n";
        
        config_file << "hostname = " << hostname << "\n";
        config_file << "ipaddress1 = " << ipaddress1 << "\n";
        config_file << "ipaddress2 = " << ipaddress2 << "\n";
        config_file << "uri1 = " << app_uri << "\n\n";
        
        config_file << "# To use this configuration file with the \"-extfile\" option of the\n";
        config_file << "# \"openssl x509\" utility, name here the section containing the\n";
        config_file << "# X.509v3 extensions to use:\n";
        config_file << "# extensions\t\t= \n";
        config_file << "# (Alternatively, use a configuration file that has only\n";
        config_file << "# X.509v3 extensions in its main [= default] section.)\n\n";
        
        config_file << "[ new_oids ]\n\n";
        config_file << "# We can add new OIDs in here for use by 'ca', 'req' and 'ts'.\n";
        config_file << "# Add a simple OID like this:\n";
        config_file << "# testoid1=1.2.3.4\n";
        config_file << "# Or use config file substitution like this:\n";
        config_file << "# testoid2=${testoid1}.5.6\n\n";
        
        config_file << "# Policies used by the TSA examples.\n";
        config_file << "tsa_policy1 = 1.2.3.4.1\n";
        config_file << "tsa_policy2 = 1.2.3.4.5.6\n";
        config_file << "tsa_policy3 = 1.2.3.4.5.7\n\n";
        
        config_file << "####################################################################\n";
        config_file << "[ ca ]\n";
        config_file << "default_ca\t= CA_default\t\t# The default ca section\n\n";
        config_file << "####################################################################\n";
        config_file << "[ CA_default ]\n\n";
        config_file << "dir\t\t= ./ca/\t\t\t# Where everything is kept\n";
        config_file << "certs\t\t= $dir/certs\t\t# Where the issued certs are kept\n";
        config_file << "crl_dir\t\t= $dir/crl\t\t# Where the issued crl are kept\n";
        config_file << "database\t= $dir/database.txt\t# database index file.\n";
        config_file << "#unique_subject\t= no\t\t\t# Set to 'no' to allow creation of\n";
        config_file << "\t\t\t\t\t# several ctificates with same subject.\n";
        config_file << "new_certs_dir\t= $dir/newcerts\t\t# default place for new certs.\n\n";
        config_file << "certificate\t= $dir/ca.crt \t\t# The CA certificate\n";
        config_file << "serial\t\t= $dir/serial \t\t# The current serial number\n";
        config_file << "crlnumber\t= $dir/crlnumber\t# the current crl number\n";
        config_file << "\t\t\t\t\t# must be commented out to leave a V1 CRL\n";
        config_file << "crl\t\t= $dir/crl.pem \t\t# The current CRL\n";
        config_file << "private_key\t= $dir/ca.key \t\t# The private key\n";
        config_file << "#RANDFILE\t= $dir/.rand\t\t# private random number file\n\n";
        config_file << "x509_extensions\t= usr_cert\t\t# The extensions to add to the cert\n\n";
        config_file << "# Comment out the following two lines for the \"traditional\"\n";
        config_file << "# (and highly broken) format.\n";
        config_file << "name_opt \t= ca_default\t\t# Subject Name options\n";
        config_file << "cert_opt \t= ca_default\t\t# Certificate field options\n\n";
        config_file << "# Extension copying option: use with caution.\n";
        config_file << "# copy_extensions = copy\n\n";
        config_file << "# Extensions to add to a CRL. Note: Netscape communicator chokes on V2 CRLs\n";
        config_file << "# so this is commented out by default to leave a V1 CRL.\n";
        config_file << "# crlnumber must also be commented out to leave a V1 CRL.\n";
        config_file << "crl_extensions\t= crl_ext\n\n";
        config_file << "default_days\t= 365\t\t\t# how long to certify for\n";
        config_file << "default_crl_days= 30\t\t\t# how long before next CRL\n";
        config_file << "default_md\t= default\t\t# use public key default MD\n";
        config_file << "preserve\t= no\t\t\t# keep passed DN ordering\n\n";
        config_file << "# A few difference way of specifying how similar the request should look\n";
        config_file << "# For type CA, the listed attributes must be the same, and the optional\n";
        config_file << "# and supplied fields are just that :-)\n";
        config_file << "policy\t\t= policy_match\n\n";
        config_file << "# For the CA policy\n";
        config_file << "[ policy_match ]\n";
        config_file << "countryName\t\t= match\n";
        config_file << "stateOrProvinceName\t= match\n";
        config_file << "organizationName\t= match\n";
        config_file << "organizationalUnitName\t= optional\n";
        config_file << "commonName\t\t= supplied\n";
        config_file << "emailAddress\t\t= optional\n\n";
        config_file << "# For the 'anything' policy\n";
        config_file << "# At this point in time, you must list all acceptable 'object'\n";
        config_file << "# types.\n";
        config_file << "[ policy_anything ]\n";
        config_file << "countryName\t\t= optional\n";
        config_file << "stateOrProvinceName\t= optional\n";
        config_file << "localityName\t\t= optional\n";
        config_file << "organizationName\t= optional\n";
        config_file << "organizationalUnitName\t= optional\n";
        config_file << "commonName\t\t= supplied\n";
        config_file << "emailAddress\t\t= optional\n\n";
        
        config_file << "####################################################################\n";
        config_file << "[ req ]\n";
        config_file << "default_bits\t\t= 2048\n";
        config_file << "default_keyfile \t= privkey.pem\n";
        config_file << "distinguished_name\t= req_distinguished_name\n";
        config_file << "attributes\t\t= req_attributes\n";
        config_file << "x509_extensions\t= v3_ca\t# The extensions to add to the self signed cert\n\n";
        config_file << "# Passwords for private keys if not present they will be prompted for\n";
        config_file << "# input_password = secret\n";
        config_file << "# output_password = secret\n\n";
        config_file << "# This sets a mask for permitted string types. There are several options. \n";
        config_file << "# default: PrintableString, T61String, BMPString.\n";
        config_file << "# pkix\t : PrintableString, BMPString (PKIX recommendation before 2004)\n";
        config_file << "# utf8only: only UTF8Strings (PKIX recommendation after 2004).\n";
        config_file << "# nombstr : PrintableString, T61String (no BMPStrings or UTF8Strings).\n";
        config_file << "# MASK:XXXX a literal mask value.\n";
        config_file << "# WARNING: ancient versions of Netscape crash on BMPStrings or UTF8Strings.\n";
        config_file << "string_mask = utf8only\n\n";
        config_file << "req_extensions = v3_req # The extensions to add to a certificate request\n\n";
        
        config_file << "[ req_distinguished_name ]\n";
        config_file << "countryName\t\t\t= Country Name (2 letter code)\n";
        config_file << "countryName_default\t\t= AU\n";
        config_file << "countryName_min\t\t\t= 2\n";
        config_file << "countryName_max\t\t\t= 2\n\n";
        config_file << "stateOrProvinceName\t\t= State or Province Name (full name)\n";
        config_file << "stateOrProvinceName_default\t= Some-State\n\n";
        config_file << "localityName\t\t\t= Locality Name (eg, city)\n\n";
        config_file << "0.organizationName\t\t= Organization Name (eg, company)\n";
        config_file << "0.organizationName_default\t= Internet Widgits Pty Ltd\n\n";
        config_file << "# we can do this but it is not needed normally :-)\n";
        config_file << "#1.organizationName\t\t= Second Organization Name (eg, company)\n";
        config_file << "#1.organizationName_default\t= World Wide Web Pty Ltd\n\n";
        config_file << "organizationalUnitName\t\t= Organizational Unit Name (eg, section)\n";
        config_file << "#organizationalUnitName_default\t=\n\n";
        config_file << "commonName\t\t\t= Common Name (e.g. server FQDN or YOUR name)\n";
        config_file << "commonName_max\t\t\t= 64\n\n";
        config_file << "emailAddress\t\t\t= Email Address\n";
        config_file << "emailAddress_max\t\t= 64\n\n";
        config_file << "# SET-ex3\t\t\t= SET extension number 3\n\n";
        
        config_file << "[ req_attributes ]\n";
        config_file << "challengePassword\t\t= A challenge password\n";
        config_file << "challengePassword_min\t\t= 4\n";
        config_file << "challengePassword_max\t\t= 20\n\n";
        config_file << "unstructuredName\t\t= An optional company name\n\n";
        
        config_file << "[ usr_cert ]\n\n";
        config_file << "# These extensions are added when 'ca' signs a request.\n\n";
        config_file << "# This goes against PKIX guidelines but some CAs do it and some software\n";
        config_file << "# requires this to avoid interpreting an end user certificate as a CA.\n\n";
        config_file << "basicConstraints=CA:FALSE\n\n";
        config_file << "# Here are some examples of the usage of nsCertType. If it is omitted\n";
        config_file << "# the certificate can be used for anything *except* object signing.\n\n";
        config_file << "# This is OK for an SSL server.\n";
        config_file << "# nsCertType\t\t\t= server\n\n";
        config_file << "# For an object signing certificate this would be used.\n";
        config_file << "# nsCertType = objsign\n\n";
        config_file << "# For normal client use this is typical\n";
        config_file << "# nsCertType = client, email\n\n";
        config_file << "# and for everything including object signing:\n";
        config_file << "# nsCertType = client, email, objsign\n\n";
        config_file << "# This is typical in keyUsage for a client certificate.\n";
        config_file << "# keyUsage = nonRepudiation, digitalSignature, keyEncipherment\n\n";
        config_file << "# This will be displayed in Netscape's comment listbox.\n";
        config_file << "nsComment\t\t\t= \"OpenSSL Generated Certificate\"\n\n";
        config_file << "# PKIX recommendations harmless if included in all certificates.\n";
        config_file << "subjectKeyIdentifier=hash\n";
        config_file << "authorityKeyIdentifier=keyid,issuer\n\n";
        config_file << "# This stuff is for subjectAltName and issuerAltname.\n";
        config_file << "# Import the email address.\n";
        config_file << "# subjectAltName=email:copy\n";
        config_file << "# An alternative to produce certificates that aren't\n";
        config_file << "# deprecated according to PKIX.\n";
        config_file << "# subjectAltName=email:move\n\n";
        config_file << "# Copy subject details\n";
        config_file << "# issuerAltName=issuer:copy\n\n";
        config_file << "#nsCaRevocationUrl\t\t= http://www.domain.dom/ca-crl.pem\n";
        config_file << "#nsBaseUrl\n";
        config_file << "#nsRevocationUrl\n";
        config_file << "#nsRenewalUrl\n";
        config_file << "#nsCaPolicyUrl\n";
        config_file << "#nsSslServerName\n\n";
        config_file << "# This is required for TSA certificates.\n";
        config_file << "extendedKeyUsage = critical,timeStamping\n\n";
        
        config_file << "[ v3_req ]\n\n";
        config_file << "# Extensions to add to a certificate request\n\n";
        config_file << "basicConstraints = CA:FALSE\n";
        config_file << "keyUsage = nonRepudiation, digitalSignature, keyEncipherment\n";
        config_file << "subjectAltName = @alt_names\n\n";
        
        config_file << "[ alt_names ]\n";
        config_file << "DNS.1 = " << hostname << "\n";
        config_file << "DNS.2 = " << hostname << "\n";
        config_file << "IP.1 = " << ipaddress1 << "\n";
        config_file << "IP.2 = " << ipaddress2 << "\n";
        config_file << "URI.1 = " << app_uri << "\n\n";
        
        config_file << "[ v3_ca ]\n\n";
        config_file << "# Extensions for a typical CA\n\n";
        config_file << "# PKIX recommendation.\n\n";
        config_file << "subjectKeyIdentifier=hash\n\n";
        config_file << "authorityKeyIdentifier=keyid:always,issuer\n\n";
        config_file << "# This is what PKIX recommends but some broken software chokes on critical\n";
        config_file << "# extensions.\n";
        config_file << "#basicConstraints = critical,CA:true\n";
        config_file << "# So we do this instead.\n";
        config_file << "basicConstraints = CA:false\n\n";
        config_file << "# Key usage: this is typical for a CA certificate. However since it will\n";
        config_file << "# prevent it being used as an test self-signed certificate it is best\n";
        config_file << "# left out by default.\n";
        config_file << "# keyUsage = cRLSign, keyCertSign\n\n";
        config_file << "keyUsage = nonRepudiation, digitalSignature, keyEncipherment, dataEncipherment, keyCertSign\n";
        config_file << "extendedKeyUsage = TLS Web Server Authentication, TLS Web Client Authentication\n\n";
        config_file << "# Some might want this also\n";
        config_file << "# nsCertType = sslCA, emailCA\n\n";
        config_file << "# Include email address in subject alt name: another PKIX recommendation\n";
        config_file << "# subjectAltName=email:copy\n";
        config_file << "# Copy issuer details\n";
        config_file << "# issuerAltName=issuer:copy\n\n";
        config_file << "# DER hex encoding of an extension: beware experts only!\n";
        config_file << "# obj=DER:02:03\n";
        config_file << "# Where 'obj' is a standard or added object\n";
        config_file << "# You can even override a supported extension:\n";
        config_file << "# basicConstraints= critical, DER:30:03:01:01:FF\n\n";
        config_file << "subjectAltName         = @alt_names\n\n";
        
        config_file << "[ crl_ext ]\n\n";
        config_file << "# CRL extensions.\n";
        config_file << "# Only issuerAltName and authorityKeyIdentifier make any sense in a CRL.\n\n";
        config_file << "# issuerAltName=issuer:copy\n";
        config_file << "authorityKeyIdentifier=keyid:always\n\n";
        
        config_file << "[ proxy_cert_ext ]\n";
        config_file << "# These extensions should be added when creating a proxy certificate\n\n";
        config_file << "# This goes against PKIX guidelines but some CAs do it and some software\n";
        config_file << "# requires this to avoid interpreting an end user certificate as a CA.\n\n";
        config_file << "basicConstraints=CA:FALSE\n\n";
        config_file << "# Here are some examples of the usage of nsCertType. If it is omitted\n";
        config_file << "# the certificate can be used for anything *except* object signing.\n\n";
        config_file << "# This is OK for an SSL server.\n";
        config_file << "# nsCertType\t\t\t= server\n\n";
        config_file << "# For an object signing certificate this would be used.\n";
        config_file << "# nsCertType = objsign\n\n";
        config_file << "# For normal client use this is typical\n";
        config_file << "# nsCertType = client, email\n\n";
        config_file << "# and for everything including object signing:\n";
        config_file << "# nsCertType = client, email, objsign\n\n";
        config_file << "# This is typical in keyUsage for a client certificate.\n";
        config_file << "# keyUsage = nonRepudiation, digitalSignature, keyEncipherment\n\n";
        config_file << "# This will be displayed in Netscape's comment listbox.\n";
        config_file << "nsComment\t\t\t= \"OpenSSL Generated Certificate\"\n\n";
        config_file << "# PKIX recommendations harmless if included in all certificates.\n";
        config_file << "subjectKeyIdentifier=hash\n";
        config_file << "authorityKeyIdentifier=keyid,issuer\n\n";
        config_file << "# This stuff is for subjectAltName and issuerAltname.\n";
        config_file << "# Import the email address.\n";
        config_file << "# subjectAltName=email:copy\n";
        config_file << "# An alternative to produce certificates that aren't\n";
        config_file << "# deprecated according to PKIX.\n";
        config_file << "# subjectAltName=email:move\n\n";
        config_file << "# Copy subject details\n";
        config_file << "# issuerAltName=issuer:copy\n\n";
        config_file << "#nsCaRevocationUrl\t\t= http://www.domain.dom/ca-crl.pem\n";
        config_file << "#nsBaseUrl\n";
        config_file << "#nsRevocationUrl\n";
        config_file << "#nsRenewalUrl\n";
        config_file << "#nsCaPolicyUrl\n";
        config_file << "#nsSslServerName\n\n";
        config_file << "# This really needs to be in place for it to be a proxy certificate.\n";
        config_file << "proxyCertInfo=critical,language:id-ppl-anyLanguage,pathlen:3,policy:foo\n\n";
        
        config_file << "####################################################################\n";
        config_file << "[ tsa ]\n\n";
        config_file << "default_tsa = tsa_config1\t# the default TSA section\n\n";
        config_file << "[ tsa_config1 ]\n\n";
        config_file << "# These are used by the TSA reply generation only.\n";
        config_file << "dir\t\t= ./demoCA\t\t# TSA root directory\n";
        config_file << "serial\t\t= $dir/tsaserial\t# The current serial number (mandatory)\n";
        config_file << "crypto_device\t= builtin\t\t# OpenSSL engine to use for signing\n";
        config_file << "signer_cert\t= $dir/tsacert.pem \t# The TSA signing certificate\n";
        config_file << "\t\t\t\t\t# (optional)\n";
        config_file << "certs\t\t= $dir/cacert.pem\t# Certificate chain to include in reply\n";
        config_file << "\t\t\t\t\t# (optional)\n";
        config_file << "signer_key\t= $dir/private/tsakey.pem # The TSA private key (optional)\n\n";
        config_file << "default_policy\t= tsa_policy1\t\t# Policy if request did not specify it\n";
        config_file << "\t\t\t\t\t# (optional)\n";
        config_file << "other_policies\t= tsa_policy2, tsa_policy3\t# acceptable policies (optional)\n";
        config_file << "digests\t\t= md5, sha1\t\t# Acceptable message digests (mandatory)\n";
        config_file << "accuracy\t= secs:1, millisecs:500, microsecs:100\t# (optional)\n";
        config_file << "clock_precision_digits  = 0\t# number of digits after dot. (optional)\n";
        config_file << "ordering\t\t= yes\t# Is ordering defined for timestamps?\n";
        config_file << "\t\t\t\t# (optional, default: no)\n";
        config_file << "tsa_name\t\t= yes\t# Must the TSA name be included in the reply?\n";
        config_file << "\t\t\t\t# (optional, default: no)\n";
        config_file << "ess_cert_id_chain\t= no\t# Must the ESS cert id chain be included?\n";
        config_file << "\t\t\t\t# (optional, default: no)\n";
        
        config_file.close();
        dbg_printf("  Config file closed\n");
    } else {
        dbg_printf("  ERROR: Failed to open config file!\n");
        return;
    }
    
    // Verify config file was created
    if (access("/etc/ssl/opcua/localhost.cnf", F_OK) == 0) {
        dbg_printf("Config file verified: /etc/ssl/opcua/localhost.cnf exists\n");
    } else {
        dbg_printf("ERROR: Config file NOT found!\n");
        return;
    }
    
    // Generate the certificate EXACTLY like the Python script
    dbg_printf("Generating certificate with OpenSSL (exactly matching Python script)...\n");
    snprintf(cmd, sizeof(cmd), 
         "sudo -n /usr/bin/openssl req \\\n"
         "     -config /etc/ssl/opcua/localhost.cnf \\\n"
         "     -new \\\n"
         "     -nodes \\\n"
         "     -x509 -sha256 \\\n"
         "     -newkey rsa:2048 \\\n"
         "     -keyout /etc/ssl/opcua/localhost.key \\\n"
         "     -days 365 \\\n"
         "     -subj \"/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=SERVER/emailAddress=admin@fiberoptic.com\" \\\n"
         "     -out /etc/ssl/opcua/localhost.crt");
    exe_shell_cmd(cmd);
    
    // Convert certificate to DER format (matching Python script)
    dbg_printf("Converting certificate to DER format...\n");
    exe_shell_cmd("sudo -n /usr/bin/openssl x509 -in /etc/ssl/opcua/localhost.crt -outform DER -out /etc/ssl/opcua/server_cert.der");
    
    // Convert private key to DER format (matching Python script)
    dbg_printf("Converting private key to DER format...\n");
    exe_shell_cmd("sudo -n /usr/bin/openssl rsa -inform PEM -in /etc/ssl/opcua/localhost.key -outform DER -out /etc/ssl/opcua/server_key.der");
    
    // Clean up intermediate files (matching Python script)
    dbg_printf("Cleaning up intermediate files...\n");
    exe_shell_cmd("sudo -n rm -f /etc/ssl/opcua/localhost.key");
    exe_shell_cmd("sudo -n rm -f /etc/ssl/opcua/localhost.crt");
    
    exe_shell_cmd("sudo cp /etc/ssl/opcua/server_cert.der /etc/ssl/opcua/certs/server/");
    exe_shell_cmd("sudo cp /etc/ssl/opcua/server_key.der  /etc/ssl/opcua/certs/server/");
    
    // Set proper permissions
    dbg_printf("Setting file permissions...\n");
    exe_shell_cmd("sudo -n chmod 644 /etc/ssl/opcua/certs/server/server_cert.der");
    exe_shell_cmd("sudo -n chmod 644 /etc/ssl/opcua/certs/server/server_key.der");
}



/****************************************************************************
 * @brief  Configure and distribute self-signed SSL/TLS certificates.
 *
 * This function connects to the local MySQL database "smart_db" and reads
 * certificate enable flags from the "certificate" table (http, input, dnp,
 * radius, wpa, mqtt, broker) and IP addresses from the "network" table.
 *
 * Based on the retrieved flags, it performs the following actions:
 *   - Generates CA, server, and client certificates (commands commented out,
 *     expected to be executed via exe_shell_cmd).
 *   - Modifies the Mosquitto broker configuration with the correct IPs if
 *     the broker is enabled.
 *   - Copies the generated certificates to directories used by various
 *     services:
 *       - HTTP server (/etc/nginx/certs/)
 *       - Input module (/etc/ssl/output/certs/)
 *       - DNP module (/etc/ssl/dnp/certs/)
 *       - RADIUS (/etc/ssl/radius/certs/)
 *       - WPA supplicant (/etc/ssl/supplicant/certs/)
 *       - MQTT (/etc/ssl/mqtt/certs/)
 *
 * Any errors during MySQL connection or queries are printed to stderr.
 *
 * @note The actual OpenSSL commands to generate certificates are currently
 *       commented out. They should be executed via exe_shell_cmd or manually
 *       before copying certificates.
 *
 * @pre  MySQL server must be running and accessible.
 * @pre  Required directories for certificates must exist.
 *
 * @return void
 ***************************************************************************/
void config_self_certs(void)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    char       s[250];
        
    char       pub_participant[256] = {0};  // ✅ Fixed: Use array instead of pointer
    char       sub_participant[256] = {0};  // ✅ Fixed: Use array instead of pointer
    int        domain_id = 0;
    
    char       ip[2][20];
    int        http=0,input=0,dnp=0, radius=0, wpa=0, mqtt_pub=0, mqtt_sub=0, broker=0, dds_pub=0, dds_sub=0, opcua_client=0, opcua_server=0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    if (mysql_query(&mysql,
            "SELECT http, input, dnp, radius, wpa, mqtt_pub, mqtt_sub, broker, "
            "dds_pub, dds_sub, opcua_client, opcua_server "
            "FROM certificate;") != 0)   // mysql_query returns 0 on success
    {
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    http           = (row[0] != NULL) ? atoi(row[0]) : 0;
    input          = (row[1] != NULL) ? atoi(row[1]) : 0;
    dnp            = (row[2] != NULL) ? atoi(row[2]) : 0;
    radius         = (row[3] != NULL) ? atoi(row[3]) : 0;
    wpa            = (row[4] != NULL) ? atoi(row[4]) : 0;
    mqtt_pub       = (row[5] != NULL) ? atoi(row[5]) : 0;
    mqtt_sub       = (row[6] != NULL) ? atoi(row[6]) : 0;
    broker         = (row[7] != NULL) ? atoi(row[7]) : 0;
    dds_pub        = (row[8] != NULL) ? atoi(row[8]) : 0;
    dds_sub        = (row[9] != NULL) ? atoi(row[9]) : 0;
    opcua_client   = (row[10] != NULL) ? atoi(row[10]) : 0;
    opcua_server   = (row[11] != NULL) ? atoi(row[11]) : 0;
    
    mysql_free_result(res);
    
    //生成CA 证书
    //openssl genrsa -out ca.key 2048
    //openssl req -new -sha256 -key ca.key -out ca.csr -subj "/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=CA/emailAddress=admin@fiberoptic.com"
    //openssl x509 -req -days 36500 -sha256 -extensions v3_ca -signkey ca.key -in ca.csr -out ca.cer
    
    //生成服务器证书
    //openssl genrsa -out server.key 2048
    //openssl req -new -sha256 -key server.key -out server.csr -subj "/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=SERVER/emailAddress=admin@fiberoptic.com"
    //openssl x509 -req -days 36500 -sha256 -extensions v3_req -CA ca.cer -CAkey ca.key -CAserial ca.srl -CAcreateserial -in server.csr -out server.cer
    
    //生成客户端证书
    //openssl genrsa -out client.key 2048
    //openssl req -new -sha256 -key client.key -out client.csr -subj "/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=CLIENT/emailAddress=admin@fiberoptic.com"
    //openssl x509 -req -days 36500 -sha256 -extensions v3_req -CA ca.cer -CAkey ca.key -CAserial ca.srl -CAcreateserial -in client.csr -out client.cer

    //exe_shell_cmd("sudo -n /usr/bin/openssl genrsa -out /etc/ssl/certs/ca.key 2048");
    //exe_shell_cmd("sudo -n /usr/bin/openssl req -new -sha256 -key /etc/ssl/certs/ca.key -out /etc/ssl/certs/ca.csr -subj '/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=CA/emailAddress=admin@fiberoptic.com'");
    //exe_shell_cmd("sudo -n /usr/bin/openssl x509 -req -days 36500 -sha256 -extensions v3_ca -signkey /etc/ssl/certs/ca.key -in /etc/ssl/certs/ca.csr -out /etc/ssl/certs/ca.crt");

    //exe_shell_cmd("sudo -n /usr/bin/openssl genrsa -out /etc/ssl/certs/server.key 2048");
    //exe_shell_cmd("sudo -n /usr/bin/openssl req -new -sha256 -key /etc/ssl/certs/server.key -out /etc/ssl/certs/server.csr -subj '/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=SERVER/emailAddress=admin@fiberoptic.com'");
    //exe_shell_cmd("sudo -n /usr/bin/openssl x509 -req -days 36500 -sha256 -extensions v3_req -CA /etc/ssl/certs/ca.crt -CAkey /etc/ssl/certs/ca.key -CAserial /etc/ssl/certs/ca.srl -CAcreateserial -in /etc/ssl/certs/server.csr -out /etc/ssl/certs/server.crt");
        
    //exe_shell_cmd("sudo -n /usr/bin/openssl genrsa -out /etc/ssl/certs/client.key 2048");
    //exe_shell_cmd("sudo -n /usr/bin/openssl req -new -sha256 -key /etc/ssl/certs/client.key -out /etc/ssl/certs/client.csr -subj '/C=US/ST=CA/L=ORANGE/O=RLH/OU=ENGINEERING/CN=SERVER/emailAddress=admin@fiberoptic.com'");
    //exe_shell_cmd("sudo -n /usr/bin/openssl x509 -req -days 36500 -sha256 -extensions v3_req -CA /etc/ssl/certs/ca.crt -CAkey /etc/ssl/certs/ca.key -CAserial /etc/ssl/certs/ca.srl -CAcreateserial -in /etc/ssl/certs/client.csr -out /etc/ssl/certs/client.crt");
    
    if (broker == 1) {
        if (mysql_query(&mysql, "select ip from network;") != 0)  //sucess return 0
        {
            fprintf(stderr, "fail to query network!\n");
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        res = mysql_store_result(&mysql);
        
        int i = 0;
        while ((row = mysql_fetch_row(res)) && i < 2) {
            if (row[0]) {
                strncpy(ip[i], row[0], sizeof(ip[i]) - 1);
                ip[i][sizeof(ip[i]) - 1] = '\0'; // Null-terminate
                i++;
            }
        }
        mysql_free_result(res);
        snprintf(s, sizeof(s), "CN = %s", ip[1]);
        modify_line_in_file("/etc/mosquitto/broker-server.cnf", 14, s);
        
        snprintf(s, sizeof(s), "IP.1 = %s", ip[1]);
        modify_line_in_file("/etc/mosquitto/broker-server.cnf", 20, s);
        
        snprintf(s, sizeof(s), "IP.2 = %s", ip[0]);
        modify_line_in_file("/etc/mosquitto/broker-server.cnf", 21, s);
        
        exe_shell_cmd("sudo -n /usr/bin/openssl req -new -sha256 "
                      "-key /etc/ssl/certs/server.key " 
                      "-out /etc/ssl/certs/broker-server.csr "
                      "-config /etc/mosquitto/broker-server.cnf"); 
        exe_shell_cmd("sudo -n /usr/bin/openssl x509 -req -days 36500 -sha256 "
                     "-CA /etc/ssl/certs/ca.crt -CAkey /etc/ssl/certs/ca.key " 
                     "-CAserial /etc/ssl/certs/ca.srl "
                     "-CAcreateserial -in /etc/ssl/certs/broker-server.csr " 
                     "-out /etc/ssl/certs/broker-server.crt "
                     "-extensions req_ext -extfile /etc/mosquitto/broker-server.cnf");
        
        exe_shell_cmd("cp /etc/ssl/certs/broker-server.crt /etc/ssl/certs/server.key /etc/ssl/mqtt/certs/broker/");
        exe_shell_cmd("cp /etc/ssl/certs/ca.crt /etc/ssl/mqtt/certs/broker/"); 
    }
    
    if (http == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/server.* /etc/ssl/certs/ca.* /etc/nginx/certs/");   
    }
    
    if (input == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/client.* /etc/ssl/certs/ca.* /etc/ssl/input/certs/"); 
        exe_shell_cmd("cp /etc/ssl/certs/server.* /etc/ssl/certs/ca.* /etc/ssl/output/certs/");        
    }
    
    if (dnp == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/server.* /etc/ssl/certs/ca.* /etc/ssl/dnp/certs/");    
    }
    
    if (radius == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/client.* /etc/ssl/certs/ca.* /etc/ssl/radius/certs/");    
    }
    
    if (wpa == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/client.* /etc/ssl/certs/ca.* /etc/ssl/supplicant/certs/");    
    }
    
    if (mqtt_pub == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/ca.crt /etc/ssl/mqtt/certs/pub/");    
    }
    
    if (mqtt_sub == 1) {
        exe_shell_cmd("cp /etc/ssl/certs/ca.crt /etc/ssl/mqtt/certs/sub/");    
    }
    
    // ========== DDS Security Certificate Generation ==========
    if (dds_pub == 1) {
        if (mysql_query(&mysql, "select domain_id, pub_participant from dds_pub_config;") != 0)  //sucess return 0
        {
            //fprintf(stderr, "fail to query dds_config!\n");
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        res = mysql_store_result(&mysql);
        if (res == NULL) {
            mysql_close(&mysql);
            return;
        }
        
        // Get first row
        if ((row = mysql_fetch_row(res)) != NULL) {
            if (row[0] != NULL) domain_id = atoi(row[0]);
            // ✅ Fixed: Copy strings to allocated buffers
            if (row[1] != NULL) {
                strncpy(pub_participant, row[1], sizeof(pub_participant) - 1);
                pub_participant[sizeof(pub_participant) - 1] = '\0';
            }
        }
        
        // Validate participant names
        if (strlen(pub_participant) == 0)
        {
            //fprintf(stderr, "ERROR: Publisher participant name is missing in dds_config\n");
            mysql_free_result(res);
            mysql_close(&mysql);
            return;
        }
        
        mysql_free_result(res);
        res = NULL;
        
        // Build and execute DDS certificate generation command
        snprintf(s, sizeof(s), 
                 "cd /usr/bin/rlh-opendds-publisher-io && ./build_default_dds_certs.sh -d %d --pub-name %s",
                 domain_id, pub_participant);
                 
        exe_shell_cmd(s);   
    }
    
    // ========== DDS Security Certificate Generation ==========
    if (dds_sub == 1) {
        if (mysql_query(&mysql, "select domain_id, sub_participant from dds_sub_config;") != 0)  //sucess return 0
        {
            //fprintf(stderr, "fail to query dds_config!\n");
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        res = mysql_store_result(&mysql);
        if (res == NULL) {
            mysql_close(&mysql);
            return;
        }
        
        // Get first row
        if ((row = mysql_fetch_row(res)) != NULL) {
            if (row[0] != NULL) domain_id = atoi(row[0]);
            // ✅ Fixed: Copy strings to allocated buffers
            if (row[1] != NULL) {
                strncpy(sub_participant, row[1], sizeof(sub_participant) - 1);
                sub_participant[sizeof(sub_participant) - 1] = '\0';
            }
        }
        
        if (strlen(sub_participant) == 0)
        {
            //fprintf(stderr, "ERROR: Subscriber participant name is missing in dds_config\n");
            mysql_free_result(res);
            mysql_close(&mysql);
            return;
        }
        
        mysql_free_result(res);
        res = NULL;
        
        // Build and execute DDS certificate generation command
        snprintf(s, sizeof(s), 
                 "cd /usr/bin/rlh-opendds-subscriber-io && ./build_default_dds_certs.sh -d %d --sub-name %s",
                 domain_id, sub_participant);
                 
        exe_shell_cmd(s);   
    }
    
    // ========== Generate OPCUA Certificates ==========
    if (opcua_client == 1) {
        generate_opcua_client_certificates(&mysql);
    }
    
    if (opcua_server == 1) {
        generate_opcua_server_certificates(&mysql);
    }
    
    mysql_close(&mysql);
} 

/**
 * @brief Upload SSL/TLS certificates to the appropriate system directories.
 *
 * This function reads certificate configuration flags from the MySQL database
 * "smart_db" (table `certificate`) and copies uploaded certificate files from
 * `/var/www/upload/` to their respective application directories.
 *
 * The steps performed are:
 *   - Connects to MySQL using root credentials.
 *   - Queries the `certificate` table for flags indicating which services require certificates:
 *       - http1: Nginx HTTP server
 *       - input1: Output/input module SSL
 *       - dnp1: DNP3 module SSL
 *       - radius1: RADIUS client SSL
 *       - wpa1: WPA supplicant SSL
 *       - mqtt1: MQTT client SSL
 *       - broker1: MQTT broker SSL
 *       - dds_pub1: DDS Publisher SSL
 *       - dds_sub1: DDS Subscriber SSL
 *   - For each enabled service, checks for matching certificate files:
 *       - server.pem for server certificates
 *       - client.pem for client certificates
 *       - ca.pem for CA certificates
 *   - Extracts certificates and keys from PEM files and copies them to respective directories
 *
 * @note Requires root permissions to copy files into system directories.
 * @note Uses `exe_shell_cmd()` to execute system copy commands.
 */
void config_upload_certs(void)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    int        http1 = 0;
    int        input1 = 0;
    int        dnp1 = 0;
    int        radius1 = 0;
    int        wpa1 = 0;
    int        mqtt_pub1 = 0;
    int        mqtt_sub1 = 0;
    int        broker1 = 0;
    int        dds_pub1 = 0;
    int        dds_sub1 = 0;
    int        opcua_client1 = 0;
    int        opcua_server1 = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        return;
    }

    if (mysql_query(&mysql,
            "SELECT http1, input1, dnp1, radius1, wpa1, mqtt_pub1, mqtt_sub1, broker1, "
            "dds_pub1, dds_sub1, opcua_client1, opcua_server1 "
            "FROM certificate;") != 0)   // mysql_query returns 0 on success
    {
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    http1           = (row[0] != NULL) ? atoi(row[0]) : 0;
    input1          = (row[1] != NULL) ? atoi(row[1]) : 0;
    dnp1            = (row[2] != NULL) ? atoi(row[2]) : 0;
    radius1         = (row[3] != NULL) ? atoi(row[3]) : 0;
    wpa1            = (row[4] != NULL) ? atoi(row[4]) : 0;
    mqtt_pub1       = (row[5] != NULL) ? atoi(row[5]) : 0;
    mqtt_sub1       = (row[6] != NULL) ? atoi(row[6]) : 0;
    broker1         = (row[7] != NULL) ? atoi(row[7]) : 0;
    dds_pub1        = (row[8] != NULL) ? atoi(row[8]) : 0;
    dds_sub1        = (row[9] != NULL) ? atoi(row[9]) : 0;
    opcua_client1   = (row[10] != NULL) ? atoi(row[10]) : 0;
    opcua_server1   = (row[11] != NULL) ? atoi(row[11]) : 0;
    
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
    
    // Check if any PEM files exist
    int has_server_pem = 0, has_client_pem = 0, has_ca_pem = 0;
    int has_client_cert_der =0, has_server_cert_der = 0, has_server_key_der = 0, has_client_key_der = 0; 
    
    char check_cmd[256];
    
    snprintf(check_cmd, sizeof(check_cmd), "test -f /var/www/upload/server.pem");
    has_server_pem = (system(check_cmd) == 0);
    
    snprintf(check_cmd, sizeof(check_cmd), "test -f /var/www/upload/client.pem");
    has_client_pem = (system(check_cmd) == 0);
    
    snprintf(check_cmd, sizeof(check_cmd), "test -f /var/www/upload/ca.pem");
    has_ca_pem = (system(check_cmd) == 0);
    
    // Check if ANY client_*.der files exist in /var/www/upload/
    snprintf(check_cmd, sizeof(check_cmd), "ls /var/www/upload/client_*.der 2>/dev/null | head -1 | grep -q .");
    has_client_cert_der = (system(check_cmd) == 0);
    
    snprintf(check_cmd, sizeof(check_cmd), "test -f /var/www/upload/server_cert.der");
    has_server_cert_der = (system(check_cmd) == 0);
    
    snprintf(check_cmd, sizeof(check_cmd), "test -f /var/www/upload/server_key.der");
    has_server_key_der = (system(check_cmd) == 0);
    
    snprintf(check_cmd, sizeof(check_cmd), "test -f /var/www/upload/client_key.der");
    has_client_key_der = (system(check_cmd) == 0);
    
        // Extract certificates and keys from PEM files
    // Handle server.pem
    if (has_server_pem) {
        // Extract certificate from server.pem
        exe_shell_cmd("openssl x509 -in /var/www/upload/server.pem -out /var/www/upload/server.crt 2>/dev/null && echo 'Extracted server certificate' || echo 'No certificate in server.pem'");
        
        // Extract private key from server.pem (handles both RSA and EC)
        exe_shell_cmd("openssl rsa -in /var/www/upload/server.pem -out /var/www/upload/server.key 2>/dev/null || openssl ec -in /var/www/upload/server.pem -out /var/www/upload/server.key 2>/dev/null && echo 'Extracted server key' || echo 'No private key in server.pem'");
        exe_shell_cmd("rm /var/www/upload/server.pem");        
    }
    
    // Handle client.pem
    if (has_client_pem) {
        // Extract certificate from client.pem
        exe_shell_cmd("openssl x509 -in /var/www/upload/client.pem -out /var/www/upload/client.crt 2>/dev/null && echo 'Extracted client certificate' || echo 'No certificate in client.pem'");
        
        // Extract private key from client.pem
        exe_shell_cmd("openssl rsa -in /var/www/upload/client.pem -out /var/www/upload/client.key 2>/dev/null || openssl ec -in /var/www/upload/client.pem -out /var/www/upload/client.key 2>/dev/null && echo 'Extracted client key' || echo 'No private key in client.pem'");
        exe_shell_cmd("rm /var/www/upload/client.pem");         
    }
    
    // Handle ca.pem
    if (has_ca_pem) {
        // Extract certificate from ca.pem
        exe_shell_cmd("openssl x509 -in /var/www/upload/ca.pem -out /var/www/upload/ca.crt 2>/dev/null && echo 'Extracted CA certificate' || echo 'No certificate in ca.pem'");
        
        // Extract private key from ca.pem (if present - CA may not have private key)
        exe_shell_cmd("openssl rsa -in /var/www/upload/ca.pem -out /var/www/upload/ca.key 2>/dev/null || openssl ec -in /var/www/upload/ca.pem -out /var/www/upload/ca.key 2>/dev/null && echo 'Extracted CA key' || echo 'No private key in ca.pem'");
        exe_shell_cmd("rm /var/www/upload/ca.pem"); 
    }
    
    // Handle HTTP server (nginx)
    if (http1 == 1) {
        if (has_server_pem) {
            // Copy extracted server.crt and server.key
            exe_shell_cmd("cp /var/www/upload/server.crt /etc/nginx/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/server.key /etc/nginx/certs/ 2>/dev/null");
        } else {
            // Fallback to original behavior
            exe_shell_cmd("cp /var/www/upload/server.* /etc/nginx/certs/ 2>/dev/null");
        }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/nginx/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/nginx/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/nginx/certs/ 2>/dev/null");
        }
    }
    
    // Handle Input/Output module
    if (input1 == 1) {
        if (has_client_pem) {
            // Client certificates for input
            exe_shell_cmd("cp /var/www/upload/client.crt /etc/ssl/input/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/client.key /etc/ssl/input/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/client.* /etc/ssl/input/certs/ 2>/dev/null");
        }
        
        if (has_server_pem) {
            // Server certificates for output
            exe_shell_cmd("cp /var/www/upload/server.crt /etc/ssl/output/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/server.key /etc/ssl/output/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/server.* /etc/ssl/output/certs/ 2>/dev/null");
        }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/input/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/output/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/input/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/output/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/input/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/output/certs/ 2>/dev/null");
        }
    }
    
    // Handle DNP3 module
    if (dnp1 == 1) {
        if (has_server_pem) {
            exe_shell_cmd("cp /var/www/upload/server.crt /etc/ssl/dnp/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/server.key /etc/ssl/dnp/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/server.* /etc/ssl/dnp/certs/ 2>/dev/null");
        }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/dnp/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/dnp/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/dnp/certs/ 2>/dev/null");
        }
    }
    
    // Handle RADIUS module
    if (radius1 == 1) {
        if (has_client_pem) {
            exe_shell_cmd("cp /var/www/upload/client.crt /etc/ssl/radius/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/client.key /etc/ssl/radius/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/client.* /etc/ssl/radius/certs/ 2>/dev/null");
        }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/radius/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/radius/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/radius/certs/ 2>/dev/null");
        }
    }
    
    // Handle WPA supplicant
    if (wpa1 == 1) {
        if (has_client_pem) {
            exe_shell_cmd("cp /var/www/upload/client.crt /etc/ssl/supplicant/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/client.key /etc/ssl/supplicant/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/client.* /etc/ssl/supplicant/certs/ 2>/dev/null");
        }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/supplicant/certs/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/supplicant/certs/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/supplicant/certs/ 2>/dev/null");
        }
    }
    
    // Handle MQTT client
    if (mqtt_pub1 == 1) {
        // if (has_client_pem) {
        //     //exe_shell_cmd("cp /var/www/upload/client.crt /etc/ssl/mqtt/certs/pub/ 2>/dev/null");
        //     //exe_shell_cmd("cp /var/www/upload/client.key /etc/ssl/mqtt/certs/pub/ 2>/dev/null");
        // } else {
        //     exe_shell_cmd("cp /var/www/upload/client.* /etc/ssl/mqtt/certs/pub/ 2>/dev/null");
        // }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/mqtt/certs/pub/ 2>/dev/null");
            // exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/mqtt/certs/pub/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/mqtt/certs/pub/ 2>/dev/null");
        }
        config_mqtt_publisher();
    }
    
    // Handle MQTT client
    if (mqtt_sub1 == 1) {
        // if (has_client_pem) {
        //     exe_shell_cmd("cp /var/www/upload/client.crt /etc/ssl/mqtt/certs/sub/ 2>/dev/null");
        //     exe_shell_cmd("cp /var/www/upload/client.key /etc/ssl/mqtt/certs/sub/ 2>/dev/null");
        // } else {
        //     exe_shell_cmd("cp /var/www/upload/client.* /etc/ssl/mqtt/certs/sub/ 2>/dev/null");
        // }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/mqtt/certs/sub/ 2>/dev/null");
            //exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/mqtt/certs/sub/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/mqtt/certs/sub/ 2>/dev/null");
        }
        config_mqtt_subscriber();
    }
    
    // Handle MQTT broker
    if (broker1 == 1) {
        if (has_server_pem) {
            exe_shell_cmd("cp /var/www/upload/server.crt /etc/ssl/mqtt/certs/broker/broker-server.crt 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/server.key /etc/ssl/mqtt/certs/broker/broker-server.key 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/server.crt /etc/ssl/mqtt/certs/broker/broker-server.crt 2>/dev/null");
        }
        
        if (has_ca_pem) {
            exe_shell_cmd("cp /var/www/upload/ca.crt /etc/ssl/mqtt/certs/broker/ 2>/dev/null");
            exe_shell_cmd("cp /var/www/upload/ca.key /etc/ssl/mqtt/certs/broker/ 2>/dev/null");
        } else {
            exe_shell_cmd("cp /var/www/upload/ca.* /etc/ssl/mqtt/certs/broker/ 2>/dev/null");
        }
        config_mqtt_broker();
    }
    
    // Handle DDS Publisher certificates (specific files)
    if (dds_pub1 == 1) {
        exe_shell_cmd("cp /var/www/upload/*.*  /etc/ssl/dds/certs/pub/ 2>/dev/null");
        exe_shell_cmd("rm -f /var/www/upload/*.* 2>/dev/null");
        config_dds_pub();
    }
    
    // Handle DDS subscriber certificates (specific files)
    if (dds_sub1 == 1) {
        exe_shell_cmd("cp /var/www/upload/*.*  /etc/ssl/dds/certs/sub/ 2>/dev/null");
        exe_shell_cmd("rm -f /var/www/upload/*.* 2>/dev/null");
        config_dds_sub();
    }
    
    // ========== Handle OPCUA Server Certificates ==========
    if (opcua_server1 == 1) {
        // Create OPCUA directories if they don't exist
        exe_shell_cmd("mkdir -p /etc/ssl/opcua/certs/server");
        exe_shell_cmd("mkdir -p /etc/ssl/opcua/certs/server/trustlist/");
        
        // Check and copy server_cert.der
        if (has_server_cert_der) {
            exe_shell_cmd("cp /var/www/upload/server_cert.der /etc/ssl/opcua/certs/server/server_cert.der 2>/dev/null");
            exe_shell_cmd("chmod 644 /etc/ssl/opcua/certs/server/server_cert.der 2>/dev/null");
            exe_shell_cmd("rm -f /var/www/upload/server_cert.der 2>/dev/null");
        } 
        
        // Check and copy server_key.der
        if (has_server_key_der) {
            exe_shell_cmd("cp /var/www/upload/server_key.der /etc/ssl/opcua/certs/server/server_key.der 2>/dev/null");
            exe_shell_cmd("chmod 600 /etc/ssl/opcua/certs/server/server_key.der 2>/dev/null");
            exe_shell_cmd("rm -f /var/www/upload/server_key.der 2>/dev/null");
        }
        
        // ========== LIMITATIONS FOR EMBEDDED PLATFORM ==========
        // Define maximum number of client certificates allowed
        #define MAX_CLIENT_CERTS 20  // Adjust based on embedded platform storage
        
        // Check current number of client certificates in trustlist
        int current_count = 0;
        snprintf(check_cmd, sizeof(check_cmd), 
                 "ls /etc/ssl/opcua/certs/server/trustlist/client_*.der 2>/dev/null | wc -l");
        FILE *fp = popen(check_cmd, "r");
        if (fp != NULL) {
            char buffer[32];
            if (fgets(buffer, sizeof(buffer), fp) != NULL) {
                current_count = atoi(buffer);
            }
            pclose(fp);
        }
        
        // Check how many new client certificates are in upload directory
        int upload_count = 0;
        snprintf(check_cmd, sizeof(check_cmd), 
                 "ls /var/www/upload/client_*.der 2>/dev/null | wc -l");
        fp = popen(check_cmd, "r");
        if (fp != NULL) {
            char buffer[32];
            if (fgets(buffer, sizeof(buffer), fp) != NULL) {
                upload_count = atoi(buffer);
            }
            pclose(fp);
        }
        
        // Calculate if we can accept new certificates
        int total_after_upload = current_count + upload_count;
        int can_accept = (total_after_upload <= MAX_CLIENT_CERTS);
        
        // Handle multiple client_*.der files for trustlist with limitations
        if (has_client_cert_der) {
            if (can_accept) {
                // Copy all client_*.der files to trustlist directory
                exe_shell_cmd(
                    "echo 'Processing OPCUA client certificates...' && "
                    "count=0 && "
                    "for file in /var/www/upload/client_*.der; do "
                    "if [ -f \"$file\" ]; then "
                    "filename=$(basename \"$file\"); "
                    "cp \"$file\" /etc/ssl/opcua/certs/server/trustlist/ 2>/dev/null && "
                    "chmod 666 /etc/ssl/opcua/certs/server/trustlist/\"$filename\" 2>/dev/null && "
                    "rm -f \"$file\" 2>/dev/null && "
                    "count=$((count+1)) && "
                    "echo \"Moved $filename to OPCUA trustlist ($count/$upload_count)\"; "
                    "fi; "
                    "done"
                );
            } else {
                // Too many certificates - reject upload and clean up
                int available_slots = MAX_CLIENT_CERTS - current_count;
                exe_shell_cmd(
                    "rm -f /var/www/upload/client_*.der 2>/dev/null"
                );
            }
        }
        config_opcua_server();
    }
    
    // ========== Handle OPCUA client Certificates ==========
    if (opcua_client1 == 1) {
        // Create OPCUA directory if it doesn't exist
        exe_shell_cmd("mkdir -p /etc/ssl/opcua/certs/client/");
        
        // Check and copy client_cert.der
        if (has_client_cert_der) {
            exe_shell_cmd("cp /var/www/upload/client_cert.der /etc/ssl/opcua/certs/client/client_cert.der 2>/dev/null");
            exe_shell_cmd("rm -f /var/www/upload/client_cert.der 2>/dev/null");
        } 
        
        // Check and copy client_key.der
        if (has_client_key_der) {
            exe_shell_cmd("cp /var/www/upload/client_key.der /etc/ssl/opcua/certs/client/client_key.der 2>/dev/null");
            exe_shell_cmd("rm -f /var/www/upload/client_key.der 2>/dev/null");
        } 
        
        // Check and copy server_cert.der
        if (has_server_cert_der) {
            exe_shell_cmd("cp /var/www/upload/server_cert.der /etc/ssl/opcua/certs/client/trustlist/server_cert.der 2>/dev/null");
            exe_shell_cmd("rm -f /var/www/upload/server_cert.der 2>/dev/null");
        } 
        config_opcua_client();
    }
    
    // Clean up extracted certificate and key files
    if (has_server_pem || has_client_pem || has_ca_pem) {
        exe_shell_cmd("rm -f /var/www/upload/server.crt /var/www/upload/server.key "
                      "/var/www/upload/client.crt /var/www/upload/client.key "
                      "/var/www/upload/ca.crt /var/www/upload/ca.key 2>/dev/null");
    }
}


/**
 * @brief Delete SSL/TLS certificates from system directories based on database flags.
 *
 * This function reads deletion flags from the `certificate` table in the MySQL database
 * `smart_db` and removes certificate files from the corresponding service directories
 * if the flags are set. Each flag corresponds to a service:
 *
 *   - http2: Nginx HTTP server certificates (`/etc/nginx/certs/`)
 *   - input2: Output/input module certificates (`/etc/ssl/output/certs/`)
 *   - dnp2: DNP3 module certificates (`/etc/ssl/dnpt/certs/`)
 *   - radius2: RADIUS client certificates (`/etc/ssl/radius/certs/`)
 *   - wpa2: WPA supplicant certificates (`/etc/ssl/supplicant/certs/`)
 *   - mqtt2: MQTT client certificate (`/etc/ssl/mqtt/certs/client.crt`)
 *   - broker2: MQTT broker certificate (`/etc/ssl/mqtt/certs/broker-server.crt`)
 *
 * Steps performed:
 *   1. Connects to MySQL using root credentials.
 *   2. Queries the `certificate` table for deletion flags.
 *   3. Reads each flag and converts it to an integer (0 = do not delete, 1 = delete).
 *   4. Closes the MySQL connection.
 *   5. Executes shell commands to remove the certificates for the enabled flags.
 *
 * @note Requires root privileges to delete files from system directories.
 * @note Uses `exe_shell_cmd()` to perform the deletion.
 */
void config_delete_certs(void)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    char       s[250];
    int        http2 = 0;
    int        input2 = 0;
    int        dnp2 = 0;
    int        radius2 = 0;
    int        wpa2 = 0;
    int        mqtt_pub2 = 0;
    int        mqtt_sub2 = 0;
    int        broker2 = 0;
    int        dds_pub2 = 0;
    int        dds_sub2 = 0;
    int        opcua_client2 = 0;
    int        opcua_server2 = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }

    if (mysql_query(&mysql,
            "SELECT http2, input2, dnp2, radius2, wpa2, mqtt_pub2, mqtt_sub2, broker2, "
            "dds_pub2, dds_sub2, opcua_client2, opcua_server2 "
            "FROM certificate;") != 0)   // mysql_query returns 0 on success
    {
        mysql_close(&mysql);
        return;
    }
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    
    http2           = (row[0] != NULL) ? atoi(row[0]) : 0;
    input2          = (row[1] != NULL) ? atoi(row[1]) : 0;
    dnp2            = (row[2] != NULL) ? atoi(row[2]) : 0;
    radius2         = (row[3] != NULL) ? atoi(row[3]) : 0;
    wpa2            = (row[4] != NULL) ? atoi(row[4]) : 0;
    mqtt_pub2       = (row[5] != NULL) ? atoi(row[5]) : 0;
    mqtt_sub2       = (row[6] != NULL) ? atoi(row[6]) : 0;
    broker2         = (row[7] != NULL) ? atoi(row[7]) : 0;
    dds_pub2        = (row[8] != NULL) ? atoi(row[8]) : 0;
    dds_sub2        = (row[9] != NULL) ? atoi(row[9]) : 0;
    opcua_client2   = (row[10] != NULL) ? atoi(row[10]) : 0;
    opcua_server2   = (row[11] != NULL) ? atoi(row[11]) : 0;
    
    mysql_free_result(res);
    mysql_close(&mysql);  //close mysql connection
    
    if (http2 == 1) {
        exe_shell_cmd("rm -f /etc/nginx/certs/*.*");   
    }
    
    if (input2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/input/certs/*.*");  
        exe_shell_cmd("rm -f /etc/ssl/output/certs/*.*");        
    }
    
    if (dnp2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/dnp/certs/*.*");    
    }
    
    if (radius2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/radius/certs/*.*");    
    }
    
    if (wpa2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/supplicant/certs/*.*");    
    }
    
    if (mqtt_pub2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/mqtt/certs/pub/*.*");    
    }
    
    if (mqtt_sub2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/mqtt/certs/sub/*.*");    
    }
    
    if (broker2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/mqtt/certs/broker/*.*");    
    }
    
    if (dds_pub2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/dds/certs/pub/*.*");    
    }
    
    if (dds_sub2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/dds/certs/sub/*.*");    
    }
    
    if (opcua_client2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/opcua/certs/client/*.*"); 
        exe_shell_cmd("rm -f /etc/ssl/opcua/certs/client/trustlist/*");         
    }
    
    if (opcua_server2 == 1) {
        exe_shell_cmd("rm -f /etc/ssl/opcua/certs/server/*.*"); 
        exe_shell_cmd("rm -f /etc/ssl/opcua/certs/server/trustlist/*");        
    }
}  

/**
 * @brief Restore the system database to its factory default state.
 *
 * This function applies a predefined SQL script (`/etc/smart_db.sql`) to reset
 * the `smart_db` MySQL database to its original factory settings. After applying
 * the SQL script, the system is rebooted to ensure all settings take effect.
 *
 * Steps performed:
 *   1. Connects to the MySQL database `smart_db` using root credentials.
 *   2. Clears the `email_cnf` table to prevent potential conflicts during import.
 *   3. Closes the MySQL connection.
 *   4. Executes a shell command to import the SQL file into `smart_db`.
 *   5. Forces a system reboot to apply the restored settings.
 *
 * @note The SQL file `/etc/smart_db.sql` must exist on the system.
 * @note Requires root privileges for MySQL import and system reboot.
 * @note Uses `exe_shell_cmd()` to run shell commands for SQL import and reboot.
 */
void restore_factory_settings(void)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row; 
    //if (access("/etc/smart_db.sql", F_OK) == 0) { // F_OK checks for existence  ==0 exist    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return;
    }
    mysql_query(&mysql, "DELETE FROM email_cnf;"); // Ensure deletion of all entries in email_cnf to prevent the script from hanging during the source operation.
    mysql_close(&mysql);
    exe_shell_cmd("mysql -uroot -prlh@admin smart_db < /etc/smart_db.sql");
    exe_shell_cmd("reboot --force");
}

/**
 * @brief Apply system settings by uploading a SQL database file.
 *
 * This function checks for the existence of the file `/var/www/upload/smart_db.sql`.
 * If the file exists, it will:
 *   1. Connect to the MySQL database `smart_db`.
 *   2. Clear the `email_cnf` table to avoid conflicts during import.
 *   3. Close the MySQL connection.
 *   4. Execute a shell command to import the SQL file into the `smart_db` database.
 *   5. Remove the uploaded SQL file to prevent re-imports.
 *   6. Force a system reboot to apply the new settings.
 *
 * @note Requires root privileges to execute MySQL import and system reboot.
 * @note The MySQL `source` command cannot be run via `mysql_query()`, so a shell command is used.
 */
void settings_by_upload(void)
{
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;    
    
    if (access("/var/www/upload/smart_db.sql", F_OK) == 0) { // F_OK checks for existence  ==0 exist
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            mysql_close(&mysql);
            return;
        }
        mysql_query(&mysql, "DELETE FROM email_cnf;"); // Ensure deletion of all entries in email_cnf to prevent the script from hanging during the source operation.
        mysql_close(&mysql);
        // The source command is a MySQL client command, not a SQL query, and is not recognized by mysql_query.
        exe_shell_cmd("mysql -u root -prlh@admin smart_db < /var/www/upload/smart_db.sql");
        exe_shell_cmd("rm /var/www/upload/smart_db.sql"); 
        exe_shell_cmd("reboot --force");        
    }
}

/**
 * @brief Continuously monitors MySQL tables and repairs any crashed tables.
 *
 * This function runs as a dedicated thread and performs the following steps
 * indefinitely, with a 1-hour delay between each cycle:
 *
 * Steps:
 *   1. Connects to the MySQL database `smart_db` using root credentials.
 *   2. Retrieves all table names using `SHOW TABLES`.
 *   3. For each table, executes `CHECK TABLE` to verify its integrity.
 *   4. Prints the check results, including any warnings or errors.
 *   5. If a table reports an error or is marked as "crashed", executes
 *      `REPAIR TABLE` to attempt recovery.
 *   6. Prints the results of the repair attempt.
 *   7. Closes the MySQL connection.
 *
 * Additional Details:
 *   - Any connection or query failure results in waiting 1 hour before retrying.
 *   - Uses `mysql_real_connect`, `mysql_query`, `mysql_store_result`, and
 *     `mysql_fetch_row` from the MySQL C API.
 *   - Prints detailed messages to `stdout`/`stderr` for logging.
 *
 * @note Requires MySQL root privileges to perform table checks and repairs.
 * @note Intended to run as a background monitoring thread.
 * @note Uses blocking sleep for 1 hour (`sleep(3600)`) between checks.
 */
void thread_check_database_table_crash(void) {
    while (true) {
        MYSQL mysql;
        MYSQL_RES* res;
        MYSQL_ROW row;

        mysql_init(&mysql);
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
            std::cerr << "mysql_real_connect() failed: " << mysql_error(&mysql) << std::endl;
            sleep(3600);  // Wait 1 hour before next retry
            continue;
        }

        if (mysql_query(&mysql, "SHOW TABLES")) {
            std::cerr << "SHOW TABLES failed: " << mysql_error(&mysql) << std::endl;
            mysql_close(&mysql);
            sleep(3600);
            continue;
        }

        res = mysql_store_result(&mysql);
        if (!res) {
            std::cerr << "mysql_store_result() failed: " << mysql_error(&mysql) << std::endl;
            mysql_close(&mysql);
            sleep(3600);
            continue;
        }

        while ((row = mysql_fetch_row(res))) {
            std::string table_name = row[0];
            std::string check_query = "CHECK TABLE `" + table_name + "`";

            if (mysql_query(&mysql, check_query.c_str())) {
                std::cerr << "CHECK TABLE failed for " << table_name << ": " << mysql_error(&mysql) << std::endl;
                continue;
            }

            MYSQL_RES* check_res = mysql_store_result(&mysql);
            if (!check_res) {
                std::cerr << "mysql_store_result() failed: " << mysql_error(&mysql) << std::endl;
                continue;
            }

            std::cout << "Checking table: " << table_name << std::endl;

            MYSQL_ROW check_row;
            bool needs_repair = false;

            while ((check_row = mysql_fetch_row(check_res))) {
                std::string msg_type = check_row[2] ? check_row[2] : "";
                std::string msg_text = check_row[3] ? check_row[3] : "";

                std::cout << "  Result: " << msg_type << " - " << msg_text << std::endl;

                if (msg_type == "error" || msg_text.find("crashed") != std::string::npos) {
                    needs_repair = true;
                }
            }

            mysql_free_result(check_res);

            // Run REPAIR TABLE if needed
            if (needs_repair) {
                std::string repair_query = "REPAIR TABLE `" + table_name + "`";
                std::cout << "⚠️ Attempting repair on table: " << table_name << std::endl;

                if (mysql_query(&mysql, repair_query.c_str())) {
                    std::cerr << "REPAIR TABLE failed for " << table_name << ": " << mysql_error(&mysql) << std::endl;
                } else {
                    MYSQL_RES* repair_res = mysql_store_result(&mysql);
                    if (repair_res) {
                        while ((row = mysql_fetch_row(repair_res))) {
                            std::cout << "  Repair Result: " << row[2] << " - " << row[3] << std::endl;
                        }
                        mysql_free_result(repair_res);
                    }
                }
            }
        }

        mysql_free_result(res);
        mysql_close(&mysql);

        // Wait 1 hour before next check
        sleep(3600);
    }
}

/**
 * @brief Monitor the MySQL 'updated' table and apply system configuration changes.
 *
 * This function runs as a dedicated monitoring thread that continuously polls
 * the `updated` table in the `smart_db` MySQL database to detect pending configuration
 * updates. When an update flag is set, it executes the corresponding configuration
 * function, then resets the flag in the database to indicate completion.
 *
 * The monitored flags include:
 *   - network_eth0, network_eth1: Reconfigure Ethernet interfaces when cable is plugged in.
 *   - web: Restart/configure HTTP server.
 *   - snmp, trap: Configure SNMP and trap settings.
 *   - ntp: Configure NTP synchronization.
 *   - email_cnf: Apply email settings.
 *   - modbus, dnp: Configure industrial protocols.
 *   - cert_self, cert_upload, cert_delete: Manage self-signed and uploaded certificates.
 *   - hostname: Update system hostname.
 *   - restore_factory: Restore factory settings.
 *   - set_file: Apply uploaded settings via SQL file.
 *   - trap_receiver: Configure trap receiver.
 *   - mqtt_broker, mqtt_sub: Configure MQTT broker and subscriber.
 *
 * Additional behaviors:
 *   - Detects Ethernet cable plug/unplug events and reconfigures networks dynamically.
 *   - Executes each configuration function only if the corresponding flag is set.
 *   - Uses MySQL C API for querying and updating the `updated` table.
 *   - Sleeps for 3 seconds between polling cycles to reduce load.
 *
 * @note This function runs indefinitely in a loop and should be executed as a dedicated thread.
 * @note Requires MySQL access with sufficient privileges.
 * @note Some functions (e.g., certificate handling, hostname) may execute system commands
 *       that require root permissions.
 */
/************************* 
        network_eth0: 0   -- [ 0]
                 web: 0   -- [ 1]
                snmp: 0   -- [ 2]
                trap: 0   -- [ 3]
                 ntp: 0   -- [ 4]
           email_cnf: 0   -- [ 5]
               email: 0   -- [ 6]
              modbus: 0   -- [ 7]
                 dnp: 0   -- [ 8]
               input: 1   -- [ 9]
              output: 1   -- [10]
              pair_i: 1   -- [11]
              pair_o: 0   -- [12]
             pair_io: 1   -- [13]
              status: 1   -- [14]
     database_backup: 0   -- [15]
           cert_self: 1   -- [16]
         cert_upload: 0   -- [17]
         cert_delete: 0   -- [18]
        network_eth1: 0   -- [19]
            hostname: 0   -- [20]
     restore_factory: 0   -- [21]
            set_file: 0   -- [22]
       trap_receiver: 0   -- [23]
         mqtt_broker: 0   -- [24]
            mqtt_pub: 0   -- [25]
            mqtt_sub: 0   -- [26]
             dds_pub: 0   -- [27]
             dds_sub: 0   -- [28]
        opcua_client: 0   -- [29]
        opcua_server: 0   -- [30] 
***************/        
void thread_mysql_monitor(void) {
    MYSQL      mysql;
    MYSQL_RES  *res;
    MYSQL_ROW  row;
    char       s[100];
    
    int        port0_pre_state = 1;
    int        port0_cur_state = 1;
    int        port1_pre_state = 1;
    int        port1_cur_state = 1;
    
    exe_shell_cmd("rm -rf /usr/local/update/*");
    exe_shell_cmd("usermod -aG systemd-journal www-data");
    exe_shell_cmd("rm -rf /var/www/upload/*");
    
    config_network_eth0(0);
    config_network_eth1(0);
    config_ntp();
    config_httpd();
    config_snmp_trap();
    config_trap_receiver();
    config_email();
    config_mqtt_broker();
    config_mqtt_publisher();
    config_mqtt_subscriber();
    config_dds_pub();
    config_dds_sub();
    config_opcua_client();
    config_opcua_server();
    config_modbus();
    config_dnp();
    config_hostname();
    
    while (1)
    {
        // The following code handles a cable change event, transitioning from unplugged to plugged, 
        // and reconfigures the network accordingly. 
        //#if 0
        if (is_cable_plugged_in("eth0")) 
        {
            port0_cur_state = 1; 
            if (port0_pre_state != port0_cur_state) 
            {
                config_network_eth0(0);  
                port0_pre_state =  port0_cur_state;             
            }            
        }
        else 
        {
            port0_pre_state = 0;           
        }
        //#endif
        
        if (is_cable_plugged_in("eth1")) 
        {
            port1_cur_state = 1;  
            if (port1_pre_state != port1_cur_state) 
            {
                config_network_eth1(0);  
                port1_pre_state =  port1_cur_state;             
            }
        }
        else 
        {
            port1_pre_state = 0;            
        }
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)) {
            sleep(3);
            continue;
        }
        if (mysql_query(&mysql, "SELECT * FROM updated;") == 0)  //sucess return 0
        {
            res = mysql_store_result(&mysql);
            if (res != NULL)
            {
                row = mysql_fetch_row(res);
                if (row[0] != NULL) { //network eth0
                    if (atoi(row[0]) == 1) { //network
                        if (config_network_eth0(1)) //Return true if the network configuration is complete; otherwise, continue waiting.
                        {
                            mysql_query(&mysql,"UPDATE updated SET network_eth0=0;");
                            mysql_query(&mysql,"update updated set web=1;"); 
                        }
                    }
                }
                
                if (row[1] != NULL) { 
                    if (atoi(row[1]) == 1) { //httpd
                        if (mysql_query(&mysql,"UPDATE updated SET web=0;") == 0) { //sucess return 0
                            config_httpd();
                        }
                    }
                }
                
                if (row[2] != NULL) { 
                    if (atoi(row[2]) == 1) {  //snmp
                        if (mysql_query(&mysql,"UPDATE updated SET snmp=0;") == 0) { //sucess return 0
                            config_snmp_trap();
                        }
                    }
                }
                
                if (row[3] != NULL) { 
                    if (atoi(row[3]) == 1) { //trap
                        if (mysql_query(&mysql,"UPDATE updated SET trap=0;") == 0) { //sucess return 0
                            config_snmp_trap();
                        }
                    }
                }
                
                if (row[4] != NULL) { 
                    if (atoi(row[4]) == 1) { //ntp
                        if (mysql_query(&mysql,"UPDATE updated SET ntp=0;") == 0) { //sucess return 0
                            config_ntp();
                        }
                    }
                }
                
                if (row[5] != NULL) { 
                    if (atoi(row[5]) == 1) { //email config
                        if (mysql_query(&mysql,"UPDATE updated SET email_cnf=0;") == 0) { //sucess return 0
                            config_email();
                        }
                    }
                }
                
                if (row[7] != NULL) { 
                    if (atoi(row[7]) == 1) { //modbus config
                        if (mysql_query(&mysql,"UPDATE updated SET modbus=0;") == 0) { //sucess return 0
                            config_modbus();
                        }
                    }
                }
                
                if (row[8] != NULL) { 
                    if (atoi(row[8]) == 1) { //DNP config
                        if (mysql_query(&mysql,"UPDATE updated SET dnp=0;") == 0) { //sucess return 0
                            config_dnp();
                        }
                    }
                }
                
                // if (row[13] != NULL) { 
                //     if (atoi(row[13]) == 1) { //paring config
                //         if (mysql_query(&mysql,"UPDATE updated SET pair_io=0;") == 0) { //sucess return 0
                //             if (config_pairing()) {
                //                 exe_shell_cmd("systemctl restart rlh-pairing-io.service");
                //             }
                //         }
                //     }
                // }
                
                if (row[16] != NULL) {  //cert_self
                    if (atoi(row[16]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET cert_self=0;") == 0) { //sucess return 0
                            //Release Control of the Interface from wpa_supplicant, before killing it.
                            //This way, the interface will stay up even after wpa_supplicant is killed.
                            config_self_certs();
                        }
                    }
                } 

                if (row[17] != NULL) {  //cert_upload
                    if (atoi(row[17]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET cert_upload=0;") == 0) { //sucess return 0
                            //Release Control of the Interface from wpa_supplicant, before killing it.
                            //This way, the interface will stay up even after wpa_supplicant is killed.
                            config_upload_certs();
                        }
                    }
                }  

                if (row[18] != NULL) {  //cert_delete
                    if (atoi(row[18]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET cert_delete=0;") == 0) { //sucess return 0
                            //Release Control of the Interface from wpa_supplicant, before killing it.
                            //This way, the interface will stay up even after wpa_supplicant is killed.
                            config_delete_certs();
                        }
                    }
                } 

                if (row[19] != NULL) { 
                    if (atoi(row[19]) == 1) { //network for eth1 port
                        if (config_network_eth1(1)) //Return true if the network configuration is complete; otherwise, continue waiting.
                        {
                            mysql_query(&mysql,"UPDATE updated SET network_eth1=0;");
                            mysql_query(&mysql,"update updated set web=1;"); 
                        }
                    }
                } 

                if (row[20] != NULL) { 
                    if (atoi(row[20]) == 1) { //hostname
                        if (mysql_query(&mysql,"UPDATE updated SET hostname=0;") == 0) { //sucess return 0
                            config_hostname();
                        }
                    }
                } 
                
                if (row[21] != NULL) {  //restore factory settings
                    if (atoi(row[21]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET restore_factory=0") == 0) { //sucess return 0
                            restore_factory_settings();
                        }
                    }
                }
                
                if (row[22] != NULL) {  //restore settings by a upload file
                    if (atoi(row[22]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET set_file=0") == 0) { //sucess return 0
                            settings_by_upload();
                        }
                    }
                }
                
                if (row[23] != NULL) {  //trap receiver
                    if (atoi(row[23]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET trap_receiver=0") == 0) { //sucess return 0
                            config_trap_receiver();
                        }
                    }
                }
                
                if (row[24] != NULL) {  //MQTT broker
                    if (strcmp(row[24], "1") == 0) { 
                        if (mysql_query(&mysql,"UPDATE updated SET mqtt_broker=0") == 0) { //sucess return 0
                            config_mqtt_broker();
                        }
                    }
                }
                
                if (row[25] != NULL) {  //MQTT PUB
                    if (atoi(row[25]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET mqtt_pub=0") == 0) { //sucess return 0
                            config_mqtt_publisher();
                        }
                    }
                }
                
                if (row[26] != NULL) {  //MQTT SUB
                    if (atoi(row[26]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET mqtt_sub=0") == 0) { //sucess return 0
                            config_mqtt_subscriber();
                        }
                    }
                }
                
                if (row[27] != NULL) {  //DDS PUB
                    if (atoi(row[27]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET dds_pub=0") == 0) { //sucess return 0
                            config_dds_pub();
                        }
                    }
                }
                
                if (row[28] != NULL) {  //DDS SUB
                    if (atoi(row[28]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET dds_sub=0") == 0) { //sucess return 0
                            config_dds_sub();
                        }
                    }
                }
                
                if (row[29] != NULL) {  //OPCUA CLIENT
                    if (atoi(row[29]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET opcua_client=0") == 0) { //sucess return 0
                            config_opcua_client();
                        }
                    }
                }
                
                if (row[30] != NULL) {  //DDS SUB
                    if (atoi(row[30]) == 1) { 
                        if (mysql_query(&mysql,"UPDATE updated SET opcua_server=0") == 0) { //sucess return 0
                            config_opcua_server();
                        }
                    }
                }
            } 
            mysql_free_result(res);
        }
        mysql_close(&mysql);
        sleep(3);
    }
}

/**
 * @brief Monitor the hardware reset button and trigger a factory reset.
 *
 * This function runs as a dedicated thread that continuously polls the GPIO
 * input connected to the reset button. It detects long-press events and
 * sets a flag in the database to initiate a factory reset.
 *
 * Behavior:
 *   1. Reads the GPIO level of the reset button (active LOW).
 *   2. If the button is pressed and held for at least 3 seconds:
 *        - Connects to the MySQL `smart_db` database.
 *        - Sets the `restore_factory` flag in the `updated` table to `1`.
 *        - Closes the MySQL connection.
 *   3. If the button is released before 3 seconds, the press is ignored.
 *   4. Checks the button state every 100 ms using `usleep`.
 *
 * Variables:
 *   - `press_start_time`: Timestamp when button was first pressed.
 *   - `is_pressed`: Tracks whether the button is currently considered pressed.
 *
 * @note Active LOW button is assumed (pressed = '0', released = '1').
 * @note Requires MySQL access with sufficient privileges to update the `updated` table.
 * @note Intended to run as a continuous background monitoring thread.
 */
void thread_check_rreset_button(void)
{
    static time_t press_start_time = 0;
    static bool is_pressed = false;

    while (1)
    {
        char clevel = '1';
        time_t now = time(NULL);
        int ret;
        const char *gpio_in_s[] = { RESET_DEFAULT_S };

        // Read current GPIO input level
        ret = gpio_get_level(gpio_in_s[0], &clevel);
        if (ret < 0)
        {
            sleep(1);
            continue;
        }

        if (clevel == '0')  // Button pressed (active LOW)
        {
            if (!is_pressed)
            {
                // Record time when button first pressed
                press_start_time = now;
                is_pressed = true;
            }
            else if (difftime(now, press_start_time) >= 3.0)
            {
                // Held LOW for at least 3 seconds → factory reset
                MYSQL mysql;
                mysql_init(&mysql);  //Before connect mysql, initialize the handler first
                if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)) {
                    return;
                }
                mysql_query(&mysql,"UPDATE updated SET restore_factory=1");
                mysql_close(&mysql);
                
                is_pressed = false;  // Prevent repeated triggers
            }
        }
        else  // Button released (HIGH)
        {
            // Reset if released before 3 seconds
            is_pressed = false;
        }

        // Check every 100 ms
        usleep(100 * 1000);
    }
}

/**
 * @brief Blink the application LED at a fixed interval.
 *
 * This function runs as a dedicated thread to toggle the state of the application LED.
 * It initializes the LED state and then continuously blinks it at a 500 ms interval.
 *
 * Behavior:
 *   1. Waits 5 seconds on startup before starting the blink loop.
 *   2. Toggles the GPIO output connected to the LED every 500 ms.
 *   3. Runs indefinitely in a loop.
 *
 * Variables:
 *   - `gpio_out_s[0]`: GPIO pin assigned to the application LED (`APP_LED_S`).
 *   - `state`: Current ON/OFF state of the LED, toggled on each loop iteration.
 *
 * @note Uses `gpio_set_level()` to control the LED.
 * @note Intended to run as a continuous background monitoring thread.
 */
void thread_app_led_blink(void)
{
    const char *gpio_out_s[] = { APP_LED_S };
    bool state = false;
    
    sleep (3);
    while (1)
    {
        gpio_set_level(gpio_out_s[0], state);
        state = !state;
        usleep(500000); // 500 ms
        
    }
}

/**
 * @brief Main entry point of the application.
 *
 * This function initializes and starts the primary system monitoring threads:
 *   - `thread_mysql_monitor`: Monitors the `updated` table in MySQL and applies configuration changes.
 *   - `thread_check_database_table_crash`: Checks all MySQL tables for corruption and repairs crashed tables.
 *   - `thread_check_rreset_button`: Monitors the hardware reset button to trigger a factory reset.
 *   - `thread_app_led_blink`: Blinks the application LED as a status indicator.
 *
 * The main thread waits for all spawned threads to complete using `join()`, 
 * effectively keeping the application running indefinitely.
 *
 * Behavior:
 *   1. Creates and starts four threads for monitoring and background tasks.
 *   2. Joins all threads to ensure the main function does not exit.
 *   3. Runs continuously, performing monitoring, LED blinking, and database repair tasks.
 *
 * @note Each thread runs independently in an infinite loop.
 * @note Requires root privileges for GPIO access and MySQL operations.
 * @note Designed for an embedded or system daemon environment where continuous operation is expected.
 */
int main() {
    std::thread t1(thread_mysql_monitor);
    std::thread t2(thread_check_database_table_crash);
    std::thread t3(thread_check_rreset_button);
    std::thread t4(thread_app_led_blink);
    t1.join();  
    t2.join();
    t3.join(); 
    t4.join();     
    return 0;
}

