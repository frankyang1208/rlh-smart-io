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


//#define DEBUG
#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

#define MAX_OUTPUT         255
#define GPIO_SET           1
#define GPIO_GET           0
#define GPIO_CLEAR         0
#define GPIO_IN            0
#define GPIO_OUT           1
#define GPIO_MAXNUM_INPUT  8
#define GPIO_MAXNUM_OUTPUT 8

// #define OUTPUT_1       (116)   //PH4
// #define OUTPUT_2       (135)   //PI7
// #define OUTPUT_3       (50)    //PD2
// #define OUTPUT_4       (40)    //PC8
// #define OUTPUT_5       (60)    //PD12 
// #define OUTPUT_6       (130)   //PI2
// #define OUTPUT_7       (45)    //PC13  
// #define OUTPUT_8       (74)    //PE10 
// #define OUTPUT_9       (72)    //PE8
// #define OUTPUT_10      (128)   //PI0
// #define OUTPUT_11      (108)   //PG12
// #define OUTPUT_12      (59)    //PD11  new added
// #define OUTPUT_13      (77)    //PE13  new added
// #define OUTPUT_14      (103)   //PG7
// #define OUTPUT_15      (62)    //PD14
// #define OUTPUT_16      (63)    //PD15
// #define OUTPUT_17      (64)    //PE0
// #define OUTPUT_18      (49)    //PD1   new added
// #define OUTPUT_19      (111)   //PG15  new added
// #define OUTPUT_20      (58)    //PD10  new added
// #define OUTPUT_21      (79)    //PE15  new added
// #define OUTPUT_22      (15)    //PA15  new added
// #define OUTPUT_23      (81)    //PF1   new added
// #define OUTPUT_24      (52)    //PD4   new added  
// 
// #define OUTPUT_1S       "PH4"
// #define OUTPUT_2S       "PI7"
// #define OUTPUT_3S       "PD2"
// #define OUTPUT_4S       "PC8"
// #define OUTPUT_5S       "PD12" 
// #define OUTPUT_6S       "PI2"
// #define OUTPUT_7S       "PC13"  
// #define OUTPUT_8S       "PE10" 
// #define OUTPUT_9S       "PE8"
// #define OUTPUT_10S      "PI0"
// #define OUTPUT_11S      "PG12"
// #define OUTPUT_12S      "PD11"  //  new added
// #define OUTPUT_13S      "PE13"  //  new added
// #define OUTPUT_14S      "PG7"
// #define OUTPUT_15S      "PD14"
// #define OUTPUT_16S      "PD15"
// #define OUTPUT_17S      "PE0"
// #define OUTPUT_18S      "PD1"   // new added
// #define OUTPUT_19S      "PG15"  // new added
// #define OUTPUT_20S      "PD10"  // new added
// #define OUTPUT_21S      "PE15"  // new added
// #define OUTPUT_22S      "PA15"  // new added
// #define OUTPUT_23S      "PF1"   // new added
// #define OUTPUT_24S      "PD4"   // new added  


//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
#define OUTPUT_1     (64)     //PE0   
#define OUTPUT_2     (63)     //PD15  
#define OUTPUT_3     (130)    //PI2 
#define OUTPUT_4     (45)     //PC13 
#define OUTPUT_5     (74)     //PE10 
#define OUTPUT_6     (62)     //PD14
#define OUTPUT_7     (103)    //PG7 
#define OUTPUT_8     (75)     //PE11 

#define RESET_DEFAULT     (77)     //PE13 

//LED PORT DEFINED
#define LED_1       (116)   //PH4
#define LED_2       (50)    //PD2
#define LED_3       (60)    //PD12 
#define LED_4       (128)   //PI0
#define LED_5       (135)    //PI7
#define LED_6       (40)    //PC8
#define LED_7       (72)   //PE8
#define LED_8       (108)   //PG12

#define ALARM_PORT   (73)    //PE9
#define SYSTEM_LED   (126)   //PH14
#define APP_LED      (24)    //PB8

#define OUTPUT_1S     "PE0" 
#define OUTPUT_2S     "PD15"  
#define OUTPUT_3S     "PI2"
#define OUTPUT_4S     "PC13"
#define OUTPUT_5S     "PE10" 
#define OUTPUT_6S     "PD14" 
#define OUTPUT_7S     "PG7" 
#define OUTPUT_8S     "PE11"

#define RESET_DEFAULT_S   "PE13"

//LED PORT DEFINED  
#define LED_1S      "PH4"
#define LED_2S      "PD2"  
#define LED_3S      "PD12"  
#define LED_4S      "PI0"
#define LED_5S      "PI7"
#define LED_6S      "PC8"
#define LED_7S      "PE8"
#define LED_8S      "PG12"

#define ALARM_PORTS "PE9"
#define SYSTEM_LEDS "PH14"
#define APP_LEDS    "PB8"



const char *gpio_out_s[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS,APP_LEDS};
const char *gpio_alarm_s[] = {ALARM_PORTS};
const char *gpio_sysled_s[] = {SYSTEM_LEDS};
const char *gpio_appled_s[] = {APP_LEDS};
const char *gpio_in_s[] = {RESET_DEFAULT_S};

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
    char dir_path[MAX_OUTPUT] = {'\0'};
    char dir_verify[4] = { '\0' };
    char dir_write[4] = {'\0'};
    dbg_printf("gpio_set_direction\n");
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
    char dir_path[MAX_OUTPUT] = {'\0'};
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
    char value_path[MAX_OUTPUT] = { '\0' };
    //dbg_printf("gpio_get_level\n");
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
    char dir_path[MAX_OUTPUT] = {'\0'};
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
//  Function:       void gpio_init(void)
//  Description:    Initialize the gpio and set the direction of each gpio
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//*******************************************************************************
void gpio_init(void)
{
    int gpio_out[GPIO_MAXNUM_OUTPUT] = {OUTPUT_1,OUTPUT_2,OUTPUT_3,OUTPUT_4,OUTPUT_5,OUTPUT_6,OUTPUT_7,OUTPUT_8};
    int gpio_led[11] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT,SYSTEM_LED, APP_LED};      

    int gpio_in[1] = {RESET_DEFAULT};    
    
    //const char *gpio_out_s[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
    //const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

    
    int ret = 0;
    int i;

    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++)
    {
        ret = gpio_export(gpio_out[i]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_out_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }
       
    for (i=0; i<11; i++)
    {
        ret = gpio_export(gpio_led[i]);
        if (ret < 0) 
        {
            if(errno != EBUSY) continue;
        }
        ret = gpio_set_direction(gpio_led_s[i], GPIO_OUT);
        if (ret < 0) continue;
    }

    gpio_set_level(gpio_alarm_s[0], 0) ;  //setup ALARM OFF
    gpio_set_level(gpio_sysled_s[0], 0) ;  //setup LINK LED OFF
    gpio_set_level(gpio_appled_s[0], 0) ;  //setup APP LED OFF
    
    
    ret = gpio_export(gpio_in[0]);
    if (ret < 0)
    {
        if(errno != EBUSY) return;
    }
    
    ret = gpio_set_direction(gpio_in_s[0], GPIO_IN);
    if (ret < 0) return;
    
}

int main() 
{ 
    gpio_init();
}