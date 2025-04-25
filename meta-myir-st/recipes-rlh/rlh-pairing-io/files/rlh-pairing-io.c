#include "rlh-pairing-io.h"

#define MAX_CLIENTS 10

using namespace std;

//map<int,long> map_ssl_socket;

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
    
    sprintf(gpio_str, "%d", number);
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
//  int gpio_unexport(int number)
// 
//  Summary:
//  Description:
//  PreCondition:
//  parameters:
//  Remarks:
//     None.
// *************************************************************************
//int  gpio_unexport(int number)
//{
//    int  fd;
//    char gpio_str[8] =  { '\0' };
//    int  len;
//    
//    fd = open("/sys/class/gpio/unexport", O_WRONLY);
//    if (fd < 0) {
//          dbg_perror("open gpio unexport");
//          return -1;
//    }
//    
//    sprintf(gpio_str, "%d", number);
//    len = strlen(gpio_str);
//    if (write(fd, gpio_str, len) < len) {
//        dbg_perror("write to unexport");
//        close(fd);
//        return -1;
//    }
//    
//    close(fd);
//    return 0;
//}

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
    sprintf(dir_path, "/sys/class/gpio/%s/direction", port);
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
    
    sprintf(dir_path, "/sys/class/gpio/%s/direction", port);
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
    sprintf(value_path, "/sys/class/gpio/%s/value", port);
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
//  Function:       gpio_set_edge
//  Description:    set the gpio edge to "both"
//  Input:          number  --  gpio number integer value. eg. gpio3_7 = 3*32+7
//  Output:          
//  Return:         int            --  return the result
//  Others:         NONE
//*******************************************************************************
//int gpio_set_edge(const char *port)
//{
//    int  ret = 0;
//    int  fd = -1;
//    char dir_path[MAX_OUTPUT] = {'\0'};
//    char dir_write[5] = {'\0'};
//    
//    sprintf(dir_path, "/sys/class/gpio/%s/edge", port);
//    fd = open(dir_path, O_RDWR);
//    if (fd < 0) {
//        dbg_perror("open gpio edge");
//        return -1;
//    }
//
//    strcpy(dir_write, "both");
//
//    ret = write(fd, dir_write, strlen(dir_write));
//    if (ret < 0) {
//        dbg_perror("write gpio edge");
//        close(fd);
//      return -1;
//    }
//    
//    close(fd);
//    return 0;
//}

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
    
    if (pre_connection_status ^ pairio.connection == 0 )
        return;
    
    pre_connection_status = pairio.connection;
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
            sprintf(s, "SELECT COUNT(*) FROM email_content;");
            mysql_query(&mysql, s);
            MYSQL_RES *result = mysql_store_result(&mysql);
            MYSQL_ROW row = mysql_fetch_row(result);
            int row_count = atoi(row[0]);
            
            // Step 2: If more than 20 rows, delete the oldest ones
            if (row_count >= 20) {
                sprintf(s, "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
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
    
    if (recent_relay_status.value == pre_output_status)
        return;
    
    diff_bit = recent_relay_status.value ^ pre_output_status;
    pre_output_status = recent_relay_status.value;
        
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
                sprintf(name, "Relay_%d", i+1);
            
            if (email_notification_on && relaycfg.email[i]) 
            {
                // Step 1: Check the number of rows
                sprintf(s, "SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                MYSQL_ROW row = mysql_fetch_row(result);
                int row_count = atoi(row[0]);
                
                // Step 2: If more than 20 rows, delete the oldest ones
                if (row_count >= 20) {
                    sprintf(s, "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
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

//******************************************************************************
//  Function:       void gpio_init(void)
//  Description:    Initialize the gpio and set the direction of each gpio
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//*******************************************************************************
void gpio_init(void)
{
    int gpio_io[8] = {INPUT_1,INPUT_2,INPUT_3,INPUT_4,OUTPUT_1,OUTPUT_2,OUTPUT_3,OUTPUT_4};
    int gpio_led[9] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT};                                          
    
    int ret = 0;
    int i;

    for (i=0; i<GPIO_MAXNUM_INPUT; i++)
    {
        ret = gpio_export(gpio_io[i]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_io_s[i], GPIO_IN);
        if (ret < 0) continue;
    }
    
    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++)
    {
        ret = gpio_export(gpio_io[i+4]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_io_s[i+4], GPIO_OUT);
        if (ret < 0) continue;
    }
       
    for (i=0; i<9; i++)
    {
        ret = gpio_export(gpio_led[i]);
        if (ret < 0) 
        {
            if(errno != EBUSY) continue;
        }
        ret = gpio_set_direction(gpio_led_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }

    gpio_set_level(gpio_alarm_s[0], 0) ;  //setup ALARM OFF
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
    
    //gpio_init();
    get_pair_para();
    get_input_relay_cfg();
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;"); 
    
    for (i=0;i<GPIO_MAXNUM_OUTPUT;i++) 
    {
        if (relaycfg.status[i] == 1 || relaycfg.control[i] == 1) {
            set_bit(&relay_currentvalue, i);
            status = 1;
        }
        else if (relaycfg.control[i] == 0) {
            mysql_query(&mysql, "UPDATE output SET status =0 WHERE id=i;");
            status = 0;
        }
        else {
            status = 0;
        }
        snprintf(s, sizeof(s),"UPDATE output SET status =%d WHERE id=%d;", status, i); 
        mysql_query(&mysql, s);
        gpio_set_level(gpio_led_s[i+4], status) ;  //setup Channel LED
        gpio_set_level(gpio_io_s[i+4], status) ;  //setup Relay
    }
    recent_relay_status.value = relay_currentvalue;  
    
    pairio.connection = 0;
    gpio_set_level(gpio_alarm_s[0], 0) ;  
     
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
    if (pairio.type == 0) {
        if (pairio.crypto == 0)
            client_2_remote_unit_by_tcp();
        else 
            client_2_remote_unit_by_ssl();
    } 
    else {
        if (pairio.crypto == 0)
            server_2_remote_unit_by_tcp();
        else 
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
    static time_t             checktime, checkreadtimer,checkwritetimer;
    
    int wlen;
    static int newsockfd = -1;
    
    int k, i,rc, on=1;
    
    struct timeval timeout;  
    
    char rxbuff[50] = {0};
    
    bool done = false;
    
    static int fd = -1;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    
    static char  buffer[20] = {0x30};
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    if (!(pairio.pair == 1 && pairio.type == 1 && pairio.crypto == 0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairio.connection = 0; 
            tcpstate = SM_SERVER_PREPARE;
        } 
        return;        
    }
    
    switch (tcpstate)
    {
        case SM_SERVER_PREPARE:
            fd = -1; 
            tcpstate = SM_CREATE_SOCK;
            break;

        case SM_CREATE_SOCK:
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_SERVER_PREPARE;
            }
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(fd);
                fd = -1;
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
            if (bind(fd, (struct sockaddr *)&server_addr, sizeof(struct sockaddr_in)) < 0)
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
            //if (listen(fd, FD_SETSIZE) < -1)  //backlog=8
            if (listen(fd, 1) < 0)  //backlog = 1
            {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            dbg_printf("SM_LISTEN\n");
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            tcpstate = SM_OPERATION;
            break;
        case SM_OPERATION:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(fd, &active_fd_set);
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
                tcpstate = SM_CHECK_UPDATED;
                return;
            }
            
            
            if (FD_ISSET (fd, &read_fd_set))
            {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                
                if (newsockfd <= 0)
                {
                    tcpstate = SM_CLOSE_SOCK;
                    dbg_perror ("accept 123");
                    return;
                }
                if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr)
                {
                    fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block  
                    FD_SET (newsockfd, &active_fd_set);
                    checkwritetimer = time(NULL);
                    dbg_printf("newsockfd = %d,pairio.connection = %d\n",newsockfd, pairio.connection); 
                }
                else 
                {
                    close(newsockfd);
                    newsockfd = -1;
                }
            }

            if (FD_ISSET (newsockfd, &read_fd_set))           
            {    
                client_len = sizeof(client_addr);
                wlen = recvfrom(newsockfd, rxbuff, sizeof(rxbuff), 0, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                if (parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr) 
                {
                    return;
                }
                
                if (wlen > 0)
                {
                    process_income_message(rxbuff);
                    #ifdef DEBUG
                    dbg_printf("\n");
                    for (i=0;i<wlen;i++) {
                       dbg_printf("%x ", rxbuff[i]);
                       if (rxbuff[i] == 0x1c) dbg_printf("\n");
                    }
                    #endif
                }
                else if (wlen == 0)
                {
                    dbg_printf("Connection closed by peer or no data received.\n");
                    close (newsockfd);
                    FD_CLR (newsockfd, &active_fd_set);
                }
                else // wlen == -1 (error case)
                {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) 
                    {
                        // No data available, just skip this iteration
                        dbg_printf("No data available, retrying...\n");
                    }
                    else
                    {
                        // Handle unexpected error (like network failure)
                        dbg_printf("recvfrom error: %s\n", strerror(errno));
                        close(newsockfd);
                        FD_CLR(newsockfd, &active_fd_set);
                    }
                }
            }
            
            if (FD_ISSET (newsockfd, &write_fd_set)) 
            {
                if (build_message(buffer) != 0)
                {
                    wlen = send(newsockfd, buffer, MSGLENGTH, 0);
                    if (wlen == MSGLENGTH) { //successfully 
                        //nothing to do;
                    }
                    else 
                    { 
                        close (newsockfd);
                        FD_CLR (newsockfd, &active_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                    }     
                }
                else 
                {
                    if (time(NULL) - checkwritetimer > 5)
                    {
                        if (FD_ISSET (newsockfd, &write_fd_set))
                        {
                            wlen = send(newsockfd, tbuffer, 10, 0);
                            if (wlen >= 0) 
                            { //succefully
                                dbg_printf("\nSent out 10 dummy bytes\n");
                            }
                            else 
                            {
                               close(newsockfd);
                               FD_CLR (newsockfd, &active_fd_set);
                            }
                        }
                        checkwritetimer = time(NULL);
                    }
                }
            }
            tcpstate = SM_CHECK_UPDATED;	  	
            break;

        case SM_CHECK_UPDATED:
            if (FD_ISSET(newsockfd, &active_fd_set)) {  // Ignore listening socket
                pairio.connection = 1;
                tcpstate = SM_OPERATION;
            }
            else {
                pairio.connection = 0; 
            }
            new_client_addr.sin_port = htons(pairio.tcpport);
            new_client_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            if (new_client_addr.sin_port != parter_addr.sin_port || new_client_addr.sin_addr.s_addr != parter_addr.sin_addr.s_addr) 
            {
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            tcpstate = SM_OPERATION;
            break;
            
        case SM_CLOSE_SOCK:
            if (fd != -1)
            {
                close(fd);   //sucess return 0, error return -1
                fd = -1;
            }
            if (newsockfd != -1) {
                close(newsockfd);   //sucess return 0, error return -1
                newsockfd = -1;    
            }
            tcpstate = SM_SERVER_PREPARE;
            pairio.connection = 0;
            //pairio.connection = 0;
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
    
    static int newsockfd;
    int client_len;
    int k, i, max_sd;
    
    static time_t checktime;
    //static time_t checkreadtimer;
    static time_t check_connection_timer;
    
    int rc, on;
    
    struct timeval timeout;
    
    char buffer[50];
    int wlen;
    bool done = false;
    long sslptr;
    
    static SSL *ssl_socket_fd;
    static SSL *ssl;    
    static SSL_CTX *ctx;
    static int fd = -1;
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    int client_sockets[MAX_CLIENTS];
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    if (!(pairio.pair == 1 && pairio.type == 1 && pairio.crypto == 1))
    {
        if (ctx != NULL || fd != -1) 
        {
            if (ssl_socket_fd != NULL) {
               SSL_shutdown((SSL*)ssl_socket_fd); 
               SSL_free((SSL*)ssl_socket_fd);
            }
            if (ctx != NULL) 
            {
               SSL_CTX_free(ctx);
            }
            if (fd != -1)  
            {  
                close(fd);
                fd = -1;
            }
            pairio.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        return;        
    }

    switch (sslstate)
    {
       case SM_SSL_PREPARE:
           if (fd != -1) 
               sslstate = SM_SSL_ACCEPT;
           else 
               sslstate = SM_SSL_INIT;
           break;
       
       case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            SSL_load_error_strings();
            OpenSSL_add_ssl_algorithms();
            ctx = SSL_CTX_new( TLS_server_method() );
            if (NULL == ctx) 
            {
                 //sslstate = SM_SSL_PREPARE;
                 break;
            }
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/output/certs/server.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/output/certs/server.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            SSL_CTX_set_mode(ctx, SSL_MODE_AUTO_RETRY);
            sslstate = SM_SSL_CREATE_SOCK;
            break;
          
       case SM_SSL_CREATE_SOCK: //create a normal socket
            dbg_printf("SM_SSL_CREATE_SOCK\n");
            
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                printf("Socket creation failed: %s\n", strerror(errno));
                SSL_CTX_free(ctx);
                ctx = NULL;
                fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
             dbg_printf("fd=%d, error:%d\n",fd, errno); 
            //Permits multiple AF_INET or AF_INET6 sockets to be bound to an identical socket address.
            on = 1;
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(fd);
                fd = -1;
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
            
            rc = bind (fd, (struct sockaddr *) &server_addr, sizeof(struct sockaddr_in));
            if (rc < 0)   
            {
               if (time(NULL) - checktime > 5)
               {
                      close(fd);
                      fd = -1;
                      SSL_CTX_free(ctx);
                      ctx = NULL;
                      sslstate = SM_SSL_PREPARE;
                      dbg_printf("SM_SSL_BIND failed, fd=%d, value:%d\n",fd, errno); 
               }
               break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            dbg_printf("SM_SSL_BIND done\n"); 
            break;

       case SM_SSL_LISTEN: 
            dbg_printf("SM_SSL_LISTEN\n"); 
            if (listen(fd, FD_SETSIZE) < -1)  // backlog=16
            {
                if (time(NULL) - checktime > 5) 
                {
                    close(fd);
                    fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                }
                break;
            }
            
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            if (!mapSSLSocket.empty()) 
            {
               mapSSLSocket.clear();
            }
            sslstate = SM_SSL_ACCEPT;
            break;
       case SM_SSL_ACCEPT:
       case SM_SSL_OPERATION:
            //dbg_printf("SM_SSL_ACCEPT\n");        
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(fd, &active_fd_set);
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set; 
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                 dbg_perror ("select");
                 close(fd);
                 fd = -1;
                 SSL_CTX_free(ctx);
                 ctx = NULL;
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
                 sslstate = SM_SSL_CHECK_UPDATED;
                 break;
            }
            // Service all the sockets with input pending.
            if (FD_ISSET (fd, &read_fd_set))
            {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                if (newsockfd < 0)
                {
                    dbg_perror ("accept");
                    sslstate = SM_SSL_CHECK_UPDATED;
                    return;
                    //continue;  //ignore the newsockfd
                }
                //if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                if (parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                {
                    close(newsockfd);
                    newsockfd = -1;
                    sslstate = SM_SSL_CHECK_UPDATED;
                    return;
                    //continue;
                }
                //dbg_printf("RUNNING here step 3\n");

                ssl_socket_fd = SSL_new (ctx);
                SSL_set_fd (ssl_socket_fd, newsockfd);
                
                k = SSL_accept (ssl_socket_fd);
                if (0 >= k) //The TLS/SSL handshake was not successful
                {
                   dbg_printf("SSL_accept failed with errno: %d (%s)\n", errno, strerror(errno));
                   ERR_print_errors_fp(stderr);
                   sslstate = SM_SSL_CHECK_UPDATED;
                   return;
                   //continue;
                } 
                else if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                {
                    //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                    FD_SET (newsockfd, &active_fd_set);
                    
                    //mapSSLSocket.insert(pair<int, long>(newsockfd, (long)ssl_socket_fd));

                    //pairio.connection = 1;
                    //checkreadtimer = time(NULL);
                    check_connection_timer = time(NULL);
                    //break; 
                }  
            }
            
            if (FD_ISSET(newsockfd, &read_fd_set))
            {
                while (1) 
                {
                    wlen = SSL_read((SSL*)ssl_socket_fd, buffer, 18);
                    int ssl_err = SSL_get_error((SSL*)ssl_socket_fd, wlen);
            
                    if (wlen > 0)  
                    { 
                        // The read operation was successful
                        #if defined (DEBUG)
                        for (int c = 0; c < wlen; c++)
                        {
                            dbg_printf("%x ", buffer[c]);
                            if (buffer[c] == 0x1c) dbg_printf("\n");
                        }
                        #endif
                        process_income_message(buffer);
                        check_connection_timer = time(NULL);
                        break;
                    }
            
                    if (ssl_err == SSL_ERROR_WANT_READ || ssl_err == SSL_ERROR_WANT_WRITE) 
                    {
                        // Wait for data again using select()
                        struct timeval timeout;
                        timeout.tv_sec = 6;
                        timeout.tv_usec = 0;
                        FD_ZERO(&read_fd_set);
                        FD_SET(newsockfd, &read_fd_set);
            
                        int ret = select(newsockfd + 1, &read_fd_set, NULL, NULL, &timeout);
                        if (ret == 0) {
                            dbg_printf("SSL_read timeout\n");
                            break;
                        } else if (ret < 0 && errno != EINTR) {
                            dbg_printf("select() error: %s\n", strerror(errno));
                            break;
                        }
                        continue;
                    }
            
                    if (ssl_err == SSL_ERROR_ZERO_RETURN) {
                        dbg_printf("SSL connection was closed cleanly by the peer.\n");
                        break;
                    }
            
                    if (ssl_err == SSL_ERROR_SYSCALL) {
                        dbg_printf("SSL_read syscall error: %s\n", strerror(errno));
                        break;
                    }
            
                    dbg_printf("SSL_read failed with error code: %d\n", ssl_err);
                    break;
                }
            
                if (wlen <= 0) 
                { 
                    dbg_printf("This socket can not be reached!\n");
                    close(newsockfd);
                    SSL_shutdown((SSL*)ssl_socket_fd);  
                    SSL_free((SSL*)ssl_socket_fd);
                    FD_CLR(newsockfd, &active_fd_set);
                } 
            }

            if (FD_ISSET (newsockfd, &write_fd_set))	//for testing the other side still is live.
            {
                if (build_message(buffer) != 0)
                {
                    //sslptr = get_ssl_socket(i);
                    //if (sslptr == 0)   
                    //   continue; 
                    wlen = SSL_write((SSL*)ssl_socket_fd, buffer, 18);
                    if (wlen >= 0) 
                    { 
                        dbg_printf("Sync data to the remote unit\n");
                        check_connection_timer = time(NULL);
                        //break; //only one unit connected
                    }
                    else 
                    {
                        //mapSSLSocket.erase(i);
                        close(newsockfd);
                        SSL_shutdown((SSL*)ssl_socket_fd);  
                        SSL_free((SSL*)ssl_socket_fd);
                        FD_CLR (newsockfd, &active_fd_set);
                        //break;//only one unit connected
                    }
                }
                else 
                {
                    if (time(NULL) - check_connection_timer > 5)
                    {
                        if (FD_ISSET (newsockfd, &write_fd_set))	//for testing the other side still is live.
                        {
                            wlen = SSL_write((SSL*)ssl_socket_fd, tbuffer, 10);
                            if (wlen >= 0) 
                            { 
                                dbg_printf("Sent out 10 dummy bytes\n");
                                check_connection_timer = time(NULL);
                            }
                            else 
                            {
                                close(newsockfd);
                                SSL_shutdown((SSL*)ssl_socket_fd);  
                                SSL_free((SSL*)ssl_socket_fd);
                                FD_CLR (newsockfd, &active_fd_set);
                            }
                        }
                    }
                }
            }
            sslstate = SM_SSL_CHECK_UPDATED;
            //break;
       case SM_SSL_CHECK_UPDATED:
            if (time(NULL) - check_connection_timer > 8) {
                pairio.connection = 0;    
            }
            else {
                pairio.connection = 1;     
            }
            sslstate = SM_SSL_ACCEPT;
          break;
          
       case SM_SSL_CLOSE_SOCK:
            if (ssl_socket_fd != NULL) {
               SSL_shutdown((SSL*)ssl_socket_fd); 
               SSL_free((SSL*)ssl_socket_fd);
            }
            if (ctx != NULL) 
            {
               SSL_CTX_free(ctx);
            }
            if (fd != -1)  
            {  
                close(fd);
                fd = -1;
            }
           sslstate = SM_SSL_PREPARE;
           pairio.connection = 0;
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
    static int fd = -1;
    
    int i, wlen, rc, on=1;
    
    int error;
    bool ret;
    
    struct timeval timeout; 
    
    static time_t check_connection_timer;
    //static time_t checkwritetimer;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char          tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    if (!(pairio.pair == 1 && pairio.type == 0 && pairio.crypto == 0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairio.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
        } 
        return;        
    }
    
    switch (tcpstate)
    {
       case SM_TCP_PREPARE:
            fd = -1;
            tcpstate = SM_CREATE_SOCK;
            dbg_printf("Goto create socket, and working as a CLIENT TCP\n");
            break;
       case SM_CREATE_SOCK:
       	    if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                dbg_perror("create tcp socket error!\n"); 
                break;
            }
            rc = setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(fd);
                break;
            } 
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairio.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            pairio.connection = 0;
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            tcpstate = SM_CONNECT;
            break;
            
       case SM_CONNECT:
            if(connect(fd,(struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) 
            {
                dbg_perror("create tcp socket error!"); 
                break;                
            }
    
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            tcpstate = SM_RECEIVE_SEND_DATA;
           //break;     
       case SM_RECEIVE_SEND_DATA:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set;
            rc = select (fd+1, &read_fd_set, &write_fd_set,  NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("errno = %d, fd = %d\n",errno, fd);
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout in client TCP\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc > 0)
            {
                if (FD_ISSET(fd, &read_fd_set))
                {
                    wlen = recv(fd, rxbuffer, MSGLENGTH, 0);
                    
                    if (wlen > 0) 
                    {
                        process_income_message(rxbuffer);
                        
                        #ifdef DEBUG 
                        if (rxbuffer[0] == 0x1a) {
                            dbg_printf("\nReceived sync data! ");
                            for (i = 0; i < wlen; i++) 
                            {
                                dbg_printf("%x ", rxbuffer[i]);
                                if (rxbuffer[i] == 0x1c) dbg_printf("\n");
                            }
                        }
                        else if (rxbuffer[0] == 0x30) {
                            dbg_printf("\nReceived dump data! ");
                            for (i = 0; i < 10; i++) 
                            {
                                dbg_printf("%x ", rxbuffer[i]);
                                if (rxbuffer[i] == 0x1c) dbg_printf("\n");
                            }    
                        }
                        #endif 
                        
                        tcpstate = SM_CHECK_UPDATED;
                        check_connection_timer = time(NULL);
                    }
                    else if (wlen == 0) // Connection closed by peer
                    {
                        dbg_printf("Connection closed by peer.\n");
                        //close(fd);
                        FD_CLR(fd, &read_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                    }
                    else // wlen < 0, error case
                    {
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                        {
                            // Non-blocking mode: No data available, normal case
                            dbg_printf("No data available yet, will try again.\n");
                        }
                        else
                        {
                            dbg_printf("recv() error: %s\n", strerror(errno));
                            //close(fd);
                            FD_CLR(fd, &read_fd_set);
                            tcpstate = SM_CLOSE_SOCK;
                        }
                    }
                }

                
                if (FD_ISSET (fd, &write_fd_set))//for testing the other side still is live.
                {
                    if (build_message(buffer) != 0)
                    {
                        wlen = send(fd, buffer, 18, 0);
                        if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            tcpstate = SM_CLOSE_SOCK;
                            break;
                        }
                        else {
                            check_connection_timer = time(NULL);
                        }
                    }
                }
                tcpstate = SM_CHECK_UPDATED;
                break;
              }
            break;
       
        case SM_CHECK_UPDATED:
            if (time(NULL) - check_connection_timer > 8) {
                pairio.connection = 0; 
                tcpstate = SM_CLOSE_SOCK;
                break;                
            }
            else { 
                pairio.connection = 1;
            }
            new_server_addr.sin_port = htons(pairio.tcpport);
            new_server_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            if (new_server_addr.sin_port != server_addr.sin_port 
                  || new_server_addr.sin_addr.s_addr != server_addr.sin_addr.s_addr)
            {
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            tcpstate = SM_RECEIVE_SEND_DATA;
            break;
    
        case SM_CLOSE_SOCK:
            check_connection_timer = time(NULL);
            close(fd);
            fd = -1;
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
    bool                      ret = false, done = false;

    static int                fd = -1;
    static SSL                *ssl = NULL;    
    static SSL_CTX            *ctx = NULL;
    
    struct timeval            timeout;
    
    int                       rc, on = 1;
    int                       newmessage;
    time_t                    checktime;
    
    static time_t             check_connection_timer;
    
    static bool               is_connected_server = false;
    
    static fd_set             active_fd_set, write_fd_set, read_fd_set;
    
    if (!(pairio.pair == 1 && pairio.type == 0 && pairio.crypto == 1))
    {
        if (ssl != NULL)
        {
            SSL_shutdown(ssl);  
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            ctx = NULL;
            ssl = NULL;
            pairio.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairio.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        } 
        
        return;        
    }
    
    switch (ssl_tcp_state)
    {
        case SM_SSL_PREPARE:
            ssl_tcp_state = SM_SSL_INIT;
            //break;
            
        case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            SSL_load_error_strings();
            OpenSSL_add_ssl_algorithms();
            ctx = SSL_CTX_new( TLS_client_method() );
            if (NULL == ctx) 
            {
                 break;
            }
            // Load CA certificate to verify server
            if (!SSL_CTX_load_verify_locations(ctx, "/etc/ssl/input/certs/ca.crt", NULL)) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            
            // Load client certificate and private key
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/input/certs/client.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/input/certs/client.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            ssl_tcp_state = SM_CREATE_SOCK;
            //break;     
                
        case SM_CREATE_SOCK: //create a normal socket
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(ctx);
                ctx = NULL;
                ssl_tcp_state = SM_SSL_PREPARE;
                break;
            }
            
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(fd);
                fd = -1;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                ssl_tcp_state = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(fd);
                fd = -1;
                break;
            }
            
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairio.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            is_connected_server = true;
            ssl_tcp_state = SM_SSL_CREATE_SOCK;
            //break;    
            
        case SM_SSL_CREATE_SOCK:
            dbg_printf("SSL create socket\n");
            ssl = SSL_new(ctx);    // create a sink.ssl socket
            if (NULL == ssl) 
                break;
            
            if (0 >= SSL_set_fd (ssl, fd)) //apply a sink.ssl socket 
            {    
                dbg_perror("Attach to Line fail!\n");
                break;
            }
            ssl_tcp_state = SM_CONNECT;
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            //break;                                

        case SM_CONNECT:  //normal connect
            if(connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) 
            {
                dbg_perror("create tcp socket error!"); 
                break;  
            }
            else 
            {
                ssl_tcp_state = SM_SSL_CONNECT;
            }
            break;
        case SM_SSL_CONNECT:
            if (SSL_connect(ssl) != 1) 
            {
                FD_ZERO(&read_fd_set);
                FD_SET(fd, &read_fd_set);
                timeout.tv_sec = 1; 
                timeout.tv_usec = 0;
                rc = select (fd+1, &read_fd_set, NULL, NULL, &timeout);
                if (rc < 0 && rc != -1)
                {
                    dbg_perror ("select SSL");
                    dbg_printf("SSL connected failed!\n");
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
                    dbg_printf("Timeout SSL connected\n");
                    break;
                }
            }
            pairio.connection = 1; 
            ssl_tcp_state = SM_SSL_SEND_DATA;
               //break;     
             
         case SM_SSL_SEND_DATA:
            //dbg_printf("It is here SM_SSL_SEND_DATA\n");
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(fd, &read_fd_set);
            timeout.tv_sec = 1; 
            timeout.tv_usec = 5000;
            rc = select (fd+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout sending\n");
                break;
            } 
            else if (rc > 0)
           	{	
                if (FD_ISSET (fd, &write_fd_set))
                {
                	if (build_message(buffer) != 0)
                    {
                        wlen = SSL_write( ssl, buffer, 18);
                        if (wlen <= 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            dbg_printf("SSL_write wlen <=0 and goto close the sock\n");
                            ssl_tcp_state = SM_SSL_CLOSE_SOCK; 
                            break;
                        }
                        else {
                            check_connection_timer = time(NULL);
                        }
                    }
                }
                
                if (FD_ISSET(fd, &read_fd_set))	
                {
                    while (1) 
                    {
                        wlen = SSL_read(ssl, rxbuffer, sizeof(rxbuffer));
                        int ssl_err = SSL_get_error(ssl, wlen);
                
                        if (wlen > 0) 
                        {
                            process_income_message(rxbuffer);
                            check_connection_timer = time(NULL);
                            break;
                        }
                
                        if (ssl_err == SSL_ERROR_WANT_READ || ssl_err == SSL_ERROR_WANT_WRITE) 
                        {
                            // SSL needs more data, wait again
                            struct timeval timeout;
                            timeout.tv_sec = 1;
                            timeout.tv_usec = 5000;
                            FD_ZERO(&read_fd_set);
                            FD_SET(fd, &read_fd_set);
                
                            int ret = select(fd + 1, &read_fd_set, NULL, NULL, &timeout);
                            if (ret == 0) {
                                dbg_printf("SSL_read timeout\n");
                                break;
                            } else if (ret < 0 && errno != EINTR) {
                                dbg_printf("select() error: %s\n", strerror(errno));
                                ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                                break;
                            }
                            continue;
                        }
                        
                        if (ssl_err == SSL_ERROR_ZERO_RETURN) {
                            dbg_printf("SSL connection closed cleanly by peer.\n");
                            ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                            break;
                        }
                
                        if (ssl_err == SSL_ERROR_SYSCALL) {
                            dbg_printf("SSL_read syscall error: %s\n", strerror(errno));
                            ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                            break;
                        }
                
                        dbg_printf("SSL_read failed with error code: %d\n", ssl_err);
                        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                }
            }
            break;
            
        case SM_SSL_CHECK_UPDATED:
            if (time(NULL) - check_connection_timer > 8) {
                pairio.connection = 0;    
            }
            else {
                pairio.connection = 1;     
            }
            new_server_addr.sin_port = htons(pairio.tcpport);
            new_server_addr.sin_addr.s_addr = inet_addr(pairio.remoteip);
            if (new_server_addr.sin_port != server_addr.sin_port) 
            {
                ssl_tcp_state = SM_SSL_CLOSE_SOCK; 
                break;
            }
            ssl_tcp_state = SM_SSL_SEND_DATA;
          break;    
          
        case SM_SSL_CLOSE_SOCK:
            dbg_printf("Shut down SSL\n");
            if (ssl != NULL)
            {
                SSL_shutdown(ssl);  
                SSL_free(ssl);
                SSL_CTX_free(ctx);
                ctx = NULL;
                ssl = NULL;
                //sleep(10);
            }
            close(fd);
            fd = -1;
            is_connected_server = false;
            ssl_tcp_state = SM_SSL_PREPARE;
            pairio.connection = 0;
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
    char                 s[50]; 
    static unsigned char connection_status = 0x0;
    
    MYSQL mysql;
    if (connection_status == pairio.connection)
        return;
    connection_status = pairio.connection;
    if (pairio.connection == 0) 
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
                sprintf(s,"update `output` set `status`=%d where id=%d;",0, i);
                mysql_query(&mysql, s); 
                //mysql_query(&mysql, "update updated set status=1;"); 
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
    char                 s[100]; 
    unsigned char        current_relay_status_byte = 0xff, bitchanged=0x00;
    int                  pair, value;
    
    MYSQL mysql;

    if (buffer[0] != 0x1a)
        return false;
      
    current_relay_status_byte = 0;
    for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        pair = buffer[2*i+1] - 0x30;
        int index = relaycfg.mapping[i];
        value = buffer[2*index+2] - 0x30;
        
        if (pair == 1 && relaycfg.control[i] == 2)  //paired
        {
            gpio_set_level(gpio_led_s[i+4], value) ;  //setup Channel LED
            gpio_set_level(gpio_io_s[i+4], value);  //setup Relay
            if (value==1) set_bit(&current_relay_status_byte, i);
        }
    }
     
    if (current_relay_status_byte != recent_relay_status.value)
    {
        mysql_init(&mysql);  
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return false;
        }
        mysql_query(&mysql, "use smart_db;");
        bitchanged = current_relay_status_byte ^ recent_relay_status.value;
        for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
        {
            if (is_set(current_relay_status_byte, i)) 
                sprintf(s,"update `output` set `status`=1 where id=%d;", i);
            else 
               sprintf(s,"update `output` set `status`=0 where id=%d;", i); 
            mysql_query(&mysql,s);
            
            if (is_set(bitchanged, i))
            {
                sprintf(s, "insert into `event_log`(`log_text`) values('Relay %d status changed by Input mapping.');", i+1);
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 200)a);");   
            }                 
        }
        mysql_query(&mysql, "update updated set status=1;");
        mysql_close(&mysql);  //close mysql connection 
        recent_relay_status.value = current_relay_status_byte; //recent_relay_status.value was assigned @initapp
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
void get_pair_para(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    static bool firsttime = true;
    int         changed;
     
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;"); 
   
    if (mysql_query(&mysql, "SELECT * FROM pair_io;") == 0) { 
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res))) {
            pairio.pair     = row[0] ? atoi(row[0]) : 0;
            strcpy(pairio.remoteip, row[1] ? row[1] : "127.0.0.1");
            pairio.tcpport  = row[2] ? atoi(row[2]) : 6402;
            pairio.crypto   = row[3] ? atoi(row[3]) : 0;
            pairio.alarm    = row[4] ? atoi(row[4]) : 0;
        }
        mysql_free_result(res);
    }
    
    if (mysql_query(&mysql, "SELECT ip FROM network ORDER BY ip DESC LIMIT 1;") == 0) { 
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res))) {
            strcpy(pairio.localmaxip, row[0]);  // Store the max IP in `localmaxip`
        }
        mysql_free_result(res);
    }
    
    // Compare the two IPs
    if (strcmp(pairio.remoteip, pairio.localmaxip) > 0) {
        pairio.type = 0;
    } else {
        pairio.type = 1;
    }
    dbg_printf("pairio.pair=%d  pairio.remoteip=%s, pairio.tcpport=%d, pairio.crypto=%d  pairio.type=%d\n", 
             pairio.pair, pairio.remoteip, pairio.tcpport, pairio.crypto, pairio.type); 

    mysql_close(&mysql);  //close mysql connection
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

//******************************************************************************
//  Function:       void get_input_status(void)
//  Description:    Get input sensor status by reading the GPIOs
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//******************************************************************************
void get_input_status(void)
{
    int  i;
    int  ret;
    static unsigned char lasttimevalue = 0;
    unsigned char currentvalue = 0;
    unsigned char diff;
    
    // read back level '0': low; '1': high
    char clevel = 0;
    
    const char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S};
    const char *led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S};
    
    time_t checktime;
      
    currentvalue = 0;
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_in_s[i], &clevel);
        if (ret < 0) {
            //dbg_perror("get gpio level wrong\n");
           continue;
        }
        if(clevel == '0')  // physical ON
        {    
            if (inputcfg.invert[i]) 
                clear_bit(&currentvalue, i);
            else 
                set_bit(&currentvalue, i);
        }
        else if (clevel == '1') //physical OFF
        {
            if (inputcfg.invert[i]) 
               set_bit(&currentvalue, i);
            else 
               clear_bit(&currentvalue, i);
        }
    }
      
    diff = lasttimevalue ^ currentvalue;
    if (diff) 
    {
        checktime = time(NULL);
        for (i=0; i<GPIO_MAXNUM_INPUT; i++) {
            if (is_set(diff, i)) {
                recent_input_status.status[i] = is_set(currentvalue,i);  
                gpio_set_level(led_s[i], recent_input_status.status[i]) ;  //setup Channel LED
                recent_input_status.t[i] = checktime;
            }
        }
        recent_input_status.currentvalue = currentvalue;
        lasttimevalue = currentvalue;
    }
    else {
        // No change detected, block-like behavior
        usleep(100000); // 100ms (adjust based on responsiveness vs. CPU)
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
                    sprintf(name,"Input_%d",i+1);
                
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('%s status changed to %s');", name, status);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");   
                if (isemailon && inputcfg.email[i]) 
                {
                    // Step 1: Check the number of rows
                    sprintf(s, "SELECT COUNT(*) FROM email_content;");
                    mysql_query(&mysql, s);
                    MYSQL_RES *result = mysql_store_result(&mysql);
                    MYSQL_ROW row = mysql_fetch_row(result);
                    int row_count = atoi(row[0]);
                    
                    // Step 2: If more than 20 rows, delete the oldest ones
                    if (row_count >= 20) {
                        sprintf(s, "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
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

std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void pairing_thread()
{
    while (running)
    {
        sync_remote_unit_status();  // blocking call
        if (pairio.pair == 1)
            usleep(10000); // sleep 10 ms
        else 
            sleep(3);
    }
}

// This thread runs everything else every 1 second
void check_update_thread()
{
    while (running)
    {
        // Run once every 1.5 seconds
        isconnectcable = cable_is_pluged();
        get_pair_para();
        get_input_relay_cfg();
        relay_keep_or_clear_disconnection();
        generate_input_log_email();
        generate_relay_email();
        alarm_log_email_connection();
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}

void get_input_state_thread()
{
    while (running)
    {
        get_input_status();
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


  

