module mux2bus(
   output reg[1:0] out, 
   input sel,
   input[1:0] a,
   input[1:0] b);

   
   always @(a, b, sel)
   begin
       if (sel)
          out = b;
       else 
          out = a;
  end
endmodule  