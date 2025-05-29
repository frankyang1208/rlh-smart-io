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
// CREATED		"Wed Oct 21 14:05:04 2015"

module weifen(
	INSIGNAL,
	CLK,
	CLK_HIGH,
	CONTROL_Q,
	D,
	E
);


input wire	INSIGNAL;
input wire	CLK;
input wire	CLK_HIGH;
input wire	CONTROL_Q;
output wire	D;
output wire	E;

reg	DFF_inst;
reg	DFF_inst1;
reg	DFF_inst2;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_5;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;





always@(posedge CLK_HIGH)
begin
	begin
	DFF_inst <= INSIGNAL;
	end
end


always@(posedge CLK_HIGH)
begin
	begin
	DFF_inst1 <= DFF_inst;
	end
end


always@(posedge CLK_HIGH)
begin
	begin
	DFF_inst2 <= DFF_inst1;
	end
end

assign	SYNTHESIZED_WIRE_0 = INSIGNAL ^ DFF_inst2;

assign	SYNTHESIZED_WIRE_5 = INSIGNAL & SYNTHESIZED_WIRE_0;

assign	D = SYNTHESIZED_WIRE_5 & CLK;

assign	E = SYNTHESIZED_WIRE_2 & SYNTHESIZED_WIRE_3 & CONTROL_Q;

assign	SYNTHESIZED_WIRE_3 =  ~CLK;


lcell	b2v_inst8(
	.in(SYNTHESIZED_WIRE_5),
	.out(SYNTHESIZED_WIRE_2));


endmodule
