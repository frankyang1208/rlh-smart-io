module div32( output reg div32,
					output reg div64,
             input clk_in
             ); 
           

reg [1:0] cnt;
			  
always @(posedge clk_in) 
begin
     cnt  <= cnt+ 2'd1;
	  div32 <= cnt[1];
	  div64 <= ~cnt[1] ;
end


endmodule                     

