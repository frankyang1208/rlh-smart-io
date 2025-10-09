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
// CREATED		"Wed Apr 14 14:20:44 2021"

module txmodule(
	clk10m,
	clk2m,
	b,
	dx,
	shk_ch1,
	shk_ch2,
	shk_ch3,
	shk_ch4,
	tx,
	fsx
);


input wire	clk10m;
input wire	clk2m;
input wire	b;
input wire	[3:0] dx;
input wire	[1:0] shk_ch1;
input wire	[1:0] shk_ch2;
input wire	[1:0] shk_ch3;
input wire	[1:0] shk_ch4;
output wire	tx;
output wire	[3:0] fsx;

wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	[31:0] SYNTHESIZED_WIRE_2;





TxVoice	b2v_inst10(
	.clk2m(clk2m),
	.clk10m(clk10m),
	.rdreq(SYNTHESIZED_WIRE_0),
	.dx(dx),
	.valid(SYNTHESIZED_WIRE_1),
	.fsx(fsx),
	.TxData(SYNTHESIZED_WIRE_2));


transmitter	b2v_inst11(
	.valid(SYNTHESIZED_WIRE_1),
	.fxs(b),
	.clk(clk10m),
	.data(SYNTHESIZED_WIRE_2),
	.shk_ch1(shk_ch1),
	.shk_ch2(shk_ch2),
	.shk_ch3(shk_ch3),
	.shk_ch4(shk_ch4),
	.tx(tx),
	.rq(SYNTHESIZED_WIRE_0));


endmodule
