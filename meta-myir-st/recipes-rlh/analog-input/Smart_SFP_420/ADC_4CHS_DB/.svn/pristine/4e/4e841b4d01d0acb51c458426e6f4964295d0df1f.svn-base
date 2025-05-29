module div10(output reg div10,
             input clk
             ); 
           

reg[2:0] cnt;


always @(posedge clk) 
begin
     if (cnt == 3'b100)
         begin div10 <= ~div10; cnt<= 3'b000; end
     else 
        cnt <= cnt+ 3'b1;	  

end

endmodule                     
