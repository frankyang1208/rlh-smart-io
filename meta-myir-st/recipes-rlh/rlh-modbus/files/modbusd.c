/*********************************************************************
 *
 *	        MODBUS TCP DAEMON  Application
 *      -Implements an MODBUS Server over TCP on port 502
 *
 *********************************************************************
 * FileName:        modbusd.c
 * Dependencies:    TCP
 * Processor:       ARM9

 * Company:         RLH Industries, Inc.
 *
 * Author               Date    	Comment
 *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 * Frank K. Yang     Jan/29/19        Original
 * 
 ********************************************************************/

#include <string.h>
#include <stdbool.h>
#include <mysql.h>
#include <stdlib.h>
#include <stdio.h>
#include <arpa/inet.h>  //提供IP地址转换函数
#include <unistd.h>   //针对系统调用的封装    fork,pipe 各种i/o原语 read write 等
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <netinet/in.h>    //互联网地址族   定义数据结构sockaddr_in
#include <ctype.h>    //一批C语言字符分类函数 用于测试字符是否属于特定的字符类别  topper()在这里
#include <ifaddrs.h>
#include <fcntl.h>
#include <sys/types.h>
#include <signal.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/shm.h>
#include <time.h>
#include <errno.h>
#include <pthread.h>
#include <sys/select.h>
#include "GenericTypeDefs.h"

// Defines which port the server will listen on
//#define MODBUS_PORT         502

//Define for buffer size
//#define REG_SIZE          8
//#define DEBUG 1

#ifdef DEBUG
#define dbg_printf(fmt, args...) printf(fmt, ##args)
#define dbg_perror(msg) (perror(msg))
#else
#define dbg_printf(fmt, args...)
#define dbg_perror(msg)
#endif

#define MODBUS_RX_BUFFER_SIZE   300
#define MODBUS_TX_BUFFER_SIZE   300
#define INVALID_SOCKET          -1

//Modbus Functions
#define	READCOIL		              1    // read contact state
#define READDISCRETEINPUTS        2    //read ip's alarm state
#define READHOLDINGREGISTERS      3
#define READINPUTREGISTERS        4    //read input registers
#define	WRITESINGLECOIL		        5    // Write single coil 
#define	WRITESINGLEREGISTER	      6
#define	WRITEMULTIPLECOILS        15
#define	WRITEMULTIPLEREGISTER     16

//Modbus Errors
#define ILLEGAL_FUNCTION_CODE   0x01u
#define ILLEGAL_DATA_ADDRESS    0x02u
#define ILLEGAL_DATA_LEN        0x03u
#define ILLEGAL_DATA_VALUE      0x03u
#define SLAVE_DEVICE_BUSY       0x06u

//Position of the data in the frame
#define MODBUS_UNITID           6
#define MODBUS_FUNCTIONCODE     7
#define MODBUS_BYTE_COUNT       8
#define MODBUS_DATASTART        13
#define MODBUS_EXCEPTIONCODE    8

#define CONTROL_OFF             0
#define CONTROL_ON              1
#define CONTROL_AUTO            2



//number of words available for READ HOLDING REGISTER
#define MAX_REG_SIZE 50u //is it same as HOLDING REG SIZE

#define GPIO_MAXNUM_INPUT    8

#define MAXNUM_THREADS     16

typedef unsigned short WORD;
typedef unsigned long DWORD;

//Modbus command structure
typedef struct
{
    WORD TransactionID;       //Transaction ID
    WORD ProtocolID;          //Protocol ID
    WORD Length;                  //Length
    unsigned char UnitID;                  //Unit ID
    unsigned char FunctionCode;            //Function code
    WORD startaddress;        //Starting register address
    WORD numberofregister;    //Number of registers
} t_command;                //MODBUS_COMMAND

//t_command command;


typedef struct
{
    int enable;
    int port;
    int func_address[4];
    int func_quantity[4];
    int state_base[8];
    int sockfd, newsockfd;
	struct sockaddr_in addr, caddr;
	int addr_len; 
	int caddr_len;	
} t_modbus;

t_modbus modbus;

fd_set active_fd_set, read_fd_set;


//Function Prototypes
void modbusdaemon(void);
int processreceivedmessage(char* rxbuff, t_command *command);
WORD combineshort(unsigned char high, unsigned char low);
void modbuserror(unsigned char ExceptionCode, char* rxbuff, char* txbuff);
int readsinglecoil(char *rxbuff, char *txbuff);
int init_daemon(void) ;
void SetBit(char *a, int i);
void ClearBit(char *a, int i);

//void * get_output_status_direct(void *arg);
int read_from_client (int filedes, char *buffer);
void loopcheckmodbusupdated(void);

void SetBit(char *a, int i)
{
    *a |= (1<<i);
}

void ClearBit(char *a, int i)
{   
   *a &= (~(1<<i));    
}

unsigned char IsSet(const char a, int i)
{
   if (a & (1<<i)) 
     return 1;
   else 
     return 0;
}

WORD combineshort(unsigned char high, unsigned char low)
{
   WORD temp = 0;
   temp = temp | high;
   temp = temp << 8;
   return temp | low;	
}


int init_daemon(void) 
{ 
	int pid; 
	int i; 
 
	//忽略终端I/O信号，STOP信号
	signal(SIGTTOU,SIG_IGN);
	signal(SIGTTIN,SIG_IGN);
	signal(SIGTSTP,SIG_IGN);
	signal(SIGHUP,SIG_IGN);
	
	pid = fork();
	if(pid > 0) {
		exit(0); //结束父进程，使得子进程成为后台进程
	}
	else if(pid < 0) { 
		return -1;
	}
 
	//建立一个新的进程组,在这个新的进程组中,子进程成为这个进程组的首进程,以使该进程脱离所有终端
	setsid();
 
	//再次新建一个子进程，退出父进程，保证该进程不是进程组长，同时让该进程无法再打开一个新的终端
	pid=fork();
	if( pid > 0) {
		exit(0);
	}
	else if( pid< 0) {
		return -1;
	}
 
	//关闭所有从父进程继承的不再需要的文件描述符
	for(i=0;i< NOFILE;close(i++));
 
	//改变工作目录，使得进程不与任何文件系统联系
	chdir("/");
 
	//将文件当时创建屏蔽字设置为0
	umask(0);
 
	//忽略SIGCHLD信号
	signal(SIGCHLD,SIG_IGN); 
	
	return 0;
}
 


/*****************************************************************************
  Function:
	int ProcessReceivedMessage(void)

  Summary:
        Decodes Modbus commands. 
        Also, tests if this server supports the requested Modbus command

 *   Parameters:
	None

  Returns:
  	None
  	
  Modbus TCP frame format (pimarily used on Ethernet networks)
  Name                length(bytes)             Function
  Transaction id          2                  For snc between messages of server and client
  Protocol id             2                   0 for Modbus/TCP
  length field            2                   Number of remaining bytes in this frame
  Unit id                 1                   Slave address ( 255 if not used) 
  Function code           1                   Function codes as in other variants
  Data bytes              n                   Data as response or commands
  ***************************************************************************/
int processreceivedmessage(char* rxbuff, t_command *command)
{
    //Transaction Identifier
    command->TransactionID = combineshort(rxbuff[0], rxbuff[1]);
    //Protocol Identifier
    command->ProtocolID = combineshort(rxbuff[2], rxbuff[3]);
    //Number of bytes to receive
    command->Length = combineshort(rxbuff[4], rxbuff[5]);
    //Unit Identifier
    command->UnitID = rxbuff[6];
    //Function code
    command->FunctionCode = rxbuff[7];
    //Address
    //MODBUS_COMMAND.startaddress = combineshort(MODBUS_RX[8], MODBUS_RX[9]);
    
   //Number of Register or Quantity
    //MODBUS_COMMAND.numberofregister = combineshort(MODBUS_RX[10], MODBUS_RX[11]);
    
    //Verify the function code
    if ( command->FunctionCode != READCOIL)   //  ||
    	   // command->FunctionCode == WRITESINGLEREGISTER  || 
    	   // command->FunctionCode == WRITEMULTIPLEREGISTER ||
    	   // command->FunctionCode == WRITESINGLECOIL  ||
    	   // command->FunctionCode == WRITEMULTIPLECOILS ||
    	   // command->FunctionCode == READHOLDINGREGISTERS)
    	// )
    {
        return -1;
    }
    return 0;
}


/*****************************************************************************
  Function:
	void modbuserror(unsigned char ExceptionCode, char* rxbuff, char* txbuff)

  Summary:
        Build The ERROR message

 * Parameters:
	 rxbuff: pointer to the received request message
   txbuff: Point to the outgoing response message
   ExceptionCode: the code of error
  Returns:
  	NONE
  	
  ***************************************************************************/
void modbuserror(unsigned char ExceptionCode, char* rxbuff, char* txbuff)
{
    rxbuff[4] = 0x00;
    rxbuff[5] = 0x03;
    rxbuff[MODBUS_FUNCTIONCODE] += 0x80;
    rxbuff[MODBUS_EXCEPTIONCODE] = ExceptionCode;   //MODBUS_RX[8]
     //Copy MODBUS_RX into MODBUS_TX and send MODBUS_TX as response
    memcpy(txbuff, rxbuff, 9);
}

int
read_from_client (int filedes, char *buffer)
{
  int nbytes;

  nbytes = read (filedes, buffer, 512);
  if (nbytes < 0)
    {
      // Read error. 
      return -1;
    }
  else if (nbytes == 0)
    /* End-of-file. */
    return -1;
  else
    {
      return nbytes;
    }
}

/*****************************************************************************
  Function:
	void modbusdaemon(void)

  Summary:
       Modbus daemon

 * Parameters:
	     NONE
  Returns:
  	NONE
  	
  ***************************************************************************/
void modbusdaemon(void)
{
	  static int tempport = 0;
	  static time_t checkstart;
    static pthread_t tidp1,tidp2;
    //const char *use_database = "use smart_db;"; 
    
    //static pthread_t tid[MAXNUM_THREADS];
	  int k, i;
	  //static int nopid;
	  
	  int ret,rc, on = 1;
    struct timeval timeout = {3, 0};  //初始化超时时间3 seconds
	  
	  char rxbuff[MODBUS_RX_BUFFER_SIZE];
    char txbuff[MODBUS_TX_BUFFER_SIZE];
    int length;
    
    t_command command; 
	  
	  static enum _ModbusState
	  {
	  	 //SM_INIT_MYSQL ,
	  	 SM_PREPARE = 0,
	  	 SM_CHECK_UPDATED,
	  	 SM_CREATE_SOCK,
	  	 SM_BIND,
	  	 SM_LISTEN,
	  	 SM_ACCEPT,
	  	 SM_OPERATION,
	  	 SM_CLOSE_SOCK
	  	 //SM_CLOSE_MODBUS
	  } modbusstate = SM_PREPARE;
	
	  switch (modbusstate)
	  {
	      case SM_PREPARE:
	          sleep(2);  ////have to wait the main app (systemd) to initilize the IO port first.
	          modbus.sockfd = -1; 
	          //pthread_create(&tidp1, NULL, checkmodbusupdated, NULL);
	          modbusstate = SM_CHECK_UPDATED;
	          //break;
	          
	      case SM_CHECK_UPDATED:
	          //if (pthread_kill(tidp1,0) != 0) // return 0 means the tidp1 thread still is live
    	      //{
    	      //    pthread_create(&tidp1, NULL, checkmodbusupdated, NULL);
    	      //}
    	      dbg_printf("modbus.enable is %d\n",modbus.enable);
	  		    if (modbus.enable) {
	  		    	  if (tempport != modbus.port) {
	  		    	  	   if (modbus.sockfd != -1) {
	  		        	  	  modbusstate = SM_CLOSE_SOCK;	
	  		        	   }
	  		             tempport = modbus.port;
	  		             dbg_printf("go to SM_CREATE_SOCK\n");
	  		        }
	  		        else {  //modbus.enable and modbus.port are same as before.
	  		        	  if (modbus.sockfd == -1) {
	  		        	  	  modbusstate = SM_CREATE_SOCK;
	  		        	  	  dbg_printf("go to SM_CREATE_SOCK\n");
	  		        	  }
	  		        	  else { 
	  		        	  	  modbusstate = SM_ACCEPT;
	  		        	  }
	  		        }
	  		    }
	  		    else {
	  		    	 if (modbus.sockfd != -1) {
	  		        	 close(modbus.sockfd);   //sucess return 0, error return -1
	                 modbus.sockfd = -1;	
	  		       }
	  		    	 dbg_printf("go to sleep(2)\n");
	  		    	 sleep(2);  //will check it 2 seconds later again
	  		    }
	  		    break;
	  		
	  	  case SM_CREATE_SOCK:
	  		    if  ((modbus.sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0 ) {
	  		    	   break;
	  		    }
	  		    rc = setsockopt(modbus.sockfd, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
	    		  if (rc < 0)
            {
               dbg_perror("setsockopt() failed");
               close(modbus.sockfd);
               break;
            }
	  		    modbusstate = SM_BIND;
	  		    checkstart = time(NULL);
	  		    dbg_printf("SM_CREATE_SOCK\n");
	  		    //break;
	  		
	      case SM_BIND:
	          modbus.addr_len = sizeof(struct sockaddr_in);
	          modbus.caddr_len = sizeof(struct sockaddr_in);
	  		    memset(&modbus.addr, 0, modbus.addr_len);
	          modbus.addr.sin_family = AF_INET;
	          modbus.addr.sin_port = htons(modbus.port);
	          modbus.addr.sin_addr.s_addr = htonl(INADDR_ANY);
	          //bind; if sucess return 0, otherwise return SOCKET_ERROR
	          if (bind(modbus.sockfd, (struct sockaddr *)&modbus.addr, modbus.addr_len) < 0)
	          {
     			     if (time(NULL) - checkstart > 5) {
	  			         modbusstate = SM_CLOSE_SOCK;
	  			         dbg_printf("SM_BIND failed\n");
	  		       }
	  	         break;
	          }
	          modbusstate = SM_LISTEN;
	          checkstart = time(NULL);
	          dbg_printf("SM_BIND\n");
	  		    //break;
	  		
	  	  case SM_LISTEN: 
	  	     if (listen(modbus.sockfd, 10) < -1)  { //backlog=GPIO_MAXNUM_INPUT*2
	  	     	   if (time(NULL) - checkstart > 10) {
	  			         modbusstate = SM_CLOSE_SOCK;
	  		       }
	  	         break;
           }
           modbus.newsockfd = INVALID_SOCKET;
           //FD_ZERO(&read_fd_set);	
           fcntl(modbus.sockfd, F_SETFL, fcntl(modbus.sockfd, F_GETFL) | O_NONBLOCK);  //Set the sink.sockfd to no-block
           FD_ZERO(&active_fd_set);
           FD_SET(modbus.sockfd, &active_fd_set);
	         modbusstate = SM_ACCEPT;
	         checkstart = time(NULL);
	  	     //break;
	  		
	  	  case SM_ACCEPT:
	    	case SM_OPERATION:
	    		   while(1) 
	    		   {
			            timeout.tv_sec = 0;  //every loop, we need assign timeout again
                        timeout.tv_usec = 1000;
                        //FD_ZERO(&active_fd_set);
			                  //
                        read_fd_set = active_fd_set;  //every loop, we need assign read_fd_set again 
                        rc = select (FD_SETSIZE, &read_fd_set, NULL, NULL, &timeout);
                        if (rc < 0 && rc != -1)
                        {
                            dbg_perror ("select");
                            //sleep(2);
                            modbusstate = SM_CLOSE_SOCK;
                            break;
                        }
                        else if (rc == -1 ) //|| ret == 0)  // it is not an error
                       	{
                       		  break;
                       	}
                        else if (rc == 0 ) //timeout
                 	    {
                 	    	  //dbg_printf("Timeout\n");
                 	    	  break;
                 	    }
                 
                        /* Service all the sockets with input pending. */
                        for (i = 0; i < FD_SETSIZE; i++)
                        {
                            if (FD_ISSET (i, &read_fd_set))
                            {
                                if (i == modbus.sockfd)
                                {
                                    //Connection request on original socket.
                                    modbus.newsockfd = accept(modbus.sockfd, (struct sockaddr *)&modbus.caddr, (socklen_t *)&modbus.caddr_len);
                                    if (modbus.newsockfd < 0)
                                      {
                                          dbg_perror ("accept");
                                          modbusstate = SM_CHECK_UPDATED;
                                          break;
                                      }
                                    FD_SET (modbus.newsockfd, &active_fd_set);
                                }
                                else //if (i == dnpCtr.newsockfd)
                                {
                                    // Data arriving on an already-connected socket. 
                                    length = read_from_client (i, rxbuff);
                                    if (length <= 0)
                                      {
                                          close (i);
                                          modbusstate = SM_CHECK_UPDATED;
                                          FD_CLR (i, &active_fd_set);
                                          break;
                                      }
                                    else 
                                    	 {
                                    	 	   dbg_printf("Rx length is %d, the socket i = %d,  modbus.newsockfd = %d\n", length, i, modbus.newsockfd);
	                                        rxbuff[length] = '\0';
	                                        if (processreceivedmessage(rxbuff, &command) == 0) 
	                                           {
	                                               switch(command.FunctionCode) 
	                                               {
	                                                   case READCOIL:
	                                                   	   ret = readsinglecoil(rxbuff, txbuff);
	                                                   	   break;
	                                                   
	                                                   default:
	                                                   	   modbuserror(ILLEGAL_FUNCTION_CODE,rxbuff, txbuff);
                                                          memcpy(txbuff, rxbuff, 9);
	                                                   	   ret = 9;
	                                                   	   break;
	                                               }
	                                           } 
	                                         else 
	                                           {
	                                               modbuserror(ILLEGAL_FUNCTION_CODE,rxbuff, txbuff);
                                                 memcpy(txbuff, rxbuff, 9);
	                                               ret = 9;
	                                           }
	                                         dbg_printf("ret length is %d\n",ret);
	                                         if (ret <0)
	                                          {
	                                          	    modbuserror(ILLEGAL_FUNCTION_CODE,rxbuff, txbuff);
                                                 memcpy(txbuff, rxbuff, 9);
	                                               ret = 9;
	                                          }
	                                          send(i, txbuff, ret, 0);  //response to modbus client
                                    	 }
                                }
                            }
                        }
	           
	           }
	           modbusstate = SM_CHECK_UPDATED;
	  		   break;	   
    
	      case SM_CLOSE_SOCK:
	         close(modbus.sockfd);   //sucess return 0, error return -1
	         modbus.sockfd = -1;
	         modbusstate = SM_PREPARE;
	         dbg_printf("SM_CLOSE_SOCK\n");
	         break;
	  		
	      default:
	         //mysql_close(&mysql);
	         modbusstate = SM_PREPARE;
	         break;
	  
    }
}

void loopcheckmodbusupdated(void)
{
	MYSQL mysql;
	MYSQL_RES *res;
    MYSQL_ROW row;
    int i;
    int changed = 0;
    char s[70];
  
    static time_t checkstart = 0;
    static bool firsttime = true;
		 
	if (time(NULL) - checkstart > 2)
	{
        mysql_init(&mysql);  //Before connect mysql, initialize the handler first
        if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
	    {
	        mysql_close(&mysql);  //close mysql connection
	        return;
	    }
	    mysql_query(&mysql, "use smart_db;");
	      
	    if (mysql_query(&mysql, "select modbus from updated for update;") == 0) 
        { 
            res = mysql_store_result(&mysql);
            row = mysql_fetch_row(res);
            if (row[0] != NULL) {
            	changed = atoi(row[0]);
            }
            mysql_free_result(res);
        }
        
        if (changed == 1 || firsttime == true) 
        {
	        firsttime = false;
	        mysql_query(&mysql, "UPDATE updated set modbus=0;");
	        
	        if (mysql_query(&mysql, "select * from modbus_conf for update;") == 0)  //sucess return 0
            { 
                res = mysql_store_result(&mysql);
                row = mysql_fetch_row(res);
                if (row[0] != NULL) {
                	modbus.enable = atoi(row[0]);
                }
                if (row[1] != NULL) {
                	modbus.port = atoi(row[1]);
                }
                mysql_free_result(res);
            }
            
            if (mysql_query(&mysql, "select * from modbus_func_conf for update;") == 0)  //sucess return 0
            { 
                res = mysql_store_result(&mysql);
                row = mysql_fetch_row(res);
                if (row[0] != NULL) 
                {
                    modbus.func_address[0] = atoi(row[0]);
                }
                if (row[1] != NULL) 
                {
                    modbus.func_quantity[0] = atoi(row[1]);
                }
                
                if (row[2] != NULL) 
                {
                    modbus.func_address[1] = atoi(row[2]);
                }
                if (row[3] != NULL) 
                {
                    modbus.func_quantity[1] = atoi(row[3]);
                }
                
                if (row[4] != NULL) 
                {
                    modbus.func_address[2] = atoi(row[4]);
                }
                if (row[5] != NULL) 
                {
                    modbus.func_quantity[2] = atoi(row[5]);
                }
                
                if (row[6] != NULL) 
                {
                    modbus.func_address[3] = atoi(row[6]);
                }
                if (row[7] != NULL) 
                {
                    modbus.func_quantity[3] = atoi(row[7]);
                }
               
                mysql_free_result(res);
            }
        }
        mysql_close(&mysql);  //close mysql connection
        checkstart = time(NULL);
    }
}


/*****************************************************************************
  Function:
	int readsinglecoil(char *rxbuff, char *txbuff)

  Summary:
        Build function 1: Single Coil message

 * Parameters:
	 rxbuff: pointer to the received request message
   txbuff: Point to the outgoing response message
  Returns:
  	The length of the response message
  	
  ***************************************************************************/
int readsinglecoil(char *rxbuff, char *txbuff)   
{
    BYTE i;
    BYTE value;
    int position[GPIO_MAXNUM_INPUT];
    int bytes, order,inbyte;
    //char arrayofbyte[1000];
    int startaddress, numberofregister;
    
    MYSQL mysql;
    MYSQL_RES *res;
    MYSQL_ROW row;
    char s[50]; 
    char arrayofbyte[260];
    
    mysql_init(&mysql);  
    if (!mysql_real_connect(&mysql,"localhost",  "root", "rlh@admin", NULL, 3306, NULL,   0))
	  {
	      mysql_close(&mysql);  //close mysql connection
	      return -1;
	  }
	  mysql_query(&mysql, "use smart_db;");
    
    
    startaddress = combineshort(rxbuff[8], rxbuff[9]);
    numberofregister = combineshort(rxbuff[10], rxbuff[11]);
    
    for (i=0; i<GPIO_MAXNUM_INPUT; i++)
    {
    	   modbus.state_base[i] = 0;
           position[i] = -1;
    	   if ( modbus.state_base[i] >= startaddress && modbus.state_base[i] <= startaddress + numberofregister) 
    	   {
    	   	   position[i] = modbus.state_base[i] - startaddress;
    	   }
    }
    
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
    	  if (position[i] != -1)
    	  	 break;
    }
    
    if (i==GPIO_MAXNUM_INPUT) 
    {
    		modbuserror(ILLEGAL_DATA_ADDRESS, rxbuff, txbuff);
    		mysql_close(&mysql);
        return 9;
    }
    
    bytes = numberofregister/8;
    if (numberofregister%8 != 0) bytes++;
    
    memset(arrayofbyte, 0, bytes+2);  
    
    rxbuff[5] = 3 + bytes;  //length = Unit ID(1) + Func code(1) + Byte count(1) + code(1)
    rxbuff[7] = 1; //func code
    rxbuff[8] = bytes; //Byte Count
    
    for (i=0; i<GPIO_MAXNUM_INPUT; i++) 
    {
    	  if (position[i] != -1) {
    	  	   sprintf(s, "select status from input where id=%d for update;",  i); 
             if (mysql_query(&mysql, s) == 0) 
             {
                res = mysql_store_result(&mysql);
                row = mysql_fetch_row(res);
                if (row[0] != NULL) {
                	 value = atoi(row[0]);
		            }
		            mysql_free_result(res);
             }
    	       order = position[i] / 8;
    	       inbyte = position[i] % 8;
    	       if (value == 1) 
    	       {
    	      		 SetBit(&arrayofbyte[order], inbyte);
    	       } 
    	  }
    }
    
    for (i=0; i<bytes; i++) 
    {
        rxbuff[9+i] = arrayofbyte[i];
    }
    //free();
    memcpy(txbuff, rxbuff, 9+bytes);
    mysql_close(&mysql);
    dbg_printf("return value is %d\n", 9+bytes);
    return 9+bytes;
}


int main() 
{ 
    init_daemon();
    while(1) { 
    	loopcheckmodbusupdated();
        modbusdaemon();
    } 
    return 0;
}


