// Copyright (C) 1991-2011 Altera Corporation
// Your use of Altera Corporation's design tools, logic functions 
// and other software and tools, and its AMPP partner logic 
// functions, and any output files from any of the foregoing 
// (including device programming or simulation files), and any 
// associated documentation or information are expressly subject 
// to the terms and conditions of the Altera Program License 
// Subscription Agreement, Altera MegaCore Function License 
// Agreement, or other applicable license agreement, including, 
// without limitation, that your use is for the sole purpose of 
// programming logic devices manufactured by Altera and sold by 
// Altera or its authorized distributors.  Please refer to the 
// applicable agreement for further details.

// PROGRAM		"Quartus II 64-Bit"
// VERSION		"Version 11.0 Build 208 07/03/2011 Service Pack 1 SJ Full Version"
// CREATED		"Fri Jun 19 16:26:11 2015"

module shiftmux(
	clk1,
	clk_n,
	sel,
	clkout
);


input wire	clk1;
input wire	clk_n;
input wire	[2:0] sel;
output reg	clkout;

reg	[7:0] data;
wire	SYNTHESIZED_WIRE_0;





always@(posedge clk_n)
begin
	begin
	data[0] <= clk1;
	end
end


always@(posedge clk_n)
begin
	begin
	data[1] <= data[0];
	end
end


always@(posedge clk_n)
begin
	begin
	data[2] <= data[1];
	end
end


always@(posedge clk_n)
begin
	begin
	data[3] <= data[2];
	end
end


always@(posedge clk_n)
begin
	begin
	data[4] <= data[3];
	end
end


always@(posedge clk_n)
begin
	begin
	data[5] <= data[4];
	end
end


always@(posedge clk_n)
begin
	begin
	data[6] <= data[5];
	end
end


always@(posedge clk_n)
begin
	begin
	data[7] <= data[6];
	end
end


mux_0	b2v_inst8(
	.data(data),
	.sel(sel),
	.result(SYNTHESIZED_WIRE_0));


always@(posedge clk_n)
begin
	begin
	clkout <= SYNTHESIZED_WIRE_0;
	end
end


endmodule

module mux_0(data,sel,result);
/* synthesis black_box */

input [7:0] data;
input [2:0] sel;
output result;

endmodule
