`define fxs    0
`define fxo    1

module fxs_ring(output reg ring,
          input rst_n,
          input clk,
		  input sender,
          input enable
             ); 
           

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

always @(posedge clk)
begin
	    if (sender == `fxo) begin
	        state <= idle;
			ring <= enable;
		end
		else if (sender == `fxs) begin
		    if (enable) begin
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
			else begin
			   ring <= 1'b0;
			   state <= idle;
			end
        end			
end

endmodule


