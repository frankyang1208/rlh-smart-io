`timescale 1ns / 1ps
/******************************************************************************************************************************/
//      UART TX Module, the input signal wrsign the the triggle of sending, the sending clock is 16 times of the real baud rate
/*******************************************************************************************************************************/

module uartrx(
				  input              clk,       //sampling clock, it is 16 times of the real baud rate
          input              rx,        //uart signal incoming
          output   reg[7:0]  dataout,   //the received 8 bits data    
          output   reg       rdsig,     // line status, high is busy, low is idle
          output   reg       dataerror, // the rx data was wrong
          output   reg       frameerror // the rx frame was wrong
	  );

reg [7:0] cnt;
reg       rxbuf, rxfall, receive;
reg       presult, idle;     

parameter paritymode = 1'b0;

//check the falling edge of line 
always@(posedge clk)
begin	
   rxbuf  <= rx;
   rxfall <= rxbuf & (~rx);
end


always@(posedge clk)
begin	
   if (rxfall && (~idle)) // checked the falling edge and the line is idle, start the receiving process
   begin
       receive <= 1'b1;
   end
   else if (cnt == 8'd175) // one frame already was received
   begin
       receive <= 1'b0;
   end
end


always@(posedge clk)
begin		
    if (receive == 1'b1)
    begin
        case (cnt)
        8'd0:   
            begin
                idle  <= 1'b1;
                rdsig <= 1'b0;
                cnt  <= cnt + 1'b1;
            end
            
        8'd24:  //the 1st bit  
            begin
                idle  <= 1'b1;
                dataout[0] <= rx;
                presult <= paritymode ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;
            end
            
        8'd40:  // the 2nd bit 
            begin   
                idle  <= 1'b1;
                dataout[1] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;      
            end 
              
        8'd56:  // the 3rd bit  
            begin  
                idle  <= 1'b1;
                dataout[2] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;       
            end

        8'd72:  // the 4th bit 
            begin   
                idle  <= 1'b1;
                dataout[3] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;        
            end
            
        8'd88:  // the 5th bit    
            begin
                idle  <= 1'b1;
                dataout[4] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;       
            end
            
        8'd104:  // the 6th bit    
            begin
                idle  <= 1'b1;
                dataout[5] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;        
            end
            
        8'd120:  // the 7th bit 
            begin   
                idle  <= 1'b1;
                dataout[6] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b0;        
            end

        8'd136:  // the 8th bit 
            begin   
                idle  <= 1'b1;
                dataout[7] <= rx;
                presult <= presult ^ rx;
                cnt  <= cnt + 1'b1;
                rdsig <= 1'b1;        
            end

        8'd152:  // the parity bit 
            begin   
                if (presult == rx)
                   dataerror <= 0;
                else 
                   dataerror <= 1;
                idle <= 1'b1;
                cnt  <= cnt + 1'b1;        
            end

        8'd168:  // the stop bit 
            begin   
                idle <= 1'b1;
                cnt  <= cnt + 1'b1; 
                if (1'b1 == rx)
                    frameerror <= 0;
                else 
                    frameerror <= 1; 
                rdsig <= 1'b1;       
            end            

        default:
            begin
                cnt  <= cnt + 1'b1; 
            end
        endcase
    end
    else 
    begin
        cnt <= 8'b0;
        idle <= 1'b0;
        rdsig <= 1'b0;
    end
end
endmodule