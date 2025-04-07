#include "rlh-pairing-output.h"

#define MAX_CLIENTS 10

using namespace std;

map<int,long> map_ssl_socket;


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
int  gpio_unexport(int number)
{
    int  fd;
    char gpio_str[8] =  { '\0' };
    int  len;
    
    fd = open("/sys/class/gpio/unexport", O_WRONLY);
    if (fd < 0) {
          dbg_perror("open gpio unexport");
          return -1;
    }
    
    sprintf(gpio_str, "%d", number);
    len = strlen(gpio_str);
    if (write(fd, gpio_str, len) < len) {
        dbg_perror("write to unexport");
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
int gpio_set_edge(const char *port)
{
    int  ret = 0;
    int  fd = -1;
    char dir_path[MAX_OUTPUT] = {'\0'};
    char dir_write[5] = {'\0'};
    
    sprintf(dir_path, "/sys/class/gpio/%s/edge", port);
    fd = open(dir_path, O_RDWR);
    if (fd < 0) {
        dbg_perror("open gpio edge");
        return -1;
    }

  strcpy(dir_write, "both");

    ret = write(fd, dir_write, strlen(dir_write));
    if (ret < 0) {
        dbg_perror("write gpio edge");
        close(fd);
      return -1;
    }
    
    close(fd);
    return 0;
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
    int gpio_out[GPIO_MAXNUM_OUTPUT] = {OUTPUT_1,OUTPUT_2,OUTPUT_3,OUTPUT_4,OUTPUT_5,OUTPUT_6,OUTPUT_7,OUTPUT_8};
    int gpio_led[9] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT};                                          
    
    //const char *gpio_out_s[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
    //const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

    
    int ret = 0;
    int i;

    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++)
    {
        ret = gpio_export(gpio_out[i]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_out_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }
       
    for (i=0; i<GPIO_MAXNUM_OUTPUT+1; i++)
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


//******************************************************************************
//  Function:       void store_client_ip_database(struct in_addr client)
//  Description:    Store the client IP address to database who was connected this device.
//  Input:          struct in_addr client
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
void store_client_ip_database(struct in_addr client)
{
     MYSQL mysql;
     MYSQL_RES *res;
     MYSQL_ROW row;

     mysql_init(&mysql);  //Before connect mysql, initialize the handler first
     if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
       {
          mysql_close(&mysql);  //close mysql connection
          return;
       }
     mysql_query(&mysql, "use smart_db;");
      
     char s[100]; 
     //client_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
     sprintf(s, "insert into `event_log`(`log_text`) values('%s connected !');", inet_ntoa(client));
     mysql_query(&mysql, s); 
     mysql_close(&mysql);  //close mysql connection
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
    for (i=0; i<8; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_out_s[i], &clevel);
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
//  Function:       void record_connection(void )
//  Description:    Store connection to database.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
void record_connection(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[500];
    char body[300];
    char subject[100];
    
    static unsigned char pre_connection_status = 0;
    unsigned char email_notification_on = 0;
    
    if (pre_connection_status ^ pairo.connection == 0 )
        return;
    
    pre_connection_status = pairo.connection;
    dbg_printf("Status Changed! cur_output_status = %d\n", pairo.connection);
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
    
    //record connection to the table pair_o
    if (pairo.connection) 
        mysql_query(&mysql, "UPDATE pair_o SET connection=1;");
    else 
        mysql_query(&mysql, "UPDATE pair_o SET connection=0;");
    
    if (pairo.alarm) 
    {
        gpio_set_level(gpio_alarm_s[0], pairo.connection == 0 ? 1 : 0);
        snprintf(subject, sizeof(subject), "The connection is %s", pairo.connection ? "On" : "Off");
        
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
            snprintf(body, sizeof(body), "The connection between Output and Input was %s \\n\\nRLH Industries Smart Relay Device", pairo.connection ? "On" : "Off");
            snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
            mysql_query(&mysql, s);
        }
    }
    else 
    {
       gpio_set_level(gpio_alarm_s[0], 0) ;
    }
    mysql_close(&mysql);  //close mysql connection
}


//******************************************************************************
//  Function:       void email_notification(void )
//  Description:    Store email notifications to the database.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:        
//*******************************************************************************
void email_notification(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[800];
    char body[600];
    char subject[100];
    char name[100];
    char relaystatus[4];
    
    static unsigned char pre_output_status =0xff;
    unsigned char cur_output_status = 0x00;
    unsigned char email_notification_on = 0;
    unsigned char diff_bit;
    
    
    
    static struct timespec checktime = {0};
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);  // Get the current time

    long diff_ms = (now.tv_sec - checktime.tv_sec) * 1000 + 
                   (now.tv_nsec - checktime.tv_nsec) / 1000000;

    if (diff_ms < 200)  // Check if less than 100 milliseconds
        return;
    checktime = now;  // Update the last check time
    
    cur_output_status = get_output_status();
    
    if ((cur_output_status ^ pre_output_status) == 0)
        return;
    
    diff_bit = cur_output_status ^ pre_output_status;
    pre_output_status = cur_output_status;
    
    dbg_printf("Status Changed! cur_output_status = %d\n", cur_output_status);
    
    mysql_init(&mysql);  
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
    
    if (!email_notification_on) {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        if (is_set(diff_bit,i)) 
        {
            if (is_set(cur_output_status,i) ) 
                strcpy(relaystatus, "Off");
            else 
                strcpy(relaystatus, "On");
            
            if (strlen(relaycfg.name[i]) != 0) 
                strcpy(name, relaycfg.name[i]);
            else 
                sprintf(name, "Relay_%d", i+1);
            
            if (relaycfg.email[i]) 
            {
                // Step 1: Check the number of rows
                snprintf(s, sizeof(s),"SELECT COUNT(*) FROM email_content;");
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
                snprintf(body, sizeof(body),"%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Relay Device", name, relaystatus, relaycfg.note[i]);	
                snprintf(subject, sizeof(subject),"%s status was changed", name);
                snprintf(s, sizeof(s), "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                mysql_query(&mysql, s); 
            }
        }
    }
    
    mysql_close(&mysql);  //close mysql connection
}


//****************************************************************************
//  Function:
//      void execute_shell_cmd(const char *cmd) 
// 
//  Summary:    Execute a shell command    
//             
//  Description:        
//        Returns after the command has been completed.
//  PreCondition: None
//     
//  parameters: The shell command.
//      
//  Remarks:
//     None.
// *************************************************************************
void execute_shell_cmd(const char *cmd)   
{   
    char ps[1024] = {0};   
    FILE *ptr;   
    strcpy(ps, cmd);   
    if((ptr=popen(ps, "r"))!=NULL)   
    {   
        pclose(ptr);   
        ptr = NULL;   
    }   
}

//****************************************************************************
//  Function:
//       int init_daemon(void) 
// 
//  Summary:    To create a linux daemon
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
//int init_daemon(void) 
//{ 
//    int pid; 
//    int i; 
// 
//    signal(SIGTTOU,SIG_IGN);
//    signal(SIGTTIN,SIG_IGN);
//    signal(SIGTSTP,SIG_IGN);
//    signal(SIGHUP,SIG_IGN);
//    
//    pid = fork();
//    if(pid > 0) {
//     exit(0); 
//  }
//    else if(pid < 0) { 
//         return -1;
//    }
// 
//    setsid();
// 
//    pid=fork();
//    if( pid > 0) {
//        exit(0);
//    }
//    else if( pid< 0) {
//        return -1;
//    }
//    for(i=0;i< NOFILE;close(i++));
//
//    chdir("/");
// 
//    umask(0);
// 
//    signal(SIGCHLD,SIG_IGN); 
//    
//    return 0;
//}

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
int init_app(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    int         i;
    int         status,control;
    
    get_pair_para();
    get_relay_cfg();
       
    for (i=0;i<GPIO_MAXNUM_OUTPUT;i++) 
    {
        relaycfg.name[i][0] = 0;
        relaycfg.note[i][0] = 0;
    }
    
    pairo.connection = 0;
    gpio_set_level(gpio_alarm_s[0], 0) ;  
    databasestatus.currentvalue = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return -1;
    }
    
    mysql_query(&mysql, "use smart_db;"); 
    if (mysql_query(&mysql, "select status from output;") == 0) 
    { 
        i = 0;
        res = mysql_store_result(&mysql);
        while (row = mysql_fetch_row(res))
        {
            if (row[0] != NULL) 
            {
                status = atoi(row[0]);
                //control = atoi(row[1]);
                if (status == 1) 
                    set_bit(&databasestatus.currentvalue, i);
                gpio_set_level(gpio_led_s[i], status) ;  //setup Channel LED
                gpio_set_level(gpio_out_s[i], status) ;  //setup Relay
            }
            i++;
            if (i >= GPIO_MAXNUM_OUTPUT) break;
        }
        mysql_free_result(res);
    } 
    mysql_close(&mysql);  //close mysql connection
    return 0;
}

//****************************************************************************
//  Function:
//       void check_recent_updated(void)
//  Summary:    check recent system parameter changed
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
// *************************************************************************
void check_recent_updated(void)
{
    static time_t checktime = 0;
    
    if (time(NULL) - checktime > CHECK_RECENT_UPDATED_PEROID)
    {
        get_relay_cfg();
        //get_pair_para();
        checktime = time(NULL);
    }
}


//*************************************************************************************
//  Function:
//    void confige_default(void)   
//
//  Description:
//        
//  Remarks:
//    None
//*************************************************************************************  
void confige_default(void) 
{
    MYSQL mysql;
         
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;"); 
     
    mysql_query(&mysql, "drop database smart_db;");
    mysql_query(&mysql, "create database smart_db;");
    mysql_close(&mysql);  //close mysql connection
      
    execute_shell_cmd("mysql -uroot -prlh@admin smart_db</usr/smart_db.sql");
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
//     void recv_sensor_status(void)
//
//  Summary:Pair to the input sensor and build connection between the input and the relay.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: None.
// *************************************************************************
void recv_sensor_status(void)
{
    if (pairo.type == 0) {
        if (pairo.crypto == 0)
            recv_sensor_status_by_tcp();
        else 
            recv_sensor_status_by_ssl();
    } 
    else {
        if (pairo.crypto == 0)
            manyrelay2singleinput_by_tcp();
        else 
            manyrelay2singleinput_by_ssl();
    }  
    
}

//****************************************************************************
//  Function:
//     void recv_sensor_status_by_tcp(void)
//
//  Summary:receive message from input sensor by TCP / Encrypto TCP
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//*************************************************************************
void recv_sensor_status_by_tcp(void)
{
    static enum _tcpState
    {
        SM_SERVER_PREPARE = 0,
        SM_CHECK_UPDATED,
        SM_CREATE_SOCK,
        SM_BIND,
        SM_LISTEN,
        SM_ACCEPT,
        SM_OPERATION,
        SM_CLOSE_SOCK
    } tcpstate = SM_SERVER_PREPARE;
    
    static struct sockaddr_in server_addr,client_addr,parter_addr;
    static int                client_len;
    struct sockaddr_in        new_client_addr;
    static time_t             checktime, checkreadtimer,checkwritetimer;
    
    int wlen;
    int newsockfd;
    
    int k, i,rc, on=1;
    
    struct timeval timeout;  
    
    char rxbuff[50] = {0};
    
    bool done = false;
    
    static int fd = -1;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    //if (!(pairo.pair && !pairo.type && !pairo.crypto && isconnectcable))
    //{
    //    if (fd != -1) 
    //    {
    //         close(fd);   //sucess return 0, error return -1
    //         fd = -1;
    //         dbg_printf("Close fd in TCP\n");
    //         
    //         for (i = 0; i < FD_SETSIZE; i++)
    //         {
    //            if (FD_ISSET (i, &read_fd_set))
    //               close (i);
    //         }
    //         pairo.connection = 0;
    //         tcpstate = SM_SERVER_PREPARE;
    //     }
    //     return;
    // } 
    
    switch (tcpstate)
    {
       case SM_SERVER_PREPARE:
            if (fd == -1) 
            {
                tcpstate = SM_CREATE_SOCK;
                dbg_printf("To create a new socket\n");
            }
            else 
            {
                tcpstate = SM_ACCEPT;
            }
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
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            bzero(&parter_addr, sizeof(struct sockaddr_in));
            parter_addr.sin_port = htons(pairo.tcpport);
            parter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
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
           if (listen(fd, FD_SETSIZE) < -1)  //backlog=8
           {
               if (time(NULL) - checktime > 5) {
                   tcpstate = SM_CLOSE_SOCK;
               }
               break;
           }
           dbg_printf("SM_LISTEN\n");
           //set to blocking mode to save usage of CPU
           //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
           FD_ZERO(&active_fd_set);
           FD_ZERO(&read_fd_set);
           FD_ZERO(&write_fd_set);
           FD_SET(fd, &active_fd_set);
           
           tcpstate = SM_ACCEPT;
           break;

      case SM_ACCEPT:
      case SM_OPERATION:
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           FD_SET(fd, &active_fd_set);
           read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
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
               usleep(10000); // Sleep 10ms on timeout to prevent spinning
               dbg_printf("Timeout\n");
               tcpstate = SM_CHECK_UPDATED;
               return;
           }
           
           // Service all the sockets with input pending.
           for (i = 0; i < FD_SETSIZE; i++)
           {
               if (FD_ISSET (i, &read_fd_set))
               {
                   if (i == fd)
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
                       if (parter_addr.sin_addr.s_addr == 0 ||
                          (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr))
                       {
                            //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block  
                            FD_SET (newsockfd, &active_fd_set);
                            //pairo.connection = 1;
                            //checkreadtimer = time(NULL);
                            checkwritetimer = time(NULL);
                            //dbg_printf("newsockfd = %d,pairo.connection = %d\n",newsockfd, pairo.connection); 
                       }
                       else 
                       {
                            close(newsockfd);
                            newsockfd = -1;
                       }  
                       
                   }
                   else 
                   {
                        client_len = sizeof(client_addr);
                        wlen = recvfrom(i, rxbuff, 18, 0, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                        if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr) 
                        {
                            continue;
                        }
                        
                        //wlen = recv(i, rxbuff, 18, 0);
                        if (wlen > 0)
                        {
                            process_income_message(rxbuff);
                            //if (process_income_message(rxbuff))
                            //{
                                  //checkreadtimer = time(NULL);
                                  //pairo.connection = 1;
                            //}
                            #ifdef DEBUG
                            for (i=0;i<wlen;i++) {
                               dbg_printf("%x ", rxbuff[i]);
                               if (rxbuff[i] == 0x1c) dbg_printf("\n");
                            }
                            #endif
                            continue;
                        }
                        else if (wlen == 0) // Connection closed by peer
                        {
                            dbg_printf("Connection closed by peer.\n");
                            close(i);
                            FD_CLR(i, &active_fd_set);
                            continue;
                        }
                        else 
                        {
                            if (errno == EAGAIN || errno == EWOULDBLOCK)
                            {
                                // Non-blocking mode: No data available, normal case
                                dbg_printf("No data available yet, will try again.\n");
                            }
                            else
                            {
                                dbg_printf("recv() error: %s\n", strerror(errno));
                                close(i);
                                FD_CLR(i, &active_fd_set);
                                continue;
                            }
                        }
                    }
               }
           }
           
           if (time(NULL) - checkwritetimer > 5)
           {
               for (i = 0; i < FD_SETSIZE; i++)
               {
                   if (FD_ISSET (i, &write_fd_set))
                   {
                       if (i != fd)
                        {
                            wlen = send(i, tbuffer, 10, 0);
                            if (wlen >= 0) 
                            { //succefully
                                dbg_printf("Sent out 10 dummy bytes\n");
                                //pairo.connection = 1;
                                continue;
                            }
                            else 
                            {
                               close(i);
                               FD_CLR (i, &active_fd_set);
                               continue;
                            }
                        }
                   }
               }
               
               
               checkwritetimer = time(NULL);
           }
           tcpstate = SM_CHECK_UPDATED;	  	
           break;

      case SM_CHECK_UPDATED:
           pairo.connection = 0;
           for (i = 0; i < FD_SETSIZE; i++) {
               if (FD_ISSET(i, &active_fd_set) && i != fd) {  // Ignore listening socket
                   pairo.connection = 1;
               }
           }
           //new_client_addr.sin_port = htons(pairo.tcpport);
           //new_client_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
           //if (new_client_addr.sin_port != parter_addr.sin_port || new_client_addr.sin_addr.s_addr != parter_addr.sin_addr.s_addr) 
           //{
           //    tcpstate = SM_CLOSE_SOCK;
           //    break;
           // }
           // else {
           //     tcpstate = SM_ACCEPT;
           //     //dbg_printf("goto SM_ACCEPT\n");
           //      break;
           //  }
            tcpstate = SM_ACCEPT;
            break;
            
        case SM_CLOSE_SOCK:
           if (fd != -1)
           {
               close(fd);   //sucess return 0, error return -1
               fd = -1;
           }
           for (i = 0; i < FD_SETSIZE; i++)
           {
               if (FD_ISSET (i, &read_fd_set) || FD_ISSET (i, &write_fd_set))
               {
                   close (i);
                   dbg_printf("Close the socket %d\n",i);
               }
           }
           tcpstate = SM_SERVER_PREPARE;
           pairo.connection = 0;
           //pairo.connection = 0;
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
long get_ssl_socket(int fd )
{
    map<int, long>::iterator it = mapSSLSocket.find(fd);
    if (it != mapSSLSocket.end() )
        return it->second;
    return 0;
}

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
void erase_ssl_socket(int fd)
{
    map<int, long>::iterator key = mapSSLSocket.find(fd);
    if(key != mapSSLSocket.end())
    {
        mapSSLSocket.erase(key);
    }
}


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
void close_ssl_socket(void)
{
    map<int, long>::iterator it;
    if (mapSSLSocket.empty())
        return;
    for(it = mapSSLSocket.begin(); it != mapSSLSocket.end();)
    {
        SSL_shutdown((SSL*)it->second);  
        SSL_free((SSL*)it->second);
        mapSSLSocket.erase(it++);
    }
}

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
void recv_sensor_status_by_ssl(void)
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
    
    int newsockfd;
    int client_len;
    int k, i, max_sd;
    
    static time_t checktime;
    //static time_t checkreadtimer;
    static time_t checkwritetimer;
    
    int rc, on;
    
    struct timeval timeout;
    
    char buffer[50];
    int wlen;
    bool done = false;
    long sslptr;
    
    SSL *newsslfd;
    static SSL *ssl;    
    static SSL_CTX *ctx;
    static int fd = -1;
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    int client_sockets[MAX_CLIENTS];
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

  
    //if (!(pairo.pair && !pairo.type && pairo.crypto && isconnectcable))
    //{                                              
    //     if (ctx != NULL) 
    //     {
    //         close_ssl_socket();
    //         SSL_CTX_free(ctx);
    //         ctx = NULL;
    //         dbg_printf("Free ctx\n");
    //         pairo.connection = 0;
    //         sslstate = SM_SSL_PREPARE;
    //     }
    //     if (fd != -1)  
    //     {
    //          close(fd);
    //          fd = -1;
    //          dbg_printf("Close SSL fd\n");
    //          pairo.connection = 0;
    //          sslstate = SM_SSL_PREPARE;
    //     }
    //     return;
    //}      
  
  // dbg_printf("pairo.crypto = %d!\n", pairo.crypto);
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
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            parter_addr.sin_port = htons(pairo.tcpport);
            parter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            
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
                usleep(10000); // Sleep 10ms on timeout to prevent spinning
                dbg_printf("Timeout\n");
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
            }
            // Service all the sockets with input pending.
            //dbg_printf("RUNNING here step 2\n");
            for (i = 0; i < FD_SETSIZE; i++)
            {
                if (FD_ISSET (i, &read_fd_set))
                {
                    if (i == fd)
                    {
                         //Connection request on original socket.
                         client_len = sizeof(client_addr);
                         newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                         if (newsockfd < 0)
                          {
                              dbg_perror ("accept");
                              continue;  //ignore the newsockfd
                          }
                         if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                          {
                              close(newsockfd);
                              newsockfd = -1;
                              continue;
                          }
                         dbg_printf("RUNNING here step 3\n");

                         newsslfd = SSL_new (ctx);
                         SSL_set_fd (newsslfd, newsockfd);
                         
                         k = SSL_accept (newsslfd);
                         if (0 >= k) //The TLS/SSL handshake was not successful
                         {
                            dbg_printf("SSL_accept failed with errno: %d (%s)\n", errno, strerror(errno));
                            ERR_print_errors_fp(stderr);
                            continue;
                         } 
                         else if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                         {
                              //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                              FD_SET (newsockfd, &active_fd_set);
                              
                              mapSSLSocket.insert(pair<int, long>(newsockfd, (long)newsslfd));
                              
                              #ifdef DEBUG 
                              ShowCerts(newsslfd);
                              #endif
                              pairo.connection = 1;
                              //checkreadtimer = time(NULL);
                              checkwritetimer = time(NULL);
                              //break; 
                         }  
                    }
                    else 
                    {
                        dbg_printf("socket %d is ready\n ", i);
                        sslptr = get_ssl_socket(i);
                        if (sslptr == 0) //we can not find the SSL pointer in the map
                        {
                            close (i);
                            FD_CLR (i, &active_fd_set);
                            continue; 
                        }
                        checktime = time(NULL);
                        while (true) 
                        {
                            wlen = SSL_read((SSL*)sslptr, buffer, 18);
                            if (wlen > 0 || (time(NULL) - checktime > 2)) 
                                break;
                            usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        //dbg_printf("read %d data\n ", wlen);
                        if (wlen > 0)  
                        { //The read operation was successful
                               #if defined (DEBUG)
                               for (int c=0;c<wlen;c++)
                               {
                                  dbg_printf("%x ", buffer[c]);
      	                          if (buffer[c] == 0x1c) dbg_printf("\n");
                               }
                               #endif
                               process_income_message(buffer);
                               pairo.connection = 1;
                               continue;      
                        }
                        else 
                        {
                             dbg_printf("This socket can not be reached!\n");
                             close(i);
                             SSL_shutdown((SSL*)sslptr);  
                             SSL_free((SSL*)sslptr);
                             mapSSLSocket.erase(i);
                             FD_CLR (i, &active_fd_set);
                             continue;
                        } 
                    }
                }
            }
            
            if (time(NULL) - checkwritetimer > 5)
            {
                for (i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &write_fd_set))	//for testing the other side still is live.
                      {
                          if (i != fd) 
                          {
                              sslptr = get_ssl_socket(i);
                              if (sslptr == 0)   
                                 continue; 
                              wlen = SSL_write((SSL*)sslptr, tbuffer, 10);
                              if (wlen >= 0) 
                               { 
                                  dbg_printf("Sent out 10 dummy bytes\n");
                                  continue;
                               }
                              else 
                               {
                                   mapSSLSocket.erase(i);
                                   close(i);
                                   SSL_shutdown((SSL*)sslptr);  
                                   SSL_free((SSL*)sslptr);
                                   FD_CLR (i, &active_fd_set);
                                   continue;
                               }
                          }
                    }
                }
                checkwritetimer = time(NULL);
            }
            
            if (mapSSLSocket.empty()) {
                pairo.connection = 0;
                dbg_printf("All Client disconnected!\n");
            }
            //sslstate = SM_SSL_CHECK_UPDATED;
            sslstate = SM_SSL_PREPARE;
            //break;
       case SM_SSL_CHECK_UPDATED:
            //newparter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            //newparter_addr.sin_port = htons(pairo.tcpport);
            //
            //if (newparter_addr.sin_port != parter_addr.sin_port || newparter_addr.sin_addr.s_addr != parter_addr.sin_addr.s_addr) 
            //{
            //    sslstate = SM_SSL_CLOSE_SOCK;
            //    break;
            //}
            sslstate = SM_SSL_PREPARE;
          break;
          
      case SM_SSL_CLOSE_SOCK:
           close_ssl_socket();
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
           pairo.connection = 0;
           break;
       default: 
           sslstate = SM_SSL_CLOSE_SOCK;
           break;
    }
}

//****************************************************************************
//  Function:
//     void ShowCerts(SSL* ssl) 
//
//  Summary:	 show the certificates (if available) 
//  Description:		
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void ShowCerts(SSL* ssl)                                                            
{   
	  
	  X509 *cert;                                                                     
    char *line;                                                                     
                                                                                    
    cert = SSL_get_peer_certificate(ssl);	/* Get certificates (if available) */     
    if ( cert != NULL )                                                             
    {                                                                               
        dbg_printf("Server certificates:\n");                                           
        line = X509_NAME_oneline(X509_get_subject_name(cert), 0, 0);                
        dbg_printf("Subject: %s\n", line);                                              
        free(line);                                                                 
        line = X509_NAME_oneline(X509_get_issuer_name(cert), 0, 0);                 
        dbg_printf("Issuer: %s\n", line);                                               
        free(line);                                                                 
        X509_free(cert);                                                            
    }                                                                               
    else                                                                            
        dbg_printf("No certificates.\n");                                               
}   




/****************************************************************************
  Function:
     void manyrelay2singleinput_by_tcp(void)

  Summary:many (up to 8) relay(acts as client) receive message from single input sensor (acts as server)
  Description:
  PreCondition: None
  parameters: 
  return:  None 
  Remarks: 
 *************************************************************************/
void manyrelay2singleinput_by_tcp(void)
{
    static enum _tcpState
    {
        SM_TCP_PREPARE = 0,
        SM_CREATE_SOCK,
        SM_CONNECT,
        SM_CHECK_UPDATED,
        SM_RECEIVE_DATA,
        SM_CLOSE_SOCK
    } tcpstate = SM_TCP_PREPARE;
    
    static struct sockaddr_in server_addr;
    struct sockaddr_in new_server_addr;
    static char buffer[20] = "0x30";
    static int fd = -1;
    static bool buildconnection = false;
    
    int i, wlen, rc, on=1;
    
    int error;
    bool ret;
    
    struct timeval timeout; 
    
    static time_t checktime;
    static time_t checkreadtimer;
    static time_t checkwritetimer;
    
    static int  count_fd_not_in_write_fd_set = 0;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char          tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    //if (!(pairo.pair && pairo.type && !pairo.crypto && isconnectcable))
   // {
    //    if (fd != -1) 
    //    {
    //        close(fd);
    //        fd = -1; 
    //        pairo.connection = 0;
    //        buildconnection = false;
    //        tcpstate = SM_TCP_PREPARE;
    //    }
    //    return;
    //} 
    
    switch (tcpstate)
    {
       case SM_TCP_PREPARE:
            if (fd == -1) 
            {
                tcpstate = SM_CREATE_SOCK;
                buildconnection = false;
                dbg_printf("Goto create socket\n");
            }
            else 
            {
                //tcpstate = SM_CONNECT;
                if (buildconnection)
                   tcpstate = SM_RECEIVE_DATA;
                else 
                 tcpstate = SM_CONNECT;
            }
            break;
       case SM_CREATE_SOCK:
       	    if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_TCP_PREPARE;
                break;
            }
            rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(fd);
                break;
            } 
            dbg_printf("Created a socket\n");
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            pairo.connection = 0;
            
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            tcpstate = SM_CONNECT;
            checktime = time(NULL);
            //break;
            
       case SM_CONNECT:
            dbg_printf("Connect to the server\n");
            if(connect(fd,(struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) 
            {
                FD_ZERO(&write_fd_set);
                FD_SET(fd, &write_fd_set);
                error = -1;
                ret = false;
                timeout.tv_sec = 4;  //every loop, we need assign timeout again
                timeout.tv_usec = 0;
                if( select(fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
                {
                    wlen = sizeof(int);
                    getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
                    if(error == 0)  ret = true;
                    else ret = false;
                } 
                else ret = false;
            }
            else {
                ret = true;
            }
            
            if(!ret) {
                dbg_perror("select");
                if (time(NULL) - checktime > 6)
                {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
    
            buildconnection = true;
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            pairo.connection = 1;
            checkreadtimer = time(NULL);
            tcpstate = SM_RECEIVE_DATA;
           //break;     
       case SM_RECEIVE_DATA:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set;
            rc = select (fd+1, &read_fd_set, &write_fd_set,  NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                close(fd);
                fd = -1;
                tcpstate = SM_CHECK_UPDATED;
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
                usleep(10000); // Sleep 10ms on timeout to prevent spinning
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc > 0)
            {
                if (FD_ISSET (fd, &read_fd_set))
                {
                    wlen = recv(fd, buffer, MSGLENGTH, 0);
                    if (wlen > 0) 
                    {
                        process_income_message(buffer);
                        #ifdef DEBUG  
                        for (i=0;i<wlen;i++) 
                        {
                            dbg_printf("%x ", buffer[i]);
                            if (buffer[i] == 0x1c) dbg_printf("\n");
                        }
                        #endif 
                       
                        tcpstate = SM_CHECK_UPDATED;
                        checkwritetimer = time(NULL);
                        //dbg_printf("checkreadtimer: %d\n", checkreadtimer);
                        //break;    
                    }
                    else if (wlen == 0) // Connection closed by peer
                    {
                        dbg_printf("Connection closed by peer.\n");
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                        break; 
                    }
                    else if (wlen < 0) // if (length < 0), something is wrong  
                    {
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                        {
                            // Non-blocking mode: No data available, normal case
                            dbg_printf("No data available yet, will try again.\n");
                        }
                        else
                        {
                            dbg_printf("recv() error: %s\n", strerror(errno));
                            close(fd);
                            FD_CLR(fd, &read_fd_set);
                            FD_CLR(fd, &write_fd_set);
                        }
                        tcpstate = SM_CLOSE_SOCK;
                        break; 
                    }
                }
                
                if (time(NULL) - checkwritetimer > 5)
                {
                    if (FD_ISSET (fd, &write_fd_set))//for testing the other side still is live.
                    {
                        wlen = send(fd, tbuffer, 10, 0);
                        dbg_printf("Sent out 10 bytes dummy\n");
                        //dbg_printf("checkreadtimer: %d\n", checkreadtimer);
                        if (wlen <= 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            tcpstate = SM_CLOSE_SOCK;
                            break;
                        }
                        else {
                            checkwritetimer = time(NULL);    
                        }
                        count_fd_not_in_write_fd_set = 0;
                    }
                    else {
                        count_fd_not_in_write_fd_set++;
                        if (count_fd_not_in_write_fd_set > 2) {
                            tcpstate = SM_CLOSE_SOCK;
                            break;
                        }
                    }
                    
                }
                tcpstate = SM_CHECK_UPDATED;
                break;
              }
            break;
       
       case SM_CHECK_UPDATED:
            if (time(NULL) - checkreadtimer > 10) {
                tcpstate = SM_CLOSE_SOCK;
                break;                
            }
            //new_server_addr.sin_port = htons(pairo.tcpport);
            //new_server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            //if (new_server_addr.sin_port != server_addr.sin_port 
            //  || new_server_addr.sin_addr.s_addr != server_addr.sin_addr.s_addr
            //)
            //{
            //   tcpstate = SM_CLOSE_SOCK;
            //   break;
            //}
            tcpstate = SM_TCP_PREPARE;
            break;
    
       case SM_CLOSE_SOCK:
           dbg_printf("pairo.connection = %d, Closing the socket!\n", pairo.connection);
           close(fd);
           fd = -1;
           pairo.connection = 0;
           buildconnection = false;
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
void manyrelay2singleinput_by_ssl(void)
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
        SM_SSL_OPERATION,
        SM_SSL_CLOSE_SOCK
    } sslstate = SM_SSL_PREPARE;
    
    static struct sockaddr_in server_addr;
    struct sockaddr_in new_server_addr;
    static char buffer[20] = "0x30";
    
    int i, wlen;
    
    int error = -1;
    bool ret = false;
    int retconnect;
    int rc, on = 1, err;

    struct timeval timeout;  
    static int fd = -1;
    static SSL *ssl2 = NULL;
    static SSL_CTX *ctx2 = NULL;

    static time_t checktime;
    static time_t checkwritetimer;

    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char   tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    //if (!(pairo.pair && pairo.type && pairo.crypto && isconnectcable))
    //{
    //    if (ssl2 != NULL)
    //    {
    //        SSL_shutdown(ssl2);  
    //        SSL_free(ssl2);
    //        ssl2 = NULL;
    //        SSL_CTX_free(ctx2);
    //        ctx2 = NULL;
    //        pairo.connection = 0;
    //    }   
    //    if (fd != -1) 
    //    {
    //       close(fd);
    //       fd = -1;
    //       pairo.connection = 0;
    //    }
    //    sslstate = SM_SSL_PREPARE;
    //    return;
    //}
    
    switch (sslstate)
    {
       case SM_SSL_PREPARE:
           if (ssl2 != NULL) 
               sslstate = SM_SSL_OPERATION;
           else 
               sslstate = SM_SSL_INIT;
           break;
       case SM_SSL_INIT:
           dbg_printf("SM_SSL_INIT\n");
           OpenSSL_add_ssl_algorithms (); //Load the algorithms library    // OpenSSL_add_all_algorithms();
           SSL_load_error_strings ();  //load error message 
           ctx2 = SSL_CTX_new( TLS_client_method() );
           if (NULL == ctx2) 
                break;
            
           // Load CA certificate to verify server
           if (!SSL_CTX_load_verify_locations(ctx2, "/etc/ssl/output/certs/ca.crt", NULL)) {
               ERR_print_errors_fp(stderr);
               SSL_CTX_free(ctx2);
               ctx2 = NULL;
               break;
           }
           
           // Load client certificate and private key
           if (SSL_CTX_use_certificate_file(ctx2, "/etc/ssl/output/certs/server.crt", SSL_FILETYPE_PEM) <= 0) {
               ERR_print_errors_fp(stderr);
               SSL_CTX_free(ctx2);
               ctx2 = NULL;
               break;
           }
           if (SSL_CTX_use_PrivateKey_file(ctx2, "/etc/ssl/output/certs/server.key", SSL_FILETYPE_PEM) <= 0) {
               ERR_print_errors_fp(stderr);
               SSL_CTX_free(ctx2);
               ctx2 = NULL;
               break;
           }
           sslstate = SM_CREATE_SOCK;
       case SM_CREATE_SOCK: //create a normal socket
           if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
           {
               sslstate = SM_SSL_PREPARE;
           }
           
           rc = setsockopt(fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
           if (rc < 0)
           {
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(fd);
                fd = -1;
                break;
            } 
           
            //Enable TCP Keep-Alive
            rc = setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(fd);
                fd = -1;
                break;
            }
    
           bzero(&server_addr, sizeof(struct sockaddr_in));
           server_addr.sin_family = AF_INET;
           server_addr.sin_port = htons(pairo.tcpport);
           server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
           sslstate = SM_SSL_CREATE_SOCK;
           //break;
            
       case SM_SSL_CREATE_SOCK:
           dbg_printf("SSL create socket\n");
           ssl2 = SSL_new(ctx2);    // create a ssl socket
           if (NULL == ssl2) 
              break;
           if (0 >= SSL_set_fd (ssl2, fd))  //apply a ssl socket 
           {    
               dbg_perror("Attach to Line fail!\n");
               break;
           }
           sslstate = SM_CONNECT;
           checktime = time(NULL);
           

       case SM_CONNECT:  //normal connect
           //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
           FD_ZERO(&write_fd_set);
           FD_SET(fd, &write_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           if(select(fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
           {
               wlen = sizeof(int);
               getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
               if(error == 0)  
                   ret = true;
               else 
                   ret = false;
           }
           else 
               ret = false;

           if(!ret) 
           {
               dbg_perror("select");
               if (time(NULL) - checktime > 10)
               {
                  sslstate = SM_SSL_CLOSE_SOCK;
               }
               break;
           }
           
           if(connect(fd,(struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) != -1)
           {
               sslstate = SM_SSL_CONNECT;
               dbg_printf("The TCP handshake was successful\n"); 
           }
           else 
           {
               if (time(NULL) - checktime > 5)
               sslstate = SM_SSL_CLOSE_SOCK;
               break;
           }
           checktime = time(NULL);	
           //break;
       case SM_SSL_CONNECT:
           FD_ZERO(&write_fd_set);
           FD_SET(fd, &write_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           if(select(fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
           {
               wlen = sizeof(int);
               getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
               if(error == 0)  ret = true;
               else ret = false;
           }
           else ret = false;
           
           if(!ret) {
              dbg_perror("select SM_SSL_CONNECT");
              if (time(NULL)- checktime > 6)
                  sslstate = SM_SSL_CLOSE_SOCK;
              break;
           }
           retconnect = SSL_connect(ssl2);
           if (retconnect <=0) 
           {
               if (time(NULL)- checktime > 10)
               {
                   sslstate = SM_SSL_CLOSE_SOCK;
               }
               break;
           }
           sslstate = SM_SSL_OPERATION;
           //break;
       case SM_SSL_OPERATION:
           FD_ZERO(&read_fd_set);
           FD_ZERO(&write_fd_set);
           FD_SET(fd, &write_fd_set);
           FD_SET(fd, &read_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           rc = select(fd+1, &read_fd_set, &write_fd_set,  NULL, &timeout);
           if (rc < 0 && rc != -1)
           {
               dbg_perror ("select");
               sslstate = SM_SSL_CLOSE_SOCK;
               dbg_printf("It is here, step 7\n");
               break;
           }
           else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
           {
               dbg_printf("errno = %d, fd = %d\n",errno, fd);
               sslstate = SM_SSL_CHECK_UPDATED;
               break;
           }
           else if (rc == 0 ) //timeout
           {
                dbg_printf("Timeout\n");
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
           }
           else if (rc > 0) 
           {
                if (FD_ISSET (fd, &read_fd_set)) 
                {
                    checktime = time(NULL);
                    while (true) 
                    {
                        wlen = SSL_read(ssl2, buffer, 18);
                        if (wlen > 0 || (time(NULL) - checktime > 3)) 
                            break;
                        usleep(10000); // Prevent CPU overuse
                    }
                    
                    dbg_printf("SSL_read wlen = %d\n",wlen);
                    if (wlen > 0) 
                    {
                        process_income_message(buffer);
                        #ifdef DEBUG      	   
                        for (i=0;i<wlen;i++)
                        {
                           dbg_printf("%x ", buffer[i]);
                           if (buffer[i] == 0x1c) dbg_printf("\n");
                        }
                        #endif	  
                    }
                    else if (wlen <= 0)  
                    {// ==0 the parter quit; if (length < 0) ,something is wrong
                        sslstate = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                }
                
                if (time(NULL) - checkwritetimer > 5) //using this to judge if the socket is alive.
                {
                    if (FD_ISSET (fd, &write_fd_set))
                    {
                        wlen = SSL_write( ssl2, tbuffer, 10);
                        dbg_printf("Sent out 10 bytes dummy\n");
                        if (wlen <= 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            sslstate = SM_SSL_CLOSE_SOCK; 
                            break;
                        }
                    }
                    checkwritetimer = time(NULL);
                }
           }
           pairo.connection = 1;
           sslstate = SM_SSL_CHECK_UPDATED; 
           break;
       case SM_SSL_CHECK_UPDATED:
           //new_server_addr.sin_port = htons(pairo.tcpport);
           //new_server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
           //if (new_server_addr.sin_port != server_addr.sin_port || new_server_addr.sin_addr.s_addr != server_addr.sin_addr.s_addr)
           //{
           //   sslstate = SM_SSL_CLOSE_SOCK;
           //   break;
           //}
           
           sslstate = SM_SSL_PREPARE;
           break; 
          
       case SM_SSL_CLOSE_SOCK:
           dbg_printf("Shut down SSL\n");
           SSL_shutdown(ssl2);  
           SSL_free(ssl2);
           SSL_CTX_free(ctx2);
           ctx2 = NULL;
           ssl2 = NULL;
           close(fd);
           fd = -1;
           sslstate = SM_SSL_PREPARE;
           pairo.connection = 0;
           break;
       default:
           break;
    }
}

//****************************************************************************
//  Function:
//     void check_connection_and_keep_or_clear_relay(void)
//
//  Summary: check the connection state, if lost connection, and relay was set not to retain the previous state, clear it.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void check_connection_and_keep_or_clear_relay(void)
{
    char                 s[50]; 
    static unsigned char connection_status = 0xff;
    
    MYSQL mysql;
    if (connection_status == pairo.connection)
        return;
    connection_status = pairo.connection;
    if (pairo.connection == 0) 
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
                gpio_set_level(gpio_led_s[i], 0) ;
                gpio_set_level(gpio_out_s[i], 0) ;
                sprintf(s,"update `output` set `status`=%d where id=%d;",0, i);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "update updated set status=1;"); 
            }
        }
        mysql_close(&mysql);  //close mysql connection
    }
}


//****************************************************************************
//  Function:
//     bool process_income_message(void)
//
//  Summary: process the incoming message,and set up the gloable variable recentstatus.currentvalue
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

    if ((buffer[0] != 0x1a) || (buffer[17] != 0x1c))
    {
        return false;
    }
      
    current_relay_status_byte = 0;
    for (int i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        pair = buffer[2*i+1] - 0x30;
        int index = relaycfg.mapping[i];
        value = buffer[2*index+2] - 0x30;
        if (pair == 1 && relaycfg.control[i] == 2)  //paired
        {
             gpio_set_level(gpio_led_s[i], value) ;  //setup Channel LED
             gpio_set_level(gpio_out_s[i], value);  //setup Relay
             if (value==1)
                set_bit(&current_relay_status_byte, i);
         }
     }
     
     if (current_relay_status_byte != databasestatus.currentvalue)
     {
         //dbg_printf("Update Database...\n");
         //databasestatus.currentvalue = current_relay_status_byte; //databasestatus.currentvalue was assigned @initapp firsttime.
         mysql_init(&mysql);  
         if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
         {
             mysql_close(&mysql);  //close mysql connection
             return false;
         }
         mysql_query(&mysql, "use smart_db;");
         bitchanged = current_relay_status_byte ^ databasestatus.currentvalue;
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
             }                 
         }
         mysql_query(&mysql, "update updated set status=1;");
         mysql_close(&mysql);  //close mysql connection 
         databasestatus.currentvalue = current_relay_status_byte; //databasestatus.currentvalue was assigned @initapp
     }
     return true;
}

int read_from_client (int filedes, char *buffer)
{
    int nbytes;
    
    nbytes = read (filedes, buffer, 50);
    if (nbytes < 0)
    {
        // Read error. 
        return -1;
    }
    else if (nbytes == 0)
        /* End-of-file. */
        return -1;
    else
        return nbytes;
    
}


void set_timer()
{
    static struct itimerval oldtv;
    struct itimerval itv;
    itv.it_interval.tv_sec = 0;
    itv.it_interval.tv_usec = 500000; 
    itv.it_value.tv_sec = 0;
    itv.it_value.tv_usec = 50000;  
    setitimer(ITIMER_REAL, &itv, &oldtv); 
}

//void signal_handler(int m)
//{
//    static bool WORKING_LED_STATUS = 1;
   // WORKING_LED_STATUS = WORKING_LED_STATUS ^ 1;
   // gpio_set_level(SYSTEM_LEDS, WORKING_LED_STATUS) ;  //setup SYSTEM LED ON
//}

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
//  return:  return a pointer of t_pairi structure 
//  Remarks:
//     None.
//  `link` tinyint(4) DEFAULT '0',
//  `type` tinyint(4) DEFAULT NULL,
//  `pairip` varchar(16) NOT NULL,
//  `port` int(11) DEFAULT NULL,
//  `crypto` tinyint(4) DEFAULT NULL,
//  `alarm` tinyint(4) DEFAULT NULL,
//  `retain` tinyint(4) DEFAULT NULL,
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
   
    if (mysql_query(&mysql, "select * from pair_o;") == 0) 
    { 
        res = mysql_store_result(&mysql);
        if (res != NULL) 
        {
            row = mysql_fetch_row(res);
            if (row[0] != NULL) 
                pairo.pair = atoi(row[0]);
            else 
                pairo.pair = 0;
            
            if (row[1] != NULL) 
                pairo.type = atoi(row[1]);
            else 
                pairo.type = 0;
            
            if (row[2] != NULL)
                strcpy(pairo.remoteip, row[2]);
            else 
                strcpy(pairo.remoteip, "127.0.0.1");
            
            if (row[3] != NULL) 
                pairo.tcpport = atoi(row[3]);
            else 
                pairo.tcpport = 12765;
            
            if (row[4] != NULL) 
                pairo.crypto = atoi(row[4]);
            else 
                pairo.crypto = 0;
            
            if (row[5] != NULL) 
                pairo.alarm = atoi(row[5]);
            else 
                pairo.alarm = 0;
        }
        mysql_free_result(res);
    }
    mysql_close(&mysql);  //close mysql connection
}

//****************************************************************************
//  Function:
//      void get_relay_cfg(void)
//
//  Summary:Get relay parameters from Mysql database.
//  Description:
//  PreCondition: None
//  parameters: 
//  return: return the value to the structure of t_relaycfg. 
//  Remarks:
//     None.
// *************************************************************************
void get_relay_cfg(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[60];
    unsigned char i;
    //static bool firsttime = true;
    int changed;
    //static time_t checktime = 0;
    
    //if (time(NULL) - checktime > CHECK_RECENT_UPDATED_PEROID || firsttime)
    //{
    //    checktime = time(NULL);
    //    if (firsttime) 
    //        firsttime = false;
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");      
        
        mysql_query(&mysql, "UPDATE updated SET output=0;");
         
        for (i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
        {
            sprintf(s, "select * from output where id = %d;", i);
            if (mysql_query(&mysql, s) == 0) 
            { 
                 res = mysql_store_result(&mysql);
                 if (res != NULL) 
                 {
                      row = mysql_fetch_row(res);
                      if (row[1] != NULL) {
                        relaycfg.email[i] = atoi(row[1]);
                      }
                      if (row[2] != NULL) {
                        relaycfg.trap[i] = atoi(row[2]);
                      }
                      if (row[3] != NULL) {
                        relaycfg.control[i] = atoi(row[3]);
                      }
                      if (row[4] != NULL) {
                        strcpy(relaycfg.name[i], row[4]);
                      }
                      if (row[5] != NULL) {
                        strcpy(relaycfg.note[i], row[5]);
                      }
                      if (row[6] != NULL) {
                        relaycfg.retain[i] = atoi(row[6]);
                      }
                      if (row[9] != NULL) {
                        relaycfg.mapping[i] = atoi(row[9]);
                      }
                 }
                 mysql_free_result(res);
            }
        }
        mysql_close(&mysql);  //close mysql connection
    //}
}

std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void sensor_thread()
{
    while (running)
    {
        recv_sensor_status();  // blocking call
        usleep(10000); // sleep 10 ms
    }
}

// This thread runs everything else every 1 second
void control_thread()
{
    while (running)
    {
        // Run once every second
        get_relay_cfg();
        email_notification();
        record_connection();
        check_connection_and_keep_or_clear_relay();
        //std::this_thread::sleep_for(std::chrono::seconds(1));
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}


int main()
{
    init_app();
    get_pair_para();
    isconnectcable = cable_is_pluged();
    pairo.connection = 0;
    
    std::thread t1(sensor_thread);
    std::thread t2(control_thread);

    t1.join();
    t2.join();

    return 0;
}

/***
int main() 
{ 
    init_app();
    get_pair_para();
    isconnectcable = cable_is_pluged();
    pairo.connection = 0;
    while(1) 
    { 
        //isconnectcable = cable_is_pluged();
        //if (isconnectcable == 0)
        //{
        //    pairo.connection = 0;
        //}
        get_relay_cfg();
        recv_sensor_status();
        email_notification();
        record_connection();
        check_connection_and_keep_or_clear_relay();
    } 
    
    return 0;
}
****/




  

