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
// CREATED		"Fri Jul 30 11:12:34 2021"

module rxpotsvoice(
	status,
	clk2m,
	fifo_wr_req,
	fifo_wr_clk,
	rx_voice_data,
	data_rx,
	dr,
	fsr,
	rx_ch1_shk,
	rx_ch2_shk,
	rx_ch3_shk,
	rx_ch4_shk
);


input wire	status;
input wire	clk2m;
input wire	fifo_wr_req;
input wire	fifo_wr_clk;
input wire	[39:0] rx_voice_data;
output wire	[3:0] data_rx;
output wire	[3:0] dr;
output wire	[3:0] fsr;
output wire	[1:0] rx_ch1_shk;
output wire	[1:0] rx_ch2_shk;
output wire	[1:0] rx_ch3_shk;
output wire	[1:0] rx_ch4_shk;

wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	[39:0] SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;





fifo2	b2v_inst13(
	.wrreq(fifo_wr_req),
	.wrclk(fifo_wr_clk),
	.rdreq(SYNTHESIZED_WIRE_0),
	.rdclk(clk2m),
	.data(rx_voice_data),
	.rdempty(SYNTHESIZED_WIRE_3),
	.q(SYNTHESIZED_WIRE_2));


piso	b2v_inst14(
	.valid(SYNTHESIZED_WIRE_1),
	.status(status),
	.clk2m(clk2m),
	.data(SYNTHESIZED_WIRE_2),
	.rdreq(SYNTHESIZED_WIRE_0),
	.dr(dr),
	.fsr(fsr),
	.shk1(rx_ch1_shk),
	.shk2(rx_ch2_shk),
	.shk3(rx_ch3_shk),
	.shk4(rx_ch4_shk));

assign	SYNTHESIZED_WIRE_1 =  ~SYNTHESIZED_WIRE_3;


endmodule
