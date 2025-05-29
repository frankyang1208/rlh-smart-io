#include <iostream>
#include <fstream>
#include <string.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>   
#include <ctype.h>    
#include <fcntl.h>
#include <sys/types.h>

#define RLH_SMART_OUTPUT
#define DEBUG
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
#define GPIO_MAXNUM_INPUT  4
#define GPIO_MAXNUM_OUTPUT 4

//INPUT PORT DEFINED
//0  16  32  48  64  80  96  112  128
//A   B  C   D   E   F   G   H    I
#define INPUT_1     (64)     //PE0    
#define INPUT_2     (63)     //PD15 
#define INPUT_3     (130)    //PI2
#define INPUT_4     (45)     //PC13  
#define OUTPUT_1    (74)     //PE10 
#define OUTPUT_2    (62)     //PD14
#define OUTPUT_3    (103)    //PG7 
#define OUTPUT_4    (75)     //PE11 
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
#define OUTPUT_1S    "PE10"
#define OUTPUT_2S    "PD14"
#define OUTPUT_3S    "PG7" 
#define OUTPUT_4S    "PE11" 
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


const char *gpio_io_s[] = {INPUT_1S, INPUT_2S, INPUT_3S, INPUT_4S, OUTPUT_1S, OUTPUT_2S, OUTPUT_3S, OUTPUT_4S};
const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};
const char *gpio_alarm_s[] = {ALARM_PORTS};
const char *gpio_sysled_s[] = {SYSTEM_LEDS};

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
//  Function:       void gpio_init(void)
//  Description:    Initialize the gpio and set the direction of each gpio
//  Input:          None
//  Output:         None
//  Return:         none
//  Others:         NONE
//*******************************************************************************
void gpio_init(void)
{
    int gpio_io[8] = {INPUT_1,INPUT_2,INPUT_3,INPUT_4,OUTPUT_1,OUTPUT_2,OUTPUT_3,OUTPUT_4};
    int gpio_led[9] = {LED_1,LED_2,LED_3,LED_4,LED_5,LED_6,LED_7,LED_8,ALARM_PORT};                                          
    
    //const char *gpio_out_s[] = {OUTPUT_1S,OUTPUT_2S,OUTPUT_3S,OUTPUT_4S,OUTPUT_5S,OUTPUT_6S,OUTPUT_7S,OUTPUT_8S};
    //const char *gpio_led_s[] = {LED_1S,LED_2S,LED_3S,LED_4S,LED_5S,LED_6S,LED_7S,LED_8S,ALARM_PORTS,SYSTEM_LEDS};

    
    int ret = 0;
    int i;

    for (i=0; i<GPIO_MAXNUM_INPUT; i++)
    {
        ret = gpio_export(gpio_io[i]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_io_s[i], GPIO_IN);
        if (ret < 0) continue;
    }
    
    for (i=0; i<GPIO_MAXNUM_OUTPUT; i++)
    {
        ret = gpio_export(gpio_io[i+4]);
        if (ret < 0)
        {
            if(errno != EBUSY) continue;
        }
        
        ret = gpio_set_direction(gpio_io_s[i+4], GPIO_OUT);
        if (ret < 0) continue;
    }
       
    for (i=0; i<9; i++)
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
}



//****************************************************************************
//  Function:
//    void set_bit(unsigned char *a, int i)
//    void clear_bit(unsigned char *a, int i)
//    char is_set(const unsigned char a, int i)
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


int main() 
{ 
    gpio_init();
    
    return 0;
}


  

