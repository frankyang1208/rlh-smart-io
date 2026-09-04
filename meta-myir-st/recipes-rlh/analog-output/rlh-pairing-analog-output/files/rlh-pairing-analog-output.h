#ifndef RLH_PAIRING_ANALOG_OUTPUT_H
#define RLH_PAIRING_ANALOG_OUTPUT_H

/* ============================================================
 *  C++ Standard Library
 * ============================================================ */
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <queue>
#include <array>
#include <memory>
#include <optional>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cmath>
#include <functional>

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
#include <sys/param.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <ifaddrs.h>

#include <linux/sockios.h>
#include <linux/ethtool.h>

/* ============================================================
 *  Networking / DNS
 * ============================================================ */
#include <resolv.h>

/* ============================================================
 *  OpenSSL
 * ============================================================ */
#include <openssl/bio.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/rand.h>

/* ============================================================
 *  MySQL
 * ============================================================ */
#include <mysql.h>

/* ============================================================
 *  UI / Terminal
 * ============================================================ */
#include <curses.h>

/* ============================================================
 *  Third-Party Libraries
 * ============================================================ */
#include <nlohmann/json.hpp>
#include <exprtk.hpp>


/* ============================================================
 *  termios2 compatibility (older libc)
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

/* ============================================================
 *  Debug Macros
 * ============================================================ */
// #define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, ...)  std::printf(fmt, ##__VA_ARGS__)
#define dbg_perror(msg)       std::perror(msg)
#else
#define dbg_printf(fmt, ...)
#define dbg_perror(msg)
#endif

/* ============================================================
 *  Constants (C++ constexpr - global scope)
 * ============================================================ */

// GPIO & Hardware
constexpr int GPIO_SET = 1;
constexpr int GPIO_GET = 0;
constexpr int GPIO_CLEAR = 0;
constexpr int GPIO_IN = 0;
constexpr int GPIO_OUT = 1;

// Output limits
constexpr int MAX_OUTPUT = 255;
constexpr int MAXNUM_ANALOG_OUTPUT = 4;
constexpr int MAXNUM_ANALOG_INPUT = 4;

// Message sizes
constexpr int GROUP_DATA_SIZE = 7;      // pairing + 00.000
constexpr int TOTAL_GROUPS = 4;
constexpr int TOTAL_SIZE = (1 + 1 + (TOTAL_GROUPS * GROUP_DATA_SIZE) + 1);  // 31 bytes
constexpr int ANALOG_INPUT_MSG_LEN = 31;
constexpr int ANALOG_INPUT_PAYLOAD_SIZE = 28;
constexpr int ANALOG_4CH_HEX_SIZE = 8;

// Network
constexpr int MAX_SERVER_IPS = 12;
constexpr int IP_ADDR_LENGTH = 20;      // Enough for IPv4 addresses

// Files & Timeouts
constexpr int FILE_NAME_MAX = 100;
constexpr int SYSTEM_DELAY_RESET = 10;
constexpr int CHECK_RECENT_UPDATED_PERIOD = 2;

// Email
constexpr int EMAIL_NUMBER_MAX = 20;

// Method Types (Source)
constexpr int METHOD_CONSTANT_VALUE = 0;
constexpr int METHOD_MAPPING = 1;
constexpr int METHOD_CLE = 2;
constexpr int METHOD_CALIBRATION = 8;
constexpr int METHOD_SCHEDULE = 9;

// Protocol Types
constexpr int METHOD_MAPPING_TCP = 1;

// GPIO Ports
constexpr int ALARM_PORT = 73;   // PE9
constexpr int SYSTEM_LED = 124;  // PH12

// GPIO Strings
constexpr const char* ALARM_PORTS = "PE9";
constexpr const char* SYSTEM_LEDS = "PH14";

// SSL Certificate Paths
constexpr const char* CACERT = "/etc/ssl/output/certs/ca.crt";
constexpr const char* MYCERTF = "/etc/ssl/output/certs/server.crt";
constexpr const char* MYKEYF = "/etc/ssl/output/certs/server.key";

// Database
constexpr const char* DB_HOST = "localhost";
constexpr const char* DB_USER = "root";
constexpr const char* DB_PASSWORD = "rlh@admin";
constexpr const char* DB_NAME = "smart_db";
constexpr int DB_PORT = 3306;

// Queue Sizes
constexpr size_t HEX_DATA_QUEUE_SIZE = 50;
constexpr size_t RECEIVE_FRAME_QUEUE_SIZE = 20;

// Timeouts (milliseconds)
constexpr uint64_t LOST_CONNECTION_MILLISECONDS = 2500;

/* ============================================================
 *  Legacy C Macros (kept for compatibility)
 * ============================================================ */
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* ============================================================
 *  External GPIO Declarations
 * ============================================================ */
extern const char *gpio_alarm_s[];
extern const char *gpio_sysled_s[];

// ============================================================
// 1. DATA STRUCTURES
// ============================================================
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


/**
 * @brief Pairing configuration structure
 */
typedef struct {
    unsigned char pair;
    unsigned char type;
    unsigned char crypto;
    char remoteip[20];
    int  tcpport;
    unsigned char connection;
    unsigned char alarm;
    unsigned char retain;

    // Server IP list for when type is server mode
    char server_ip_list[MAX_SERVER_IPS][IP_ADDR_LENGTH];
    unsigned char server_ip_count;  // 0–12
} pairo_t;

/**
 * @brief Analog output configuration structure
 */
typedef struct {
    char name[101];                // Display name (max 100 chars)
    char note[300];                // Additional description or annotations

    unsigned char source;                // 1: mapped to input
    int           mapping_protocol;  // 1: TCP/TLS
    std::string   mapping_device;
    int           selected_input;
    
    
    float         constant_value;           // Constant value to output to DAC
    
    unsigned char offset_enabled;   // 0: disabled, 1: enabled
    float         offset_adjustment;        // Offset value to apply

    unsigned char gain_enabled;     // 0: disabled, 1: enabled
    float         gain_adjustment;          // Gain value to apply
    
    
    unsigned char enable_email_alert;     // Enable email alerts
    unsigned char enable_snmp_trap;       // Enable SNMP trap notifications
    unsigned char enable_calibration;     // Enable calibration mode
    unsigned char set_cali;               // Enable set calibration
    uint32_t cali_set_value;              // Set calibration value

    unsigned char enable_retain;          // Enable retain
    
     // Schedule Output fields
    nlohmann::json scheduled_values;     // JSON array of schedule items: 
                                         // [{"time":"08:00","value":5.0,"days":"daily"}, ...]
    float         schedule_fallback;     // Fallback value when no schedule matche

    std::string threshold_start_time;     // Threshold monitoring start time (format: "hh:mm:ss")
    std::string threshold_end_time;       // Threshold monitoring end time (format: "hh:mm:ss")
    float threshold_low;                  // Low threshold limit
    float threshold_high;                 // High threshold limit

    uint32_t calibration_min;             // Minimum calibration value
    uint32_t calibration_max;             // Maximum calibration value

    uint32_t hex_value;                   // Current DAC value in hexadecimal
    float    set_value;                   // Current DAC set value in float
    float    actual_value;                // Current DAC actual value in float
} AnalogOutputConfig;

// Array of analog output configurations
std::mutex analog_output_mutex;
float analog_output_values[MAXNUM_ANALOG_OUTPUT];

#if 0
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

// Holds up to 50 vectors, each vector must be exactly 8 bytes
ThreadSafeVectorQueue<uint8_t> hexdataDacQueue(50, ANALOG_4CH_HEX_SIZE);
#endif

// Global variables
std::array<uint8_t, 8> hexdata = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
std::mutex hex_mutex;
bool hexdata_updated = false;


// Holds up to 20 vectors, each vector must be exactly 28 bytes
// ThreadSafeVectorQueue<uint8_t> receiveframeQueue(20, ANALOG_INPUT_PAYLOAD_SIZE);


// class ChannelMonitor {
// private:
//     const AnalogOutputConfig* configArray;  // 指向整个配置数组
//     int channelIndex;                      // 当前通道的索引
//    
//     std::time_t current_start_time;
//     std::time_t current_end_time;
//     float current_min_value;
//     float current_max_value;
//     bool is_alarm_active;
//     bool last_value_in_range;
// 
//     const AnalogOutputConfig* getConfig() const {
//         return &configArray[channelIndex];
//     }
// 
//     void update_configuration() {
//         const AnalogOutputConfig* configPtr = getConfig();
//         std::time_t new_start = time_to_seconds(configPtr->threshold_start_time);
//         std::time_t new_end = time_to_seconds(configPtr->threshold_end_time);
//         
//         if (new_start == current_start_time && 
//             new_end == current_end_time &&
//             configPtr->threshold_low == current_min_value &&
//             configPtr->threshold_high == current_max_value) 
//         {
//             return; // 配置未变化
//         }
//         
//         current_start_time = new_start;
//         current_end_time = new_end;
//         current_min_value = configPtr->threshold_low;
//         current_max_value = configPtr->threshold_high;
//         
//         if (is_alarm_active) {
//             //clear_alarm();
//             is_alarm_active = false;
//         }
//         last_value_in_range = false;
//     }
// 
//     std::time_t time_to_seconds(const std::string& time_str) {
//         int hours, minutes, seconds;
//         sscanf(time_str.c_str(), "%d:%d:%d", &hours, &minutes, &seconds);
//         return hours * 3600 + minutes * 60 + seconds;
//     }
//     
//     void send_alarm(float value) {
//         const AnalogOutputConfig* configPtr = getConfig();
//         #ifdef DEBUG 
//         std::cout << "[ALARM] " << configPtr->name 
//                   << " value " << value 
//                   << " exceeded threshold range [" 
//                   << current_min_value << ", " << current_max_value << "]"
//                   << std::endl;
//         #endif
//         // 1. 初始化并连接数据库
//         MYSQL mysql;
//         mysql_init(&mysql);
//         if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)){
//             mysql_close(&mysql);  //close mysql connection
//             return;
//         }
//         
//         // 2. 检查邮件功能是否开启
//         if (mysql_query(&mysql, "SELECT email FROM email_cnf FOR UPDATE;") == 0) {
//             MYSQL_RES* res = mysql_store_result(&mysql);
//             if (res) {
//                 MYSQL_ROW row = mysql_fetch_row(res);
//                 bool emailOn = (row && row[0]) ? atoi(row[0]) : false;
//                 mysql_free_result(res);
//                 
//                 if (emailOn && configPtr->enable_email_alert) {
//                     // 3. 检查当前邮件数量
//                     mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;");
//                     MYSQL_RES* countRes = mysql_store_result(&mysql);
//                     int row_count = countRes ? atoi(mysql_fetch_row(countRes)[0]) : 0;
//                     if (countRes) mysql_free_result(countRes);
//                     
//                     // 4. 清理旧邮件（保持最多20条）
//                     if (row_count >= 20) {
//                         char delQuery[100];
//                         snprintf(delQuery, sizeof(delQuery), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
//                         mysql_query(&mysql, delQuery);
//                     }
//                     
//                     // 5. 插入新报警邮件
//                     char insertQuery[800];
//                     snprintf(insertQuery, sizeof(insertQuery),
//                         "INSERT INTO email_content(email_subject, body) "
//                         "VALUES ('%s Alarm', 'Value %.2f exceeded threshold. \\n\\nNote: \\n%s\\n\\nRLH Industries Smart Analog Output Device')",
//                         configPtr->name, value, configPtr->note);
//                     mysql_query(&mysql, insertQuery);
//                 }
//             }
//         }
//         
//         if (configPtr->enable_snmp_trap) {
//             char inserttrap[100]; 
//             snprintf(inserttrap, sizeof(inserttrap), 
//                      "UPDATE analog_output_trap SET trap=1, value=%06.3f, type=1 WHERE id=%d;",  
//                      value, channelIndex+1);
//             mysql_query(&mysql, inserttrap);            
//         }
//         
//         // 3. 插入log
//         {
//             char insertLog[200];
//             snprintf(insertLog, sizeof(insertLog), 
//                      "insert into `event_log`(`log_text`) values('%s Alarm, Value %.2f exceeded threshold.');", 
//                      configPtr->name, value);
//             mysql_query(&mysql, insertLog); 
//             mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
//         }
//         
//         // 6. 关闭数据库连接
//         mysql_close(&mysql); 
//     }
//     
//     void clear_alarm(float value) {
//         const AnalogOutputConfig* configPtr = getConfig();
//         #ifdef DEBUG
//         std::cout << "[ALARM CLEARED] " << configPtr->name 
//                   << " value returned to normal range." << std::endl;
//         #endif
//         // 1. 初始化并连接数据库
//         MYSQL mysql;
//         mysql_init(&mysql);
//         if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", "smart_db", 3306, NULL,   0)) {
//             mysql_close(&mysql);  //close mysql connection
//             return;
//         }
//         
//         // 2. 检查邮件功能是否开启
//         if (mysql_query(&mysql, "SELECT email FROM email_cnf FOR UPDATE;") == 0) {
//             MYSQL_RES* res = mysql_store_result(&mysql);
//             if (res) {
//                 MYSQL_ROW row = mysql_fetch_row(res);
//                 bool emailOn = (row && row[0]) ? atoi(row[0]) : false;
//                 mysql_free_result(res);
//                 
//                 if (emailOn && configPtr->enable_email_alert) {
//                     // 3. 检查当前邮件数量
//                     mysql_query(&mysql, "SELECT COUNT(*) FROM email_content;");
//                     MYSQL_RES* countRes = mysql_store_result(&mysql);
//                     int row_count = countRes ? atoi(mysql_fetch_row(countRes)[0]) : 0;
//                     if (countRes) mysql_free_result(countRes);
//                     
//                     // 4. 清理旧邮件（保持最多20条）
//                     if (row_count >= 20) {
//                         char delQuery[100];
//                         snprintf(delQuery, sizeof(delQuery), "DELETE FROM email_content ORDER BY id ASC LIMIT %d;", row_count - 19);
//                         mysql_query(&mysql, delQuery);
//                     }
//                     
//                     // 5. 插入新报警邮件
//                     char insertQuery[800];
//                     snprintf(insertQuery, sizeof(insertQuery),
//                         "INSERT INTO email_content(email_subject, body) "
//                         "VALUES ('%s Alarm Clear', 'Value %.2f was in threshold. \\n\\nNote: \\n%s\\n\\nRLH Industries Smart Analog Output Device')",
//                         configPtr->name, value, configPtr->note);
//                     mysql_query(&mysql, insertQuery);
//                 }
//             }
//         }
//         
//         if (configPtr->enable_snmp_trap) {
//             char inserttrap[100]; 
//             snprintf(inserttrap, sizeof(inserttrap), 
//                      "UPDATE analog_output_trap SET trap=1, value=%06.3f, type=2 WHERE id=%d;",  
//                      value, channelIndex+1);
//             mysql_query(&mysql, inserttrap);            
//         }
//         
//         // 3. 插入log
//         {
//             char insertLog[200];
//             snprintf(insertLog, sizeof(insertLog), 
//                      "insert into `event_log`(`log_text`) values('%s Alarm Clear, Value %.2f was in threshold.');", 
//                      configPtr->name, value);
//             mysql_query(&mysql, insertLog); 
//             mysql_query(&mysql, "DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);");                        
//         }
//         
//         // 6. 关闭数据库连接
//         mysql_close(&mysql); 
//     }
// 
// public:
//     ChannelMonitor(const AnalogOutputConfig* configArray, int channelIndex)
//         : configArray(configArray), channelIndex(channelIndex), 
//           is_alarm_active(false), last_value_in_range(false) {
//         const AnalogOutputConfig* configPtr = getConfig();
//         current_start_time = time_to_seconds(configPtr->threshold_start_time);
//         current_end_time = time_to_seconds(configPtr->threshold_end_time);
//         current_min_value = configPtr->threshold_low;
//         current_max_value = configPtr->threshold_high;
//     }
// 
//     void process_measurement(std::time_t current_time) {
//         update_configuration();
//         const AnalogOutputConfig* configPtr = getConfig();
//         if (configPtr->enable_email_alert || configPtr->enable_snmp_trap) {
//             std::tm* time_info = std::localtime(&current_time);
//             std::time_t time_in_day = time_info->tm_hour * 3600 + 
//                                      time_info->tm_min * 60 + 
//                                      time_info->tm_sec;
//             
//             bool in_time_window = (current_start_time <= current_end_time) ? 
//                                  (time_in_day >= current_start_time && time_in_day <= current_end_time) :
//                                  (time_in_day >= current_start_time || time_in_day <= current_end_time);
//             bool in_value_range = true;                     
//             if (in_time_window) {
//                 in_value_range = (configPtr->actual_value >= current_min_value && configPtr->actual_value <= current_max_value);
//                 
//                 if (!in_value_range && !is_alarm_active) {  // value out of range, alarm not active yet
//                     send_alarm(configPtr->actual_value);
//                     is_alarm_active = true;
//                 } else if (in_value_range && is_alarm_active) { // value back in range, alarm active
//                     clear_alarm(configPtr->actual_value);
//                     is_alarm_active = false;
//                 }
//             }
//             
//             last_value_in_range = in_value_range;
//         }
//     }
// };
// 
// class MultiChannelAlarmMonitor {
// private:
//     std::vector<std::unique_ptr<ChannelMonitor>> channels;
// 
// public:
//     MultiChannelAlarmMonitor(const AnalogOutputConfig configs[]) {
//         for (int i = 0; i < MAXNUM_ANALOG_OUTPUT; ++i) {
//             channels.emplace_back(std::make_unique<ChannelMonitor>(configs, i));
//         }
//     }
// 
//     void process_all_measurements() {
//         std::time_t current_time = std::time(nullptr);
//         for (auto& channel : channels) {
//             channel->process_measurement(current_time);
//         }
//     }
// };
// 
// std::unique_ptr<MultiChannelAlarmMonitor> alarmMonitor;

class ChannelMonitor {
public:
    ChannelMonitor(const AnalogOutputConfig* configArr, int channelIdx);
    void process_measurement(std::time_t current_time);

private:
    const AnalogOutputConfig* configArray;
    int channelIndex;

    std::time_t current_start_time;
    std::time_t current_end_time;
    float current_min_value;
    float current_max_value;
    bool is_alarm_active;
    bool last_value_in_range;

    // Inline trivial getter
    const AnalogOutputConfig* getConfig() const {
        return &configArray[channelIndex];
    }

    void update_configuration();
    std::time_t time_to_seconds(const std::string& time_str);
    void send_alarm(float value);
    void clear_alarm(float value);
};

class MultiChannelAlarmMonitor {
public:
    explicit MultiChannelAlarmMonitor(const AnalogOutputConfig configs[]);
    void process_all_measurements();

private:
    std::vector<std::unique_ptr<ChannelMonitor>> channels;
};

// Global monitor instance – declared extern so it can be defined in the .cpp
extern std::unique_ptr<MultiChannelAlarmMonitor> alarmMonitor;

/**
 * @brief Cache structure for connector status
 */
struct ConnectorCache {
    std::string status;
    uint32_t port_status;
    uint32_t mapping_mask;
    std::chrono::steady_clock::time_point last_db_update;
};

/**
 * @brief Condition structure for CLE
 */
struct CleCondition {
    int id;
    int rule_id;
    std::string protocol;
    std::string field_path;
    std::string op;
    std::string value;
    std::string data_type;

    bool evaluate(const nlohmann::json& payload) const;
};

// struct CleRule {
//     int id;
//     int output_id;
//     std::string source_protocol;
//     std::string logic_operator;
//     std::string action;
//     
//     float action_value_float;         // parsed from `action_value` (target or delta)
//     float delay_seconds;              // from `delay_seconds`
//     float ramp_duration;              // from `ramp_duration`
//     float step_value;                 // optional – from `step_value` if you want to use it
//     
//     int is_enabled;
//     int cooldown_seconds;
//     time_t last_triggered_at;
//     std::vector<CleCondition> conditions;
// 
//     bool isCooldownExpired(time_t now) const;
//     bool evaluateConditions(const nlohmann::json& payload) const;
//     void executeAction() const;
// 
// private:
//     void setOutputValue(MYSQL* mysql, float value) const;
//     void toggleOutput(MYSQL* mysql) const;
// };

/**
 * @brief Rule structure for CLE
 */
struct CleRule {
    int id;
    int output_id;
    std::string source_protocol;
    std::string logic_operator;
    std::string action;
    
    float action_value_float;
    float delay_seconds;
    float ramp_duration;
    float step_value;
    float min_value;
    float max_value;
    std::string formula;
    // std::string cron_schedule;  // REMOVED - not used in UI
    // std::string timezone;       // REMOVED - not used in UI
    nlohmann::json scheduled_values;
    float scale_input_min;
    float scale_input_max;
    float scale_output_min;
    float scale_output_max;
    
    int priority;
    int is_enabled;
    int cooldown_seconds;
    time_t last_triggered_at;
    std::vector<CleCondition> conditions;

    bool isCooldownExpired(time_t now) const;
    bool evaluateConditions(const nlohmann::json& payload) const;
    void executeAction(const nlohmann::json& payload) const;

private:
    float getCurrentValue(MYSQL* mysql) const;
    void logEvent(MYSQL* mysql, const std::string& message) const;
};


// ============================================================
// 2. GLOBAL VARIABLE DECLARATIONS (extern)
// ============================================================

extern std::atomic<bool> running;
extern std::atomic<bool> rx_new_data;
extern std::atomic<bool> pairing_changed;

extern pairo_t pairo;
extern AnalogOutputConfig analog_output_configs[MAXNUM_ANALOG_OUTPUT];
extern std::map<int, long> mapSSLSocket;

extern std::set<std::string> discovered_connectors;
extern std::map<std::string, std::chrono::steady_clock::time_point> connector_last_seen;
extern std::mutex connector_mutex;
extern std::map<std::string, ConnectorCache> connector_cache;
extern std::mutex cache_mutex;

extern unsigned char device_type;
extern bool isconnectable;


// ============================================================
// 3. FUNCTION PROTOTYPES
// ============================================================

// ----- Configuration & Initialization -----
void init_app(void);
bool get_pair_para(void);
void get_analog_output_conf(void);

// ----- Pairing & Connection Functions -----
void pairing_analog_input(void);
void recv_analog_input_by_tcp(void);
void recv_analog_input_by_ssl(void);
void many_output_2_single_input_by_tcp(void);
void many_output_2_single_input_by_ssl(void);

// ----- Database & Connector Management -----
void clear_all_connectors(void);
void update_connector_status_in_db(const std::string& connector_ip, 
                                   int connector_port, 
                                   const std::string& role, 
                                   const std::string& connection_type,
                                   const std::string& status,
                                   uint32_t port_status,
                                   uint32_t mapping_mask);
void cleanup_connector_cache(void);
void check_stale_connectors(void);
void handle_connection_alarm(void);

// ----- Alarm & Monitoring -----
void alarm_monitor_connection(void);
void scan_and_update_speeds(void);
int get_link_status(const char *interface);
int cable_is_pluged(void);

// ----- GPIO & Hardware Control -----
int gpio_set_level(const char *port, int level);
void configure_serial_port_8mbps(int fd);
void execute_shell_cmd(const char *cmd);

// ----- SSL/TLS Functions -----
long get_ssl_socket(int socket_fd);
void erase_ssl_socket(int socket_fd);
void close_ssl_socket(void);
void show_certs(SSL* ssl);

// ----- Bit Manipulation -----
void set_bit(unsigned char *a, int i);
void clear_bit(unsigned char *a, int i);
unsigned char is_set(const unsigned char a, int i);
std::string bits_to_string(uint32_t value);

// ----- Utility Functions -----
uint64_t get_milliseconds(void);
uint16_t compute_calibrated_hex_value(float decimalValue, uint32_t calibrationMin,
                                      uint32_t calibrationMax, float scaledMin, 
                                      float scaledMax);

// ----- Message Processing -----
bool process_income_message(const char* buffer, size_t buffer_len,
                            const std::string& client_ip, int client_port,
                            const std::string& role, const std::string& crypto);

// ----- Analog Output Processing -----
void process_analog_sources_and_update_outputs(void);
void update_analog_output_history(void);
float get_scheduled_value(const nlohmann::json& scheduled_values, float fallback);
std::string get_next_scheduled_time(const nlohmann::json& scheduled_values);

// ----- Thread Functions -----
void pairing_analog_input_thread(void);
void update_thread(void);
void analog_output_processing_thread(void);
void uart_transmitter_thread(void);
void update_analog_output_history_thread(void);
void cle_processing_thread(void);
void schudule_analog_output_thread(void);

// ----- CLE (Conditional Logic Engine) Functions -----
float evaluateExpression(const std::string& formula, const nlohmann::json& payload, 
                         float current_value);
bool hasAnyCleAnalogOutput(void);
bool isAnalogOutputUsingCLE(int output_id);
bool loadAllCleRulesFromDB(std::vector<CleRule>& rules);
void update_rule_triggered_time(int rule_id);
void mark_message_processed(int message_id);
void process_cle_messages(void);


bool load_all_enabled_Cle_rules_fromDB(std::vector<CleRule>& rules);


/* ============================================================
 *  End of Header
 * ============================================================ */
#endif // RLH_PAIRING_ANALOG_OUTPUT_H