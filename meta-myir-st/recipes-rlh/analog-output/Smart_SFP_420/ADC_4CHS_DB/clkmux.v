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
// CREATED		"Tue Jul 11 08:49:30 2017"

module clkmux(
	v1,
	v2,
	clk2m,
	clk_rv,
	clk
);


input wire	v1;
input wire	v2;
input wire	clk2m;
input wire	clk_rv;
output wire	clk;

wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_5;




assign	SYNTHESIZED_WIRE_2 =  ~v2;


select	b2v_inst10(
	.v1(v1),
	.v2(v2),
	.clk0(SYNTHESIZED_WIRE_0),
	.clk1(SYNTHESIZED_WIRE_1),
	.out(clk));

assign	SYNTHESIZED_WIRE_3 = v1 & SYNTHESIZED_WIRE_2;

assign	SYNTHESIZED_WIRE_0 = SYNTHESIZED_WIRE_3 ? clk_rv : 1'bz;

assign	SYNTHESIZED_WIRE_4 =  ~v1;

assign	SYNTHESIZED_WIRE_5 = v2 & SYNTHESIZED_WIRE_4;

assign	SYNTHESIZED_WIRE_1 = SYNTHESIZED_WIRE_5 ? clk2m : 1'bz;


endmodule
