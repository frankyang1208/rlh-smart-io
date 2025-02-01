#include <net-snmp/net-snmp-config.h>
#include <net-snmp/net-snmp-includes.h>

//#include <net-snmp/types.h>
//#include <net-snmp/output_api.h>

//#include <net-snmp/library/asn1.h>
//#include <net-snmp/library/snmp.h>      /* for "internal" definitions */
//#include <net-snmp/library/snmp_api.h>
//#include <net-snmp/library/snmp_impl.h>
//#include <net-snmp/library/mib.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <time.h>
#include <arpa/inet.h>
#include <netinet/in.h>    //互联网地址族   定义数据结构sockaddr_in
#include <ctype.h>    //一批C语言字符分类函数 用于测试字符是否属于特定的字符类别  topper()在这里
#include <mysql.h>

#include <openssl/des.h>
#include <openssl/aes.h>
#include <openssl/evp.h>
#include <openssl/md5.h>
#include <openssl/sha.h>



#define MAX_OID_LENGTH 100
#define MAX_ADDRESS_LENGTH 100
#define MAX_IP_LENGTH 20
#define MAX_COMMUNITY_LENGTH 20
#define MAX_USERNAME_LENGTH 100
#define MAX_PASSWORD_LENGTH 250
#define MAX_OUTPUT_NUM 8

// Helper functions for assigning values
#define ASSIGN_VALUE(target, value, default_value) \
    (target) = ((value) != NULL) ? atoi(value) : (default_value)

#define ASSIGN_STRING(target, value, max_length, default_value) \
    strncpy((target), ((value) != NULL) ? (value) : (default_value), (max_length))
    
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

const char *gpio_out_s[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

// Structure for a single row in trap_alarm_on
typedef struct {
    int enable;                          // Enable flag (tinyint)
    int version;                         // SNMP version (tinyint)
    char enterprise_oid[MAX_OID_LENGTH]; // Enterprise OID (varchar)
    char agent_address[MAX_ADDRESS_LENGTH]; // Agent address (varchar)
    int generic_trap_t;                  // Generic trap type (tinyint)
    int specific_trap_num;               // Specific trap number (int)
    char trap_oid_v2[MAX_OID_LENGTH];    // Trap OID for SNMP v2 (varchar)
    int trapvalue_v2_t;                  // Trap value type for SNMP v2
    char trapvalue_v2[MAX_OID_LENGTH];   // Trap value for SNMP v2 (varchar)
    char trap_oid_v3[MAX_OID_LENGTH];    // Trap OID for SNMP v3 (varchar)
    int trapvalue_v3_t;                  // Trap value type for SNMP v3
    char trapvalue_v3[MAX_OID_LENGTH];   // Trap value for SNMP v3 (varchar)
} TrapAlarmOn_t;

// Structure for a single row in trap_alarm_off
typedef struct {
    int enable;                             // Enable flag (tinyint)
    int version;                            // SNMP version (tinyint)
    char enterprise_oid[MAX_OID_LENGTH];    // Enterprise OID (varchar)
    char agent_address[MAX_ADDRESS_LENGTH]; // Agent address (varchar)
    int generic_trap_t;                     // Generic trap type (tinyint)
    int specific_trap_num;                  // Specific trap number (int)
    char trap_oid_v2[MAX_OID_LENGTH];       // Trap OID for SNMP v2 (varchar)
    int trapvalue_v2_t;                     // Trap value type for SNMP v2
    char trapvalue_v2[MAX_OID_LENGTH];      // Trap value for SNMP v2 (varchar)
    char trap_oid_v3[MAX_OID_LENGTH];       // Trap OID for SNMP v3 (varchar)
    int trapvalue_v3_t;                     // Trap value type for SNMP v3
    char trapvalue_v3[MAX_OID_LENGTH];      // Trap value for SNMP v3 (varchar)
} TrapAlarmOff_t;

// Structure for the trap_alarm table
typedef struct {
    int enable;                          // Enable trap 
    int version;                         // Enable SNMP v1/v2 (tinyint)
    int port;                              // Listening port (int)
    char source_ip[MAX_IP_LENGTH];         // Source IP for v1/v2 (varchar)
    char community[MAX_COMMUNITY_LENGTH];  // Community string for v1/v2 (varchar)
    char source_ip_v3[MAX_IP_LENGTH];      // Source IP for v3 (varchar)
    char username[MAX_USERNAME_LENGTH];    // Username for v3 (varchar)
    int security_level;                    // Security level for v3 (tinyint)
    int auth;                              // Auth flag for v3 (tinyint)
    char auth_psw[MAX_PASSWORD_LENGTH];    // Authentication password for v3 (varchar)
    int priv;                              // Privacy flag for v3 (tinyint)
    char priv_psw[MAX_PASSWORD_LENGTH];    // Privacy password for v3 (varchar)
} TrapAlarmConfig_t;

// Fixed array for trap_alarm_on
TrapAlarmOn_t trap_alarm_on[MAX_OUTPUT_NUM];

// Fixed array for trap_alarm_off
TrapAlarmOff_t trap_alarm_off[MAX_OUTPUT_NUM];

// Single instance for trap_alarm configuration
TrapAlarmConfig_t trap_alarm_config;



unsigned char relay_bit_set_on  = 0;
unsigned char relay_bit_set_off = 0;

// MD5 hashing function to replace snmp_md5()
void snmp_md5(const char *input, size_t input_len, unsigned char *output) {
    MD5_CTX md5_ctx;
    MD5_Init(&md5_ctx);
    MD5_Update(&md5_ctx, (const unsigned char*)input, input_len);
    MD5_Final(output, &md5_ctx);
}

// SHA1 hashing function to replace snmp_sha1()
void snmp_sha1(const char *input, size_t input_len, unsigned char *output) {
    SHA_CTX sha_ctx;
    SHA1_Init(&sha_ctx);
    SHA1_Update(&sha_ctx, (const unsigned char*)input, input_len);
    SHA1_Final(output, &sha_ctx);
}


// Function to generate the DES key
void generate_des_key(const char *password, unsigned char *key) {
    DES_cblock key_schedule;
    DES_key_schedule schedule;
    
    DES_set_key_unchecked((DES_cblock *)password, &schedule);

    memcpy(key, &schedule, DES_KEY_SZ);  // Store the first part of the DES schedule as the key
}

// Function to generate the AES key
#define AES_BLOCK_SIZE 16  // 128-bit block size for AES
void generate_aes_key(const char *password, unsigned char *key) {
    // Optional: Generate a random salt (8 bytes)
    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        fprintf(stderr, "Error generating salt.\n");
        return;
    }

    // Use OpenSSL's EVP_BytesToKey for AES key generation
    int key_len = EVP_BytesToKey(EVP_aes_128_cbc(), EVP_sha256(), salt, 
                                  (unsigned char*)password, strlen(password), 1, key, NULL);
    
    if (key_len != AES_BLOCK_SIZE) {
        fprintf(stderr, "Error: Key length is not correct.\n");
        return;
    }

}


//****************************************************************************
//  Function:
//    void set_bit(unsigned char *a, int i)
//    void clear_bit(unsigned char *a, int i)
//    char is_set(const unsigned char a, int i)
//  Summary:    Bitwise operation.
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
void set_bit(unsigned char *a, int i)
{
    *a |= (1<<i);
}


void clear_bit(unsigned char *a, int i)
{   
    *a &= (~(1<<i));    
}

unsigned char is_set(const unsigned char a, int i)
{
    if (a & (1<<i)) 
        return 1;
    else 
        return 0;
}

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
int  gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  fd;
    char value_path[MAX_OUTPUT_NUM] = { '\0' };
    char value;
    char value_verify;

    sprintf(value_path, "/sys/class/gpio/%s/value", port);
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



// Helper function to safely copy strings and set null-termination, with null check
void set_string(char* dest, const char* src, size_t max_len) {
    if (src) {
        strncpy(dest, src, max_len - 1);
        dest[max_len - 1] = '\0';
    } else {
        dest[0] = '\0';  // Ensure the destination is empty if source is NULL
    }
}


// Function to initialize trap_alarm_on
void fetch_relays_trap_alarm_on() {
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
         return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    
    int flag = mysql_query(&mysql, "select * from trap_alarm_on");
    if (flag) {
        return;
    }
    res = mysql_store_result(&mysql);
    if (res == NULL) {
        return;
    }
    
    // Fetch rows and initialize trap_alarm_on array
    // Fetch rows and initialize trap_alarm_on array
    int i=0;
    while ((row = mysql_fetch_row(res)) && i < MAX_OUTPUT_NUM) {
        trap_alarm_off[i].enable = (row[1] ? atoi(row[1]) : 0);                                 // Column 1: enable
        trap_alarm_off[i].version = (row[2] ? atoi(row[2]) : 0);                                  // Column 2: version
        set_string(trap_alarm_off[i].enterprise_oid, row[3], MAX_OID_LENGTH);    // Column 3: enterprise_oid
        set_string(trap_alarm_off[i].agent_address, row[4], MAX_ADDRESS_LENGTH); // Column 4: agent_address
        trap_alarm_off[i].generic_trap_t = (row[5] ? atoi(row[5]) : 0);                          // Column 5: generic_trap_t
        trap_alarm_off[i].specific_trap_num = (row[6] ? atoi(row[6]) : 0);                       // Column 6: specific_trap_num
        set_string(trap_alarm_off[i].trap_oid_v2, row[7], MAX_OID_LENGTH);       // Column 7: trap_oid_v2
        set_string(trap_alarm_off[i].trapvalue_v2, row[8], MAX_OID_LENGTH);      // Column 8: trapvalue_v2
        set_string(trap_alarm_off[i].trap_oid_v3, row[9], MAX_OID_LENGTH);       // Column 9: trap_oid_v3
        set_string(trap_alarm_off[i].trapvalue_v3, row[10], MAX_OID_LENGTH);     // Column 10: trapvalue_v3
        trap_alarm_off[i].trapvalue_v2_t = (row[11] ? atoi(row[11]) : 0);
        trap_alarm_off[i].trapvalue_v3_t = (row[12] ? atoi(row[12]) : 0);
        i++;
    }
    // Free result set
    mysql_free_result(res);
    mysql_close(&mysql);
}

// Function to initialize trap_alarm_off
void fetch_relays_trap_alarm_off() {
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
         return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    
    int flag = mysql_query(&mysql, "select * from trap_alarm_off");
    if (flag) {
        return;
    }
    res = mysql_store_result(&mysql);
    if (res == NULL) {
        return;
    }
    
    // Fetch rows and initialize trap_alarm_on array
    int i = 0;
    while ((row = mysql_fetch_row(res)) && i < MAX_OUTPUT_NUM) {
        trap_alarm_off[i].enable = (row[1] ? atoi(row[1]) : 0);                                 // Column 1: enable
        trap_alarm_off[i].version = (row[2] ? atoi(row[2]) : 0);                                  // Column 2: version
        set_string(trap_alarm_off[i].enterprise_oid, row[3], MAX_OID_LENGTH);    // Column 3: enterprise_oid
        set_string(trap_alarm_off[i].agent_address, row[4], MAX_ADDRESS_LENGTH); // Column 4: agent_address
        trap_alarm_off[i].generic_trap_t = (row[5] ? atoi(row[5]) : 0);                          // Column 5: generic_trap_t
        trap_alarm_off[i].specific_trap_num = (row[6] ? atoi(row[6]) : 0);                       // Column 6: specific_trap_num
        set_string(trap_alarm_off[i].trap_oid_v2, row[7], MAX_OID_LENGTH);       // Column 7: trap_oid_v2
        set_string(trap_alarm_off[i].trapvalue_v2, row[8], MAX_OID_LENGTH);      // Column 8: trapvalue_v2
        set_string(trap_alarm_off[i].trap_oid_v3, row[9], MAX_OID_LENGTH);       // Column 9: trap_oid_v3
        set_string(trap_alarm_off[i].trapvalue_v3, row[10], MAX_OID_LENGTH);     // Column 10: trapvalue_v3
        trap_alarm_off[i].trapvalue_v2_t = (row[11] ? atoi(row[11]) : 0);
        trap_alarm_off[i].trapvalue_v3_t = (row[12] ? atoi(row[12]) : 0);
        i++;
    }
    // Free result set
    mysql_free_result(res);
    mysql_close(&mysql);
}


// Function to initialize trap_alarm_off
#if 0
void fetch_trap_alarm_on_parameters(unsigned char index) {
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    if (index >8) 
        return;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    char sql[50];
    sprintf(sql, "select * from trap_alarm_on where id=%d", index);
    mysql_query(&mysql, sql);
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    trap_alarm_on[index].enable = (row[1] ? atoi(row[1]) : 0);                                 // Column 1: enable
    trap_alarm_on[index].version = (row[2] ? atoi(row[2]) : 0);                                  // Column 2: version
    set_string(trap_alarm_on[index].enterprise_oid, row[3], MAX_OID_LENGTH);    // Column 3: enterprise_oid
    set_string(trap_alarm_on[index].agent_address, row[4], MAX_ADDRESS_LENGTH); // Column 4: agent_address
    trap_alarm_on[index].generic_trap_t = (row[5] ? atoi(row[5]) : 0);                          // Column 5: generic_trap_t
    trap_alarm_on[index].specific_trap_num = (row[6] ? atoi(row[6]) : 0);                       // Column 6: specific_trap_num
    set_string(trap_alarm_on[index].trap_oid_v2, row[7], MAX_OID_LENGTH);       // Column 7: trap_oid_v2
    set_string(trap_alarm_on[index].trapvalue_v2, row[8], MAX_OID_LENGTH);      // Column 8: trapvalue_v2
    set_string(trap_alarm_on[index].trap_oid_v3, row[9], MAX_OID_LENGTH);       // Column 9: trap_oid_v3
    set_string(trap_alarm_on[index].trapvalue_v3, row[10], MAX_OID_LENGTH);     // Column 10: trapvalue_v3
    trap_alarm_on[index].trapvalue_v2_t = (row[11] ? atoi(row[11]) : 0);
    trap_alarm_on[index].trapvalue_v3_t = (row[12] ? atoi(row[12]) : 0);
    
    // Free result set
    mysql_free_result(res);
    mysql_close(&mysql);
}

// Function to initialize trap_alarm_off
void fetch_trap_alarm_off_parameters(unsigned char index) {
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    if (index >8) 
        return;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    char sql[50];
    sprintf(sql, "select * from trap_alarm_off where id=%d", index);
    mysql_query(&mysql, sql);
    res = mysql_store_result(&mysql);
    row = mysql_fetch_row(res);
    trap_alarm_off[index].enable = (row[1] ? atoi(row[1]) : 0);                 
    trap_alarm_off[index].version = (row[2] ? atoi(row[2]) : 0);                
    set_string(trap_alarm_off[index].enterprise_oid, row[3], MAX_OID_LENGTH);   
    set_string(trap_alarm_off[index].agent_address, row[4], MAX_ADDRESS_LENGTH);
    trap_alarm_off[index].generic_trap_t = (row[5] ? atoi(row[5]) : 0);         
    trap_alarm_off[index].specific_trap_num = (row[6] ? atoi(row[6]) : 0);      
    set_string(trap_alarm_off[index].trap_oid_v2, row[7], MAX_OID_LENGTH);      
    set_string(trap_alarm_off[index].trapvalue_v2, row[8], MAX_OID_LENGTH);     
    set_string(trap_alarm_off[index].trap_oid_v3, row[9], MAX_OID_LENGTH);      
    set_string(trap_alarm_off[index].trapvalue_v3, row[10], MAX_OID_LENGTH);    
    trap_alarm_off[index].trapvalue_v2_t = (row[11] ? atoi(row[11]) : 0);
    trap_alarm_off[index].trapvalue_v3_t = (row[12] ? atoi(row[12]) : 0);
    
    // Free result set
    mysql_free_result(res);
    mysql_close(&mysql);
}
#endif

unsigned char fetch_trap_alarm_config() {
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    static unsigned char firsttime = 1;
    int trap_parameter_changed = 0;
    
    static time_t checkstart = 0;
 
    if ((time(NULL) - checkstart >2) || firsttime ) 
    {
        checkstart = time(NULL);
        mysql_init(&mysql);
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
            return 0;
        }
        
        if (mysql_query(&mysql, "use smart_db;")) {
            mysql_close(&mysql);
            return 0;
        }
        
        if (mysql_query(&mysql, "select trap_receiver from updated")) {
            mysql_close(&mysql);
            return 0;
        }
        
        res = mysql_store_result(&mysql);
        if (res == NULL) {
            mysql_close(&mysql);
            return;
        }
        row = mysql_fetch_row(res);
        if (row == NULL) {
            mysql_free_result(res);
            mysql_close(&mysql);
            return 0;
        }
        trap_parameter_changed = atoi(row[0]);
        mysql_free_result(res);
        
        mysql_query(&mysql, "UPDATED updated SET trap_receiver=0");
        
        if (trap_parameter_changed == 1 || firsttime)  {
            firsttime = 0;
            mysql_query(&mysql, "select * from trap_alarm");
            res = mysql_store_result(&mysql);
            row = mysql_fetch_row(res);
            if (row == NULL) {
                mysql_free_result(res);
                mysql_close(&mysql);
                return 0;
            }
            
            ASSIGN_VALUE(trap_alarm_config.version, row[0], 1);
            ASSIGN_VALUE(trap_alarm_config.enable, row[1], 0);
            //ASSIGN_VALUE(trap_alarm_config.port, row[2], 162);
            ASSIGN_STRING(trap_alarm_config.source_ip, row[3], MAX_IP_LENGTH, "0.0.0.0");
            ASSIGN_STRING(trap_alarm_config.community, row[4], MAX_COMMUNITY_LENGTH, "");
            ASSIGN_STRING(trap_alarm_config.source_ip_v3, row[5], MAX_IP_LENGTH, "0.0.0.0");
            ASSIGN_STRING(trap_alarm_config.username, row[6], MAX_USERNAME_LENGTH, "");
            ASSIGN_VALUE(trap_alarm_config.security_level, row[7], 0);
            ASSIGN_VALUE(trap_alarm_config.auth, row[8], 0);
            ASSIGN_STRING(trap_alarm_config.auth_psw, row[9], MAX_PASSWORD_LENGTH, "");
            ASSIGN_VALUE(trap_alarm_config.priv, row[10], 0);
            ASSIGN_STRING(trap_alarm_config.priv_psw, row[11], MAX_PASSWORD_LENGTH, "");
            mysql_free_result(res);
            mysql_close(&mysql);
            return 1;
        }
        mysql_free_result(res);
        mysql_close(&mysql);
        return 0;
    }
    return 0;
}

unsigned char filter_snmpv1(const netsnmp_pdu* pdu, 
                   const char *filter_enterprise_oid, 
                   int filter_generic_trap_t, 
                   int filter_specific_trap_num,
                   const char *filter_agent_address) 
{
    // Check if pdu is NULL
    if (!pdu)
        return 0;

    // Convert enterprise OID to string
    char enterprise_oid[1024] = {0};
    snprint_objid(enterprise_oid, sizeof(enterprise_oid), pdu->enterprise, pdu->enterprise_length);
    
    if (strcmp(enterprise_oid, filter_enterprise_oid) != 0) {
        return 0;
    }
    
    // Convert agent address to string
    char agent_address[INET_ADDRSTRLEN] = {0};
    struct in_addr agent_addr;
    
    if (inet_pton(AF_INET, (const char *)pdu->agent_addr, &agent_addr.s_addr) != 1) {
        fprintf(stderr, "Invalid IP address\n");
    } 
    //agent_addr.s_addr = pdu->agent_addr;
    
    if (!inet_ntop(AF_INET, &agent_addr, agent_address, sizeof(agent_address)) ||
        strcmp(agent_address, filter_agent_address) != 0) {
        return 0;
    }
    
    // Check generic and specific trap types
    if (pdu->trap_type != filter_generic_trap_t || pdu->specific_type != filter_specific_trap_num) {
        return 0;
    }
    
    return 1;
}



unsigned char filter_snmpv2v3(const netsnmp_pdu* pdu, 
                     const char *trap_alarm_oid, 
                     const char *trap_value, 
                     int trap_value_t ) 
{
    netsnmp_variable_list *vars;

    // Process each variable (VarBind) and apply the filter
    for (vars = pdu->variables; vars; vars = vars->next_variable) {
        char var_oid_str[256];

        // Convert OID to string
        //snmp_oid2string(vars->name, vars->name_length, var_oid_str, sizeof(var_oid_str));
        snprint_objid(var_oid_str, sizeof(var_oid_str), vars->name, vars->name_length);

        if (strcmp(var_oid_str, trap_alarm_oid) == 0) {
            switch (vars->type) {
                case ASN_INTEGER:
                case ASN_COUNTER:
                case ASN_GAUGE:
                case ASN_TIMETICKS:
                    if (trap_value_t == 1 || trap_value_t == 3 || trap_value_t == 4 || trap_value_t == 6) {
                        if (*(vars->val.integer) == atoi(trap_value))
                            return 1;
                    }
                    break;

                case ASN_OCTET_STR:
                    if (trap_value_t == 0 && vars->val.string) {
                        if (strncmp((char*)vars->val.string, trap_value, vars->val_len) == 0)
                            return 1;
                    }
                    break;

                case ASN_IPADDRESS:
                    if (trap_value_t == 5 && vars->val.string) {
                        if (strncmp((char*)vars->val.string, trap_value, vars->val_len) == 0)
                            return 1;
                    }
                    break;

                case ASN_OBJECT_ID: {
                    char obj_id_str[256];
                    //snmp_oid2string(vars->val.objid, vars->val_len / sizeof(oid), obj_id_str, sizeof(obj_id_str));
                    snprint_objid(obj_id_str, sizeof(obj_id_str), vars->val.objid, vars->val_len / sizeof(oid));
                    
                    snprint_objid(var_oid_str, sizeof(var_oid_str), vars->name, vars->name_length);
                    if (trap_value_t == 2 && strcmp(obj_id_str, trap_value) == 0)
                        return 1;
                    break;
                }

                case ASN_BIT_STR:
                    if (trap_value_t == 7 && vars->val.bitstring) {
                        if (strncmp((char*)vars->val.bitstring, trap_value, vars->val_len) == 0)
                            return 1;
                    }
                    break;

                default:
                    break;
            }
        }
    }
    return 0;
}

int handle_trap(int operation, struct snmp_session *session, int reqid, netsnmp_pdu *pdu, void *magic) {
    if (operation != NETSNMP_CALLBACK_OP_RECEIVED_MESSAGE || pdu == NULL) {
        printf("Error or invalid trap received.\n");
        return 1;
    }
    relay_bit_set_on = 0;
    relay_bit_set_off = 0;
    
    fetch_relays_trap_alarm_off();
    fetch_relays_trap_alarm_on();
    if (pdu->version == SNMP_VERSION_1) {
        if (pdu->community && strcmp((const char*)pdu->community, trap_alarm_config.community) != 0) 
            return 1;
        for (int i=0; i<MAX_OUTPUT_NUM; i++) {
            if (trap_alarm_on[i].enable) {
                if (filter_snmpv1(pdu, trap_alarm_on[i].enterprise_oid,trap_alarm_on[i].generic_trap_t, trap_alarm_on[i].specific_trap_num,trap_alarm_on[i].agent_address))
                    set_bit(&relay_bit_set_on, i);
            }
            if (trap_alarm_off[i].enable) {
                if (filter_snmpv1(pdu, trap_alarm_off[i].enterprise_oid,trap_alarm_off[i].generic_trap_t, trap_alarm_off[i].specific_trap_num,trap_alarm_off[i].agent_address))
                    set_bit(&relay_bit_set_off, i);
            }
        }
    }
    else if (pdu->version == SNMP_VERSION_2c) {
        if (pdu->community && strcmp((const char*)pdu->community, trap_alarm_config.community) != 0) 
            return 1;
        
        // Check source IP address (optional)
        if (strcmp(trap_alarm_config.source_ip, "0.0.0.0") != 0 && pdu->transport_data) {
            struct sockaddr_in* src_addr = (struct sockaddr_in*)pdu->transport_data;
            char src_ip[INET_ADDRSTRLEN] = {0};
            if (inet_ntop(AF_INET, &src_addr->sin_addr, src_ip, sizeof(src_ip)) &&
                strcmp(src_ip, trap_alarm_config.source_ip) != 0) {
                return 1;
            }
        }
        for (int i=0; i<MAX_OUTPUT_NUM; i++) {
            if (trap_alarm_on[i].enable) {
                if (filter_snmpv2v3(pdu, trap_alarm_on[i].trap_oid_v2, trap_alarm_on[i].trapvalue_v2, trap_alarm_on[i].trapvalue_v2_t))
                     set_bit(&relay_bit_set_on, i);
            }
            if (trap_alarm_off[i].enable) {
                if (filter_snmpv2v3(pdu, trap_alarm_off[i].trap_oid_v2, trap_alarm_off[i].trapvalue_v2, trap_alarm_off[i].trapvalue_v2_t))
                    set_bit(&relay_bit_set_off, i);
            }
        }
    }
    else if (pdu->version == SNMP_VERSION_3) {
        if (!pdu || !pdu->securityName || !pdu->variables) {
            return 1;
        }
        
        // Check source IP address (optional)
        if (strcmp(trap_alarm_config.source_ip_v3, "0.0.0.0") != 0 && pdu->transport_data) {
            struct sockaddr_in* src_addr = (struct sockaddr_in*)pdu->transport_data;
            char src_ip[INET_ADDRSTRLEN] = {0};
            if (inet_ntop(AF_INET, &src_addr->sin_addr, src_ip, sizeof(src_ip)) &&
                strcmp(src_ip, trap_alarm_config.source_ip_v3) != 0) {
                return 1;
            }
        }
        
        // Check username
        if (strcmp((const char*)pdu->securityName, trap_alarm_config.username) != 0) {
            return 1;
        }
        
        // Check security level
        int security_level = pdu->securityLevel;
        if ((trap_alarm_config.security_level == 0 && security_level != SNMP_SEC_LEVEL_NOAUTH) ||
            (trap_alarm_config.security_level == 1 && security_level != SNMP_SEC_LEVEL_AUTHNOPRIV) ||
            (trap_alarm_config.security_level == 2 && security_level != SNMP_SEC_LEVEL_AUTHPRIV)) {
            return 1;
        }
        
       for (int i=0; i<MAX_OUTPUT_NUM; i++) {
           if (trap_alarm_on[i].enable) {
               if (filter_snmpv2v3(pdu, trap_alarm_on[i].trap_oid_v3, trap_alarm_on[i].trapvalue_v3, trap_alarm_on[i].trapvalue_v3_t))
                    set_bit(&relay_bit_set_on, i);
           }
           if (trap_alarm_off[i].enable) {
               if (filter_snmpv2v3(pdu, trap_alarm_off[i].trap_oid_v3, trap_alarm_off[i].trapvalue_v3, trap_alarm_off[i].trapvalue_v3_t))
                   set_bit(&relay_bit_set_off, i);
           }
       }
    }
    return 1;
}

void process_trap_trigger(const char cur_value, unsigned char state) {
    if (cur_value == 0)
        return;
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        return;
    }

    if (mysql_query(&mysql, "use smart_db;")) {
        mysql_close(&mysql);
        return;
    }

    for (int i = 0; i < MAX_OUTPUT_NUM; i++) { 
        if (is_set(cur_value, i)) {
            gpio_set_level(gpio_led_s[i], state ? 1 : 0);  // Setup Channel LED
            gpio_set_level(gpio_out_s[i], state ? 1 : 0);  // Setup Relay    
        }
        
        char sql[100];
        snprintf(sql, sizeof(sql), "INSERT INTO event_log (log_text) VALUES ('System: Relay %d was triggered by trap message!')", i);
        mysql_query(&mysql, sql);
        mysql_query(&mysql, "UPDATE updated SET status=1");
    } 
    mysql_close(&mysql);
}

int main() {
    struct snmp_session session_trap;
    struct snmp_session* ss_trap = NULL; // Initialize to NULL
    unsigned char authKey[USM_AUTH_KU_LEN];
    
    // Initialize the SNMP library
    init_snmp("snmptrapd");
    fetch_trap_alarm_config();
    while (1) {
        if (trap_alarm_config.enable) {
            snmp_sess_init(&session_trap); // Initialize SNMP session
            session_trap.peername = strdup("localhost"); // Replace with appropriate address
            //session_trap.remote_port = trap_alarm_config.port;
            session_trap.callback = handle_trap;
            session_trap.callback_magic = NULL;
            if (trap_alarm_config.version == 0) 
                session_trap.version = SNMP_VERSION_1;
            else if (trap_alarm_config.version == 1) {  // SNMPv2c
                session_trap.version = SNMP_VERSION_2c;
                session_trap.community = (u_char*)strdup(trap_alarm_config.community);
                session_trap.community_len = strlen(trap_alarm_config.community);
            }
            else if (trap_alarm_config.version == 3) {  // SNMPv3
                // Set SNMPv3 specific parameters
                session_trap.isAuthoritative = 1;  // Indicating if the agent is authoritative
                session_trap.engineBoots = 100;
                session_trap.engineTime = 200;
                session_trap.version = SNMP_VERSION_3;
                session_trap.securityName = strdup(trap_alarm_config.username);
                session_trap.securityNameLen = strlen(trap_alarm_config.username);
           
                switch (trap_alarm_config.security_level) {
                    case 0:
                        session_trap.securityLevel = SNMP_SEC_LEVEL_NOAUTH;
                        break;
                    case 1:
                        session_trap.securityLevel = SNMP_SEC_LEVEL_AUTHNOPRIV;
                        break;
                    case 2:
                        session_trap.securityLevel = SNMP_SEC_LEVEL_AUTHPRIV;
                        break;
                    default:
                        session_trap.securityLevel = SNMP_SEC_LEVEL_NOAUTH;
                }
                
                // Set the authentication protocol (e.g., MD5, SHA)
                session_trap.securityAuthProto = (oid *)malloc(sizeof(oid) * 2);  // Example, using two OID components
                if (trap_alarm_config.auth == 0) {
                    // MD5 authentication OID
                    session_trap.securityAuthProto[0] = 0x80000002;  // MD5 authentication OID
                    
                    // Set the authentication key (hash the password using MD5)
                    const char *authKeyStr = trap_alarm_config.auth_psw;
                    size_t authKeyLen = strlen(authKeyStr);
                    
                    // Hash the password using MD5 to create the actual authentication key
                    snmp_md5(trap_alarm_config.auth_psw, strlen(trap_alarm_config.auth_psw), authKey);
                    memcpy(session_trap.securityAuthKey, authKey, USM_AUTH_KU_LEN);
                    session_trap.securityAuthKeyLen = USM_AUTH_KU_LEN;
                    session_trap.securityAuthProtoLen = 1;
                }
                else {
                    // SHA authentication OID
                    session_trap.securityAuthProto[0] = 0x80000004;  // SHA authentication OID (1.3.6.1.2.1.1.4.0)
                    
                    // Set the authentication key (hash the password using SHA-1)
                    const char *authKeyStr = trap_alarm_config.auth_psw;
                    size_t authKeyLen = strlen(authKeyStr);
                    
                    // Hash the password using SHA-1 to create the actual authentication key
                    snmp_sha1(trap_alarm_config.auth_psw, strlen(trap_alarm_config.auth_psw), authKey);
                    memcpy(session_trap.securityAuthKey, authKey, USM_AUTH_KU_LEN);
                    session_trap.securityAuthKeyLen = USM_AUTH_KU_LEN;
                    session_trap.securityAuthProtoLen = 1;
                }
                
                // Assuming trap_alarm_config has privacy settings and the password for encryption
                if (trap_alarm_config.priv== 0) {  // DES encryption
                    // Set the privacy protocol to DES (OID for DES is 1.3.6.1.6.3.10.1.2.1)
                    session_trap.securityPrivProto[0] = 0x80000001;  // DES privacy OID (1.3.6.1.6.3.10.1.2.1)
                    
                    unsigned char privKey[DES_KEY_SZ];
                    generate_des_key(trap_alarm_config.priv_psw, privKey);
                    memcpy(session_trap.securityPrivKey, privKey, DES_KEY_SZ);
                    session_trap.securityPrivKeyLen = DES_KEY_SZ;
                    
                    session_trap.securityPrivProtoLen = 1;  // Set the privacy protocol length
                } else if (trap_alarm_config.priv == 1) {  // AES encryption
                    // Set the privacy protocol to AES (OID for AES is 1.3.6.1.6.3.10.1.2.2)
                    session_trap.securityPrivProto[0] = 0x80000002;  // AES privacy OID (1.3.6.1.6.3.10.1.2.2)
                    
                    unsigned char privKey[AES_BLOCK_SIZE];
                    generate_aes_key(trap_alarm_config.priv_psw, privKey);
                    memcpy(session_trap.securityPrivKey, privKey, AES_BLOCK_SIZE);
                    session_trap.securityPrivKeyLen = AES_BLOCK_SIZE;
                
                    session_trap.securityPrivProtoLen = 1;  // Set the privacy protocol length
                }
            }
            
            // Open session
            ss_trap = snmp_open(&session_trap);
            if (!ss_trap) {
                snmp_perror("SNMP trap receiver");
                if (session_trap.peername) free(session_trap.peername);
                if (session_trap.community) free(session_trap.community);
                snmp_shutdown("snmptrapd");
                exit(EXIT_FAILURE);
            } 
            
            // Enter the event loop to process incoming traps
            //std::cout << "SNMP Trap Receiver started. Waiting for traps...\n";
            while (1) {
                int flag = fetch_trap_alarm_config();
                if (flag) {
                     break;
                }
                int fds = 0;
                fd_set fdset;
                struct timeval timeout = {1, 0}; // 1-second timeout
            
                FD_ZERO(&fdset);
                snmp_select_info(&fds, &fdset, &timeout, NULL);
                fds = select(fds, &fdset, NULL, NULL, &timeout);
            
                if (fds < 0) {
                    perror("select failed");
                    break;
                }
            
                if (fds > 0) {
                    snmp_read(&fdset);
                    if (relay_bit_set_on !=0) {
                        process_trap_trigger(relay_bit_set_on, 1);  // Turns ON
                        relay_bit_set_on = 0;
                    }
                    if (relay_bit_set_off !=0) {
                        process_trap_trigger(relay_bit_set_off, 0);   // Turns OFF
                        relay_bit_set_off = 0;
                    }
                } else {
                    snmp_timeout();
                }
            }
        }  
        else {
            if (ss_trap) {
                snmp_close(ss_trap);
            }
            snmp_shutdown("snmptrapd");
        } 
        sleep(3);
    }
    return 0;
}

