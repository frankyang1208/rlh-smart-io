#include "rlh-pairing-io.h"
// using namespace std;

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

//******************************************************************************
/**
 * @brief Set the logic level of a GPIO pin.
 *
 * This function writes the specified level ('0' for Low, '1' for High)
 * to the sysfs GPIO interface (`/sys/class/gpio/<port>/value`) and verifies
 * that the write was successful by reading the value back.
 *
 * @param[in] port  GPIO port name string (e.g., "gpio3_7").
 * @param[in] level Desired level to set:
 *                  - 0 → Low
 *                  - 1 → High
 *
 * @return int
 *         - 0   : Success
 *         - -1  : Error occurred (e.g., file open/read/write failed, verification failed)
 *
 * @pre The GPIO must have been exported and configured as output.
 *
 * @remarks
 * - Uses sysfs interface, so only works on Linux with GPIO sysfs support.
 * - Always closes the file descriptor before returning.
 * - Verifies the GPIO level after setting to ensure reliability.
 */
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
/**
 * @brief Read the current logic level of a GPIO pin.
 *
 * This function reads the value of the specified GPIO pin from the
 * sysfs interface (`/sys/class/gpio/<port>/value`) and returns it
 * through the `level` pointer.
 *
 * @param[in]  port  GPIO port name string (e.g., "gpio3_7").
 * @param[out] level Pointer to a char that receives the GPIO level:
 *                   - '0' → Low
 *                   - '1' → High
 *
 * @return int
 *         - >=1 : Number of bytes read (success)
 *         - -1  : Error occurred (e.g., file open/read failed)
 *
 * @pre The GPIO must have been exported and configured as input/output.
 *
 * @remarks
 * - Uses sysfs interface, so only works on Linux with GPIO sysfs support.
 * - Always closes the file descriptor before returning.
 */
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
/**
 * @brief Read and return the current status of all output GPIO channels.
 *
 * This function reads the levels of the output GPIO pins (physical outputs)
 * and returns their logical state as a bitfield in a single byte.
 * Each bit in the returned `unsigned char` corresponds to one output:
 * - Bit set (1)  → Output is ON (physical low '0' level)
 * - Bit clear (0) → Output is OFF (physical high '1' level)
 *
 * @pre `gpio_io_s` array must be properly initialized and configured.
 * @pre `GPIO_MAXNUM_OUTPUT` defines the number of output channels.
 *
 * @return unsigned char
 *         Bitfield representing the status of each output channel.
 *
 * @remarks
 * - This function interprets a physical '0' level as ON and '1' as OFF.
 * - Uses `set_bit()` and `clear_bit()` utility functions to manage the bitfield.
 */
uint32_t get_output_status(void)
{
    int  i;
    int  ret;
    uint32_t currentvalue = 0;
    
    char clevel = 0;
  
    currentvalue = 0;
    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++) 
    {
        clevel = '0';
        ret = gpio_get_level(gpio_io_s[i + 12], &clevel);
        if (ret < 0) {
            continue;
        }
        if(clevel == '1')  // physical ON
        {
            set_bit(&currentvalue, i);
        }
        else if (clevel == '0') //physical OFF
        {
            clear_bit(&currentvalue, i);
        }
    }
    return currentvalue;
}

//******************************************************************************
/**
 * @brief Log and notify changes in connection status of the Smart IO system.
 *
 * This function monitors the `pairio.connection` status. If the connection
 * status changes:
 * 1. Updates the `pair_io` table in the database with the current status.
 * 2. Toggles system LED (gpio_sysled_s) to reflect connection state.
 * 3. If `pairio.alarm` is enabled:
 *    - Logs the connection event to the `event_log` table (keeps max 150 entries).
 *    - Sends an email notification if email notifications are enabled.
 *    - Ensures only the latest 100 email notifications are kept.
 *
 * @pre The MySQL database "smart_db" exists with tables `pair_io`, `event_log`, and `email_cnf`.
 * @pre `pairio`, `gpio_sysled_s`, `gpio_alarm_s`, and `dbg_printf` are initialized and accessible.
 *
 * @post Database and LEDs are updated to reflect connection state.
 * @post Email notifications are generated if configured.
 *
 * @param None
 * @return None
 *
 * @remarks
 * - Connects to MySQL as root user with password "rlh@admin".
 * - Uses global variables: `pairio`, `gpio_sysled_s`, `gpio_alarm_s`.
 * - Limits log and email entries to prevent database overflow.
 */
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
/**
 * @brief Store relay status changes as email notifications in the database.
 *
 * This function monitors the current relay output status and compares it with
 * the previous state. If any relay status has changed:
 * 1. It checks if email notifications are enabled in the `email_cnf` table.
 * 2. For each relay that changed and is configured for email notifications:
 *    - Constructs the email subject and body using relay name and description.
 *    - Inserts the notification into the `email_content` table.
 *    - Ensures only the latest 100 notifications are kept in the table.
 *
 * @pre `previous_relay_status` and `relaycfg` must be initialized.
 * @post Relay status changes are logged to the database for email notifications.
 *
 * @param None
 * @return None
 *
 * @remarks
 * - Connects to the MySQL database "smart_db" as root user with password "rlh@admin".
 * - Limits the number of email notification entries to avoid database overflow.
 * - Uses global structures `previous_relay_status` and `relaycfg`.
 */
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
    
    static uint32_t pre_output_status =0x00000fff;
    uint32_t cur_output_status = 0x0;
    uint32_t diff_bit = 0;
    unsigned char email_notification_on = 0;
    
    cur_output_status = get_output_status();
    
    if (cur_output_status == pre_output_status)
        return;
    
    diff_bit = cur_output_status ^ pre_output_status;
    pre_output_status = cur_output_status;
        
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
                snprintf(body, sizeof(body), "%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart Bidi Device", name, status, relaycfg.note[i]);	
                snprintf(subject, sizeof(subject), "%s status was changed", name);
                snprintf(s, sizeof(s), "insert into `email_content`(`email_subject`,`body`) values ('%s','%s');", subject, body);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM email_content WHERE id NOT IN (SELECT id FROM ( SELECT id FROM email_content ORDER BY id DESC LIMIT 100)a);");  
            }
         }
    }
    mysql_close(&mysql);  //close mysql connection
}

/**
 * @brief Get current time in milliseconds since program start.
 *
 * @return uint64_t Milliseconds since the program started (monotonic).
 */
uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


//****************************************************************************
/**
 * @brief Initialize the application, configure GPIOs, and synchronize with the database.
 *
 * This function performs the following steps:
 * 1. Retrieves pairing and input/relay configuration.
 * 2. Connects to the local MySQL database and reads the current output states.
 * 3. Updates the database and hardware GPIOs for outputs accordingly.
 * 4. Reads the input GPIOs, applies inversion logic, updates the current input status,
 *    and updates LEDs and database to reflect the input states.
 * 5. Initializes connection status and clears alarms and system LED indicators.
 *
 * @pre None
 * @post Hardware and database states are synchronized. Input and output GPIOs are configured.
 *
 * @param None
 * @return None
 *
 * @remarks
 * - Assumes MySQL server is running locally with user "root" and password "rlh@admin".
 * - Uses global structures `pairio`, `inputcfg`, `recent_input_status`, and `previous_relay_status`.
 * - Hardware control is done via `gpio_set_level` and `gpio_get_level`.
 */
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
    uint32_t   relay_currentvalue = 0x0;
    
    get_pair_para();
    get_input_relay_cfg();
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }
    
    /* Query current output states */
    if (mysql_query(&mysql, "SELECT control FROM output LIMIT 12;") == 0)
    {
        res = mysql_store_result(&mysql);
        i = 0;

        while ((row = mysql_fetch_row(res)) && i < 12)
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
                    gpio_set_level(gpio_led_s[i+12], 0);
                    gpio_set_level(gpio_io_s[i+12], 0);
                    break;

                case 1:     /* ON */
                    /* Update DB: status = 1 */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 1 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    /* Hardware ON */
                    set_bit(&relay_currentvalue, i);
                    gpio_set_level(gpio_led_s[i+12], 1);
                    gpio_set_level(gpio_io_s[i+12], 1);
                    break;

                default:    /* Any unexpected value → treat as OFF */
                    snprintf(sql_update, sizeof(sql_update),
                             "UPDATE output SET status = 0 WHERE id = %d;", i);
                    mysql_query(&mysql, sql_update);

                    //clear_bit(&relay_currentvalue, i);
                    gpio_set_level(gpio_led_s[i+12], 0);
                    gpio_set_level(gpio_io_s[i+12], 0);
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
     
    uint32_t current_input_value = 0;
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


/**
 * @file bit_utils.h
 * @brief Utility functions for bitwise operations on unsigned char values.
 */

/**
 * @brief Sets a specific bit in a 32-int.
 *
 * Sets the bit at index `i` in the byte pointed to by `a` to 1.
 *
 * @param a Pointer to the byte in which the bit will be set.
 * @param i Bit index to set (0 for least significant bit).
 *
 * @return None
 */
void set_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;   // protect range
    *a |= (1UL << i);
}

/**
 * @brief Clears a specific bit in a byte.
 *
 * Clears the bit at index `i` in the byte pointed to by `a` (sets it to 0).
 *
 * @param a Pointer to the byte in which the bit will be cleared.
 * @param i Bit index to clear (0 for least significant bit).
 *
 * @return None
 */
void clear_bit(uint32_t *a, int i)
{
    if (i < 0 || i >= 24) return;
    *a &= ~(1UL << i);
}


/**
 * @brief Checks if a specific bit is set.
 *
 * Tests whether the bit at index `i` in byte `a` is set (1).
 *
 * @param a Byte to check.
 * @param i Bit index to test (0 for least significant bit).
 *
 * @return 1 if the bit is set, 0 otherwise.
 */
unsigned char is_set(const uint32_t a, int i)
{
    return (a & (1UL << i)) != 0;
}


/**
 * @brief Synchronizes the relay with the remote input sensor.
 *
 * This function handles the pairing and connection management between the relay
 * and input sensor devices. Depending on the pairing state, it calls the appropriate
 * TCP or SSL client/server routines to establish or maintain communication.
 *
 * @pre
 *  - Network resources must be available for connection.
 *  - Pairing parameters (pairio) must be initialized.
 *
 * @note
 *  - If `pairing_changed` is true, the function steps through initialization
 *    routines in a sequential manner (TCP/SSL client and server) to re-establish
 *    connections.
 *  - If `pairing_changed` is false, it continuously maintains the existing connections
 *    by calling all TCP and SSL client/server handlers.
 *
 * @param None
 *
 * @return None
 *
 * @remarks
 *  - Uses a static variable `step` to track initialization progress during pairing.
 *  - Calls `cleanup_all_network_resources()` when pairing is complete or changed.
 */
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

/**
 * @brief Builds an input status message for transmission if input states changed.
 *
 * This function compares the current input status with the previously transmitted
 * status. If any input state has changed, it constructs a fixed-length message
 * containing the pairing configuration and status of each input channel. The
 * message is framed with start (0x1A) and end (0x1C) markers for transmission.
 *
 * @pre
 *  - The buffer must point to at least 18 bytes of writable memory.
 *
 * @param[out] buffer Pointer to the output message buffer.
 *
 * @return int
 *  - 1: Message successfully built and ready to send.
 *  - 0: No change detected; no message generated.
 *
 * @remarks
 *  - The function uses a static variable to track the last transmitted input state.
 *  - Inputs beyond GPIO_MAXNUM_INPUT up to 8 are padded with ASCII '0' (0x30).
 *  - Only changes in input state trigger message generation.
 */
#if 0 
int build_message(char *buffer, size_t len)
{
    int             i;
    uint32_t        diff;
    static uint32_t lasttime_input_status = 0x00000fff;
    
    if (len < MESSAGE_BUFFER_SIZE) 
        return 0;
  
    diff = lasttime_input_status ^ recent_input_status.currentvalue;
    
    if (diff == 0)     
        return 0;
    lasttime_input_status = recent_input_status.currentvalue;
    
    buffer[0] = 0x1a; //message begin marker
    for (i=0; i<4; i++) 
    {
        buffer[2*i+1] = inputcfg.pair[i] | 0x30;
        buffer[2*i+2] = recent_input_status.status[i] | 0x30;
    }
    
    for (i=4; i<8; i++) 
    {
        buffer[2*i+1] =  0x30;
        buffer[2*i+2] =  0x30;
    }
    buffer[17] = 0x1c; //message end marker for compatiability 

    for (i=4; i<12; i++) 
    {
        buffer[18+ 2*(i-4)] = inputcfg.pair[i] | 0x30;
        buffer[19+ 2*(i-4)] = recent_input_status.status[i] | 0x30;
    }
    
    for (i=34; i<66; i++) 
    {
        buffer[i] =  0x30;
    }
    
    buffer[66] =  0x1C;  //message end marker
    
    return 1;
}
#endif

/**
 * @brief Acts as a non-blocking TCP server to receive sensor messages
 *        from a paired remote unit and send synchronization data.
 *
 *        This function implements a TCP server using an internal
 *        state machine. It listens on a configured TCP port, accepts
 *        a single client connection from a paired remote unit, and
 *        exchanges application-level messages over a non-blocking socket.
 *
 *        The function:
 *        - Creates and configures a TCP listening socket
 *        - Binds to the configured local port
 *        - Listens with a backlog of one connection
 *        - Accepts a single client connection from a predefined peer IP
 *        - Uses select() for non-blocking I/O multiplexing
 *        - Receives and processes inbound sensor messages
 *        - Sends outbound synchronization messages when available
 *        - Monitors receive activity to detect connection loss
 *        - Closes sockets and resets state on errors, timeouts,
 *          or pairing configuration changes
 *
 *        Connection loss is detected if no receive activity occurs
 *        within the configured timeout window.
 *
 * @note This function is designed to be called periodically from the
 *       main execution loop. Each invocation advances the TCP server
 *       state machine without blocking.
 *
 * @note Only one client connection is supported at a time. Any
 *       connection attempt from an unexpected peer IP address
 *       is rejected.
 *
 * @warning This function performs socket I/O and must not be called
 *          from interrupt context or hard real-time execution paths.
 *
 * @see server_2_remote_unit_by_ssl
 */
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
    
    int wlen = 0;
    int bytes_read = 0;
    int k, i,rc, on=1;
    
    struct timeval timeout;  
    
    char rxbuff[70] = {0};
    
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
#if 0                        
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
#endif                   
                        // First read the minimum expected bytes (18)
                        wlen = recv(server_tcp_conn_fd, rxbuff, 18, 0);
                        
                        if (wlen > 0) 
                        {
                            // Check if this is a 67-byte message
                            // Criteria: we read 18 bytes AND rxbuff[17] is 0x1C AND there's more data pending
                            if (wlen == 18 && rxbuff[17] == 0x1c)
                            {
                                // Use MSG_DONTWAIT to check if more data is available without blocking
                                bytes_read = recv(server_tcp_conn_fd, rxbuff + wlen, 49, MSG_DONTWAIT);
                                if (bytes_read > 0)
                                {
                                    wlen += bytes_read;
                                }
                                
                                if (process_income_message(rxbuff, wlen)) 
                                {
                                    last_rx_activity_time = now_ms;
                                    pairio.connection = 1;
                                }
                        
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


/**
 * @brief Acts as an SSL/TLS server to receive sensor input messages and
 *        exchange synchronization data with paired relay units.
 *
 *        This function implements a non-blocking SSL/TLS server state machine
 *        that listens for incoming connections from a paired remote unit,
 *        performs a secure handshake, and exchanges control/status messages.
 *
 *        The function:
 *        - Initializes the OpenSSL server context and loads certificates/keys
 *        - Creates, binds, and listens on a TCP socket
 *        - Accepts and validates incoming client connections
 *        - Performs SSL/TLS handshakes and manages secure sessions
 *        - Receives sensor messages and processes relay updates
 *        - Sends outbound synchronization messages when updates are available
 *        - Monitors receive activity to detect connection loss
 *        - Cleans up sockets and SSL resources on errors or configuration changes
 *
 *        All operations are handled through an internal state machine to avoid
 *        blocking the main execution loop.
 *
 * @note This function is intended to be called periodically from the main loop.
 *       Each invocation advances the SSL server state machine.
 *
 * @note Connection loss is detected using receive activity timeouts and updates
 *       the pairing connection status accordingly.
 *
 * @warning This function performs network I/O, SSL operations, and message
 *          processing and must not be called from interrupt or hard real-time
 *          contexts.
 */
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
    int bytes_read = 0;
    
    struct timeval timeout;
    
    char buffer[70] = {0x30};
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
#if 0                        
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
#endif
                        while (true) 
                        {
                            // First read the minimum expected bytes (18)
                            wlen = SSL_read((SSL*)server_ssl, buffer, 18);
                            if (wlen > 0 || (time(NULL) - checktime > 2)) 
                                break;
                            //usleep(10000); // Sleep briefly to prevent CPU overuse
                        }
                        
                        //dbg_printf("read %d data\n ", wlen);
                        if (wlen > 0)  
                        {  
                            // Check if this is a 67-byte message
                            // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                            if (wlen == 18 && buffer[17] == 0x1c && SSL_pending((SSL*)server_ssl) > 0)
                            {
                                // Read the remaining 49 bytes to complete the 67-byte message
                                bytes_read = SSL_read((SSL*)server_ssl, buffer + wlen, 49);
                                if (bytes_read > 0)
                                {
                                    wlen += bytes_read;
                                }
                            }
                            
                            // Process the message with the actual length
                            if (process_income_message(buffer, wlen)) {
                                //last_rx_activity_time = time(NULL);  // Update last activity time
                                last_rx_activity_time = now_ms;  // Update last activity time
                                pairio.connection = 1;
                            }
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

/**
 * @brief Establishes and maintains a TCP client connection to a remote input
 *        sensor and exchanges relay control/status messages.
 *
 *        This function implements a non-blocking TCP state machine that allows
 *        multiple relay units (clients) to communicate with a single input
 *        sensor (server) over an unencrypted TCP connection.
 *
 *        The function:
 *        - Creates and configures a TCP socket
 *        - Connects to the remote input unit
 *        - Periodically sends outbound synchronization messages
 *        - Receives inbound control messages and updates relay states
 *        - Monitors receive activity to detect connection loss
 *        - Cleans up socket resources on errors or configuration changes
 *
 *        State progression is handled incrementally to avoid blocking the main
 *        execution loop.
 *
 * @note This function is designed to be called repeatedly from the main loop.
 *       Each invocation advances the internal TCP state machine.
 *
 * @note Connection loss is detected using receive activity timeouts and the
 *       pairing connection status is updated accordingly.
 *
 * @warning This function performs network I/O and message processing and must
 *          not be called from interrupt or hard real-time contexts.
 */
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
    char rxbuffer[70];
    
    int i, wlen, rc, on=1;
    int bytes_read = 0;
    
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
#if 0                    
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
#endif               
                    // First read the minimum expected bytes (18)
                    wlen = recv(client_tcp_fd, rxbuffer, 18, 0);
                    if (wlen > 0) {
                        // Check if this is a 67-byte message
                        // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                        if (wlen == 18 && rxbuffer[17] == 0x1c)
                        {
                            // Use MSG_DONTWAIT to check if more data is available without blocking
                            bytes_read = recv(client_tcp_fd, rxbuffer + wlen, 49, MSG_DONTWAIT);
                            if (bytes_read > 0)
                            {
                                wlen += bytes_read;
                            }
                        }
                        
                        // Process the message with the actual length
                        if (process_income_message(rxbuffer, wlen)) {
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


/**
 * @brief Establishes and maintains an SSL/TLS client connection to a remote
 *        input unit and exchanges control/status messages.
 *
 *        This function implements a non-blocking state machine that allows
 *        multiple relay units (clients) to communicate with a single remote
 *        input sensor (server) over a secured SSL/TLS TCP connection.
 *
 *        The function:
 *        - Initializes the OpenSSL library and client context
 *        - Creates and configures a TCP socket with keep-alive enabled
 *        - Performs a non-blocking TCP connect followed by an SSL handshake
 *        - Sends outbound messages when new data is available
 *        - Receives inbound messages and processes relay updates
 *        - Monitors receive activity to detect connection loss
 *        - Cleans up all network and SSL resources on errors or configuration changes
 *
 *        Connection progress and recovery are controlled by an internal
 *        state machine to avoid blocking the main execution loop.
 *
 * @note This function is designed to be called periodically from the main loop.
 *       It does not block indefinitely and advances the connection state
 *       incrementally on each invocation.
 *
 * @note Connection loss is detected using receive activity timeouts, and the
 *       pairing connection state is updated accordingly.
 *
 * @note SSL/TLS certificates and keys are loaded from the local filesystem.
 *
 * @warning This function performs network I/O, SSL operations, GPIO updates,
 *          and message processing, and must not be called from interrupt or
 *          hard real-time contexts.
 */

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
    char                      rxbuffer[70];
    
    int                       wlen = 0;
    int                       bytes_read = 0;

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
               	    checktime = time(NULL);
#if 0                    
                    while (true) 
                    {
                        wlen = SSL_read( ssl, rxbuffer, sizeof(rxbuffer));
                        if (wlen > 0 || (time(NULL) - checktime > 6)) 
                            break;
                        //usleep(10000); // Sleep briefly to prevent CPU overuse
                    }
                    
                    if (wlen > 0) 
                    {
      	                if (process_income_message(rxbuffer)) {
                         	 last_rx_activity_time = now_ms;
                             pairio.connection = 1;
                        }
      	                #ifdef DEBUG 
                        if (rxbuffer[0] == 0x1a) {
                            dbg_printf("\nReceived sync data! ");
                            for (int i = 0; i < wlen; i++) 
                            {
                                dbg_printf("%x ", buffer[i]);
                                if (rxbuffer[i] == 0x1c) dbg_printf("\n");
                            }
                        }
                        #endif 
                        break;    
	                }
#endif               
                    while (true) 
                    {
                        // First read the minimum expected bytes (18)
                        wlen = SSL_read((SSL*)ssl, rxbuffer, 18);
                        if (wlen > 0 || (time(NULL) - checktime > 2)) 
                            break;
                        usleep(10000); // Sleep briefly to prevent CPU overuse
                    }
                    
                    //dbg_printf("read %d data\n ", wlen);
                    if (wlen > 0)  
                    {  
                        // Check if this is a 67-byte message
                        // Criteria: we read 18 bytes AND buffer[17] is 0x1C AND there's more data pending
                        if (wlen == 18 && rxbuffer[17] == 0x1c && SSL_pending((SSL*)ssl) > 0)
                        {
                            // Read the remaining 49 bytes to complete the 67-byte message
                            bytes_read = SSL_read((SSL*)ssl, rxbuffer + wlen, 49);
                            if (bytes_read > 0)
                            {
                                wlen += bytes_read;
                            }
                        }
                        
                        // Process the message with the actual length
                        if (process_income_message(rxbuffer, wlen)) {
                            last_rx_activity_time = now_ms;
                            pairio.connection = 1;
                        }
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


/**
 * @brief Handles relay state retention behavior on pairing connection changes.
 *
 *        The function monitors the current pairing connection state and detects
 *        transitions using a cached connection status. When a connection loss
 *        is detected while pairing is enabled, all relays that are not marked
 *        for state retention are cleared.
 *
 *        For each affected relay, the function:
 *        - Turns off the corresponding relay and LED outputs
 *        - Updates the relay status field in the database
 *        - Logs a disconnection-related event when the relay state changes
 *        - Maintains a bounded event log size
 *
 *        Relays configured with retain enabled are left unchanged.
 *
 * @note Connection state changes are detected using a static cached value to
 *       avoid repeated processing while the connection remains unchanged.
 *
 * @note This function performs synchronous GPIO control and database updates
 *       and should not be called from time-critical or interrupt contexts.
 */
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

/**
 * @brief Handles an incoming control message and updates relay outputs and system state.
 *
 *        This function validates the received message frame, extracts paired
 *        input/output control values, and applies relay and LED updates based
 *        on the configured mapping table.
 *
 *        The resulting relay states are consolidated into a bitmask and compared
 *        with the previously stored state to detect changes.
 *
 *        When a state change is detected, the function:
 *        - Updates the corresponding relay status entries in the database
 *        - Records change events in the event_log table
 *        - Ensures the event_log table does not exceed its maximum size
 *
 *        Bit-level changes are efficiently identified using XOR comparison.
 *
 * @param buffer   Pointer to the received message buffer. The buffer must
 *                 contain a properly formatted frame with valid delimiters.
 * @param msg_len  Length of the received message buffer.
 *
 * @return true  if the message is valid and processed successfully
 * @return false if validation fails or a database error occurs
 *
 * @note The function assumes a fixed message structure and predefined lengths.
 *
 * @note This function performs synchronous GPIO and database operations and
 *       should not be called from time-critical or interrupt contexts.
 */
bool process_income_message(char *buffer, size_t msg_len)
{
    char       s[100]; 
    uint32_t   current_relay_status = 0x0fff;
    uint32_t   bitchanged = 0x0;
    int        pair = 0, value = 0;
    int        num_channels = 0;
    int        mapping_index = 0;
    
    MYSQL mysql;

    // Check if message length is valid
    if (msg_len != 18 && msg_len != 67) {
        dbg_printf("Unsupported message length: %d. Expected 18 or 67.\n", msg_len);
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
        num_channels = 4;  // 4 channels Input and 4 Channel Output
        
        dbg_printf("18-byte message: %d channels\n", num_channels);
    } 
    else if (msg_len == 67) {
        // For 67-byte messages, end marker is at position 66 (last byte)
        if (buffer[66] != 0x1c) {
            dbg_printf("Invalid end marker at position 66: 0x%02X, expected 0x1C\n", buffer[66]);
            return false;
        }
        num_channels = 12;  // 12 channels Input and 12 Channel Output
        
        dbg_printf("67-byte message: %d channels (buffer[17]=0x%02X is data)\n", num_channels, buffer[17]);
    }
    
    // Process channels - handling the different data layouts
    current_relay_status = 0;
    
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        mapping_index = relaycfg.mapping[i];
        
        if (mapping_index >= 0) {
            if (mapping_index < 4 ) { //channel 1 .. 4
                pair  = buffer[1 + (mapping_index * 2)] - 0x30;
                value = buffer[2 + (mapping_index * 2)] - 0x30;
            }
            else if (mapping_index < 12 ) { //channel 4 ... 12
                if (num_channels == 12) {
                    pair  = buffer[18 + (mapping_index - 4) * 2] - 0x30;
                    value = buffer[19 + (mapping_index - 4) * 2] - 0x30;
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
            gpio_set_level(gpio_led_s[i + 12], value);
            gpio_set_level(gpio_io_s[i + 12], value);
            if (value == 1)
                set_bit(&current_relay_status, i);
        }
        
    }
    
    // Update database if status has changed
    if (current_relay_status != previous_relay_status) {
        mysql_init(&mysql);  
        if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
        {
            mysql_close(&mysql);  //close mysql connection
            return false;
        }
        
        bitchanged = current_relay_status ^ previous_relay_status;
        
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
        previous_relay_status = current_relay_status;   //previous_relay_status was assigned @initapp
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

/**
 * @brief Reads pairing configuration parameters from the MySQL database and
 *        updates the global pairio structure.
 *
 *        The function retrieves pairing enable state, connection type,
 *        remote IP address, TCP port, cryptography enable flag, and alarm
 *        configuration from the `pair_io` table. NULL database fields are
 *        replaced with safe default values.
 *
 *        Before updating, the current pairio structure is backed up and
 *        compared against the newly loaded values. If any relevant field
 *        has changed, the function returns true to indicate a configuration
 *        update.
 *
 * @return true  if any pairing parameter has changed compared to the previous
 *               configuration
 * @return false if no changes were detected or if the database operation failed
 *
 * @note Establishes a local MySQL connection for the duration of the call.
 *       Database connection or query failures are handled gracefully.
 *
 * @note This function performs synchronous database access and should not be
 *       avoided in real-time or latency-sensitive execution paths.
 */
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


/**
 * @brief Reads input and output (relay) configuration parameters from the MySQL
 *        database and updates the global inputcfg and relaycfg structures.
 *
 *        For each GPIO output, the function loads email, trap, control,
 *        retain, status, mapping, name, and note fields from the `output` table.
 *        For each GPIO input, it loads email, trap, invert, pair, name,
 *        and note fields from the `input` table.
 *
 *        Missing or NULL database fields are safely converted to default values.
 *
 * @note Establishes a local MySQL connection for the duration of the call.
 *       If the database connection or a query fails, the function exits
 *       gracefully without modifying remaining entries.
 *
 * @note This function performs synchronous database access and should not be
 *       called from time-critical or real-time execution paths.
 */

void get_input_relay_cfg(void)
{
    MYSQL     mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[60];
    unsigned char i;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }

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
    static uint32_t last_input_value = 0;
    static int      last_connection_status = -1;
    static time_t   last_message_time = 0;
    static bool     is_first_time = true;
       
    uint32_t        current_input_value = 0;
    uint32_t        diff = 0;
    char            clevel = '0';
    int             ret = 0;
    
    uint64_t now_ms = get_milliseconds();
    bool connection_changed = (pairio.connection != last_connection_status);
    
    bool time_triggered = (now_ms - last_message_time >= 150);  // 100-millisecond periodic trigger

    // Read current GPIO input levels
    for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
    {
        clevel = '0';
        ret = gpio_get_level(gpio_io_s[i], &clevel);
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
                gpio_set_level(gpio_led_s[i], recent_input_status.status[i]);  // Update LED
                //recent_input_status.t[i] = now_ms;
            }
        }

        recent_input_status.currentvalue = current_input_value;
        last_input_value = current_input_value;
        last_connection_status = pairio.connection;
        last_message_time = now_ms;

        // Build the message buffer
        message_buffer[0] = 0x1A;  // Start marker

        for (int i = 0; i < 4; i++)
        {
            message_buffer[2 * i + 1] = inputcfg.pair[i] | 0x30;
            message_buffer[2 * i + 2] = recent_input_status.status[i] | 0x30;
        }
        
        for (int i=4; i<8; i++) 
        {
            message_buffer[2*i+1] =  0x30;
            message_buffer[2*i+2] =  0x30;
        }
        
        message_buffer[17] = 0x1C;  // End marker
        
        for (int i=4; i<12; i++) 
        {
            message_buffer[18+ 2*(i-4)] = inputcfg.pair[i] | 0x30;
            message_buffer[19+ 2*(i-4)] = recent_input_status.status[i] | 0x30;
        }
        
        for (int i=34; i<66; i++) 
        {
            message_buffer[i] =  0x30;
        }
        
        message_buffer[66] =  0x1C;  //message end marker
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
    
    unsigned char   isemailon = 0;
    static uint32_t lasttimevalue = 0x0fff;
    uint32_t        diff = 0;
    int             i = 0;
    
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
                snprintf(s, sizeof(s),"UPDATE `input` SET `status`=%d WHERE id=%d", recent_input_status.status[i], i); 
                mysql_query(&mysql, s);
                
                // Set status as "On" or "Off"
                strcpy(status, (recent_input_status.status[i] == 1) ? "On" : "Off");
                if (strlen(inputcfg.name[i]) != 0) 
                    strcpy(name, inputcfg.name[i]);
                else 
                    snprintf(name, sizeof(name), "Input_%d",i+1);
                
                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('%s status changed to %s');", name, status);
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
                    snprintf(body, sizeof(body), "%s status was changed to %s. \\n\\nDescription: \\n  %s\\n\\nRLH Industries Smart IO Device", name, status, inputcfg.note[i]);
                    snprintf(subject, sizeof(subject), "%s status was changed", name);
                    snprintf(s, sizeof(s), "INSERT INTO `email_content`(`email_subject`, `body`) values ('%s', '%s');", subject, body);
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
            snprintf(query, sizeof(query), "UPDATE network SET speed=%d WHERE id=%d", value, id);
            mysql_query(&mysql, query);
            prev_values[i] = value;
        } 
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
        scan_and_update_speeds();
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


  

