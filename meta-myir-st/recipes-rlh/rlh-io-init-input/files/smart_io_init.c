#include <iostream>
#include <fstream>
#include <map>
#include <string.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <arpa/inet.h>  
#include <unistd.h>   
#include <net/if.h>
#include <net/if_arp.h>
#include <netinet/in.h> 
#include <ctype.h>    
#include <ifaddrs.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <sys/time.h>
#include <pthread.h>
#include <getopt.h>
#include <errno.h>
#include <resolv.h>
#include <poll.h>
#include <sys/epoll.h>

//#include <mysql.h>

//extern "C" {
//   #include <gpiod.h>
//}

#define FIFO_PAIR "/tmp/fifo_pair"
#define FIFO_MQTT "/tmp/fifo_mqtt"
#define FIFO_SNMP "/tmp/fifo_snmp"
#define FIFO_MODBUS "/tmp/fifo_modbus"
#define FIFO_DNP "/tmp/fifo_dnp"
#define FIFO_RX "/tmp/fifo_rx"

#define MAX_INPUT         255
#define GPIO_SET        1
#define GPIO_GET        0
#define GPIO_CLEAR        0
#define GPIO_IN                0
#define GPIO_OUT            1
#define GPIO_MAXNUM_INPUT    8
#define GPIO_MAXNUM_OUTPUT   8

#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif


//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
#define INPUT_1     (64)     //PE0    
#define INPUT_2     (63)     //PD15 
#define INPUT_3     (130)    //PI2
#define INPUT_4     (45)     //PC13  
#define INPUT_5     (74)     //PE10 
#define INPUT_6     (62)     //PD14
#define INPUT_7     (103)    //PG7 
#define INPUT_8     (75)     //PE11 
//LED PORT DEFINED  
#define LED_1       (116)   //PH4
#define LED_2       (135)   //PI7 
#define LED_3       (50)    //PD2 
#define LED_4       (40)    //PC8
#define LED_5       (60)    //PD12
#define LED_6       (72)    //PE8
#define LED_7       (128)   //PI0
#define LED_8       (108)   //PG12
#define ALARM_PORT  (73)    //PE9
#define SYSTEM_LED  (124)   //PH12
                    
#define INPUT_1S     "PE0" 
#define INPUT_2S     "PD15"
#define INPUT_3S     "PI2"
#define INPUT_4S     "PC13" 
#define INPUT_5S     "PE10"
#define INPUT_6S     "PD14"
#define INPUT_7S     "PG7" 
#define INPUT_8S     "PE11" 
//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PI7"  
#define LED_3S      "PD2"  
#define LED_4S      "PC8"
#define LED_5S      "PD12"
#define LED_6S      "PE8"
#define LED_7S      "PI0"
#define LED_8S      "PG12"
#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH12"

void gpio_interrupt_monitor(void);
int gpio_fd_open(const char *gpio_str);
int  gpio_export(int number);
int  gpio_unexport(int number);
int  gpio_set_direction(const char *port, int dir);
int  gpio_get_direction(const char *port, char* dir);
int  gpio_set_level(const char *port, int level);
int gpio_get_level(const char *port, char *level);
int create_fifo(const char *fifo_name);
void gpio_interrupt_monitor(void);
void send_to_fifos(int currentvalue);
void get_input_status(void);


const char *gpio_alarm_s[] = {ALARM_PORTS};  
const char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S};
const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS};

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

int gpio_fd_open(const char *gpio_str)
{
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", gpio_str);
    return open(path, O_RDONLY | O_NONBLOCK);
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
    char dir_path[64] = {'\0'};
    char dir_verify[4] = { '\0' };
    char dir_write[4] = {'\0'};
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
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
    char dir_path[64] = {'\0'};
    char dir_verify[4] = { 0 };

    memset(dir_verify, 0, sizeof(dir_verify));
    
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/direction", port);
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
    char value_path[64] = { '\0' };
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
    char value_path[64] = { '\0' };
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
    char dir_path[64] = {'\0'};
    char dir_write[5] = {'\0'};
    
    snprintf(dir_path, sizeof(dir_path), "/sys/class/gpio/%s/edge", port);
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

//int create_fifo(const char *fifo_name) {
//    // Check if the FIFO already exists
//    if (access(fifo_name, F_OK) == 0) {
//        printf("FIFO already exists: %s\n", fifo_name);
//        return 0;  // FIFO already exists, no need to create it
//    }
//
//    // If the FIFO doesn't exist, create it
//    if (mkfifo(fifo_name, 0666) == -1) {
//        perror("mkfifo");
//        return -1;
//    }
//
//    printf("FIFO created: %s\n", fifo_name);
//    return 0;
//}


void gpio_interrupt_monitor(void)
{
    int    i;
    int    fd;
    int ret = 0;
    
    int gpio_in[GPIO_MAXNUM_INPUT] = {INPUT_1,INPUT_2,INPUT_3,INPUT_4,INPUT_5,INPUT_6,INPUT_7,INPUT_8};
    int gpio_led[9] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT};                                          
     
    // Setup LED outputs
    for (i = 0; i < GPIO_MAXNUM_INPUT + 1; i++) {
        ret = gpio_export(gpio_led[i]);
        if (ret < 0 && errno != EBUSY) continue;
        ret = gpio_set_direction(gpio_led_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }
    
    gpio_set_level(gpio_alarm_s[0], 0);  // ALARM OFF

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
    
    // Create the FIFOs
    //if (create_fifo(FIFO_PAIR) == -1) return;
    //if (create_fifo(FIFO_MQTT) == -1) return;
    //if (create_fifo(FIFO_SNMP) == -1) return;
    //if (create_fifo(FIFO_MODBUS) == -1) return;
    //if (create_fifo(FIFO_DNP) == -1) return;
}

// Function to write currentvalue to all FIFOs
/****
void send_to_fifos(int currentvalue) {
    int fd_pair, fd_mqtt, fd_snmp, fd_modbus, fd_dnp;

    // Open the FIFOs for writing (non-blocking)
    fd_pair = open("/tmp/fifo_pair", O_WRONLY | O_NONBLOCK);
    fd_mqtt = open("/tmp/fifo_mqtt", O_WRONLY | O_NONBLOCK);
    fd_snmp = open("/tmp/fifo_snmp", O_WRONLY | O_NONBLOCK);
    fd_modbus = open("/tmp/fifo_modbus", O_WRONLY | O_NONBLOCK);
    fd_dnp = open("/tmp/fifo_dnp", O_WRONLY | O_NONBLOCK);

    // Check if any FIFO failed to open
    fd_pair = open("/tmp/fifo_pair", O_WRONLY | O_NONBLOCK);
    if (fd_pair == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // Handle case where FIFO is not ready
            printf("FIFO not ready, try again later\n");
        } else {
            perror("Error opening FIFO");
            return ;
        }
    }
    
    if (fd_mqtt == -1) {
        perror("Error opening FIFO fd_mqtt");
        return;
    }
    
    if (fd_snmp == -1) {
        perror("Error opening FIFO fd_snmp");
        return;
    }
    
    if (fd_modbus == -1) {
        perror("Error opening FIFO fd_modbus");
        return;
    }
    
    if (fd_dnp == -1) {
        perror("Error opening FIFO fd_dnp");
        return;
    }

    // Write the currentvalue to each FIFO
    if (write(fd_pair, &currentvalue, sizeof(currentvalue)) == -1) {
        perror("Error writing to fifo_pair");
    }
    if (write(fd_mqtt, &currentvalue, sizeof(currentvalue)) == -1) {
        perror("Error writing to fifo_mqtt");
    }
    if (write(fd_snmp, &currentvalue, sizeof(currentvalue)) == -1) {
        perror("Error writing to fifo_snmp");
    }
    if (write(fd_modbus, &currentvalue, sizeof(currentvalue)) == -1) {
        perror("Error writing to fifo_modbus");
    }
    if (write(fd_dnp, &currentvalue, sizeof(currentvalue)) == -1) {
        perror("Error writing to fifo_dnp");
    }

    // Close the FIFOs after writing
    close(fd_pair);
    close(fd_mqtt);
    close(fd_snmp);
    close(fd_modbus);
    close(fd_dnp);
}
****/

/****
void get_input_status(void)
{
    int  ret,i = 0;;
    static unsigned char lasttimevalue = 0xff;
    unsigned char currentvalue = 0xff;
    unsigned char diff;
    
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    
    // read back level '0': low; '1': high
    char clevel = 0;
    static time_t last_query_time = 0;
    static int firsttime = 1;
    static int invert[8] = {0};
    
    const char *gpio_in_s[] = {INPUT_1S,INPUT_2S,INPUT_3S,INPUT_4S,INPUT_5S,INPUT_6S,INPUT_7S,INPUT_8S};
    
    if (time(NULL) - last_query_time > 10 || firsttime) {
        last_query_time = time(NULL);  // Update last query time
        if (firsttime)
            firsttime = 0;
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL, 0))
        {
            mysql_close(&mysql);  //close mysql connection
            return;
        }
        
        mysql_query(&mysql, "use smart_db;");
        mysql_query(&mysql, "SLECT invert FROM input");
        res = mysql_store_result(&mysql);
        if (res == NULL) {
            mysql_close(&mysql);
            return;
        }

        // Fetch each row and store the 'invert' value in the invert array
        
        while ((row = mysql_fetch_row(res)) != NULL && i < 8) {
            if (row[0] != NULL) {
                invert[i] = atoi(row[0]);  // Convert the result to an integer and store in the array
                i++;
            }
        }
        mysql_free_result(res);  // Free the result set
        mysql_close(&mysql);
    }
    
    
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
            if (invert[i] == 1) 
                clear_bit(&currentvalue, i);
            else 
                set_bit(&currentvalue, i);
                
        }
        else if (clevel == '1') //physical OFF
        {
            if (invert[i] == 1) 
                set_bit(&currentvalue, i);
            else 
                clear_bit(&currentvalue, i);
        }
    }
    
    diff = lasttimevalue ^ currentvalue;
      
    if (diff) {
        //printf("lasttimevalue: %d, currentvalue: %d\n", lasttimevalue, currentvalue);
        //printf("XOR result: %d\n", lasttimevalue ^ currentvalue);  // Debug XOR result
        lasttimevalue = currentvalue;
        printf("GPIO value change: %b\n", currentvalue);
        send_to_fifos(currentvalue);
    }
    else {
        // No change detected, block-like behavior
        usleep(500000); // 100ms (adjust based on responsiveness vs. CPU)
    }
}
***/

int main() 
{ 
    gpio_interrupt_monitor();
    //while (1) {
    //    get_input_status();    
    //}
}

/****
#define CONSUMER "gpio_bulk_init"

int main() {
    unsigned int gpio_offsets_in[] = { 0, 15, 2, 13, 10, 14, 7, 11 };  // Offsets from the list above
    unsigned int gpio_offsets_out[] = { 4, 7, 2, 8, 12, 8, 0, 12 };  // Offsets from the list above
    const int gpio_count_in = sizeof(gpio_offsets_in) / sizeof(gpio_offsets_in[0]);
    const int gpio_count_out = sizeof(gpio_offsets_out) / sizeof(gpio_offsets_out[0]);
 
    struct gpiod_chip *chip;
    struct gpiod_line *line_in, *line_out;
    int input_values[gpio_count_in];
 
    struct gpiod_line_request_config config_in = {
        .consumer = CONSUMER, 
        .request_type = GPIOD_LINE_REQUEST_DIRECTION_INPUT,
        .flags = 0
    };
 
    struct gpiod_line_request_config config_out = {
        .consumer = CONSUMER, 
        .request_type = GPIOD_LINE_REQUEST_DIRECTION_OUTPUT,
        .flags = 0
    };
 
    const char *chip_names_in[] = { "gpiochip4", "gpiochip3", "gpiochip8", "gpiochip2", 
                                    "gpiochip4", "gpiochip3", "gpiochip6", "gpiochip4" };
    const char *chip_names_out[] = { "gpiochip7", "gpiochip8", "gpiochip3", "gpiochip2", 
                                     "gpiochip3", "gpiochip4", "gpiochip8", "gpiochip6" };
 
    // Initialize input GPIOs
    for (int i = 0; i < gpio_count_in; ++i) {
        chip = gpiod_chip_open_by_name(chip_names_in[i]);
        if (!chip) {
            perror("gpiod_chip_open_by_name");
            return 1;
        }
 
        line_in = gpiod_chip_get_line(chip, gpio_offsets_in[i]);
        if (!line_in) {
            perror("gpiod_chip_get_line");
            gpiod_chip_close(chip);
            return 1;
        }
 
        if (gpiod_line_request(line_in, &config_in,0) < 0) {
            perror("gpiod_line_request");
            gpiod_chip_close(chip);
            return 1;
        }
 
        if (gpiod_line_get_value(line_in) < 0) {
            perror("gpiod_line_get_value");
            gpiod_chip_close(chip);
            return 1;
        }
 
        input_values[i] = gpiod_line_get_value(line_in);  // Read the input value
        printf("GPIO input %u value = %d\n", gpio_offsets_in[i], input_values[i]);
 
        gpiod_chip_close(chip); // Close the chip immediately after use
    }
 
    // Initialize output GPIOs and update them based on input values
    for (int i = 0; i < gpio_count_out; ++i) {
        chip = gpiod_chip_open_by_name(chip_names_out[i]);
        if (!chip) {
            perror("gpiod_chip_open_by_name");
            return 1;
        }
 
        line_out = gpiod_chip_get_line(chip, gpio_offsets_out[i]);
        if (!line_out) {
            perror("gpiod_chip_get_line");
            gpiod_chip_close(chip);
            return 1;
        }
 
        if (gpiod_line_request(line_out, &config_out,0) < 0) {
            perror("gpiod_line_request");
            gpiod_chip_close(chip);
            return 1;
        }
 
        if (input_values[i] == 0) {
            if (gpiod_line_set_value(line_out, 1) < 0) {
                perror("gpiod_line_set_value");
            } else {
                printf("GPIO output %u set to 1.\n", gpio_offsets_out[i]);
            }
        }
 
        gpiod_chip_close(chip); // Close the chip immediately after use
    }
    
    
    int pipefd[2];
    struct pollfd fds[8];
    struct gpiod_chip *chips[8];
    struct gpiod_line *lines[8];
    
    struct gpiod_line_request_config config = {
            .consumer = CONSUMER,
            .request_type = GPIOD_LINE_REQUEST_DIRECTION_INPUT,
            .flags = 0
    };

    // Create a pipe
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return 1;
    }
    
    // Request lines for event monitoring
    for (int i = 0; i < gpio_count_in; ++i) {
        chips[i] = gpiod_chip_open_by_name(chip_names_in[i]);
        if (!chips[i]) {
            perror("gpiod_chip_open_by_name");
            return 1;
        }

        lines[i] = gpiod_chip_get_line(chips[i], gpio_offsets_in[i]);
        if (!lines[i]) {
            perror("gpiod_chip_get_line");
            return 1;
        }

        

        if (gpiod_line_request(lines[i], &config, 0) < 0) {
            perror("gpiod_line_request");
            return 1;
        }

        fds[i].fd = gpiod_line_event_get_fd(lines[i]);
        fds[i].events = POLLIN;
    }
    
    printf("Monitoring GPIOs for edge events...\n");
    
    // Main blocking loop
    while (1) {
        int ret = poll(fds, gpio_count_in, -1); // Blocking wait
        if (ret < 0) {
            perror("poll");
            break;
        }

        for (int i = 0; i < gpio_count_in; ++i) {
            if (fds[i].revents & POLLIN) {
                struct gpiod_line_event event;
                if (gpiod_line_event_read(lines[i], &event) == 0) {
                    char msg[128];
                    snprintf(msg, sizeof(msg), "GPIO %u on %s changed: %s\n",
                             gpio_offsets_in[i],
                             chip_names_in[i],
                             event.event_type == GPIOD_LINE_EVENT_RISING_EDGE ? "RISING" : "FALLING");

                    // Send the message via pipe
                    write(pipefd[1], msg, strlen(msg));

                    // Optionally print to stdout too
                    printf("%s", msg);
                }
            }
        }
    }

    // Cleanup
    for (int i = 0; i < gpio_count_in; ++i) {
        gpiod_line_release(lines[i]);
        gpiod_chip_close(chips[i]);
    }

    close(pipefd[0]);
    close(pipefd[1]);

    return 0;
}
***/

