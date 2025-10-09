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
// CREATED		"Fri Apr 23 13:15:58 2021"

module spi_master_module(
	rst_n,
	clk_sys,
	miso,
	fifo_rd_clk,
	fifo_rd_req,
	fifo_wr_req,
	fifo_wr_clk,
	wr_spi_data,
	spi_tx_done,
	mosi,
	cs,
	sck,
	spi_rx_done,
	spi_data_out_rdy,
	fifo_wr_full,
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
output wire	spi_tx_done;
output wire	mosi;
output wire	cs;
output wire	sck;
output wire	spi_rx_done;
output wire	spi_data_out_rdy;
output wire	fifo_wr_full;
output wire	[63:0] spi_out_data;

wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;
wire	[63:0] SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_5;
wire	SYNTHESIZED_WIRE_6;
wire	[63:0] SYNTHESIZED_WIRE_7;




assign	spi_data_out_rdy =  ~SYNTHESIZED_WIRE_0;


spi_fifo	b2v_inst1(
	.rdclk(clk_sys),
	.rdreq(SYNTHESIZED_WIRE_1),
	.wrclk(fifo_wr_clk),
	.wrreq(fifo_wr_req),
	.data(wr_spi_data),
	.rdempty(SYNTHESIZED_WIRE_5),
	.wrfull(fifo_wr_full),
	.q(SYNTHESIZED_WIRE_4));


spi_master	b2v_inst2(
	.clk(clk_sys),
	.rst_n(rst_n),
	.fifo_rdy(SYNTHESIZED_WIRE_2),
	.fifo_wr_full(SYNTHESIZED_WIRE_3),
	.spi_miso(miso),
	.data_in(SYNTHESIZED_WIRE_4),
	.tx_done(spi_tx_done),
	.rx_done(spi_rx_done),
	.fifo_wr_req(SYNTHESIZED_WIRE_6),
	.fifo_rd_req(SYNTHESIZED_WIRE_1),
	.spi_sck(sck),
	.spi_cs(cs),
	.spi_mosi(mosi),
	.data_out(SYNTHESIZED_WIRE_7));

assign	SYNTHESIZED_WIRE_2 =  ~SYNTHESIZED_WIRE_5;


spi_fifo	b2v_inst5(
	.rdclk(fifo_rd_clk),
	.rdreq(fifo_rd_req),
	.wrclk(clk_sys),
	.wrreq(SYNTHESIZED_WIRE_6),
	.data(SYNTHESIZED_WIRE_7),
	.rdempty(SYNTHESIZED_WIRE_0),
	.wrfull(SYNTHESIZED_WIRE_3),
	.q(spi_out_data));


endmodule
