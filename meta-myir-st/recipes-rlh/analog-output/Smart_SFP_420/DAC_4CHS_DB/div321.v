module div321( output reg div32,
					output reg div64,
             input clk_in
             ); 
           

reg [5:0] cnt;
			  
always @(posedge clk_in) 
begin
     cnt  <= cnt+ 6'd1;
	  div32 <= cnt[4];
	  div64 <= ~cnt[4] ;
end


endmodule                     

