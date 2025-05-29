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
// CREATED		"Thu Dec 10 09:04:06 2015"

module changefxsLine(
	clk8k,
	b,
	rx_shk,
	shk_ch,
	cutoff,
	out
);


input wire	clk8k;
input wire	b;
input wire	[1:0] rx_shk;
input wire	[1:0] shk_ch;
output wire	cutoff;
output wire	[1:0] out;

wire	[1:0] out_ALTERA_SYNTHESIZED;
wire	[1:0] post_shk;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_3;

assign	cutoff = SYNTHESIZED_WIRE_3;



assign	SYNTHESIZED_WIRE_3 = b & SYNTHESIZED_WIRE_0;


checklinestatus	b2v_inst1(
	.clk8k(clk8k),
	.rx_shk_ch(rx_shk),
	.shk_ch(shk_ch),
	.enable(SYNTHESIZED_WIRE_0),
	.post_shk(post_shk));
	defparam	b2v_inst1.SM1SDELAY = 7'b0000010;
	defparam	b2v_inst1.SM2SWAIT = 7'b1000000;
	defparam	b2v_inst1.SM50MSLOW = 7'b0001000;
	defparam	b2v_inst1.SM600MSHIGH = 7'b0010000;
	defparam	b2v_inst1.SM700MSHIGH = 7'b0000100;
	defparam	b2v_inst1.SMCHECKING = 7'b0000001;
	defparam	b2v_inst1.SMONHOOK = 7'b0100000;


\21mux 	b2v_inst2(
	.S(SYNTHESIZED_WIRE_3),
	.B(shk_ch[1]),
	.A(post_shk[1]),
	.Y(out_ALTERA_SYNTHESIZED[1]));


\21mux 	b2v_inst3(
	.S(SYNTHESIZED_WIRE_3),
	.B(shk_ch[0]),
	.A(post_shk[0]),
	.Y(out_ALTERA_SYNTHESIZED[0]));

assign	out = out_ALTERA_SYNTHESIZED;

endmodule
