module enpcm_clrfifo( output reg en,
                      output reg clr,
                      input [3:0] din
             ); 
       always @(din)
       begin
           if (din != 4'b0000 )
               en = 1'b1;
           else 
               en = 1'b0;
               
           if (din == 4'b0000)
               clr = 1'b1;
           else 
               clr = 1'b0;    
       end      
endmodule                     

