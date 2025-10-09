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
// CREATED		"Wed Oct 21 15:27:53 2015"

module kongzhi(
	D,
	E,
	G,
	H,
	I,
	CTR_Q
);


input wire	D;
input wire	E;
input wire	G;
input wire	H;
output wire	I;
output wire	CTR_Q;

reg	DFF_inst;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
reg	DFF_inst2;

assign	CTR_Q = SYNTHESIZED_WIRE_1;




always@(posedge H)
begin
	begin
	DFF_inst <= D;
	end
end

assign	SYNTHESIZED_WIRE_1 =  ~DFF_inst;


always@(posedge G)
begin
	begin
	DFF_inst2 <= E;
	end
end

assign	SYNTHESIZED_WIRE_3 = ~(SYNTHESIZED_WIRE_0 & SYNTHESIZED_WIRE_1);

assign	I = ~(SYNTHESIZED_WIRE_2 & SYNTHESIZED_WIRE_3);

assign	SYNTHESIZED_WIRE_2 = ~(SYNTHESIZED_WIRE_4 & DFF_inst2);


lcell	b2v_inst6(
	.in(H),
	.out(SYNTHESIZED_WIRE_4));


lcell	b2v_inst7(
	.in(G),
	.out(SYNTHESIZED_WIRE_0));


endmodule
