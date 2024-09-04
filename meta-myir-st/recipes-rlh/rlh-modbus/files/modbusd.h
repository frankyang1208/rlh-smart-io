/*********************************************************************
 *
 *	MODBUS TCP Server Example Application
 *      -Implements an MODBUS Server over TCP on port 502
 *
 *********************************************************************
 * FileName:        MODBUSD.h
 * Dependencies:    TCP
 * Processor:       ARM9
				
 * Company:         RLH Industries, Inc.
 *
 * Author               Date    	Comment
 *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 * Frank K. Yang     Feb/1/19           Original
 * 
 *                                  
 *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 *
 *   
 *
 ********************************************************************/

// Defines which port the server will listen on
#define MODBUS_PORT         502

//Define for buffer size
#define REG_SIZE          8
#define MODBUS_RX_BUFFER_SIZE   60
#define MODBUS_TX_BUFFER_SIZE   60
#define  INVALID_SOCKET          -1



//Modbus Functions
#define	READCOIL		          1    // read contact state
#define READDISCRETEINPUTS        2    //read ip's alarm state
#define READHOLDINGREGISTERS      3
#define READINPUTREGISTERS        4    //read input registers
#define	WRITESINGLECOIL		      5    // Write single coil 
#define	WRITESINGLEREGISTER	      6
#define	WRITEMULTIPLECOILS        15
#define	WRITEMULTIPLEREGISTER     16

//Modbus Errors
#define ILLEGAL_FUNCTION_CODE   0x01u
#define ILLEGAL_DATA_ADDRESS    0x02u
#define ILLEGAL_DATA_LEN        0x03u
#define ILLEGAL_DATA_VALUE      0x04u

//Position of the data in the frame
#define MODBUS_UNITID           6
#define MODBUS_FUNCTIONCODE     7
#define MODBUS_BYTE_COUNT       8
#define MODBUS_DATASTART       13
#define MODBUS_EXCEPTIONCODE    8


//number of words available for READ HOLDING REGISTER
#define MAX_REG_SIZE 50u //is it same as HOLDING REG SIZE


typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned long DWORD;

//Modbus command structure
typedef struct
{
    WORD TransactionID;       //Transaction ID
    WORD ProtocolID;          //Protocol ID
    WORD Length;                  //Length
    BYTE UnitID;                  //Unit ID
    BYTE FunctionCode;            //Function code
    WORD StartAddress;        //Starting register address
    WORD NumberOfRegister;    //Number of registers
} _MODBUS_COMMAND;                //MODBUS_COMMAND

_MODBUS_COMMAND MODBUS_COMMAND;


typedef struct
{
    int enable;
    int port;
    int baseaddr;
    int lenaddr; 

    int sockfd, newsockfd;
	  struct sockaddr_in addr, caddr;
	  int addr_len; 
	  int caddr_len;	
} _MODBUS_PARA;


_MODBUS_PARA modbus;

BYTE MODBUS_RX[MODBUS_RX_BUFFER_SIZE];          //MODBUS TCP buffer
BYTE MODBUS_TX[MODBUS_TX_BUFFER_SIZE];          //Buffer to transfer MODBUS response

void modbusdaemon(void);
int  ProcessReceivedMessage(void);
WORD combineshort(BYTE high, BYTE low);
void ModbusError(unsigned char ErrNum);
int init_daemon(void) ;

void ModbusError(unsigned char ErrNum);
void ReadSingleCoil(void);
void WriteMultipleRegister(void);
void WriteSingleRegister(void);
void ReadDiscreteInputs(void);


