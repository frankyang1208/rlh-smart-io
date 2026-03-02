#include "rlh-pairing-input.h"

// using namespace std;

std::map<int,long> map_ssl_socket;

std::atomic<bool> pairing_changed{false};
bool isconnectable;

#define MESSAGE_BUFFER_SIZE 18  // 1 start + 16 data + 1 end

char message_buffer[MESSAGE_BUFFER_SIZE];  // Global message buffer

// Atomic flag to indicate a new message is ready
std::atomic<bool> is_new_message_ready{false};

constexpr uint64_t LOST_CONNECTION_MILLISECONDS = 2500;


static uint64_t get_milliseconds();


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
    int fd = -1;
    char gpio_str[8] =  { '\0' };
    int  len = 0;
    
    fd = open("/sys/class/gpio/export", O_WRONLY | O_CLOEXEC);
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
    int  fd = -1;
    char gpio_str[8] =  { '\0' };
    int  len = 0;
    
    fd = open("/sys/class/gpio/unexport", O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
          dbg_perror("open gpio unexport");
          return -1;
    }
    
    snprintf(gpio_str, sizeof(gpio_str), "%d", number);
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
    
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
    fd = open(dir_path, O_RDWR | O_CLOEXEC);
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
    
    fd = open(dir_path, O_RDWR | O_CLOEXEC);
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
    
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
    fd = open(dir_path, O_RDWR | O_CLOEXEC);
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
    int  fd = -1;
    char value_path[MAX_INPUT] = { '\0' };
    char value = 0;
    char value_verify;

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR | O_CLOEXEC);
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
    fd = open(value_path, O_RDWR | O_CLOEXEC);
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
    int  fd = -1;
    char value_path[MAX_INPUT] = { '\0' };

    snprintf(value_path, sizeof(value_path), "/sys/class/gpio/%s/value", port);
    fd = open(value_path, O_RDWR | O_CLOEXEC);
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
    
    const char *led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S};

    int ret = 0;
    int i = 0;
    char clevel = 0;
    time_t checktime;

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
    
    unsigned char currentvalue = 0;
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_in_s[i], &clevel);
        if (ret < 0) {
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
    
    checktime = time(NULL);
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) {
        recentstatus.status[i] = is_set(currentvalue, i);  
        gpio_set_level(led_s[i], recentstatus.status[i]) ;  //setup Channel LED
        recentstatus.t[i] = checktime;
    }
    
    gpio_set_level(ALARM_PORTS, 0) ;  //setup ALARM OFF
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
    static uint64_t last_message_time = 0;
    static bool is_first_time = true;

    unsigned char current_input_value = 0;
    unsigned char diff = 0;
    char clevel = '0';
    time_t now = time(NULL);
    int ret = 0;
    constexpr int PERIODIC_TRIGGER_MS = 200;
    
    uint64_t now_ms = get_milliseconds();
    bool connection_changed = (pairi.connection != last_connection_status);
    bool time_triggered = (now_ms - last_message_time >= PERIODIC_TRIGGER_MS);  // 200-millisecond periodic trigger

    const char *gpio_in_s[] = {
        INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S,
        INPUT_5S, INPUT_6S, INPUT_7S, INPUT_8S
    };

    const char *led_s[] = {
        LED_1S, LED_2S, LED_3S, LED_4S,
        LED_5S, LED_6S, LED_7S, LED_8S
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
        if (is_first_time) is_first_time = false;

        // Update status and LEDs for changed inputs
        for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
        {
            if (is_set(diff, i) || time_triggered)
            {
                recentstatus.status[i] = is_set(current_input_value, i);
                gpio_set_level(led_s[i], recentstatus.status[i]);  // Update LED
            }
        }

        recentstatus.currentvalue = current_input_value;
        last_input_value = current_input_value;
        last_connection_status = pairi.connection;
        last_message_time = now_ms;

        // Build the message buffer
        message_buffer[0] = 0x1A;  // Start marker

        for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
        {
            message_buffer[2 * i + 1] = inputcfg.pair[i] | 0x30;
            if (inputcfg.pair[i] == 1) 
                message_buffer[2 * i + 2] = recentstatus.status[i] | 0x30;
            else 
                message_buffer[2 * i + 2] = 0x30;
        }

        message_buffer[17] = 0x1C;  // End marker

        // Signal that a new message is ready
        is_new_message_ready = true;
    }
    //else
    //{
    //    // No change, sleep briefly
    //    usleep(50000);  // 50 ms
    //}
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
    
    if ((pre_connection_status ^ pairi.connection) == 0 )
        return;
    
    pre_connection_status = pairi.connection;
    dbg_printf("Status Changed! cur_output_status = %d\n", pairi.connection);
    gpio_set_level(gpio_system_s[0], pairi.connection == 1 ? 1 : 0);
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
       mysql_close(&mysql);  //close mysql connection
       return;
    }
    mysql_query(&mysql, "use smart_db;");
    
    //record connection to the table pair_o
    if (pairi.connection) 
        mysql_query(&mysql, "UPDATE pair_i SET connection=1;");
    else 
        mysql_query(&mysql, "UPDATE pair_i SET connection=0;");
    
    if (pairi.alarm) 
    {
        gpio_set_level(gpio_alarm_s[0], pairi.connection == 0 ? 1 : 0);
        snprintf(subject, sizeof(subject),"The connection is %s", pairi.connection ? "On" : "Off");
        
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
            snprintf(body, sizeof(body), "The connection was %s \\n\\nRLH Industries Smart Relay Device", pairi.connection ? "On" : "Off");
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
        for (i=0; i<GPIO_MAXNUM_INPUT; i++)  {
            snprintf(s, sizeof(s), "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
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
        for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
        {
            if (is_set(diff_bit, i)) 
            {
                snprintf(s, sizeof(s), "update `input` set `status`=%d where id=%d", recentstatus.status[i], i); 
                mysql_query(&mysql, s);
                
                strcpy(status, recentstatus.status[i]==1? "On" : "Off");
                
                if (strlen(inputcfg.name[i]) != 0) 
                    strcpy(name,inputcfg.name[i]);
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
                    snprintf(body, sizeof(body),"%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Input Device", name, status, inputcfg.note[i]);    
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
    int i;
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    
    get_pair_conf();
    get_input_conf();
    
    for (i=0;i<GPIO_MAXNUM_INPUT;i++) 
    {
         inputcfg.name[i][0] = 0;
         inputcfg.note[i][0] = 0;
    }
    pairi.connection = 0;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return -1;
    }
    mysql_query(&mysql, "update pair_i set connection = 0;");
    mysql_close(&mysql);  //close mysql connection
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


/**
 * @brief Fetches input pairing configuration from the database and updates the global `pairi` structure.
 * 
 *        Connects to MySQL and reads from the `pair_i` table in the `smart_db` database.
 *        If any field in `pairi` changes compared to the previous state, the function returns `true`.
 * 
 * @return true  if any field in `pairi` has changed
 * @return false if all fields remain the same or if the query fails
 */
#if 0 
bool get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairi old = pairi;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_i") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairi.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairi.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairi.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairi.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairi.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairi.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;

                // Check if any value has changed
                if (pairi.pair        != old.pair ||
                    pairi.type        != old.type ||
                    pairi.crypto      != old.crypto ||
                    strcmp(pairi.remoteip, old.remoteip) != 0 ||
                    pairi.tcpport     != old.tcpport)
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
#endif
/**
 * @brief Fetches pairing configuration from the database and updates the global `pairi` structure.
 * 
 *        Connects to MySQL database and reads configuration from two tables:
 *        1. `pair_i` - Main pairing configuration (pairing mode, type, crypto, alarm, etc.)
 *        2. `server_listen_ips` - Server mode IP whitelist (when type = server)
 *        
 *        The function compares the newly fetched values with the previous state stored in `pairi`.
 *        Change detection follows specific rules:
 *        - Basic fields (pair, crypto, alarm, tcpport) are always checked
 *        - If pairing type changes (0=client, 1=server), configuration is considered changed
 *        - If type remains 0 (client mode), only the remote IP is compared
 *        - If type remains 1 (server mode), the IP list count and contents are compared
 *          (IP order doesn't matter - sets are sorted before comparison)
 *        
 *        The function returns `true` if any configuration change is detected, allowing the
 *        caller to trigger appropriate reconfiguration actions.
 * 
 * @note Database connection uses hardcoded credentials: localhost:3306, user "root", 
 *       password "rlh@admin", database "smart_db"
 * @note Maximum of 12 server IPs are supported (MAX_SERVER_IPS defined elsewhere)
 * @note IP addresses are stored in fixed buffers of IP_ADDR_LENGTH (20 characters)
 * @note Server IP comparison is order-independent - IPs are sorted before comparison
 * 
 * @return true  if any configuration field has changed compared to previous state
 * @return false if all fields remain identical or if database connection fails
 * 
 * @global pairi The global pairing configuration structure that gets updated
 * 
 * @see t_pairi Structure definition for pairing configuration
 * @see MAX_SERVER_IPS Maximum number of server IPs supported
 * @see IP_ADDR_LENGTH Maximum length of IP address string
 */
bool get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairi old = pairi;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_i") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairi.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairi.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairi.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairi.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairi.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairi.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;
            }
            mysql_free_result(res);
        }
    }
    
    if (pairi.type == 1) 
    {    
        if (mysql_query(&mysql, "SELECT ip_address FROM server_listen_ips ORDER BY id") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res != NULL)
            {
                int row_count = mysql_num_rows(res);
                
                // First pass: Check if 0.0.0.0 exists
                bool has_wildcard = false;
                MYSQL_ROW temp_row;
                
                // Store all rows temporarily to check for wildcard
                char temp_ip_list[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                int temp_count = 0;
                
                while ((temp_row = mysql_fetch_row(res)) && temp_count < MAX_SERVER_IPS)
                {
                    if (temp_row && temp_row[0] != NULL)
                    {
                        strncpy(temp_ip_list[temp_count], temp_row[0], IP_ADDR_LENGTH - 1);
                        temp_ip_list[temp_count][IP_ADDR_LENGTH - 1] = '\0';
                        
                        // Check if this is the wildcard IP
                        if (strcmp(temp_ip_list[temp_count], "0.0.0.0") == 0)
                        {
                            has_wildcard = true;
                        }
                        
                        temp_count++;
                    }
                }
                
                // Reset result pointer to beginning
                mysql_data_seek(res, 0);
                
                // Clear all IP slots first
                for (int i = 0; i < MAX_SERVER_IPS; i++)
                {
                    memset(pairi.server_ip_list[i], 0, IP_ADDR_LENGTH);
                }
                
                if (has_wildcard)
                {
                    // Only keep 0.0.0.0, ignore all other IPs
                    strncpy(pairi.server_ip_list[0], "0.0.0.0", IP_ADDR_LENGTH - 1);
                    pairi.server_ip_list[0][IP_ADDR_LENGTH - 1] = '\0';
                    pairi.server_ip_count = 1;
                    
                    dbg_printf("Wildcard IP 0.0.0.0 found. Using only wildcard, ignoring %d other IPs\n", 
                              temp_count - 1);
                }
                else
                {
                    // No wildcard, load all IPs up to MAX_SERVER_IPS
                    pairi.server_ip_count = (temp_count > MAX_SERVER_IPS) ? MAX_SERVER_IPS : temp_count;
                    
                    for (int i = 0; i < pairi.server_ip_count; i++)
                    {
                        row = mysql_fetch_row(res);
                        if (row && row[0] != NULL)
                        {
                            strncpy(pairi.server_ip_list[i], row[0], IP_ADDR_LENGTH - 1);
                            pairi.server_ip_list[i][IP_ADDR_LENGTH - 1] = '\0';
                        }
                        else
                        {
                            memset(pairi.server_ip_list[i], 0, IP_ADDR_LENGTH);
                        }
                    }
                }
                
                mysql_free_result(res);
            }
            else {
                pairi.server_ip_count = 0;
            }
        }
    }
    
    // Check if type changed
    if (pairi.type != old.type)
    {
        changed = true;
    }
    else
    {
        // Type is the same, check based on type
        if (pairi.type == 0)
        {
            // Client mode: only check remoteip
            if (strcmp(pairi.remoteip, old.remoteip) != 0)
            {
                changed = true;
            }
        }
        else if (pairi.type == 1)
        {
            // Server mode: check IP count and list
            if (pairi.server_ip_count != old.server_ip_count)
            {
                changed = true;
            }
            else if (pairi.server_ip_count > 0)
            {
                // Count is same, check if IP sets are identical
                // Create a copy and sort both lists for comparison
                char sorted_old[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                char sorted_new[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                
                // Copy IPs
                for (int i = 0; i < pairi.server_ip_count; i++)
                {
                    strcpy(sorted_old[i], old.server_ip_list[i]);
                    strcpy(sorted_new[i], pairi.server_ip_list[i]);
                }
                
                // Sort both lists
                qsort(sorted_old, pairi.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                qsort(sorted_new, pairi.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                
                // Compare sorted lists
                for (int i = 0; i < pairi.server_ip_count; i++)
                {
                    if (strcmp(sorted_old[i], sorted_new[i]) != 0)
                    {
                        changed = true;
                        break;
                    }
                }
            }
        }
    }
    
    // ALWAYS check these basic fields
    if (pairi.pair != old.pair ||
        pairi.crypto != old.crypto ||
        pairi.tcpport != old.tcpport)
    {
        changed = true;
    }

    mysql_close(&mysql);
    return changed;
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

void get_input_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    unsigned char i;
    char s[60];
     
    static bool firsttime = true;
    int changed;

    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    mysql_query(&mysql, "use smart_db;");
    
    mysql_query(&mysql, "UPDATE updated SET input=0;");
    for (i=0; i<8; i++)
    {
        snprintf(s, sizeof(s), "select * from input where id=%d;",i);
        if (mysql_query(&mysql, s) == 0) 
        { 
            res = mysql_store_result(&mysql);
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
    mysql_close(&mysql);  //close mysql connection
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
    //if (pairi.type == 0) {
    //    if (pairi.crypto == 0)
            sendout_input_status_by_tcp();
    //    else 
            sendout_input_status_by_ssl();
    //} 
    //else {
    //    if (pairi.crypto == 0)
            single_input_to_multiple_relay_by_tcp();
    //    else 
            single_input_to_multiple_relay_by_ssl();
    //}  
}

/**
 * @brief Build a message buffer based on current input status and pairing connection state.
 *        The function only rebuilds the message if there's a change in input status or connection state.
 *
 * @param[out] buffer The buffer to populate with the message.
 * @return int Returns 1 if the message was updated, 0 otherwise.
 */
#if 0
int build_message(char *buffer)
{
    int i;
    int input_diff;
    static unsigned char last_input_status = 0;
    static int last_connection_status = -1;

    // Detect changes in digital input status
    input_diff = last_input_status ^ recentstatus.currentvalue;

    // If neither input status nor connection status changed, skip building message
    if (input_diff == 0 && !connection_changed)
    {
        return 0;
    }
    dbg_printf("build_message\n");
    // Update cached status values
    last_input_status = recentstatus.currentvalue;
    last_connection_status = pairi.connection;

    // Begin constructing the message
    buffer[0] = 0x1A; // Message start marker

    for (i = 0; i < GPIO_MAXNUM_INPUT; i++)
    {
        buffer[2 * i + 1] = inputcfg.pair[i] | 0x30;           // Pairing index in ASCII
        buffer[2 * i + 2] = recentstatus.status[i] | 0x30;     // Input status in ASCII
    }

    buffer[17] = 0x1C; // Message end marker

    return 1;
}
#endif

/**
 * @brief Validate if the incoming message contains only ASCII '0' (0x30) characters
 *        in the first 10 bytes.
 *
 * This function checks whether the first 10 bytes of the input buffer are all 0x30,
 * which is the ASCII representation of the character '0'. It is typically used to verify
 * a specific expected format of an incoming message.
 *
 * @param buffer A pointer to the incoming message buffer.
 * @return true if all the first 10 bytes are 0x30, false otherwise.
 */
bool valid_incoming_message(const char *buffer)
{
    for (int i = 0; i < 10; i++)
    {
        if (buffer[i] != 0x30)  // Check if byte is not ASCII '0'
        {
            return false;
        }
    }
    return true;
}

static uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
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
    char         tbuffer[20];
    int          i, wlen;
    int          rc, on = 1;
    int          error = -1;
    bool         ret = false;
    int          newmessage;
    
    static time_t checktime;
    static uint64_t last_rx_activity_time = 0;
    
    static int   fd = -1;
    
    if (!(pairi.pair==1 && pairi.type==0 && pairi.crypto==0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairi.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
        }
        return;
    }
    
    if (pairing_changed) {
        pairing_changed = false;
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            pairi.connection = 0; 
            tcpstate = SM_TCP_PREPARE;
        }
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairi.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        tcpstate = SM_CLOSE_SOCK;
        dbg_printf("no last_rx_activity_time, go to SM_CLOSE_SOCK\n");
    }
    
    //if ((time(NULL) - last_rx_activity_time > 10) && pairi.connection) {
    //    tcpstate = SM_CLOSE_SOCK;
    //    dbg_printf("no last_rx_activity_time, go to SM_CLOSE_SOCK\n");
    //} 
    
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
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            tcpstate = SM_CONNECT;
            dbg_printf("SM_CREATE_SOCK\n");
            //break;
               
        case SM_CONNECT:
            ret = false;
            
            if (connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr)) == -1) {
                if (errno == EINPROGRESS) {
                    FD_ZERO(&write_fd_set);
                    FD_SET(fd, &write_fd_set);
                    timeout.tv_sec = 4;
                    timeout.tv_usec = 0;
            
                    if (select(fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                        socklen_t wlen = sizeof(int);
                        getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &wlen);
                        if (error == 0) {
                            ret = true;
                        } else {
                            dbg_printf("Connection failed: %s\n", strerror(error));
                        }
                    } else {
                        dbg_printf("Connection timed out.\n");
                    }
                } else {
                    dbg_printf("Connection error: %s\n", strerror(errno));
                }
            } else {
                // Immediate success (rare in non-blocking, but valid in blocking socket)
                ret = true;
            }
            
            if (!ret) {
                tcpstate = SM_CLOSE_SOCK;
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                break;
            }
            
            dbg_printf("Successfully connected\n");
            tcpstate = SM_SEND_DATA;
            break;

                 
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
                            pairi.connection = 1;
                            last_rx_activity_time = now_ms;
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
                    //newmessage = build_message(buffer);
                    if (is_new_message_ready == false)
                    {
                        tcpstate = SM_CHECK_UPDATED;
                        break;
                    }
                    wlen = send(fd, message_buffer, MSGLENGTH, 0);
                    if (wlen == MSGLENGTH) 
                    { //succefully
                        tcpstate = SM_CHECK_UPDATED;
                        is_new_message_ready =  false;
                    }
                    else 
                    {
                        tcpstate = SM_CLOSE_SOCK;
                    }
                }
            }    
            break;
            
        case SM_CHECK_UPDATED:
            //if (time(NULL) - last_rx_activity_time > 10) {
            //    tcpstate = SM_CLOSE_SOCK;
            //    break;                
            //}
            tcpstate = SM_TCP_PREPARE; 
            break;              
          
        case SM_CLOSE_SOCK:
            dbg_printf("Close socket, set pairi.connection = 0\n");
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
    
    int                       rc, on = 1, optval;
    socklen_t                 optlen;
    int                       newmessage;
    
    static time_t             checktime;
    static uint64_t           last_rx_activity_time = 0;
    
    static bool               issetup_server_addr = false;
    
    static fd_set             active_fd_set, write_fd_set, read_fd_set;
    
    
    if (!(pairi.pair==1 && pairi.type==0 && pairi.crypto==1))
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
    
    if (pairing_changed) {
        pairing_changed = false;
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
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairi.connection)
    {
        ssl_tcp_state = SM_SSL_CLOSE_SOCK;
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
            //fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
            //break;                                

        case SM_CONNECT:  // Normal non-blocking connect
        {
            rc = connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
        
            if (rc < 0) {
                if (errno != EINPROGRESS) {
                    perror("connect");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                // Connection is in progress, wait for writability
                FD_ZERO(&write_fd_set);
                FD_SET(fd, &write_fd_set);
                timeout.tv_sec = 5;
                timeout.tv_usec = 0;
        
                rc = select(fd + 1, NULL, &write_fd_set, NULL, &timeout);
                if (rc <= 0) {
                    // rc == 0: timeout, rc < 0: select error
                    fprintf(stderr, "Connection timeout or error\n");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                    break;
                }
        
                // Check the result of the connection
                optlen = sizeof(optval);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0) {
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
            fprintf(stdout, "Successfully connected\n");
            ssl_tcp_state = SM_SSL_CONNECT;
            break;
        }
            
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
            pairi.connection = 1;
            last_rx_activity_time = now_ms;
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
                	if (is_new_message_ready == true)
           	        {
                        wlen = SSL_write( ssl, message_buffer, MSGLENGTH);
                        if (wlen < 0) 
                        {
                        	 ssl_tcp_state = SM_SSL_CLOSE_SOCK;
                        	 break;
                        }
                        is_new_message_ready = false;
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
                        	last_rx_activity_time = now_ms;
                            pairi.connection = 1;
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
    
    static struct sockaddr_in server_addr,client_addr; //,parter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    struct sockaddr_in new_client_addr;
    static int         client_len;
    static time_t      checktime;
    int                i,rc, on=1;
    
    //static fd_set  active_fd_set, write_fd_set;
    struct timeval     timeout;
    
    char               buffer[50];
    int                newmessage = 0;
    int                wlen;
    bool               done = false;
    static int         fd = -1;
    int                newsockfd;
    
    static uint64_t    last_rx_activity_time = 0;
    bool               allowed = false;
    
    static fd_set      active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    if (!(pairi.pair==1 && pairi.type==1 && pairi.crypto==0))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            pairi.connection = 0; 
        }
        else {
            return;
        }
    } 
    
    if (pairing_changed) {
        pairing_changed = false;
        if (fd != -1) 
        {
            close(fd);
            fd = -1;
        }
        for (int sockfd : open_sockets) {
            close(sockfd);
        }
        open_sockets.clear();
        pairi.connection = 0; 
        tcpstate = SM_SERVER_PREPARE;
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairi.connection) {
        tcpstate = SM_CLOSE_SOCK;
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
            
            for (i = 0; i < pairi.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairi.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairi.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairi.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairi.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            //bzero(&parter_addr, sizeof(struct sockaddr_in));
            //parter_addr.sin_port = htons(pairi.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            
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
            open_sockets.clear();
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
            
            /* Check for incoming connections */
            if (FD_ISSET(fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
#if 0                
                if (newsockfd >= 0) {
                    /* Validate partner IP */
                    if (parter_addr.sin_addr.s_addr == 0 || parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                        FD_SET(newsockfd, &active_fd_set);
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        last_rx_activity_time = now_ms;
                        pairi.connection = 1;
                    } else {
                        close(newsockfd);
                        newsockfd = -1;
                    }
                }
#endif
                if (newsockfd >= 0) {
                    // Check if client IP is in the allowed partner list
                    allowed = false;
                    if (partner_addrs[0].sin_addr.s_addr == 0 && pairi.server_ip_count == 1) {
                        allowed = true;    
                    } else {
                        for (i = 0; i < pairi.server_ip_count; i++) {
                            if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                                allowed = true;
                                break;
                            }
                        }
                    }

                    if (allowed) {
                        FD_SET(newsockfd, &active_fd_set);
                        open_sockets.push_back(newsockfd);
                        last_rx_activity_time = now_ms;
                        pairi.connection = 1;
                        dbg_printf("Accepted connection from %s\n", inet_ntoa(client_addr.sin_addr));
                    } else {
                        dbg_printf("Rejected connection from %s (not in partner list)\n", inet_ntoa(client_addr.sin_addr));
                        close(newsockfd);
                        newsockfd = -1;
                    }
                }
            }
            
            // Process all tracked sockets
            for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                int sockfd = *it;
                bool socket_closed = false;
                if (FD_ISSET (sockfd, &read_fd_set))
                {
                    char rxbuff[18];
                    wlen = recv(sockfd, rxbuff, sizeof(rxbuff), 0);
                    if (wlen > 0)
                    {
                        if (valid_incoming_message(rxbuff))
                        {
                            #ifdef DEBUG             
                            for (int k=0; k<10; k++) 
                            {
                                dbg_printf("%x ", rxbuff[k]);
                            }
                            dbg_printf("\n");
                            #endif
                            pairi.connection = 1;
                            last_rx_activity_time = now_ms;
                            break; //Only get one, it is ok to break the loop
                        }
                    }
                    else 
                    { 
                        close (sockfd);
                        tcpstate = SM_CHECK_UPDATED;
                        FD_CLR(sockfd, &read_fd_set);
                        FD_CLR(sockfd, &write_fd_set);
                        FD_CLR(sockfd, &active_fd_set);
                        it = open_sockets.erase(it);  // Remove and advance iterator
                        socket_closed = true;
                    }     
                }
                if (!socket_closed) {
                    ++it;
                }
            }
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets\n");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            
            if (is_new_message_ready == true && pairi.connection) {
                // Process all tracked sockets
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;
                
                    if (FD_ISSET (sockfd, &write_fd_set))
                    {
                        wlen = send(sockfd, message_buffer, MSGLENGTH, 0);
                        if (wlen != MSGLENGTH)  
                        { 
                            close (sockfd);
                            tcpstate = SM_CLOSE_SOCK;
                            FD_CLR(sockfd, &read_fd_set);
                            FD_CLR(sockfd, &write_fd_set);
                            FD_CLR(sockfd, &active_fd_set);
                            socket_closed = true;
                        }     
                    }
                    if (!socket_closed) {
                        ++it;
                    }
                }
                is_new_message_ready = false;
            }
                
            tcpstate = SM_CHECK_UPDATED;
            break;    

        case SM_CHECK_UPDATED:
            tcpstate = SM_SERVER_PREPARE;
            break;
            
          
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
    std::map<int, long>::iterator it = map_ssl_socket.find(fd);
 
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
    std::map<int,long>::iterator key = map_ssl_socket.find(fd);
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
    std::map<int,long>::iterator it;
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
    
    
    static struct sockaddr_in server_addr,client_addr; //, parter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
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
    
    char           buffer[50];
    int            newmessage = 0;
    int            wlen;
    bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    static uint64_t last_rx_activity_time = 0;
    
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;
    
    char           tbuffer[11];
    
    if (!(pairi.pair && pairi.type && pairi.crypto))
    {                                              
        if (ctx != NULL || fd != -1) 
        {
            if (fd != -1)
            {
                dbg_printf("Close SSL fd\n");
                close(fd);
                fd = -1;
                for (i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &write_fd_set))
                    {
                        close (i);
                    }
                }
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
    
    if (pairing_changed) {
        pairing_changed = false;
        if (ctx != NULL || fd != -1) 
        {
            if (fd != -1)
            {
                dbg_printf("Close SSL fd\n");
                close(fd);
                fd = -1;
                for (int i = 0; i < FD_SETSIZE; i++)
                {
                    if (FD_ISSET (i, &write_fd_set))
                    {
                        close (i);
                        FD_CLR(i, &write_fd_set); // Clear from the set after closing
                    }
                }
            }
            if (ctx != NULL)
            {
               dbg_printf("Close SSL ctx\n");
               close_ssl_socket();
               SSL_CTX_free(ctx);
               ctx = NULL;
            }
        }
        pairi.connection = 0;
        sslstate = SM_SSL_PREPARE;
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if ((now_ms - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS) && pairi.connection) {
        sslstate = SM_SSL_CLOSE_SOCK;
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
                fd = -1;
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
            
            for (i = 0; i < pairi.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairi.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairi.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairi.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairi.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            //parter_addr.sin_port = htons(pairi.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairi.remoteip);
            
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
                    dbg_printf("SM_SSL_BIND failed\n"); 
                }
                break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            break;                                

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
            
            open_sockets.clear();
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
            
            if (FD_ISSET (fd, &read_fd_set))  {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                
                if (newsockfd < 0)
                {
                    dbg_perror ("accept SSL");
                    sslstate = SM_SSL_CLOSE_SOCK;
                    break;
                }
#if 0                
                if (parter_addrs[0].sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr)
                { //the ip of the parter is not valid ip 
                    close(newsockfd);
                    newsockfd = -1;
                    break;
                }
#endif
                // Check if client IP is in the allowed partner list
                allowed = false;
                if (partner_addrs[0].sin_addr.s_addr == 0 && pairi.server_ip_count == 1) {
                    allowed = true;    
                } else {
                    for (i = 0; i < pairi.server_ip_count; i++) {
                        if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                            allowed = true;
                            break;
                        }
                    }
                }
                
                if (allowed) {
                    ssl = SSL_new (ctx);
                    SSL_set_fd (ssl, newsockfd);
                    
                    k = SSL_accept (ssl);
                    if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                    {
                        //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        FD_SET (newsockfd, &active_fd_set);
                        map_ssl_socket.insert(std::pair<int, long>(newsockfd, (long)ssl));
                        pairi.connection = 1;
                        last_rx_activity_time = now_ms;
                    } 
                } else {
                    dbg_printf("Rejected connection from %s (not in partner list)\n", inet_ntoa(client_addr.sin_addr));
                    close(newsockfd);
                    newsockfd = -1;
                }
            }
            
            
            // Process all tracked sockets
            for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                int sockfd = *it;
                bool socket_closed = false;
                
                if (FD_ISSET (sockfd, &read_fd_set))
                {
                    sslptr = get_ssl_socket(sockfd);
                    if (sslptr == 0) //we can not find the SSL pointer in the map
                    {
                         SSL_shutdown((SSL*)sslptr);  
                         SSL_free((SSL*)sslptr);
                         
                         close (sockfd);
                         FD_CLR (sockfd, &read_fd_set);
                         FD_CLR (sockfd, &write_fd_set);
                         FD_CLR (sockfd, &active_fd_set);
                         it = open_sockets.erase(it);
                         socket_closed = true; 
                    }
                    
                    while (true) 
                    {
                        wlen = SSL_read((SSL*)sslptr, tbuffer, 10);
                        if (wlen > 0 || (time(NULL) - checktime > 3)) 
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
                        pairi.connection = 1;
                        last_rx_activity_time = now_ms;
                        break;    //Only get one, it is ok to break the loop
                    }
                    else if (wlen < 0) // ==0 client quit; if (length < 0) ,then something is wrong  
                    {
                        close (sockfd);
                        erase_ssl_socket(sockfd); //Remove the SSL pointer from map
                        FD_CLR (sockfd, &read_fd_set);
                        FD_CLR (sockfd, &write_fd_set);
                        FD_CLR (sockfd, &active_fd_set);
                        SSL_shutdown((SSL*)sslptr);  
                        SSL_free((SSL*)sslptr);
                        it = open_sockets.erase(it);
                        socket_closed = true; 
                    }
                }
                if (!socket_closed) {
                    ++it;
                }
            }
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets\n");
                sslstate = SM_SSL_CLOSE_SOCK;
                break;
            }
          
            if (is_new_message_ready == true && pairi.connection)
            {
                is_new_message_ready = false;
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;
                    if (FD_ISSET (sockfd, &write_fd_set)) {
                        sslptr = get_ssl_socket(sockfd);
                        if (sslptr == 0) {//we can not find the SSL pointer in the map
                            close (sockfd);
                            FD_CLR (sockfd, &read_fd_set);
                            FD_CLR (sockfd, &write_fd_set);
                            FD_CLR (sockfd, &active_fd_set);
                            it = open_sockets.erase(it);
                            socket_closed = true; 
                            SSL_shutdown((SSL*)sslptr);  
                            SSL_free((SSL*)sslptr);                             
                        }
                        else {
                            wlen = SSL_write( (SSL*)sslptr, message_buffer, MSGLENGTH);
                            if (wlen != MSGLENGTH) {
                                close (sockfd);
                                FD_CLR (sockfd, &read_fd_set);
                                FD_CLR (sockfd, &write_fd_set);
                                FD_CLR (sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true; 
                                erase_ssl_socket(sockfd); //Remove the SSL pointer from map
                                SSL_shutdown((SSL*)sslptr);  
                                SSL_free((SSL*)sslptr);
                            }  
                        } 
                    }
                    if (!socket_closed) {
                        ++it;
                    }
                }
            }
            sslstate = SM_SSL_CHECK_UPDATED;
            break;      

        case SM_SSL_CHECK_UPDATED:
            if (map_ssl_socket.empty()) 
               pairi.connection = 0; 
            else 
               pairi.connection = 1;   
            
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

std::atomic<bool> running(true);

// This thread only handles incoming TCP messages (blocking)
void sendout_input_status_thread()
{
    while (running)
    {
        sendout_input_status();  // blocking call
        if (pairi.pair == 1)
            usleep(10000); // sleep 10 ms
        else 
            sleep(3);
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



// This thread runs everything else every 1 second
void update_thread()
{
    while (running)
    {
        bool updated = get_pair_conf();
        isconnectable = cable_is_pluged();
        if (updated || !isconnectable) {
            pairi.connection = 0;
            pairing_changed = true;  // notify other threads
        }
        get_input_conf();
        record_connection();
        record_input_status_database();
        scan_and_update_speeds();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void get_input_status_thread()
{
    while (running)
    {
        update_input_status_and_build_message();
        if (pairi.pair == 1)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        else 
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}


int main() 
{ 
    init_app();
    
    pairi.connection = 0;
    
    std::thread t1(sendout_input_status_thread);
    std::thread t2(update_thread);
    std::thread t3(get_input_status_thread);

    t1.join();
    t2.join();
    t3.join();

    return 0;
}



  

