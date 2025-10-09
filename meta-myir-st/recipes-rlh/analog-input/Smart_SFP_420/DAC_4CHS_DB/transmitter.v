module transmitter(
            output reg tx,
			output wire clk_tx,
            output reg rq,
			output reg tp,
			input rst_n,
            input clk,
			input clk2m,
            input [39:0] data,
			input valid
            
            );  
           
reg[47:0] head = 48'h55557cd215d8; 

reg[63:0] fifodata;
reg[63:0] senddata;


reg[23:0] crc;
reg[15:0] crc_tmp;
reg[7:0] data_in;
integer i,k;
reg feedback;


reg[15:0] cnt;
reg start;
reg data_rdy;
//reg start = 1'b0;

parameter req_data   = 2'b00,
          get_data   = 2'b01,
		  tx_start   = 2'b10;

reg [1:0] tx_state;

assign clk_tx = (start) ? clk : 1'b0;

initial
begin
   cnt = 0;
   data_rdy = 0;
   count = 0;
   tx = 0;
   start = 0;
end

always @(negedge clk or negedge rst_n)  
begin
    if (!rst_n)
    begin
	    tx_state <= req_data;
		tx <= 0;
		start <= 0;
    end
    else
    case (tx_state)
		req_data: begin
            if (data_rdy) begin
			   start <= 1;
			   fifodata <= {data[39:0], 24'h55_55_55};
			   tx_state <= tx_start;
			   cnt <= 0;
			   tp <= 1;
			end
			else begin
			   tx_state <= req_data;
			   tp <= 0;
			end
			tx <= 0;
		end
		get_data:begin
		    fifodata <= {data[39:0], 24'h55_55_55}; 
			tx_state <= tx_start;
		end
		tx_start:begin
		    if (cnt < 48)   
                begin
                tx <=  head[47];
                head <= {head[46:0],head[47]};
				if (cnt == 47) begin
				    //fifodata <= senddata;
					crc_tmp <= 16'b0;
				end
                cnt <= cnt + 1'b1;					
                end
            else if (cnt == 48)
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
            else if (cnt >= 49 && cnt<113)  // send out the fifodata[63:0]
                 begin
				    cnt <= cnt + 1'b1;
                    tx <= fifodata[63];
	        		fifodata[63:0] <= {fifodata[62:0],fifodata[63]};
					if (cnt == 111) 
					     crc <= {crc_tmp, 8'h55};
                 end
            else if (cnt>=113 && cnt <137)
                 begin
				   cnt <= cnt + 1'b1;
                   tx <=  crc[23];
                   crc <= {crc[22:0],crc[23]};
                 end
			else begin
			    cnt <= cnt + 1'b1;
				if (cnt >5000)
			       tx_state <= req_data;
			    //tx_state <= req_data;
				start <= 0;
				tx <=0;
			end
		end
	endcase
end


reg[7:0] count;  

always @(posedge clk2m or negedge rst_n)  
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
			    rq <= 1'b1;
        end 
        else if (count == 8'd1)
        begin
            rq <= 1'b0;
            senddata <= data;
			data_rdy <= 1;
        end 
		else begin
		    data_rdy <= 0;
		end
		count <= count +  8'd1; 
    end	
end


endmodule                     