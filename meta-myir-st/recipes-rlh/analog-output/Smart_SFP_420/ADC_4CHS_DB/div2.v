module div2 (
    input wire clk,      // Input clock
    output reg clk_out   // Output clock (divided by 2)
);

always @(posedge clk) begin
    clk_out <= ~clk_out;
end

endmodule
