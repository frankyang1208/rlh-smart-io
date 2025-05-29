#include "rlh-pairing-analog-input.h"

using namespace std;

map<int,long> map_ssl_socket;

void configure_serial_port_3mbps(int fd) {
    struct termios2 tty;

    if (ioctl(fd, TCGETS2, &tty) != 0) {
        std::cerr << "ioctl TCGETS2 failed: " << strerror(errno) << std::endl;
        return;
    }

    tty.c_cflag &= ~CBAUD;
    tty.c_cflag |= BOTHER;
    tty.c_ispeed = 8000000;
    tty.c_ospeed = 8000000;

    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_cflag |= (CLOCAL | CREAD);

    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = 0;

    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    if (ioctl(fd, TCSETS2, &tty) != 0) {
        #ifdef DEBUG
        std::cerr << "ioctl TCSETS2 failed: " << strerror(errno) << std::endl;
        #endif
    } else {
        #ifdef DEBUG
        std::cout << "Successfully configured serial port to 3 Mbps" << std::endl;
        #endif
    }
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
    
    if (pre_connection_status ^ pairai.connection == 0 )
        return;
    
    pre_connection_status = pairai.connection;
    dbg_printf("Status Changed! cur_output_status = %d\n", pairai.connection);
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
    
    //record connection to the table pair_o
    if (pairai.connection) 
        mysql_query(&mysql, "UPDATE pair_i SET connection=1;");
    else 
        mysql_query(&mysql, "UPDATE pair_i SET connection=0;");
    
    if (pairai.alarm) 
    {
        gpio_set_level(gpio_alarm_s[0], pairai.connection == 0 ? 1 : 0);
        snprintf(subject, sizeof(subject),"The connection is %s", pairai.connection ? "On" : "Off");
        
        //log it
        snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('%s');", subject);
        mysql_query(&mysql, s);
        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");  

        if (mysql_query(&mysql, "SELECT email FROM email_cnf;") == 0)  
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
            snprintf(body, sizeof(body), "The connection was %s \\n\\nRLH Industries Smart Relay Device", pairai.connection ? "On" : "Off");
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
//  Function:       void record_input_status_database(void)
//  Description:    Store input sensor status to mysql database,   
//                   also create email and log notifications.
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         
//*******************************************************************************
void record_input_status_database(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    static unsigned char lasttimevalue = 0xFF;
    unsigned char        isemailon = 0;
    unsigned char        diff_bit, i;
    static unsigned char firsttime = 1;
    
    char s[800];
    char body[600];
    char status[4];
    char name[100];
    char subject[101];
     
    if (firsttime) {
        firsttime = 0;
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        mysql_query(&mysql, "use smart_db;");
        for (i=0; i<MAXNUM_ANALOG_INPUT; i++)  {
            sprintf(s, "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
            mysql_query(&mysql, s);
        }
        mysql_close(&mysql);  //close mysql connection
        return;
    }   
    
    
    diff_bit = lasttimevalue ^ recentstatus.currentvalue;
    if (diff_bit != 0) 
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
                isemailon = (row[0] != NULL)? atoi(row[0]):0;
            }
            mysql_free_result(res);
        }

        lasttimevalue = recentstatus.currentvalue;
        for (i=0; i<MAXNUM_ANALOG_INPUT; i++) 
        {
            if (is_set(diff_bit, i)) 
            {
                snprintf(s, sizeof(s), "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
                mysql_query(&mysql, s);
                
                strcpy(status, recentstatus.status[i]==1? "On" : "Off");
                
                if (strlen(ainputcfg[i].name) != 0) 
                    strcpy(name,ainputcfg[i].name);
                else 
                    sprintf(name,"Input_%d",i+1);
                
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('%s status changed to %s');", name, status);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
                
                if (isemailon && ainputcfg[i].email) 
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
                    snprintf(body, sizeof(body),"%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Input Device", name, status, ainputcfg[i].note);    
                    snprintf(subject, sizeof(subject),"%s status was changed", name);
                    snprintf(s, sizeof(s), "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                    mysql_query(&mysql, s);
                }
            }
        }
        mysql_close(&mysql);  //close mysql connection
    }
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
    int i;
    get_pair_conf();
    get_analog_input_conf();
    //gpio_init();
    for (i=0;i<MAXNUM_ANALOG_INPUT;i++) 
    {
         ainputcfg[i].name[0] = 0;
         ainputcfg[i].note[0] = 0;
    }
    pairai.connection = 0;
    return 0;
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
void get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    if (mysql_query(&mysql, "select * from pair_i") == 0) 
    { 
        res = mysql_store_result(&mysql);
        row = mysql_fetch_row(res);
        if (row[0] != NULL) {
            pairai.pair = atoi(row[0]);
        }
        if (row[1] != NULL) {
            pairai.type = atoi(row[1]);
        }    
        if (row[2] != NULL) {
            strcpy(pairai.remoteip, row[2]);
        }    
        if (row[3] != NULL) {
            pairai.tcpport = atoi(row[3]);
        }    
        if (row[4] != NULL) {
            pairai.crypto = atoi(row[4]);
        }    
        if (row[5] != NULL) {
            pairai.alarm = atoi(row[5]);
        }
        mysql_free_result(res);
    }
    
    mysql_close(&mysql);  //close mysql connection
}

//****************************************************************************
//  Function:
//      void get_analog_input_conf(MYSQL *mysql)
//
//  Summary:    Get input parameters from Mysql database.
//  Description:        
//  PreCondition: None
//  parameters: 
//
//  Remarks:
//     None.
// *************************************************************************
void get_analog_input_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    unsigned char i;
    char query[256];

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }

    mysql_select_db(&mysql, "smart_db");

    for (i = 0; i < MAXNUM_ANALOG_INPUT; i++)
    {
        snprintf(query, sizeof(query),
                 "SELECT name, note, pair, email, trap, calibration, threshold_low, threshold_high, cali_min, cali_max, real_value "
                 "FROM analog_input WHERE id = %d;", i);

        if (mysql_query(&mysql, query) == 0)
        {
            res = mysql_store_result(&mysql);
            if (res != NULL)
            {
                if (mysql_num_fields(res) >= 11)
                {
                    row = mysql_fetch_row(res);
                    if (row)
                    {
                        if (row[0]) {
                            strncpy(ainputcfg[i].name, row[0], sizeof(ainputcfg[i].name) - 1);
                            ainputcfg[i].name[sizeof(ainputcfg[i].name) - 1] = '\0';
                        }
                        if (row[1]) {
                            strncpy(ainputcfg[i].note, row[1], sizeof(ainputcfg[i].note) - 1);
                            ainputcfg[i].note[sizeof(ainputcfg[i].note) - 1] = '\0';
                        }
                        if (row[2]) ainputcfg[i].pair = (unsigned char)atoi(row[2]);
                        if (row[3]) ainputcfg[i].email = (unsigned char)atoi(row[3]);
                        if (row[4]) ainputcfg[i].trap = (unsigned char)atoi(row[4]);
                        if (row[5]) ainputcfg[i].calibration = (unsigned char)atoi(row[5]);
                        if (row[6]) ainputcfg[i].threshold_low = (uint32_t)strtoul(row[6], NULL, 10);
                        if (row[7]) ainputcfg[i].threshold_high = (uint32_t)strtoul(row[7], NULL, 10);
                        if (row[8]) ainputcfg[i].cali_min = (uint32_t)strtoul(row[8], NULL, 10);
                        if (row[9]) ainputcfg[i].cali_max = (uint32_t)strtoul(row[9], NULL, 10);
                        if (row[10]) ainputcfg[i].real_value = (uint32_t)strtoul(row[10], NULL, 10);
                    }
                }
                mysql_free_result(res);
            }
        }
    }

    mysql_close(&mysql);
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
    if (pairai.type == 0) {
        if (pairai.crypto == 0)
            sendout_input_status_by_tcp();
        else 
            sendout_input_status_by_ssl();
    } 
    else {
        if (pairai.crypto == 0)
            single_input_to_multiple_relay_by_tcp();
        else 
            single_input_to_multiple_relay_by_ssl();
    }  
}

//****************************************************************************
//  Function:
//     int build_analog_buffer_strip(char *buff)
//
//  Summary:    build a meaasge to be sent.
//  Description:        
//  PreCondition: None
//  parameters: 
//  return:  1:successfully, 0:no message;
//  Remarks: 
// *************************************************************************
#define TOTAL_GROUPS 4
#define GROUP_DATA_SIZE 7
#define TOTAL_SIZE (1 + (TOTAL_GROUPS * GROUP_DATA_SIZE) + 1)  // 30 bytes

bool build_analog_buffer_strip(char* buffer)
{
    auto vec = safe_queue.try_pop();
    if (!vec) {
        std::cerr << "safe_queue is empty" << std::endl;
        return false;
    }

    if (vec->empty()) {
        std::cerr << "vector 为空（无元素）" << std::endl;
        return false;
    }
    
    if (vec->size() < 10) {
        std::cerr << "数据长度不足，需要至少10字节" << std::endl;
        return false;
    }
    
    buffer[0] = 0x1A;  // Start byte

    for (int i = 0; i < TOTAL_GROUPS; ++i)
    {
        char* ptr = buffer + 1 + (i * GROUP_DATA_SIZE);  // Offset after start byte

        ptr[0] = ainputcfg[i].calibration;

        // cali_min (2 bytes)
        ptr[1] = (ainputcfg[i].cali_min >> 8) & 0xFF;
        ptr[2] = (ainputcfg[i].cali_min)      & 0xFF;

        // cali_max (2 bytes)
        ptr[3] = (ainputcfg[i].cali_max >> 8) & 0xFF;
        ptr[4] = (ainputcfg[i].cali_max)      & 0xFF;

        // real_value (2 bytes)
        ptr[5]  = (*vec)[1 + 2*i];     // 高字节
        ptr[6]  = (*vec)[2 + 2*i];     // 低字节
    }

    buffer[TOTAL_SIZE - 1] = 0x1C;  // End byte
    return true;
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
    static char  buffer[60] = {0x30};
    char         tbuffer[20];
    int          i, wlen;
    int          rc, on = 1;
    int          error = -1;
    bool         ret = false;
    int          newmessage;
    static time_t             checkreadtimer;
    
    static int   fd = -1;
    
    if (!(pairai.pair==1 && pairai.type==0 && pairai.crypto==0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairai.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
        }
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
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            pairai.connection = 0;
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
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
            pairai.connection = 1;
            checkreadtimer = time(NULL);
            tcpstate = SM_SEND_DATA;
            //break;
                 
        case SM_SEND_DATA:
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
                if (FD_ISSET (fd, &read_fd_set))    
                {
                    wlen = recv(fd, tbuffer, 10, 0);
                    if (wlen > 0) 
                    {
                        if (valid_incoming_message(tbuffer))
                        {
                            pairai.connection = 1;
                            checkreadtimer = time(NULL);
                        }
                        #ifdef DEBUG  
                        for (i=0;i<wlen;i++) 
                        {
                            dbg_printf("%x ", tbuffer[i]);
                        }
                        dbg_printf("\n");
                        #endif 
                        tcpstate = SM_CHECK_UPDATED;
                       // break;    
                    }
                    else if (wlen == 0) // Connection closed by peer
                    {
                        dbg_printf("Connection closed by peer.\n");
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                    }
                    else // wlen < 0, error case
                    {
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                        {
                            dbg_printf("No data available yet, will try again.\n");
                        }
                        else
                        {
                            dbg_printf("recv() error: %s\n", strerror(errno));
                            close(fd);
                            FD_CLR(fd, &read_fd_set);
                            FD_CLR(fd, &write_fd_set);
                            tcpstate = SM_CLOSE_SOCK;
                        }
                    }
                }
                
                if (FD_ISSET (fd, &write_fd_set))    
                {
                    if (build_analog_buffer_strip(buffer))
                    {
                        tcpstate = SM_CHECK_UPDATED;
                        break;
                    }
                    wlen = send(fd, buffer, MSGLENGTH, 0);
                    if (wlen == MSGLENGTH) 
                    { //succefully
                        tcpstate = SM_CHECK_UPDATED;
                        checkreadtimer = time(NULL);
                    }
                    else 
                    {
                        tcpstate = SM_CLOSE_SOCK;
                    }
                }
            }    
            break;
            
        case SM_CHECK_UPDATED:
            if (time(NULL) - checkreadtimer > 10) {
                tcpstate = SM_CLOSE_SOCK;
                break;                
            }
            tcpstate = SM_TCP_PREPARE; 
            break;              
          
        case SM_CLOSE_SOCK:
            //dbg_printf("Closed socket! sendout_input_status_by_tcp\n");
            close(fd);
            fd = -1;
            pairai.connection = 0;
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
    static char               buffer[60] = "0x30";
    int                       seed_int[100];
    
    int                       wlen;

    int                       error = -1;
    bool                      ret = false, done = false;

    static int                fd = -1;
    static SSL                *ssl = NULL;    
    static SSL_CTX            *ctx = NULL;
    
    struct timeval            timeout;
    
    int                       rc, on = 1, optval;
    socklen_t                 optlen;
    int                       newmessage;
    time_t                    checktime;
    
    static time_t             checkreadtimer;
    
    static bool               issetup_server_addr = false;
    
    static fd_set             active_fd_set, write_fd_set, read_fd_set;
    
    
    if (!(pairai.pair==1 && pairai.type==0 && pairai.crypto==1))
    {
        if (ssl != NULL)
        {
            SSL_shutdown(ssl);  
            SSL_free(ssl);
            SSL_CTX_free(ctx);
            ctx = NULL;
            ssl = NULL;
            issetup_server_addr = false;
            pairai.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            issetup_server_addr = false;
            pairai.connection = 0; 
            ssl_tcp_state = SM_SSL_PREPARE;
        }
        return;
    }
  
    if (issetup_server_addr)
    {
        if (time(NULL) - checkreadtimer >10)
        {
            pairai.connection = 0; 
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
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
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
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            //break;                                

        case SM_CONNECT:  //normal connect
            rc = connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
            
            if (rc < 0 && errno != EINPROGRESS) {
                perror("connect");
                ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                break;
            }
            
            if (rc != 0) {
                // Use select() to wait for connection
                FD_ZERO(&write_fd_set);
                FD_SET(fd, &write_fd_set);
                timeout.tv_sec = 5;
                timeout.tv_usec = 0;
            
                rc = select(fd + 1, NULL, &write_fd_set, NULL, &timeout);
                if (rc <= 0) {
                    fprintf(stderr, "Connection timeout or error\n");
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
            
                optlen = sizeof(optval);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0 || optval != 0) {
                    fprintf(stderr, "Socket error after select: %s\n", strerror(optval));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
            }
            else {
                ssl_tcp_state = SM_SSL_CONNECT;    
            }
            break;
            
        case SM_SSL_CONNECT:
             if (SSL_connect(ssl) != 1) 
             {
                 FD_ZERO(&read_fd_set);
                 FD_SET(fd, &read_fd_set);
                 timeout.tv_sec = 1; 
                 timeout.tv_usec = 5000;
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
                     ssl_tcp_state = SM_CONNECT;
                     dbg_printf("Timeout SSL connected\n");
                     break;
                 }
            }
            pairai.connection = 1; 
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
                    if (build_analog_buffer_strip(buffer))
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
                   while (true) 
                   {
                       wlen = SSL_read( ssl, tbuffer, 10);
                       if (wlen > 0 || (time(NULL) - checktime > 6)) 
                           break;
                       usleep(10000); // Sleep briefly to prevent CPU overuse
                   }
                   
                   if (wlen > 0) 
                   {
      	               if (valid_incoming_message(tbuffer))
                       {
                        	checkreadtimer = time(NULL);
                            pairai.connection = 1;
                       }
      	               #ifdef DEBUG  
      	               for ( int i=0;i<wlen;i++) 
      	               {
      	                   dbg_printf("%x ", tbuffer[i]);
	                   }
                       dbg_printf("\n");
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
            pairai.connection = 0;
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
    
    char               buffer[60];
    int                newmessage = 0;
    int                wlen;
    bool               done = false;
    static int         fd = -1;
    int                newsockfd;
    
    static time_t      checkreadtimer;
    static fd_set      active_fd_set, write_fd_set, read_fd_set;
    
    if (!(pairai.pair==1 && pairai.type==1 && pairai.crypto==0))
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
            pairai.connection = 0; 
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
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            bzero(&parter_addr, sizeof(struct sockaddr_in));
            parter_addr.sin_port = htons(pairai.tcpport);
            parter_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            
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
                if (time(NULL) - checktime > 5) 
                {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
           
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set); 
            tcpstate = SM_ACCEPT;
            dbg_printf("SM_ACCEPT\n"); 
            break;               

        case SM_ACCEPT:
        case SM_OPERATION:
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
            FD_SET(fd, &active_fd_set); 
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
                dbg_printf("Timeout\n");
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
                            //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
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
                                #ifdef DEBUG             
                                for (int k=0;k<10;k++) 
                                {
                                  dbg_printf("%x ", rxbuff[k]);
                                }
                                dbg_printf("\n");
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
           
            if (build_analog_buffer_strip(buffer))
            {
                for (i = 0; i < FD_SETSIZE; i++)
                {    
                    if (FD_ISSET (i, &write_fd_set) && i != fd)
                    {
                        wlen = send(i, buffer, MSGLENGTH, 0);
                        if (wlen == MSGLENGTH)  //successfully 
                        { 
                            continue;
                        }
                        else 
                        { 
                            close (i);
                            tcpstate = SM_CLOSE_SOCK;
                            FD_CLR (i, &active_fd_set);
                            continue;
                        }     
                    }
                }
            }
            tcpstate = SM_CHECK_UPDATED;
                 //break;    

        case SM_CHECK_UPDATED:
            pairai.connection = 0;
            for (i = 0; i < FD_SETSIZE; i++) {
               if (FD_ISSET(i, &active_fd_set) && i != fd) {  // Ignore listening socket
                   pairai.connection = 1;
               }
            }              
            tcpstate = SM_SERVER_PREPARE;
            break;
            
          
        case SM_CLOSE_SOCK:
            close(fd);
            fd = -1;
            dbg_printf("close TCP socket\n");
            pairai.connection = 0;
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
    int            rc, on=1;
    struct timeval timeout;
    
    char           buffer[60];
    int            newmessage = 0;
    int            wlen;
    bool           done = false;
    long           sslptr;
    
    static time_t  checkreadtimer;
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
    char           tbuffer[11];
    
    if (!(pairai.pair && pairai.type && pairai.crypto))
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
            pairai.connection = 0;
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
            OpenSSL_add_ssl_algorithms (); //Load the algorithms library    // OpenSSL_add_all_algorithms();
            SSL_load_error_strings ();  //load error message 
            ctx = SSL_CTX_new( TLS_server_method() );
            if (NULL == ctx) 
            {
               sslstate = SM_SSL_PREPARE;
               break;
            }
            if (SSL_CTX_use_certificate_file(ctx, "/etc/ssl/input/certs/client.crt", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            if (SSL_CTX_use_PrivateKey_file(ctx, "/etc/ssl/input/certs/client.key", SSL_FILETYPE_PEM) <= 0) {
                ERR_print_errors_fp(stderr);
                SSL_CTX_free(ctx);
                ctx = NULL;
            }
            SSL_CTX_set_mode(ctx, SSL_MODE_AUTO_RETRY);//no blocking, we need set this.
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
            server_addr.sin_port = htons(pairai.tcpport);
            server_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
            
            parter_addr.sin_port = server_addr.sin_port;
            parter_addr.sin_addr.s_addr = inet_addr(pairai.remoteip);
            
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
             
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            if (!map_ssl_socket.empty()) 
            {
               map_ssl_socket.clear();
            }
             //break;
             
        //case SM_TCP_ACCEPT:
        case SM_SSL_ACCEPT:
        case SM_SSL_OPERATION:    
            timeout.tv_sec = 1;  //every loop, we need assign timeout again
            timeout.tv_usec = 5000;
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
                        { //the ip of the parter is not valid ip 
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
                            //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                            FD_SET (newsockfd, &active_fd_set);
                            map_ssl_socket.insert(pair<int, long>(newsockfd, (long)ssl));
                            //#ifdef DEBUG 
                            //show_certs(ssl);
                            //#endif
                            continue;
                        }  
                    }
                    else 
                    {
                        sslptr = get_ssl_socket(i);
                        if (sslptr == 0) //we can not find the SSL pointer in the map
                        {
                             close (i);
                             FD_CLR (i, &active_fd_set);
                             erase_ssl_socket(i); //Remove the SSL pointer from map
                             SSL_shutdown((SSL*)sslptr);  
                             SSL_free((SSL*)sslptr);
                             continue; 
                        }
                        
                        while (true) 
                        {
                            wlen = SSL_read((SSL*)sslptr, tbuffer, 10);
                            if (wlen > 0 || (time(NULL) - checktime > 6)) 
                                break;
                            usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        
                        if (wlen > 0) 
                        {
                            dbg_printf("SSL_read wlen = %d\n",wlen);
                            valid_incoming_message(tbuffer);
                            #ifdef DEBUG  
                            for ( int i=0;i<wlen;i++) 
                            {
                                dbg_printf("%x ", tbuffer[i]);
                            }
                            dbg_printf("\n");
                            #endif 
                            //break;    
                        }
                        else if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                        {
                            close (i);
                            erase_ssl_socket(i); //Remove the SSL pointer from map
                            FD_CLR (i, &active_fd_set);
                            SSL_shutdown((SSL*)sslptr);  
                            SSL_free((SSL*)sslptr);
                        }
                    }
                }
            }
          
            if (build_analog_buffer_strip(buffer))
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
                                SSL_shutdown((SSL*)sslptr);  
                                SSL_free((SSL*)sslptr);
                            }    
                        }
                    }
                }
            }
            sslstate = SM_SSL_CHECK_UPDATED;
            break;      

        case SM_SSL_CHECK_UPDATED:
            if (map_ssl_socket.empty()) 
               pairai.connection = 0; 
            else 
               pairai.connection = 1;   
            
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
            pairai.connection = 0;
            break;
                         
        default: 
            sslstate = SM_SSL_CLOSE_SOCK;
            break;
    }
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
    static time_t checktime;
    static int link0 = 0,link1 = 0;
    static unsigned char firsttime = 1;
    
    if (time(NULL) - checktime > 3 || firsttime) 
    {
        checktime = time(NULL);
        link0 = get_link_status("/sys/class/net/eth0/operstate");
        link1 = get_link_status("/sys/class/net/eth1/operstate");
        if (firsttime)
            firsttime = 0;
    }

    // Return 1 if either eth0 or eth1 is up
    return link0 || link1;
}

// This thread only handles incoming TCP messages (blocking)
void sendout_input_status_thread()
{
    while (running)
    {
        if (rx_new_data.load()) {
            #ifdef DEBUG
            std::cout << "[Monitor] New data has been received and processed.\n";
            #endif
            rx_new_data.store(false); // Reset the flag
            sendout_input_status();  // blocking call
            if (pairai.pair == 1)
                usleep(10000); // sleep 10 ms
            else 
                sleep(3);
        }
        else {
            // avoid busy looping
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}

// This thread runs everything else every 1 second
void update_thread()
{
    while (running)
    {
        // Run once every second
        get_pair_conf();
        get_analog_input_conf();
        record_connection();
        record_input_status_database();
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}

bool parse_message(const std::vector<uint8_t>& buffer, uint16_t& d1, uint16_t& d2, uint16_t& d3, uint16_t& d4) {
    // 检查消息结构有效性
    if (buffer.size() != 10 || buffer[0] != 0x1A || buffer[9] != 0x1C) {
        return false; // 无效的消息结构
    }
    
    // 解析4个16位数据值（高8位 + 低8位）
    d1 = (static_cast<uint16_t>(buffer[2]) << 8) | buffer[1];
    d2 = (static_cast<uint16_t>(buffer[4]) << 8) | buffer[3];
    d3 = (static_cast<uint16_t>(buffer[6]) << 8) | buffer[5];
    d4 = (static_cast<uint16_t>(buffer[8]) << 8) | buffer[7];

    return true;
}

void receive_data(int fd) {
    std::vector<uint8_t> buf;
    
    constexpr uint8_t START_BYTE = 0x1A;
    constexpr uint8_t END_BYTE = 0x1C;
    constexpr size_t FRAME_SIZE = 10;
    const int CHANGE_THRESHOLD = 320;

    uint16_t prev[4] = {0}; // d1a, d2a, d3a, d4a
    uint8_t read_buffer[10];

    bool receiving = false;

    buf.reserve(FRAME_SIZE);  // Optimize memory allocation
    
    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(fd, &readfds);

        struct timeval timeout = {2, 0};

        int ret = select(fd + 1, &readfds, NULL, NULL, &timeout);
        if (ret < 0) continue;

        ssize_t len = read(fd, read_buffer, sizeof(read_buffer));
        if (len <= 0) continue;

        for (ssize_t i = 0; i < len; ++i) {
            uint8_t byte = read_buffer[i];

            if (!receiving) {
                if (byte == START_BYTE) {
                    buf.clear();
                    buf.push_back(byte);
                    receiving = true;
                }
            } else {
                buf.push_back(byte);

                // Frame complete and valid
                if (buf.size() == FRAME_SIZE && byte == END_BYTE) {
                    safe_queue.push(buf);

                    uint16_t data[4];
                    std::string sql_query[4];
                    bool need_db = false;

                    if (parse_message(buf, data[0], data[1], data[2], data[3])) {
                        for (int i = 0; i < 4; ++i) {
                            if (std::abs(int(data[i]) - int(prev[i])) > CHANGE_THRESHOLD) {
                                sql_query[i] = "UPDATE analog_input SET real_value=" +
                                               std::to_string(data[i]) +
                                               " WHERE id=" + std::to_string(i + 1) + ";";
                                prev[i] = data[i];
                                need_db = true;

#ifdef DEBUG
                                std::cout << "Received frame: ";
                                for (auto b : buf) {
                                    std::cout << std::hex << std::setw(2) << std::setfill('0') << int(b) << " ";
                                }
                                std::cout << std::dec << std::endl;
#endif
                            }
                        }

                        if (need_db) {
                            MYSQL* conn = mysql_init(NULL);
                            if (conn && mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
                                for (const auto& query : sql_query) {
                                    if (!query.empty()) {
                                        if (mysql_query(conn, query.c_str()) != 0) {
                                            std::cerr << "MySQL Error: " << mysql_error(conn) << std::endl;
                                        }
                                    }
                                }
                                mysql_close(conn);
                            } else {
                                std::cerr << "Failed to connect to database: " << mysql_error(conn) << std::endl;
                                if (conn) mysql_close(conn);
                            }
                        }
                    } else {
                        std::cerr << "Invalid message format" << std::endl;
                    }

                    buf.clear();
                    receiving = false;
                }

                // Invalid frame size or unexpected END_BYTE before frame complete
                if (buf.size() > FRAME_SIZE) {
                    buf.clear();
                    receiving = false;
                }
            }
        }
    }
}


void thread_uart_listener(void) {
    const char* device = "/dev/ttySTM2";
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        std::cerr << "Error opening UART: " << strerror(errno) << std::endl;
        return;
    }
    
    //configure_serial_port(fd);
    configure_serial_port_3mbps(fd);
    //std::cout << "Listening for messages at 3M bps 8N1 on " << device << std::endl;
    receive_data(fd);
    close(fd);
    return;
}

void send_data(int fd, const std::string& data) {
    ssize_t bytes_written = write(fd, data.c_str(), data.length());
    if (bytes_written < 0) {
        std::cerr << "UART write error: " << strerror(errno) << std::endl;
    } else {
        std::cout << "Sent " << bytes_written << " bytes: " << data << std::endl;
    }
}

volatile bool keep_running = true;

void handle_sigint(int) {
    keep_running = false;
}

void send_frame(int fd) {
    uint8_t frame[10] = {
        0x1A, 0x55, 0x55, 0x00, 0x01,
        0x00, 0x01, 0x00, 0x01, 0x1C
    };

    ssize_t bytes_written = write(fd, frame, sizeof(frame));
    if (bytes_written < 0) {
        std::cerr << "UART write error: " << strerror(errno) << std::endl;
    }
}

void thread_uart_transmitter() {
    signal(SIGINT, handle_sigint);  // Graceful exit on Ctrl+C

    const char* device = "/dev/ttySTM2";
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        std::cerr << "Error opening UART: " << strerror(errno) << std::endl;
        return;
    }

    // Set baud rate to 115200 8N1 — change to 2000000 if supported
    //execute_shell_cmd("stty -F /dev/ttySTM2 115200");
    //execute_shell_cmd("stty -F /dev/ttySTM2 3000000");
    configure_serial_port_3mbps(fd);

    std::cout << "Transmitting frame every 10ms on " << device << std::endl;

    while (keep_running) {
        send_frame(fd);
        usleep(5000);  // 10ms delay
    }

    std::cout << "Stopping transmission" << std::endl;
    close(fd);
}




int main() 
{ 
    init_app();
    
    pairai.connection = 0;
    
    std::thread t1(sendout_input_status_thread);
    std::thread t2(update_thread);
    std::thread t3(thread_uart_listener);
    //std::thread t4(thread_uart_transmitter);

    t1.join();
    t2.join();
    t3.join();
    //t4.join();

    return 0;
}



  

