`timescale 1ns / 1ps
/*****************************************************************************************/
// UART Frame Parser with "full" signal and external debug output
// Frame format: [0x1A][8 data bytes][0x1C]
// Inputs:
//   - clk: 20× baud rate clock (e.g., 160 MHz for 8 Mbps UART)
//   - rx: UART serial input
//   - full: High if downstream consumer can't accept new frame
// Outputs:
//   - frame_valid: 1-cycle pulse if frame received and full == 0
//   - frame_data:  64-bit data (excluding start/stop bytes)
//   - tp: Trigger pulse if received frame == DEDICATED_FRAME
//   - rx_debug_ready: mirrors internal rx_data_ready (for probing/debug)
/*****************************************************************************************/

module uart_frame_parser (
    input             clk,               // 20x baud clock
    input             rx,                // UART serial input
    input             full,              // High when downstream buffer is full
    output reg [63:0] frame_data,        // Output data (8 bytes)
    output reg        frame_valid,       // Valid pulse (1 clk)
    output            rx_debug_ready     // Mirrors UART RX's data_ready
);

    // Frame delimiters
    parameter START_BYTE = 8'h1A;
    parameter STOP_BYTE  = 8'h1C;

    // FSM States
    parameter IDLE      = 2'd0;
    parameter RECEIVING = 2'd1;

    reg [1:0] state;

    // Internal registers
    reg [7:0] byte_buffer [0:7];
    reg [3:0] byte_count;

    // UART RX outputs
    wire [7:0] rx_data;
    wire       rx_data_ready;
    wire       rx_idle;

    assign rx_debug_ready = rx_data_ready;

    // Instantiate UART RX
    uartrx uartrx_inst (
        .clk(clk),
        .rx(rx),
        .dataout(rx_data),
        .data_ready(rx_data_ready),
        .idle(rx_idle)
    );

    // Main FSM
    always @(posedge clk) begin
        case (state)
            IDLE: begin
                frame_valid <= 1'b0;
                byte_count <= 4'd0;
                if (rx_data_ready && rx_data == START_BYTE) begin
                    state <= RECEIVING;
                end
            end

            RECEIVING: begin
                if (rx_data_ready) begin
                    if (byte_count < 8) begin
                        byte_buffer[byte_count] <= rx_data;
                        byte_count <= byte_count + 1;
                    end else begin
                        // Expect STOP_BYTE
                        if (rx_data == STOP_BYTE && !full) begin
                            frame_data <= {
                                byte_buffer[7], byte_buffer[6],
                                byte_buffer[5], byte_buffer[4],
                                byte_buffer[3], byte_buffer[2],
                                byte_buffer[1], byte_buffer[0]
                            };
                            frame_valid <= 1'b1;
                        end
                        state <= IDLE;
                    end
                end
            end

            default: begin
                state <= IDLE;
            end
        endcase
    end

endmodule
