
module ringctr1(ring,
          rst_n,
          clk,
          enable
             ); 
           
output reg ring;
input rst_n,clk,enable;

parameter 
        idle    = 2'b00,
		tone    = 2'b01,
		silence = 2'b10;
		  
//===============================================	                                                        
 
reg [15:0] cnt;
reg [1:0] state;

initial
begin
   ring = 1'b0;
   state = idle;
end	

always @(posedge clk or negedge rst_n)
begin
    if (!rst_n) begin
	    state <= idle;
		ring <= 1'b0;
	end
	else begin
	    if (!enable) begin
	        state <= idle;
			ring <= 1'b0;
		end
		else begin
            case (state)
                idle: begin
                    ring <= 1'b0;
	        		if (enable) 
	        		begin
	        		    state <= tone;
	        			cnt <= 16'h0;
	        		end
	        		else 
                        state <= idle;			
	        	end
	        	
	        	tone:begin
	        	    ring <= 1'b1; 
                    if (cnt == 16'h4000) begin   //two-second tone
	        		    state <= silence; 
	        			cnt <= 16'h0;
	        		end
                    else begin
                        cnt <= cnt + 1'b1;
	        			state <= tone;
                    end			
	        	end
	        	
	        	silence:begin
	        	    ring <= 1'b0; 
                    if (cnt == 16'h8000) begin   //four-second silence
	        		    state <= tone; 
	        			cnt <= 16'h0;
	        		end
                    else begin
                        cnt <= cnt + 1'b1;
	        			state <= silence;
                    end
	        	end
		    	default: begin
		    	    ring <= 1'b0; 
                    state <= idle;				
		    	end
	        endcase
        end			
    end	
end

endmodule


