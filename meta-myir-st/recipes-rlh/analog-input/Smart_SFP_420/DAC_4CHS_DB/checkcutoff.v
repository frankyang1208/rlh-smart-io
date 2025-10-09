// Copyright (C) 2018  Intel Corporation. All rights reserved.
// Your use of Intel Corporation's design tools, logic functions 
// and other software and tools, and its AMPP partner logic 
// functions, and any output files from any of the foregoing 
// (including device programming or simulation files), and any 
// associated documentation or information are expressly subject 
// to the terms and conditions of the Intel Program License 
// Subscription Agreement, the Intel Quartus Prime License Agreement,
// the Intel FPGA IP License Agreement, or other applicable license
// agreement, including, without limitation, that your use is for
// the sole purpose of programming logic devices manufactured by
// Intel and sold by Intel or its authorized distributors.  Please
// refer to the applicable agreement for further details.

// PROGRAM		"Quartus Prime"
// VERSION		"Version 18.0.0 Build 614 04/24/2018 SJ Standard Edition"
// CREATED		"Tue Apr 20 15:49:42 2021"

module checkcutoff(
	b_type,
	clk8k,
	rx_ch1_shk,
	rx_ch2_shk,
	rx_ch3_shk,
	rx_ch4_shk,
	shk_ch1,
	shk_ch2,
	shk_ch3,
	shk_ch4,
	CH1,
	CH2,
	CH3,
	CH4
);


input wire	b_type;
input wire	clk8k;
input wire	[1:0] rx_ch1_shk;
input wire	[1:0] rx_ch2_shk;
input wire	[1:0] rx_ch3_shk;
input wire	[1:0] rx_ch4_shk;
input wire	[1:0] shk_ch1;
input wire	[1:0] shk_ch2;
input wire	[1:0] shk_ch3;
input wire	[1:0] shk_ch4;
output wire	CH1;
output wire	CH2;
output wire	CH3;
output wire	CH4;

wire	cutoff4;





checklinecutoff	b2v_inst19(
	.clk8k(clk8k),
	.btype(b_type),
	.rx_shk_ch(rx_ch1_shk),
	.shk_ch(shk_ch1),
	.enable(CH1));
	defparam	b2v_inst19.SM1SDELAY = 4'b0010;
	defparam	b2v_inst19.SM2SWAIT = 4'b1000;
	defparam	b2v_inst19.SMCHECKING = 4'b0001;
	defparam	b2v_inst19.SMONHOOK = 4'b0100;


checklinecutoff	b2v_inst23(
	.clk8k(clk8k),
	.btype(b_type),
	.rx_shk_ch(rx_ch3_shk),
	.shk_ch(shk_ch3),
	.enable(CH3));
	defparam	b2v_inst23.SM1SDELAY = 4'b0010;
	defparam	b2v_inst23.SM2SWAIT = 4'b1000;
	defparam	b2v_inst23.SMCHECKING = 4'b0001;
	defparam	b2v_inst23.SMONHOOK = 4'b0100;


checklinecutoff	b2v_inst27(
	.clk8k(clk8k),
	.btype(b_type),
	.rx_shk_ch(rx_ch2_shk),
	.shk_ch(shk_ch2),
	.enable(CH2));
	defparam	b2v_inst27.SM1SDELAY = 4'b0010;
	defparam	b2v_inst27.SM2SWAIT = 4'b1000;
	defparam	b2v_inst27.SMCHECKING = 4'b0001;
	defparam	b2v_inst27.SMONHOOK = 4'b0100;


checklinecutoff	b2v_inst28(
	.clk8k(clk8k),
	.btype(b_type),
	.rx_shk_ch(rx_ch4_shk),
	.shk_ch(shk_ch4),
	.enable(cutoff4));
	defparam	b2v_inst28.SM1SDELAY = 4'b0010;
	defparam	b2v_inst28.SM2SWAIT = 4'b1000;
	defparam	b2v_inst28.SMCHECKING = 4'b0001;
	defparam	b2v_inst28.SMONHOOK = 4'b0100;

assign	CH4 = cutoff4;

endmodule
