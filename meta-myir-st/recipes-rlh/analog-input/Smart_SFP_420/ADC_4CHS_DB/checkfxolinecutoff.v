module fxolinecutoff(
             output reg RC,
             input fxshook,
             input[1:0] shk,
             input b_type,
             input clk8k); 
           

reg[12:0] count;

reg enable;

initial
   begin
   enable = 1'b0;
   end

always @(posedge clk8k) 
begin
  if (b_type == 1'b1 && fxshook == 1'b1)  //only FXO board and FXS already offhook
  begin
     if (shk[0] == 1'b0)
        RC <= 1'b0;
     else 
        RC <= 1'b1;
  end
end


endmodule                     
