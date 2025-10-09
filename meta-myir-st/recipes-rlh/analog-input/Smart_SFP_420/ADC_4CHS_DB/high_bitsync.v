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
// CREATED		"Wed Jul 19 15:37:01 2017"

module high_bitsync(
	code_in,
	clk_high,
	clk
);


input wire	code_in;
input wire	clk_high;
output wire	clk;

wire	Cnt_Clk;
reg	out_clk;
reg	DFF_inst4;
wire	SYNTHESIZED_WIRE_0;
wire	SYNTHESIZED_WIRE_1;
wire	SYNTHESIZED_WIRE_2;
wire	SYNTHESIZED_WIRE_3;
wire	SYNTHESIZED_WIRE_4;
wire	SYNTHESIZED_WIRE_5;
wire	SYNTHESIZED_WIRE_6;





weifen	b2v_inst(
	.INSIGNAL(code_in),
	.CLK(DFF_inst4),
	.CLK_HIGH(clk_high),
	.CONTROL_Q(SYNTHESIZED_WIRE_0),
	.D(SYNTHESIZED_WIRE_1),
	.E(SYNTHESIZED_WIRE_2));


kongzhi	b2v_inst1(
	.D(SYNTHESIZED_WIRE_1),
	.E(SYNTHESIZED_WIRE_2),
	.G(SYNTHESIZED_WIRE_3),
	.H(SYNTHESIZED_WIRE_4),
	.I(Cnt_Clk),
	.CTR_Q(SYNTHESIZED_WIRE_0));


shizhongyuan	b2v_inst2(
	.CLK_HIGH(clk_high),
	.G(SYNTHESIZED_WIRE_3),
	.H(SYNTHESIZED_WIRE_4));


div32	b2v_inst3(
	.clk_in(Cnt_Clk),
	.div32(SYNTHESIZED_WIRE_5),
	.div64(SYNTHESIZED_WIRE_6));


always@(posedge clk_high)
begin
	begin
	DFF_inst4 <= SYNTHESIZED_WIRE_5;
	end
end


always@(posedge clk_high)
begin
	begin
	out_clk <= SYNTHESIZED_WIRE_6;
	end
end

assign	clk = out_clk;

endmodule
