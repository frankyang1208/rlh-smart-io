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

#define RESET_DEFAULT     (77)     //PE13 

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
#define SYSTEM_LED  (126)   //PH14
#define APP_LED      (24)    //PB8
                    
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
#define SYSTEM_LEDS "PH14"

#define APP_LEDS    "PB8"
#define RESET_DEFAULT_S   "PE13"

void gpio_interrupt_monitor(void);
int  gpio_export(int number);
int  gpio_set_direction(const char *port, int dir);
int  gpio_set_level(const char *port, int level);
void gpio_interrupt_monitor(void);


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

void gpio_interrupt_monitor(void)
{
    int    i;
    int    fd;
    int    ret = 0;
    
    int gpio_led[] = {ALARM_PORT,SYSTEM_LED, APP_LED};  
    const char *gpio_led_s[] = {ALARM_PORTS,SYSTEM_LEDS,APP_LEDS};
    
    int gpio_in[] = {RESET_DEFAULT};  
    const char *gpio_in_s[] = {RESET_DEFAULT_S};    
       
    // Setup LED outputs
    for (i = 0; i < 3; i++) {
        ret = gpio_export(gpio_led[i]);
        if (ret < 0 && errno != EBUSY) continue;
        ret = gpio_set_direction(gpio_led_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }
    
    ret = gpio_export(gpio_in[0]);
    //if (ret < 0)
    //{
    //    if(errno != EBUSY) return;
    //}
    
    ret = gpio_set_direction(gpio_in_s[0], GPIO_IN);
    //if (ret < 0) continue;
    
    gpio_set_level(gpio_led_s[0], 0);  // ALARM OFF
    gpio_set_level(gpio_led_s[1], 0);  // LINK OFF
    gpio_set_level(gpio_led_s[2], 0);  // APP OFF
}



int main() 
{ 
    gpio_interrupt_monitor();
}

