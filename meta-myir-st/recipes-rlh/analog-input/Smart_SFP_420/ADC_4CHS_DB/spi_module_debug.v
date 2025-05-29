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
// CREATED		"Thu Jul 29 10:53:37 2021"

module spi_module_debug(
	rst_n,
	clk_sys,
	miso,
	fifo_rd_clk,
	fifo_rd_req,
	fifo_wr_req,
	fifo_wr_clk,
	wr_spi_data,
	mosi,
	cs,
	sck,
	spi_data_out_rdy,
	fifo_wr_full,
	spi_done,
	spi_out_data
);


input wire	rst_n;
input wire	clk_sys;
input wire	miso;
input wire	fifo_rd_clk;
input wire	fifo_rd_req;
input wire	fifo_wr_req;
input wire	fifo_wr_clk;
input wire	[63:0] wr_spi_data;
output wire	mosi;
output wire	cs;
output wire	sck;
output wire	spi_data_out_rdy;
output wire	fifo_wr_full;
output wire	spi_done;
output wire	[63:0] spi_out_data;

wire	finish;
wire	test;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	[63:0] SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
wire	[63:0] SYNTHESIZED_WIRE_5;




assign	spi_data_out_rdy =  ~SYNTHESIZED_WIRE_0;


spi_master_1	b2v_inst1(
	.clk(clk_sys),
	.rst_n(rst_n),
	.miso(miso),
	.fifo_rdy(SYNTHESIZED_WIRE_1),
	.data_in(SYNTHESIZED_WIRE_2),
	.sclk(sck),
	.cs_n(cs),
	.mosi(mosi),
	.fifo_wr_req(finish),
	.fifo_rd_req(SYNTHESIZED_WIRE_3),
	.tp(test),
	.data_out(SYNTHESIZED_WIRE_5));
	defparam	b2v_inst1.CLK_FREQUENCE = 100000000;
	defparam	b2v_inst1.CPHA = 0;
	defparam	b2v_inst1.CPOL = 0;
	defparam	b2v_inst1.DATA_WIDTH = 64;
	defparam	b2v_inst1.SPI_FREQUENCE = 30000000;


spi_fifo	b2v_inst3(
	.rdclk(clk_sys),
	.rdreq(SYNTHESIZED_WIRE_3),
	.wrclk(fifo_wr_clk),
	.wrreq(fifo_wr_req),
	.data(wr_spi_data),
	.rdempty(SYNTHESIZED_WIRE_4),
	.wrfull(fifo_wr_full),
	.q(SYNTHESIZED_WIRE_2));

assign	SYNTHESIZED_WIRE_1 =  ~SYNTHESIZED_WIRE_4;


spi_fifo	b2v_inst5(
	.rdclk(fifo_rd_clk),
	.rdreq(fifo_rd_req),
	.wrclk(clk_sys),
	.wrreq(finish),
	.data(SYNTHESIZED_WIRE_5),
	.rdempty(SYNTHESIZED_WIRE_0),
	
	.q(spi_out_data));

assign	spi_done = test;

endmodule
