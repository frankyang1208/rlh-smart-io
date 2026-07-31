#ifndef RLH_PAIRING_ANALOG_INPUT_H 
#define RLH_PAIRING_ANALOG_INPUT_H 

/* ============================================================
 *  C++ Standard Library
 * ============================================================ */
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <map>
#include <queue>
#include <array>
#include <memory>
#include <optional>
#include <mutex>
#include <condition_variable>
#include <cmath>

/* ============================================================
 *  C Standard Library
 * ============================================================ */
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <cctype>

#include <map>
#include <set>
#include <chrono>
#include <thread>
#include <atomic>
#include <vector>
#include <mutex>
#include <string>

/* ============================================================
 *  POSIX / Linux System Headers
 * ============================================================ */
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <poll.h>
#include <pthread.h>
#include <getopt.h>
#include <termios.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <sys/epoll.h>
#include <sys/select.h>
#include <sys/param.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <ifaddrs.h>

/* ============================================================
 *  Linux Specific
 * ============================================================ */
#include <linux/sockios.h>
#include <linux/ethtool.h>

/* ============================================================
 *  DNS / Resolver
 * ============================================================ */
#include <resolv.h>

/* ============================================================
 *  OpenSSL
 * ============================================================ */
#include <openssl/bio.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

/* ============================================================
 *  MySQL
 * ============================================================ */
#include <mysql.h>

/* ============================================================
 *  UI / Terminal
 * ============================================================ */
#include <curses.h>

// using namespace std;

/* ============================================================
 *  termios2 compatibility
 * ============================================================ */
#ifndef TCGETS2
#define TCGETS2 0x802c542a
#endif

#ifndef TCSETS2
#define TCSETS2 0x402c542b
#endif

#ifndef BOTHER
#define BOTHER 0x1000
#endif

struct termios2 {
    unsigned int c_iflag;
    unsigned int c_oflag;
    unsigned int c_cflag;
    unsigned int c_lflag;
    unsigned char c_line;
    unsigned char c_cc[19];
    unsigned int c_ispeed;
    unsigned int c_ospeed;
};


/* ============================================================
 *  Debug Macros
 * ============================================================ */
// #define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, ...) std::printf(fmt, ##__VA_ARGS__)
#define dbg_perror(msg)      std::perror(msg)
#else
#define dbg_printf(fmt, ...)
#define dbg_perror(msg)
#endif


/* ============================================================
 *  Constants & Macros
 * ============================================================ */
#define MAX_INPUT                    255
#define GPIO_SET                     1
#define GPIO_GET                     0
#define GPIO_CLEAR                   0
#define GPIO_IN                      0
#define GPIO_OUT                     1
#define MAXNUM_ANALOG_INPUT          4
#define GPIO_MAXNUM_OUTPUT           8
                                     
#define TOTAL_GROUPS                 4
#define GROUP_DATA_SIZE              7  
#define TOTAL_SIZE                   (1 + 1 + (TOTAL_GROUPS * GROUP_DATA_SIZE) + 1)  // 31 bytes
#define MESSAGE_BUFFER_SIZE          31
#define ANALOG_INPUT_PAYLOAD_SIZE    28
                                     
#define FILE_NAME_MAX                100
#define SYSTEM_DELAY_RESET           10
#define CHECK_RECENT_UPDATED_PEROID  2 

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* ============================================================
 *  Certificates
 * ============================================================ */
#define CACERT      "/etc/ssl/input/certs/ca.crt"  
#define MYCERTF     "/etc/ssl/input/certs/client.crt"
#define MYKEYF      "/etc/ssl/input/certs/client.key"

/* ============================================================
 *  GPIO Definitions
 * ============================================================ */
#define ALARM_PORT   73   // PE9
#define SYSTEM_LED   126  // PH14

#define ALARM_PORTS  "PE9"
#define SYSTEM_LEDS  "PH14"

const char *gpio_alarm_s[]  = { ALARM_PORTS };
const char *gpio_sysled_s[] = { SYSTEM_LEDS };

/* ============================================================
 *  Global Variables
 * ============================================================ */
unsigned char device_type = 0; 

std::atomic<bool> rx_new_data(true);

std::map<int,long> map_ssl_socket;

std::atomic<bool> pairing_changed{false};

char message_buffer[MESSAGE_BUFFER_SIZE];  // Global message buffer

std::atomic<bool> running(true);

constexpr uint64_t LOST_CONNECTION_MILLISECONDS = 2500;


/* ============================================================
 *  Pairing Configuration
 * ============================================================ */
#define MAX_SERVER_IPS               12
#define IP_ADDR_LENGTH               20  // Enough for IPv4 addresses (15 chars + null terminator) 
 
typedef struct
{
    unsigned char pair;
    unsigned char type;
    unsigned char crypto;
    char remoteip[20];
    int  tcpport;
    unsigned char connection;
    unsigned char alarm;
    
    // Server IP list for when type is server mode
    char server_ip_list[MAX_SERVER_IPS][IP_ADDR_LENGTH];  // Array to hold up to 12 IPs
    unsigned char server_ip_count;  // Current number of IPs in the list (0-12)
} t_pairai;
t_pairai pairai;


/* ============================================================
 *  Analog Input Configuration
 * ============================================================ */
typedef struct
{
    char inputName[101];                      // Name of the analog input
    char description[200];                    // Description or note for the input
    unsigned char isPaired;                   // Whether the input is paired with another
    unsigned char enableEmailAlert;           // Enable email alerts
    unsigned char enableSnmpTrap;             // Enable SNMP trap notifications
    unsigned char enableCalibration;          // Enable calibration
    std::string thresholdStartTime;           // Threshold monitoring start time (format: "hh:mm:ss")
    std::string thresholdEndTime;             // Threshold monitoring end time (format: "hh:mm:ss")
    float thresholdLow;                    // Low threshold value
    float thresholdHigh;                   // High threshold value
    uint32_t calibrationMin;                  // Minimum calibration value
    uint32_t calibrationMax;                  // Maximum calibration value
    uint32_t caliDecimalValue;                   // After calibraded decimal value
} AnalogInputConfig;

AnalogInputConfig analogInputConfigs[MAXNUM_ANALOG_INPUT];


/* ============================================================
 *  Thread-safe Queue
 * ============================================================ */
template <typename T>
class ThreadSafeVectorQueue {
public:
    ThreadSafeVectorQueue(size_t max_size, size_t expected_vector_size)
        : max_size_(max_size), expected_vector_size_(expected_vector_size) {}

    // Add vector to the queue (drops oldest if full)
    void push(const std::vector<T>& vec) {
        if (vec.size() != expected_vector_size_) {
            std::cerr << "[Error] Vector size must be exactly "
                      << expected_vector_size_ << " bytes, but got "
                      << vec.size() << " bytes.\n";
            return;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.size() >= max_size_) {
            queue_.pop();  // drop the oldest one
        }
        queue_.push(vec);
        cond_.notify_one();
    }

    // Try to pop a vector from the queue (non-blocking)
    std::optional<std::vector<T>> try_pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) return std::nullopt;
        auto vec = queue_.front();
        queue_.pop();
        return vec;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    size_t capacity() const {
        return max_size_;
    }

    size_t expected_vector_size() const {
        return expected_vector_size_;
    }

private:
    mutable std::mutex mutex_;
    std::queue<std::vector<T>> queue_;
    std::condition_variable cond_;
    const size_t max_size_;
    const size_t expected_vector_size_;
};

// Holds up to 20 vectors, each vector must be exactly 24 bytes
ThreadSafeVectorQueue<uint8_t> fpgaToDacQueue(20, 24);


/* ============================================================
 *  Alarm Monitoring Classes
 * ============================================================ */
class ChannelMonitor {
private:
    const AnalogInputConfig* configArray;  // 指向整个配置数组
    int channelIndex;                      // 当前通道的索引
   
    std::time_t current_start_time;
    std::time_t current_end_time;
    float current_min_value;
    float current_max_value;
    bool is_alarm_active;
    bool last_value_in_range;
    
    float last_alarm_value;                // 记录上次报警时的数值
    
    static constexpr float REALARM_DELTA = 1.5f;  // 重新报警的最小变化量


    const AnalogInputConfig* getConfig() const {
        return &configArray[channelIndex];
    }

    void update_configuration() {
        const AnalogInputConfig* configPtr = getConfig();
        std::time_t new_start = time_to_seconds(configPtr->thresholdStartTime);
        std::time_t new_end = time_to_seconds(configPtr->thresholdEndTime);
        
        if (new_start == current_start_time && 
            new_end == current_end_time &&
            configPtr->thresholdLow == current_min_value &&
            configPtr->thresholdHigh == current_max_value) {
            return; // 配置未变化
        }
        
        current_start_time = new_start;
        current_end_time = new_end;
        current_min_value = configPtr->thresholdLow;
        current_max_value = configPtr->thresholdHigh;
        
        if (is_alarm_active) {
            //clear_alarm();
            is_alarm_active = false;
            last_alarm_value = std::nanf(""); // 重置
        }
        last_value_in_range = false;
    }

    std::time_t time_to_seconds(const std::string& time_str) {
        int hours, minutes, seconds;
        sscanf(time_str.c_str(), "%d:%d:%d", &hours, &minutes, &seconds);
        return hours * 3600 + minutes * 60 + seconds;
    }
    
    float computeCalibratedValue(uint32_t measuredValue, uint32_t calibrationMin, uint32_t calibrationMax, float scaledMin, float scaledMax) {
        if (calibrationMax == calibrationMin) {
            return 0.0f; // Avoid divide-by-zero
        }
    
        float normalized = static_cast<float>(static_cast<int32_t>(measuredValue) - static_cast<int32_t>(calibrationMin)) /
                           static_cast<float>(calibrationMax - calibrationMin);
    
        float result = scaledMin + (scaledMax - scaledMin) * normalized;
        return (result < 0.0f) ? 0.0f : result;
    }

    void send_alarm(float value) {
        // 如果报警已激活，但数值变化不够大，则跳过
        if (is_alarm_active) {
            if (std::isnan(last_alarm_value) || fabs(value - last_alarm_value) < REALARM_DELTA) {
                #ifdef DEBUG
                std::cout << "[ALARM] Active, but value change too small, skipping." << std::endl;
                #endif
                return;
            }
            // 变化够大，继续发送新报警
        }

        const AnalogInputConfig* configPtr = getConfig();
        #ifdef DEBUG 
        std::cout << "[ALARM] " << configPtr->inputName 
                  << " value " << value 
                  << " exceeded threshold range [" 
                  << current_min_value << ", " << current_max_value << "]"
                  << std::endl;
        #endif
        // 1. 初始化并连接数据库
        MYSQL mysql;
        mysql_init(&mysql);
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)){
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        
        // 2. 检查邮件功能是否开启
        if (mysql_query(&mysql, "SELECT email FROM email_cnf FOR UPDATE;") == 0) {
            MYSQL_RES* res = mysql_store_result(&mysql);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                bool emailOn = (row && row[0]) ? atoi(row[0]) : false;
                mysql_free_result(res);
                
                if (emailOn && configPtr->enableEmailAlert) {
                    // 3. 检查当前邮件数量
                    mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;");
                    MYSQL_RES* countRes = mysql_store_result(&mysql);
                    int row_count = countRes ? atoi(mysql_fetch_row(countRes)[0]) : 0;
                    if (countRes) mysql_free_result(countRes);
                    
                    // 4. 清理旧邮件（保持最多20条）
                    if (row_count >= 20) {
                        char delQuery[100];
                        snprintf(delQuery, sizeof(delQuery), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                        mysql_query(&mysql, delQuery);
                    }
                    
                    // 5. 插入新报警邮件
                    char insertQuery[800];
                    snprintf(insertQuery, sizeof(insertQuery),
                        "INSERT INTO email_content(email_subject, body) "
                        "VALUES ('%s Alarm', 'Value %.2f exceeded threshold. \\n\\nNote: \\n%s\\n\\nRLH Industries Smart Analog Input Device')",
                        configPtr->inputName, value, configPtr->description);
                    mysql_query(&mysql, insertQuery);
                }
            }
        }
        
        if (configPtr->enableSnmpTrap) {
            char inserttrap[100]; 
            snprintf(inserttrap, sizeof(inserttrap), 
                     "UPDATE analog_input_trap SET trap=1, value=%06.3f, type=1 WHERE id=%d;",  
                     value, channelIndex+1);
            mysql_query(&mysql, inserttrap);            
        }
        
        // 3. 插入log
        {
            char insertLog[200];
            snprintf(insertLog, sizeof(insertLog), 
                     "insert into `event_log`(`log_text`) values('%s Alarm, Value %.2f exceeded threshold.');", 
                     configPtr->inputName, value);
            mysql_query(&mysql, insertLog); 
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");  
            dbg_printf("Insert Log into data done\n");            
        }

        // 6. 关闭数据库连接
        mysql_close(&mysql);  
        
        // 更新状态
        is_alarm_active = true;
        last_alarm_value = value;
    }
    
    void clear_alarm(float value) {
        if (!is_alarm_active) {
            #ifdef DEBUG
            std::cout << "[ALARM CLEARED] Not active, skipping." << std::endl;
            #endif
            return;
        }
        
        const AnalogInputConfig* configPtr = getConfig();
        #ifdef DEBUG
        std::cout << "[ALARM CLEARED] " << configPtr->inputName 
                  << " value returned to normal range." << std::endl;
        #endif
        // 1. 初始化并连接数据库
        MYSQL mysql;
        mysql_init(&mysql);
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)) {
            mysql_close(&mysql);  //close mysql connection
            return;
        }

        // 2. 检查邮件功能是否开启
        if (mysql_query(&mysql, "SELECT email FROM email_cnf FOR UPDATE;") == 0) {
            MYSQL_RES* res = mysql_store_result(&mysql);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                bool emailOn = (row && row[0]) ? atoi(row[0]) : false;
                mysql_free_result(res);
                
                if (emailOn && configPtr->enableEmailAlert) {
                    // 3. 检查当前邮件数量
                    mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;");
                    MYSQL_RES* countRes = mysql_store_result(&mysql);
                    int row_count = countRes ? atoi(mysql_fetch_row(countRes)[0]) : 0;
                    if (countRes) mysql_free_result(countRes);
                    
                    // 4. 清理旧邮件（保持最多20条）
                    if (row_count >= 20) {
                        char delQuery[100];
                        snprintf(delQuery, sizeof(delQuery), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
                        mysql_query(&mysql, delQuery);
                    }
                    
                    // 5. 插入新报警邮件
                    char insertQuery[800];
                    snprintf(insertQuery, sizeof(insertQuery),
                        "INSERT INTO email_content(email_subject, body) "
                        "VALUES ('%s Alarm Clear', 'Value %.2f was in threshold. \\n\\nNote: \\n%s\\n\\nRLH Industries Smart Analog Input Device')",
                        configPtr->inputName, value, configPtr->description);
                    mysql_query(&mysql, insertQuery);
                }
            }
        }
        
        if (configPtr->enableSnmpTrap) {
            char inserttrap[100]; 
            snprintf(inserttrap, sizeof(inserttrap), 
                     "UPDATE analog_input_trap SET trap=1, value=%06.3f, type=2 WHERE id=%d;",  
                     value, channelIndex+1);
            mysql_query(&mysql, inserttrap);            
        }
        
        // 3. 插入log
        {
            char insertLog[200];
            snprintf(insertLog, sizeof(insertLog), 
                     "insert into `event_log`(`log_text`) values('%s Alarm Clear, Value %.2f was in threshold.');", 
                     configPtr->inputName, value);
            mysql_query(&mysql, insertLog); 
            mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
        }

        // 6. 关闭数据库连接
        mysql_close(&mysql);  
        // 重置状态
        is_alarm_active = false;
        last_alarm_value = std::nanf("");
    }

public:
    ChannelMonitor(const AnalogInputConfig* configArray, int channelIndex)
        : configArray(configArray), channelIndex(channelIndex), 
          is_alarm_active(false), last_value_in_range(false) {
        const AnalogInputConfig* configPtr = getConfig();
        current_start_time = time_to_seconds(configPtr->thresholdStartTime);
        current_end_time = time_to_seconds(configPtr->thresholdEndTime);
        current_min_value = configPtr->thresholdLow;
        current_max_value = configPtr->thresholdHigh;
    }

    void process_measurement(std::time_t current_time) {
        update_configuration();
        const AnalogInputConfig* configPtr = getConfig();
        if (configPtr->enableEmailAlert || configPtr->enableSnmpTrap) {
            std::tm* time_info = std::localtime(&current_time);
            std::time_t time_in_day = time_info->tm_hour * 3600 + 
                                     time_info->tm_min * 60 + 
                                     time_info->tm_sec;
            
            bool in_time_window = (current_start_time <= current_end_time) ? 
                                 (time_in_day >= current_start_time && time_in_day <= current_end_time) :
                                 (time_in_day >= current_start_time || time_in_day <= current_end_time);
            bool in_value_range;                     
            if (in_time_window) {
                in_value_range = (configPtr->caliDecimalValue >= current_min_value && configPtr->caliDecimalValue <= current_max_value);
                
                if (!in_value_range && !is_alarm_active) {
                    send_alarm(configPtr->caliDecimalValue);   // 初次报警
                } else if (!in_value_range && is_alarm_active) {
                    send_alarm(configPtr->caliDecimalValue);   // 数值变化显著时重新报警
                } else if (in_value_range && is_alarm_active) {
                    clear_alarm(configPtr->caliDecimalValue);
                }
            }
            
            last_value_in_range = in_value_range;
        }
    }
};

class MultiChannelAlarmMonitor {
private:
    std::vector<std::unique_ptr<ChannelMonitor>> channels;

public:
    MultiChannelAlarmMonitor(const AnalogInputConfig configs[]) {
        for (int i = 0; i < MAXNUM_ANALOG_INPUT; ++i) {
            channels.emplace_back(std::make_unique<ChannelMonitor>(configs, i));
        }
    }

    void process_all_measurements() {
        std::time_t current_time = std::time(nullptr);
        for (auto& channel : channels) {
            channel->process_measurement(current_time);
        }
    }
};

std::unique_ptr<MultiChannelAlarmMonitor> alarmMonitor;



// ==================== CONNECTOR TRACKING STRUCTURES ====================
struct ConnectorCache {
    std::string status;
    uint32_t port_status;
    uint32_t mapping_mask;
    std::chrono::steady_clock::time_point last_db_update;
};

// ==================== CONNECTOR TRACKING FUNCTION PROTOTYPES ====================
std::string getConnectorKey(const std::string& ip, int port);
std::string bits_to_string(uint32_t value);
void clear_all_connectors(void);
void update_connector_status_in_db(const std::string& connector_ip, int connector_port, 
                                const std::string& role, const std::string& connection_type,
                                const std::string& status, uint32_t port_status = 0, 
                                uint32_t mapping_mask = 0);
void cleanup_connector_cache(void);
void forceConnectorDBUpdate(const std::string& connector_ip, int connector_port,
                            const std::string& role, const std::string& connection_type,
                            const std::string& status);
void check_stale_connectors(void);
void handle_connection_alarm(void);


#define METHOD_MAPPING       7
#define METHOD_MAPPING_TCP   1

// Track discovered connectors (clients for server mode, servers for client mode)
std::set<std::string> discovered_connectors;  // Format: "IP:PORT"
std::map<std::string, std::chrono::steady_clock::time_point> connector_last_seen;
std::mutex connector_mutex;

// Connector cache for DB optimization
std::map<std::string, ConnectorCache> connector_cache;
std::mutex cache_mutex;

/* ============================================================
 *  Function Prototypes
 * ============================================================ */
int  init_app(void);
void gpio_init(void);
int  gpio_export(int number);
int  gpio_unexport(int number);
int  gpio_set_direction(const char *port, int dir);
int  gpio_get_direction(const char *port, char * dir);
int  gpio_set_level(const char *port, int level);
int  gpio_get_level(const char *port, char* level);
int  gpio_set_edge(const char *port);
bool get_pair_conf(void);
void get_analog_input_conf(void);
void execute_shell_cmd(const char *cmd);
int  get_mac(char *mac, int len_limit);
void set_bit(unsigned char *a, int i);
void clear_bit(unsigned char *a, int i);
unsigned char is_set(const unsigned char a, int i);
void sendout_analog_input_to_analog_output(void);
void sendout_analog_input_by_tcp(void);
void sendout_analog_input_by_ssl(void);
void sendout_input_status_by_udp(void);
void single_analog_input_to_multiple_analog_output_by_tcp(void);
void single_analog_input_to_multiple_analog_output_by_ssl(void);

void close_ssl_socket(void);
void show_certs(SSL* ssl) ;
void record_pair_connection(void);

int  cable_is_pluged(void);
bool build_analog_buffer_strip(char* buffer);
long get_ssl_socket(int fd );
void erase_ssl_socket(int fd);
void close_ssl_socket(void);
void store_client_ip_database(struct in_addr);
bool valid_incoming_message(const char* buffer);
void get_input_status_thread();
void update_thread();
void sendout_input_status_thread();
void thread_uart_listener(void);
void receive_data(int fd);
bool parse_message(const std::vector<uint8_t>& buffer, uint16_t& d1, uint16_t& d2, uint16_t& d3, uint16_t& d4);
void scan_and_update_speeds(void);
void handle_connection_alarm(void);


#endif
