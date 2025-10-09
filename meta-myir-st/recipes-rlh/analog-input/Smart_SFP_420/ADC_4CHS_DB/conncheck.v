module conncheck(output reg oconn,
                 input      iconn,
				 input      clk
             ); 
           
reg[2:0] fsm;
reg[15:0] cnt;

initial
   begin
   fsm = SMCHECK_FIRST;
   cnt = 16'd0;
   oconn = 1;
   end

parameter SMCHECK_FIRST =  3'b001, 
          SM1SDELAY     =  3'b010, 
          SMOUTPUT      =  3'b011;




always @(posedge clk)
begin
    case(fsm)
	    SMCHECK_FIRST: begin
            if (iconn == 0) begin
               fsm <= SM1SDELAY;
			   cnt <= 16'h0;
			end
			else 
               fsm <= SMCHECK_FIRST;
			oconn <= 1'b1;   // connected   
		end
		
        SM1SDELAY:begin
		    if (iconn == 0) begin
                if (cnt>= 16'h1000) begin
                   fsm <= SMOUTPUT;
				   oconn <= 1'b1;   // connected 
				end   
				else begin
            	   cnt <= cnt + 1'h1;
				end
            end
            else begin
                fsm <= SMCHECK_FIRST;
				cnt <= 16'h0;
				oconn <= 1'b1;   // connected 
            end			
		end
		
        SMOUTPUT:begin
			oconn <= 1'b0;
			if (iconn == 1) begin
			    fsm <= SMCHECK_FIRST;    
			end
		end
		
		default:begin
		     cnt <= 16'h0;   
		     fsm <= SMCHECK_FIRST;
			 oconn <= 1;
		end
		
	endcase	
end
endmodule