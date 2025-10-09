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
// CREATED		"Tue Oct 05 10:27:42 2021"

module channels(
	sender,
	clk2m,
	fxs_cs,
	conn,
	rst_n,
	clk8k,
	rx_ch1_shk,
	rx_ch2_shk,
	rx_ch3_shk,
	rx_ch4_shk,
	shk_ch1,
	shk_ch2,
	shk_ch3,
	shk_ch4,
	LED,
	RC_CH
);


input wire	sender;
input wire	clk2m;
input wire	fxs_cs;
input wire	conn;
input wire	rst_n;
input wire	clk8k;
input wire	[1:0] rx_ch1_shk;
input wire	[1:0] rx_ch2_shk;
input wire	[1:0] rx_ch3_shk;
input wire	[1:0] rx_ch4_shk;
input wire	[1:0] shk_ch1;
input wire	[1:0] shk_ch2;
input wire	[1:0] shk_ch3;
input wire	[1:0] shk_ch4;
output wire	[3:0] LED;
output wire	[3:0] RC_CH;

wire	conn_status;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_5;
wire	SYNTHESIZED_WIRE_6;
wire	SYNTHESIZED_WIRE_7;





phonectr_1	b2v_inst(
	.fxs_cs(fxs_cs),
	.en_ring(SYNTHESIZED_WIRE_0),
	.fxo_hook_chg(SYNTHESIZED_WIRE_1),
	.clk(clk8k),
	.conn(conn_status),
	.sender(sender),
	.shk(shk_ch4),
	.torc(RC_CH[3]),
	.led(LED[3]));


phonectr_1	b2v_inst1(
	.fxs_cs(fxs_cs),
	.en_ring(SYNTHESIZED_WIRE_2),
	.fxo_hook_chg(SYNTHESIZED_WIRE_3),
	.clk(clk8k),
	.conn(conn_status),
	.sender(sender),
	.shk(shk_ch3),
	.torc(RC_CH[2]),
	.led(LED[2]));


phone_task	b2v_inst17(
	.rst_n(rst_n),
	.sender(sender),
	.b_type(fxs_cs),
	.clk(clk2m),
	.sender_hook(rx_ch2_shk),
	.shk(shk_ch2),
	.ring(SYNTHESIZED_WIRE_4),
	.fxo_hook(SYNTHESIZED_WIRE_5));
	defparam	b2v_inst17.FXO = 1'b1;
	defparam	b2v_inst17.FXO_NEGATIVE_OFFHOOK = 2'b01;
	defparam	b2v_inst17.FXO_ONHOOK = 2'b11;
	defparam	b2v_inst17.FXO_POSITIVE_OFFHOOK = 2'b10;
	defparam	b2v_inst17.FXO_RINGING = 2'b00;
	defparam	b2v_inst17.FXONEGATIVEOFFHOOK = 2'b01;
	defparam	b2v_inst17.FXOONHOOK = 2'b11;
	defparam	b2v_inst17.FXOPOSITIVEOFFHOOK = 2'b10;
	defparam	b2v_inst17.FXORINGING = 2'b00;
	defparam	b2v_inst17.FXS = 1'b0;
	defparam	b2v_inst17.FXS_OFFHOOK = 2'b01;
	defparam	b2v_inst17.FXS_ONHOOK = 2'b00;
	defparam	b2v_inst17.FXSOFFHOOK = 2'b00;
	defparam	b2v_inst17.FXSONHOOK = 2'b11;
	defparam	b2v_inst17.SM_OFFHOOK = 3'b010;
	defparam	b2v_inst17.SM_ONHOOK = 3'b001;
	defparam	b2v_inst17.SM_RINGING = 3'b100;
	defparam	b2v_inst17.SMOFFHOOK = 4'b0010;
	defparam	b2v_inst17.SMONFFHOOK = 4'b1000;
	defparam	b2v_inst17.SMONHOOK = 4'b0001;
	defparam	b2v_inst17.SMRINGING = 4'b0100;


phone_task	b2v_inst21(
	.rst_n(rst_n),
	.sender(sender),
	.b_type(fxs_cs),
	.clk(clk2m),
	.sender_hook(rx_ch3_shk),
	.shk(shk_ch3),
	.ring(SYNTHESIZED_WIRE_2),
	.fxo_hook(SYNTHESIZED_WIRE_3));
	defparam	b2v_inst21.FXO = 1'b1;
	defparam	b2v_inst21.FXO_NEGATIVE_OFFHOOK = 2'b01;
	defparam	b2v_inst21.FXO_ONHOOK = 2'b11;
	defparam	b2v_inst21.FXO_POSITIVE_OFFHOOK = 2'b10;
	defparam	b2v_inst21.FXO_RINGING = 2'b00;
	defparam	b2v_inst21.FXONEGATIVEOFFHOOK = 2'b01;
	defparam	b2v_inst21.FXOONHOOK = 2'b11;
	defparam	b2v_inst21.FXOPOSITIVEOFFHOOK = 2'b10;
	defparam	b2v_inst21.FXORINGING = 2'b00;
	defparam	b2v_inst21.FXS = 1'b0;
	defparam	b2v_inst21.FXS_OFFHOOK = 2'b01;
	defparam	b2v_inst21.FXS_ONHOOK = 2'b00;
	defparam	b2v_inst21.FXSOFFHOOK = 2'b00;
	defparam	b2v_inst21.FXSONHOOK = 2'b11;
	defparam	b2v_inst21.SM_OFFHOOK = 3'b010;
	defparam	b2v_inst21.SM_ONHOOK = 3'b001;
	defparam	b2v_inst21.SM_RINGING = 3'b100;
	defparam	b2v_inst21.SMOFFHOOK = 4'b0010;
	defparam	b2v_inst21.SMONFFHOOK = 4'b1000;
	defparam	b2v_inst21.SMONHOOK = 4'b0001;
	defparam	b2v_inst21.SMRINGING = 4'b0100;


phonectr_1	b2v_inst3(
	.fxs_cs(fxs_cs),
	.en_ring(SYNTHESIZED_WIRE_4),
	.fxo_hook_chg(SYNTHESIZED_WIRE_5),
	.clk(clk8k),
	.conn(conn_status),
	.sender(sender),
	.shk(shk_ch2),
	.torc(RC_CH[1]),
	.led(LED[1]));


phone_task	b2v_inst31(
	.rst_n(rst_n),
	.sender(sender),
	.b_type(fxs_cs),
	.clk(clk2m),
	.sender_hook(rx_ch4_shk),
	.shk(shk_ch4),
	.ring(SYNTHESIZED_WIRE_0),
	.fxo_hook(SYNTHESIZED_WIRE_1));
	defparam	b2v_inst31.FXO = 1'b1;
	defparam	b2v_inst31.FXONEGATIVEOFFHOOK = 2'b01;
	defparam	b2v_inst31.FXOONHOOK = 2'b11;
	defparam	b2v_inst31.FXOPOSITIVEOFFHOOK = 2'b10;
	defparam	b2v_inst31.FXORINGING = 2'b00;
	defparam	b2v_inst31.FXS = 1'b0;
	defparam	b2v_inst31.FXSOFFHOOK = 2'b00;
	defparam	b2v_inst31.FXSONHOOK = 2'b11;
	defparam	b2v_inst31.SMOFFHOOK = 4'b0010;
	defparam	b2v_inst31.SMONFFHOOK = 4'b1000;
	defparam	b2v_inst31.SMONHOOK = 4'b0001;
	defparam	b2v_inst31.SMRINGING = 4'b0100;


phonectr_1	b2v_inst4(
	.fxs_cs(fxs_cs),
	.en_ring(SYNTHESIZED_WIRE_6),
	.fxo_hook_chg(SYNTHESIZED_WIRE_7),
	.clk(clk8k),
	.conn(conn_status),
	.sender(sender),
	.shk(shk_ch1),
	.torc(RC_CH[0]),
	.led(LED[0]));


phone_task	b2v_inst5(
	.rst_n(rst_n),
	.sender(sender),
	.b_type(fxs_cs),
	.clk(clk2m),
	.sender_hook(rx_ch1_shk),
	.shk(shk_ch1),
	.ring(SYNTHESIZED_WIRE_6),
	.fxo_hook(SYNTHESIZED_WIRE_7));
	defparam	b2v_inst5.FXO = 1'b1;
	defparam	b2v_inst5.FXONEGATIVEOFFHOOK = 2'b01;
	defparam	b2v_inst5.FXOONHOOK = 2'b11;
	defparam	b2v_inst5.FXOPOSITIVEOFFHOOK = 2'b10;
	defparam	b2v_inst5.FXORINGING = 2'b00;
	defparam	b2v_inst5.FXS = 1'b0;
	defparam	b2v_inst5.FXSOFFHOOK = 2'b00;
	defparam	b2v_inst5.FXSONHOOK = 2'b11;
	defparam	b2v_inst5.SMOFFHOOK = 4'b0010;
	defparam	b2v_inst5.SMONFFHOOK = 4'b1000;
	defparam	b2v_inst5.SMONHOOK = 4'b0001;
	defparam	b2v_inst5.SMRINGING = 4'b0100;

assign	conn_status = conn;

endmodule
