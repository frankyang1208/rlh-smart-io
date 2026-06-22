#include "rlh-pairing-analog-output.h"

#define MAX_CLIENTS 10

// using namespace std;

std::map<int,long> map_ssl_socket;

std::atomic<bool> pairing_changed{false};
bool isconnectable;

constexpr uint64_t LOST_CONNECTION_MILLISECONDS = 2500;

/**
 * @brief Get the current time in milliseconds.
 *
 * This function returns the number of milliseconds elapsed since an
 * unspecified starting point (typically system boot time), using the
 * monotonic clock.
 *
 * The monotonic clock is not affected by system time changes
 * (e.g., NTP updates or manual time adjustments), making this function
 * suitable for measuring time intervals and timeouts.
 *
 * @return Current monotonic time in milliseconds.
 */
static uint64_t get_milliseconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


/**
 * @brief Executes a shell command without capturing its output.
 *
 * This function runs the specified shell command using `popen` in read mode (`"r"`),
 * but does not process or store the output. The `FILE*` stream is immediately closed.
 *
 * @param cmd The shell command to execute (as a null-terminated string).
 *
 * @note This function is intended for commands where the output is not needed.
 *       It performs no error handling or logging if the command fails.
 *       Use with caution—shell command injection risks apply if `cmd` is user-controlled.
 */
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

/**
 * @brief Configure a serial port to 8 Mbps using termios2 interface.
 *
 * This function sets the specified file descriptor to:
 * - Baud rate: 8,000,000 bps (8 Mbps)
 * - 8 data bits, no parity, 1 stop bit (8N1)
 * - Raw mode (no canonical processing, echo, etc.)
 * - Non-blocking read with minimum 1 byte
 *
 * @param fd The file descriptor of the serial port (e.g., from open("/dev/ttySx", ...))
 */
void configure_serial_port_8mbps(int fd) {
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
        std::cout << "Successfully configured serial port to 8 Mbps" << std::endl;
#endif
    }
}



/**
 * @brief Set the level (high/low) of a GPIO pin using the sysfs interface.
 *
 * This function writes '1' or '0' to /sys/class/gpio/<port>/value and verifies the write by reading it back.
 *
 * @param port  The GPIO name (e.g., "gpio23" or "gpiochip0/gpio23").
 * @param level The level to set: 0 (low) or 1 (high).
 * @return 0 on success, -1 on failure.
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

/**
 * @brief Handle alarm and email logging based on connection status.
 *
 * This function monitors the connection status (`pairo.connection`) and performs the following:
 * - If the status has changed since the last check:
 *   - Updates the `pair_o` table with the new status.
 *   - Controls an alarm GPIO output (`gpio_alarm_s[0]`) based on the connection state.
 *   - Logs the event to the `event_log` table (up to 150 entries).
 *   - If email alerts are enabled (`email_cnf.email`):
 *     - Ensures the number of stored emails does not exceed 20.
 *     - Inserts a new alert message into `email_content`.
 * - If the alarm is disabled (`pairo.alarm == 0`), the GPIO is reset to low.
 *
 * Requires MySQL connection and depends on the global `pairo` structure and `gpio_alarm_s` array.
 */
void alarm_monitor_connection(void)
{
    MYSQL mysql;
    MYSQL_RES *res = NULL;
    MYSQL_ROW row = NULL;

    char query[500];
    char body[300];
    char subject[100];

    static unsigned char previous_connection_status = 0;
    unsigned char email_notification_enabled = 0;

    // Exit early if connection status hasn't changed
    if ((previous_connection_status ^ pairo.connection) == 0)
        return;

    previous_connection_status = pairo.connection;
    
    gpio_set_level(gpio_sysled_s[0], pairo.connection == 1);
    // Initialize MySQL connection
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        dbg_perror("MySQL connection failed");
        mysql_close(&mysql);
        return;
    }

    // Update connection status in the database
    snprintf(query, sizeof(query), "UPDATE pair_o SET connection=%d;", pairo.connection ? 1 : 0);
    mysql_query(&mysql, query);

    // If alarm logic is enabled
    if (pairo.alarm) {
        // Activate or deactivate GPIO alarm based on connection status
        gpio_set_level(gpio_alarm_s[0], pairo.connection == 0 ? 1 : 0);

        // Compose subject and log text
        snprintf(subject, sizeof(subject), "The system pairing connection is %s", pairo.connection ? "On" : "Off");

        // Log the event in `event_log`
        snprintf(query, sizeof(query), "INSERT INTO event_log(log_text) VALUES('%s');", subject);
        mysql_query(&mysql, query);

        // Limit `event_log` size to 150 entries
        mysql_query(&mysql,
            "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a);");

        // Check if email notifications are enabled
        if (mysql_query(&mysql, "SELECT email FROM email_cnf;") == 0) {
            res = mysql_store_result(&mysql);
            if (res) {
                row = mysql_fetch_row(res);
                if (row && row[0])
                    email_notification_enabled = atoi(row[0]);
                mysql_free_result(res);
            }
        }

        // If email alerts are enabled
        if (email_notification_enabled) {
            int row_count = 0;

            // Get current count of queued emails
            if (mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;") == 0) {
                res = mysql_store_result(&mysql);
                if (res) {
                    row = mysql_fetch_row(res);
                    if (row && row[0])
                        row_count = atoi(row[0]);
                    mysql_free_result(res);
                }
            }

            // If over 20 emails, remove the oldest
            if (row_count >= 20) {
                snprintf(query, sizeof(query), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - EMAIL_NUMBER_MAX);
                mysql_query(&mysql, query);
            }

            // Prepare email body and insert into queue
            snprintf(body, sizeof(body),
                "The connection between Analog Output and Analog Input was %s\n\nRLH Industries Smart Analog Output Device",
                pairo.connection ? "connected" : "disconnected");

            snprintf(query, sizeof(query),
                "INSERT INTO email_content(email_subject, body) VALUES('%s', '%s');", subject, body);

            mysql_query(&mysql, query);
        }

    } else {
        // Reset alarm GPIO if alarms are disabled
        gpio_set_level(gpio_alarm_s[0], 0);
    }

    // Close MySQL connection
    mysql_close(&mysql);
}


/**
 * @brief Initialize application settings and configuration.
 *
 * This function performs the initial setup for the application:
 * - Retrieves pairing configuration via `get_pairing_conf()`.
 * - Loads analog output configuration using `get_analog_output_conf()`.
 * - Clears the name and note fields in `analog_output_configs` array.
 * - Initializes `pairo.connection` to 0.
 * - Resets the alarm GPIO to low using `gpio_set_level()`.
 *
 * @return Always returns 0.
 */
void init_app(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    
    get_pair_para();
    get_analog_output_conf();
       
    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; i++) 
    {
        analog_output_configs[i].name[0] = 0;
        analog_output_configs[i].note[0] = 0;
    }
    
    pairo.connection = 0;
    gpio_set_level(gpio_alarm_s[0], 0);  
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin",
                            "smart_db", 3306, NULL, 0))
    {
        mysql_close(&mysql);
    }
    else {
        mysql_query(&mysql, "UPDATE pair_o SET connection = 0;");
        mysql_close(&mysql);
    }
}


/**
 * @brief Bitwise operations on a byte.
 *
 * This set of functions allows you to manipulate individual bits within a byte:
 * - `set_bit` sets the specified bit to 1.
 * - `clear_bit` clears the specified bit to 0.
 * - `is_set` checks whether the specified bit is set.
 *
 * @param a Pointer to the byte to modify (`set_bit`, `clear_bit`) or the byte value to inspect (`is_set`).
 * @param i The bit position to operate on (0-7).
 *
 * @return `is_set` returns 1 if the bit is set, 0 otherwise.
 */

void set_bit(unsigned char *a, int i)
{
    *a |= (1 << i);
}

void clear_bit(unsigned char *a, int i)
{
    *a &= ~(1 << i);
}

unsigned char is_set(const unsigned char a, int i)
{
    return (a & (1 << i)) ? 1 : 0;
}



/**
 * @brief Pair the output with the input sensor and establish communication.
 *
 * This function sets up the data connection between the input sensor and the relay output
 * based on the pairing configuration stored in `pairo`. The logic decides whether:
 * - to receive a single analog input (type 0), or
 * - to pair multiple outputs to a single input (type 1),
 * and whether to use:
 * - plain TCP (`crypto == 0`), or
 * - secure SSL/TLS (`crypto != 0`) transport.
 *
 * @note The actual data reception or pairing logic is handled by the following functions:
 * - `recv_analog_input_by_tcp()`
 * - `recv_analog_input_by_ssl()`
 * - `many_output_2_single_input_by_tcp()`
 * - `many_output_2_single_input_by_ssl()`
 *
 * @return void
 */
void pairing_analog_input(void)
{
    recv_analog_input_by_tcp();
    recv_analog_input_by_ssl();
    many_output_2_single_input_by_tcp();
    many_output_2_single_input_by_ssl();
} 

/**
 * @brief Receive analog input data from a remote sensor via TCP.
 *
 * This function sets up a TCP server to accept connections from a sensor device and 
 * receive analog input data. It supports a state machine with the following states:
 * - SM_SERVER_PREPARE: Prepare for socket creation.
 * - SM_CREATE_SOCK: Create a socket and configure it.
 * - SM_BIND: Bind the socket to a local address and port.
 * - SM_LISTEN: Listen for incoming connections.
 * - SM_ACCEPT: Accept client connections and register them.
 * - SM_OPERATION: Handle read/write operations with the client.
 * - SM_CHECK_UPDATED: Monitor and update connection status.
 * - SM_CLOSE_SOCK: Close all client and server sockets.
 *
 * Key Features:
 * - Only operates if `pairo.pair == 1`, `pairo.type == 0`, and `pairo.crypto == 0`.
 * - Uses `select()` for multiplexing multiple connections.
 * - Echoes dummy data periodically to keep connections alive.
 * - Closes inactive or invalid client sockets.
 * - Validates clients against `pairo.remoteip` if specified.
 *
 * @note This function is non-blocking and intended to be called in a periodic loop.
 *
 * @return void
 */
void recv_analog_input_by_tcp(void)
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
    
    static struct sockaddr_in server_addr, client_addr; //, parter_addr;
    static int client_len;
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    bool              allowed = false;
    
    int               wlen;
    int               newsockfd;
    int               rc, on = 1;
    
    struct timeval    timeout;  
    char              rxbuff[ANALOG_INPUT_MSG_LEN] = {0};
    static int        socket_fd = -1;
    static fd_set     active_fd_set, read_fd_set, write_fd_set;
    static std::vector<int> open_sockets;  // 🔹 Track active client sockets
    
    char tbuffer[10] = {0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30};

    /* Connection validation check */
    if (!(pairo.pair && !pairo.type && !pairo.crypto)) {
        if (socket_fd != -1) {
            tcpstate = SM_CLOSE_SOCK;
        }
        else { 
            return;
        }
    }
    
    if (pairing_changed) {
        pairing_changed = false;
        if (socket_fd != -1)
        {
            close(socket_fd);
            socket_fd = -1;
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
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
    
    // If no RX activity in last 10s, assume connection lost
    //if (pairo.connection && (time(NULL) - last_rx_activity_time > 10)) {
    //    tcpstate = SM_CLOSE_SOCK;
    //}

    switch (tcpstate) {
        case SM_SERVER_PREPARE:
            if (socket_fd == -1) {
                tcpstate = SM_CREATE_SOCK;
            } else {
                tcpstate = SM_ACCEPT;
            }
            break;

        case SM_CREATE_SOCK:
            if ((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
                dbg_perror("create tcp socket error");
                tcpstate = SM_SERVER_PREPARE;
                break;
            }
            
            setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
            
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
            if (bind(socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            tcpstate = SM_LISTEN;
            break;

        case SM_LISTEN:
            if (listen(socket_fd, FD_SETSIZE) < 0) {
                if (time(NULL) - checktime > 5) {
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            open_sockets.clear();
            FD_ZERO(&active_fd_set);
            FD_SET(socket_fd, &active_fd_set);
            tcpstate = SM_ACCEPT;
            break;

        case SM_ACCEPT:
        case SM_OPERATION:
            /* Prepare select() parameters */
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
            
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            rc = select(FD_SETSIZE, &read_fd_set, &write_fd_set, NULL, &timeout);
            
            if (rc < 0) {
                if (errno == EINTR) {
                    break;  // Interrupted, try again
                }
                dbg_perror("select error");
                tcpstate = SM_CLOSE_SOCK;
                break;
            } else if (rc == 0) {
                // Timeout, check if connection is still alive
                if (time(NULL) - now_ms/1000 > 10) {
                    // No activity for 10s, assume connection is dead
                    tcpstate = SM_CLOSE_SOCK;
                }
                break;
            }
            
            /* Check for incoming connections */
            if (FD_ISSET(socket_fd, &read_fd_set)) {
                client_len = sizeof(client_addr);
                newsockfd = accept(socket_fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
#if 0                
                if (newsockfd >= 0) {
                    /* Validate partner IP */
                    if (parter_addr.sin_addr.s_addr == 0 || parter_addr.sin_addr.s_addr == client_addr.sin_addr.s_addr) {
                        FD_SET(newsockfd, &active_fd_set);
                        open_sockets.push_back(newsockfd);  // 🔹 Track it
                        
                        last_rx_activity_time = now_ms;
                        last_tx_activity_time = now_ms;
                        pairo.connection = 1;
                    } else {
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
                        last_tx_activity_time = now_ms;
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
                    wlen = recv(sockfd, rxbuff, ANALOG_INPUT_MSG_LEN, 0);
            
                    if (wlen > 0) {
                        if (process_income_message(rxbuff)) {
                            pairo.connection = 1;
                            last_rx_activity_time = now_ms;  // Update last activity time
                        }
                    } else if (wlen == 0) {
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
                dbg_printf("No open sockets\n");
                tcpstate = SM_CLOSE_SOCK;
                break;
            }
            
            // Process all tracked sockets
            if (now_ms - last_tx_activity_time >= 150)  {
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
                            dbg_printf("Keepalive sent on socket %d, connection=%d\n", sockfd, pairo.connection);
                        }
                    }
                
                    if (!socket_closed) {
                        ++it;
                    }
                }
                last_tx_activity_time = now_ms;  // ✅ only update once per loop
            }
            tcpstate = SM_ACCEPT;
            break;

        case SM_CHECK_UPDATED:
            tcpstate = SM_ACCEPT;
            break;

        case SM_CLOSE_SOCK:
            /* Clean up all sockets */
            if (socket_fd != -1) {
                close(socket_fd);
                socket_fd = -1;
            }
            
            for (int sockfd : open_sockets) {
                close(sockfd);
            }
            open_sockets.clear();
            
            FD_ZERO(&active_fd_set);
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
            
            pairo.connection = 0;
            dbg_printf("Closed sockets\n");
            tcpstate = SM_SERVER_PREPARE;
            break;

        default:
            break;
    }
}

/**
 * @brief Retrieve the SSL socket handler associated with a given socket file descriptor.
 * 
 * This function looks up the SSL socket handle stored in the global map `mapSSLSocket`
 * that maps socket file descriptors to SSL handles, and returns the handle corresponding
 * to the provided file descriptor.
 * 
 * @param socket_fd The socket file descriptor for which to retrieve the SSL socket handle.
 * 
 * @return The SSL socket handle associated with the file descriptor, or 0 if none is found.
 * 
 * @remarks SSL socket handles are stored as `long` values in a global std::map<int, long> named `mapSSLSocket`.
 */
long get_ssl_socket(int socket_fd)
{
    std::map<int, long>::iterator it = mapSSLSocket.find(socket_fd);
    if (it != mapSSLSocket.end())
        return it->second;
    return 0;
}


/**
 * @brief Erase the SSL socket handler associated with a given socket file descriptor.
 * 
 * This function removes the SSL socket handle mapped to the specified socket file descriptor
 * from the global map `mapSSLSocket`.
 * 
 * @param socket_fd The socket file descriptor whose SSL socket handle should be erased.
 * 
 * @return None
 * 
 * @remarks If the file descriptor is not found in the map, the function does nothing.
 */
void erase_ssl_socket(int socket_fd)
{
    std::map<int, long>::iterator key = mapSSLSocket.find(socket_fd);
    if (key != mapSSLSocket.end())
    {
        mapSSLSocket.erase(key);
    }
}



/**
 * @brief Close and free all SSL sockets stored in the global map.
 * 
 * This function iterates through the global `mapSSLSocket`, performs an SSL shutdown
 * and frees each SSL socket, then removes the entry from the map.
 * 
 * @param None
 * @return None
 * 
 * @remarks After this function, the map will be empty and all SSL sockets properly closed.
 */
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


/**
 * @brief Handles receiving analog input over a secure SSL/TLS TCP connection.
 *
 * This function implements a non-blocking state machine for establishing,
 * maintaining, and tearing down a secure server socket using OpenSSL. It listens 
 * on a specified TCP port (from `pairo.tcpport`) and communicates with a paired
 * remote client defined in `pairo.remoteip`.
 *
 * The function handles:
 * - SSL context initialization and certificate/key loading.
 * - Socket creation, binding, listening, and accepting new SSL connections.
 * - Processing incoming data from connected clients (up to 18 bytes).
 * - Periodic dummy data transmission to verify connection health.
 * - Detecting inactivity and cleaning up dead sockets.
 * - Automatic fallback and restart if pairing info or state changes.
 *
 * @note This function must be called periodically in the main event loop.
 *       It is designed to be non-blocking, using `select()` with a short timeout
 *       and `usleep()` to minimize CPU usage.
 *
 * @note If no data is received for over 10 seconds, the connection is assumed
 *       lost and will be closed and reset.
 *
 * @note Requires `pairo.pair == true`, `pairo.type == false`, and `pairo.crypto == true`
 *       to be considered in active SSL mode.
 *
 * Internal states:
 * - SM_SSL_PREPARE: Cleanup and reset
 * - SM_SSL_INIT:     Initialize OpenSSL and load certs/keys
 * - SM_SSL_CREATE_SOCK: Create TCP socket
 * - SM_SSL_BIND:     Bind socket to IP/port
 * - SM_SSL_LISTEN:   Start listening on the socket
 * - SM_SSL_ACCEPT:   Accept new connections and perform SSL handshake
 * - SM_SSL_OPERATION: Receive and process client messages
 * - SM_SSL_CHECK_UPDATED: Intermediate fallback/reset state
 * - SM_SSL_CLOSE_SOCK: Close and cleanup sockets and context
 *
 * @warning This function uses global/static variables and is not thread-safe.
 * @warning Certificates must exist at `/etc/ssl/output/certs/server.crt` and `.key`.
 */
void recv_analog_input_by_ssl(void)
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
    static struct sockaddr_in partner_addrs[MAX_SERVER_IPS];  // Array of partner IPs
    static struct sockaddr_in newparter_addr;
    
    
    int newsockfd;
    int client_len;
    int k, i, max_sd;
    
    static time_t checktime;
    static uint64_t last_tx_activity_time = 0;
    static uint64_t last_rx_activity_time = 0;
    
    int            rc, on;
    
    struct timeval timeout;
    
    char           buffer[ANALOG_INPUT_MSG_LEN];
    int            wlen;
    bool           done = false;
    bool           allowed = false;
    long           sslptr;
    
    SSL            *newsslfd;
    static SSL     *ssl;    
    static SSL_CTX *ctx;
    static int     socket_fd = -1;
    static fd_set  active_fd_set, write_fd_set, read_fd_set;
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
        if (socket_fd != -1)  
        {
            close(socket_fd);
            socket_fd = -1;
            for (int sockfd : open_sockets) 
                close(sockfd);
            open_sockets.clear();
            pairo.connection = 0;
            sslstate = SM_SSL_PREPARE;
        }
        return;
    } 
    
    if (pairing_changed)
    {
        pairing_changed = false;                                            
        if (ctx != NULL) 
        {
            close_ssl_socket();
            SSL_CTX_free(ctx);
            ctx = NULL;
        }
        if (socket_fd != -1)  
        {
            close(socket_fd);
            socket_fd = -1;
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

    // If no RX activity in last 10s, assume connection lost
    //if (pairo.connection && (time(NULL) - last_rx_activity_time > 10)) {
    //    sslstate = SM_SSL_CLOSE_SOCK;
    //}    
  
  // dbg_printf("pairo.crypto = %d!\n", pairo.crypto);
    switch (sslstate)
    {
       case SM_SSL_PREPARE:
           if (socket_fd != -1) 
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
            
            if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            {
                printf("Socket creation failed: %s\n", strerror(errno));
                SSL_CTX_free(ctx);
                ctx = NULL;
                socket_fd = -1;
                sslstate = SM_SSL_PREPARE;
                break;
            }
             dbg_printf("socket_fd=%d, error:%d\n",socket_fd, errno); 
            //Permits multiple AF_INET or AF_INET6 sockets to be bound to an identical socket address.
            on = 1;
            rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx);
                ctx = NULL;
                close(socket_fd);
                socket_fd = -1;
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
            
            rc = bind (socket_fd, (struct sockaddr *) &server_addr, sizeof(struct sockaddr_in));
            if (rc < 0)   
            {
                if (time(NULL) - checktime > 5)
                {
                    close(socket_fd);
                    socket_fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                    dbg_printf("SM_SSL_BIND failed, socket_fd=%d, value:%d\n",socket_fd, errno); 
                }
                break;
            }
            sslstate = SM_SSL_LISTEN;
            checktime = time(NULL);
            dbg_printf("SM_SSL_BIND done\n"); 
            break;

       case SM_SSL_LISTEN: 
            dbg_printf("SM_SSL_LISTEN\n"); 
            if (listen(socket_fd, FD_SETSIZE) < -1)  // backlog=16
            {
                if (time(NULL) - checktime > 5) 
                {
                    close(socket_fd);
                    socket_fd = -1;
                    SSL_CTX_free(ctx);
                    ctx = NULL;
                    sslstate = SM_SSL_PREPARE;
                }
                break;
            }
            
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the socket_fd to no-block
            FD_ZERO(&active_fd_set);
            FD_ZERO(&read_fd_set);
            FD_ZERO(&write_fd_set);
            FD_SET(socket_fd, &active_fd_set);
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
            FD_SET(socket_fd, &active_fd_set);
            read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again
            write_fd_set = active_fd_set; 
            rc = select (FD_SETSIZE,  &read_fd_set, &write_fd_set, NULL, &timeout);
            if (rc < 0 && rc != -1)
            {
                dbg_perror ("select");
                close(socket_fd);
                socket_fd = -1;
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
            
            if (FD_ISSET (socket_fd, &read_fd_set)) 
            {
                //Connection request on original socket.
                client_len = sizeof(client_addr);
                newsockfd = accept(socket_fd, (struct sockaddr *)&client_addr, (socklen_t *)&client_len);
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
                    for (int i = 0; i < pairo.server_ip_count; i++) {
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
            } // end if (FD_ISSET (socket_fd, &read_fd_set)) 
            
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
                        while (true) 
                        {
                            wlen = SSL_read((SSL*)sslptr, buffer, ANALOG_INPUT_MSG_LEN);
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
                                   last_rx_activity_time = now_ms;  // Update last activity time
                                   pairo.connection = 1;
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
                last_tx_activity_time = now_ms;  // ✅ only update for last socket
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
           if (socket_fd != -1)  
           {
               close(socket_fd);
               socket_fd = -1;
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

/**
 * @brief Display the server's SSL certificate information.
 *
 * This function retrieves and displays the subject and issuer details
 * of the peer's SSL certificate from the given SSL connection. It is
 * typically used for debugging or verifying the identity of the SSL peer.
 *
 * @param ssl A pointer to the SSL connection object.
 *
 * @note If no peer certificate is presented, a message will be printed indicating so.
 * @note The retrieved certificate is properly freed after use to prevent memory leaks.
 */
void show_certs(SSL* ssl)                                                            
{   
    X509 *cert = SSL_get_peer_certificate(ssl);  // Get peer certificate (if any)
    if (cert != NULL)                                                             
    {                                                                               
        dbg_printf("Server certificates:\n");                                           
        char *line = X509_NAME_oneline(X509_get_subject_name(cert), 0, 0);                
        dbg_printf("Subject: %s\n", line);                                              
        free(line);                                                                 

        line = X509_NAME_oneline(X509_get_issuer_name(cert), 0, 0);                 
        dbg_printf("Issuer: %s\n", line);                                               
        free(line);                                                                 

        X509_free(cert);  // Free certificate structure                                                            
    }                                                                               
    else                                                                            
    {
        dbg_printf("No certificates.\n");                                               
    }
}


/**
 * @brief Establishes and manages a non-blocking plain TCP client connection
 *        for receiving analog control data.
 *
 * This function implements a non-blocking state machine that:
 * - Connects to a configured remote IP and TCP port
 * - Receives control messages in a loop using `select()` and `recv()`
 * - Sends keep-alive (dummy) packets every 5 seconds
 * - Detects stale connections (no data in 10s) and reconnects
 *
 * The connection proceeds only when:
 * - `pairo.pair == true` (pairing enabled)
 * - `pairo.type == true` (this device is sender)
 * - `pairo.crypto == false` (TCP mode, not SSL)
 *
 * Connection logic:
 * - Creates a non-blocking socket
 * - Connects to remote address (stored in `pairo.remoteip` and `pairo.tcpport`)
 * - On success, enters receive loop and processes packets via `process_income_message()`
 * - Sends a dummy heartbeat every 5 seconds to keep the connection alive
 * - Resets state machine if pairing is changed or socket errors occur
 *
 * @note Uses `select()` with a 1-second timeout for responsiveness.
 * @note Resets and retries connection if it takes longer than 10 seconds to connect.
 * @note Connection status is tracked with `pairo.connection`.
 *
 * @warning Not thread-safe; uses static state and socket descriptors.
 * @warning Must be called repeatedly from the main loop for correct operation.
 *
 * States:
 * - `SM_TCP_PREPARE`: Reset or wait for valid pairing config.
 * - `SM_CREATE_SOCK`: Create a non-blocking socket.
 * - `SM_CONNECT`: Attempt TCP connection with timeout fallback.
 * - `SM_RECEIVE_DATA`: Receive incoming data and send dummy keep-alives.
 * - `SM_CHECK_UPDATED`: Minimal delay state to reset to prepare.
 * - `SM_CLOSE_SOCK`: Closes socket and resets internal state.
 */
void many_output_2_single_input_by_tcp(void)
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
    static char buffer[ANALOG_INPUT_MSG_LEN] = "0x30";
    static int socket_fd = -1;
    static bool buildconnection = false;
    
    int i, wlen, rc, on=1;
    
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
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
        }
        tcpstate = SM_TCP_PREPARE;
        return;
    } 
    
    if (pairing_changed)
    {
        pairing_changed = false;
        if (socket_fd != -1) 
        {
            close(socket_fd);
            socket_fd = -1; 
            buildconnection = false;
            pairo.connection = 0;
        }
        tcpstate = SM_TCP_PREPARE;
    } 
    
    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        tcpstate = SM_CLOSE_SOCK;
        dbg_printf("LOST_CONNECTION_MILLISECONDS\n");
    }
  
    // If no RX activity in last 10s, assume connection lost
    //if (pairo.connection && (time(NULL) - last_rx_activity_time > 10)) {
    //    tcpstate = SM_CLOSE_SOCK;
    //}
    
    switch (tcpstate)
    {
        case SM_TCP_PREPARE:
            if (socket_fd == -1) 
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
       	    if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
            {
                dbg_perror("create tcp socket error!\n"); 
                tcpstate = SM_TCP_PREPARE;
                break;
            }
            rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
            if (rc < 0)
            {
                dbg_perror("setsockopt() failed");
                close(socket_fd);
                break;
            } 
            dbg_printf("Created a socket\n");
            bzero(&server_addr, sizeof(struct sockaddr_in));
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(pairo.tcpport);
            server_addr.sin_addr.s_addr = inet_addr(pairo.remoteip);
            pairo.connection = 0;
            
            //fcntl(socket_fd, F_SETFL, fcntl(socket_fd, F_GETFL) | O_NONBLOCK);  //Set the socket_fd to no-block
            tcpstate = SM_CONNECT;
            checktime = time(NULL);
            //break;
            
        case SM_CONNECT:
        {
            dbg_printf("Attempting to connect to the server\n");
        
            // Set the socket to non-blocking
            int flags = fcntl(socket_fd, F_GETFL, 0);
            fcntl(socket_fd, F_SETFL, flags | O_NONBLOCK);
        
            // Attempt non-blocking connect
            int result = connect(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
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
            FD_SET(socket_fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;
        
            ret = false;
            if (select(socket_fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0)
            {
                wlen = sizeof(int);
                getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t*)&wlen);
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
            FD_SET(socket_fd, &active_fd_set);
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
        
            // Reset read/write socket_fd sets each loop
            read_fd_set = active_fd_set;
            write_fd_set = active_fd_set;
        
            rc = select(socket_fd + 1, &read_fd_set, &write_fd_set, NULL, &timeout);
        
            if (rc < 0 && rc != -1) {
                dbg_perror("select");
                close(socket_fd);
                socket_fd = -1;
                tcpstate = SM_CHECK_UPDATED;
                break;
            }
            else if (rc == -1 && errno != EINTR) {
                dbg_printf("errno = %d, socket_fd = %d\n", errno, socket_fd);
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
            if (FD_ISSET(socket_fd, &read_fd_set)) {
                wlen = recv(socket_fd, buffer, ANALOG_INPUT_MSG_LEN, 0);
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
                else if (wlen == 0) {
                    // Connection closed by peer
                    dbg_printf("Connection closed by peer.\n");
                    close(socket_fd);
                    FD_CLR(socket_fd, &read_fd_set);
                    FD_CLR(socket_fd, &write_fd_set);
                    FD_CLR(socket_fd, &active_fd_set);
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
                else {  // wlen < 0
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        dbg_printf("No data available yet, will try again.\n");
                    } else {
                        dbg_printf("recv() error: %s\n", strerror(errno));
                        close(socket_fd);
                        FD_CLR(socket_fd, &read_fd_set);
                        FD_CLR(socket_fd, &write_fd_set);
                        FD_CLR(socket_fd, &active_fd_set);
                    }
                    tcpstate = SM_CLOSE_SOCK;
                    break;
                }
            }
        
            // keepalive check — send dummy packet every 5s
            if (now_ms - last_tx_activity_time > 150) {
                if (FD_ISSET(socket_fd, &write_fd_set)) {
                    wlen = send(socket_fd, tbuffer, 10, 0);
                    dbg_printf("Sent out 10 bytes dummy\n");
        
                    if (wlen <= 0) {
                        tcpstate = SM_CLOSE_SOCK;
                        break;
                    } else {
                        last_tx_activity_time = now_ms;
                    }
        
                    count_fd_not_in_write_fd_set = 0;
                } else {
                    count_fd_not_in_write_fd_set++;
                    if (count_fd_not_in_write_fd_set > 2) {
                        close(socket_fd);
                        FD_CLR(socket_fd, &read_fd_set);
                        FD_CLR(socket_fd, &write_fd_set);
                        FD_CLR(socket_fd, &active_fd_set);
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
           close(socket_fd);
           socket_fd = -1;
           pairo.connection = 0;
           buildconnection = false;
           tcpstate = SM_TCP_PREPARE;
           break;
          
        default:
           break;
    }
}

/**
 * @brief Establishes and manages a secure SSL/TLS client connection to a remote analog data receiver.
 *
 * This function acts as a non-blocking state machine that continuously attempts to:
 * - Establish a secure TCP/SSL connection to a paired server.
 * - Authenticate using certificates.
 * - Transmit dummy heartbeat packets.
 * - Receive analog control data securely via `SSL_read()`.
 * - Handle timeouts and failures gracefully.
 *
 * The connection is only maintained if:
 * - `pairo.pair == true` (pairing enabled)
 * - `pairo.type == true` (acting as sender)
 * - `pairo.crypto == true` (SSL/TLS mode)
 *
 * Connection logic:
 * - Loads CA, client certificate, and private key from `/etc/ssl/output/certs/`
 * - Creates a non-blocking socket and initiates a TCP connection
 * - Performs SSL handshake and enters operation mode
 * - Sends heartbeat data every 5 seconds
 * - Monitors incoming SSL data (max 18 bytes per message)
 * - Assumes disconnect and closes socket if no data received in 10 seconds
 * - Automatically restarts the connection on error or config change
 *
 * @note This function should be called regularly from the main event loop.
 * @note Non-blocking design: uses `select()` with a short timeout for responsiveness.
 *
 * @warning Not thread-safe; uses static variables.
 * @warning Requires valid cert/key at:
 *          - /etc/ssl/output/certs/server.crt
 *          - /etc/ssl/output/certs/server.key
 *          - /etc/ssl/output/certs/ca.crt
 *
 * States:
 * - `SM_SSL_PREPARE`: Reset state machine.
 * - `SM_SSL_INIT`: Initialize SSL context and load credentials.
 * - `SM_CREATE_SOCK`: Create TCP socket.
 * - `SM_SSL_CREATE_SOCK`: Wrap socket with SSL.
 * - `SM_CONNECT`: Perform non-blocking TCP connect.
 * - `SM_SSL_CONNECT`: Perform SSL handshake.
 * - `SM_SSL_OPERATION`: Send heartbeat, receive commands.
 * - `SM_SSL_CHECK_UPDATED`: Intermediate check/reset state.
 * - `SM_SSL_CLOSE_SOCK`: Cleanup and shutdown SSL + socket.
 */
void many_output_2_single_input_by_ssl(void)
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
    static char buffer[ANALOG_INPUT_MSG_LEN] = "0x30";
    
    int i, wlen;
    
    int error = -1;
    bool ret = false;
    int retconnect;
    int rc, on = 1, err;

    struct timeval timeout;  
    static int socket_fd = -1;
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
        if (socket_fd != -1) 
        {
           close(socket_fd);
           socket_fd = -1;
           pairo.connection = 0;
        }
        sslstate = SM_SSL_PREPARE;
        return;
    }
    
    if (pairing_changed)
    {
        pairing_changed = false;
        if (ssl2 != NULL)
        {
            SSL_shutdown(ssl2);  
            SSL_free(ssl2);
            ssl2 = NULL;
            SSL_CTX_free(ctx2);
            ctx2 = NULL;
        }   
        if (socket_fd != -1) 
        {
           close(socket_fd);
           socket_fd = -1;
        }
        pairo.connection = 0;
        sslstate = SM_SSL_PREPARE;
    }
    
    // If no RX activity in last 150ms, assume connection lost
    uint64_t now_ms = get_milliseconds();
    
    if (pairo.connection && (now_ms  - last_rx_activity_time > LOST_CONNECTION_MILLISECONDS)) {
        sslstate = SM_SSL_CLOSE_SOCK;
    }
    // If no RX activity in last 10s, assume connection lost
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
           if((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
           {
               sslstate = SM_SSL_PREPARE;
           }
           
           rc = setsockopt(socket_fd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
           if (rc < 0)
           {
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(socket_fd);
                socket_fd = -1;
                break;
            } 
           
            //Enable TCP Keep-Alive
            rc = setsockopt(socket_fd, SOL_SOCKET, SO_KEEPALIVE, (char *)&on, sizeof(on)); 
            if (rc < 0)
            {  
                dbg_perror("setsockopt() failed");
                sslstate = SM_SSL_PREPARE;
                SSL_CTX_free(ctx2);
                ctx2 = NULL;
                close(socket_fd);
                socket_fd = -1;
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
           if (0 >= SSL_set_fd (ssl2, socket_fd))  //apply a ssl socket 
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
            int rc = connect(socket_fd, (struct sockaddr*)(&server_addr), sizeof(struct sockaddr));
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
            FD_SET(socket_fd, &write_fd_set);
            timeout.tv_sec = 1;
            timeout.tv_usec = 5000;  // 5 ms
        
            if (select(socket_fd + 1, NULL, &write_fd_set, NULL, &timeout) > 0) {
                socklen_t wlen = sizeof(error);
                if (getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, &wlen) == 0 && error == 0) {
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
           FD_SET(socket_fd, &write_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           if(select(socket_fd+1, NULL, &write_fd_set, NULL, &timeout) > 0) 
           {
               wlen = sizeof(int);
               getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&wlen);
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
           FD_SET(socket_fd, &write_fd_set);
           FD_SET(socket_fd, &read_fd_set);
           timeout.tv_sec = 1;  //every loop, we need assign timeout again
           timeout.tv_usec = 5000;
           rc = select(socket_fd+1, &read_fd_set, &write_fd_set,  NULL, &timeout);
           if (rc < 0 && rc != -1)
           {
               dbg_perror ("select");
               sslstate = SM_SSL_CLOSE_SOCK;
               dbg_printf("It is here, step 7\n");
               break;
           }
           else if (rc == -1 && errno != EINTR ) //|| ret == 0)  // it is not an error
           {
               dbg_printf("errno = %d, socket_fd = %d\n",errno, socket_fd);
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
                if (FD_ISSET (socket_fd, &read_fd_set)) 
                {
                    checktime = time(NULL);
                    while (true) 
                    {
                        wlen = SSL_read(ssl2, buffer, ANALOG_INPUT_MSG_LEN);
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
                    else if (wlen <= 0)  
                    {// ==0 the parter quit; if (length < 0) ,something is wrong
                        sslstate = SM_SSL_CLOSE_SOCK;
                        break;
                    }
                }
                
                if (now_ms - last_tx_activity_time > 150) //using this to judge if the socket is alive.
                {
                    if (FD_ISSET (socket_fd, &write_fd_set))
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
           close(socket_fd);
           socket_fd = -1;
           sslstate = SM_SSL_PREPARE;
           pairo.connection = 0;
           break;
       default:
           break;
    }
}

/**
 * @brief Computes a calibrated 16-bit hexadecimal value based on the input decimal value
 *        and calibration/scaling range.
 *
 * The function normalizes the input decimal value within the [scaledMin, scaledMax] range
 * and maps it linearly to the [calibrationMin, calibrationMax] range, returning the result
 * as a 16-bit unsigned integer.
 *
 * @param decimalValue     The input float value to convert.
 * @param calibrationMin   The minimum calibrated output value (usually 0x0000).
 * @param calibrationMax   The maximum calibrated output value (usually 0x7FFF).
 * @param scaledMin        The expected minimum input range (e.g., 0.0 for voltage, 4.0 for current).
 * @param scaledMax        The expected maximum input range (e.g., 10.0 or 20.0).
 * @return uint16_t        The calibrated hexadecimal value.
 */
uint16_t compute_calibrated_hex_value(float decimalValue, uint32_t calibrationMin,
                                      uint32_t calibrationMax, float scaledMin, float scaledMax)
{
    if (scaledMax == scaledMin) {
        return calibrationMin; // Avoid divide-by-zero
    }

    float normalized = (decimalValue - scaledMin) / (scaledMax - scaledMin);

    // Clamp normalized value between 0.0 and 1.0
    //if (normalized < 0.0f) {
    //    normalized = 0.0f;
    //} else if (normalized > 1.0f) {
    //    normalized = 1.0f;
    //}

    uint16_t result = static_cast<uint16_t>(normalized * (calibrationMax - calibrationMin) + calibrationMin);
    return result;
}


/**
 * @brief Validates and parses an incoming message buffer,
 *        then pushes the extracted payload into receiveframeQueue.
 *
 * Expected message format:
 *   [0x1A][device_type][ANALOG_INPUT_PAYLOAD_SIZE][0x1C]  --> TOTAL_SIZE = 31
 *
 * The payload(ANALOG_INPUT_PAYLOAD_SIZE) is extracted from the buffer and stored as a
 * std::vector<uint8_t> in the receiveframeQueue.
 *
 * @param buffer Pointer to the incoming raw message buffer.
 * @return true if parsing and queueing were successful, false otherwise.
 */
bool process_income_message(const char* buffer)
{
    if (!buffer) {
#ifdef DEBUG        
        std::cerr << "[Error] Buffer is null\n";
#endif        
        return false;
    }

    if (buffer[0] != 0x1A || buffer[1] != device_type || buffer[TOTAL_SIZE - 1] != 0x1C) {
#ifdef DEBUG
        std::cerr << "[Error] Invalid buffer format\n";
        std::cerr << "[Debug] Raw buffer bytes: ";
        for (int i = 0; i < TOTAL_SIZE; ++i) {
            std::cerr << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
                      << (static_cast<uint8_t>(buffer[i])) << " ";
        }
        std::cerr << std::dec << "\n";
#endif
        return false;
    }

    constexpr size_t payload_length = ANALOG_INPUT_PAYLOAD_SIZE;
    const char* payload_start = buffer + 2;
  
    std::vector<uint8_t> frame(payload_start, payload_start + payload_length);
    receiveframeQueue.push(frame);
#ifdef DEBUG
    std::cout << "[TCP] Received new frame from Analog Input:\n";
    
    constexpr int GROUP_COUNT = 4;
    constexpr int GROUP_SIZE = 7; // 1 byte for pairing + 6 ASCII chars
    
    for (int i = 0; i < GROUP_COUNT; ++i) {
        int base = i * GROUP_SIZE;
        uint8_t pairing = frame[base];
    
        std::string value_str(frame.begin() + base + 1, frame.begin() + base + 7);
        float value = 0.0;
    
        // Convert "00.000" string to float
        try {
            value = std::stof(value_str);
        } catch (...) {
            std::cerr << "[Warning] Invalid ASCII number in group " << i << ": " << value_str << "\n";
        }
    
        std::cout << "Group " << i << ": "
                  << (pairing ? "Paired (1)" : "No pair (0)") << "  "
                  << value_str << " (=" << value << ")\n";
    }
#endif
    return true;
}


/**
 * @brief Processes analog input sources and updates analog outputs accordingly.
 *
 * This function retrieves the latest analog input frame from `receiveframeQueue`,
 * maps and transforms input values based on current output configuration,
 * and pushes the resulting analog output values into `hexdataDacQueue`.
 * 
 * It handles multiple data sources including:
 * - Remote paired analog inputs
 * - Constant values
 * - External values (HTTP/MQTT/Modbus/etc.)
 *
 * Value processing includes offset/gain adjustment and optional calibration.
 * If an output value has changed, it updates the local MySQL database
 * to reflect new `hex_value`, `set_value`, and/or `actual_value`.
 *
 * Retains previous hex values if:
 * - No new input is available
 * - Retain mode is enabled and pairing is disconnected
 * 
 * @note Outputs unchanged values as `0xFFFF`, or `0x0000` when source is missing and retain is disabled.
 * @note Skips processing invalid or unpaired input values.
 * @note Sleeps briefly (50 ms) if no update is needed and no new input is received.
 * 
 * @warning Assumes database access is always on localhost with root access.
 */
void process_analog_sources_and_update_outputs(void)
{
    static std::array<uint16_t, 4> prev_hex = {0};
    static std::array<float, 4> prev_input_value = {0.0f};
    static std::array<unsigned char, 4> prev_isPaired = {0};
    static bool first_time = true;

    static std::array<float, 4> input_analog_value = {0.0f};
    std::array<float, 4> set_value = {0.0f};
    std::array<unsigned char, 4> isPaired = {0};

    auto vec_opt = receiveframeQueue.try_pop();
    if (vec_opt) {
        const std::vector<uint8_t>& vec = *vec_opt;
        for (int i = 0; i < TOTAL_GROUPS; ++i) {
            const uint8_t* ptr = vec.data() + i * GROUP_DATA_SIZE;
            isPaired[i] = ptr[0];

            if (isPaired[i]) {
                char str_value[7] = {0};
                std::memcpy(str_value, ptr + 1, 6);
                try {
                    input_analog_value[i] = std::stof(str_value);
                } catch (...) {
#ifdef DEBUG
                    std::cerr << "[Warning] Invalid analog input string for group " << i 
                              << ": \"" << str_value << "\"\n";
#endif
                    isPaired[i] = 0;
                }
            }
        }
        prev_input_value  = input_analog_value;
        prev_isPaired = isPaired;
    } else {
        input_analog_value = prev_input_value;
        isPaired = prev_isPaired;
#ifdef DEBUG
        std::cerr << "[Info] No new frame, reusing previous analog input values.\n";
#endif
    }
    
    std::vector<std::string> queries;
    std::vector<uint8_t> hexVec;
    hexVec.reserve(MAXNUM_ANALOG_OUTPUT * 2);
    queries.reserve(MAXNUM_ANALOG_OUTPUT);

    bool need_db = false;

    auto retain_previous_hex = [&hexVec]() {
        hexVec.push_back(0xFF);
        hexVec.push_back(0xFF);
    };
    
    auto reset_hex = [&hexVec]() {
        hexVec.push_back(0x00);
        hexVec.push_back(0x00);
    };

    for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; ++i) {
        AnalogOutputConfig* conf = &analog_output_configs[i];
        float value = 0.0f;

        // Determine the value
        if (conf->src_cfg.source == 0) {
            if (pairo.connection) {
                //if (isPaired[i]) {
                    if (conf->src_cfg.mapping_input < MAXNUM_ANALOG_OUTPUT + 1) 
                        value = input_analog_value[conf->src_cfg.mapping_input-1];    
                    else 
                        value = 0.0;
                //} else {
                //    value = 0.0;
                //}
            } else {
                if (conf->enable_retain) {
                    if (conf->src_cfg.mapping_input < MAXNUM_ANALOG_OUTPUT + 1) 
                        value = prev_input_value[conf->src_cfg.mapping_input-1];    
                    else 
                        value = 0.0;
                } else {
                    value = 0.0;                  
                }
            }
#ifdef DEBUG
            std::cerr << "[Debug] AO[" << i << "] Source=0 (Remote pair), value=" << value << "\n";
#endif
        } else if (conf->src_cfg.source == 1) {
            value = conf->src_cfg.constant_value;
#ifdef DEBUG
            std::cerr << "[Debug] AO[" << i << "] Source=1 (Constant), const_value=" 
                      << conf->src_cfg.constant_value << "\n";
#endif
        } else {  
            value = conf->set_value;
#ifdef DEBUG
            std::cerr << "[Debug] AO[" << i << "] Source=2+ (External/API/etc), set_value=" 
                      << conf->set_value << "\n";
#endif
        }
        
        if (conf->src_cfg.source == 2 && conf->set_cali) {
            hexVec.push_back(conf->cali_set_value & 0xFF);
            hexVec.push_back((conf->cali_set_value >> 8) & 0xFF); 

#ifdef DEBUG
            std::cerr << "[Debug] AO[" << i << "] Source=2 with calibration set. "
                      << "cali_set_value=" << conf->cali_set_value << " (hex: 0x"
                      << std::hex << conf->cali_set_value << std::dec << ")\n";
#endif

            continue;
        }
        
        set_value[i] = value;
        
        // Apply offset and gain
        if (conf->adj_cfg.offset_enabled) {
            value += conf->adj_cfg.offset_adjustment;
#ifdef DEBUG
            std::cerr << "[Debug] AO[" << i << "] Offset applied: " << conf->adj_cfg.offset_adjustment 
                      << ", new value=" << value << "\n";
#endif
        }
        if (conf->adj_cfg.gain_enabled) {
            value *= conf->adj_cfg.gain_adjustment;
#ifdef DEBUG
            std::cerr << "[Debug] AO[" << i << "] Gain applied: " << conf->adj_cfg.gain_adjustment 
                      << ", new value=" << value << "\n";
#endif
        }

        float scaledMin = (device_type == 0 && conf->enable_calibration) ? 4.0f : 0.0f;
        float scaledMax = (device_type == 0) ? 20.0f : 10.0f;
        uint32_t calMin = conf->enable_calibration ? conf->calibration_min : 0x0;
        uint32_t calMax = conf->enable_calibration ? conf->calibration_max : 0x7FFF;

        uint16_t hexValue = compute_calibrated_hex_value(value, calMin, calMax, scaledMin, scaledMax);

#ifdef DEBUG
        std::cerr << "[Debug] AO[" << i << "] Computed hexValue=" << hexValue
                  << " from value=" << value
                  << " (scaledMin=" << scaledMin << ", scaledMax=" << scaledMax
                  << ", calMin=" << calMin << ", calMax=" << calMax << ")\n";
#endif
        
        if (hexValue == prev_hex[i] && !first_time) {
            retain_previous_hex();
            continue;
        }
        
        prev_hex[i] = hexValue;
        need_db = true;
        
        hexVec.push_back(static_cast<uint8_t>(hexValue & 0xFF));
        hexVec.push_back(static_cast<uint8_t>((hexValue >> 8) & 0xFF));
        
        std::ostringstream oss;
        if (conf->src_cfg.source == 0) {
            oss << "UPDATE analog_output SET hex_value=" << hexValue
                << ", set_value=" << std::fixed << std::setprecision(3) << set_value[i]
                << ", actual_value=" << std::fixed << std::setprecision(3) << value
                << " WHERE id=" << (i + 1) << ";";
        } else {
            oss << "UPDATE analog_output SET hex_value=" << hexValue
                << ", actual_value=" << std::fixed << std::setprecision(3) << value
                << " WHERE id=" << (i + 1) << ";";    
        }
        queries.emplace_back(oss.str());
    }
    
    first_time = false;
    hexdataDacQueue.push(hexVec);
    
    if (!need_db) {
        if (!vec_opt.has_value()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        return;
    }
   
    MYSQL mysql;
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
#ifdef DEBUG
        std::cerr << "[Error] MySQL connection failed: " << mysql_error(&mysql) << "\n";
#endif
        mysql_close(&mysql);
        return;
    }

    for (const auto& q : queries) {
        if (mysql_query(&mysql, q.c_str()) != 0) {
#ifdef DEBUG            
            std::cerr << "[MySQL Error] Query failed: " << mysql_error(&mysql)
                      << "\nQuery: " << q << "\n";
#endif                      
        } else {
#ifdef DEBUG
            std::cerr << "[Debug] MySQL query executed: " << q << "\n";
#endif
        }
    }
    mysql_close(&mysql);
    return;
}

/**
 * @brief Logs actual analog output values to historical tables.
 *
 * This function reads the current `actual_value` fields from the `analog_output` table
 * (for IDs 1 to 4 corresponding to 4 analog channels), and conditionally logs those
 * values into corresponding historical tables:
 *
 *   - analog_output_ch1
 *   - analog_output_ch2
 *   - analog_output_ch3
 *   - analog_output_ch4
 *
 * A new record is inserted into a historical table **only if**:
 *   - The value has changed significantly (difference > 1e-3), AND
 *   - At least 30 minutes have passed since the last logged value for that channel.
 *
 * This mechanism ensures minimal database writes while maintaining a meaningful
 * history of output trends. It is intended to be called periodically, e.g., from
 * a background thread every 1 hour.
 */
 
void update_analog_output_history() {
    static bool firsttime = true;
    MYSQL mysql;
    
    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, NULL, 0)) {
        return;
    }

    // Fetch actual_value from analog_output
    std::array<float, 4> current_values = {0.0f};
    if (mysql_query(&mysql, "SELECT id, actual_value FROM analog_output ORDER BY id ASC LIMIT 4") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                int id = std::atoi(row[0]);
                float val = std::atof(row[1]);
                if (id >= 1 && id <= 4) {
                    current_values[id - 1] = val;
                }
            }
            mysql_free_result(res);
        }
    } else {
        mysql_close(&mysql);
        return;
    }
    
    int period_mins = 0;  // initialize with default or fallback value

    if (mysql_query(&mysql, "SELECT value FROM record_period LIMIT 1") == 0) {
        MYSQL_RES* res = mysql_store_result(&mysql);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                period_mins = std::atoi(row[0]);
            }
            mysql_free_result(res);
        }
    } else {
        mysql_close(&mysql);
    }
    
    // Protect against invalid period values
    if (period_mins <= 0) {
        mysql_close(&mysql);
        return;
    }

    //mysql_query(&mysql, "SELECT NOW() AS current_datetime;");
    
    // Insert and prune history tables
    for (int i = 0; i < 4; ++i) {
        std::ostringstream insert_oss, delete_oss;
        std::string table = "analog_output_ch" + std::to_string(i + 1);

        // Insert new record
        insert_oss << "INSERT INTO " << table
                   << " (voltage_value, record_time) VALUES ("
                   << std::fixed << std::setprecision(3) << current_values[i]
                   << ", NOW());";

        if (mysql_query(&mysql, insert_oss.str().c_str()) != 0) {
            continue;
        }
        
        if (firsttime) {
            // Get the ID of the newly inserted row
            my_ulonglong last_id = mysql_insert_id(&mysql);
            
            // Delete the newly inserted row
            delete_oss << "DELETE FROM " << table
                       << " WHERE id = " << last_id << ";";
            
            mysql_query(&mysql, delete_oss.str().c_str());
        }
        
        delete_oss.str("");
        delete_oss.clear();

        // Keep only the latest 24 rows
        delete_oss << "DELETE FROM " << table
                   << " WHERE id NOT IN ("
                   << "SELECT id FROM (SELECT id FROM " << table
                   << " ORDER BY record_time DESC LIMIT 24) AS t);";

        mysql_query(&mysql, delete_oss.str().c_str());
    }
    
    if (firsttime) 
        firsttime = false;
    
    // Sleep loop with period-change detection
    constexpr int MAX_SLEEP_SECONDS = 10;
    int total_sleep_seconds = period_mins * 60;
    int slept_seconds = 0;
    
    while (slept_seconds < total_sleep_seconds) {
        int sleep_duration = std::min(MAX_SLEEP_SECONDS, total_sleep_seconds - slept_seconds);
        std::this_thread::sleep_for(std::chrono::seconds(sleep_duration));
        slept_seconds += sleep_duration;
        
        bool period_changed = false;
        if (mysql_query(&mysql, "SELECT period FROM updated LIMIT 1") == 0) {
            MYSQL_RES* res = mysql_store_result(&mysql);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                if (row && row[0]) {
                    period_changed = (std::atoi(row[0]) == 1);
                }
                mysql_free_result(res);
            }
        } else {
#ifdef DEBUG
            std::cerr << "[MySQL Error] SELECT failed in has_period_changed(): " << mysql_error(&mysql) << std::endl;
#endif
        }
        
        if (period_changed) {
            if (mysql_query(&mysql, "UPDATE updated SET period = 0")) {
#ifdef DEBUG
                std::cerr << "[MySQL Error] UPDATE failed in reset_period_flag(): " << mysql_error(&mysql) << std::endl;
#endif
            }
#ifdef DEBUG
            std::cout << "[Info] Period changed during sleep, exiting early.\n";
#endif
            break;
        }
    }
    
    mysql_close(&mysql);
    return;
}



/**
 * @brief Thread function to periodically invoke update_analog_output_history().
 *
 * This function should be run in a background thread. It continuously loops
 * while the `running` flag is true, calling `update_analog_output_history()` every
 * 10 minutes (600 seconds).
 *
 * Make sure `running` is a global or shared atomic boolean variable that controls
 * when the thread should stop.
 */
void update_analog_output_history_thread()
{
    while (running)
    {
        update_analog_output_history();
    }
}

/**
 * @brief  Retrieve pairing parameters from the MySQL database and update the global 'pairo' structure.
 * 
 *         This function connects to the 'smart_db' database, queries the 'pair_o' table, and updates
 *         the global `pairo` struct with the retrieved values. Before updating, it saves a copy of
 *         the current `pairo` and compares each field to determine if any value has changed.
 * 
 * @return true  If any field in `pairo` has been changed compared to the previous values.
 * @return false If all fields remain the same or if the database connection/query fails.
 */
#if 0 
bool get_pair_para(void)
{
    MYSQL       mysql;
    MYSQL_RES   *res;
    MYSQL_ROW   row;
    bool        changed = false;

    // Backup current values
    pairo_t old = pairo;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", NULL, 3306, NULL, 0)) {
        mysql_close(&mysql);
        return false;
    }

    mysql_query(&mysql, "USE smart_db;");

    if (mysql_query(&mysql, "SELECT * FROM pair_o;") == 0) {
        res = mysql_store_result(&mysql);
        if (res != NULL) {
            row = mysql_fetch_row(res);
            if (row) {
                // Assign with null checks and defaults
                pairo.pair      = (row[0] != NULL) ? (unsigned char)atoi(row[0]) : 0;
                pairo.type      = (row[1] != NULL) ? (unsigned char)atoi(row[1]) : 0;
                strcpy(pairo.remoteip, (row[2] != NULL) ? row[2] : "192.168.1.204");
                pairo.tcpport   = (row[3] != NULL) ? atoi(row[3]) : 6402;
                pairo.crypto    = (row[4] != NULL) ? (unsigned char)atoi(row[4]) : 0;
                pairo.alarm     = (row[5] != NULL) ? (unsigned char)atoi(row[5]) : 0;

                // Optional fields: retain/connection, if exist in your table (add safety checks)
                if (row[7] != NULL)
                    pairo.retain = (unsigned char)atoi(row[7]);

                // Compare with old values
                if (pairo.pair        != old.pair        ||
                    pairo.type        != old.type        ||
                    pairo.crypto      != old.crypto      ||
                    strcmp(pairo.remoteip, old.remoteip) != 0 ||
                    pairo.tcpport     != old.tcpport)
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
 * @see pairo_t
 * @see MAX_SERVER_IPS
 * @see IP_ADDR_LENGTH
 */
bool get_pair_para(void)
{
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    bool changed = false;

    // Backup the current values
    pairo_t old = pairo;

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
                strcpy(pairo.remoteip, (row[2] != NULL) ? row[2] : "192.168.1.204");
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

/**
 * @brief Checks the link status of a given network interface.
 *
 * This function reads the content of the specified `operstate` sysfs file 
 * (e.g., "/sys/class/net/eth0/operstate") to determine whether the interface 
 * is up or down. It returns `1` if the state is "up", otherwise returns `0`.
 *
 * @param interface Path to the operstate file of the network interface.
 * @return int 1 if the interface is up, 0 if down or an error occurred.
 */

int get_link_status(const char *interface) {
    FILE *fp;
    char state[16];

    // Open the operstate file
    fp = fopen(interface, "r");
    if (fp == NULL) {
       // perror("Error opening file");
        return 0;
    }

    // Read the state
    if (fgets(state, sizeof(state), fp) != NULL) {
        // Remove the trailing newline character
        state[strcspn(state, "\n")] = '\0';
        //dbg_printf("Interface %s is %s\n", interface, state);
    } else {
        //dbg_perror("Error reading file");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    // Return 1 if the interface is up, otherwise 0
    return (strcmp("up", state) == 0) ? 1 : 0;
}

/**
 * @brief Checks if a network cable is plugged into eth0 or eth1.
 *
 * This function reads the operational state of two Ethernet interfaces,
 * `eth0` and `eth1`, using the sysfs entries at:
 * - /sys/class/net/eth0/operstate
 * - /sys/class/net/eth1/operstate
 *
 * It returns `1` if either interface reports a link status of "up",
 * indicating a cable is connected, or `0` if both are down.
 *
 * @return int 1 if a cable is plugged into eth0 or eth1, 0 otherwise.
 */

int cable_is_pluged(void) {
    int link0 = get_link_status("/sys/class/net/eth0/operstate");
    int link1 = get_link_status("/sys/class/net/eth1/operstate");

    // Return 1 if either eth0 or eth1 is up
    return link0 || link1;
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

        dbg_printf("[DEBUG] Scanning interface: %s (DB id=%d)\n", ifname, id);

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

        dbg_printf("[DEBUG] Raw speed = %d Mbps, duplex = %s\n",
               speed, (duplex == DUPLEX_FULL ? "FULL" : "HALF"));

        int value = 0;
        if (speed == 1000 && duplex == DUPLEX_FULL) value = 5;
        else if (speed == 100 && duplex == DUPLEX_FULL) value = 4;
        else if (speed == 100 && duplex == DUPLEX_HALF) value = 3;
        else if (speed == 10 && duplex == DUPLEX_FULL) value = 2;
        else if (speed == 10 && duplex == DUPLEX_HALF) value = 1;
        else if (speed == SPEED_UNKNOWN) value = 6;

        dbg_printf("[DEBUG] Mapped speed value = %d, previous value = %d\n",
               value, prev_values[i]);

        if (prev_values[i] != value) {
            char query[256];
            snprintf(query, sizeof(query),
                     "UPDATE network SET speed=%d WHERE id=%d", value, id);
            mysql_query(&mysql, query);
            prev_values[i] = value;
        } 
    }
    mysql_close(&mysql);
    return;
}



/**
 * @brief Fetches analog output configuration for up to 4 outputs from the database
 *        and updates the global analog_output_configs array.
 *
 * Connects to MySQL database `smart_db`, queries the `analog_output` table ordered by ID,
 * and fills in each corresponding `AnalogOutputConfig` structure with source, adjustment,
 * calibration, threshold, and output display values.
 */
void get_analog_output_conf(void)
{
    MYSQL mysql;
    MYSQL_RES *res = nullptr;
    MYSQL_ROW row;
    unsigned char i = 0;

    mysql_init(&mysql);
    if (!mysql_real_connect(&mysql, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
#ifdef DEBUG
        std::cerr << "[Error] MySQL connection failed: " << mysql_error(&mysql) << "\n";
#endif
        mysql_close(&mysql);
        return;
    }
    
    // Fetch the device_type from the 'device' table (used elsewhere in code)
    if (mysql_query(&mysql, "SELECT device_type FROM device LIMIT 1") == 0)
    {
        res = mysql_store_result(&mysql);
        if (res != nullptr)
        {
            row = mysql_fetch_row(res);
            if (row)
            {
                // Convert the string to unsigned char and store in device_type
                device_type = static_cast<unsigned char>(atoi(row[0]));
            }
        }
        mysql_free_result(res);  // Free the result set
    }
    
    if (mysql_query(&mysql, "SELECT * FROM analog_output ORDER BY id ASC LIMIT 4;") != 0) {
#ifdef DEBUG
        std::cerr << "[Error] MySQL query failed: " << mysql_error(&mysql) << "\n";
#endif
        mysql_close(&mysql);
        return;
    }

    res = mysql_store_result(&mysql);
    if (!res || mysql_num_fields(res) < 23) {
#ifdef DEBUG
        std::cerr << "[Error] Result set is null or incomplete.\n";
#endif
        if (res) mysql_free_result(res);
        mysql_close(&mysql);
        return;
    }

    while ((row = mysql_fetch_row(res)) && i < MAXNUM_ANALOG_OUTPUT) {
        AnalogOutputConfig* conf = &analog_output_configs[i];

        snprintf(conf->name, sizeof(conf->name), "%s", row[1] ? row[1] : "");
        snprintf(conf->note, sizeof(conf->note), "%s", row[2] ? row[2] : "");

        conf->src_cfg.source        = row[3] ? atoi(row[3]) : 0;
        conf->src_cfg.mapping_input = row[4] ? atoi(row[4]) : 0;

        try {
            conf->src_cfg.constant_value = row[5] ? std::stof(row[5]) : 0.0f;
        } catch (...) {
            conf->src_cfg.constant_value = 0.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid constant_value in row[5]\n";
#endif
        }

        conf->adj_cfg.offset_enabled = row[6] ? atoi(row[6]) : 0;
        try {
            conf->adj_cfg.offset_adjustment = row[7] ? std::stof(row[7]) : 0.0f;
        } catch (...) {
            conf->adj_cfg.offset_adjustment = 0.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid offset_adjustment in row[7]\n";
#endif
        }

        conf->adj_cfg.gain_enabled = row[8] ? atoi(row[8]) : 0;
        try {
            conf->adj_cfg.gain_adjustment = row[9] ? std::stof(row[9]) : 1.0f;
        } catch (...) {
            conf->adj_cfg.gain_adjustment = 1.0f;
#ifdef DEBUG
            std::cerr << "[Warning] Invalid gain_adjustment in row[9]\n";
#endif
        }

        conf->enable_email_alert = row[10] ? atoi(row[10]) : 0;
        conf->enable_snmp_trap   = row[11] ? atoi(row[11]) : 0;
        conf->enable_retain      = row[12] ? atoi(row[12]) : 0;

        conf->threshold_low  = row[14] ? atof(row[14]) : 0.0f;
        conf->threshold_high = row[15] ? atof(row[15]) : 0.0f;

        if (row[16]) conf->threshold_start_time = row[16];
        if (row[17]) conf->threshold_end_time   = row[17];

        conf->enable_calibration = row[18] ? atoi(row[18]) : 0;
        conf->set_cali           = row[19] ? atoi(row[19]) : 0;
        conf->cali_set_value     = row[20] ? atoi(row[20]) : 0;
        
        conf->calibration_min    = row[21] ? atoi(row[21]) : 0;
        conf->calibration_max    = row[22] ? atoi(row[22]) : 0;
        //conf->hex_value          = row[21] ? atoi(row[21]) : 0;
        if (conf->src_cfg.source == 1) { // constant source
            float value = conf->src_cfg.constant_value;
            if (conf->adj_cfg.offset_enabled) value += conf->adj_cfg.offset_adjustment;
            if (conf->adj_cfg.gain_enabled)   value *= conf->adj_cfg.gain_adjustment;
            conf->actual_value = value;
            conf->set_value = conf->src_cfg.constant_value;
        } else {
            conf->set_value = row[24] ? atof(row[24]) : 0.0f;
            conf->actual_value = row[25] ? atof(row[25]) : 0.0f;
        }
        ++i;
    }

    mysql_free_result(res);
    mysql_close(&mysql);
}

/**
 * @brief Thread function that continuously transmits a fixed 10-byte frame over UART.
 * 
 * Opens and configures the UART device at 8 Mbps, then repeatedly sends the frame
 * until the `running` flag is cleared. Logs errors on UART open or write failures.
 */
/**
 * @brief Thread function to transmit fixed-size 10-byte frames over UART.
 * 
 * Fetches 8-byte data vectors from a thread-safe queue, wraps them with start (0x1A) and end (0x1C) markers,
 * and sends the resulting 10-byte frame over UART. If the queue is empty, retransmits the last sent frame.
 */
void uart_transmitter_thread()
{
    const char* device = "/dev/ttySTM2";
#ifdef DEBUG    
    std::cerr << "[UART] Opening device: " << device << std::endl;
#endif
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
#ifdef DEBUG
        std::cerr << "[UART] Error opening UART device '" << device << "': " << strerror(errno) << std::endl;
#endif
        return;
    }

    configure_serial_port_8mbps(fd);

    // Initialize last_frame with a default frame: start(0x1A), 8 bytes of 0x00, end(0x1C)
    static std::array<uint8_t, 10> last_frame = {0x1A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1C};


    while (running) {
        auto data_opt = hexdataDacQueue.try_pop();
        if (data_opt && data_opt->size() == 8) {
            const std::vector<uint8_t>& data_vec = *data_opt;

            // Build and send new frame
            last_frame[0] = 0x1A; // Start marker
            std::copy(data_vec.begin(), data_vec.end(), last_frame.begin() + 1);
            last_frame[9] = 0x1C; // End marker

            ssize_t bytes_written = write(fd, last_frame.data(), last_frame.size());
            if (bytes_written < 0) {
#ifdef DEBUG                
                std::cerr << "[UART] Write error: " << strerror(errno) << std::endl;
#endif                
            } else {
#ifdef DEBUG                
                std::cerr << "[UART] Wrote new frame (" << bytes_written << " bytes)" << std::endl;
#endif                
            }
        } else {
            // No new data: resend last frame
            ssize_t bytes_written = write(fd, last_frame.data(), last_frame.size());
#ifdef DEBUG
            if (bytes_written < 0) {
                std::cerr << "[UART] Write error (resend): " << strerror(errno) << std::endl;
            } else {
                std::cerr << "[UART] Resent last frame (" << bytes_written << " bytes)" << std::endl;
            }
#endif
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    std::cerr << "[UART] Exiting transmission loop and closing device." << std::endl;
    close(fd);
}



/**
 * @brief Continuously processes analog output sources (paired inputs or local constants),
 *        computes calibrated DAC values, builds the output frame, and sends it to the FPGA via UART.
 *        Runs in its own thread as long as the `running` flag is true.
 */
void analog_output_processing_thread()
{
    while (running)
    {
        process_analog_sources_and_update_outputs();
    }
}

/**
 * @brief Handles incoming analog input pairing messages over TCP in a blocking loop.
 *        Waits for new data via `pairing_analog_input()`. Adjusts sleep duration
 *        based on the current pairing status (`pairo.pair`).
 *        This thread runs continuously while `running` is true.
 */
void pairing_analog_input_thread()
{
    while (running)
    {
        pairing_analog_input();  // blocking call
        if (pairo.pair == 1)
            //usleep(5000); // sleep 5 ms
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        else 
            std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    }
}

/**
 * @brief Periodically refreshes configuration, processes measurements,
 *        and manages alarm logging and email connections every 1.5 seconds.
 *        Runs continuously while `running` is true.
 */
void configuration_refresh_and_alarm_thread()
{
    // Create alarm monitor instance
    alarmMonitor = std::make_unique<MultiChannelAlarmMonitor>(analog_output_configs);

    while (running)
    {
        bool updated = get_pair_para();
        isconnectable = cable_is_pluged();
        if (updated || !isconnectable) {
            pairo.connection = 0;
            pairing_changed = true;  // notify other threads
        }
        // 1. Refresh latest configurations
        get_pair_para();
        get_analog_output_conf();
        
        // 2. Process all channel measurements for alarms
        alarmMonitor->process_all_measurements();
        
        // 3. Handle alarm log and email connections
        alarm_monitor_connection();
        
        scan_and_update_speeds();

        // Sleep 1.5 seconds before next cycle
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}


int main()
{
    init_app();
    
    std::thread t1(pairing_analog_input_thread);
    std::thread t2(configuration_refresh_and_alarm_thread);
    std::thread t3(analog_output_processing_thread);
    std::thread t4(uart_transmitter_thread);
    std::thread t5(update_analog_output_history_thread);

    t1.join();
    t2.join();
    t3.join();
    t4.join();
    t5.join();

    return 0;
}


  

