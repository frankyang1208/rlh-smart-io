module receiver(
        output reg  ready,
	    output reg  headdone,
        output reg[39:0] data,
		output reg tp,
		input rst_n,
        input rx,
	    input clk);
           
             
reg[7:0] cnt;
reg[31:0] q;


reg[15:0] crc;
integer i,k;
reg feedback;
reg [15:0] crc_tmp;
reg[7:0] data_in;
reg[63:0] data_rx;

initial
begin
   cnt = 0;
   headdone = 0;
   ready = 0;
   tp <= 0;
end



always @(posedge clk)  //recv 4 byte
begin
      q[31:0] = {q[30:0],rx};
end


always @(posedge clk or negedge rst_n) 
begin
    if (!rst_n) begin
          headdone <= 1'b0;
	      ready <= 0;
		  data <= 40'b0;
		  tp <= 0;
    end
    else begin	
        if (!headdone) begin
            if (q == 32'h7cd215d8) begin   
	             cnt = 31;  
	             headdone <= 1'b1; 
	             ready <= 0;
				 tp <= 1;
	             //sender = rx;
	        end
			else begin
			    cnt = 0; 
                tp <= 0;				
	            headdone <= 1'b0;
			end
        end
        else 
        begin
	    	if (cnt >= 32 && cnt< 96) begin
                  data_rx[63:0] <= {data_rx[62:0],rx};
            end
            else if (cnt >= 96 && cnt <112) begin
                  crc[15:0] <= {crc[14:0], rx};
                  crc_tmp = 16'b0;
            end
            else if (cnt == 112) begin
                for(k=0; k<8; k=k+1)begin
                    if (k==0)
                       data_in = data_rx[7:0];
                    else if (k==1)
                       data_in = data_rx[15:8]; 
                    else if (k==2)
                       data_in = data_rx[23:16];
	    			else if (k==3)
                       data_in = data_rx[31:24];
	    			else if (k==4)
                       data_in = data_rx[39:32];
	    			else if (k==5)
                       data_in = data_rx[47:40];
                    else if (k==6)
                       data_in = data_rx[55:48];
                    else if (k==7)
                       data_in = data_rx[63:56];  						   
                 
                    for(i=7; i>=0; i=i-1)begin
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
            else if (cnt == 113)begin
	    		//ready <= 1'b1;
                if (crc_tmp == crc) begin
                     ready <= 1'b1; 
	    			 data[39:0] <= data_rx[63:24];
	    		end	 
                else begin
                     ready <= 1'b0; 
	    			 tp <= 0;
	    		end
            end
	    	else if (cnt >= 114) begin
	    	    ready <= 1'b0;
	    		headdone <= 0;
	    		//tp <= 0;
	    	end
	            
        end
        cnt = cnt +  8'd1;
	end
end    

endmodule                     
