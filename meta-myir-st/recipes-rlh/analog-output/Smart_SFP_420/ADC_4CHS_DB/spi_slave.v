module SPI_slave(clk, SCK, MOSI, SSEL, fifo_wr_req, recv_data);
input clk;

input SCK, SSEL, MOSI;

output reg [39:0] recv_data;

output reg        fifo_wr_req;


//reg [2:0]         pickdata_state;
reg               byte_received;

// we handle SPI in 64-bits format, so we need a 7 bits counter to count the bits as they come in
reg [7:0] bitcnt;


//reg byte_received;  // high when a byte has been received
reg [63:0] byte_data_received;
//output reg validdata;

initial
begin
   byte_received = 0;
   //pickdata_state = 0;
 //  validdata = 1'b0;
end

// sync SCK to the FPGA clock using a 3-bits shift register
reg [2:0] SCKr;  

//wire  selactive =  byte_received; 
  
wire SCK_risingedge = (SCKr[2:1]==2'b01);  // now we can detect SCK rising edges
//wire SCK_fallingedge = (SCKr[2:1]==2'b10);  // and falling edges

// same thing for SSEL
reg [2:0] SSELr;  

wire SSEL_active = ~SSELr[1];  // SSEL is active low
//wire SSEL_startmessage = (SSELr[2:1]==2'b10);  // message starts at falling edge
//wire SSEL_endmessage = (SSELr[2:1]==2'b01);  // message stops at rising edge

// and for MOSI
reg [1:0] MOSIr;  

   
wire MOSI_data = MOSIr[1];


always @(posedge clk)
begin
  SCKr <= {SCKr[1:0], SCK};
  SSELr <= {SSELr[1:0], SSEL};
  MOSIr <= {MOSIr[0], MOSI};
end
  
always @(posedge clk)  
begin
  byte_received <= SSEL_active && SCK_risingedge && (bitcnt==63);
  if(byte_received) begin 
     //if (byte_data_received != 64'h4a4a_4a4a_4a4a_4a4a) begin
         recv_data <= byte_data_received[63:24];
         fifo_wr_req <= 1;
     //end
     //else 
     //   fifo_wr_req <= 0;
  end
  else 
     fifo_wr_req <= 0;
     
  if(~SSEL_active)
    bitcnt <= 8'b0;
  else if(SCK_risingedge) begin
      bitcnt <= bitcnt + 1'b1;
      // implement a shift-left register (since we receive the data MSB first)
      byte_data_received <= {byte_data_received[62:0], MOSI_data};
  end
  
end

// we assume that there is only one slave on the SPI bus
// so we don't bother with a tri-state buffer for MISO
// otherwise we would need to tri-state MISO when SSEL is inactive

endmodule