// UART Transmitter (Verilog-2001 Compatible)
// Continuously sends: Start byte (0x1A), 8 data bytes, End byte (0x1C)

module uart_smart_tx (
    input        clk,        // 50 MHz system clock
    input        rst,
    input        start_tx,   // One-shot start signal
    input [63:0] fifo,       // FIFO input
    input        valid,      // FIFO valid
    output reg   tx,         // UART TX line
    output reg   busy,       // High when transmitting
    output reg   req         // Request next FIFO data
);

    localparam BAUD_DIV = 25;
    localparam FRAME_GAP = 500;

    reg [7:0] tx_data[0:9];   // Start + 8 data + End
    reg [3:0] byte_idx = 0;
    reg [3:0] bit_idx = 0;
    reg [7:0] shift_reg = 8'h00;
    reg [5:0] baud_cnt = 0;
    reg [15:0] gap_cnt = 0;

    reg [2:0] state;
    localparam IDLE     = 3'b000,
               READFIFO = 3'b001,
               LOAD     = 3'b010,
               SEND     = 3'b011,
               GAP      = 3'b100;

    initial begin
        tx = 1;
        busy = 0;
        req = 0;
        state = IDLE;
    end

    always @(posedge clk or posedge rst) begin
        if (rst) begin
            tx <= 1;
            busy <= 0;
            req <= 0;
            state <= IDLE;
            baud_cnt <= 0;
            byte_idx <= 0;
            bit_idx <= 0;
            gap_cnt <= 0;
            shift_reg <= 8'h00;
        end else begin
            case (state)
                IDLE: begin
                    tx <= 1;
                    busy <= 0;
                    req <= 0;
                    if (start_tx && valid) begin
                        req <= 1;
                        state <= READFIFO;
                    end
                end

                READFIFO: begin
                    tx <= 1;
                    req <= 0;

                    tx_data[0] <= 8'h1A; // Start byte
                    tx_data[1] <= 8'h55;
                    tx_data[2] <= 8'h55;
                    tx_data[3] <= 8'h55;
                    tx_data[4] <= 8'h55;
                    tx_data[5] <= 8'h55;
                    tx_data[6] <= 8'h55;
                    tx_data[7] <= 8'h55;
                    tx_data[8] <= 8'h55;
                    tx_data[9] <= 8'h1C; // End byte

                    busy <= 1;
                    byte_idx <= 0;
                    state <= LOAD;
                end

                LOAD: begin
                    shift_reg <= tx_data[byte_idx];
                    bit_idx <= 0;
                    baud_cnt <= 0;
                    tx <= 0; // Start bit
                    state <= SEND;
                end

                SEND: begin
                    baud_cnt <= baud_cnt + 1;
                    if (baud_cnt == BAUD_DIV - 1) begin
                        baud_cnt <= 0;
                        if (bit_idx < 8) begin
                            tx <= shift_reg[0];
                            shift_reg <= shift_reg >> 1;
                            bit_idx <= bit_idx + 1;
                        end else if (bit_idx == 8) begin
                            tx <= 1; // Stop bit
                            bit_idx <= bit_idx + 1;
                        end else begin
                            byte_idx <= byte_idx + 1;
                            if (byte_idx == 9) begin
                                state <= GAP;
                                gap_cnt <= 0;
                            end else begin
                                state <= LOAD;
                            end
                        end
                    end
                end

                GAP: begin
                    tx <= 1;
                    gap_cnt <= gap_cnt + 1;
                    if (gap_cnt >= FRAME_GAP) begin
                        gap_cnt <= 0;
                        if (valid) begin
                            req <= 1;
                            state <= READFIFO;
                        end else begin
                            busy <= 0;
                            state <= IDLE;
                        end
                    end
                end

                default: state <= IDLE;
            endcase
        end
    end

endmodule
