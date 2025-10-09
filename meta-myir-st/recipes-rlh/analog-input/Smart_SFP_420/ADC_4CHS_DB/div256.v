module div256(out,
          clk
             ); 
           
output out;

input clk;


//===============================================	                                                        
  
reg [7:0] cnt;
reg out;



initial
begin
   cnt = 8'd0;
end




always @(posedge clk) 
begin
        cnt <= cnt +  8'd1;  
		  out <= cnt[7];
end		  

endmodule                     

