`timescale 1ns / 1ps
/*********************************************************************************************/
// UART RX Module (Verilog-2001, No Parity)
// Frame Format: 1 start bit, 8 data bits, 1 stop bit
// Clock: 20x baud rate (e.g. for 8 Mbps, clk = 160 MHz)
/*********************************************************************************************/
module uartrx (
    input        clk,         // 160 MHz sampling clock
    input        rx,          // UART serial input
    output reg [7:0] dataout, // Received byte
    output reg    data_ready, // One-cycle pulse when byte received
    output reg    idle        // High when not receiving
);

    // FSM States
    parameter IDLE      = 2'd0;
    parameter START_BIT = 2'd1;
    parameter RECEIVE   = 2'd2;
    parameter STOP_BIT  = 2'd3;

    reg [1:0]  state      = IDLE;
    reg [4:0]  sample_cnt = 5'd0;     // Count 0–19 for 20x clock
    reg [2:0]  bit_cnt    = 3'd0;
    reg [7:0]  shift_reg  = 8'd0;

    reg [7:0]  sample_reg = 8'hFF;
    reg        rx_sync    = 1'b1;

    // RX synchronization and filtering (basic 2-stage)
    always @(posedge clk) begin
        sample_reg <= {sample_reg[6:0], rx};
        rx_sync <= sample_reg[7];
    end

    // Main FSM
    always @(posedge clk) begin
        data_ready <= 1'b0;

        case (state)
            IDLE: begin
                idle <= 1'b1;
                if (rx_sync == 1'b0) begin  // Start bit detected (falling edge)
                    sample_cnt <= 5'd9;     // Wait to sample middle of start bit
                    state <= START_BIT;
                end
            end

            START_BIT: begin
                idle <= 1'b0;
                if (sample_cnt == 5'd19) begin
                    sample_cnt <= 5'd0;
                    if (rx_sync == 1'b0) begin  // Confirm still low
                        bit_cnt <= 3'd0;
                        state <= RECEIVE;
                    end else begin
                        state <= IDLE; // False start
                    end
                end else begin
                    sample_cnt <= sample_cnt + 5'd1;
                end
            end

            RECEIVE: begin
                if (sample_cnt == 5'd19) begin
                    sample_cnt <= 5'd0;
                    shift_reg <= {rx_sync, shift_reg[7:1]};  // LSB first
                    bit_cnt <= bit_cnt + 3'd1;
                    if (bit_cnt == 3'd7) begin
                        state <= STOP_BIT;
                    end
                end else begin
                    sample_cnt <= sample_cnt + 5'd1;
                end
            end

            STOP_BIT: begin
                if (sample_cnt == 5'd19) begin
                    sample_cnt <= 5'd0;
                    if (rx_sync == 1'b1) begin  // Must be high
                        dataout <= shift_reg;
                        data_ready <= 1'b1;
                    end
                    state <= IDLE;
                end else begin
                    sample_cnt <= sample_cnt + 5'd1;
                end
            end

            default: begin
                state <= IDLE;
            end
        endcase
    end

endmodule
