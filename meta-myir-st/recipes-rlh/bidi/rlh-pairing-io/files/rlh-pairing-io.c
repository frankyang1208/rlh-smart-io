#include "rlh-pairing-io.h"
// using namespace std;
// Add this near your global variables
pthread_mutex_t relay_status_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * @brief Clean up all TCP/SSL related resources and reset network state
 * 
 * This comprehensive cleanup function releases all network-related resources
 * including file descriptors, SSL contexts, and connection states. It ensures
 * proper shutdown of SSL sessions, closes all socket file descriptors, clears
 * fd_set structures, and resets the global connection state. The function is
 * essential for clean transitions between pairing configurations and error
 * recovery scenarios.
 * 
 * @param none
 * 
 * @return void
 * 
 * @note The function performs cleanup in a specific order: first clearing fd_sets,
 *       then closing file descriptors, followed by SSL resource cleanup, and finally
 *       resetting connection state. This ordering prevents resource leaks and
 *       ensures proper protocol shutdown.
 * 
 * @warning This function should only be called when network operations are
 *          quiescent to avoid race conditions with active I/O operations.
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
        ret = gpio_get_level(gpio_io_s[i + 4], &clevel);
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


/**
 * @brief Update TCP connection bitmask in database and compute overall connection status
 *
 * This function calculates which input and output channels require TCP connections
 * based on database configuration (input.pair=1 for inputs, output.control=7 AND 
 * output.mapping_protocol=1 for outputs). It then updates the tcp_bitmask field
 * in the connection_status table and recalculates the overall_bitmask by OR-ing
 * together TCP, MQTT, and DDS bitmasks.
 *
 * The function uses a static cache of the previous connection state to avoid
 * unnecessary database updates when the connection state hasn't changed.
 *
 * @param connection_state Current connection state (1=connected, 0=disconnected)
 * 
 * @return bool true if the database update was successful, false if database
 *              connection or query failed
 *
 * @pre Database connection to smart_db must be available
 * @pre inputcfg.pair[] and relaycfg.control[] arrays must be initialized
 *
 * @post The connection_status table is updated with new tcp_bitmask and overall_bitmask
 *
 * @note This function is called whenever the TCP connection state changes
 *       to ensure the database reflects current connectivity for alarm
 *       and monitoring systems.
 */
bool update_bidi_tcp_bitmask_and_overall(unsigned char connection_state)
{
    static unsigned char pre_connection_status = 0xFF;  // Initialize to different value
    uint32_t output_bits = 0;  // Bits 3-0 for outputs
    uint32_t input_bits = 0;   // Bits 7-4 for inputs
    uint32_t new_tcp_bitmask = 0;
    
    // Read current MQTT and DDS bitmasks to calculate overall_bitmask
    uint32_t current_tcp_bitmask = 0;
    uint32_t current_mqtt_bitmask = 0;
    uint32_t current_dds_bitmask = 0;
    uint32_t current_opcua_bitmask = 0;
    uint32_t overall_bitmask = 0;
    
    char update_query[512];
    
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        dbg_printf("Failed to connect to database for TCP bitmask update\n");
        mysql_close(&mysql);
        return false;
    }
    
    if (mysql_query(&mysql, "SELECT tcp_bitmask, mqtt_bitmask, dds_bitmask, opcua_bitmask FROM connection_status WHERE id = 1") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                if (row[0]) current_tcp_bitmask = (uint32_t)atoi(row[0]);
                if (row[1]) current_mqtt_bitmask = (uint32_t)atoi(row[1]);
                if (row[2]) current_dds_bitmask = (uint32_t)atoi(row[2]);
                if (row[3]) current_opcua_bitmask = (uint32_t)atoi(row[3]);
            }
            mysql_free_result(res);
        }
    }
    
    if (pairio.mode == PAIRING_LEGACY) {
        // Handle INPUT channels (bits 4-7)
        // Check input table for pair=1 (paired inputs that need connection)
        if (mysql_query(&mysql, "SELECT id FROM input WHERE pair=1 AND id BETWEEN 0 AND 3;") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res)
            {
                while ((row = mysql_fetch_row(res)))
                {
                    int input_id = row[0] ? atoi(row[0]) : -1;
                    if (input_id >= 0 && input_id < 4)  // Input channels 0-11 map to bits 0-11
                    {
                        
                        int bit_position = input_id + 4;  // Input channels start at bit 4
                        if (connection_state)
                        {
                            input_bits |= (1UL << bit_position);
                        }
                        dbg_printf("TCP INPUT channel %d (bit %d): connection=%d\n", 
                                   input_id, input_id, connection_state);
                    }
                }
                mysql_free_result(res);
            }
        }
        
        // Handle OUTPUT channels (bits 0-3)
        // Check output table for control=7 AND mapping_protocol=1 (TCP protocol mapping)
        if (mysql_query(&mysql, "SELECT id FROM output WHERE control=7 AND mapping_protocol=1 AND id BETWEEN 0 AND 3;") == 0)
        {
            res = mysql_store_result(&mysql);
            if (res)
            {
                while ((row = mysql_fetch_row(res)))
                {
                    int output_id = row[0] ? atoi(row[0]) : -1;
                    if (output_id >= 0 && output_id < 4)  // Output channels 1-3 map to bits 0-3
                    {
                        int bit_position = output_id;  // Output channels start at bit 0
                        if (connection_state)
                        {
                            output_bits |= (1UL << bit_position);
                        }
                        dbg_printf("TCP OUTPUT channel %d (bit %d): connection=%d\n", 
                                   output_id, bit_position, connection_state);
                    }
                }
                mysql_free_result(res);
            }
        }
        
        // Build new TCP bitmask (input bits | output bits )
        new_tcp_bitmask = input_bits | output_bits;
        overall_bitmask = new_tcp_bitmask | current_mqtt_bitmask | current_dds_bitmask | current_opcua_bitmask;
        snprintf(update_query, sizeof(update_query), 
                 "UPDATE connection_status SET tcp_bitmask = %u, overall_bitmask = %u WHERE id = 1",
                 new_tcp_bitmask, overall_bitmask);
        
    }
    else {
        overall_bitmask = current_tcp_bitmask | current_mqtt_bitmask | current_dds_bitmask | current_opcua_bitmask;
        snprintf(update_query, sizeof(update_query), 
                 "UPDATE connection_status SET overall_bitmask = %u WHERE id = 1", overall_bitmask);    
    }
    
    if (mysql_query(&mysql, update_query) != 0)
    {
        dbg_printf("Failed to update tcp_bitmask: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return false;
    }
    
    // dbg_printf("TCP bitmask updated: input bits 0x%02X, output bits 0x%02X, tcp_bitmask=0x%04X\n",
    //            (new_tcp_bitmask >> 4) & 0xFF, new_tcp_bitmask & 0xFF, new_tcp_bitmask);
    // dbg_printf("Overall bitmask = TCP(0x%048X) | MQTT(0x%04X) | DDS(0x%04X) = 0x%04X\n",
    //            new_tcp_bitmask, current_mqtt_bitmask, current_dds_bitmask, overall_bitmask);
    
    mysql_close(&mysql);
    
    return true;
}

/**
 * @brief Resets the TCP bitmask to zero and recalculates the overall bitmask.
 *
 * This function is typically invoked when a mode change occurs that invalidates
 * the current TCP connection status. It performs the following steps:
 *   1. Connects to the local MySQL database (smart_db).
 *   2. Reads the current MQTT, DDS, and OPCUA bitmasks from the
 *      connection_status table (row id = 1).
 *   3. Recalculates overall_bitmask as the bitwise OR of the new (zeroed)
 *      TCP bitmask and the existing MQTT, DDS, and OPCUA bitmasks.
 *   4. Persists the new tcp_bitmask and overall_bitmask back to the database.
 *
 * @note The TCP bitmask is always written as 0 by this function.
 * @note Uses a hardcoded database connection (localhost/smart_db).
 *
 * @return true  if the database update completed successfully.
 * @return false if the connection, SELECT, or UPDATE failed.
 */
void reset_tcp_bitmask_and_recalculate_overall()
{
    MYSQL mysql;
    MYSQL_RES *res = nullptr;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        dbg_printf("Failed to connect to database for TCP bitmask update\n");
        mysql_close(&mysql);
        return;
    }

    // TCP bitmask is being reset to 0
    const uint32_t new_tcp_bitmask = 0;

    // Read current MQTT, DDS, and OPCUA bitmasks to recalculate overall_bitmask
    uint32_t current_mqtt_bitmask  = 0;
    uint32_t current_dds_bitmask   = 0;
    uint32_t current_opcua_bitmask = 0;

    if (mysql_query(&mysql, "SELECT mqtt_bitmask, dds_bitmask, opcua_bitmask "
                            "FROM connection_status WHERE id = 1") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row)
            {
                if (row[0]) current_mqtt_bitmask  = static_cast<uint32_t>(atoi(row[0]));
                if (row[1]) current_dds_bitmask   = static_cast<uint32_t>(atoi(row[1]));
                if (row[2]) current_opcua_bitmask = static_cast<uint32_t>(atoi(row[2]));
            }
            mysql_free_result(res);
        }
    }

    // Recalculate overall_bitmask as OR of all protocol bitmasks
    const uint32_t overall_bitmask =
        new_tcp_bitmask | current_mqtt_bitmask | current_dds_bitmask | current_opcua_bitmask;

    // Update the database with the new tcp_bitmask and overall_bitmask
    char update_query[512];
    snprintf(update_query, sizeof(update_query),
             "UPDATE connection_status SET tcp_bitmask = %u, overall_bitmask = %u WHERE id = 1",
             new_tcp_bitmask, overall_bitmask);

    if (mysql_query(&mysql, update_query) != 0)
    {
        dbg_printf("Failed to update tcp_bitmask: %s\n", mysql_error(&mysql));
        mysql_close(&mysql);
        return;
    }

    mysql_close(&mysql);
}

/**
 * @brief Monitor connection status and trigger alarms, LED updates, and output clearing
 *
 * This comprehensive function manages the entire connection alarm system including:
 * - Reading alarm configuration from system_alarm_config table
 * - Calculating expected vs actual connection bitmasks
 * - Updating system LED based on connection health
 * - Clearing output states for disconnected channels where retain=0
 * - Triggering audible/visual alarms when connections are missing
 * - Queueing email notifications for connection issues and restoration
 * - Logging all connection state changes to event_log
 *
 * The function implements cooldown logic to prevent alarm flooding and tracks
 * connection state changes to only trigger actions when transitions occur.
 *
 * @param none
 * 
 * @return void
 *
 * @pre Database connection must be available
 * @pre inputcfg.pair[] and relaycfg.control[] arrays must be initialized
 * @pre GPIO configurations must be set up for system LED and alarm outputs
 *
 * @post System LED reflects overall connection status
 * @post Alarm GPIO is set/cleared based on missing connections
 * @post Database logs and email notifications are generated as needed
 * @post Output states are cleared for disconnected non-retained channels
 *
 * @note This function is called periodically (typically every 500ms) to monitor
 *       connection status and should not block for extended periods.
 */
#if 0 
void handle_connection_alarm(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[500];
    char body[300];
    char subject[100];
    
    unsigned char email_notification_on = 0;
    unsigned char alarm_enabled = 0;
    unsigned char monitor_tcp = 1;
    unsigned char monitor_mqtt = 1;
    unsigned char monitor_dds = 1;
    unsigned char monitor_opcua = 1;
    int alarm_cooldown_minutes = 5;
    
    static time_t last_alarm_time = 0;
    static unsigned char alarm_active = 0;
    static unsigned char previous_all_connected = 0;
    static uint32_t previous_overall_bitmask = 0;
    
    uint32_t overall_bitmask = 0;
    uint32_t expected_bitmask = 0;
    uint32_t missing_bits = 0;
    unsigned char all_connected = 0;
    
     /* ---- system_alarm_status tracking ---- */
    char triggered_protocols[256] = {0};
    int  any_protocol_triggered   = 0;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }
    
    // Step 1: Read system_alarm_config
    if (mysql_query(&mysql, "SELECT enable_alarm, monitor_tcp, monitor_mqtt, monitor_dds, monitor_opcua, email_notifications FROM system_alarm_config WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            alarm_enabled         = row[0] ? (unsigned char)atoi(row[0]) : 0;
            monitor_tcp           = row[1] ? (unsigned char)atoi(row[1]) : 0;
            monitor_mqtt          = row[2] ? (unsigned char)atoi(row[2]) : 0;
            monitor_dds           = row[3] ? (unsigned char)atoi(row[3]) : 0;
            monitor_opcua         = row[4] ? (unsigned char)atoi(row[4]) : 0;
            email_notification_on = row[5] ? (unsigned char)atoi(row[5]) : 0;
        }
        mysql_free_result(res);
    }
    
    // Step 2: Get current overall_bitmask from connection_status
    if (mysql_query(&mysql, "SELECT overall_bitmask FROM connection_status WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            overall_bitmask = row[0] ? (uint32_t)strtoul(row[0], NULL, 10) : 0;
        }
        mysql_free_result(res);
    }
    
    // Step 3: Build expected_bitmask using existing in-memory arrays (NO DB QUERY)
    // Check inputcfg.pair[] array for paired inputs
    for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
    {
        int bit_position = 0;  // Output channels start at bit 12
        if (inputcfg.pair[i] == 1)  // Paired input needs connection
        {
            if (monitor_tcp || monitor_mqtt || monitor_dds || monitor_opcua)
            {
                int bit_position = i + 4;
                expected_bitmask |= (1UL << bit_position);
                dbg_printf("Expected INPUT channel %d (bit %d) to be connected\n",
                           i, bit_position);
            }
        }
    }
    
    // Check relaycfg.control[] array for control=7 (paired outputs that need connection)
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        if (relaycfg.control[i] == 7)   // Paired output needs connection
        {
            int proto = relaycfg.mapping_protocol[i];
            int monitored =
                  (proto == 1 && monitor_tcp)
               || (proto == 2 && monitor_mqtt)
               || (proto == 3 && monitor_dds)
               || (proto == 4 && monitor_opcua);
        
            if (monitored)
            {
                expected_bitmask |= (1UL << i);
                dbg_printf("Expected OUTPUT channel %d (bit %d) to be connected\n",
                           i, i);
            }
        }
    }
    
    // Step 4: Calculate missing bits and determine if all connections are established
    missing_bits = expected_bitmask & ~overall_bitmask;
    all_connected = (missing_bits == 0);
    
    
    /* --------------------------------------------------------------
     * Step 4b: Determine which protocols have missing channels.
     *   Inputs  occupy bits 4..7  (channel i -> bit i+4)
     *   Outputs occupy bits 0..3  (channel i -> bit i)
     *
     *   A protocol is "triggered" if at least one of its channels
     *   (input or output) is in missing_bits AND that protocol is
     *   currently being monitored.
     * -------------------------------------------------------------- */
        /* --------------------------------------------------------------
     * Step 4b: Determine which protocols have missing channels.
     *
     *   Inputs  occupy bits 4..7  (channel i -> bit i+4)
     *   Outputs occupy bits 0..3  (channel i -> bit i)
     *
     *   OUTPUTS: each output channel has its own mapping protocol in
     *            relaycfg.mapping_protocol[i]:
     *                1 = TCP, 2 = MQTT, 3 = DDS, 4 = OPCUA
     *            A missing output bit only triggers the protocol that
     *            channel is mapped to, and only if that protocol is
     *            also being monitored.
     *
     *   INPUTS:  inputs do not carry per-protocol mapping in the
     *            current data model. A missing input bit triggers
     *            every monitored protocol.
     * -------------------------------------------------------------- */
    triggered_protocols[0] = '\0';
    any_protocol_triggered = 0;

    /* ---- Per-protocol "should fire" flags ---- */
    int tcp_missing   = 0;
    int mqtt_missing  = 0;
    int dds_missing   = 0;
    int opcua_missing = 0;

    /* ---- INPUTS: any missing bit in 4..7 triggers all monitored protocols ---- */
    if (missing_bits & 0x000000F0UL)
    {
        if (monitor_tcp)   tcp_missing   = 1;
        if (monitor_mqtt)  mqtt_missing  = 1;
        if (monitor_dds)   dds_missing   = 1;
        if (monitor_opcua) opcua_missing = 1;
    }

    /* ---- OUTPUTS: bit-by-bit, consult mapping_protocol[] ---- */
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        if (!(missing_bits & (1UL << i)))
            continue;

        switch (relaycfg.mapping_protocol[i])
        {
            case 1: if (monitor_tcp)   tcp_missing   = 1; break;
            case 2: if (monitor_mqtt)  mqtt_missing  = 1; break;
            case 3: if (monitor_dds)   dds_missing   = 1; break;
            case 4: if (monitor_opcua) opcua_missing = 1; break;
            default: break;  /* unmapped output, ignore */
        }
    }

    /* ---- Serialize the triggered set into a comma-separated string ---- */
    if (tcp_missing)
    {
        strncat(triggered_protocols, "TCP",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    if (mqtt_missing)
    {
        if (any_protocol_triggered)
            strncat(triggered_protocols, ",",
                    sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        strncat(triggered_protocols, "MQTT",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    if (dds_missing)
    {
        if (any_protocol_triggered)
            strncat(triggered_protocols, ",",
                    sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        strncat(triggered_protocols, "DDS",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    if (opcua_missing)
    {
        if (any_protocol_triggered)
            strncat(triggered_protocols, ",",
                    sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        strncat(triggered_protocols, "OPCUA",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    
    // Step 5: Update system LED based on connection status
    gpio_set_level(gpio_sysled_s[0], all_connected);
    
    // Step 6: Handle output state clearing when disconnected
    // Check which output channels are newly disconnected (were connected, now disconnected)
    for (int i = 0; i < 4; i++)
    {
        int output_id = i;  // Convert bit position to output index (0 - 3)
        
        // Check if this output channel is currently missing (disconnected)
        if (missing_bits & (1UL << i))
        {
            // Check if this output was previously connected
            if (previous_overall_bitmask & (1UL << i))
            {
                // This output just got disconnected
                dbg_printf("Output channel %d disconnected\n", output_id + 1);
                
                // Check relaycfg.retain array for this output
                if (relaycfg.retain[output_id] == 0)
                {
                    // Clear the output state
                    char update_query[300];
                    snprintf(update_query, sizeof(update_query),
                             "UPDATE output SET status = 0 WHERE id = %d;", output_id + 1);
                    
                    if (mysql_query(&mysql, update_query) == 0)
                    {
                        dbg_printf("Output channel %d: retain=0 - State cleared\n", output_id + 1);
                        
                        // Update in-memory output status and GPIOs
                        gpio_set_level(gpio_led_s[output_id + 4], 0);
                        gpio_set_level(gpio_io_s[output_id + 4], 0);
                        
                        pthread_mutex_lock(&relay_status_mutex);  // Assume you have a mutex for relay status
                        if (is_set(previous_relay_status, output_id)) {
                            clear_bit(&previous_relay_status, output_id);
                        }
                        pthread_mutex_unlock(&relay_status_mutex);
                    
                        // Log the action
                        snprintf(s, sizeof(s), 
                                 "INSERT INTO `event_log`(`log_text`) VALUES('Output %d disconnected (retain=0) - State cleared');",
                                 output_id + 1);
                        mysql_query(&mysql, s);
                        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                    }
                    else
                    {
                        dbg_printf("Failed to clear output %d state\n", output_id + 1);
                    }
                }
                else
                {
                    dbg_printf("Output channel %d: retain=1 - State preserved\n", output_id + 1);
                    
                    // Log retain=1 case
                    snprintf(s, sizeof(s), 
                             "INSERT INTO `event_log`(`log_text`) VALUES('Output %d disconnected (retain=1) - State preserved');",
                             output_id + 1);
                    mysql_query(&mysql, s);
                    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                }
            }
        }
    }
    
    // Also handle inputs disconnection logging
    for (int i = 4; i < 8; i++)
    {
        if (missing_bits & (1UL << i))
        {
            if (previous_overall_bitmask & (1UL << i))
            {
                dbg_printf("Input channel %d disconnected\n", i - 3 );
                snprintf(s, sizeof(s), 
                         "INSERT INTO `event_log`(`log_text`) VALUES('Input %d disconnected');",
                         i - 3);
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            }
        }
    }
    
    // Step 7: Check if connection status changed (for logging and alarm trigger)
    if (previous_all_connected != all_connected)
    {
        previous_all_connected = all_connected;
        
        if (all_connected)
        {
            dbg_printf("All connections established! System Link LED ON\n");
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections established, and System Link LED ON');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
        }
        else
        {
            dbg_printf("Some connections missing! System LED OFF (Expected: 0x%08X, Overall: 0x%08X, Missing: 0x%08X)\n",
                       expected_bitmask, overall_bitmask, missing_bits);
        }
    }
    
    // Step 8: Handle alarm based on missing bits
    int has_connection_issue = (missing_bits != 0);

    if (has_connection_issue)
    {
        if (alarm_enabled)
        {
            time_t current_time = time(NULL);
            
            if (alarm_active == 0)
            {
                gpio_set_level(gpio_alarm_s[0], 1);
                alarm_active = 1;
                last_alarm_time = current_time;

                dbg_printf("Connection issue detected - Alarm triggered\n");

                /* ---------- Update system_alarm_status (trigger) ---------- */
                char status_q[600];
                snprintf(status_q, sizeof(status_q),
                         "UPDATE system_alarm_status "
                         "SET alarm_active = 1, "
                         "    triggered_protocols = '%s', "
                         "    last_trigger_time = NOW(), "
                         "    last_notification_time = NOW() "
                         "WHERE id = 1;",
                         triggered_protocols[0] ? triggered_protocols : "UNKNOWN");
                if (mysql_query(&mysql, status_q) != 0)
                {
                    dbg_printf("Failed to update system_alarm_status (trigger): %s\n",
                               mysql_error(&mysql));
                }

                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Connection issue detected: Missing connections');");
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");

                if (email_notification_on)
                {
                    bool g_email;
                    if (mysql_query(&mysql, "SELECT email FROM email_cnf WHERE email = 1 LIMIT 1;") == 0)
                    {
                        g_email = true;
                    }
                    else
                    {
                        g_email = false;
                    }

                    if (g_email)
                    {
                        // Build missing details in comma-separated format
                        char missing_details[1024] = {0};
                        char temp[64];
                        int first = 1;

                        // Collect and format missing inputs
                        int has_inputs = 0;
                        for (int i = 0; i < 4; i++)
                        {
                            if (missing_bits & (1UL << (i + 4)))
                            {
                                if (!has_inputs)
                                {
                                    snprintf(missing_details, sizeof(missing_details), "Input ");
                                    has_inputs = 1;
                                }
                                else
                                {
                                    strncat(missing_details, ", ", sizeof(missing_details) - strlen(missing_details) - 1);
                                }
                                snprintf(temp, sizeof(temp), "%d", i + 1);
                                strncat(missing_details, temp, sizeof(missing_details) - strlen(missing_details) - 1);
                            }
                        }
                        if (has_inputs)
                        {
                            strncat(missing_details, "\n", sizeof(missing_details) - strlen(missing_details) - 1);
                        }

                        // Collect and format missing outputs
                        int has_outputs = 0;
                        for (int i = 0; i < 4; i++)
                        {
                            if (missing_bits & (1UL << i))
                            {
                                if (!has_outputs)
                                {
                                    strncat(missing_details, "Output ", sizeof(missing_details) - strlen(missing_details) - 1);
                                    has_outputs = 1;
                                }
                                else
                                {
                                    strncat(missing_details, ", ", sizeof(missing_details) - strlen(missing_details) - 1);
                                }
                                snprintf(temp, sizeof(temp), "%d", i);
                                strncat(missing_details, temp, sizeof(missing_details) - strlen(missing_details) - 1);
                            }
                        }
                        if (has_outputs)
                        {
                            strncat(missing_details, "\n", sizeof(missing_details) - strlen(missing_details) - 1);
                        }

                        // If no specific channels found
                        if (!has_inputs && !has_outputs)
                        {
                            snprintf(missing_details, sizeof(missing_details), "Unknown channels\n");
                        }

                        snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                        mysql_query(&mysql, s);
                        MYSQL_RES *result = mysql_store_result(&mysql);
                        if (result)
                        {
                            row = mysql_fetch_row(result);
                            int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                            mysql_free_result(result);

                            if (row_count >= 30) {
                                snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                                mysql_query(&mysql, s);
                            }

                            snprintf(subject, sizeof(subject), "Connection Issue Detected");
                            snprintf(body, sizeof(body),
                                     "Connection issues detected on the following channels:\n\n%s\n"
                                     "Please check the network connection for these channels.\n\n"
                                     "RLH Industries Smart Bidi Device",
                                      missing_details);

                            snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                            mysql_query(&mysql, s);
                            dbg_printf("Email notification queued for connection issue\n");
                        }
                    }
                }
            }
            else if (alarm_active == 1)  // alarm_active == 1
            {
                /* Refresh triggered_protocols if the set has changed.
                 * last_trigger_time / last_notification_time are NOT touched here. */
                char status_q[600];
                snprintf(status_q, sizeof(status_q),
                         "UPDATE system_alarm_status "
                         "SET alarm_active = 1, "
                         "    triggered_protocols = '%s' "
                         "WHERE id = 1;",
                         triggered_protocols[0] ? triggered_protocols : "UNKNOWN");
                if (mysql_query(&mysql, status_q) != 0)
                    dbg_printf("Failed to refresh system_alarm_status: %s\n",
                               mysql_error(&mysql));
            }
        }
    }
    else
    {
        if (alarm_active)
        {
            gpio_set_level(gpio_alarm_s[0], 0);
            alarm_active = 0;
            last_alarm_time = 0;
            dbg_printf("All connections restored - Alarm cleared\n");

            /* ---------- Update system_alarm_status (clear) ---------- */
            char status_q[400];
            snprintf(status_q, sizeof(status_q),
                     "UPDATE system_alarm_status "
                     "SET alarm_active = 0, "
                     "    triggered_protocols = '', "
                     "    last_clear_time = NOW(), "
                     "    last_notification_time = NOW() "
                     "WHERE id = 1;");
            if (mysql_query(&mysql, status_q) != 0)
            {
                dbg_printf("Failed to update system_alarm_status (clear): %s\n",
                           mysql_error(&mysql));
            }

            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections restored - Alarm cleared');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");

            if (email_notification_on)
            {
                snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                if (result)
                {
                    row = mysql_fetch_row(result);
                    int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                    mysql_free_result(result);

                    if (row_count >= 20) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                        mysql_query(&mysql, s);
                    }

                    snprintf(subject, sizeof(subject), "All Connections Restored");
                    snprintf(body, sizeof(body),
                             "All connections have been restored.\n\nRLH Industries Smart Bidi Device");
                    snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                    mysql_query(&mysql, s);
                    dbg_printf("Email notification queued for connection restoration\n");
                }
            }
        }
        else
        {
            /* Local static says "no alarm", but the DB row might still say
             * alarm_active = 1 (e.g. after a process restart, or if another
             * writer set it).  Repair it. */
            char status_q[400];
            snprintf(status_q, sizeof(status_q),
                     "UPDATE system_alarm_status "
                     "SET alarm_active = 0, "
                     "    triggered_protocols = '', "
                     "    last_clear_time = NOW() "
                     "WHERE id = 1 "
                     "  AND alarm_active = 1;");
            if (mysql_query(&mysql, status_q) != 0)
            {
                dbg_printf("Failed to sync system_alarm_status (clear): %s\n",
                           mysql_error(&mysql));
            }
        }
    }

    // Store current bitmask for next iteration
    previous_overall_bitmask = overall_bitmask;

    // Clean up
    mysql_next_result(&mysql);
    mysql_close(&mysql);

    dbg_printf("Connection status: expected=0x%08X, overall=0x%08X, missing=0x%08X, all_connected=%d\n",
               expected_bitmask, overall_bitmask, missing_bits, all_connected);
}
#endif

void handle_connection_alarm(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    char s[500];
    char body[300];
    char subject[100];
    
    unsigned char email_notification_on = 0;
    unsigned char alarm_enabled = 0;
    unsigned char monitor_tcp = 1;
    unsigned char monitor_mqtt = 1;
    unsigned char monitor_dds = 1;
    unsigned char monitor_opcua = 1;
    int alarm_cooldown_minutes = 5;
    
    static time_t last_alarm_time = 0;
    static unsigned char alarm_active = 0;
    static unsigned char previous_all_connected = 0;
    static uint32_t previous_overall_bitmask = 0;
    
    uint32_t overall_bitmask = 0;
    uint32_t expected_bitmask = 0;
    uint32_t missing_bits = 0;
    unsigned char all_connected = 0;
    
     /* ---- system_alarm_status tracking ---- */
    char triggered_protocols[256] = {0};
    int  any_protocol_triggered   = 0;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
        return;
    }
    
    // Step 1: Read system_alarm_config
    if (mysql_query(&mysql, "SELECT enable_alarm, monitor_tcp, monitor_mqtt, monitor_dds, monitor_opcua, email_notifications FROM system_alarm_config WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            alarm_enabled         = row[0] ? (unsigned char)atoi(row[0]) : 0;
            monitor_tcp           = row[1] ? (unsigned char)atoi(row[1]) : 0;
            monitor_mqtt          = row[2] ? (unsigned char)atoi(row[2]) : 0;
            monitor_dds           = row[3] ? (unsigned char)atoi(row[3]) : 0;
            monitor_opcua         = row[4] ? (unsigned char)atoi(row[4]) : 0;
            email_notification_on = row[5] ? (unsigned char)atoi(row[5]) : 0;
        }
        mysql_free_result(res);
    }
    
    // Step 2: Get current overall_bitmask from connection_status
    if (mysql_query(&mysql, "SELECT overall_bitmask FROM connection_status WHERE id = 1;") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res && (row = mysql_fetch_row(res)))
        {
            overall_bitmask = row[0] ? (uint32_t)strtoul(row[0], NULL, 10) : 0;
        }
        mysql_free_result(res);
    }
    
    // Step 3: Build expected_bitmask using existing in-memory arrays (NO DB QUERY)
    //         Only channels whose protocol is currently monitored are included.
    // Check inputcfg.pair[] array for paired inputs
    for (int i = 0; i < GPIO_MAXNUM_INPUT; i++)
    {
        if (inputcfg.pair[i] == 1)  // Paired input needs connection
        {
            // Inputs do not carry a per-protocol mapping in the current data
            // model; a paired input is expected whenever ANY protocol is monitored.
            if (monitor_tcp || monitor_mqtt || monitor_dds || monitor_opcua)
            {
                int bit_position = i + 4;  // Inputs occupy bits 4..7
                expected_bitmask |= (1UL << bit_position);
                dbg_printf("Expected INPUT channel %d (bit %d) to be connected\n",
                           i, bit_position);
            }
        }
    }
    
    // Check relaycfg.control[] array for control=7 (paired outputs that need connection)
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        if (relaycfg.control[i] == 7)  // control=7 means paired output needs connection
        {
            // Outputs carry a per-protocol mapping; include only if that
            // protocol is currently monitored.
            int proto = relaycfg.mapping_protocol[i];
            int monitored =
                  (proto == 1 && monitor_tcp)
               || (proto == 2 && monitor_mqtt)
               || (proto == 3 && monitor_dds)
               || (proto == 4 && monitor_opcua);

            if (monitored)
            {
                expected_bitmask |= (1UL << i);
                dbg_printf("Expected OUTPUT channel %d (bit %d) to be connected\n",
                           i, i);
            }
        }
    }
    
    // Step 4: Calculate missing bits and determine if all connections are established
    missing_bits = expected_bitmask & ~overall_bitmask;
    all_connected = (missing_bits == 0);
    
    /* --------------------------------------------------------------
     * Step 4b: Determine which protocols have missing channels.
     *
     *   Inputs  occupy bits 4..7  (channel i -> bit i+4)
     *   Outputs occupy bits 0..3  (channel i -> bit i)
     *
     *   OUTPUTS: each output channel has its own mapping protocol in
     *            relaycfg.mapping_protocol[i]:
     *                1 = TCP, 2 = MQTT, 3 = DDS, 4 = OPCUA
     *            A missing output bit only triggers the protocol that
     *            channel is mapped to, and only if that protocol is
     *            also being monitored.
     *
     *   INPUTS:  inputs do not carry per-protocol mapping in the
     *            current data model. A missing input bit triggers
     *            every monitored protocol.
     * -------------------------------------------------------------- */
    triggered_protocols[0] = '\0';
    any_protocol_triggered = 0;

    /* ---- Per-protocol "should fire" flags ---- */
    int tcp_missing   = 0;
    int mqtt_missing  = 0;
    int dds_missing   = 0;
    int opcua_missing = 0;

    /* ---- INPUTS: any missing bit in 4..7 triggers all monitored protocols ---- */
    if (missing_bits & 0x000000F0UL)
    {
        if (monitor_tcp)   tcp_missing   = 1;
        if (monitor_mqtt)  mqtt_missing  = 1;
        if (monitor_dds)   dds_missing   = 1;
        if (monitor_opcua) opcua_missing = 1;
    }

    /* ---- OUTPUTS: bit-by-bit, consult mapping_protocol[] ---- */
    for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++)
    {
        if (!(missing_bits & (1UL << i)))
            continue;

        switch (relaycfg.mapping_protocol[i])
        {
            case 1: if (monitor_tcp)   tcp_missing   = 1; break;
            case 2: if (monitor_mqtt)  mqtt_missing  = 1; break;
            case 3: if (monitor_dds)   dds_missing   = 1; break;
            case 4: if (monitor_opcua) opcua_missing = 1; break;
            default: break;  /* unmapped output, ignore */
        }
    }

    /* ---- Serialize the triggered set into a comma-separated string ---- */
    if (tcp_missing)
    {
        strncat(triggered_protocols, "TCP",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    if (mqtt_missing)
    {
        if (any_protocol_triggered)
            strncat(triggered_protocols, ",",
                    sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        strncat(triggered_protocols, "MQTT",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    if (dds_missing)
    {
        if (any_protocol_triggered)
            strncat(triggered_protocols, ",",
                    sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        strncat(triggered_protocols, "DDS",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    if (opcua_missing)
    {
        if (any_protocol_triggered)
            strncat(triggered_protocols, ",",
                    sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        strncat(triggered_protocols, "OPCUA",
                sizeof(triggered_protocols) - strlen(triggered_protocols) - 1);
        any_protocol_triggered = 1;
    }
    
    // Step 5: Update system LED based on connection status
    gpio_set_level(gpio_sysled_s[0], all_connected);
    
    // Step 6: Handle output state clearing when disconnected
    // Check which output channels are newly disconnected (were connected, now disconnected)
    for (int i = 0; i < 4; i++)
    {
        int output_id = i;  // Convert bit position to output index (0 - 3)
        
        // Check if this output channel is currently missing (disconnected)
        if (missing_bits & (1UL << i))
        {
            // Check if this output was previously connected
            if (previous_overall_bitmask & (1UL << i))
            {
                // This output just got disconnected
                dbg_printf("Output channel %d disconnected\n", output_id + 1);
                
                // Check relaycfg.retain array for this output
                if (relaycfg.retain[output_id] == 0)
                {
                    // Clear the output state
                    char update_query[300];
                    snprintf(update_query, sizeof(update_query),
                             "UPDATE output SET status = 0 WHERE id = %d;", output_id + 1);
                    
                    if (mysql_query(&mysql, update_query) == 0)
                    {
                        dbg_printf("Output channel %d: retain=0 - State cleared\n", output_id + 1);
                        
                        // Update in-memory output status and GPIOs
                        gpio_set_level(gpio_led_s[output_id + 4], 0);
                        gpio_set_level(gpio_io_s[output_id + 4], 0);
                        
                        pthread_mutex_lock(&relay_status_mutex);
                        if (is_set(previous_relay_status, output_id)) {
                            clear_bit(&previous_relay_status, output_id);
                        }
                        pthread_mutex_unlock(&relay_status_mutex);
                    
                        // Log the action
                        snprintf(s, sizeof(s), 
                                 "INSERT INTO `event_log`(`log_text`) VALUES('Output %d disconnected (retain=0) - State cleared');",
                                 output_id + 1);
                        mysql_query(&mysql, s);
                        mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                    }
                    else
                    {
                        dbg_printf("Failed to clear output %d state\n", output_id + 1);
                    }
                }
                else
                {
                    dbg_printf("Output channel %d: retain=1 - State preserved\n", output_id + 1);
                    
                    // Log retain=1 case
                    snprintf(s, sizeof(s), 
                             "INSERT INTO `event_log`(`log_text`) VALUES('Output %d disconnected (retain=1) - State preserved');",
                             output_id + 1);
                    mysql_query(&mysql, s);
                    mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                }
            }
        }
    }
    
    // Also handle inputs disconnection logging
    for (int i = 4; i < 8; i++)
    {
        if (missing_bits & (1UL << i))
        {
            if (previous_overall_bitmask & (1UL << i))
            {
                dbg_printf("Input channel %d disconnected\n", i - 3 );
                snprintf(s, sizeof(s), 
                         "INSERT INTO `event_log`(`log_text`) VALUES('Input %d disconnected');",
                         i - 3);
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
            }
        }
    }
    
    // Step 7: Check if connection status changed (for logging and alarm trigger)
    if (previous_all_connected != all_connected)
    {
        previous_all_connected = all_connected;
        
        if (all_connected)
        {
            dbg_printf("All connections established! System Link LED ON\n");
            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections established, and System Link LED ON');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
        }
        else
        {
            dbg_printf("Some connections missing! System LED OFF (Expected: 0x%08X, Overall: 0x%08X, Missing: 0x%08X)\n",
                       expected_bitmask, overall_bitmask, missing_bits);
        }
    }
    
    // Step 8: Handle alarm based on missing bits
    int has_connection_issue = (missing_bits != 0);

    if (has_connection_issue)
    {
        if (alarm_enabled)
        {
            time_t current_time = time(NULL);
            
            if (alarm_active == 0)
            {
                gpio_set_level(gpio_alarm_s[0], 1);  //set physical alarm on
                alarm_active = 1;
                last_alarm_time = current_time;

                dbg_printf("Connection issue detected - Alarm triggered\n");

                /* ---------- Update system_alarm_status (trigger) ---------- */
                char status_q[600];
                snprintf(status_q, sizeof(status_q),
                         "UPDATE system_alarm_status "
                         "SET alarm_active = 1, "
                         "    triggered_protocols = '%s', "
                         "    last_trigger_time = NOW(), "
                         "    last_notification_time = NOW() "
                         "WHERE id = 1;",
                         triggered_protocols[0] ? triggered_protocols : "UNKNOWN");
                if (mysql_query(&mysql, status_q) != 0)
                {
                    dbg_printf("Failed to update system_alarm_status (trigger): %s\n",
                               mysql_error(&mysql));
                }

                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Connection issue detected: Missing connections');");
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");

                if (email_notification_on)
                {
                    bool g_email;
                    if (mysql_query(&mysql, "SELECT email FROM email_cnf WHERE email = 1 LIMIT 1;") == 0)
                    {
                        g_email = true;
                    }
                    else
                    {
                        g_email = false;
                    }

                    if (g_email)
                    {
                        // Build missing details in comma-separated format
                        char missing_details[1024] = {0};
                        char temp[64];
                        int first = 1;

                        // Collect and format missing inputs
                        int has_inputs = 0;
                        for (int i = 0; i < 4; i++)
                        {
                            if (missing_bits & (1UL << (i + 4)))
                            {
                                if (!has_inputs)
                                {
                                    snprintf(missing_details, sizeof(missing_details), "Input ");
                                    has_inputs = 1;
                                }
                                else
                                {
                                    strncat(missing_details, ", ", sizeof(missing_details) - strlen(missing_details) - 1);
                                }
                                snprintf(temp, sizeof(temp), "%d", i + 1);
                                strncat(missing_details, temp, sizeof(missing_details) - strlen(missing_details) - 1);
                            }
                        }
                        if (has_inputs)
                        {
                            strncat(missing_details, "\n", sizeof(missing_details) - strlen(missing_details) - 1);
                        }

                        // Collect and format missing outputs.
                        // Only report outputs whose protocol is actually monitored;
                        // otherwise they are ignored and should not appear in the email.
                        int has_outputs = 0;
                        for (int i = 0; i < 4; i++)
                        {
                            if (missing_bits & (1UL << i))
                            {
                                int proto = relaycfg.mapping_protocol[i];
                                int monitored =
                                      (proto == 1 && monitor_tcp)
                                   || (proto == 2 && monitor_mqtt)
                                   || (proto == 3 && monitor_dds)
                                   || (proto == 4 && monitor_opcua);

                                if (!monitored)
                                    continue;  // disabled protocol -> ignore

                                if (!has_outputs)
                                {
                                    strncat(missing_details, "Output ", sizeof(missing_details) - strlen(missing_details) - 1);
                                    has_outputs = 1;
                                }
                                else
                                {
                                    strncat(missing_details, ", ", sizeof(missing_details) - strlen(missing_details) - 1);
                                }
                                snprintf(temp, sizeof(temp), "%d", i);
                                strncat(missing_details, temp, sizeof(missing_details) - strlen(missing_details) - 1);
                            }
                        }
                        if (has_outputs)
                        {
                            strncat(missing_details, "\n", sizeof(missing_details) - strlen(missing_details) - 1);
                        }

                        // If no specific channels found
                        if (!has_inputs && !has_outputs)
                        {
                            snprintf(missing_details, sizeof(missing_details), "Unknown channels\n");
                        }

                        snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                        mysql_query(&mysql, s);
                        MYSQL_RES *result = mysql_store_result(&mysql);
                        if (result)
                        {
                            row = mysql_fetch_row(result);
                            int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                            mysql_free_result(result);

                            if (row_count >= 30) {
                                snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 29);
                                mysql_query(&mysql, s);
                            }

                            snprintf(subject, sizeof(subject), "Connection Issue Detected");
                            snprintf(body, sizeof(body),
                                     "Connection issues detected on the following channels:\n\n%s\n"
                                     "Please check the network connection for these channels.\n\n"
                                     "RLH Industries Smart Bidi Device",
                                      missing_details);

                            snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                            mysql_query(&mysql, s);
                            dbg_printf("Email notification queued for connection issue\n");
                        }
                    }
                }
            }
            else if (alarm_active == 1)
            {
                /* Refresh triggered_protocols if the set has changed.
                 * last_trigger_time / last_notification_time are NOT touched here. */
                char status_q[600];
                snprintf(status_q, sizeof(status_q),
                         "UPDATE system_alarm_status "
                         "SET triggered_protocols = '%s' "
                         "WHERE id = 1 "
                         "  AND triggered_protocols <> '%s';",
                         triggered_protocols[0] ? triggered_protocols : "",
                         triggered_protocols[0] ? triggered_protocols : "");
                if (mysql_query(&mysql, status_q) != 0)
                    dbg_printf("Failed to refresh system_alarm_status: %s\n",
                               mysql_error(&mysql));
            }
        }
        else {
            if (alarm_active == 1) {
                gpio_set_level(gpio_alarm_s[0], 0);  //clear physical alarm
                alarm_active = 0;
                last_alarm_time = 0;
                dbg_printf("All connections restored - Alarm cleared\n");
                
                /* ---------- Update system_alarm_status (clear) ---------- */
                char status_q[400];
                snprintf(status_q, sizeof(status_q),
                         "UPDATE system_alarm_status "
                         "SET alarm_active = 0, "
                         "    triggered_protocols = '', "
                         "    last_clear_time = NOW(), "
                         "    last_notification_time = NOW() "
                         "WHERE id = 1;");
                if (mysql_query(&mysql, status_q) != 0)
                {
                    dbg_printf("Failed to update system_alarm_status (clear): %s\n",
                               mysql_error(&mysql));
                }
                
                snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('Disabled Connection Failure Alarm - Alarm cleared');");
                mysql_query(&mysql, s);
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");
                
                if (email_notification_on)
                {
                    snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                    mysql_query(&mysql, s);
                    MYSQL_RES *result = mysql_store_result(&mysql);
                    if (result)
                    {
                        row = mysql_fetch_row(result);
                        int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                        mysql_free_result(result);
                
                        if (row_count >= 20) {
                            snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                            mysql_query(&mysql, s);
                        }
                
                        snprintf(subject, sizeof(subject), "Alarm cleared");
                        snprintf(body, sizeof(body),
                                 "Disabled Connection Failure Alarm - Alarm cleared.\n\nRLH Industries Smart Bidi Device");
                        snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                        mysql_query(&mysql, s);
                        dbg_printf("Email notification queued for connection restoration\n");
                    }
                } 
            }
        }
    }
    else
    {
        if (alarm_active)
        {
            gpio_set_level(gpio_alarm_s[0], 0);  //clear physical alarm
            alarm_active = 0;
            last_alarm_time = 0;
            dbg_printf("All connections restored - Alarm cleared\n");

            /* ---------- Update system_alarm_status (clear) ---------- */
            char status_q[400];
            snprintf(status_q, sizeof(status_q),
                     "UPDATE system_alarm_status "
                     "SET alarm_active = 0, "
                     "    triggered_protocols = '', "
                     "    last_clear_time = NOW(), "
                     "    last_notification_time = NOW() "
                     "WHERE id = 1;");
            if (mysql_query(&mysql, status_q) != 0)
            {
                dbg_printf("Failed to update system_alarm_status (clear): %s\n",
                           mysql_error(&mysql));
            }

            snprintf(s, sizeof(s), "INSERT INTO `event_log`(`log_text`) VALUES('All connections restored - Alarm cleared');");
            mysql_query(&mysql, s);
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");

            if (email_notification_on)
            {
                snprintf(s, sizeof(s), "SELECT COUNT(*) FROM email_content;");
                mysql_query(&mysql, s);
                MYSQL_RES *result = mysql_store_result(&mysql);
                if (result)
                {
                    row = mysql_fetch_row(result);
                    int row_count = (row && row[0]) ? atoi(row[0]) : 0;
                    mysql_free_result(result);

                    if (row_count >= 20) {
                        snprintf(s, sizeof(s), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                        mysql_query(&mysql, s);
                    }

                    snprintf(subject, sizeof(subject), "All Connections Restored");
                    snprintf(body, sizeof(body),
                             "All connections have been restored.\n\nRLH Industries Smart Bidi Device");
                    snprintf(s, sizeof(s), "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);
                    mysql_query(&mysql, s);
                    dbg_printf("Email notification queued for connection restoration\n");
                }
            }
        }
    }

    // Store current bitmask for next iteration
    previous_overall_bitmask = overall_bitmask;

    // Clean up
    mysql_next_result(&mysql);
    mysql_close(&mysql);

    dbg_printf("Connection status: expected=0x%08X, overall=0x%08X, missing=0x%08X, all_connected=%d\n",
               expected_bitmask, overall_bitmask, missing_bits, all_connected);
}

/**
 * @brief Master function for connection monitoring, alarm handling, and logging
 *
 * This function serves as the primary entry point for all connection-related
 * monitoring and response actions. It coordinates the update of TCP bitmasks
 * and the handling of connection alarms, emails, and logging. The function
 * ensures that the connection status in the database stays synchronized with
 * actual hardware/network conditions and that appropriate alerts are generated
 * when issues are detected.
 *
 * @param none
 * 
 * @return void
 *
 * @pre Database connection must be available
 * @pre Network configuration must be initialized
 *
 * @post TCP bitmask in connection_status table is updated
 * @post Connection alarms, emails, and logs are processed
 *
 * @note This is a wrapper function that calls update_bidi_tcp_bitmask_and_overall()
 *       followed by handle_connection_alarm() to provide a complete connection
 *       monitoring solution in a single call.
 */
void alarm_log_email_retain_connection(void)
{
    // Update TCP bitmask and overall_bitmask first
    update_bidi_tcp_bitmask_and_overall(pairio.connection);
    
    // Handle all alarm-related functions (LED, GPIO alarm, email, logging)
    handle_connection_alarm();
}


//******************************************************************************
/**
 * @brief Store relay status changes as email notifications in the database.
 *
 * This comprehensive function monitors the current relay output status and
 * compares it with the previous state. When any relay status has changed:
 * 1. It checks if email notifications are enabled globally in the `email_cnf` table.
 * 2. For each relay that changed state and is configured for email notifications:
 *    - Constructs an email subject and body using relay name and description.
 *    - Inserts the notification into the `email_content` table for later processing.
 *    - Maintains a FIFO queue by ensuring only the latest 100 notifications are kept.
 * 3. Updates the in-memory previous relay status for the next comparison.
 *
 * The function handles both ON->OFF and OFF->ON transitions and creates
 * appropriate status text ("On" or "Off") in the notification.
 *
 * @pre `previous_relay_status` and `relaycfg` must be initialized.
 * @post Relay status changes are logged to the database for email notifications.
 *
 * @param None
 * @return None
 *
 * @remarks
 * - Connects to the MySQL database "smart_db" as root user with password "rlh@admin".
 * - Limits the number of email notification entries to 100 to avoid database overflow.
 * - Uses global structures `previous_relay_status` and `relaycfg`.
 * - Skips database operations if no status changes are detected.
 * 
 * @note This function is typically called from a periodic thread (e.g., every 500ms)
 *       to capture and report relay state changes in near real-time.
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
    
    // if (pairio.mode != PAIRING_LEGACY)
    //      return;
    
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
 * @brief Initialize the application, configure GPIOs, and synchronize with database
 *
 * This comprehensive initialization function performs system startup tasks
 * in a specific sequence:
 * 1. Retrieves pairing and input/output configuration from database
 * 2. Reads current output states from MySQL
 * 3. Aligns hardware GPIO outputs with database states (forcing OFF for undefined controls)
 * 4. Reads all input GPIO levels, applies inversion logic, and updates database
 * 5. Initializes connection status, clears alarms, and turns off system LED
 *
 * Critical safety feature: Any output with control value not explicitly 1 (ON)
 * is forced to OFF state, ensuring predictable startup behavior.
 *
 * @pre MySQL server must be running locally with root access
 * @pre GPIO sysfs interfaces must be available
 * @pre Global arrays gpio_io_s, gpio_led_s, gpio_alarm_s, gpio_sysled_s must be defined
 *
 * @post All GPIO outputs are in known states matching database
 * @post Input statuses are read and stored in recent_input_status structure
 * @post Database input status fields are updated to current hardware state
 * @post System LED and alarm are turned off
 *
 * @param None
 * @return None
 *
 * @remarks
 * - Assumes MySQL server is running locally with user "root" and password "rlh@admin".
 * - Uses global structures `pairio`, `inputcfg`, `recent_input_status`, and `previous_relay_status`.
 * - Hardware control is done via `gpio_set_level` and `gpio_get_level`.
 * - The function is intended to be called once at program startup before the main loop.
 *
 * @note If database connection fails, initialization will abort early without
 *       fully configuring outputs, which may leave hardware in uncertain states.
 *       Ensure database is available before calling this function.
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
    if (mysql_query(&mysql, "SELECT control, id FROM output WHERE id BETWEEN 0 AND 3;") == 0)
    {
        res = mysql_store_result(&mysql);
        i = 0;

        dbg_printf("DEBUG: Fetching output control values from database\n");
        
        while ((row = mysql_fetch_row(res)) && i < 4)
        {
            int control = (row[0] ? atoi(row[0]) : 0);
            int id = (row[1] ? atoi(row[1]) : i);
            
            char sql_update[128];
            
            dbg_printf("DEBUG: Relay[%d] (id=%d) control=%d\n", i, id, control);

            /* Simplified control logic:
             * control == 0 -> OFF
             * control == 1 -> ON  
             * control == other -> OFF
             */
            if (control == 1)  // ON
            {
                dbg_printf("DEBUG: Relay[%d] - Setting ON (control=1)\n", i);
                
                /* Update DB: status = 1 */
                snprintf(sql_update, sizeof(sql_update),
                         "UPDATE output SET status = 1 WHERE id = %d;", id);
                if (mysql_query(&mysql, sql_update) != 0) {
                    dbg_printf("ERROR: Failed to update status for relay %d: %s\n", i, mysql_error(&mysql));
                }
                
                /* Hardware ON */
                gpio_set_level(gpio_led_s[i + 4], 1);
                gpio_set_level(gpio_io_s[i + 4], 1);
                //set_bit(&relay_currentvalue, i);
                //dbg_printf("DEBUG: Relay[%d] - Hardware set to ON, bit %d set in relay_currentvalue\n", i, i);
                
                set_bit(&relay_currentvalue, i);
                dbg_printf("DEBUG: Relay[%d] - Hardware set to ON, bit %d set in relay_currentvalue\n", i, i);
            }
            else  // OFF (control == 0 or any other value)
            {
                dbg_printf("DEBUG: Relay[%d] - Setting OFF (control=%d)\n", i, control);
                /* Update DB: status = 0 */
                snprintf(sql_update, sizeof(sql_update),
                         "UPDATE output SET status = 0 WHERE id = %d;", id);
                if (mysql_query(&mysql, sql_update) != 0) {
                    dbg_printf("ERROR: Failed to update status for relay %d: %s\n", i, mysql_error(&mysql));
                }
                
                /* Hardware OFF */
                // clear_bit(&relay_currentvalue, i);
                gpio_set_level(gpio_led_s[i+4], 0);
                gpio_set_level(gpio_io_s[i+4], 0);
                
                dbg_printf("DEBUG: Relay[%d] - Hardware set to OFF, bit %d cleared in relay_currentvalue\n", i, i);
                clear_bit(&relay_currentvalue, i);
            }
            
            i++;
        }

        mysql_free_result(res);
        dbg_printf("DEBUG: Processed %d relays\n", i);
    }
    else
    {
        dbg_printf("ERROR: Query failed: %s\n", mysql_error(&mysql));
    }
    
    pthread_mutex_lock(&relay_status_mutex);  // Assume you have a mutex for relay status
    previous_relay_status = relay_currentvalue;  
    pthread_mutex_unlock(&relay_status_mutex);
    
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
    mysql_query(&mysql, "UPDATE pairio SET connection = 0;");
    reset_tcp_bitmask_and_recalculate_overall();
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
 * @brief Synchronizes the relay with the remote input sensor
 *
 * This critical function manages the pairing and connection lifecycle between
 * the local relay unit and a remote input sensor. It implements a two-phase
 * connection protocol:
 *
 * When pairing configuration changes (pairing_changed = true):
 *   - Steps through initialization phases in sequence:
 *     1. TCP client connection
 *     2. SSL client connection
 *     3. TCP server connection
 *     4. SSL server connection
 *   - After all connections are established, cleans up resources
 *
 * When running normally (pairing_changed = false):
 *   - Continuously maintains all active connections by calling all four
 *     connection handlers each iteration
 *
 * The state machine approach ensures orderly connection establishment
 * and prevents resource conflicts during reconfiguration.
 *
 * @pre
 *  - Network resources must be available for connection.
 *  - Pairing parameters (pairio) must be initialized.
 *  - `pairing_changed` flag must be properly maintained.
 *
 * @param None
 *
 * @return None
 *
 * @remarks
 *  - Uses a static variable `step` to track initialization progress during pairing.
 *  - Calls `cleanup_all_network_resources()` when pairing is complete or changed.
 *  - Handler functions (client_2_remote_unit_by_tcp, etc.) are non-blocking state machines.
 *
 * @note This function should be called repeatedly from a dedicated thread
 *       to maintain continuous connections and handle reconnections.
 *
 * @warning The function does not have its own timeout; connection attempts
 *          may block if the underlying handlers are not properly non-blocking.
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
        
    
    if (!(pairio.mode == PAIRING_LEGACY && pairio.pair == 1 && pairio.type == 1 && pairio.crypto == 0))
    {
        if (server_tcp_listen_fd != -1) {
            close(server_tcp_listen_fd);
            server_tcp_listen_fd = -1;
            reset_tcp_bitmask_and_recalculate_overall();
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
        reset_tcp_bitmask_and_recalculate_overall();
    }
    
    // If no RX activity in last 10s, assume connection lost
    //if (pairio.connection && (time(NULL) - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
    //    dbg_printf("last_rx_activity_time > 10s\n"); 
    //    tcpstate = SM_CLOSE_SOCK;
    //}
    // dbg_printf("It is here in  server tcp, tcpstate=%d \n", tcpstate);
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
            reset_tcp_bitmask_and_recalculate_overall();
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
                            #ifdef DEBUG
                            dbg_printf("message length is %d\n, wlen");
                            for (i=0;i<wlen;i++) {
                               dbg_printf("%x ", rxbuff[i]);
                               if (rxbuff[i] == 0x1c) dbg_printf("\n");
                            }
                            #endif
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
    
    if (!(pairio.mode == PAIRING_LEGACY && pairio.pair == 1 && pairio.type == 1 && pairio.crypto == 1))
    {
        if (server_ssl_fd != -1) {
            close(server_ssl_fd);
            server_ssl_fd = -1;
            reset_tcp_bitmask_and_recalculate_overall();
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
        reset_tcp_bitmask_and_recalculate_overall();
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
            reset_tcp_bitmask_and_recalculate_overall();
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
    
    if (pairio.mode != PAIRING_LEGACY) 
        return;
    
    if (!(pairio.mode == PAIRING_LEGACY && pairio.pair == 1 && pairio.type == 0 && pairio.crypto == 0  )) {
        if (client_tcp_fd != -1) {
            close(client_tcp_fd);
            client_tcp_fd = -1;
            reset_tcp_bitmask_and_recalculate_overall();
            dbg_printf("Closed global socket fd\n");
        }
        return;        
    }
    
    uint64_t now_ms = get_milliseconds();
    
    if (pairio.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        dbg_printf("Didn't get message from peer on time\n");
        tcpstate = SM_CLOSE_SOCK;
        reset_tcp_bitmask_and_recalculate_overall();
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
            reset_tcp_bitmask_and_recalculate_overall();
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
    
    if (!(pairio.mode == PAIRING_LEGACY && pairio.pair == 1 && pairio.type == 0 && pairio.crypto == 1)) {
        if (client_ssl_fd != -1) {
            close(client_ssl_fd);
            client_ssl_fd = -1;
            reset_tcp_bitmask_and_recalculate_overall();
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
        reset_tcp_bitmask_and_recalculate_overall();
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
            reset_tcp_bitmask_and_recalculate_overall();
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
    char       s[250]; 
    uint32_t   current_relay_status = 0x0;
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
        mapping_index = relaycfg.selected_input[i];
        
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
       
        if (pair == 1 && relaycfg.control[i] == 7 && relaycfg.mapping_protocol[i] == 1)  //paired
        {
            dbg_printf("DEBUG: Paired relay %d - Setting output to %d\n", i, value);
            dbg_printf("DEBUG: Pair status=%d, Control=%d, Mapping_protocol=%d\n", 
                       pair, relaycfg.control[i], relaycfg.mapping_protocol[i]);
            
            gpio_set_level(gpio_led_s[i + 4], value);
            dbg_printf("DEBUG: GPIO LED %s set to level %d\n", gpio_led_s[i + 4], value);
            
            gpio_set_level(gpio_io_s[i + 4], value);
            dbg_printf("DEBUG: GPIO IO %s set to level %d\n", gpio_io_s[i + 4], value);
            
            if (value == 1)
            {
                set_bit(&current_relay_status, i);
                dbg_printf("DEBUG: Bit %d set in current_relay_status (now: 0x%X)\n", 
                           i, current_relay_status);
            }
            else
            {
                dbg_printf("DEBUG: Value is 0, no bit set for relay %d\n", i);
            }
        }
        else
        {
            dbg_printf("DEBUG: Skipping paired relay %d - Conditions not met (pair=%d, control=%d, mapping_protocol=%d)\n", 
                       i, pair, relaycfg.control[i], relaycfg.mapping_protocol[i]);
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
        dbg_printf("bitchanged = 0x%02x\n", bitchanged);
        for (int i = 0; i < GPIO_MAXNUM_OUTPUT; i++) 
        {
            if (is_set(bitchanged, i)) {
                if (is_set(current_relay_status, i)) 
                    snprintf(s, sizeof(s), "UPDATE output SET status=1 WHERE id=%d;", i);
                else 
                    snprintf(s, sizeof(s), "UPDATE output SET status=0 WHERE id=%d;", i);
                mysql_query(&mysql, s);
                
                snprintf(s, sizeof(s), "insert into `event_log`(`log_text`) values('Relay %d status changed by Input mapping via TCP/TLS Tunnel (Legacy) .');", i+1);
                mysql_query(&mysql, s); 
                mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);"); 
            }                 
        }
        // mysql_query(&mysql, "update updated set status=1;");
        mysql_close(&mysql);  //close mysql connection 
        pthread_mutex_lock(&relay_status_mutex);  // Assume you have a mutex for relay status
        previous_relay_status = current_relay_status;   //previous_relay_status was assigned @initapp
        pthread_mutex_unlock(&relay_status_mutex);
        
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
 *        configuration from the `pairio` table. NULL database fields are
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
                pairio.mode     = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                pairio.type     = (row[2] != NULL) ? (unsigned char)atoi(row[2]) : 0;
                strcpy(pairio.remoteip, (row[3] != NULL) ? row[3] : "127.0.0.1");
                pairio.tcpport  = (row[4] != NULL) ? atoi(row[4]) : 6402;
                pairio.crypto   = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;
                pairio.alarm    = (row[6] != NULL) ? (unsigned char)atoi(row[6]) : 0;

                // Check if any value has changed
                if (pairio.pair        != old.pair ||
                    pairio.mode        != old.mode ||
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
    char s[200];
    unsigned char i;
    
    mysql_init(&mysql);  //Before connect mysql, initialize the handler first
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0))
    {
        mysql_close(&mysql);  //close mysql connection
        return;
    }

    for (i = 0; i < GPIO_MAXNUM_OUTPUT; i++) {
        snprintf(s, sizeof(s), "SELECT email, trap, control, name, note, retain, status, selected_input, mapping_protocol FROM output WHERE id = %d;", i);
        if (mysql_query(&mysql, s) == 0) {
            res = mysql_store_result(&mysql);
            if (res && (row = mysql_fetch_row(res))) {
                relaycfg.email[i]   = row[0] ? atoi(row[0]) : 0;
                relaycfg.trap[i]    = row[1] ? atoi(row[1]) : 0;
                relaycfg.control[i] = row[2] ? atoi(row[2]) : 0;
                strcpy(relaycfg.name[i], row[3] ? row[3] : "");
                strcpy(relaycfg.note[i], row[4] ? row[4] : "");
                relaycfg.retain[i]  = row[5] ? atoi(row[5]) : 0;
                relaycfg.status[i]  = row[6] ? atoi(row[6]) : 0;
                relaycfg.selected_input[i] = row[7] ? atoi(row[7]) : 0;
                relaycfg.mapping_protocol[i] = row[8] ? atoi(row[8]) : 0;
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
    
    //if (pairio.mode != PAIRING_LEGACY) {
    //    is_new_message_ready = false;
    //    return;
    //}
    uint64_t now_ms = get_milliseconds();
    bool connection_changed = (pairio.connection != last_connection_status);
    
    bool time_triggered = (now_ms - last_message_time >= 100);  // 100-millisecond periodic trigger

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
                // gpio_set_level(gpio_led_s[i], recent_input_status.status[i]);  // Update LED
                // recent_input_status.t[i] = now_ms;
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
#if 0
// void generate_input_log_email(void)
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
#endif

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
        // relay_keep_or_clear_disconnection();
        // generate_input_log_email();
        // generate_relay_email();
        alarm_log_email_retain_connection();
        scan_and_update_speeds();
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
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


  

