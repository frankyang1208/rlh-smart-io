#include "rlh-pairing-output.h"

#define MAX_CLIENTS 10

// std::map<int,long> map_ssl_socket;

std::atomic<bool> pairo_changed{false};
bool isconnectable;

constexpr uint64_t LOST_CONNECTION_MILLISECONDS = 2500;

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

    //if ((value - value_verify)!=0) {
    //    dbg_printf("set value failed\n");
    //    close(fd);
    //    return -1;
    //}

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
uint32_t  get_output_status(void)
{
    int  i;
    int  ret;
    uint32_t  currentvalue = 0;
    
    // read back level '0': low; '1': high
    char clevel = 0;
  
    for (i=0; i<24; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_out_s[i], &clevel);
        if (ret < 0) {
            continue;
        }
        
        if (clevel == '1')  // physical ON
        {
            currentvalue |= (1UL << i);
        }
        else  // '0' → OFF
        {
            currentvalue &= ~(1UL << i);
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
    
    if ((pre_connection_status ^ pairo.connection) == 0 )
        return;
    
    pre_connection_status = pairo.connection;
    //dbg_printf("Status Changed! cur_output_status = %d\n", pairo.connection);
    
    gpio_set_level(gpio_sysled_s[0], pairo.connection == 1);
    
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
        snprintf(subject, sizeof(subject), "The system pairing connection is %s", pairo.connection ? "On" : "Off");
        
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
    
    static uint32_t pre_output_status =0xffffff;
    uint32_t cur_output_status = 0x00000000;
    unsigned char email_notification_on = 0;
    uint32_t diff_bit;
    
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
        if (is_set(diff_bit, i)) 
        {
            if (is_set(cur_output_status,i) ) 
                strcpy(relaystatus, "Off");
            else 
                strcpy(relaystatus, "On");
            
            if (strlen(relaycfg.name[i]) != 0) 
                strcpy(name, relaycfg.name[i]);
            else 
                snprintf(name, sizeof(name), "Relay_%d", i+1);
            
            if (relaycfg.email[i]) 
            {
                // Step 1: Check the number of rows
                snprintf(s, sizeof(s),"SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                MYSQL_ROW row = mysql_fetch_row(result);
                int row_count = atoi(row[0]);
                
                // Step 2: If more than 20 rows, delete the oldest ones
                if (row_count >= 30) {
                    snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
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
    int         i;

    get_pair_conf();
    get_relay_cfg();

    /* Clear relay names and notes */
    for (i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        relaycfg.name[i][0] = '\0';
        relaycfg.note[i][0] = '\0';
    }

    pairo.connection = 0;
    gpio_set_level(gpio_alarm_s[0], 0);

    database_status = 0;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                            "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }

    /* Query current output states */
    if (mysql_query(&mysql, "SELECT control FROM output LIMIT 24;") == 0)
    {
        res = mysql_store_result(&mysql);
        i = 0;

        while ((row = mysql_fetch_row(res)) && i < 24)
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
                    //clear_bit(&database_status, i);
                    gpio_set_level(gpio_led_s[i], 0);
                    gpio_set_level(gpio_out_s[i], 0);
                    break;

                case 1:     /* ON */
                    /* Update DB: status = 1 */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 1 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    /* Hardware ON */
                    set_bit(&database_status, i);
                    gpio_set_level(gpio_led_s[i], 1);
                    gpio_set_level(gpio_out_s[i], 1);
                    break;

                default:    /* Any unexpected value → treat as OFF */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 0 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    //clear_bit(&database_status, i);
                    gpio_set_level(gpio_led_s[i], 0);
                    gpio_set_level(gpio_out_s[i], 0);
                    break;
            }

            i++;
        }

        mysql_free_result(res);
    }

    mysql_query(&mysql, "UPDATE pair_o SET connection = 0;");
    mysql_close(&mysql);
}


//****************************************************************************
//  Function:
//       void set_bit(uint32_t *a, int i)
//    void clear_bit(uint32_t *a, int i)
//    char is_set(const uint32_t a, int i)
//  Summary:    Bitwise operation.
//  Description:        
//  PreCondition: None
//  parameters: None
//  Remarks:
//     None.
// *************************************************************************
void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;   // protect range
    *a |= (1UL << i);
}

void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}


unsigned char is_set(const uint32_t a, int i)
{
    return (a & (1UL << i)) != 0;
}


//****************************************************************************
//  Function:
//     void pairing_input_status(void)
//
//  Summary:Pair to the input sensor and build connection between the input and the relay.
//  Description:
//  PreCondition: None
//  parameters: 
//  return:  None 
//  Remarks: None.
// *************************************************************************
void pairing_input_status(void)
{
    recv_sensor_status_by_tcp();
    recv_sensor_status_by_ssl();
    manyrelay2singleinput_by_tcp();
    manyrelay2singleinput_by_ssl();
}

static uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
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
    static enum _tcpState {
        SM_SERVER_PREPARE = 0,
        SM_CHECK_UPDATED,
        SM_CREATE_SOCK,
        SM_BIND,
        SM_LISTEN,
        SM_ACCEPT,
        SM_OPERATION,
        SM_CLOSE_SOCK
    } tcpstate = SM_SERVER_PREPARE;
    
    static struct sockaddr_in server_addr, client_addr;//, parter_addr;
    static int client_len;
    
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    static time_t   checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    bool            allowed = false;
    
    int             wlen = 0;
    int             bytes_read = 0;
    int             newsockfd = 0;
    int             rc, on = 1;
    
    struct          timeval timeout;  
    char            rxbuff[70] = {0x30};
    static int      fd = -1;
    static fd_set active_fd_set, read_fd_set, write_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    /* Connection validation check */
    if (!(pairo.pair && !pairo.type && !pairo.crypto)) {
        if (fd != -1) {
            tcpstate = SM_CLOSE_SOCK;
        }
        else { 
            return;
        }
    }
    
    if (pairo_changed) {
        pairo_changed = false;
        if (fd != -1)
        {
            close(fd);
            fd = -1;
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            dbg_printf("clear open_sockets at pairo_changed\n");
        }
        pairo.connection = 0;
        tcpstate = SM_SERVER_PREPARE;
    }
    
    // If no RX activity in last 10s, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        dbg_printf("Didn't get message from peer on time\n");
        tcpstate = SM_CLOSE_SOCK;
    }

    switch (tcpstate) {
        case SM_SERVER_PREPARE:
            if (fd == -1) {
                tcpstate = SM_CREATE_SOCK;
            } else {
                tcpstate = SM_ACCEPT;
            }
            break;

        case SM_CREATE_SOCK:
            if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
                dbg_perror("create tcp socket error");
                tcpstate = SM_SERVER_PREPARE;
                break;
            }
            
            setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
            
            memset(&server_addr, 0, sizeof(server_addr));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = INADDR_ANY;
            
            //memset(&parter_addr, 0, sizeof(parter_addr));
            //parter_addr.sin_port = htons(pairo.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            for (int i = 0; i < pairo.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairo.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairo.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairo.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairo.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
            checktime = time(NULL);
            tcpstate = SM_BIND;
            break;

        case SM_BIND:
            if (bind(fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            tcpstate = SM_LISTEN;
            break;

        case SM_LISTEN:
            if (listen(fd, FD_SETSIZE) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            open_sockets.clear();
            dbg_printf("clear open_sockets at SM_LISTEN\n");
            FD_ZERO(&active_fd_set);
            FD_SET(fd, &active_fd_set);
            tcpstate = SM_ACCEPT;
            break;

        case SM_ACCEPT:
        case SM_OPERATION:
            /* Prepare select() parameters */
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
            
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            rc = select(FD_SETSIZE+1, &read_fd_set, &write_fd_set, NULL, &timeout);
            
            if (rc < 0) {
                if (errno == EINTR) {
                    break;  // Interrupted, try again
                }
                dbg_perror("select error");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } else if (rc == 0) {
                // Timeout, check if connection is still alive
                if (now_ms - last_rx_activity_time > 20000) {
                    // No activity for 10s, assume connection is dead
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            
            /* Check for incoming connections */
            if (FD_ISSET(fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
#if 0            
                if (newsockfd >= 0) {
                    // Validate partner IP
                    if (parter_addr.sin_addr.s_addr == 0 || parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr) {
            
                        // Check if the socket is already tracked
                        bool already_tracked = false;
                        for (int sockfd : open_sockets) {
                            if (sockfd == newsockfd) {
                                already_tracked = true;
                                break;
                            }
                        }
            
                        if (!already_tracked) {
                            FD_SET(newsockfd, &active_fd_set);
                            open_sockets.push_back(newsockfd);  // 🔹 Track it
            
                            last_rx_activity_time = now_ms;
                            last_tx_activity_time = now_ms;
                            dbg_printf("Got new connection = %d, update last_rx_activity_time\n", newsockfd);
                            //pairo.connection = 1;
                        } else {
                            dbg_printf("Socket %d already tracked, ignoring\n", newsockfd);
                            close(newsockfd);
                        }
            
                    } else {
                        dbg_printf("Rejected connection from %s\n", inet_ntoa(client_addr.sin_addr));
                        close(newsockfd);
                    }
                }
#endif
                if (newsockfd >= 0) {
                    // Check if client IP is in the allowed partner list
                    allowed = false;
                    if (partner_addrs[0].sin_addr.s_addr == 0 && pairo.server_ip_count == 1) {
                        allowed = true;    
                    } else {
                        for (int i = 0; i < pairo.server_ip_count; i++) {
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
                        pairo.connection = 1;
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
            
                // Check for incoming data (indicates connection is alive)
                if (FD_ISSET(sockfd, &read_fd_set)) {
#if 0                    
                    wlen = recv(sockfd, rxbuff, sizeof(rxbuff), 0);
            
                    if (wlen > 0) {
                        if (process_income_message(rxbuff)) {
                            dbg_printf("Set pairo.connection = 1 \n");
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;  // Update last activity time
                        }
                    } 
#endif
                    // First read the minimum expected bytes (18)
                    wlen = recv(sockfd, rxbuff, 18, 0);
                    
                    if (wlen > 0) {
#if defined (DEBUG)
                        for (int c = 0; c < wlen; c++)
                        {
                            dbg_printf("%x ", rxbuff[c]);
                            if (rxbuff[c] == 0x1c) dbg_printf("\n");
                        }
#endif
                        // Check if this is a 67-byte message
                        // Criteria: we read 18 bytes AND rxbuff[17] is 0x1C AND there's more data pending
                        if (wlen == 18 && rxbuff[17] == 0x1c)
                        {
                            // Use MSG_DONTWAIT to check if more data is available without blocking
                            bytes_read = recv(sockfd, rxbuff + wlen, 49, MSG_DONTWAIT);
                            if (bytes_read > 0)
                            {
                                wlen += bytes_read;
                            }
                            
#if defined (DEBUG)
                            dbg_printf("Extended to 67-byte message, total %d bytes\n", wlen);
                            for (int c = 0; c < wlen; c++)
                            {
                                dbg_printf("%x ", rxbuff[c]);
                                if (rxbuff[c] == 0x1c) dbg_printf("\n");
                            }
#endif
                        }
                        
                        // Process the message with the actual length
                        if (process_income_message(rxbuff, wlen)) {
                            dbg_printf("Set pairo.connection = 1 \n");
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;  // Update last activity time
                        }
                    }
                    else if (wlen == 0) {
                        // Connection closed by peer
                        dbg_printf("Socket %d closed by peer\n", sockfd);
                        close(sockfd);
                        FD_CLR(sockfd, &active_fd_set);
                        it = open_sockets.erase(it);
                        socket_closed = true;
                    } else {
                        // Error occurred
                        if (errno != EAGAIN && errno != EWOULDBLOCK) {
                            dbg_printf("Error on socket %d: %s\n", sockfd, strerror(errno));
                            close(sockfd);
                            FD_CLR(sockfd, &read_fd_set);
                            FD_CLR(sockfd, &write_fd_set);
                            FD_CLR(sockfd, &active_fd_set);
                            it = open_sockets.erase(it);
                            socket_closed = true;
                        }
                    }
                }
                
                if (!socket_closed) {
                    ++it;
                }
            }
            
            if (open_sockets.empty()) {
                dbg_printf("No open sockets, empty was true\n");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } 
            
            // Process all tracked sockets
            if (now_ms - last_tx_activity_time >= 150) {
                last_tx_activity_time = now_ms;
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                
                    bool socket_closed = false;
                    if (!socket_closed && FD_ISSET(sockfd, &write_fd_set)) {
                        wlen = send(sockfd, tbuffer, sizeof(tbuffer), MSG_NOSIGNAL);
                        if (wlen < 0) {
                            if (errno == EPIPE || errno == ECONNRESET) {
                                dbg_printf("Connection lost on socket %d: %s\n", sockfd, strerror(errno));
                                close(sockfd);
                                FD_CLR(sockfd, &read_fd_set);
                                FD_CLR(sockfd, &write_fd_set);
                                FD_CLR(sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true;
                            }
                        } else {
                            dbg_printf("Keepalive sent on socket %d, pairo.connection=%d\n", sockfd, pairo.connection);
                        }
                    }
                
                    if (!socket_closed) {
                        ++it;
                    }
                }
                //last_tx_activity_time = time(NULL);  // ✅ only update once per loop
            }
            tcpstate = SM_ACCEPT;
            break;

        case SM_CHECK_UPDATED:
            tcpstate = SM_ACCEPT;
            break;

        case SM_CLOSE_SOCK:
            /* Clean up all sockets */
            if (fd != -1) {
                close(fd);
                fd = -1;
            }
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            
            FD_ZERO(&active_fd_set);
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            pairo.connection = 0;
            dbg_printf("Closed sockets, pairo.connection=%d\n",pairo.connection);
            tcpstate = SM_SERVER_PREPARE;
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
    std::map<int, long>::iterator it = mapSSLSocket.find(fd);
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
    std::map<int, long>::iterator key = mapSSLSocket.find(fd);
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
    std::map<int, long>::iterator it;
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
    //static struct sockaddr_in parter_addr;
    static struct sockaddr_in newparter_addr;
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    
    int newsockfd;
    int client_len;
    int k, i, max_sd;
    
    static time_t   checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    int            rc, on;
    
    struct timeval timeout;
    
    char           buffer[70];
    int            wlen = 0;
    int            bytes_read = 0;
    bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    SSL            *newsslfd;
    static SSL     *ssl;    
    static SSL_CTX *ctx;
    static int     fd = -1;
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    static std::vector<int> open_sockets;
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    if (!(pairo.pair && !pairo.type && pairo.crypto))
    {
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
            dbg_printf("Free ctx\n");
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        if (fd != -1)  
        {
            close(fd);
            fd = -1;
            for (int sockfd : open_sockets) 
                close(sockfd);
            open_sockets.clear();
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        return;
    } 
    
    if (pairo_changed)
    {
        pairo_changed = false;                                            
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
        }
        if (fd != -1)  
        {
            close(fd);
            fd = -1;
            for (int sockfd : open_sockets) 
                close(sockfd);
            open_sockets.clear();
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        pairo.connection = 0;
        sslstate = SM_SSL_PREPARE;
    } 

    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        sslstate = SM_SSL_CLOSE_SOCK;
    }
  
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
            
            //parter_addr.sin_port = htons(pairo.tcpport);
            //parter_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            for (int i = 0; i < pairo.server_ip_count; i++) {
                memset(&partner_addrs[i], 0, sizeof(struct sockaddr_in));
                partner_addrs[i].sin_family = AF_INET;
                partner_addrs[i].sin_port = htons(pairo.tcpport);
                
                // Convert IP string to network address
                if (strlen(pairo.server_ip_list[i]) > 0) {
                    partner_addrs[i].sin_addr.s_addr = inet_addr(pairo.server_ip_list[i]);
                    if (partner_addrs[i].sin_addr.s_addr == INADDR_NONE) {
                        // Invalid IP address
                        dbg_printf("Invalid partner IP: %s\n", pairo.server_ip_list[i]);
                        partner_addrs[i].sin_addr.s_addr = 0;
                    }
                } else {
                    partner_addrs[i].sin_addr.s_addr = 0;
                }
            }
            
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
            open_sockets.clear();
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
            
            if (FD_ISSET (fd, &read_fd_set)) 
            {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
                if (newsockfd < 0)
                {
                    close(newsockfd);
                    newsockfd = -1;
                    sslstate = SM_SSL_CLOSE_SOCK;
                    break;
                }
#if 0                
                if (newsockfd >= 0) { 
                    if (!(parter_addr.sin_addr.s_addr != 0 && parter_addr.sin_addr.s_addr != client_addr.sin_addr.s_addr))
                    {
                        newsslfd = SSL_new (ctx);
                        SSL_set_fd (newsslfd, newsockfd);
                        
                        k = SSL_accept (newsslfd);
                        if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                        {
                            //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                            open_sockets.push_back(newsockfd);  // 🔹 Track it
                            FD_SET (newsockfd, &active_fd_set);
                            pairo.connection = 1;
                            //last_rx_activity_time = time(NULL);
                            //last_tx_activity_time = time(NULL);
                            last_rx_activity_time = now_ms;
                            last_tx_activity_time = now_ms;
                            mapSSLSocket.insert(std::pair<int, long>(newsockfd, (long)newsslfd));
                        }  
                    }
                    else 
                    {
                        close(newsockfd);
                        newsockfd = -1;
                    }
                }
#endif 
                // Check if client IP is in the allowed partner list
                allowed = false;
                if (partner_addrs[0].sin_addr.s_addr == 0 && pairo.server_ip_count == 1) {
                    allowed = true;    
                } else {
                    for (i = 0; i < pairo.server_ip_count; i++) {
                        if (partner_addrs[i].sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                            allowed = true;
                            break;
                        }
                    }
                }
                
                if (allowed) {
                    newsslfd = SSL_new (ctx);
                    SSL_set_fd (newsslfd, newsockfd);
                    
                    k = SSL_accept (newsslfd);
                    if (1 == k)  //The TLS/SSL handshake was successfully completed, a TLS/SSL connection has been established.
                    {
                        //fcntl(newsockfd, F_SETFL, fcntl(newsockfd, F_GETFL) | O_NONBLOCK);  //Set the newsockfd to no-block
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        FD_SET (newsockfd, &active_fd_set);
                        pairo.connection = 1;
                        last_rx_activity_time = now_ms;
                        last_tx_activity_time = now_ms;
                        mapSSLSocket.insert(std::pair<int, long>(newsockfd, (long)newsslfd));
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
                    dbg_printf("socket %d is ready\n ", sockfd);
                    sslptr = get_ssl_socket(sockfd);
                    if (sslptr == 0) //we can not find the SSL pointer in the map
                    {
                        close (sockfd);
                        FD_CLR (sockfd, &active_fd_set);
                        it = open_sockets.erase(it);
                        socket_closed = true; 
                    }
                    else {
                        checktime = time(NULL);
#if 0                        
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
                               if (process_income_message(buffer)) {
                                   //last_rx_activity_time = time(NULL);  // Update last activity time
                                   pairo.connection = 1;
                                   last_rx_activity_time = now_ms;
                               }
                        }
#endif
                        while (true) 
                        {
                            // First read the minimum expected bytes (18)
                            wlen = SSL_read((SSL*)sslptr, buffer, 18);
                            if (wlen > 0 || (time(NULL) - checktime > 2)) 
                                break;
                            usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        
                        //dbg_printf("read %d data\n ", wlen);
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
                            
                            // Check if this is a 67-byte message
                            // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                            if (wlen == 18 && buffer[17] == 0x1c && SSL_pending((SSL*)sslptr) > 0)
                            {
                                // Read the remaining 49 bytes to complete the 67-byte message
                                bytes_read = SSL_read((SSL*)sslptr, buffer + wlen, 49);
                                if (bytes_read > 0)
                                {
                                    wlen += bytes_read;
                                }
                                
#if defined (DEBUG)
                                dbg_printf("Extended to 67-byte message, total %d bytes\n", wlen);
                                for (int c = 0; c < wlen; c++)
                                {
                                    dbg_printf("%x ", buffer[c]);
                                    if (buffer[c] == 0x1c) dbg_printf("\n");
                                }
#endif
                            }
                            
                            // Process the message with the actual length
                            if (process_income_message(buffer, wlen)) {
                                //last_rx_activity_time = time(NULL);  // Update last activity time
                                pairo.connection = 1;
                                last_rx_activity_time = now_ms;
                            }
                        }
                        
                        else 
                        {
                             dbg_printf("This socket can not be reached!\n");
                             close(sockfd);
                             SSL_shutdown((SSL*)sslptr);  
                             SSL_free((SSL*)sslptr);
                             mapSSLSocket.erase(sockfd);
                             FD_CLR (sockfd, &read_fd_set);
                             FD_CLR (sockfd, &write_fd_set);
                             FD_CLR (sockfd, &active_fd_set);
                             it = open_sockets.erase(it);
                             socket_closed = true; 
                        } 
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
            
            if (now_ms - last_tx_activity_time > 150) {
                last_tx_activity_time = now_ms;  // ✅ only update for last socket
                // Process all tracked sockets
                for (auto it = open_sockets.begin(); it != open_sockets.end(); ) {
                    int sockfd = *it;
                    bool socket_closed = false;            
                    if (!socket_closed && FD_ISSET(sockfd, &write_fd_set)) {
                        sslptr = get_ssl_socket(sockfd);
                        if (!sslptr) {
                            close(sockfd);
                            FD_CLR (sockfd, &read_fd_set);
                            FD_CLR (sockfd, &write_fd_set);
                            FD_CLR (sockfd, &active_fd_set);
                            it = open_sockets.erase(it);
                            socket_closed = true;
                        }
                        else {
                            wlen = SSL_write((SSL*)sslptr, tbuffer, 10);
                            if (wlen >= 0) 
                            { 
                               dbg_printf("Sent out 10 dummy bytes\n");
                            }
                            else 
                            {
                                close(sockfd);
                                mapSSLSocket.erase(sockfd);
                                SSL_shutdown((SSL*)sslptr);  
                                SSL_free((SSL*)sslptr);
                                FD_CLR (sockfd, &read_fd_set);
                                FD_CLR (sockfd, &write_fd_set);
                                FD_CLR (sockfd, &active_fd_set);
                                it = open_sockets.erase(it);
                                socket_closed = true;
                            }
                        }
                    }
                    
                    if (!socket_closed) {
                        ++it;
                    }
                }
                //last_tx_activity_time = time(NULL);  // ✅ only update for last socket
            }
            sslstate = SM_SSL_PREPARE;
            break;
            
       case SM_SSL_CHECK_UPDATED:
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
               for (int sockfd : open_sockets) 
                   close(sockfd);
               open_sockets.clear();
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
    static char buffer[70] = "0x30";
    static int fd = -1;
    static bool buildconnection = false;
    
    int i =0;
    int wlen = 0;
    int bytes_read = 0;
    int rc, on = 1;
    
    int error;
    bool ret;
    
    struct timeval timeout; 
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    static int  count_fd_not_in_write_fd_set = 0;
    
    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char          tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};
    
    if (!(pairo.pair && pairo.type && !pairo.crypto))
    {
        if (fd != -1) 
        {
            close(fd);
            fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
        }
        tcpstate = SM_TCP_PREPARE;
        return;
    } 
    
    if (pairo_changed)
    {
        pairo_changed = false;
        if (fd != -1) 
        {
            close(fd);
            fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
        }
        tcpstate = SM_TCP_PREPARE;
    } 
    
    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        tcpstate = SM_CLOSE_SOCK;
    }
    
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
        {
            dbg_printf("Attempting to connect to the server\n");
        
            // Set the socket to non-blocking
            int flags = fcntl(fd, F_GETFL, 0);
            fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        
            // Attempt non-blocking connect
            int result = connect(fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
            if (result == -1 && errno != EINPROGRESS)
            {
                dbg_perror("connect");
                std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Add delay on immediate failure
                if (time(NULL) - checktime > 10)
                    tcpstate = SM_CLOSE_SOCK;
                break;
            }
        
            // Use select() to wait until socket is writable (i.e., connection success or failure)
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            ret = false;
            if (select(fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0)
            {
                wlen = sizeof(int);
                getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t*)&wlen);
                if (error == 0)
                {
                    dbg_printf("The TCP handshake was successful\n");
                    ret = true;
                }
                else
                {
                    dbg_perror("getsockopt after select");
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Delay on failed connect
                }
            }
            else
            {
                dbg_perror("select timeout or error");
                std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Delay on select timeout
            }
        
            if (!ret)
            {
                if (time(NULL) - checktime > 10)
                    tcpstate = SM_CLOSE_SOCK;
                break;
            }
        
            // Connection is now established
            buildconnection = true;
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &active_fd_set);
            pairo.connection = 1;
            last_rx_activity_time = now_ms;
            tcpstate = SM_RECEIVE_DATA;
            checktime = time(NULL);
            break;
        }
   
        case SM_RECEIVE_DATA:
        {
            // Set timeout for select()
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            // Reset read/write fd sets each loop
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
        
            rc = select(fd + 1, &read_fd_set, &write_fd_set, NULL, &timeout);
        
            if (rc < 0 && rc != -1) {
                dbg_perror("select");
                close(fd);
                fd = -1;
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR) {
                dbg_printf("errno = %d, fd = %d\n", errno, fd);
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == 0) {
                // Timeout occurred
                usleep(10000);  // Sleep 10ms to prevent tight loop
                dbg_printf("Timeout\n");
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
        
            // Data is available or socket is writable
            if (FD_ISSET(fd, &read_fd_set)) {
#if 0                 
                wlen = recv(fd, buffer, MSGLENGTH, 0);
                if (wlen > 0) {
                    if (process_income_message(buffer)) {
                        #ifdef DEBUG
                        for (i = 0; i < wlen; ++i) {
                            dbg_printf("%02x ", buffer[i]);
                            if (buffer[i] == 0x1c)
                                dbg_printf("\n");
                        }
                        #endif
                        
                        pairo.connection = 1;
                        last_rx_activity_time = now_ms; 
                    }
                    tcpstate = SM_CHECK_UPDATED;
                }
#endif
                // First read the minimum expected bytes (18)
                wlen = recv(fd, buffer, 18, 0);
                if (wlen > 0) {
#if defined (DEBUG)
                    for (int c = 0; c < wlen; c++)
                    {
                        dbg_printf("%x ", buffer[c]);
                        if (buffer[c] == 0x1c) dbg_printf("\n");
                    }
#endif              
                    // Check if this is a 67-byte message
                    // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                    if (wlen == 18 && buffer[17] == 0x1c)
                    {
                        // Use MSG_DONTWAIT to check if more data is available without blocking
                        bytes_read = recv(fd, buffer + wlen, 49, MSG_DONTWAIT);
                        if (bytes_read > 0)
                        {
                            wlen += bytes_read;
                        }
                        
#if defined (DEBUG)
                        dbg_printf("Extended to 67-byte message, total %d bytes\n", wlen);
                        for (int c = 0; c < wlen; c++)
                        {
                            dbg_printf("%x ", buffer[c]);
                            if (buffer[c] == 0x1c) dbg_printf("\n");
                        }
#endif              
                    }
                    
                    // Process the message with the actual length
                    if (process_income_message(buffer, wlen)) {
                        dbg_printf("Set pairo.connection = 1 \n");
                        pairo.connection = 1;
                        last_rx_activity_time = now_ms;  // Update last activity time
                    }
                    tcpstate = SM_CHECK_UPDATED;
                }                 
                else if (wlen == 0) {
                    // Connection closed by peer
                    dbg_printf("Connection closed by peer.\n");
                    close(fd);
                    FD_CLR(fd, &read_fd_set);
                    FD_CLR(fd, &write_fd_set);
                    FD_CLR(fd, &active_fd_set);
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
                else {  // wlen < 0
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        dbg_printf("No data available yet, will try again.\n");
                    } else {
                        dbg_printf("recv() error: %s\n", strerror(errno));
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        FD_CLR(fd, &active_fd_set);
                    }
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
            }
        
            // keepalive check — send dummy packet every 150ms
            if (now_ms - last_tx_activity_time > 150) {
                if (FD_ISSET(fd, &write_fd_set)) {
                    wlen = send(fd, tbuffer, 10, 0);
                    dbg_printf("Sent out 10 bytes dummy\n");
        
                    if (wlen <= 0) {
                        tcpstate = SM_CLOSE_SOCK;
                        break;
                    } else {
                        //last_tx_activity_time = time(NULL);
                        last_tx_activity_time = now_ms;
                    }
        
                    count_fd_not_in_write_fd_set = 0;
                } else {
                    count_fd_not_in_write_fd_set++;
                    if (count_fd_not_in_write_fd_set > 2) {
                        close(fd);
                        FD_CLR(fd, &read_fd_set);
                        FD_CLR(fd, &write_fd_set);
                        FD_CLR(fd, &active_fd_set);
                        tcpstate = SM_CLOSE_SOCK;
                        break;
                    }
                }
            }
        
            tcpstate = SM_CHECK_UPDATED;
            break;
        }

       
       
        case SM_CHECK_UPDATED:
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
    static char buffer[70] = "0x30";
    
    int i, wlen = 0;
    int bytes_read = 0;
    
    int error = -1;
    bool ret = false;
    int retconnect;
    int rc, on = 1, err;

    struct timeval timeout;  
    static int fd = -1;
    static SSL *ssl2 = NULL;
    static SSL_CTX *ctx2 = NULL;

    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;

    static fd_set active_fd_set, write_fd_set, read_fd_set;
    char   tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    if (!(pairo.pair && pairo.type && pairo.crypto))
    {
        if (ssl2 != NULL)
        {
            SSL_shutdown(ssl2);  
            SSL_free(ssl2);
            ssl2 = NULL;
            SSL_CTX_free(ctx2);
            ctx2 = NULL;
            pairo.connection = 0;
        }   
        if (fd != -1) 
        {
           close(fd);
           fd = -1;
           pairo.connection = 0;
        }
        sslstate = SM_SSL_PREPARE;
        return;
    }
    
    if (pairo_changed)
    {
        pairo_changed = false;
        if (ssl2 != NULL)
        {
            SSL_shutdown(ssl2);  
            SSL_free(ssl2);
            ssl2 = NULL;
            SSL_CTX_free(ctx2);
            ctx2 = NULL;
        }   
        if (fd != -1) 
        {
           close(fd);
           fd = -1;
        }
        pairo.connection = 0;
        sslstate = SM_SSL_PREPARE;
    }
    
     // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        sslstate = SM_SSL_CLOSE_SOCK;
    }
    
    //// If no RX activity in last 10s, assume connection lost
    //if (pairo.connection && (time(NULL) - last_rx_activity_time > 10)) {
    //    sslstate = SM_SSL_CLOSE_SOCK;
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
           

        case SM_CONNECT:  // Normal connect using non-blocking socket
        {
            dbg_printf("Attempting TCP connection...\n");
        
            // Attempt to connect
            int rc = connect(fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
            ret = false;
        
            if (rc == 0) {
                // Immediate success (rare, but possible)
                dbg_printf("The TCP handshake was successful (immediate)\n");
                sslstate = SM_SSL_CONNECT;
                checktime = time(NULL);
                break;
            } else if (errno != EINPROGRESS) {
                // Immediate failure
                dbg_perror("connect");
                sslstate = SM_SSL_CLOSE_SOCK;
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                break;
            }
        
            // Connection in progress, wait for writability
            FD_ZERO(&write_fd_set);
            FD_SET(fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;  // 5 ms
        
            if (select(fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                socklen_t wlen = sizeof(error);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &wlen) == 0 && error == 0) {
                    // Connection established
                    dbg_printf("The TCP handshake was successful\n");
                    sslstate = SM_SSL_CONNECT;
                    checktime = time(NULL);
                    ret = true;
                } else {
                    dbg_printf("Connection failed after select: %s\n", strerror(error));
                }
            } else {
                dbg_perror("select timeout or error");
            }
        
            if (!ret) {
                sslstate = SM_SSL_CLOSE_SOCK;
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));  // Optional delay
            }
        
            break;
        }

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
               //if (time(NULL)- checktime > 10)
               //{
                   sslstate = SM_SSL_CLOSE_SOCK;
               //}
               std::this_thread::sleep_for(std::chrono::milliseconds(1500));  // Optional delay
               break;
           }
           sslstate = SM_SSL_OPERATION;
           //pairo.connection = 1;
           last_rx_activity_time = now_ms;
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
#if 0                     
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
                        if (process_income_message(buffer)) {
                            #ifdef DEBUG      	   
                            for (i=0;i<wlen;i++)
                            {
                               dbg_printf("%x ", buffer[i]);
                               if (buffer[i] == 0x1c) dbg_printf("\n");
                            }
                            #endif	
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                    }
#endif
                    while (true) 
                    {
                        // First read the minimum expected bytes (18)
                        wlen = SSL_read((SSL*)ssl2, buffer, 18);
                        if (wlen > 0 || (time(NULL) - checktime > 2)) 
                            break;
                        usleep(10000); // Sleep briefly to prevent CPU overuse
                    }
                    
                    //dbg_printf("read %d data\n ", wlen);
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
                        
                        // Check if this is a 67-byte message
                        // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                        if (wlen == 18 && buffer[17] == 0x1c && SSL_pending((SSL*)ssl2) > 0)
                        {
                            // Read the remaining 49 bytes to complete the 67-byte message
                            bytes_read = SSL_read((SSL*)ssl2, buffer + wlen, 49);
                            if (bytes_read > 0)
                            {
                                wlen += bytes_read;
                            }
                            
#if defined (DEBUG)
                            dbg_printf("Extended to 67-byte message, total %d bytes\n", wlen);
                            for (int c = 0; c < wlen; c++)
                            {
                                dbg_printf("%x ", buffer[c]);
                                if (buffer[c] == 0x1c) dbg_printf("\n");
                            }
#endif
                        }
                        
                        // Process the message with the actual length
                        if (process_income_message(buffer, wlen)) {
                            //last_rx_activity_time = time(NULL);  // Update last activity time
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;
                        }
                    }                    
                    else if (wlen <= 0)  
                    {// ==0 the parter quit; if (length < 0) ,something is wrong
                        sslstate = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                }
                
                if (now_ms - last_tx_activity_time > 150) //using this to judge if the socket is alive.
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
                    last_tx_activity_time = now_ms;
                }
           }
           sslstate = SM_SSL_CHECK_UPDATED; 
           break;
       case SM_SSL_CHECK_UPDATED:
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
    char                 s[160]; 
    static unsigned char connection_status = 0xff;
    
    MYSQL mysql;
    //dbg_printf("connection_status = %d   pairo.connection = %d\n",connection_status, pairo.connection); 
    if (connection_status == pairo.connection)
        return;
    connection_status = pairo.connection;
    if (pairo.connection == 0 && pairo.pair == 1) 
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
            if (relaycfg.retain[i] != 1 && relaycfg.control[i] == 2)
            {
                gpio_set_level(gpio_led_s[i], 0) ;
                gpio_set_level(gpio_out_s[i], 0) ;
                snprintf(s, sizeof(s), "update `output` set `status`=%d where id=%d;",0, i);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "update updated set status=1;"); 
                
                if (is_set(database_status,i)) {
                    clear_bit(&database_status, i);
                    snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('Relay %d status clear due to loss of connection.');", i+1);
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
//     bool process_income_message(char *buffer, int msg_len)
//
//  Summary: Process incoming message and update relay status based on input mapping
//
//  Description: Handles messages of length 18 or 67 bytes from different devices.
//               Message formats:
//                 - 18-byte: [0x1A] + 16 data bytes (8 channel pairs) + [0x1C]
//                 - 67-byte: [0x1A] + 16 data bytes + [0x1C] + 48 data bytes + [0x1C]
//               Each channel uses 2 bytes: pair byte and value byte (ASCII digits)
//
//  Parameters:
//     char *buffer  - pointer to the incoming message buffer
//     int msg_len   - length of the incoming message (18 or 67)
//
//  Return:
//     bool - true if message processed successfully, false otherwise
//
//  Remarks: Compatible with multiple devices using different message formats
//****************************************************************************
bool process_income_message(char *buffer, size_t msg_len)
{
    char       s[100]; 
    uint32_t   current_relay_status = 0xffff;
    uint32_t   bitchanged = 0x0;
    int        pair, value;
    int        num_channels = 0;
    int        mapping_index = 0;
    
    MYSQL mysql;

    // Check if message length is valid
    if (msg_len != 18 && msg_len != 67) {
        //dbg_printf("Unsupported message length: %d. Expected 18 or 67.\n", msg_len);
        return false;
    }
    
    // Check start marker
    if (buffer[0] != 0x1a) {
        dbg_printf("Invalid start marker: 0x%02X, expected 0x1A\n", buffer[0]);
        return false;
    }
    
    // Determine number of channels and validate end marker
    if (msg_len == 18) {
        // For 18-byte messages, end marker is at position 17
        if (buffer[17] != 0x1c) {
            dbg_printf("Invalid end marker at position 17: 0x%02X, expected 0x1C\n", buffer[17]);
            return false;
        }
        num_channels = 8;  // 8 channels
        
        dbg_printf("18-byte message: %d channels\n", num_channels);
    } 
    else if (msg_len == 67) {
        // For 67-byte messages, end marker is at position 66 (last byte)
        if (buffer[66] != 0x1c) {
            dbg_printf("Invalid end marker at position 66: 0x%02X, expected 0x1C\n", buffer[66]);
            return false;
        }
        num_channels = 24; 
        
        dbg_printf("67-byte message: %d channels (buffer[17]=0x%02X is data)\n", num_channels, buffer[17]);
    }
    
    // Process channels - handling the different data layouts
    current_relay_status = 0;
    
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        mapping_index = relaycfg.mapping[i];
        
        if (mapping_index >= 0) {
            if (mapping_index < 8 ) { //channel 1 .. 8
                pair  = buffer[1 + (mapping_index * 2)] - 0x30;
                value = buffer[2 + (mapping_index * 2)] - 0x30;
            }
            else if (mapping_index < 24 ) { //channel 9 ... 24
                if (num_channels == 24) {
                    pair  = buffer[18 + (mapping_index - 8)*2] - 0x30;
                    value = buffer[18 + (mapping_index - 8) * 2 + 1] - 0x30;
                }
                else {
                    value = 0;
                    pair = 0;
                }
            }
        }
        else {
            value = 0;
            pair = 0;
        }
       
        if (pair == 1 && relaycfg.control[i] == 2)  //paired
        {
            gpio_set_level(gpio_led_s[i], value);
            gpio_set_level(gpio_out_s[i], value);
            if (value == 1)
                set_bit(&current_relay_status, i);
        }
        
    }
    
    // Update database if status has changed
    if (current_relay_status != database_status) {
        mysql_init(&mysql);  
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);  //close mysql connection
            return false;
        }
        
        bitchanged = current_relay_status ^ database_status;
        
        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) 
        {
            if (is_set(bitchanged, i)) {
                if (is_set(current_relay_status, i)) 
                    snprintf(s, sizeof(s), "UPDATE output SET status=1 WHERE id=%d;", i);
                else 
                    snprintf(s, sizeof(s), "UPDATE output SET status=0 WHERE id=%d;", i);
                mysql_query(&mysql, s);
                
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('Relay %d status changed by Input mapping.');", i+1);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
            }                 
        }
        
        mysql_query(&mysql, "update updated set status=1;");
        mysql_close(&mysql);  //close mysql connection 
        database_status = current_relay_status;
    }
    
    return true;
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

/**
 * @brief Fetches pairing configuration from the database and updates the global `pairo` structure.
 *
 *        This function connects to a MySQL database and retrieves pairing configuration
 *        from the following tables:
 *
 *        1. `pair_o`
 *           - Pairing enable flag
 *           - Operating type (0 = server, 1 = client)
 *           - Remote IP (used in client mode)
 *           - TCP port
 *           - Crypto enable flag
 *           - Alarm enable flag
 *
 *        2. `server_listen_ips` (used only when type = server)
 *           - List of IP addresses the server is allowed to listen on
 *
 *        The newly fetched configuration is compared against the previous state
 *        stored in the global `pairo` structure to detect changes.
 *
 *        Change detection rules:
 *        - If the pairing type changes (server ↔ client), configuration is considered changed
 *        - In server mode (type = 0):
 *          - The number of server IPs is compared
 *          - The IP list contents are compared in an order-independent manner
 *          - If the wildcard IP "0.0.0.0" exists, all other IPs are ignored
 *        - In client mode (type = 1):
 *          - Only the remote IP address is compared
 *        - The following fields are always checked regardless of type:
 *          - pair
 *          - crypto
 *          - tcpport
 *
 *        If any difference is detected, the function returns true so the caller
 *        can trigger reconfiguration actions.
 *
 * @note Database connection uses hardcoded credentials:
 *       host = localhost, port = 3306, user = "root",
 *       password = "rlh@admin", database = "smart_db"
 *
 * @note A maximum of MAX_SERVER_IPS server IP addresses are supported
 * @note IP strings are stored in fixed-length buffers of IP_ADDR_LENGTH
 * @note Server IP comparison is order-independent (lists are sorted before comparison)
 *
 * @return true  Configuration has changed compared to the previous state
 * @return false No configuration change detected or database connection failed
 *
 * @global pairo Global pairing configuration structure updated by this function
 *
 * @see t_pairo
 * @see MAX_SERVER_IPS
 * @see IP_ADDR_LENGTH
 */
bool get_pair_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    t_pairo old = pairo;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    if (mysql_query(&mysql, "SELECT * FROM pair_o") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != NULL)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                pairo.pair     = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairo.type     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairo.remoteip, (row[2] != NULL) ? row[2] : "127.0.0.1");
                pairo.tcpport  = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairo.crypto   = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairo.alarm    = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;
            }
            mysql_free_result(res);
        }
    }
    
    if (pairo.type == 0)  // act as server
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
                    memset(pairo.server_ip_list[i], 0, IP_ADDR_LENGTH);
                }
                
                if (has_wildcard)
                {
                    // Only keep 0.0.0.0, ignore all other IPs
                    strncpy(pairo.server_ip_list[0], "0.0.0.0", IP_ADDR_LENGTH - 1);
                    pairo.server_ip_list[0][IP_ADDR_LENGTH - 1] = '\0';
                    pairo.server_ip_count = 1;
                    
                    dbg_printf("Wildcard IP 0.0.0.0 found. Using only wildcard, ignoring %d other IPs\n", temp_count - 1);
                }
                else
                {
                    // No wildcard, load all IPs up to MAX_SERVER_IPS
                    pairo.server_ip_count = (temp_count > MAX_SERVER_IPS) ? MAX_SERVER_IPS : temp_count;
                    
                    for (int i = 0; i < pairo.server_ip_count; i++)
                    {
                        row = mysql_fetch_row(res);
                        if (row && row[0] != NULL)
                        {
                            strncpy(pairo.server_ip_list[i], row[0], IP_ADDR_LENGTH - 1);
                            pairo.server_ip_list[i][IP_ADDR_LENGTH - 1] = '\0';
                        }
                        else
                        {
                            memset(pairo.server_ip_list[i], 0, IP_ADDR_LENGTH);
                        }
                    }
                }
                
                mysql_free_result(res);
            }
            else {
                pairo.server_ip_count = 0;    
            }
        }
    }
    
    // Check if type changed
    if (pairo.type != old.type)
    {
        changed = true;
    }
    else
    {
        // Type is the same, check based on type
        if (pairo.type == 0)
        {
            // Server mode: check IP count and list
            if (pairo.server_ip_count != old.server_ip_count)
            {
                changed = true;
            }
            else if (pairo.server_ip_count > 0)
            {
                // Count is same, check if IP sets are identical
                // Create a copy and sort both lists for comparison
                char sorted_old[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                char sorted_new[MAX_SERVER_IPS][IP_ADDR_LENGTH];
                
                // Copy IPs
                for (int i = 0; i < pairo.server_ip_count; i++)
                {
                    strcpy(sorted_old[i], old.server_ip_list[i]);
                    strcpy(sorted_new[i], pairo.server_ip_list[i]);
                }
                
                // Sort both lists
                qsort(sorted_old, pairo.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                qsort(sorted_new, pairo.server_ip_count, IP_ADDR_LENGTH, (int(*)(const void*, const void*))strcmp);
                
                // Compare sorted lists
                for (int i = 0; i < pairo.server_ip_count; i++)
                {
                    if (strcmp(sorted_old[i], sorted_new[i]) != 0)
                    {
                        changed = true;
                        break;
                    }
                }
            }
        }
        else if (pairo.type == 1)
        {
            // Client mode: only check remoteip
            if (strcmp(pairo.remoteip, old.remoteip) != 0)
            {
                changed = true;
            }
        }
    }
    
    // ALWAYS check these basic fields
    if (pairo.pair != old.pair ||
        pairo.crypto != old.crypto ||
        pairo.tcpport != old.tcpport)
    {
        changed = true;
    }

    mysql_close(&mysql);
    return changed;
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
    
     mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    mysql_query(&mysql, "use smart_db;");      
    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        snprintf(s, sizeof(s),"select * from output where id = %d;", i);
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
void pairing_input_status_thread()
{
    while (running)
    {
        pairing_input_status();  // blocking call
    }
}

/**
 * @brief Background thread that performs periodic system updates every 1.5 seconds.
 * 
 *        This thread continuously:
 *        - Checks for updates in the pairong configuration via `get_pair_conf()`
 *        - Reads relay configurations
 *        - Handles email notifications and alarms
 *        - Manages relay state based on connection status
 * 
 *        Additionally, if the pairong parameters change or the system becomes non-connectable,
 *        it sets `pairo.connection = 0` to reflect the disconnection.
 */
void update_thread()
{
    while (running)
    {
        bool updated = get_pair_conf();
        isconnectable = cable_is_pluged();
        if (updated || !isconnectable) {
            pairo.connection = 0;
            pairo_changed = true;  // notify other threads
        }

        get_relay_cfg();
        email_notification();
        alarm_log_email_connection();
        check_connection_and_keep_or_clear_relay();
        
        scan_and_update_speeds();

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}


int main()
{
    init_app();
    get_pair_conf();
    pairo.connection = 0;
    std::thread t1(pairing_input_status_thread);
    std::thread t2(update_thread);

    t1.join();
    t2.join();

    return 0;
}


  

