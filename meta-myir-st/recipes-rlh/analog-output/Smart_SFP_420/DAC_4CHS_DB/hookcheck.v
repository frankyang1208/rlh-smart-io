module hookcheck(output reg hstat,
                 input [1:0]shk,
				 input      clk
             ); 
           
//output hstat;

//input shk1, shk2;

reg[2:0] fsm;
reg[15:0] cnt;

initial
   begin
   fsm = SMCHECK_FIRST;
   cnt = 16'd0;
   end

parameter SMCHECK_FIRST =  3'b001, 
          SM1SDELAY     =  3'b010, 
          SMOUTPUT      =  3'b011;




always @(posedge clk)
begin
    case(fsm)
	    SMCHECK_FIRST: begin
            if (shk == 2'b00) begin
               fsm <= SM1SDELAY;
			   cnt <= 16'h0;
			end
			else 
               fsm <= SMCHECK_FIRST;
			hstat <= 1'b0;   // on hook   
		end
		
        SM1SDELAY:begin
		    if (shk == 2'b00) begin
                if (cnt>= 16'h0500) begin
                   fsm <= SMOUTPUT;
				end   
				else begin
            	   cnt <= cnt + 1'h1;
				end
            end
            else begin
                fsm <= SMCHECK_FIRST;
				cnt <= 16'h0;
            end			
		end
		
        SMOUTPUT:begin
			hstat <= 1'b1;    //off hook
			if (!(shk == 2'b00)) begin
			    fsm <= SMCHECK_FIRST;    
			end
		end
		
		default:begin
		     cnt <= 16'h0;   
		     fsm <= SMCHECK_FIRST;
		end
		
	endcase	
end
endmodule