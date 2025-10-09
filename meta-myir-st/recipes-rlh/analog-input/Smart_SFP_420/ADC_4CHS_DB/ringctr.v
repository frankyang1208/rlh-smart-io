
module ringctr(ring,
          clk,
          enable
             ); 
           
output ring;

input clk;
input enable;


//===============================================	                                                        

reg [5:0] q;
reg ring;

initial
begin
   q = 6'b110000;
   ring = 1'b0;
end	

always @(posedge clk)
begin
   if (enable)
      ring <= q[5];
   else 
      ring <= 1'b0;
end


always @(posedge clk) 
begin
    if (enable)    
    begin   
       q <= {q[4:0], q[5]};
       //ring = q[5];
   end
   else 
      begin
         q <= 6'b110000;
      end

end
endmodule


