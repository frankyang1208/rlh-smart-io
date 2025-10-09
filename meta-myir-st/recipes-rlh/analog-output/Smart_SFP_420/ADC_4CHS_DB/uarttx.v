`timescale 1ns / 1ps
/*****************************************************************************************/
// UART TX Module (Parity Removed)
// Frame: 1 start bit, 8 data bits, 1 stop bit
// Baud Rate: 115200 bps @ 160 MHz clock => ~1389 cycles per bit
// Baud Rate: 8000000 bps @ 160 MHz clock => 20 cycles per bit
/*****************************************************************************************/
module uarttx (
    input              clk,
    input  [7:0]       datain,   // Data to send
    input              wrsig,    // Send signal, rising edge triggers
    output reg         idle,     // 1 = busy, 0 = idle
    output reg         tx        // UART TX line
);

    //parameter BIT_PERIOD = 16'd417;
    parameter BIT_PERIOD = 16'd20;
    //parameter BIT_PERIOD = 16'd1389;  // For 115200 baud with 160 MHz clk
    parameter TOTAL_BITS = 10; // 1 start + 8 data + 1 stop
    parameter TOTAL_CYCLES = BIT_PERIOD * TOTAL_BITS;

    reg        wrsigbuf, wrsigrise;
    reg        send;
    reg [15:0] cnt;
    reg [3:0]  bit_idx;

    // Rising edge detector for wrsig
    always @(posedge clk) begin
        wrsigbuf  <= wrsig;
        wrsigrise <= ~wrsigbuf & wrsig;
    end

    // Send control logic
    always @(posedge clk) begin
        if (wrsigrise && ~idle) begin
            send <= 1'b1;
        end else if (cnt >= TOTAL_CYCLES) begin
            send <= 1'b0;
        end
    end

    // UART transmission logic
    always @(posedge clk) begin
        if (send) begin
            idle <= 1'b1;
            cnt <= cnt + 1;

            if (cnt % BIT_PERIOD == 0) begin
                case (bit_idx)
                    4'd0: tx <= 1'b0;             // Start bit
                    4'd1: tx <= datain[0];
                    4'd2: tx <= datain[1];
                    4'd3: tx <= datain[2];
                    4'd4: tx <= datain[3];
                    4'd5: tx <= datain[4];
                    4'd6: tx <= datain[5];
                    4'd7: tx <= datain[6];
                    4'd8: tx <= datain[7];
                    4'd9: tx <= 1'b1;             // Stop bit
                    default: tx <= 1'b1;
                endcase
                bit_idx <= bit_idx + 1;
            end
        end else begin
            tx    <= 1'b1;      // Line idle high
            cnt   <= 16'd0;
            bit_idx <= 4'd0;
            idle  <= 1'b0;
        end
    end

endmodule
