// Copyright (C) 2020  Intel Corporation. All rights reserved.
// Your use of Intel Corporation's design tools, logic functions 
// and other software and tools, and any partner logic 
// functions, and any output files from any of the foregoing 
// (including device programming or simulation files), and any 
// associated documentation or information are expressly subject 
// to the terms and conditions of the Intel Program License 
// Subscription Agreement, the Intel Quartus Prime License Agreement,
// the Intel FPGA IP License Agreement, or other applicable license
// agreement, including, without limitation, that your use is for
// the sole purpose of programming logic devices manufactured by
// Intel and sold by Intel or its authorized distributors.  Please
// refer to the applicable agreement for further details, at
// https://fpgasoftware.intel.com/eula.

// PROGRAM		"Quartus Prime"
// VERSION		"Version 20.1.1 Build 720 11/11/2020 SJ Standard Edition"
// CREATED		"Tue Aug 31 12:36:17 2021"

module phonectr(
	fxs_cs,
	en_ring,
	fxo_hook_chg,
	clk,
	rst_n,
	conn,
	shk,
	torc,
	led,
	tp
);


input wire	fxs_cs;
input wire	en_ring;
input wire	fxo_hook_chg;
input wire	clk;
input wire	rst_n;
input wire	conn;
input wire	[1:0] shk;
output wire	torc;
output wire	led;
output wire	tp;

wire	clk8k;
wire	test;
wire	torc_ALTERA_SYNTHESIZED;
wire	SYNTHESIZED_WIRE_10;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_6;
wire	SYNTHESIZED_WIRE_7;
wire	SYNTHESIZED_WIRE_8;
wire	SYNTHESIZED_WIRE_9;





\21mux 	b2v_inst(
	.S(SYNTHESIZED_WIRE_10),
	.B(torc_ALTERA_SYNTHESIZED),
	.A(SYNTHESIZED_WIRE_1),
	.Y(SYNTHESIZED_WIRE_7));


\21mux 	b2v_inst10(
	.S(SYNTHESIZED_WIRE_10),
	.B(fxo_hook_chg),
	.A(test),
	.Y(SYNTHESIZED_WIRE_9));


hookcheck	b2v_inst11(
	.shk1(shk[0]),
	.shk2(shk[1]),
	.hstat(SYNTHESIZED_WIRE_1));

assign	SYNTHESIZED_WIRE_10 =  ~fxs_cs;


ctrled	b2v_inst3(
	.clk8k(clk8k),
	.clk10(SYNTHESIZED_WIRE_4));

assign	SYNTHESIZED_WIRE_6 = SYNTHESIZED_WIRE_3 & SYNTHESIZED_WIRE_4;


fxoled	b2v_inst5(
	.rc(torc_ALTERA_SYNTHESIZED),
	.b_type(SYNTHESIZED_WIRE_10),
	.shk(shk),
	.flash(SYNTHESIZED_WIRE_3));

assign	SYNTHESIZED_WIRE_8 = SYNTHESIZED_WIRE_6 | SYNTHESIZED_WIRE_7;

assign	led = SYNTHESIZED_WIRE_8 & rst_n & conn;

assign	torc_ALTERA_SYNTHESIZED = SYNTHESIZED_WIRE_9 & rst_n & conn;

assign	torc = torc_ALTERA_SYNTHESIZED;
assign	test = en_ring;
assign	clk8k = clk;
assign	tp = test;

endmodule
