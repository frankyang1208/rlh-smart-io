#include "rlh-pairing-io.h"
using namespace std;

fd_set active_fd_set, write_fd_set, read_fd_set;
int       client_tcp_fd = -1;
int       client_ssl_fd = -1;

SSL       *ssl = NULL;    
SSL_CTX   *client_ctx = NULL;


int server_tcp_listen_fd = -1;
int server_tcp_conn_fd = -1;


SSL *server_ssl;
SSL_CTX *server_ctx;
int server_ssl_fd = -1;
int server_ssl_conn_fd = -1;

/**
 * @brief Clean up all TCP/SSL related resources
 * @param none
 */
void cleanup_all_network_resources(void)
{
    dbg_printf("Cleaning up all network resources...\n");
    
    // 3. Clean up file descriptor sets
    FD_ZERO(&active_fd_set);
    FD_ZERO(&write_fd_set);
    FD_ZERO(&read_fd_set);
    
    // 1. Clean up file descriptors
    if (client_tcp_fd != -1) {
        close(client_tcp_fd);
        client_tcp_fd = -1;
        dbg_printf("Closed global socket fd\n");
    }
    
    if (client_ssl_fd != -1) {
        close(client_ssl_fd);
        client_ssl_fd = -1;
        dbg_printf("Closed client SSL connection fd\n");
    }
    
    if (server_tcp_listen_fd != -1) {
        close(server_tcp_listen_fd);
        server_tcp_listen_fd = -1;
        dbg_printf("Closed server listen fd\n");
    }
    
    if (server_tcp_conn_fd != -1) {
        close(server_tcp_conn_fd);
        server_tcp_conn_fd = -1;
        dbg_printf("Closed server connection fd\n");
    }
    
    if (server_ssl_fd != -1) {
        close(server_ssl_fd);
        server_ssl_fd = -1;
        dbg_printf("Closed server ssl listen fd\n");
    }
    
    if (server_ssl_conn_fd != -1) {
        close(server_ssl_conn_fd);
        server_ssl_conn_fd = -1;
        dbg_printf("Closed server ssl conn fd\n");
    }
    
    
    // 2. Clean up SSL resources
    //if (is_ssl_mode) {
        if (ssl != NULL) {
            SSL_shutdown(ssl);
            SSL_free(ssl);
            ssl = NULL;
            dbg_printf("Cleaned ssl\n");
        }
        
        if (server_ssl != NULL) {
            SSL_shutdown(server_ssl);
            SSL_free(server_ssl);
            server_ssl = NULL;
            dbg_printf("Cleaned server_ssl\n");
        }
        
        if (client_ctx != NULL) {
            SSL_CTX_free(client_ctx);
            client_ctx = NULL;
            dbg_printf("Cleaned Client SSL context\n");
        }
        
        if (server_ctx != NULL) {
            SSL_CTX_free(server_ctx);
            server_ctx = NULL;
            dbg_printf("Cleaned Server SSL context\n");
        }
        
        // Clear OpenSSL error queue
        ERR_clear_error();
    //}
    
    
    
    // 4. Reset connection state
    pairio.connection = 0;
    
    // 5. Optional: Reset OpenSSL library (if SSL will no longer be used)
    //if (is_ssl_mode) {
    //    EVP_cleanup();
    //    CRYPTO_cleanup_all_ex_data();
    //    ERR_free_strings();
    //}
    
    dbg_printf("All network resources cleaned\n");
}

//****************************************************************************
//  Function:
//      int gpio_export(int number)
// 
//  Summary:
//  Description:
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_export(int number)
{
    int fd;
    char gpio_str[8] =  { '\0' };
    int  len;
    
    fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) {
        dbg_perror("open gpio export");
        return -1;
    }
    
    snprintf(gpio_str, sizeof(gpio_str), "%d", number);
    len = strlen(gpio_str);
    if (write(fd, gpio_str, len) < len) {
        dbg_perror("write to export");
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

//****************************************************************************
//  Function:
//      int    gpio_set_direction(int number, int dir)
// 
//  Summary:             
//  Description:        
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_set_direction(const char *port, int dir)
{
    int  ret = 0;
    int  fd = -1;
    char dir_path[MAX_OUTPUT] = {'\0'};
    char dir_verify[4] = { '\0' };
    char dir_write[4] = {'\0'};
    dbg_printf("gpio_set_direction\n");
    snprintf(dir_path,sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
    fd = open(dir_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio direction");
        return -1;
    }

    if(dir == GPIO_IN) {
        strcpy(dir_write, "in");
    }
    else if(dir == GPIO_OUT) {
        strcpy(dir_write, "out");
    }
    else {
        return -2;
    }

    ret = write(fd, dir_write, strlen(dir_write));
    if (ret < 0) {
        dbg_perror("write gpio direction");
        close(fd);
        return -1;
    }
    
    close(fd);
    
    fd = open(dir_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio value");
        return -1;
    }

    ret = read(fd, dir_verify, strlen(dir_write));
    if (ret < 0) {
        dbg_perror("read direction back");
        close(fd);
      return -1;
    }

    if (strncmp(dir_write, dir_verify, strlen(dir_write)) != 0) {
        dbg_printf("set direction failed\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

//****************************************************************************
//  Function:
//      int    gpio_get_direction(int number, char* dir)
// 
//  Summary:            
//  Description:        
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
int  gpio_get_direction(const char *port, char* dir)
{
    int  ret = 0;
    int  fd = -1;
    char dir_path[MAX_OUTPUT] = {'\0'};
    char dir_verify[4] = { 0 };

    memset(dir_verify, 0, sizeof(dir_verify));
    
    snprintf(dir_path, sizeof(dir_path),"/sys/class/gpio/%s/direction", port);
    fd = open(dir_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio direction");
        return -1;
    }
    ret = read(fd, dir_verify, 3);
    if (ret < 0) {
        close(fd);
        dbg_perror("read direction back");
      return -1;
    }

    memcpy(dir, dir_verify, 3);
    close(fd);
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
    char value_path[MAX_OUTPUT] = { '\0' };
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
    char value_path[MAX_OUTPUT] = { '\0' };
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


//******************************************************************************
//  Function:       void get_output_status(void)
//  Description:    Get output status by reading the GPIOs
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//******************************************************************************
unsigned char get_output_status(void)
{
    int  i;
    int  ret;
    unsigned char currentvalue = 0;
    
    // read back level '0': low; '1': high
    char clevel = 0;
  
    currentvalue = 0;
    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_io_s[i+4], &clevel);
        if (ret < 0) {
            continue;
        }
        if(clevel == '0')  // physical ON
        {
            set_bit(&currentvalue, i);
        }
        else if (clevel == '1') //physical OFF
        {
            clear_bit(&currentvalue, i);
        }
    }
    return currentvalue;
}

//******************************************************************************
//  Function:       void alarm_log_email_connection(void )
//  Description:    Store connection to database.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
void alarm_log_email_connection(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[500];
    char body[300];
    char subject[100];
    
    static unsigned char pre_connection_status = 0;
    unsigned char email_notification_on = 0;
    
    if ((pre_connection_status ^ pairio.connection) == 0 )
        return;
    
    pre_connection_status = pairio.connection;
    gpio_set_level(gpio_sysled_s[0], pairio.connection == 1);
    dbg_printf("Status Changed! cur_output_status = %d\n", pairio.connection);
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
    
    //record connection to the table pair_o
    if (pairio.connection) 
        mysql_query(&mysql, "UPDATE pair_io SET connection=1;");
    else 
        mysql_query(&mysql, "UPDATE pair_io SET connection=0;");
    
    if (pairio.alarm) 
    {
        gpio_set_level(gpio_alarm_s[0], pairio.connection == 0 ? 1 : 0);
        snprintf(subject, sizeof(subject), "The connection is %s", pairio.connection ? "On" : "Off");
        
        //log it
        snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('%s');", subject);
        mysql_query(&mysql, s);
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");  

        if (mysql_query(&mysql, "select email from email_cnf;") == 0)  
        {
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                row = mysql_fetch_row(res);
                email_notification_on = (row[0] != NULL) ? atoi(row[0]) : 0;
            }
        }
        if (email_notification_on) 
        {
            // Step 1: Check the number of rows
            snprintf(s, sizeof(s),"SELECT COUNT(*) FROM email_content;");
            mysql_query(&mysql, s);
            MYSQL_RES *result = mysql_store_result(&mysql);
            MYSQL_ROW row = mysql_fetch_row(result);
            int row_count = atoi(row[0]);
            
            // Step 2: If more than 20 rows, delete the oldest ones
            if (row_count >= 20) {
                snprintf(s, sizeof(s),"DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                mysql_query(&mysql, s);
            }
            
            // Step 3: Insert the new row
            snprintf(body, sizeof(body), "The connection between Smart IOs was %s \\n\\nRLH Industries Smart Bidi Device", pairio.connection ? "On" : "Off");
            snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
            mysql_query(&mysql, s);
        }
    }
    else 
    {
       gpio_set_level(gpio_alarm_s[0], 0) ;
    }
    mysql_close(&mysql);  //close mysql connection
    dbg_printf("Status Saved done!\n");
}


//******************************************************************************
//  Function:       void store_log_email_database(void )
//  Description:    Store log and email notifications to database.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
void generate_relay_email(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[800];
    char body[600];
    char subject[100];
    char name[100];
    char status[4];
    
    static unsigned char pre_output_status =0xff;
    //unsigned char cur_output_status = 0x00;
    unsigned char email_notification_on = 0;
    unsigned char diff_bit;
    
    if (previous_relay_status == pre_output_status)
        return;
    
    diff_bit = previous_relay_status ^ pre_output_status;
    pre_output_status = previous_relay_status;
        
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
      
    if (mysql_query(&mysql, "select email from email_cnf;") == 0)  
    {
        res = mysql_store_result(&mysql);
        if (res != NULL) 
        {
            row = mysql_fetch_row(res);
            if (row[0] != NULL) 
                email_notification_on = atoi(row[0]);
            else 
                email_notification_on = 0;
        }
        mysql_free_result(res);
    }
    
    if (!email_notification_on) 
    {
        mysql_close(&mysql);  //close mysql connection
        return;        
    }
        
    for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        if (is_set(diff_bit, i)) 
        {
            if (is_set(pre_output_status, i)) 
                strcpy(status, "On");
            else 
                strcpy(status, "Off");
            
            if (strlen(relaycfg.name[i]) != 0) 
            {
                strncpy(name, relaycfg.name[i], sizeof(name) - 1);
                name[sizeof(name) - 1] = '\0';  // Ensure null-termination
            }
            else 
                snprintf(name, sizeof(name), "Relay_%d", i+1);
            
            if (email_notification_on && relaycfg.email[i]) 
            {
                // Step 1: Check the number of rows
                snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                MYSQL_ROW row = mysql_fetch_row(result);
                int row_count = atoi(row[0]);
                
                // Step 2: If more than 20 rows, delete the oldest ones
                if (row_count >= 20) {
                    snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                    mysql_query(&mysql, s);
                }
                
                // Step 3: Insert the new row
                snprintf(body, sizeof(body), "%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Relay Device", name, status, relaycfg.note[i]);	
                snprintf(subject, sizeof(subject), "%s status was changed", name);
                snprintf(s, sizeof(s), "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM email_content WHERE id NOT IN (SELECT id FROM ( SELECT id FROM email_content ORDER BY id DESC LIMIT 100)a);");  
            }
         }
    }
    mysql_close(&mysql);  //close mysql connection
}

uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


//****************************************************************************
//  Function:
//       void initapp(void)
// 
//  Summary:
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// ************************************************************************* 
void init_app(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    int         i, ret;
    int         status;
    time_t      checktime = 0;
    
    char        clevel = 0;
    char        s[100];
    unsigned char relay_currentvalue = 0x00;
    
    get_pair_para();
    get_input_relay_cfg();
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    /* Query current output states */
    if (mysql_query(&mysql, "SELECT control FROM output LIMIT 4;") == 0)
    {
        res = mysql_store_result(&mysql);
        i = 0;

        while ((row = mysql_fetch_row(res)) && i < 4)
        {
            int control = (row[0] ? atoi(row[0]) : 0);

            char sql_update[128];

            switch (control)
            {
                case 0:     /* OFF */
                case 2:     /* Also OFF according to new rule */
                    /* Update DB: status = 0 */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 0 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    /* Hardware OFF */
                    //clear_bit(&relay_currentvalue, i);
                    gpio_set_level(gpio_led_s[i+4], 0);
                    gpio_set_level(gpio_io_s[i+4], 0);
                    break;

                case 1:     /* ON */
                    /* Update DB: status = 1 */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 1 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    /* Hardware ON */
                    set_bit(&relay_currentvalue, i);
                    gpio_set_level(gpio_led_s[i+4], 1);
                    gpio_set_level(gpio_io_s[i+4], 1);
                    break;

                default:    /* Any unexpected value → treat as OFF */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 0 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    //clear_bit(&relay_currentvalue, i);
                    gpio_set_level(gpio_led_s[i+4], 0);
                    gpio_set_level(gpio_io_s[i+4], 0);
                    break;
            }

            i++;
        }

        mysql_free_result(res);
    }
    
    previous_relay_status = relay_currentvalue;  
    
    pairio.connection = 0;
    gpio_set_level(gpio_alarm_s[0], 0);
    gpio_set_level(gpio_sysled_s[0], 0);    
     
    unsigned char current_input_value = 0;
    checktime = time(NULL);
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_io_s[i], &clevel);
        if (ret < 0) {
           continue;
        }
        if(clevel == '0')  // physical ON
        {    
            if (inputcfg.invert[i]) 
                clear_bit(&current_input_value, i);
            else 
                set_bit(&current_input_value, i);
        }
        else if (clevel == '1') //physical OFF
        {
            if (inputcfg.invert[i]) 
               set_bit(&current_input_value, i);
            else 
               clear_bit(&current_input_value, i);
        }
    }
    
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) {
        recent_input_status.status[i] = is_set(current_input_value, i);  
        gpio_set_level(gpio_led_s[i], recent_input_status.status[i]) ;  //setup Channel LED
        recent_input_status.t[i] = checktime;
        snprintf(s, sizeof(s), "UPDATE input SET status=%d where id=%d", recent_input_status.status[i], i); 
        mysql_query(&mysql, s);
    }
    recent_input_status.currentvalue = current_input_value;
    mysql_query(&mysql, "UPDATE pair_io SET connection = 0;");
    mysql_close(&mysql);  //close mysql connection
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
//     void sync_remote_unit_status(void)
//
//  Summary:Pair to the input sensor and build connection between the input and the relay.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: None.
// *************************************************************************
void sync_remote_unit_status(void)
{
    static int step = 0;
    if (pairing_changed) {
        switch (step) {
            case 0:
                client_2_remote_unit_by_tcp();
                step = 1;
                break;
            case 1:
                client_2_remote_unit_by_ssl();
                step = 2;
                break;
            case 2:
                server_2_remote_unit_by_tcp();
                step = 3;
                break;
            case 3:
                server_2_remote_unit_by_ssl();
                step = 4;
                break;
            case 4:
                pairing_changed = false;
                cleanup_all_network_resources();
                step = 0;
                break;
            default:
                pairing_changed = false; 
                step = 0;
                break;
        }
    }
    else {
        client_2_remote_unit_by_tcp();
        client_2_remote_unit_by_ssl();
        
        server_2_remote_unit_by_tcp();
        server_2_remote_unit_by_ssl();
    }
}

//****************************************************************************
//  Function:
//     int build_message(char *buff)
//
//  Summary:    build a meaasge to be sent.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  1:successfully, 0:no message;
//  Remarks: 
// *************************************************************************
int build_message(char *buffer)
{
    int           i;
    int           diff;
    static unsigned char lasttime_input_status = 0xff;
  
    diff = lasttime_input_status ^ recent_input_status.currentvalue;
    
    if (diff == 0)     
        return 0;
    lasttime_input_status = recent_input_status.currentvalue;
    
    buffer[0] = 0x1a; //message begin marker
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
        buffer[2*i+1] = inputcfg.pair[i] | 0x30;
        buffer[2*i+2] = recent_input_status.status[i] | 0x30;
    }
    
    for (i=4; i<8; i++) 
    {
        buffer[2*i+1] =  0x30;
        buffer[2*i+2] =  0x30;
    }
    buffer[17] = 0x1c; //message end marker    
    return 1;
}

//****************************************************************************
//  Function:
//     void server_2_remote_unit_by_tcp(void)
//
//  Summary:receive message from input sensor by TCP / Encrypto TCP
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
void server_2_remote_unit_by_tcp(void)
{
    static enum _tcpState
    {
        SM_SERVER_PREPARE = 0,
        SM_CHECK_UPDATED,
        SM_CREATE_SOCK,
        SM_BIND,
        SM_LISTEN,
        SM_OPERATION,
        SM_CLOSE_SOCK
    } tcpstate = SM_SERVER_PREPARE;
    
    static struct sockaddr_in server_addr,client_addr,parter_addr;
    static int                client_len;
    struct sockaddr_in        new_client_addr;
    
    static time_t checktime;
    static uint64_t last_rx_activity_time = 0;
    
    int wlen;
    int k, i,rc, on=1;
    
    struct timeval timeout;  
    
    char rxbuff[50] = {0};
    
    static char  buffer[20] = {0x30};
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    static int timeout_cnt = 0;
    
    if (pairing_changed) {
        //pairing_changed = false;
        cleanup_all_network_resources();
        tcpstate = SM_SERVER_PREPARE;
        return;
    }
        
    
    if (!(pairio.pair == 1 && pairio.type == 1 && pairio.crypto == 0))
    {
        if (server_tcp_listen_fd != -1) {
            close(server_tcp_listen_fd);
            server_tcp_listen_fd = -1;
            dbg_printf("Closed server listen fd\n");
        }
        
        if (server_tcp_conn_fd != -1) {
            close(server_tcp_conn_fd);
            server_tcp_conn_fd = -1;
            dbg_printf("Closed server connection fd\n");
        }
        return;        
    }
    

    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairio.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        dbg_printf("Didn't get message from peer on time\n");
        tcpstate = SM_CLOSE_SOCK;
    }
    
    // If no RX activity in last 10s, assume connection lost
    //if (pairio.connection && (time(NULL) - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
    //    dbg_printf("last_rx_activity_time > 10s\n"); 
    //    tcpstate = SM_CLOSE_SOCK;
    //}
    dbg_printf("It is here in  server tcp, tcpstate=%d \n", tcpstate);
    switch (tcpstate)
    {
        case SM_SERVER_PREPARE:
            server_tcp_listen_fd = -1; 
            server_tcp_conn_fd = -1;
            tcpstate = SM_CREATE_SOCK;
            break;

        case SM_CREATE_SOCK:
            if((server_tcp_listen_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_SERVER_PREPARE;
            }
            rc = setsockopt(server_tcp_listen_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(server_tcp_listen_fd);
                server_tcp_listen_fd = -1;
                break;
            }
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairio.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            bzero(&parter_addr, sizeof(struct sockaddr_in));
            parter_addr.sin_port = htons(pairio.tcpport);
            parter_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            checktime = time(NULL);
            tcpstate = SM_BIND;
            //dbg_printf("create tcp socket successfully!\n");
            break;
        case SM_BIND:
            //bind; if sucess return 0, otherwise return SOCKET_ERROR
            if (bind(server_tcp_listen_fd, (struct sockaddr *)&server_addr, sizeof(struct sockaddr_in)) < 0)
            {
                if (time(NULL) - checktime > 5)
                {
                    tcpstate = SM_CLOSE_SOCK;
                    dbg_printf("SM_BIND failed\n"); 
                }
                break;
            }
            checktime = time(NULL);
            tcpstate = SM_LISTEN;
            dbg_printf("SM_BIND\n");
            break;
        case SM_LISTEN:
            //if (listen(server_tcp_listen_fd, FD_SETSIZE) < -1)  //backlog=8
            if (listen(server_tcp_listen_fd, 1) == -1)  //backlog = 1
            {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            dbg_printf("SM_LISTEN\n");
            fcntl(server_tcp_listen_fd, F_SETFL, fcntl(server_tcp_listen_fd, F_GETFL) | O_NONBLOCK);  //Set the server_tcp_listen_fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(server_tcp_listen_fd, &active_fd_set);
            timeout_cnt = 0;
            tcpstate = SM_OPERATION;
            break;
        case SM_OPERATION:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(server_tcp_listen_fd, &active_fd_set);
            read_fd_set = active_fd_set;   //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set;  //every loop, we need assign write_fd_set again
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                  dbg_perror ("select");
                  tcpstate = SM_CLOSE_SOCK;
                  return;
            }
            else if (rc == -1 && errno == EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("errno = %d\n",errno);
                //if (errno != EINTR)
                tcpstate = SM_CHECK_UPDATED;
                return;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout in server tcp\n");
                if (timeout_cnt < 5) {
                    usleep(10000); // Sleep 10ms on timeout to prevent spinning
                    tcpstate = SM_CHECK_UPDATED;
                    timeout_cnt++;
                }
                else {
                    tcpstate = SM_CLOSE_SOCK; 
                    timeout_cnt = 0;
                }
                return;
            }
            else {
                if (server_tcp_conn_fd == -1) {
                    dbg_printf("It is accepted server_tcp_conn_fd = %d\n", server_tcp_conn_fd);
                    if ( FD_ISSET (server_tcp_listen_fd, &read_fd_set)) {
                        //Connection request on original socket.
                        client_len = sizeof(client_addr);
                        server_tcp_conn_fd = accept(server_tcp_listen_fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                        
                        if (server_tcp_conn_fd > 0) {
                            
                            if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr)
                            {
                                fcntl(server_tcp_conn_fd, F_SETFL, fcntl(server_tcp_conn_fd, F_GETFL) | O_NONBLOCK);  //Set the server_tcp_conn_fd to no-block  
                                FD_SET (server_tcp_conn_fd, &active_fd_set);
                                last_rx_activity_time = now_ms;
                                pairio.connection = 1;
                            }
                            else 
                            {
                                close(server_tcp_conn_fd);
                                server_tcp_conn_fd = -1;
                            }
                        }
                    }
                }
                else {
                    if (FD_ISSET (server_tcp_conn_fd, &read_fd_set))           
                    {    
                        dbg_printf("It is reading server_tcp_conn_fd\n");
                        wlen = recv(server_tcp_conn_fd, rxbuff, sizeof(rxbuff), 0);
                        
                        if (wlen > 0)
                        {
                            if (process_income_message(rxbuff)) {
                                #ifdef DEBUG
                                dbg_printf("\n");
                                for (i=0;i<wlen;i++) {
                                   dbg_printf("%x ", rxbuff[i]);
                                   if (rxbuff[i] == 0x1c) dbg_printf("\n");
                                }
                                #endif
                                last_rx_activity_time = now_ms;
                                pairio.connection = 1;
                            }
                        }
                        else if (wlen < 0) {
                            dbg_printf("Connection closed by peer or no data received.\n");
                            FD_CLR(server_tcp_conn_fd, &read_fd_set);
                            FD_CLR(server_tcp_conn_fd, &write_fd_set);
                            FD_CLR(server_tcp_conn_fd, &active_fd_set);
                            tcpstate = SM_CLOSE_SOCK;
                            break;
                        }
                    }
                    
                    if (FD_ISSET (server_tcp_conn_fd, &write_fd_set))//for testing the other side still is live.
                    {
                        //newmessage = build_message(buffer);
                        dbg_printf("It is writing server_tcp_conn_fd\n");
                        if (is_new_message_ready == true) {
                            dbg_printf("Sent out new message to sync\n");
                            wlen = send(server_tcp_conn_fd, message_buffer, MSGLENGTH, 0);
                            if (wlen == MSGLENGTH) 
                            { //succefully
                                is_new_message_ready =  false;
                            }
                            else 
                            {
                                tcpstate = SM_CLOSE_SOCK;
                                FD_CLR(server_tcp_conn_fd, &read_fd_set);
                                FD_CLR(server_tcp_conn_fd, &write_fd_set);
                                FD_CLR(server_tcp_conn_fd, &active_fd_set);
                                break;
                            }
                        }
                    }
                    tcpstate = SM_CHECK_UPDATED;
                }
            }            
            break;

        case SM_CHECK_UPDATED:
            tcpstate = SM_OPERATION;
            break;
            
        case SM_CLOSE_SOCK:
            if (server_tcp_listen_fd != -1) {
                close(server_tcp_listen_fd);
                server_tcp_listen_fd = -1;
                dbg_printf("Closed server listen fd\n");
            }
            
            if (server_tcp_conn_fd != -1) {
                close(server_tcp_conn_fd);
                server_tcp_conn_fd = -1;
                dbg_printf("Closed server connection fd\n");
            }
            FD_CLR(client_tcp_fd, &read_fd_set);
            FD_CLR(client_tcp_fd, &write_fd_set);
            FD_CLR(client_tcp_fd, &active_fd_set);
            pairio.connection = 0;
            tcpstate = SM_SERVER_PREPARE;
            dbg_printf("close socket\n");
            break;
          
       default:
           break;
    }
}

//****************************************************************************
//  Function:
//     long get_ssl_socket(int fd )
//
//  Summary:  Get the SSL socket handler which was attached the accepted socket fd from the map<int,long>
//  Description:
//  PreCondition: None
//  parameters: 
//  return: SSL socket handle pointer 
//  Remarks: 
//*************************************************************************
//long get_ssl_socket(int fd )
//{
//    map<int, long>::iterator it = mapSSLSocket.find(fd);
//    if (it != mapSSLSocket.end() )
//        return it->second;
//    return 0;
//}

//****************************************************************************
//  Function:
//     void erase_ssl_socket(int fd)
//
//  Summary:To erase th SSL socket handler point which was associated with fd from the map<>
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
//void erase_ssl_socket(int fd)
//{
//    map<int, long>::iterator key = mapSSLSocket.find(fd);
//    if(key != mapSSLSocket.end())
//    {
//        mapSSLSocket.erase(key);
//    }
//}


//****************************************************************************
//  Function:
//     void close_ssl_socket(void)
//
//  Summary:to close all SSL sockets which stored in the map<>
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
//void close_ssl_socket(void)
//{
//    map<int, long>::iterator it;
//    if (mapSSLSocket.empty())
//        return;
//    for(it = mapSSLSocket.begin(); it != mapSSLSocket.end();)
//    {
//        SSL_shutdown((SSL*)it->second);  
//        SSL_free((SSL*)it->second);
//        mapSSLSocket.erase(it++);
//    }
//}

//****************************************************************************
//  Function:
//     void recv_sensorstatus_by_ssl(void)
//
//  Summary:Receive message from input sensor by SSL
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void server_2_remote_unit_by_ssl(void)
{
    static enum _sslState
    {
        SM_SSL_PREPARE = 0,
        SM_SSL_INIT,
        SM_SSL_CREATE_SOCK,
        SM_SSL_BIND,
        SM_SSL_LISTEN,
        SM_SSL_ACCEPT,
        SM_SSL_OPERATION,
        SM_SSL_CHECK_UPDATED,
        SM_SSL_CLOSE_SOCK
    } sslstate = SM_SSL_INIT;
    
    static struct sockaddr_in server_addr,client_addr;
    static struct sockaddr_in parter_addr;
    static struct sockaddr_in newparter_addr;
    
    int client_len;
    int k, i, max_sd;
    
    static time_t checktime;
    static uint64_t last_rx_activity_time = 0;
    
    int rc, on;
    
    struct timeval timeout;
    
    char buffer[50];
    int wlen;
    
    int client_sockets[MAX_CLIENTS];
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    static int timeout_cnt = 0;
    
    if (pairing_changed) {
        //pairing_changed = false;
        cleanup_all_network_resources();
        sslstate = SM_SSL_PREPARE;
        return;
    }    
    
    if (!(pairio.pair == 1 && pairio.type == 1 && pairio.crypto == 1))
    {
        if (server_ssl_fd != -1) {
            close(server_ssl_fd);
            server_ssl_fd = -1;
            dbg_printf("Closed server ssl listen fd\n");
        }
        
        if (server_ssl_conn_fd != -1) {
            close(server_ssl_conn_fd);
            server_ssl_conn_fd = -1;
            dbg_printf("Closed server ssl conn fd\n");
        }
        
        if (server_ssl != NULL) {
            SSL_shutdown(server_ssl);
            SSL_free(server_ssl);
            server_ssl = NULL;
            dbg_printf("Cleaned server_ssl\n");
        }
        
        if (server_ctx != NULL) {
            SSL_CTX_free(server_ctx);
            server_ctx = NULL;
            dbg_printf("Cleaned Server SSL context\n");
        }
        
        return;        
    }
    
    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairio.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        sslstate = SM_SSL_CLOSE_SOCK;
    }
    
    //dbg_printf("sslstate = %d \n", sslstate);
    switch (sslstate)
    {
        case SM_SSL_PREPARE:
           if (server_ssl_fd != -1) 
               sslstate = SM_SSL_ACCEPT;
           else 
               sslstate = SM_SSL_INIT;
           break;
       
        case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            server_ssl_conn_fd = -1;
            server_ssl_fd = -1;
            SSL_load_error_strings();
            OpenSSL_add_ssl_algorithms();
            server_ctx = SSL_CTX_new( TLS_server_method() );
            if (NULL == server_ctx) 
            {
                 //sslstate = SM_SSL_PREPARE;
                 dbg_printf("SM_SSL_INIT 2\n");
                 break;
            }
            if (SSL_CTX_use_certificate_file(server_ctx, "/etc/ssl/output/certs/server.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(server_ctx);
                server_ctx = NULL;
                break;
            }
            if (SSL_CTX_use_PrivateKey_file(server_ctx, "/etc/ssl/output/certs/server.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(server_ctx);
                server_ctx = NULL;
                break;
            }
            SSL_CTX_set_mode(server_ctx, SSL_MODE_AUTO_RETRY);
            sslstate = SM_SSL_CREATE_SOCK;
            dbg_printf("SM_SSL_INIT 3\n");
            break;
          
        case SM_SSL_CREATE_SOCK: //create a normal socket
            dbg_printf("SM_SSL_CREATE_SOCK\n");
            
            if((server_ssl_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                printf("Socket creation failed: %s\n", strerror(errno));
                SSL_CTX_free(server_ctx);
                server_ctx = NULL;
                server_ssl_fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
             dbg_printf("server_ssl_fd=%d, error:%d\n",server_ssl_fd, errno); 
            //Permits multiple AF_INET or AF_INET6 sockets to be bound to an identical socket address.
            on = 1;
            rc = setsockopt(server_ssl_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(server_ctx);
                server_ctx = NULL;
                close(server_ssl_fd);
                server_ssl_fd = -1;
                break;
            } 
            sslstate = SM_SSL_BIND;
            checktime = time(NULL);
            break;
          
        case SM_SSL_BIND:
            dbg_printf("SM_SSL_BIND\n"); 
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairio.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            parter_addr.sin_port = htons(pairio.tcpport);
            parter_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            
            rc = bind (server_ssl_fd, (struct sockaddr *) &server_addr, sizeof(struct sockaddr_in));
            if (rc < 0)   
            {
               if (time(NULL) - checktime > 5)
               {
                      close(server_ssl_fd);
                      server_ssl_fd = -1;
                      if (server_ctx != NULL) 
                      {
                         SSL_CTX_free(server_ctx);
                         server_ctx = NULL;
                      }
                      sslstate = SM_SSL_PREPARE;
                      dbg_printf("SM_SSL_BIND failed, server_ssl_fd=%d, value:%d\n",server_ssl_fd, errno); 
               }
               break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            dbg_printf("SM_SSL_BIND done\n"); 
            break;
         
        case SM_SSL_LISTEN: 
            dbg_printf("SM_SSL_LISTEN\n"); 
            if (listen(server_ssl_fd, 1) == -1)  
            {
                if (time(NULL) - checktime > 5) 
                {
                    close(server_ssl_fd);
                    server_ssl_fd = -1;
                    if (server_ctx != NULL) 
                    {
                       SSL_CTX_free(server_ctx);
                       server_ctx = NULL;
                    }
                    sslstate = SM_SSL_PREPARE;
                }
                break;
            }
            
            fcntl(server_ssl_fd, F_SETFL, fcntl(server_ssl_fd, F_GETFL) | O_NONBLOCK);  //Set the server_ssl_fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(server_ssl_fd, &active_fd_set);
            sslstate = SM_SSL_ACCEPT;
            break;
        case SM_SSL_ACCEPT:
        case SM_SSL_OPERATION:
            //dbg_printf("SM_SSL_ACCEPT\n");        
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(server_ssl_fd, &active_fd_set);
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set; 
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                 dbg_perror ("select");
                 if (server_ssl_fd != -1) {
                    close(server_ssl_fd);
                    server_ssl_fd = -1;
                 }
                 if (server_ctx != NULL) 
                 {
                    SSL_CTX_free(server_ctx);
                    server_ctx = NULL;
                 }
                 sslstate = SM_SSL_CHECK_UPDATED;
                 break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                 sslstate = SM_SSL_CHECK_UPDATED;
                 dbg_printf("RUNNING here step 1\n");
                 break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout\n");
                if (timeout_cnt < 5) {
                    usleep(10000); // Sleep 10ms on timeout to prevent spinning
                    sslstate = SM_SSL_CHECK_UPDATED;
                    timeout_cnt++;
                }
                else {
                    sslstate = SM_SSL_CLOSE_SOCK;
                    timeout_cnt = 0;
                }
                break;
            }
            else {
                // Service all the sockets with input pending.
                if (server_ssl_conn_fd == -1) {
                    if (FD_ISSET (server_ssl_fd, &read_fd_set))
                    {
                        //Connection request on original socket.
                        client_len = sizeof(client_addr);
                        server_ssl_conn_fd = accept(server_ssl_fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                        if (server_ssl_conn_fd >= 0) {
                            if (parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                            {
                                close(server_ssl_conn_fd);
                                server_ssl_conn_fd = -1;
                                sslstate = SM_SSL_CHECK_UPDATED;
                                return;
                                //continue;
                            }
                            //dbg_printf("RUNNING here step 3\n");
                            
                            server_ssl = SSL_new (server_ctx);
                            SSL_set_fd (server_ssl, server_ssl_conn_fd);
                            
                            k = SSL_accept (server_ssl);
                            if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                            {
                                fcntl(server_ssl_conn_fd, F_SETFL, fcntl(server_ssl_conn_fd, F_GETFL) | O_NONBLOCK);  //Set the server_ssl_conn_fd to no-block
                                FD_SET (server_ssl_conn_fd, &active_fd_set);
                                pairio.connection = 1;
                                last_rx_activity_time = now_ms;
                                //break; 
                            }  
                        }
                    }
                }
                else {
                    if (FD_ISSET(server_ssl_conn_fd, &read_fd_set))
                    {
                        checktime = time(NULL);
                        while (true) 
                        {
                            wlen = SSL_read((SSL*)server_ssl, buffer, 18);
                            if (wlen > 0 || (time(NULL) - checktime > 2)) 
                                break;
                            //usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        //dbg_printf("read %d data\n ", wlen);
                        if (wlen > 0) { 
                        //The read operation was successful
                               #if defined (DEBUG)
                               for (int c=0;c<wlen;c++)
                               {
                                  dbg_printf("%x ", buffer[c]);
      	                          if (buffer[c] == 0x1c) dbg_printf("\n");
                               }
                               #endif
                               process_income_message(buffer);
                               last_rx_activity_time = now_ms;  // Update last activity time
                               pairio.connection = 1;
                        }
                        else if (wlen < 0) {
                             dbg_printf("This socket can not be reached!\n");
                             FD_CLR (server_ssl_conn_fd, &read_fd_set);
                             FD_CLR (server_ssl_conn_fd, &write_fd_set);
                             FD_CLR (server_ssl_conn_fd, &active_fd_set);
                             sslstate = SM_SSL_CLOSE_SOCK;
                             break;
                        } 
                    }
                    
                    if (FD_ISSET (server_ssl_conn_fd, &write_fd_set))
                    {
                        if (is_new_message_ready == true) {
                            wlen = SSL_write((SSL*)server_ssl, message_buffer, MSGLENGTH);
                            if (wlen > 0) {
                                is_new_message_ready = false;
                            }
                            else if (wlen < 0) {
                                FD_CLR (server_ssl_conn_fd, &read_fd_set);
                                FD_CLR (server_ssl_conn_fd, &write_fd_set);
                                FD_CLR (server_ssl_conn_fd, &active_fd_set);
                                sslstate = SM_SSL_CLOSE_SOCK;
                                break;
                            }
                        }
                    }
                }
                sslstate = SM_SSL_CHECK_UPDATED;
            }
            //break;
        case SM_SSL_CHECK_UPDATED:
            sslstate = SM_SSL_ACCEPT;
            break;
          
        case SM_SSL_CLOSE_SOCK:
            if (server_ssl_fd != -1) {
                close(server_ssl_fd);
                server_ssl_fd = -1;
                dbg_printf("Closed server ssl listen fd\n");
            }
            
            if (server_ssl_conn_fd != -1) {
                close(server_ssl_conn_fd);
                server_ssl_conn_fd = -1;
                dbg_printf("Closed server ssl conn fd\n");
            }
            
            if (server_ssl != NULL) {
                SSL_shutdown(server_ssl);
                SSL_free(server_ssl);
                server_ssl = NULL;
                dbg_printf("Cleaned server_ssl\n");
            }
            
            if (server_ctx != NULL) {
                SSL_CTX_free(server_ctx);
                server_ctx = NULL;
                dbg_printf("Cleaned Server SSL context\n");
            }
            FD_CLR(client_tcp_fd, &read_fd_set);
            FD_CLR(client_tcp_fd, &write_fd_set);
            FD_CLR(client_tcp_fd, &active_fd_set);
            pairio.connection = 0;
            sslstate = SM_SSL_PREPARE;
            break;
       default: 
            sslstate = SM_SSL_CLOSE_SOCK;
            break;
    }
}

/****************************************************************************
  Function:
     void client_2_remote_unit_by_tcp(void)

  Summary:many (up to 8) relay(acts as client) receive message from single input sensor (acts as server)
  Description:
  PreCondition: None
  parameters: 
  return:  None 
  Remarks: 
 *************************************************************************/
void client_2_remote_unit_by_tcp(void)
{
    static enum _tcpState
    {
        SM_TCP_PREPARE = 0,
        SM_CREATE_SOCK,
        SM_CONNECT,
        SM_CHECK_UPDATED,
        SM_RECEIVE_SEND_DATA,
        SM_CLOSE_SOCK
    } tcpstate = SM_TCP_PREPARE;
    
    static struct sockaddr_in server_addr;
    struct sockaddr_in        new_server_addr;
    char buffer[20] = "0x30";
    char rxbuffer[20];
    
    int i, wlen, rc, on=1;
    
    int error;
    bool ret;
    
    struct timeval timeout; 
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    char          tbuffer[10] = {0x30};
    static int timeout_cnt = 0;
    
    if (pairing_changed) {
        //pairing_changed = false;
        cleanup_all_network_resources();
        tcpstate = SM_TCP_PREPARE;
        return;
    }
    
    if (!(pairio.pair == 1 && pairio.type == 0 && pairio.crypto == 0 )) {
        if (client_tcp_fd != -1) {
            close(client_tcp_fd);
            client_tcp_fd = -1;
            dbg_printf("Closed global socket fd\n");
        }
        return;        
    }
    
    uint64_t now_ms = get_milliseconds();
    
    if (pairio.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        dbg_printf("Didn't get message from peer on time\n");
        tcpstate = SM_CLOSE_SOCK;
    }
    dbg_printf("It is here in client_tcp, tcpstate=%d \n", tcpstate);
    switch (tcpstate)
    {
       case SM_TCP_PREPARE:
            client_tcp_fd = -1;
            tcpstate = SM_CREATE_SOCK;
            dbg_printf("Goto create socket, and working as a CLIENT TCP\n");
            break;
       case SM_CREATE_SOCK:
       	    if((client_tcp_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                dbg_perror("create tcp socket error!\n"); 
                break;
            }
            rc = setsockopt(client_tcp_fd, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(client_tcp_fd);
                break;
            } 
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairio.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            pairio.connection = 0;
            //fcntl(client_tcp_fd, F_SETFL, fcntl(client_tcp_fd, F_GETFL) | O_NONBLOCK);  //Set the client_tcp_fd to no-block
            tcpstate = SM_CONNECT;
            break;
            
       case SM_CONNECT:
            if(connect(client_tcp_fd,(struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) 
            {
                dbg_perror("create tcp socket error!"); 
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                tcpstate = SM_CLOSE_SOCK;
                break;                
            }
    
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(client_tcp_fd, &active_fd_set);
            tcpstate = SM_RECEIVE_SEND_DATA;
            break;     
       case SM_RECEIVE_SEND_DATA:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set;
            rc = select (client_tcp_fd + 1, &read_fd_set, &write_fd_set,  NULL, &timeout);
            if (rc < 0 && errno != EINTR)
            {
                dbg_perror ("select");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("errno = %d, client_tcp_fd = %d\n",errno, client_tcp_fd);
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout in client TCP\n");
                if (timeout_cnt < 6) {
                    usleep(20000); // Sleep 10ms on timeout to prevent spinning
                    tcpstate = SM_CHECK_UPDATED;
                    timeout_cnt++;
                }
                else {
                    timeout_cnt = 0;
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            else if (rc >= 0)
            {
                if (FD_ISSET(client_tcp_fd, &read_fd_set))
                {
                    wlen = recv(client_tcp_fd, rxbuffer, MSGLENGTH, 0);
                    
                    if (wlen > 0) 
                    {
                        if (process_income_message(rxbuffer)) {
                            #ifdef DEBUG 
                            if (rxbuffer[0] == 0x1a) {
                                dbg_printf("\nReceived sync data! ");
                                for (i = 0; i < wlen; i++) 
                                {
                                    dbg_printf("%x ", rxbuffer[i]);
                                    if (rxbuffer[i] == 0x1c) dbg_printf("\n");
                                }
                            }
                            #endif 
                            
                            tcpstate = SM_CHECK_UPDATED;
                            pairio.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                        tcpstate = SM_CHECK_UPDATED;
                    }
                    else if (wlen < 0) {
                        dbg_printf("recv() error: %s\n", strerror(errno));
                        //close(client_tcp_fd);
                        FD_CLR(client_tcp_fd, &read_fd_set);
                        FD_CLR(client_tcp_fd, &write_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                    }
                }

                
                if (FD_ISSET (client_tcp_fd, &write_fd_set))//for testing the other side still is live.
                {
                    //newmessage = build_message(buffer);
                    
                    if (is_new_message_ready == false)
                    {
                        tcpstate = SM_CHECK_UPDATED;
                        break;
                    }
                    dbg_printf("Sent out new message to sync from Client\n");
                    wlen = send(client_tcp_fd, message_buffer, MSGLENGTH, 0);
                    if (wlen == MSGLENGTH) 
                    { //succefully
                        tcpstate = SM_CHECK_UPDATED;
                        is_new_message_ready =  false;
                    }
                    else 
                    {
                        tcpstate = SM_CLOSE_SOCK;
                        FD_CLR(client_tcp_fd, &read_fd_set);
                        FD_CLR(client_tcp_fd, &write_fd_set);
                    }
                }
                break;
              }
            break;
       
        case SM_CHECK_UPDATED:
            tcpstate = SM_RECEIVE_SEND_DATA;
            break;
    
        case SM_CLOSE_SOCK:
            if (client_tcp_fd != -1) {
                // Clear from fd_sets before closing
                FD_CLR(client_tcp_fd, &read_fd_set);
                FD_CLR(client_tcp_fd, &write_fd_set);
                FD_CLR(client_tcp_fd, &active_fd_set);
                close(client_tcp_fd);
                client_tcp_fd = -1;
                dbg_printf("Closed global socket fd\n");
            }
            pairio.connection = 0;
            tcpstate = SM_TCP_PREPARE;
            break;
          
      default:
           break;
    }
}


//****************************************************************************
//  Function:
//     void manyrelaytosingleinput__by_ssl(void)
//
//  Summary:many (up to 1024) relay(acts as client) receive message from single input 
//            sensor (acts as server) by ssl.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void client_2_remote_unit_by_ssl(void)
{
    static enum _tcpState
    {
        SM_SSL_PREPARE = 0,
        SM_SSL_INIT,
        SM_CREATE_SOCK,
        SM_SSL_CREATE_SOCK,
        SM_CONNECT,
        SM_SSL_CONNECT,
        SM_SSL_CHECK_UPDATED,
        SM_SSL_SEND_DATA,
        SM_SSL_CLOSE_SOCK
    } ssl_tcp_state = SM_SSL_PREPARE;

    static struct sockaddr_in server_addr;
    struct sockaddr_in        new_server_addr;
    static char               buffer[20] = "0x30";
    char rxbuffer[50];
    int                       seed_int[100];
    
    int                       wlen;

    int                       error = -1;
    bool                      ret = false;

    
    
    struct timeval            timeout;
    
    int                       rc, on = 1, optval;
    socklen_t                 optlen;
    
    int                       newmessage;
    static time_t checktime;
    static uint64_t last_rx_activity_time = 0;
    static int timeout_cnt = 0;
    
    
    if (pairing_changed) {
        //pairing_changed = false;
        cleanup_all_network_resources();
        ssl_tcp_state = SM_SSL_PREPARE;
        return;
    }
    
    if (!(pairio.pair == 1 && pairio.type == 0 && pairio.crypto == 1)) {
        if (client_ssl_fd != -1) {
            close(client_ssl_fd);
            client_ssl_fd = -1;
        }
        
        if (ssl != NULL) {
            SSL_shutdown(ssl);
            SSL_free(ssl);
            ssl = NULL;
            dbg_printf("Cleaned ssl\n");
        }
        
        if (client_ctx != NULL) {
            SSL_CTX_free(client_ctx);
            client_ctx = NULL;
            dbg_printf("Cleaned Client SSL context\n");
        }
        
        return;        
    }
    
    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairio.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
    }
    
    // If no RX activity in last 10s, assume connection lost
    //if (pairio.connection && (time(NULL) - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
    //    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
    //}
    
    switch (ssl_tcp_state)
    {
        case SM_SSL_PREPARE:
            ssl_tcp_state = SM_SSL_INIT;
            //break;
            
        case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            SSL_load_error_strings();
            OpenSSL_add_ssl_algorithms();
            client_ctx = SSL_CTX_new( TLS_client_method() );
            if (NULL == client_ctx) 
            {
                 break;
            }
            // Load CA certificate to verify server
            if (!SSL_CTX_load_verify_locations(client_ctx, "/etc/ssl/input/certs/ca.crt", NULL)) {
                ERR_print_errors_fp(stderr);
                if (NULL != client_ctx) 
                   SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                break;
            }
            
            // Load client certificate and private key
            if (SSL_CTX_use_certificate_file(client_ctx, "/etc/ssl/input/certs/client.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                break;
            }
            if (SSL_CTX_use_PrivateKey_file(client_ctx, "/etc/ssl/input/certs/client.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                break;
            }
            ssl_tcp_state = SM_CREATE_SOCK;
            //break;     
                
        case SM_CREATE_SOCK: //create a normal socket
            if((client_ssl_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                ssl_tcp_state = SM_SSL_PREPARE;
                break;
            }
            
            rc = setsockopt(client_ssl_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                close(client_ssl_fd);
                client_ssl_fd = -1;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(client_ssl_fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                close(client_ssl_fd);
                client_ssl_fd = -1;
                break;
            }
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairio.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            ssl_tcp_state = SM_SSL_CREATE_SOCK;
            //break;    
            
        case SM_SSL_CREATE_SOCK:
            dbg_printf("SSL create socket\n");
            ssl = SSL_new(client_ctx);    // create a sink.ssl socket
            if (NULL == ssl) {
                dbg_perror("SSL_new fail!\n");
                break;
            }
            
            if (0 >= SSL_set_fd (ssl, client_ssl_fd)) //apply a sink.ssl socket 
            {    
                dbg_perror("Attach to Line fail!\n");
                break;
            }
            ssl_tcp_state = SM_CONNECT;
            //fcntl(client_ssl_fd, F_SETFL, fcntl(client_ssl_fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            //break;                                

        case SM_CONNECT:  // Normal non-blocking connect
        {
            rc = connect(client_ssl_fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
        
            if (rc < 0) {
                if (errno != EINPROGRESS) {
                    perror("connect");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                // Connection is in progress, wait for writability
                FD_ZERO(&write_fd_set);
                FD_SET(client_ssl_fd, &write_fd_set);
                timeout.tv_sec = 5;
                timeout.tv_usec = 0;
        
                rc = select(client_ssl_fd + 1, NULL, &write_fd_set, NULL, &timeout);
                if (rc < 0) {
                    // rc == 0: timeout, rc < 0: select error
                    fprintf(stderr, "Connection timeout or error\n");
                    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
                else if (rc == 0) {
                    if (timeout_cnt < 6) {
                        usleep(20000); // Sleep 10ms on timeout to prevent spinning
                        ssl_tcp_state = SM_CONNECT;
                        timeout_cnt++;
                    }
                    else {
                        timeout_cnt = 0;
                        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    }    
                }
        
                // Check the result of the connection
                optlen = sizeof(optval);
                if (getsockopt(client_ssl_fd, SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0) {
                    perror("getsockopt");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                if (optval != 0) {
                    fprintf(stderr, "Socket error after select: %s\n", strerror(optval));
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
            }
        
            // Connection is successfully established
            dbg_printf("Successfully connected\n");
            ssl_tcp_state = SM_SSL_CONNECT;
            break;
        }
        case SM_SSL_CONNECT:
             if (SSL_connect(ssl) != 1) 
             {
                 FD_ZERO(&read_fd_set);
                 FD_SET(client_ssl_fd, &read_fd_set);
                 timeout.tv_sec = 1; 
                 timeout.tv_usec = 5000;
                 rc = select (client_ssl_fd + 1, &read_fd_set, NULL, NULL, &timeout);
                 if (rc < 0 && rc != -1)
                 {
                     dbg_perror ("select SSL");
                     ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                     break;
                 }
                 else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
                 {
                     dbg_perror ("select SSL");
                     break;
                 }
                 else if (rc == 0 ) //timeout
                 {
                     ssl_tcp_state = SM_CONNECT;
                     dbg_printf("Timeout SSL connected\n");
                     break;
                 }
            }
            pairio.connection = 1;
            last_rx_activity_time = now_ms; //time(NULL);
            ssl_tcp_state = SM_SSL_SEND_DATA;
            timeout_cnt = 0;
               //break;      
             
         case SM_SSL_SEND_DATA:
            FD_ZERO(&write_fd_set);
            FD_SET(client_ssl_fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(client_ssl_fd, &read_fd_set);
            timeout.tv_sec = 1; 
            timeout.tv_usec = 5000;
            rc = select (client_ssl_fd + 1, &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                //dbg_perror ("select");
                ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                break;
            }
            else if (rc == 0 ) //timeout
            {
                if (timeout_cnt < 6) {
                    dbg_printf("Timeout sending\n");
                    usleep(10000); 
                    timeout_cnt++;
                }
                else {
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;    
                    timeout_cnt = 0;
                }
                break;
            } 
            else if (rc >= 0)
           	{	
                if (FD_ISSET (client_ssl_fd, &write_fd_set)) {
                	if (is_new_message_ready) {
                        wlen = SSL_write( ssl, message_buffer, MSGLENGTH);
                        if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            dbg_printf("SSL_write wlen <=0 and goto close the sock\n");
                            ssl_tcp_state = SM_SSL_CLOSE_SOCK; 
                            break;
                        }
                        is_new_message_ready = false;
                    }
                }
                
                if (FD_ISSET(client_ssl_fd, &read_fd_set)) {
                    char tbuffer[19];
               	    checktime = time(NULL);
                    while (true) 
                    {
                        wlen = SSL_read( ssl, tbuffer, sizeof(tbuffer));
                        if (wlen > 0 || (time(NULL) - checktime > 6)) 
                            break;
                        //usleep(10000); // Sleep briefly to prevent CPU overuse
                    }
                    
                    if (wlen > 0) 
                    {
      	                if (process_income_message(tbuffer)) {
                         	 last_rx_activity_time = now_ms;
                             pairio.connection = 1;
                        }
      	                #ifdef DEBUG 
                        if (tbuffer[0] == 0x1a) {
                            dbg_printf("\nReceived sync data! ");
                            for (int i = 0; i < wlen; i++) 
                            {
                                dbg_printf("%x ", tbuffer[i]);
                                if (tbuffer[i] == 0x1c) dbg_printf("\n");
                            }
                        }
                        #endif 
                        break;    
	                }
	                else if (wlen < 0) // ==0 server quit; if (length < 0) ,then something is wrong  
	                {
	                	    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
	                	    break;
	                }
                }
            }
            break;
            
        case SM_SSL_CHECK_UPDATED:
            ssl_tcp_state = SM_SSL_SEND_DATA;
            break;    
          
        case SM_SSL_CLOSE_SOCK:
            if (client_ssl_fd != -1) {
                close(client_ssl_fd);
                client_ssl_fd = -1;
            }
            
            if (ssl != NULL) {
                SSL_shutdown(ssl);
                SSL_free(ssl);
                ssl = NULL;
                dbg_printf("Cleaned ssl\n");
            }
            
            if (client_ctx != NULL) {
                SSL_CTX_free(client_ctx);
                client_ctx = NULL;
                dbg_printf("Cleaned Client SSL context\n");
            }
            FD_CLR(client_tcp_fd, &read_fd_set);
            FD_CLR(client_tcp_fd, &write_fd_set);
            FD_CLR(client_tcp_fd, &active_fd_set);
            pairio.connection = 0;
            ssl_tcp_state = SM_SSL_PREPARE;
            break;
                         
        default:
            break;
    }
}


//****************************************************************************
//  Function:
//     void relay_keep_or_clear_disconnection(void)
//
//  Summary: check the connection state, if lost connection, and relay was set not to retain the previous state, clear it.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void relay_keep_or_clear_disconnection(void)
{
    char                 s[150]; 
    static unsigned char connection_status = 0x0;
    
    MYSQL mysql;
    if (connection_status == pairio.connection)
        return;
    connection_status = pairio.connection;
    if (pairio.connection == 0 && pairio.pair == 1) 
    {
        mysql_init(&mysql);  
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
        for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
        {
            if (relaycfg.retain[i] != 1)
            {
                gpio_set_level(gpio_led_s[i+4], 0) ;
                gpio_set_level(gpio_io_s[i+4], 0) ;
                snprintf(s, sizeof(s),"update `output` set `status`=%d where id=%d;",0, i);
                mysql_query(&mysql, s); 
                //mysql_query(&mysql, "update updated set status=1;"); 
                if (is_set(previous_relay_status,i)) {
                    clear_bit(&previous_relay_status, i);
                    snprintf(s, sizeof(s),"insert into `event_log`(`log_text`) values('Relay %d status clear due to loss of connection.');", i+1);
                    mysql_query(&mysql, s); 
                    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
                }
                
            }
        }
        mysql_close(&mysql);  //close mysql connection
    }
}


//****************************************************************************
//  Function:
//     bool process_income_message(void)
//
//  Summary: process the incoming message,and set up the gloable variable recent_input_status.currentvalue
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
bool process_income_message(char *buffer)
{
    char            s[100]; 
    unsigned char   current_relay_status_byte = 0xff, bitchanged=0x00;
    int             pair, value;
    
    //static char     previous_buffer[18] = {0}; // Store last processed buffer (assuming 18 bytes)
    
    MYSQL mysql;
    
    if ((buffer[0] != 0x1a) || (buffer[17] != 0x1c))
    {
        return false;
    }
    
    // Compare to previous message to avoid reprocessing
    //if (memcmp(buffer, previous_buffer, 18) == 0) {
    //    return true; // Message is the same as last one; nothing to do
    //}
    //memcpy(previous_buffer, buffer, 18);
    
    current_relay_status_byte = 0;
    for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) {
        pair = buffer[2*i + 1] - 0x30;
        int index = relaycfg.mapping[i];
        value = buffer[2*index + 2] - 0x30;
        
        if (pair == 1 && relaycfg.control[i] == 2)  //paired
        {
            gpio_set_level(gpio_led_s[i + 4], value) ;  //setup Channel LED
            gpio_set_level(gpio_io_s[i + 4], value);  //setup Relay
            if (value==1) set_bit(&current_relay_status_byte, i);
        }
    }
     
    if (current_relay_status_byte != previous_relay_status) {
        mysql_init(&mysql);  
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return false;
        }
        bitchanged = current_relay_status_byte ^ previous_relay_status;
        for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
        {
            if (is_set(bitchanged, i)) {
                if (is_set(current_relay_status_byte, i)) 
                    snprintf(s, sizeof(s),"UPDATE output SET status=1 WHERE id=%d;", i);
                else 
                    snprintf(s, sizeof(s), "UPDATE output SET status=0 WHERE id=%d;", i); 
                mysql_query(&mysql,s);
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('Relay %d status changed by Input mapping.');", i+1);
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 200)a);");   
            }                 
        }
        mysql_close(&mysql);  //close mysql connection 
        previous_relay_status = current_relay_status_byte; //previous_relay_status was assigned @initapp
    }
    return true;
}

// Helper function to check the link status of a network interface
int get_link_status(const char *interface) {
    FILE *fp;
    char state[16];

    // Open the operstate file
    fp = fopen(interface, "r");
    if (fp == NULL) {
        perror("Error opening file");
        return 0;
    }

    // Read the state
    if (fgets(state, sizeof(state), fp) != NULL) {
        // Remove the trailing newline character
        state[strcspn(state, "\n")] = '\0';
        //dbg_printf("Interface %s is %s\n", interface, state);
    } else {
        dbg_perror("Error reading file");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    // Return 1 if the interface is up, otherwise 0
    return (strcmp("up", state) == 0) ? 1 : 0;
}

int cable_is_pluged(void) {
    int link0 = get_link_status("/sys/class/net/eth0/operstate");
    int link1 = get_link_status("/sys/class/net/eth1/operstate");

    // Return 1 if either eth0 or eth1 is up
    return link0 || link1;
}

//****************************************************************************
//  Function:
//      void get_pair_para(void)
//
//  Summary:Get pair parameters from Mysql database.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  return a pointer of t_pairio structure 
//  Remarks:
//     None.
//  `link` tinyint(4) DEFAULT '0',
//  `pairip` varchar(16) NOT NULL,
//  `port` int(11) DEFAULT NULL,
//  `crypto` tinyint(4) DEFAULT NULL,
//  `alarm` tinyint(4) DEFAULT NULL,
//  `connection` tinyint(4) DEFAULT NULL
// *************************************************************************
bool get_pair_para(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairio old = pairio;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_io") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairio.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairio.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairio.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairio.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairio.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairio.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;

                // Check if any value has changed
                if (pairio.pair        != old.pair ||
                    pairio.type        != old.type ||
                    pairio.crypto      != old.crypto ||
                    strcmp(pairio.remoteip, old.remoteip) != 0 ||
                    pairio.tcpport     != old.tcpport)
                {
                    changed = true;
                }
            }
            mysql_free_result(res);
        }
    }

    mysql_close(&mysql);
    return changed;
}


//****************************************************************************
//  Function:
//      void get_input_relay_cfg(void)
//
//  Summary:Get relay parameters from Mysql database.
//  Description:
//  PreCondition: None
//  parameters: 
//  return: return the value to the structure of t_relaycfg. 
//  Remarks:
//     None.
// *************************************************************************
void get_input_relay_cfg(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[60];
    unsigned char i;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;");      

    for (i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        snprintf(s, sizeof(s), "SELECT * FROM output WHERE id = %d;", i);
        
        if (mysql_query(&mysql, s) == 0) {
            res = mysql_store_result(&mysql);
            if (res && (row = mysql_fetch_row(res))) {
                relaycfg.email[i]   = row[1] ? atoi(row[1]) : 0;
                relaycfg.trap[i]    = row[2] ? atoi(row[2]) : 0;
                relaycfg.control[i] = row[3] ? atoi(row[3]) : 0;
                strcpy(relaycfg.name[i], row[4] ? row[4] : "");
                strcpy(relaycfg.note[i], row[5] ? row[5] : "");
                relaycfg.retain[i]  = row[6] ? atoi(row[6]) : 0;
                relaycfg.status[i]  = row[7] ? atoi(row[7]) : 0;
                relaycfg.mapping[i] = row[9] ? atoi(row[9]) : 0;
            }
            mysql_free_result(res);
        }
    }

    for (i=0; i<GPIO_MAXNUM_INPUT; i++)
    {
        snprintf(s, sizeof(s),"SELECT * FROM input WHERE id=%d;",i);
        if (mysql_query(&mysql, s) == 0) 
        {
            res = mysql_store_result(&mysql);
            if (res) {
                row = mysql_fetch_row(res);
                if (row) {
                    inputcfg.email[i]  = row[1] ? atoi(row[1]) : 0;
                    inputcfg.trap[i]   = row[2] ? atoi(row[2]) : 0;
                    strcpy(inputcfg.name[i], row[3] ? row[3] : "");
                    strcpy(inputcfg.note[i], row[4] ? row[4] : "");
                    inputcfg.invert[i] = row[5] ? atoi(row[5]) : 0;
                    inputcfg.pair[i]   = row[6] ? atoi(row[6]) : 0;
                }
            }
            mysql_free_result(res);
        }
    }
    
    mysql_close(&mysql);  //close mysql connection
}

/**
 * @brief Reads GPIO input levels and updates the input status structure.
 *        If the input state or connection status has changed, updates timestamps,
 *        toggles LEDs, builds a new message in the global message_buffer, and
 *        sets the `is_new_message_ready` flag to true.
 *
 * @note Uses XOR difference to detect changes efficiently.
 *       Sleeps 100ms if no changes detected to reduce CPU usage.
 */
void update_input_status_and_build_message(void)
{
    static unsigned char last_input_value = 0;
    static int last_connection_status = -1;
    static time_t last_message_time = 0;
    static bool is_first_time = true;
       
    unsigned char current_input_value = 0;
    unsigned char diff = 0;
    char clevel = '0';
    int ret;
    
    uint64_t now_ms = get_milliseconds();
    bool connection_changed = (pairio.connection != last_connection_status);
    
    bool time_triggered = (now_ms - last_message_time >= 150);  // 100-millisecond periodic trigger

    const char *gpio_in_s[] = {
        INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S
    };

    const char *led_s[] = {
        LED_1S, LED_2S, LED_3S, LED_4S
    };
    

    // Read current GPIO input levels
    for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
    {
        clevel = '0';
        ret = gpio_get_level(gpio_in_s[i], &clevel);
        if (ret < 0) continue;

        if (clevel == '0')  // Physical ON
        {
            if (inputcfg.invert[i])
                clear_bit(&current_input_value, i);
            else
                set_bit(&current_input_value, i);
        }
        else if (clevel == '1')  // Physical OFF
        {
            if (inputcfg.invert[i])
                set_bit(&current_input_value, i);
            else
                clear_bit(&current_input_value, i);
        }
    }

    // Check for input or connection changes
    diff = last_input_value ^ current_input_value;

    if (is_first_time || diff || connection_changed || time_triggered)
    {
        is_first_time = false;

        //now = time(NULL);

        // Update status and LEDs for changed inputs
        for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
        {
            if (is_set(diff, i) || time_triggered)
            {
                recent_input_status.status[i] = is_set(current_input_value, i);
                gpio_set_level(led_s[i], recent_input_status.status[i]);  // Update LED
                recent_input_status.t[i] = now_ms;
            }
        }

        recent_input_status.currentvalue = current_input_value;
        last_input_value = current_input_value;
        last_connection_status = pairio.connection;
        last_message_time = now_ms;

        // Build the message buffer
        message_buffer[0] = 0x1A;  // Start marker

        for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
        {
            message_buffer[2 * i + 1] = inputcfg.pair[i] | 0x30;
            message_buffer[2 * i + 2] = recent_input_status.status[i] | 0x30;
        }

        message_buffer[17] = 0x1C;  // End marker

        // Signal that a new message is ready
        is_new_message_ready = true;
    }
}


//******************************************************************************
//  Function:       void generate_input_log_email(void)
//  Description:    Store input sensor status to mysql database,   
//                   also create email and log notifications.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         
//*******************************************************************************
void generate_input_log_email(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    static unsigned char lasttimevalue = 0x0f;
    unsigned char        isemailon = 0;
    unsigned char        diff, i;
    
    char s[800];
    char body[600];
    char status[4];
    char name[100];
    char subject[101];
    
    diff = lasttimevalue ^ recent_input_status.currentvalue;
     
    if (diff != 0) 
    {
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
        
        if (mysql_query(&mysql, "select email from email_cnf;") == 0)  //sucess return 0
        {
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                row = mysql_fetch_row(res);
                if (row[0] != NULL) 
                    isemailon = atoi(row[0]);
            }
            mysql_free_result(res);
        }

        lasttimevalue = recent_input_status.currentvalue;
        
        for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
        {
            if (is_set(diff, i)) {
                snprintf(s, sizeof(s),"update `input` set `status`=%d where id=%d", recent_input_status.status[i], i); 
                mysql_query(&mysql, s);
                
                // Set status as "On" or "Off"
                strcpy(status, (recent_input_status.status[i] == 1) ? "On" : "Off");
                if (strlen(inputcfg.name[i]) != 0) 
                    strcpy(name, inputcfg.name[i]);
                else 
                    snprintf(name, sizeof(name), "Input_%d",i+1);
                
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('%s status changed to %s');", name, status);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");   
                if (isemailon && inputcfg.email[i]) 
                {
                    // Step 1: Check the number of rows
                    snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                    mysql_query(&mysql, s);
                    MYSQL_RES *result = mysql_store_result(&mysql);
                    MYSQL_ROW row = mysql_fetch_row(result);
                    int row_count = atoi(row[0]);
                    
                    // Step 2: If more than 20 rows, delete the oldest ones
                    if (row_count >= 20) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                        mysql_query(&mysql, s);
                    }
                    
                    // Step 3: Insert the new row
                    snprintf(body, sizeof(body), "%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Input Device", name, status, inputcfg.note[i]);
                    snprintf(subject, sizeof(subject), "%s status was changed", name);
                    snprintf(s, sizeof(s), "insert into `email_content`(`email_subject`, `body`) values ('%s', '%s');", subject, body);
                    mysql_query(&mysql, s);
                }
            }
        }
        mysql_close(&mysql);  //close mysql connection
    }
}

/**
 * scan_and_update_speeds - Checks eth0 & eth1 speeds, updates DB only if changed
 *
 * Keeps previous speed values in static array:
 *   prev_values[0] -> eth0
 *   prev_values[1] -> eth1
 *
 * On first run: just store initial speeds, update DB once.
 * On later runs: update DB only if new value != previous value.
 */
void scan_and_update_speeds(void)
{
    const char *interfaces[] = {"eth0", "eth1"};
    const int ids[] = {1, 2};
    static int prev_values[2] = {-1, -1};
    
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    for (int i = 0; i < 2; i++) {
        const char *ifname = interfaces[i];
        int id = ids[i];

        //dbg_printf("[DEBUG] Scanning interface: %s (DB id=%d)\n", ifname, id);

        int sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock < 0) {
            //perror("[ERROR] socket creation failed");
            continue;
        }

        struct ifreq ifr;
        memset(&ifr, 0, sizeof(ifr));
        strncpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name) - 1);

        struct ethtool_cmd edata;
        edata.cmd = ETHTOOL_GSET;
        ifr.ifr_data = (caddr_t)&edata;

        if (ioctl(sock, SIOCETHTOOL, &ifr) == -1) {
            perror("[ERROR] ioctl failed");
            close(sock);
            continue;
        }
        close(sock);

        int speed = ethtool_cmd_speed(&edata);
        int duplex = edata.duplex;

        //dbg_printf("[DEBUG] Raw speed = %d Mbps, duplex = %s\n",
        //       speed, (duplex == DUPLEX_FULL ? "FULL" : "HALF"));

        //if (speed == SPEED_UNKNOWN) {
        //    printf("[DEBUG] %s speed unknown, skipping update\n", ifname);
        //    continue;
        //}

        int value = 0;
        if (speed == 1000 && duplex == DUPLEX_FULL) value = 5;
        else if (speed == 100 && duplex == DUPLEX_FULL) value = 4;
        else if (speed == 100 && duplex == DUPLEX_HALF) value = 3;
        else if (speed == 10 && duplex == DUPLEX_FULL) value = 2;
        else if (speed == 10 && duplex == DUPLEX_HALF) value = 1;
        else if (speed == SPEED_UNKNOWN) value = 6;

        //dbg_printf("[DEBUG] Mapped speed value = %d, previous value = %d\n",
        //       value, prev_values[i]);

        if (prev_values[i] != value) {
            char query[256];
            snprintf(query, sizeof(query),
                     "UPDATE network SET speed=%d WHERE id=%d", value, id);

            if (mysql_query(&mysql, query)) {
                //dbg_printf(stderr, "[ERROR] MySQL query failed: %s\n", mysql_error(&mysql));
            } else {
                //dbg_printf("[INFO] Updated DB for %s (id=%d) to %d\n", ifname, id, value);
            }

            prev_values[i] = value;
        } else {
            //dbg_printf("[DEBUG] No change in speed for %s, DB not updated\n", ifname);
        }

        //dbg_printf("--------------------------------------------------\n");
    }
    mysql_close(&mysql);
    return;
}


std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void pairing_thread()
{
    while (running)
    {
        sync_remote_unit_status();  // blocking call
        if (pairio.pair == 1)
            //usleep(5000); // sleep 5 ms
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        else 
            std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    }
}

// This thread runs everything else every 1 second
void check_update_thread()
{
    while (running)
    {
        bool updated = get_pair_para();
        isconnectable = cable_is_pluged();
        if (updated || !isconnectable) {
            pairio.connection = 0;
            pairing_changed = true;  // notify other threads
        }
        
        get_input_relay_cfg();
        relay_keep_or_clear_disconnection();
        generate_input_log_email();
        generate_relay_email();
        alarm_log_email_connection();
        //scan_and_update_speeds();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}


void get_input_state_thread()
{
    while (running)
    {
        //get_input_status();
        update_input_status_and_build_message();
        if (pairio.pair == 1)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        else 
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}


int main() 
{ 
    init_app();
    
    pairio.connection = 0;
    
    std::thread t1(pairing_thread);
    std::thread t2(check_update_thread);
    std::thread t3(get_input_state_thread);

    t1.join();
    t2.join();
    t3.join();
    
    return 0;
}


  

