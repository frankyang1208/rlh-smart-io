module clk1s(clk,
          clk8192
             ); 
           
output clk;

input clk8192;


//===============================================	                                                        
// ¼Ä´æÆ÷    
reg [12:0] cnt;
reg clk;




always @(posedge clk8192)
begin 
        cnt <= cnt +  13'b1;  
        clk <= cnt[12];
end		  
endmodule                     

