`define fxs    0
`define fxo    1

module phone_task(output reg rc,
                  //output reg hstat,
				  output reg flash,
                  input[1:0] sender_hook,
                  input sender,
                  input[1:0] shk,
                  input b_type,
				  input conn,
                  input clk
             ); 

parameter FXSONHOOK = 2'b11, FXSOFFHOOK = 2'b00;

parameter FXORINGING = 2'b00, FXONEGATIVEOFFHOOK = 2'b01,  FXOPOSITIVEOFFHOOK = 2'b10, FXOONHOOK = 2'b11; 

parameter idle= 2'b00, tone = 2'b01, silence = 2'b10;

parameter SMCHECK_FIRST =  3'b001, SM1SDELAY =  3'b010, SMOUTPUT=  3'b011;


reg [15:0] cnt;
reg [1:0] state;

reg[2:0] fsm;
reg[15:0] cnt_hook;
     
reg ring;
reg fxo_hook;
reg hstat;

initial
begin
   ring = 1'b0;
   cnt = 16'd0;
   rc = 1'b0;
   hstat = 1'b0;
   flash = 1'b0;
   state = idle;
   fsm = SMCHECK_FIRST;
   cnt_hook = 16'd0;
   cnt_delay = 0;
   clk10 = 0;
   cyc = 9'h0;
end

always @(posedge clk) 
begin
        if (b_type == `fxs) begin
		    if (shk == 2'b00) begin //OFFHOOK
                ring <= 1'b0; //stop ringing
            end
            else if (shk == 2'b11) begin//ONHOOK
                if (sender == `fxs) begin
				    if (sender_hook == FXSOFFHOOK) 
                        ring <= 1'b1;  //start to ring
                    else 
                        ring <= 1'b0;  //stop ringinging
				end
				else if (sender == `fxo) begin
				    if (sender_hook == FXORINGING)
                        ring <= 1'b1;  //start to ring
                    else 
                        ring <= 1'b0; 
				end
                else 
				    ring <= 1'b0;    
            end
			else 
			    ring <= 1'b0; 
			fxo_hook <= 1'b0;	
        end
        else if (b_type == `fxo) begin
           if (sender == `fxs) begin
                if (sender_hook == FXSONHOOK)
                    fxo_hook <= 1'b0;
                else if (sender_hook == FXSOFFHOOK)
                    fxo_hook <= 1'b1; 
				else 
				    fxo_hook <= 1'b0;  
                ring <= 1'b0;					
           end
        end
		else begin
		    fxo_hook <= 1'b0;
			ring <= 1'b0;
		end
end

reg [15:0] cnt_delay;
always @(posedge clk)
begin
    if (cnt_delay < 16'h8100) 
	   cnt_delay <= cnt_delay + 1'b1; 
	else 
	   cnt_delay <= cnt_delay;   
end


always @(posedge clk)
begin
    if (cnt_delay < 16'h6000) begin   //When reset, the rc value was random, so added a 3s delay
         rc <= 1'b0;
	end
	else begin
		if (conn) begin
	        if (b_type == `fxs) begin
	            if (sender == `fxo) begin
	                state <= idle;
	        		rc <= ring;
	        	end
	        	else if (sender == `fxs) begin
	        	    if (ring) begin
                        case (state)
                            idle: begin
                                rc <= 1'b0;
	                    		state <= tone;
	                    		cnt <= 16'h0;
	                    	end
	                    	
	                    	tone:begin
		    				    if (conn) rc <= 1'b1; 
		    					else rc <= 1'b0;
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
	                    	    rc <= 1'b0; 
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
	        	        	    rc <= 1'b0; 
                                state <= idle;				
	        	        	end
	                    endcase
	        		end
	        		else begin
	        		   rc <= 1'b0;
	        		   state <= idle;
	        		end
                end
            end
            else if (b_type == `fxo) begin
                 rc <= fxo_hook;     
            end
		end
		else 
		   rc <= 1'b0;
	end
end

always @(posedge clk)
begin
    if (b_type == `fxs) begin
        case(fsm)
    	    SMCHECK_FIRST: begin
                if (shk == 2'b00) begin
                   fsm <= SM1SDELAY;
    			   cnt_hook <= 16'h0;
    			end
    			else 
                   fsm <= SMCHECK_FIRST;
    			hstat <= 1'b0;   // on hook   
    		end
    		
            SM1SDELAY:begin
    		    if (shk == 2'b00) begin
                    if (cnt_hook>= 16'h0500) begin
                       fsm <= SMOUTPUT;
    				end   
    				else begin
                	   cnt_hook <= cnt_hook + 1'h1;
    				end
                end
                else begin
                    fsm <= SMCHECK_FIRST;
    				cnt_hook <= 16'h0;
                end			
    		end
    		
            SMOUTPUT:begin
    			hstat <= 1'b1;    //off hook
    			if (!(shk == 2'b00)) begin
    			    fsm <= SMCHECK_FIRST;    
    			end
    		end
    		
    		default:begin
    		     cnt_hook <= 16'h0;   
    		     fsm <= SMCHECK_FIRST;
    		end
    		
    	endcase
    end
    else if (b_type == `fxo) begin
        hstat <= rc;    
    end
end


reg flash_tmp;

always @(posedge clk) 
begin
        if (rc == 0 && shk == 2'b00 && b_type == `fxo)
        begin
              flash_tmp <= 1;  
        end
        else if (rc == 1)
              flash_tmp <= rc;
        else 
              flash_tmp <= 0;
end

reg [8:0] cyc;
reg clk10;

always @(posedge clk) 
begin
    if (cyc==0)
        clk10 = 1'b1;
    else if (cyc == 230)
        clk10 = 1'b0; 
	cyc <= cyc +  9'd1; 
end



always @(posedge clk)	
begin
    if (cnt_delay < 16'h6000) begin   //When reset, the flash value was random, so added a 3s delay
         flash <= 1'b0;
	end
	else begin
		if (conn) 
            flash <= (flash_tmp & clk10) | hstat;
		else 
		    flash <= 0;
    end		
end		


endmodule                