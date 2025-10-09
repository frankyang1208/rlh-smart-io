module div248(   div2,div4,div8,div16,clk); 

output reg div2,div4,div8,div16;
input clk;

reg [3:0] cnt;

always @(posedge clk) 
begin
    cnt  <= cnt + 1'b1;
	div2 <= cnt[0];
	div4 <= cnt[1];
	div8 <= cnt[2];
	div16 <= cnt[3];
end
endmodule                