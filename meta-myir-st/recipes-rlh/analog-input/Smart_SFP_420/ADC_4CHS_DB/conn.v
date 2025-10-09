module conn(clk, sig, status);

input clk;
input sig;
output reg status;
//output reg tp;



reg[15:0] highcnt; 
reg[31:0] cnt;

reg [1:0] state;

parameter FS_CHECK_HIGH_EDGE    = 2'b00,
          FS_CHECK_LOW_EDGE     = 2'b01;

reg high_begin, low_begin;

initial
begin
  highcnt = 16'h0;
  cnt = 32'h0;
  high_begin = 1'b0;
  low_begin = 1'b0;
  state   = FS_CHECK_HIGH_EDGE;
end

// sync sig1g to the FPGA clock using a 3-bits shift register
reg [2:0] sig_r;

  
wire sig_risingedge  = (sig_r[2:1]==2'b01);  // now we can detect sig rising edges
wire sig_fallingedge = (sig_r[2:1]==2'b10);  // and falling edges

always @(posedge clk)
begin
  sig_r <= {sig_r[1:0], sig};
end   

always @(posedge clk)
begin
        case (state)
            FS_CHECK_HIGH_EDGE:begin
	            if (sig_risingedge) begin
	               high_begin <= 1'b1;
				   low_begin <= 1'b0;
				   cnt <= 32'h0;
	    		   state <= FS_CHECK_LOW_EDGE;
	    		end
				else begin
				    if (cnt > 32'hffff_0000)
					   status <= 1'b0;
				end
	        end

	    	FS_CHECK_LOW_EDGE:begin
	            if (sig_fallingedge) begin
				   if (highcnt > 16'h30)
				      status <= 1'b1;
				   else 
                      status <= 1'b0;	
                   cnt <= 32'h0;   					  
	               high_begin <= 1'b0;
	    	       low_begin <= 1'b1;
	    		   state <= FS_CHECK_HIGH_EDGE;
	    		end
				else begin
				    if (cnt > 32'hffff_0000)
					   status <= 1'b0;
				end
	        end
	    endcase
		
	    if (high_begin) begin
	        highcnt <= highcnt + 1'b1;
	    end	
	    if (low_begin) begin
	    	highcnt <= 0;
	    end
		cnt <= cnt + 1;
end

endmodule