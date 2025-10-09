module transmitter(
            output reg tx,
			output wire clk_tx,
            output reg rq,
			output reg tp,
			input [63:0] data,
			input valid,
			input rst_n,
            input clk//,
			//input clk10m
            );  
           
reg[39:0] head = 40'h557cd215d8; 

reg[63:0] fifodata;
//reg[63:0] senddata;


reg[19:0] crc;
reg[15:0] crc_tmp;
reg[7:0] data_in;
integer i,k;
reg feedback;


reg[15:0] cnt;
reg start;
reg data_rdy;

localparam REQ_DATA   = 3'b000,
          GET_DATA   = 3'b001,
		  TX_START   = 3'b010;

reg [2:0] tx_state;

assign clk_tx = (start) ? clk : 1'b0;

initial
begin
   cnt = 0;
   data_rdy = 0;
   //count = 0;
   tx = 0;
   start = 0;
   tx_state = REQ_DATA;
   fifodata[63:0] = 64'b0;
   crc_tmp = 16'h0;
   crc = 16'h0;
end

always @(negedge clk or negedge rst_n)  
begin
    if (!rst_n)
    begin
	    tx_state <= REQ_DATA;
		tx <= 0;
		start <= 0;
    end
    else
    case (tx_state)
		REQ_DATA: begin
            if (valid) begin
			   start <= 1;
			   tx_state <= GET_DATA;
			   rq <= 1'b1;
			   cnt <= 0;
			   tp <= 1;
			end
			else begin
			   tx_state <= REQ_DATA;
			   tp <= 0;
			   rq <= 1'b0;
			   start <= 0;
			end
			tx <= 0;
		end
		GET_DATA:begin
		    rq <= 1'b0;
		    fifodata[63:0] <= data[63:0]; 
			//fifodata[63:0] <= 64'h0fff_1fff_07ff_7fff; 
			tx_state <= TX_START;
			tx <= 1;
		end
		TX_START:begin
		    if (cnt < 40)   
                begin
                tx <=  head[39];
                head <= {head[38:0],head[39]};
				if (cnt == 39) begin
				    //fifodata <= senddata;
					crc_tmp <= 16'b0;
				end
                cnt <= cnt + 1'b1;					
                end
            else if (cnt == 40)
                 begin
				     cnt <= cnt + 1'b1;
                     tx <= 0; 
                     
	        	     for(k=0; k<8; k=k+1)
                     begin
                         if (k==0)
                            data_in = fifodata[7:0];
                         else if (k==1)
                            data_in = fifodata[15:8]; 
                         else if (k==2)
                            data_in = fifodata[23:16];
	        		     else if (k==3)
                            data_in = fifodata[31:24]; 
                         else if (k==4)
                            data_in = fifodata[39:32];
						 else if (k==5)
                            data_in = fifodata[47:40];
                         else if (k==6)
                            data_in = fifodata[55:48];
                         else if (k==7)
                            data_in = fifodata[63:56];							
	        
                         for(i=7; i>=0; i=i-1)
                         begin
                             feedback     = crc_tmp[15] ^ data_in[i];
                             crc_tmp[15]  = crc_tmp[14];
                             crc_tmp[14]  = crc_tmp[13];
                             crc_tmp[13]  = crc_tmp[12];
                             crc_tmp[12]  = crc_tmp[11] ^ feedback;
                             crc_tmp[11]  = crc_tmp[10];
                             crc_tmp[10]  = crc_tmp[9];
                             crc_tmp[9]   = crc_tmp[8];
                             crc_tmp[8]   = crc_tmp[7];
                             crc_tmp[7]   = crc_tmp[6];
                             crc_tmp[6]   = crc_tmp[5];
                             crc_tmp[5]   = crc_tmp[4] ^ feedback;
                             crc_tmp[4]   = crc_tmp[3];
                             crc_tmp[3]   = crc_tmp[2];
                             crc_tmp[2]   = crc_tmp[1];
                             crc_tmp[1]   = crc_tmp[0];
                             crc_tmp[0]   = feedback;
                         end
                    end
                 end
            else if (cnt >= 41 && cnt<105)  // send out the fifodata[63:0]
                 begin
				    cnt <= cnt + 1'b1;
                    tx <= fifodata[63];
	        		fifodata[63:0] <= {fifodata[62:0],fifodata[63]};
					if (cnt == 104) 
					     crc <= {crc_tmp, 4'h5};
                 end
            else if (cnt>=105 && cnt <125)
                 begin
				   cnt <= cnt + 1'b1;
                   tx <=  crc[19];
                   crc <= {crc[18:0],crc[19]};
                 end
			else begin   // 100M / 126 = 793
			    //cnt <= cnt + 1'b1;
				//if (cnt >5000)
			    tx_state <= REQ_DATA;
			    //tx_state <= REQ_DATA;
				start <= 0;
				cnt <= 0;
				tx <=0;
			end
		end
		default: begin
		    tx_state <= REQ_DATA;
			start <= 0;
			cnt <= 0;
			tx <=0;
		end
	endcase
end

/****
reg[7:0] count;  

always @(posedge clk10m or negedge rst_n)   // 10M / 500K = 20
begin
    if (!rst_n) begin
	    rq <= 1'b0;
		data_rdy <= 0;
		count <= 0;
	end
	else begin
        if (count == 8'd0)
        begin
            if (valid) 
			begin
			    rq <= 1'b1;
				count <= count +  8'd1; 
			end	
        end 
        else if (count == 8'd1)
        begin
            rq <= 1'b0;
            senddata <= data;
			data_rdy <= 1;
			count <= count +  8'd1; 
        end 
		else if (count <= 8'd18) begin
		    data_rdy <= 0;
			count <= count +  8'd1; 
		end
		else if (count == 8'd19) begin
			count = 0; 
		end
    end	
end
****/

endmodule                     