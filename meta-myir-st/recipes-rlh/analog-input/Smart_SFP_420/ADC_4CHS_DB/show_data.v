`timescale 1ns / 1ps
module show_data(
           input [3:0] in,
           output reg  out3,
		   output reg  out2,
		   output reg  out1,
		   output reg  out0
           	);

always@(*)
begin
 out3 = in[3];
 out2 = in[2];
 out1 = in[1];
 out0 = in[0]; 
end

endmodule 

          
