module div_flash(
   output reg div,
   input       clk
             ); 
           
//===============================================	                                                        
// ¼Ä´æÆ÷    
reg [17:0] cnt;


always @(posedge clk) 
begin
      cnt <= cnt + 1'b1;
      div <= cnt[17];  
end	

endmodule 