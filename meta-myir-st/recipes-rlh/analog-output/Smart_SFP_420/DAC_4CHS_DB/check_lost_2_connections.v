`timescale 1ns / 1ps

module check_lost_2_connections(
input                 clk,
input                 sig,
output reg            conn
);

reg [15:0] wait_cnt;

initial
begin
    wait_cnt = 0;
end

    
always @(negedge clk)
begin
	if (wait_cnt < 15'd16000)
	    wait_cnt <= wait_cnt + 1'b1;
    if (sig)
    begin
        wait_cnt <= 0;
    end
end


always @(negedge clk)
begin
    if (wait_cnt < 15'd15000)
    begin
        conn <= 0;
    end
	else 
	    conn <= 1;
end

endmodule