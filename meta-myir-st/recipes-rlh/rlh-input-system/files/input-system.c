#include "input-system.h"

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
    char dir_path[MAX_INPUT] = {'\0'};
    char dir_verify[4] = { '\0' };
    char dir_write[4] = {'\0'};
    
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
    char dir_path[MAX_INPUT] = {'\0'};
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
//                  level              --  set gpio level. 1: high; 0: low. 
//  Output:          
//  Return:         int            --  return the result
//  Others:         NONE
// *************************************************************************
int  gpio_set_level(const char *port, int level)
{
    int  ret = 0;
    int  fd;
    char value_path[MAX_INPUT] = { '\0' };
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
    char value_path[MAX_INPUT] = { '\0' };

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
    char dir_path[MAX_INPUT] = {'\0'};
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
    int gpio_in[GPIO_MAXNUM_INPUT] = {INPUT_1,INPUT_2,INPUT_3,INPUT_4,INPUT_5,INPUT_6,INPUT_7,INPUT_8};
    int gpio_out[GPIO_MAXNUM_OUTPUT+2] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT,SYSTEM_LED};                                          
    
    const char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S};
    const char *gpio_out_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

    
    int ret = 0;
    int i;

    for (i=0; i<GPIO_MAXNUM_INPUT; i++)
    {
        ret = gpio_export(gpio_in[i]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_in_s[i], GPIO_IN);
        if (ret < 0) continue;
    }
       
    for (i=0; i<GPIO_MAXNUM_OUTPUT+2; i++)
    {
        ret = gpio_export(gpio_out[i]);
        if (ret < 0) 
        {
            if(errno != EBUSY) continue;
        }
        ret = gpio_set_direction(gpio_out_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }

    gpio_set_level(ALARM_PORTS, 0) ;  //setup ALARM OFF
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
    static BYTE lasttimevalue = 0;
    BYTE currentvalue = 0;
    BYTE diff;
    
   // read back level '0': low; '1': high
    char clevel = 0;
    
    const char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S};
    const char *led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S};
    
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
                recentstatus.status[i] = is_set(currentvalue,i);  
                gpio_set_level(led_s[i], recentstatus.status[i]) ;  //setup Channel LED
                recentstatus.t[i] = checktime;
            }
        }
        recentstatus.currentvalue = currentvalue;
        lasttimevalue = currentvalue;
    }
}


//******************************************************************************
//  Function:       void store_input_status_database(void)
//  Description:    Store input sensor status to mysql database,   
//                   also create email and log notifications.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         
//*******************************************************************************
void store_input_status_database(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    static BYTE lasttimevalue = 0;
    static BYTE connection_status = 0;
    BYTE        isemailon = 0;
    BYTE        diff, linkdiff, i;
     
    diff     = lasttimevalue ^ recentstatus.currentvalue;
    linkdiff = connection_status ^ pairi.connection;
     
    if (diff != 0 || linkdiff != 0) 
    {
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
         
        if (mysql_query(&mysql, "select email from email_cnf for update;") == 0)  //sucess return 0
        {
            res = mysql_store_result(&mysql);
            if (res != NULL) 
            {
                row = mysql_fetch_row(res);
                if (row[0] != NULL) 
                { 
                    isemailon = atoi(row[0]);
                }
            }
            mysql_free_result(res);
        }

        if (linkdiff != 0)
        {
             connection_status = pairi.connection;
             char *s      = new char[40];
             char *body    = new char[150];
             char *subject = new char[32];
             sprintf(s, "UPDATE pair_i SET connection=%d;", pairi.connection); 
             mysql_query(&mysql, s);
               
             if (pairi.alarm)
             {
                 if (pairi.connection == 0)
                     gpio_set_level(ALARM_PORTS, 1) ;
                 else 
                     gpio_set_level(ALARM_PORTS, 0) ;
                 //time_t currenttime;
                 //currenttime = time(NULL);
                 if (pairi.connection)
                     strcpy(s, "On");
                 else 
                     strcpy(s, "Off");
                 sprintf(subject, "System link was changed to %s", s);
                 if (isemailon) 
                 {
                     sprintf(body, "System link was changed to %s \\n\\nRLH Industries Smart Input Device", s);    
                     sprintf(s, "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                     mysql_query(&mysql, s);
                 }
                 sprintf(s, "insert into `event_log`(`log_text`) values('%s');", subject);
                 mysql_query(&mysql, s);
             }
             delete [] body;
            delete [] subject;
            delete [] s;
        }
         
        if (diff != 0)
        {    
            lasttimevalue = recentstatus.currentvalue;
            char *s       = new char[800];
            char *body    = new char[600];
            char *status  = new char[4];
            char *name    = new char[90];
            char *subject = new char[101];
            for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
            {
                if (is_set(diff, i)) {
                    sprintf(s, "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
                    mysql_query(&mysql, s);
                    mysql_query(&mysql, "UPDATE updated SET dnpstatus=1;"); 
                    
                    if (recentstatus.status[i]==1) 
                           strcpy(status, "On");
                    else
                        strcpy(status, "Off");
                    if (strlen(inputcfg.name[i]) != 0) 
                       {
                           strcpy(name,inputcfg.name[i]);
                       }
                    else 
                           sprintf(name,"Input_%d",i+1);
                    sprintf(s, "insert into `event_log`(`log_text`) values('%s status changed to %s');", name, status);
                    mysql_query(&mysql, s); 
                    if (isemailon && inputcfg.email[i]) 
                    {
                        sprintf(body, "%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Input Device", name, status, inputcfg.note[i]);    
                        sprintf(subject, "%s status was changed", name);
                        sprintf(s, "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                        mysql_query(&mysql, s); 
                    }
                }
            }
            delete [] body;
            delete [] status;
            delete [] name;
            delete [] subject;
            delete [] s;
        }
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 200)a);");   
        mysql_close(&mysql);  //close mysql connection
    }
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
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;

    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;");
      
    char *s = new char[100]; 
    //client_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
    sprintf(s, "insert into `event_log`(`log_text`) values('%s connected !');", inet_ntoa(client));
    mysql_query(&mysql, s); 

    delete [] s;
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
    MYSQL mysql;
    int i;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return -1;
    }
    
    mysql_query(&mysql, "use smart_db;"); 
    gpio_init();
    get_pair_conf(&mysql);
    get_input_conf(&mysql);
    mysql_close(&mysql);  //close mysql connection
       
    for (i=0;i<GPIO_MAXNUM_INPUT;i++) 
    {
         inputcfg.name[i][0] = 0;
         inputcfg.note[i][0] = 0;
    }
    
    pairi.connection = 0;
    gpio_set_level(ALARM_PORTS, 0) ;   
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
    MYSQL mysql;
    static time_t checktime = 0;
    
    if (time(NULL) - checktime > CHECK_RECENT_UPDATED_PEROID)
    {
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
        get_input_conf(&mysql);
        get_pair_conf(&mysql);
        mysql_close(&mysql);  //close mysql connection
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
//       void set_bit(char *a, int i)
//    void clear_bit(char *a, int i)
//    char is_set(const char a, int i)
//  Summary:    Bitwise operation.
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
void set_bit(BYTE *a, int i)
{
    *a |= (1<<i);
}


void clear_bit(BYTE *a, int i)
{   
    *a &= (~(1<<i));    
}

BYTE is_set(const BYTE a, int i)
{
    if (a & (1<<i)) 
        return 1;
    else 
        return 0;
}


//****************************************************************************
//  Function:
//      void get_pair_conf(MYSQL mysql)
//
//  Summary:    Get pair parameters from the database.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return: 
//  Remarks:
//     None.
// *************************************************************************
void get_pair_conf(MYSQL *mysql)
{
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    static bool firsttime = true;
    int         changed;
     
    if (mysql_query(mysql, "select pair_i from updated for update;") == 0) 
    { 
        res = mysql_store_result(mysql);
        row = mysql_fetch_row(res);
        if (row[0] != NULL) {
            changed = atoi(row[0]);
        }
        mysql_free_result(res);
    }
     
    if ( changed == 1 || firsttime)
    {
        mysql_query(mysql, "UPDATE updated SET pair_i=0;");
        firsttime = false; 
        if (mysql_query(mysql, "select * from pair_i for update;") == 0) 
        { 
            res = mysql_store_result(mysql);
            row = mysql_fetch_row(res);
            if (row[0] != NULL) {
                pairi.pair = atoi(row[0]);
            }
            if (row[1] != NULL) {
                pairi.type = atoi(row[1]);
            }    
            if (row[2] != NULL) {
                strcpy(pairi.remoteip, row[2]);
            }    
            if (row[3] != NULL) {
                pairi.tcpport = atoi(row[3]);
            }    
            if (row[4] != NULL) {
                pairi.crypto = atoi(row[4]);
            }    
            if (row[5] != NULL) {
                pairi.alarm = atoi(row[5]);
            }
            mysql_free_result(res);
        }
     }
}

//****************************************************************************
//  Function:
//      void get_input_conf(MYSQL *mysql)
//
//  Summary:    Get input parameters from Mysql database.
//  Description:        
//  PreCondition: None
//  parameters: 
//
//  Remarks:
//     None.
// *************************************************************************

void get_input_conf(MYSQL *mysql)
{
    MYSQL_RES *res;
    MYSQL_ROW row;
    BYTE i;
    char s[60];
     
    static bool firsttime = true;
    int changed;
     
    if (mysql_query(mysql, "select input from updated for update;") == 0) 
    { 
        res = mysql_store_result(mysql);
        row = mysql_fetch_row(res);
        if (row[0] != NULL) {
              changed = atoi(row[0]);
        }
        mysql_free_result(res);
    }
     
    if ( changed == 1 || firsttime)
    {
        mysql_query(mysql, "UPDATE updated SET input=0;");
        firsttime = false; 
        for (i=0; i<8; i++)
        {
            sprintf(s, "select * from input where id=%d for update;",i);
            if (mysql_query(mysql, s) == 0) 
              { 
                res = mysql_store_result(mysql);
                if (res != NULL)
                {
                    row = mysql_fetch_row(res);
                    if (row[1] != NULL) {
                       inputcfg.email[i] = atoi(row[1]);
                    }
                    if (row[2] != NULL) {
                       inputcfg.trap[i] = atoi(row[2]);
                    }
                    if (row[3] != NULL) {
                       strcpy(inputcfg.name[i], row[3]);
                    }
                    if (row[4] != NULL) {
                       strcpy(inputcfg.note[i], row[4]);
                    }
                    if (row[5] != NULL) {
                       inputcfg.invert[i] = atoi(row[5]);
                    }
                    if (row[6] != NULL) {
                       inputcfg.pair[i] = atoi(row[6]);
                    }
                  }
                  mysql_free_result(res);
            }
        }
    }
}

//****************************************************************************
//  Function:
//     void sendout_input_status(void)
//
//  Summary:    Pair to the relay and build connection between the input and the relay.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: None.
// *************************************************************************
void sendout_input_status(void)
{
    sendout_input_status_by_tcp();
    sendout_input_status_by_ssl();
    single_input_to_multiple_relay_by_tcp();
    single_input_to_multiple_relay_by_ssl();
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
    static BYTE   lasttimestatus = 0;
    static time_t checktime = 0; //need to check whether the connections are still live.
  
    diff = lasttimestatus ^ recentstatus.currentvalue;
    //if (diff == 0 || (time(NULL) - checktime < 5)) 
    if (diff == 0)     
    {
        return 0;
    }
   // checktime = time(NULL);
    lasttimestatus = recentstatus.currentvalue;
    
    buffer[0] = 0x1a; //message begin marker
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
        buffer[2*i+1] = inputcfg.pair[i] | 0x30;
        buffer[2*i+2] = recentstatus.status[i] | 0x30;
    }
    buffer[17] = 0x1c; //message end marker    
    return 1;
}


bool valid_incoming_message(char *buffer)
{
    int i;

    for (i=0; i<10; i++)
    {
        if (buffer[i] != 0x30)
        {
            return false;
        }
    }
    return true;
}


//****************************************************************************
//  Function:
//     void sendout_input_status_by_tcp(void)
//
//  Summary:    send out message to Relay by TCP / Encrypto TCP
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void sendout_input_status_by_tcp(void)
{
    static enum _tcpState
    {
          SM_TCP_PREPARE = 0,
          SM_CREATE_SOCK,
          SM_CONNECT,
          SM_SEND_DATA,
          SM_CHECK_UPDATED,
          SM_CLOSE_SOCK,
    } tcpstate = SM_TCP_PREPARE;
    
    static struct sockaddr_in  server_addr;
    struct sockaddr_in         new_server_addr;
    struct timeval             timeout; 
    static fd_set              write_fd_set, read_fd_set;
    static char  buffer[20] = {0x30};
    char         tbuffer[11];
    int          i, wlen;
    int          rc, on = 1;
    int          error = -1;
    bool         ret = false;
    int          newmessage;
    
    static int   fd = -1;
    
    
    
    if (!(pairi.pair && pairi.type==0 && !pairi.crypto && isconnectcable))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairi.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
        }
        //dbg_printf("pairi.pair=%d, pairi.type=%d, pairi.crypto=%d, isconnectcable=%d\n",pairi.pair, pairi.type, pairi.crypto, isconnectcable); 
        return;
    }
    
    switch (tcpstate)
    {
        case SM_TCP_PREPARE:
            if (fd == -1) 
            {
                   tcpstate = SM_CREATE_SOCK;
                   dbg_printf("SM_TCP_PREPARE\n");
            }
            else 
            {
                tcpstate = SM_SEND_DATA;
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
                tcpstate = SM_CLOSE_SOCK;
                break;
            } 
            // Enable TCP Keep-Alive
            rc = setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            pairi.connection = 0;
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            tcpstate = SM_CONNECT;
            dbg_printf("SM_CREATE_SOCK\n");
            //break;
               
        case SM_CONNECT:
            if(connect(fd,(struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) 
            {
                FD_ZERO(&write_fd_set);
                FD_SET(fd, &write_fd_set);
                timeout.tv_sec = 4; 
                timeout.tv_usec = 0;
                if(select(fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
                {
                    wlen = sizeof(int);
                    getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
                    if (error == 0) ret = true;
                    else {
                        ret = false;
                        dbg_printf("Connection failed: %s\n", strerror(error));
                    }
                } 
                else {
                    ret = false;
                    dbg_printf("Connection timed out.\n");
                }
            }
            else {
                ret = true;
            }
          
            if(!ret) {
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            //successfully connected
            dbg_printf("successfully connected\n");
            pairi.connection = 1;
            tcpstate = SM_SEND_DATA;
            //break;
                 
        case SM_SEND_DATA:
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(fd, &read_fd_set);
            timeout.tv_sec = 1; 
            timeout.tv_usec = 0;
            pairi.connection = 0;
            rc = select (fd+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc > 0)
            {
                pairi.connection = 1;
                if (FD_ISSET (fd, &read_fd_set))    
                {
                    dbg_printf("Received data!\n");
                    
                    wlen = recv(fd, tbuffer, 10, 0);
                    if (wlen > 0) 
                    {
                        if (valid_incoming_message(tbuffer))
                        {
                            pairi.connection = 1;
                        }
                        #ifdef DEBUG  
                        for (i=0;i<wlen;i++) 
                        {
                            dbg_printf("%x ", tbuffer[i]);
                            if (i == 10) dbg_printf("\n");
                        }
                        #endif 
                        tcpstate = SM_CHECK_UPDATED;
                       // break;    
                    }
                    else if (wlen <= 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                    {
                        tcpstate = SM_CLOSE_SOCK;
                        pairi.connection = 0;
                        break;
                    }
                }
                
                if (FD_ISSET (fd, &write_fd_set))    
                {
                    newmessage = build_message(buffer);
                    if (newmessage == 0)
                    {
                        tcpstate = SM_CHECK_UPDATED;
                        break;
                    }
                    wlen = send(fd, buffer, MSGLENGTH, 0);
                    if (wlen == MSGLENGTH) 
                    { //succefully
                        tcpstate = SM_CHECK_UPDATED;
                        
                    }
                    else 
                    {
                        tcpstate = SM_CLOSE_SOCK;
                        pairi.connection = 0;
                    }
                }
            }    
            break;
            
        case SM_CHECK_UPDATED:
            new_server_addr.sin_port = htons(pairi.tcpport);
            new_server_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            if (new_server_addr.sin_port != server_addr.sin_port 
                  || new_server_addr.sin_addr.s_addr != server_addr.sin_addr.s_addr)
            {
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            tcpstate = SM_TCP_PREPARE; 
            break;              
          
        case SM_CLOSE_SOCK:
            //dbg_printf("Closed socket! sendout_input_status_by_tcp\n");
            close(fd);
            fd = -1;
            pairi.connection = 0;
            tcpstate = SM_TCP_PREPARE;
            break;
          
        default:
            break;
    }
}

//****************************************************************************
//  Function:
//     void sendout_input_status_by_ssl(void)
//
//  Summary:    send out message to Relay by SSL
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//
// *************************************************************************
void sendout_input_status_by_ssl(void)
{
    static enum _tcpState
    {
        SM_SSL_PREPARE = 0,
        SM_SSL_INIT,
        SM_CREATE_SOCK,
        SM_SSL_CREATE_SOCK,
        SM_CONNECT,
        SM_SSL_CONNECT,
        SM_SSL_SEND_DATA,
        SM_SSL_CLOSE_SOCK
    } ssl_tcp_state = SM_SSL_PREPARE;

    static struct sockaddr_in server_addr;
    struct sockaddr_in        new_server_addr;
    static char               buffer[20] = "0x30";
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
    
    static time_t             checkreadtimer;
    
    static bool               issetup_server_addr = false;
    
    static fd_set             active_fd_set, write_fd_set, read_fd_set;
  
    if (!(pairi.pair && !pairi.type && pairi.crypto && isconnectcable))
    {
        if (ssl != NULL)
        {
            SSL_shutdown(ssl);  
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            ctx = NULL;
            ssl = NULL;
            issetup_server_addr = false;
            pairi.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            issetup_server_addr = false;
            pairi.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        return;
    }
    
  
    if (issetup_server_addr)
    {
        if (time(NULL) - checkreadtimer >10)
        {
            pairi.connection = 0; 
        }
        new_server_addr.sin_port = htons(pairi.tcpport);
        new_server_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
        if (new_server_addr.sin_port != server_addr.sin_port) 
        {
            if (ssl != NULL)
            {
               SSL_shutdown(ssl);  
               SSL_free(ssl);
               SSL_CTX_free(ctx);
               ctx = NULL;
               ssl = NULL;
            }
            if (fd != -1) 
            {
                close(fd);
                fd = -1;
            }
            issetup_server_addr = false;
            pairi.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE; 
        }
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
            if (!SSL_CTX_load_verify_locations(ctx, "/etc/ssl/input/certs/ca.cer", NULL)) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                break;
            }
            
            // Load client certificate and private key
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/input/certs/client.cer", SSL_FILETYPE_PEM) <= 0) {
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
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            issetup_server_addr = true;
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
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            //break;                                

        case SM_CONNECT:  //normal connect
            if(connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) 
            {
                FD_ZERO(&read_fd_set);
                FD_SET(fd, &read_fd_set);
                timeout.tv_sec = 1; 
                timeout.tv_usec = 0;
                rc = select (fd+1, &read_fd_set, NULL, NULL, &timeout);
                if (rc < 0 && rc != -1)
                {
                    dbg_perror ("select");
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
                else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
                {
                    dbg_printf("errno: %d\n", errno);
                    break;
                }
                else if (rc == 0 ) //timeout
                {
                    dbg_printf("Timeout Connect  errno: %d\n", errno);
                    break;
                }
            }
            else 
            {
                ssl_tcp_state = SM_SSL_CONNECT;
            }
            break;
        case SM_SSL_CONNECT:
             dbg_printf("It is here SM_SSL_CONNECT\n");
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
            pairi.connection = 1; 
            ssl_tcp_state = SM_SSL_SEND_DATA;
               //break;     
             
         case SM_SSL_SEND_DATA:
            //dbg_printf("It is here SM_SSL_SEND_DATA\n");
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            FD_ZERO(&read_fd_set);
            FD_SET(fd, &read_fd_set);
            timeout.tv_sec = 0; 
            timeout.tv_usec = 0;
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
                	newmessage = build_message(buffer);
                    if (newmessage != 0)
           	        {
                        wlen = SSL_write( ssl, buffer, MSGLENGTH);
                        if (wlen < 0) 
                         {
                         	 ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                         	 break;
                         }
                    }
                }
                
                if (FD_ISSET (fd, &read_fd_set))	
                {
               	   char tbuffer[11];
               	   checktime = time(NULL);
                   do 
                   {
                       wlen = SSL_read( ssl, tbuffer, 10);
                       if (time(NULL) - checktime > 6) //This 6 greater than the interval of the sending out data automatically from output.
                       {
                           break;
                       }
                   } while(wlen == -1);
                   
                   if (wlen > 0) 
                   {
      	               if (valid_incoming_message(tbuffer))
                       {
                        	checkreadtimer = time(NULL);
                            pairi.connection = 1;
                       }
      	               #ifdef DEBUG  
      	               for ( int i=0;i<wlen;i++) 
      	               {
      	                   dbg_printf("%x ", tbuffer[i]);
      	                   if (i == 10) dbg_printf("\n");
	                   }
                       #endif 
                       dbg_printf("checkreadtimer: %d\n", checkreadtimer);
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
            issetup_server_addr = false;
            ssl_tcp_state = SM_SSL_PREPARE;
            pairi.connection = 0;
            break;
                         
        default:
            break;
    }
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


//****************************************************************************
//  Function:
//     void single_input_to_multiple_relay_by_tcp(void)
//
//  Summary:    single input sensor send out message to multiple relay by TCP
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void single_input_to_multiple_relay_by_tcp(void)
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
    
    struct sockaddr_in new_client_addr;
    static int         client_len;
    time_t             checktime;
    int                i,rc, on=1;
    
    //static fd_set  active_fd_set, write_fd_set;
    struct timeval     timeout;
    
    char               buffer[50];
    int                newmessage = 0;
    int                wlen;
    bool               done = false;
    static int         fd = -1;
    int                newsockfd;
    
    static time_t      checkreadtimer;
    static fd_set      active_fd_set, write_fd_set, read_fd_set;

    if (!(pairi.pair && pairi.type && !pairi.crypto && isconnectcable))
    {
        if (fd != -1) 
           {
            close(fd);
            fd = -1;
            
            for (i = 0; i < FD_SETSIZE; i++)
            {
                if (FD_ISSET (i, &write_fd_set))
                {
                    close (i);
                    dbg_printf("Closed the socket %d\n",i);
                }
            }
            dbg_printf("Closing the related socket!\n");
            pairi.connection = 0; 
            tcpstate = SM_SERVER_PREPARE;
        }
        return;
    } 
    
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
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            bzero(&parter_addr, sizeof(struct sockaddr_in));
            parter_addr.sin_port = htons(pairi.tcpport);
            parter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            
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
            if (listen(fd, FD_SETSIZE) < -1)
            {
                if (time(NULL) - checktime > 10) 
                {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
           
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set); 
            tcpstate = SM_ACCEPT;
            dbg_printf("SM_ACCEPT\n"); 
            break;               

        case SM_ACCEPT:
        case SM_OPERATION:
            timeout.tv_sec = 0;  //every loop, we need assign timeout again
            timeout.tv_usec = 0;
            //FD_SET(fd, &active_fd_set); 
            write_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            read_fd_set = active_fd_set;
            //dbg_printf("errno = %d\n",errno);
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
               {
                   dbg_printf("fd = %d, errno = %d\n",fd, errno);
                   sleep(2);
                   tcpstate = SM_CHECK_UPDATED;;
                   break;
               }
            else if (rc == 0 ) //timeout
               {
                   //dbg_printf("Timeout\n");
                   tcpstate = SM_CHECK_UPDATED;
                   break;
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
                        if (newsockfd < 0 )
                        {
                            dbg_perror ("accept");
                            tcpstate = SM_CLOSE_SOCK;
                            return;
                            //continue;
                        }
                        if (parter_addr.sin_addr.s_addr == 0 ||
                              (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr))
                        {  
                            fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
                            FD_SET (newsockfd, &active_fd_set);
                        }
                        else 
                        {
                              close(newsockfd);
                              newsockfd = -1;
                        }
                    }
                    else 
                    {
                        char rxbuff[11];
                        if (parter_addr.sin_addr.s_addr == 0) 
                        {
                            wlen = read_from_client (i, rxbuff);
                        }
                        else 
                        {
                            client_len = sizeof(client_addr);
                            wlen = recvfrom(i, rxbuff, 10, 0, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                            if (parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                               continue;
                        }
                        
                        if (wlen > 0)
                        {
                            if (valid_incoming_message(rxbuff))
                            {
                                pairi.connection = 1;
                                checkreadtimer = time(NULL);
                                #ifdef DEBUG             
                                for (int k=0;k<10;k++) 
                                {
                                  dbg_printf("%x ", rxbuff[k]);
                                  if (k==9) dbg_printf("\n");
                                }
                                #endif
                            }
                        }
                        else 
                        { 
                            close (i);
                            tcpstate = SM_CHECK_UPDATED;
                            FD_CLR (i, &active_fd_set);
                        }     
                    }
                }
            }
           
            if (build_message(buffer) != 0)
            {
                for (i = 0; i < FD_SETSIZE; i++)
                {    
                    if (FD_ISSET (i, &write_fd_set))
                    {
                        if (i != fd)
                        {
                            wlen = send(i, buffer, MSGLENGTH, 0);
                            if (wlen == MSGLENGTH)  //successfully 
                            { 
                                continue;
                            }
                            else 
                            { 
                                close (i);
                                tcpstate = SM_CHECK_UPDATED;
                                FD_CLR (i, &active_fd_set);
                                continue;
                            }     
                        }
                    }
                }
            }
            tcpstate = SM_CHECK_UPDATED;
                 //break;    

        case SM_CHECK_UPDATED:
            if (time(NULL) - checkreadtimer > 10)
            {
                pairi.connection = 0;
            }
                
            new_client_addr.sin_port = htons(pairi.tcpport);
            new_client_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            if (new_client_addr.sin_port != parter_addr.sin_port || new_client_addr.sin_addr.s_addr != parter_addr.sin_addr.s_addr) 
            {
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            else 
            {
                tcpstate = SM_SERVER_PREPARE;
                break;
            }
          
        case SM_CLOSE_SOCK:
            close(fd);
            fd = -1;
            dbg_printf("close TCP socket\n");
            pairi.connection = 0;
            tcpstate = SM_SERVER_PREPARE;
            break;
          
        default:
             break;
    }
}

//****************************************************************************
//  Function:
//     void show_certs(SSL* ssl) 
//
//  Summary:     show the certificates (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void show_certs(SSL* ssl)                                                            
{   
    X509 *cert;                                                                     
    char *line;                                                                     
                                                                                    
    cert = SSL_get_peer_certificate(ssl);    /* Get certificates (if available) */     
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


//****************************************************************************
//  Function:
//     long get_ssl_socket(int fd ) 
//
//  Summary:     Get the SSL socket handle from the map (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
long get_ssl_socket(int fd )
{
    map<int, long>::iterator it = map_ssl_socket.find(fd);
 
    if (it != map_ssl_socket.end() )
        return it->second;
    return 0;
}

//****************************************************************************
//  Function:
//     void erase_ssl_socket(int fd) 
//
//  Summary:     To erase the SSL socket handle from the map (if available) 
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void erase_ssl_socket(int fd)
{
    map<int,long>::iterator key = map_ssl_socket.find(fd);
    if(key != map_ssl_socket.end())
    {
          map_ssl_socket.erase(key);
    }
}
//****************************************************************************
//  Function:
//     void close_ssl_socket(void) 
//
//  Summary:     Shut down all SSL socket whose handle is in the map.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
// *************************************************************************
void close_ssl_socket(void)
{
    map<int,long>::iterator it;
    if (map_ssl_socket.empty())
         return;
    for(it = map_ssl_socket.begin(); it != map_ssl_socket.end();)
    {
        //close(it->first);
        SSL_shutdown((SSL*)it->second);  
        SSL_free((SSL*)it->second);
        map_ssl_socket.erase(it++);
    }
}


//****************************************************************************
//  Function:
//     void void single_input_to_multiple_relay_by_ssl(void)
//
//  Summary:    single input sensor send out message to multiple relay by ssl
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: 
//
// *************************************************************************
void single_input_to_multiple_relay_by_ssl(void)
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
    } sslstate = SM_SSL_PREPARE;
    
    
    static struct sockaddr_in server_addr,client_addr, parter_addr;
    struct sockaddr_in newparter_addr;
    
    int            newsockfd;
    int            client_len;
    int            k, i;
                   
    static int     fd = -1;
    static SSL     *ssl = NULL;    
    static SSL_CTX *ctx = NULL;
  
    static time_t  checktime;
    int            rc, on;
    struct timeval timeout;
    
    char           buffer[50];
    int            newmessage = 0;
    int            wlen;
    bool           done = false;
    long           sslptr;
    
    static time_t  checkreadtimer;
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
  
    if (!(pairi.pair && pairi.type && pairi.crypto && isconnectcable))
    {                                              
        if (ctx != NULL || fd != -1) 
        {
            if (fd != -1)
            {
                dbg_printf("Close SSL fd\n");
                close(fd);
                fd = -1;
            }
            if (ctx != NULL)
            {
               dbg_printf("Close SSL ctx\n");
               close_ssl_socket();
               SSL_CTX_free(ctx);
               ctx = NULL;
            }
            pairi.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        return;
    } 
    
    switch (sslstate)
    {
        case SM_SSL_PREPARE:
            if (fd != -1) 
            {
                sslstate = SM_SSL_ACCEPT;
            }
            else 
            {
                sslstate = SM_SSL_INIT;
            }
            break;
       
        case SM_SSL_INIT:
            dbg_printf("SM_SSL_INIT\n");
            SSL_library_init();    // Initilize the OpenSSL 
            OpenSSL_add_ssl_algorithms (); //Load the algorithms library    // OpenSSL_add_all_algorithms();
            SSL_load_error_strings ();  //load error message 
            ctx = SSL_CTX_new( TLS_server_method() );
            if (NULL == ctx) 
            {
               sslstate = SM_SSL_PREPARE;
               break;
            }
        
            //SSL_CTX_set_verify(sink.ctx, SSL_VERIFY_PEER|SSL_VERIFY_FAIL_IF_NO_PEER_CERT, NULL); 
            SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, NULL); 
            SSL_CTX_load_verify_locations(ctx, CACERT, NULL); 
            if (0 == SSL_CTX_use_certificate_file(ctx, MYCERTF, SSL_FILETYPE_PEM)) 
            {
                ERR_print_errors_fp (stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                sslstate = SM_SSL_PREPARE;
                break;
            }
           
            if (0 == SSL_CTX_use_PrivateKey_file(ctx, MYKEYF, SSL_FILETYPE_PEM)) 
            {
                ERR_print_errors_fp (stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
                sslstate = SM_SSL_PREPARE;
                break;
            }
           
            if (!SSL_CTX_check_private_key (ctx)) 
            {
                dbg_perror("Private key does not match the certificate public key\n");
                SSL_CTX_free(ctx);
                ctx = NULL;
                sslstate = SM_SSL_PREPARE;
                break;
            }
            SSL_CTX_set_cipher_list(ctx, "RC4-MD5"); 
            SSL_CTX_set_mode(ctx, SSL_MODE_AUTO_RETRY);
            sslstate = SM_SSL_CREATE_SOCK;
            break;
           
        case SM_SSL_CREATE_SOCK: //create a normal socket
            if((fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                SSL_CTX_free(ctx);
                ctx = NULL;
                sslstate = SM_SSL_PREPARE;
                break;
            }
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
             bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairi.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            parter_addr.sin_port = server_addr.sin_port;
            parter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            
            if (bind (fd, (struct sockaddr *) &server_addr, sizeof(struct sockaddr_in)) < 0)
            {
                if (time(NULL) - checktime > 5)
                {
                    close(fd);
                    fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                    dbg_printf("SM_SSL_BIND failed\n"); 
                }
                break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
             //break;                                

        case SM_SSL_LISTEN: 
            if (listen(fd, FD_SETSIZE) < -1)  // backlog=FD_SETSIZE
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
            sslstate = SM_SSL_ACCEPT;
            dbg_printf("Enter into SM_SSL_ACCEPT\n");
             
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
             //break;
             
        //case SM_TCP_ACCEPT:
        case SM_SSL_ACCEPT:
        case SM_SSL_OPERATION:    
            timeout.tv_sec = 0;  //every loop, we need assign timeout again
            timeout.tv_usec = 0;
            write_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            read_fd_set = active_fd_set;
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                sslstate = SM_SSL_CLOSE_SOCK;
                break;
            }
            else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
            {
                dbg_printf("errno = %d, fd = %d\n",errno, fd);
                //sleep(6);
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
            }
            else if (rc == 0 ) //timeout
            {
                dbg_printf("Timeout\n");
                sslstate = SM_SSL_CHECK_UPDATED;
                break;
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
                        if (newsockfd < 0)
                        {
                            dbg_perror ("accept SSL");
                            sslstate = SM_SSL_CLOSE_SOCK;
                            break;
                        }
                        
                        if (parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                        {
                            close(newsockfd);
                            newsockfd = -1;
                            break;
                        }
                        ssl = SSL_new (ctx);
                        SSL_set_fd (ssl, newsockfd);
                       
                        k = SSL_accept (ssl);
                        if (0 >= k) //The TLS/SSL handshake was not successful
                        {
                            ERR_print_errors_fp(stderr);
                            continue;
                        } 
                        else if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                        {
                            fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                            FD_SET (newsockfd, &active_fd_set);
                            map_ssl_socket.insert(pair<int, long>(newsockfd, (long)ssl));
                            #ifdef DEBUG 
                            show_certs(ssl);
                            #endif
                            //pairi.connection = 1;
                            //store_client_ip_database(client_addr.sin_addr);
                            continue;
                        }  
                    }
                    else 
                    {
                        char tbuffer[11];
                        sslptr = get_ssl_socket(i);
                        wlen = SSL_read( (SSL*)sslptr, tbuffer, 10);
                        if (wlen > 0) 
                        {
                            if (valid_incoming_message(tbuffer))
                            {
                                checkreadtimer = time(NULL);
                                pairi.connection = 1;
                            }
                            #ifdef DEBUG  
                            for ( int i=0;i<wlen;i++) 
                            {
                                dbg_printf("%x ", tbuffer[i]);
                                if (i == 10) dbg_printf("\n");
                            }
                            dbg_printf("checkreadtimer: %d\n", checkreadtimer);
                            #endif 
                            //break;    
                        }
                        else if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            close (i);
                            erase_ssl_socket(i); //Remove the SSL pointer from map
                            FD_CLR (i, &active_fd_set);
                        }
                    }
                }
            }
          
            if (build_message(buffer) !=0 )
            {
                for (i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &write_fd_set))
                    {
                        if (i != fd)
                        {
                            sslptr = get_ssl_socket(i);
                            if (sslptr == 0) //we can not find the SSL pointer in the map
                            {
                                close (i);
                                FD_CLR (i, &active_fd_set);
                                continue; 
                            }
                            
                            wlen = SSL_write( (SSL*)sslptr, buffer, MSGLENGTH);
                            if (wlen != MSGLENGTH) 
                            {
                                close (i);
                                erase_ssl_socket(i); //Remove the SSL pointer from map
                                FD_CLR (i, &active_fd_set);
                                // continue;
                            }    
                        }
                    }
                }
            }
            sslstate = SM_SSL_CHECK_UPDATED;
            break;      

        case SM_SSL_CHECK_UPDATED:
            if (time(NULL) - checkreadtimer > 10)
            {
                pairi.connection = 0;     
            }
            newparter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            newparter_addr.sin_port = htons(pairi.tcpport);
            if (newparter_addr.sin_port != parter_addr.sin_port || newparter_addr.sin_addr.s_addr != parter_addr.sin_addr.s_addr) 
            {
                sslstate = SM_SSL_CLOSE_SOCK;
                break;
            }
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
            pairi.connection = 0;
            break;
                         
        default: 
            sslstate = SM_SSL_CLOSE_SOCK;
            break;
    }
}

#if 0
//**************************************************************************************************
//SPI Application
//************************************************************************************************** 
//int spi_init(void)
{
    BYTE  mode  = 0;   
    //CPOL = 0 ：时钟空闲状态（IDLE）的电平为低电平（0）。
    //CPHA = 0 ：在时钟第一个边沿采样。
    BYTE  bits  = 8;
    BYTE  cs = 1;
    DWORD  speed = 20000000;
    int ret = 0;
    int spi_fd;
    
    if (spi_fd = spi_open() == -1){
        dbg_perror("Can't open the spi device\n");
        return -1;
    }
    //spi mode

    ret = ioctl(spi_fd, SPI_IOC_WR_MODE, &mode);
    if (ret == -1) {
        dbg_perror("in spi_config, can't set spi SPI_IOC_WR_MODE\n");
        return -1;
    }
    else {
          dbg_printf("in spi_config, set SPI_IOC_WR_MODE success\n");
    }
    
    ret = ioctl(spi_fd, SPI_IOC_RD_MODE, &mode);
    if (ret == -1) {
        dbg_perror("in spi_config, can't set SPI_IOC_RD_MODE\n");
        return -1;
    }
    else {
        dbg_printf("in spi_config, set SPI_IOC_RD_MODE success\n");
    }
    //bits per word
    
    ret = ioctl(spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
    if (ret == -1) {
        dbg_perror("in spi_config, can't set bits per word\n");
        return -1;
    }
    else {
        dbg_printf("in spi_config, set bits per word success\n");
    }
    
    //max speed hz

    ret = ioctl(spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);
    if (ret == -1) {
        dbg_perror("can't set max speed hz\n");
        return -1;
    }
    
    ret = ioctl(spi_fd, SPI_IOC_RD_MAX_SPEED_HZ, &speed);
    if (ret == -1) {
        dbg_perror("can't get max speed hz\n");
        return -1;
    } 
    
   //chip select

    //ret = ioctl(spi_fd, SPI_IOC_WR_CHIP_SELECT, &cs);
    //if(ret == -1)
    //{
    //     dbg_perror("in fpga_spi_configure,can't set chip  select\r\n");
    //     return -1;
    //}    
    spi_close(spi_fd);
    return 1;
}

//int spi_open(void)
{
    int fd;
    fd = open("/dev/spidev1.0", O_RDWR);
    if (fd < 0) {
        dbg_perror("in spi_config, can't open device\n");
        return -1;
    }
    else {
        dbg_printf("in spi_config, open device success\n");
    }
    return fd;
}
 
//int spi_close(int fd)
{
    return close(fd);    // close device
    return 1;
}

//****************************************************************************
//  Function:
//      BYTE spi_transfer(BYTE data)
//
//  Summary:    Get spi data.
//  Description: The Master device is the Linux, and the FPGA is the slave device, so when write a dump date the to MOSI,
//               and the same time we can get the data from MISO.    
//  PreCondition: Have Opened the spi device already
//  Parameters:   The first is the device file description, the second parameter is a any dump data.
//  Return:       The data read from MISO (width is 8 bits )
//  Remarks:
//     None.
// *************************************************************************
//BYTE spi_transfer(int fd, BYTE data)
{
    BYTE sbuf = data;
    if(write(fd, &sbuf, 1) != -1)
    {
        if(read(fd, &sbuf, 1) != -1)
        {
            dbg_printf("In transfer, transfer data over\r\n");
            return sbuf;
        }
        else
        {
            dbg_perror("In transfer, read data from spi device failed!\r\n");
        }
    }
    else
    {
        dbg_printf("In transfer, write data to spi device failed!\r\n");
    }
    return 0;
}

//****************************************************************************
//  Function:
//      BYTE get_input_status_spi()
//
//  Summary:    Get Input sensor status data by spi bus.
//  Description: 
//  PreCondition: 
//  Parameters:   
//  Return:  The 8 input status
//  Remarks:
//     None.
// *************************************************************************

//BYTE get_input_status_spi()
{
    BYTE buf;
    int fd;
    BYTE dumpdata = 0x55;
    if(fd = spi_open() == -1)
    {
        dbg_perror("in get_fpga_vesion, fpga spi open failed\r\n");
        return -1;
    }
    buf = spi_transfer(fd, dumpdata);
    spi_close(fd);
    dbg_printf("Read Input status done.\r\n");
    return buf;
}

//void set_timer()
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
{
    static bool WORKING_LED_STATUS = 1;
    WORKING_LED_STATUS = WORKING_LED_STATUS ^ 1;
    gpio_set_level(SYSTEM_LEDS, WORKING_LED_STATUS) ;  //setup SYSTEM LED ON
}
#endif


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
       // dbg_printf("Interface %s is %s\n", interface, state);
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

int main() 
{ 
    //init_daemon();
    while (init_app()<0);
    //signal(SIGALRM, signal_handler);  //将SIGALRM信号与signal_handler函数建立关系,当信号触发时便会调用该函数.
    //set_timer();
    while(1) 
    { 
        isconnectcable = cable_is_pluged();
        get_input_status();
        check_recent_updated();
        sendout_input_status();
        store_input_status_database();
    } 
    
    return 0;
}

/****

#define PORT 22580
#define SERVER_IP "192.168.1.203"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

void init_openssl() {
    SSL_load_error_strings();
    OpenSSL_add_ssl_algorithms();
}

void cleanup_openssl() {
    EVP_cleanup();
}

SSL_CTX *create_client_context() {
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        perror("Unable to create SSL context");
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
    return ctx;
}

void configure_client_context(SSL_CTX *ctx) {
    // Load CA certificate to verify server
    if (!SSL_CTX_load_verify_locations(ctx, "/etc/ssl/input/certs/ca.cer", NULL)) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    // Load client certificate and private key
    if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/input/certs/client.cer", SSL_FILETYPE_PEM) <= 0) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
    if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/input/certs/client.key", SSL_FILETYPE_PEM) <= 0) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
}

int main() {
    init_openssl();
    SSL_CTX *ctx = create_client_context();
    configure_client_context(ctx);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("Connection failed");
        exit(EXIT_FAILURE);
    }

    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sock);

    if (SSL_connect(ssl) <= 0) {
        ERR_print_errors_fp(stderr);
    } else {
        printf("Connected to SSL server\n");

        // Main loop to send and receive messages
        while (1) {
            // Send a message to the server every 5 seconds
            char msg[] = "Hello, SSL server!";
            SSL_write(ssl, msg, strlen(msg));
            printf("Sent: %s\n", msg);

            // Receive a message from the server
            char buffer[1024] = {0};
            int bytes = SSL_read(ssl, buffer, sizeof(buffer) - 1);
            if (bytes > 0) {
                buffer[bytes] = '\0';  // Null-terminate the received message
                printf("Received from server: %s\n", buffer);
            } else {
                printf("No message received from server.\n");
            }

            // Wait for 100 milliseconds before sending the next message
            usleep(100000);
        }
    }

    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(sock);
    SSL_CTX_free(ctx);
    cleanup_openssl();
    return 0;
}
****/





  

