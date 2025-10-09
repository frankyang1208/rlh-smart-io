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
// VERSION		"Version 20.1.0 Build 711 06/05/2020 SJ Standard Edition"
// CREATED		"Wed Jun 15 11:16:21 2022"

module phonectr_1(
	fxs_cs,
	en_ring,
	fxo_hook_chg,
	clk,
	conn,
	sender,
	shk,
	torc,
	led
);


input wire	fxs_cs;
input wire	en_ring;
input wire	fxo_hook_chg;
input wire	clk;
input wire	conn;
input wire	sender;
input wire	[1:0] shk;
output wire	torc;
output wire	led;

wire	clk8k;
wire	rc;
wire	rst_n;
wire	test;
wire	SYNTHESIZED_WIRE_9;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_5;
wire	SYNTHESIZED_WIRE_6;
wire	SYNTHESIZED_WIRE_7;
wire	SYNTHESIZED_WIRE_8;





\21mux 	b2v_inst(
	.S(SYNTHESIZED_WIRE_9),
	.B(rc),
	.A(SYNTHESIZED_WIRE_1),
	.Y(SYNTHESIZED_WIRE_8));


fxs_ring	b2v_inst1(
	.rst_n(rst_n),
	.clk(clk8k),
	.sender(sender),
	.enable(en_ring),
	.ring(test));
	defparam	b2v_inst1.idle = 2'b00;
	defparam	b2v_inst1.silence = 2'b10;
	defparam	b2v_inst1.tone = 2'b01;


\21mux 	b2v_inst10(
	.S(SYNTHESIZED_WIRE_9),
	.B(fxo_hook_chg),
	.A(test),
	.Y(SYNTHESIZED_WIRE_3));


hookcheck	b2v_inst11(
	.clk(clk8k),
	.shk(shk),
	.hstat(SYNTHESIZED_WIRE_1));
	defparam	b2v_inst11.SM1SDELAY = 3'b010;
	defparam	b2v_inst11.SMCHECK_FIRST = 3'b001;
	defparam	b2v_inst11.SMOUTPUT = 3'b011;

assign	SYNTHESIZED_WIRE_9 =  ~fxs_cs;

assign	rc = SYNTHESIZED_WIRE_3 & conn;

assign	led = SYNTHESIZED_WIRE_4 & conn;


ctrled	b2v_inst3(
	.clk8k(clk8k),
	.clk10(SYNTHESIZED_WIRE_6));

assign	SYNTHESIZED_WIRE_7 = SYNTHESIZED_WIRE_5 & SYNTHESIZED_WIRE_6;


flashled	b2v_inst5(
	.rc(rc),
	.shk(shk),
	.flash(SYNTHESIZED_WIRE_5));

assign	SYNTHESIZED_WIRE_4 = SYNTHESIZED_WIRE_7 | SYNTHESIZED_WIRE_8;

assign	torc = rc;
assign	clk8k = clk;

endmodule
