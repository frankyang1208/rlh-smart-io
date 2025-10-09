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
// CREATED		"Wed Apr 14 15:08:10 2021"

module TxVoice(
	clk2m,
	rdreq,
	rd_fifo_clk,
	dx,
	shk_ch1,
	shk_ch2,
	shk_ch3,
	shk_ch4,
	valid,
	fsx,
	voicedata
);


input wire	clk2m;
input wire	rdreq;
input wire	rd_fifo_clk;
input wire	[3:0] dx;
input wire	[1:0] shk_ch1;
input wire	[1:0] shk_ch2;
input wire	[1:0] shk_ch3;
input wire	[1:0] shk_ch4;
output wire	valid;
output wire	[3:0] fsx;
output wire	[39:0] voicedata;

wire	SYNTHESIZED_WIRE_0;
wire	[39:0] SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;





sipo	b2v_inst2(
	.clk2m(clk2m),
	.din(dx),
	.shk_ch1(shk_ch1),
	.shk_ch2(shk_ch2),
	.shk_ch3(shk_ch3),
	.shk_ch4(shk_ch4),
	.wrreq(SYNTHESIZED_WIRE_0),
	.data(SYNTHESIZED_WIRE_1),
	.fsx(fsx));


fifo	b2v_inst3(
	.wrreq(SYNTHESIZED_WIRE_0),
	.wrclk(clk2m),
	.rdreq(rdreq),
	.rdclk(rd_fifo_clk),
	.data(SYNTHESIZED_WIRE_1),
	.rdempty(SYNTHESIZED_WIRE_2),
	.q(voicedata));

assign	valid =  ~SYNTHESIZED_WIRE_2;


endmodule
