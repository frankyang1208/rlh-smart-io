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
// CREATED		"Tue Apr 10 08:50:42 2018"

module ADC(
	rclk,
	wclk,
	rq,
	busy,
	eoc,
	idata1,
	idata2,
	valid,
	aba,
	aled,
	blink,
	cnvt,
	odata,
	rd
);


input wire	rclk;
input wire	wclk;
input wire	rq;
input wire	[1:0] busy;
input wire	[1:0] eoc;
input wire	[15:0] idata1;
input wire	[15:0] idata2;
output wire	valid;
output wire	[1:0] aba;
output wire	[3:0] aled;
output wire	[3:0] blink;
output wire	[1:0] cnvt;
output wire	[63:0] odata;
output wire	[1:0] rd;

wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	[63:0] SYNTHESIZED_WIRE_3;





ADCControl	b2v_inst(
	.clk(wclk),
	.wrfull(SYNTHESIZED_WIRE_0),
	.busy(busy),
	.datai1(idata1),
	.datai2(idata2),
	.eoc(eoc),
	.valid(SYNTHESIZED_WIRE_2),
	.ab(aba),
	.blink(blink),
	.cnvst(cnvt),
	.data(SYNTHESIZED_WIRE_3),
	.led(aled),
	.rd(rd));
	defparam	b2v_inst.FS_AVG = 4'b0111;
	defparam	b2v_inst.FS_BUSY = 4'b0011;
	defparam	b2v_inst.FS_CV_END = 4'b0010;
	defparam	b2v_inst.FS_CV_START = 4'b0001;
	defparam	b2v_inst.FS_CV_WAIT = 4'b1001;
	defparam	b2v_inst.FS_END = 4'b1000;
	defparam	b2v_inst.FS_RD_START = 4'b0100;
	defparam	b2v_inst.FS_RD_START1 = 4'b0111;
	defparam	b2v_inst.FS_READ_A = 4'b0101;
	defparam	b2v_inst.FS_READ_B = 4'b0110;
	defparam	b2v_inst.FS_START = 4'b0000;
	defparam	b2v_inst.FS_WAIT = 4'b1001;

assign	valid =  ~SYNTHESIZED_WIRE_1;


fifo1	b2v_inst9(
	.wrreq(SYNTHESIZED_WIRE_2),
	.wrclk(wclk),
	.rdreq(rq),
	.rdclk(rclk),
	.data(SYNTHESIZED_WIRE_3),
	.wrfull(SYNTHESIZED_WIRE_0),
	.rdempty(SYNTHESIZED_WIRE_1),
	.q(odata));


endmodule
