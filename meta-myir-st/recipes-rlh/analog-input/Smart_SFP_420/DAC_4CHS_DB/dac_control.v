module dac_control(output reg[1:0] WR,  //Active low
                  output reg[1:0] A0,     
                  output reg[1:0] A1, 
                  output reg[1:0] LDAC,   //Digital Input Load DAC control
                  
                  output reg[1:0] RS,     //active low reset both input and DAC registers.
                  output reg[15:0] odata1, //Fisrt chip DAC Data
                  output reg[15:0] odata2, //Second chip DAC Data
                  
                  output reg[3:0] blink,
				  output reg[3:0] ledd,
                  output reg rq,
                  
                  input [63:0] idata,
                  input valid,
                  input clk,
                  input status
                  //input[1:0] MSB  //Power-On reset state
                  ); 
           

localparam FS_START      = 4'b0000,
          FS_RQ         = 4'b0001,
          FS_RD_FIFO    = 4'b0010,
          FS_SEL_CHA    = 4'b0011,  
          FS_WR_PUTDATA = 4'b0100,
          FS_LDAC2A     = 4'b0101, 
          FS_1ST_END    = 4'b0110,
          FS_SEL_CHB    = 4'b0111,  
          FS_WR_PUTDATB = 4'b1000,
          FS_LDAC2B     = 4'b1001,
          FS_2ST_END    = 4'b1010;

reg[63:0] data_fifo;
reg[3:0] dac_state;

initial
begin
   dac_state = FS_START;
   WR[1:0] = 2'b11;
   LDAC[1:0] = 2'b00;
   RS[1:0] = 2'b11;
   A0[1:0] = 2'b11;
   A1[1:0] = 2'b00;
   ledd[3:0] = 4'b0000;
   blink[3:0] = 4'b0000;
end
			  
always @(posedge clk) 
begin
         case(dac_state)
            FS_START:
                begin
                    if (valid)
                      dac_state = FS_RQ;
                    else 
                      dac_state <= FS_START;
                    A0[1:0] <= 2'b11; //None channel selected
                    A1[1:0] <= 2'b00; //None channel selected
                end
            FS_RQ:
                begin
                    if (status && valid)
                        rq <= 1'b1;
                    else 
                        rq <= 1'b0;
                    dac_state <= FS_RD_FIFO;
                end
            FS_RD_FIFO:
                begin
                    if (status)
                       data_fifo[63:0] <= idata[63:0];
					   //data_fifo[63:0] <= 64'h7fff_3fff_1fff_0fff;
                    else 
                       data_fifo[63:0] <= 64'h0;
                    // debugdata_fifo[63:0] <= 64'h0fff_3fff_bfff_7fff;
                    dac_state <= FS_SEL_CHA;
                    rq = 1'b0;
                end
            FS_SEL_CHA:
                begin
                    A0[1:0] <= 2'b00;
                    A1[1:0] <= 2'b00;
                    dac_state <= FS_WR_PUTDATA;
                end
            FS_WR_PUTDATA:
                begin
                    //WR[1:0] <= 2'b00;  //Set Write command, active low.
                    //odata1[15:0] <= data_fifo[15:0]; //first chip, A channel;
                    //odata2[15:0] <= data_fifo[47:32]; //Second chip, A channel;
                    
                    // Conditional WR control
                    WR[0] <= (data_fifo[15:0]   == 16'hFFFF) ? 1'b1 : 1'b0;
                    WR[1] <= (data_fifo[47:32]  == 16'hFFFF) ? 1'b1 : 1'b0;
                    
                    odata1 <= data_fifo[15:0];     // First chip, A channel
                    odata2 <= data_fifo[47:32];    // Second chip, A channel
                    
                    dac_state <= FS_LDAC2A;
                    
                    // First chip, A channel
                    if (data_fifo[15:0] != 16'hFFFF) begin
                        ledd[0]  <= (data_fifo[15:0] > 16'h00A0);
                        blink[0] <= (data_fifo[15:0] > 16'h8090);
                    end
                    
                    if (data_fifo[31:16] != 16'hFFFF) begin
                        ledd[1]  <= (data_fifo[31:16] > 16'h00A0);
                        blink[1] <= (data_fifo[31:16] > 16'h8090);
                    end
                    
                    // Second chip, A channel
                    if (data_fifo[47:32] != 16'hFFFF) begin
                        ledd[2]  <= (data_fifo[47:32] > 16'h00A0);
                        blink[2] <= (data_fifo[47:32] > 16'h8090);
                    end
                    
                    
                    // Second chip, B channel
                    if (data_fifo[63:48] != 16'hFFFF) begin
                        ledd[3]  <= (data_fifo[63:48] > 16'h00A0);
                        blink[3] <= (data_fifo[63:48] > 16'h8090);
                    end
                end
            FS_LDAC2A:
                begin
                    WR[1:0] <= 2'b11;
                    LDAC[1:0] <= 2'b11;
                    dac_state <= FS_1ST_END;
                end
            FS_1ST_END:
                begin
                    LDAC[1:0] <= 2'b00;
                    dac_state <= FS_SEL_CHB;
                end
            FS_SEL_CHB:
                begin
                    A0[1:0] <= 2'b11; //select the first chip B channel
                    A1[1:0] <= 2'b11; //select the second chip B channel
                    dac_state <= FS_WR_PUTDATB;
                end
            FS_WR_PUTDATB:
                begin
                    //WR[1:0] <= 2'b00;  //Set Write command, active low.
                    //odata1[15:0] <= data_fifo[31:16]; //first chip, B channel;
                    //odata2[15:0] <= data_fifo[63:48]; //Second chip, B channel;
                    
                    // Conditional WR control
                    WR[0] <= (data_fifo[31:16]  == 16'hFFFF) ? 1'b1 : 1'b0;
                    WR[1] <= (data_fifo[63:48]  == 16'hFFFF) ? 1'b1 : 1'b0;
                    
                    odata1[15:0] <= data_fifo[31:16];     // First chip, B channel
                    odata2[15:0] <= data_fifo[63:48];     // Second chip, B channel
                    
                    dac_state = FS_LDAC2B;
                end
            FS_LDAC2B:
                begin
                    WR[1:0] <= 2'b11;
                    LDAC[1:0] <= 2'b11;
                    dac_state <= FS_2ST_END;
                end
            FS_2ST_END:
                begin
                    LDAC[1:0] <= 2'b00;
                    dac_state <= FS_START;
                end
     
            default:
                begin
                   dac_state <= FS_START;
                end
         endcase
end         
endmodule                     

