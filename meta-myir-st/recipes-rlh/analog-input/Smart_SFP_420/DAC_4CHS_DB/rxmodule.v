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
// CREATED		"Fri Jun 10 13:18:24 2022"

module rxmodule(
	rx,
	rclk,
	rreq,
	clk_rx,
	rst_n,
	rx_rdy,
	head,
	rdy,
	tp,
	rxdata
);


input wire	rx;
input wire	rclk;
input wire	rreq;
input wire	clk_rx;
input wire	rst_n;
output wire	rx_rdy;
output wire	head;
output wire	rdy;
output wire	tp;
output wire	[39:0] rxdata;

wire	clk3;
wire	done;
wire	ready;
wire	[39:0] SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;





spi_fifo	b2v_inst1(
	.rdclk(rclk),
	.rdreq(rreq),
	.wrclk(clk3),
	.wrreq(ready),
	.data(SYNTHESIZED_WIRE_0),
	.rdempty(SYNTHESIZED_WIRE_1),
	
	.q(rxdata));


receiver	b2v_inst12(
	.rst_n(rst_n),
	.rx(rx),
	.clk(clk3),
	.ready(ready),
	.headdone(done),
	.tp(tp),
	.data(SYNTHESIZED_WIRE_0));

assign	rx_rdy =  ~SYNTHESIZED_WIRE_1;

assign	clk3 = clk_rx;
assign	head = done;
assign	rdy = ready;

endmodule
