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
// CREATED		"Thu Apr 05 11:12:56 2018"

module led(
	clk,
	blink,
	ledi,
	led
);


input wire	clk;
input wire	[3:0] blink;
input wire	[3:0] ledi;
output wire	[3:0] led;

wire	[3:0] led_ALTERA_SYNTHESIZED;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;





ledctr	b2v_inst(
	.blink(blink[1]),
	.clk(clk),
	.led(SYNTHESIZED_WIRE_0));

assign	led_ALTERA_SYNTHESIZED[1] = ledi[1] & SYNTHESIZED_WIRE_0;

assign	led_ALTERA_SYNTHESIZED[2] = ledi[2] & SYNTHESIZED_WIRE_1;


ledctr	b2v_inst3(
	.blink(blink[2]),
	.clk(clk),
	.led(SYNTHESIZED_WIRE_1));


ledctr	b2v_inst4(
	.blink(blink[0]),
	.clk(clk),
	.led(SYNTHESIZED_WIRE_2));

assign	led_ALTERA_SYNTHESIZED[0] = ledi[0] & SYNTHESIZED_WIRE_2;


ledctr	b2v_inst6(
	.blink(blink[3]),
	.clk(clk),
	.led(SYNTHESIZED_WIRE_3));

assign	led_ALTERA_SYNTHESIZED[3] = ledi[3] & SYNTHESIZED_WIRE_3;

assign	led = led_ALTERA_SYNTHESIZED;

endmodule
