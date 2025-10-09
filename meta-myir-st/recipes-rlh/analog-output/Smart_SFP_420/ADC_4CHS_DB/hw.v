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
// CREATED		"Thu Jul 20 15:32:50 2023"

module hw(
	CLOCK,
	CONNECTION,
	BUSY,
	D1,
	D2,
	EOC,
	TX_PIN,
	CLK_TX,
	TP1,
	TP2,
	TP6,
	TP7,
	A0,
	AB,
	CNVST,
	CS,
	LED,
	READ,
	RESET
);


input wire	CLOCK;
input wire	CONNECTION;
input wire	[1:0] BUSY;
input wire	[15:0] D1;
input wire	[15:0] D2;
input wire	[1:0] EOC;
output wire	TX_PIN;
output wire	CLK_TX;
output wire	TP1;
output wire	TP2;
output wire	TP6;
output wire	TP7;
output wire	[1:0] A0;
output wire	[1:0] AB;
output wire	[1:0] CNVST;
output wire	[1:0] CS;
output wire	[3:0] LED;
output wire	[1:0] READ;
output wire	[1:0] RESET;

wire	clk100m;
wire	clk10m;
wire	clk2m;
wire	clk8k;
wire	clockin;
wire	connected;
wire	data_out;
wire	rst_n;
wire	tp;
wire	valid;
wire	SYNTHESIZED_WIRE_0;
wire	[63:0] SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	[3:0] SYNTHESIZED_WIRE_3;
wire	[3:0] SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_5;
wire	SYNTHESIZED_WIRE_6;
wire	[63:0] SYNTHESIZED_WIRE_7;
wire	[1:0] SYNTHESIZED_WIRE_8;

assign	TP1 = 0;
assign	TP2 = 0;
assign	TP6 = 0;
assign	TP7 = 0;
assign	CS = SYNTHESIZED_WIRE_8;
assign	READ = SYNTHESIZED_WIRE_8;




ADCControl	b2v_inst(
	.clk(clk10m),
	.wrfull(SYNTHESIZED_WIRE_0),
	.busy(BUSY),
	.datai1(D1),
	.datai2(D2),
	.eoc(EOC),
	.valid(SYNTHESIZED_WIRE_6),
	.a0(A0),
	.ab(AB),
	.blink(SYNTHESIZED_WIRE_3),
	.cnvst(CNVST),
	.data(SYNTHESIZED_WIRE_7),
	.led(SYNTHESIZED_WIRE_4),
	.rd(SYNTHESIZED_WIRE_8));


PLL	b2v_inst1(
	.inclk0(clockin),
	.c0(clk2m),
	.c1(clk100m),
	.c2(clk10m));


transmitter	b2v_inst12(
	.valid(valid),
	.rst_n(rst_n),
	.clk(clk100m),
	.data(SYNTHESIZED_WIRE_1),
	.tx(data_out),
	.clk_tx(CLK_TX),
	.rq(SYNTHESIZED_WIRE_5)
	);


reset	b2v_inst13(
	.clk(clk2m),
	.rst(rst_n));

assign	valid =  ~SYNTHESIZED_WIRE_2;



adc_dac_reset	b2v_inst3(
	.clk(clk10m),
	.rst(RESET));


led	b2v_inst4(
	.clk(clk8k),
	.blink(SYNTHESIZED_WIRE_3),
	.ledi(SYNTHESIZED_WIRE_4),
	.led(LED));


fifo	b2v_inst5(
	.rdclk(clk100m),
	.rdreq(SYNTHESIZED_WIRE_5),
	.wrclk(clk10m),
	.wrreq(SYNTHESIZED_WIRE_6),
	.data(SYNTHESIZED_WIRE_7),
	.rdempty(SYNTHESIZED_WIRE_2),
	.wrfull(SYNTHESIZED_WIRE_0),
	.q(SYNTHESIZED_WIRE_1));


div256	b2v_inst6(
	.clk(clk2m),
	.out(clk8k));

assign	TX_PIN = data_out;
assign	clockin = CLOCK;

endmodule
