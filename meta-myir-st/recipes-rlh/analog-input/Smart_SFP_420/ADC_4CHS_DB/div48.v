module div48( output reg div8,
               output reg div4,
             input clk_in
             ); 
           

reg [2:0] cnt;
			  
always @(posedge clk_in) 
begin
     cnt  <= cnt+1;
	  div4 <= cnt[1];
     div8 <= cnt[2];	  
end


endmodule                     

