module ledctr(output reg led,
              input blink,
              input clk
             ); 
           
reg [10:0] cnt;

initial
begin
   cnt = 11'd0;
end


always @(posedge clk) 
        cnt = cnt +  9'd1;  

always @(posedge clk) 
        if (cnt==0)
           led = 1'b1;  
        else if (cnt == 500)
          begin
             if (blink) led = 1'b0;
             else 
                 led = 1'b1;
          end
endmodule