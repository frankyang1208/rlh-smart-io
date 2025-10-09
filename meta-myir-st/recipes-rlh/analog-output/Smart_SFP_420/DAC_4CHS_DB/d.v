module d(q, qn ,d, cp);
output q, qn;
input d, cp;

reg q, qn;

always @(posedge cp)
begin
     q= d; qn = ~d; 
end

endmodule
      
 
 