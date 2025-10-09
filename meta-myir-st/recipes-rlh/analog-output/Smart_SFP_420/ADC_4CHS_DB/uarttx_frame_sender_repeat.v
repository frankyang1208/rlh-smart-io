module uarttx_frame_sender_repeat (
    input clk,
    input [63:0] fifo,      // 64-bit input data from FIFO
    input valid,            // indicates fifo data is valid

    output tx,
    output reg req          // request to load fifo data (1 clock pulse)
);

    reg [7:0] frame[0:9];   // 10-byte frame buffer
    reg [3:0] index = 0;    // index to current byte
    reg [7:0] current_byte;
    reg wrsig = 0;

    wire uart_idle;
    wire uart_tx;

    assign tx = uart_tx;

    uarttx uart (
        .clk(clk),
        .datain(current_byte),
        .wrsig(wrsig),
        .idle(uart_idle),
        .tx(uart_tx)
    );

    initial begin
        // Define the static 10-byte frame
        frame[0] = 8'h1A; // Start byte
        frame[1] = 8'h00;
        frame[2] = 8'h00;
        frame[3] = 8'h00;
        frame[4] = 8'h00;
        frame[5] = 8'h00;
        frame[6] = 8'h00;
        frame[7] = 8'h00;
        frame[8] = 8'h00;
        frame[9] = 8'h1C; // End byte
    end

    reg [2:0] state = 0;
    reg [31:0] gap_counter = 0;
    parameter GAP_CYCLES = 5;  // 🕒 Adjusted: 1,000,000 cycles (20 ms @50 MHz)

    always @(posedge clk) begin
        case (state)
            0: begin
                req <= 0;
                if (valid) begin
                    req <= 1;       // request FIFO read (1 clk)
                    state <= 1;
                end
            end
            
            1: begin
                req <= 0;
                frame[0] <= 8'h1A; // Start byte
                frame[1] <= fifo[7:0];
                frame[2] <= fifo[15:8];
                frame[3] <= fifo[23:16];
                frame[4] <= fifo[31:24];
                frame[5] <= fifo[39:32];
                frame[6] <= fifo[47:40];
                frame[7] <= fifo[55:48];
                frame[8] <= fifo[63:56];
                frame[9] <= 8'h1C; // End byte
                index <= 0;
                state <= 2;
            end
            
            2: begin
                if (!uart_idle) begin
                    current_byte <= frame[index];
                    wrsig <= 1;
                    state <= 3;
                end
            end

            3: begin
                wrsig <= 0;
                state <= 4;
            end

            4: begin
                if (uart_idle) begin
                    if (index == 9) begin
                        index <= 0;
                        gap_counter <= 0;
                        state <= 5; // go to inter-frame gap
                    end else begin
                        index <= index + 1;
                        state <= 2;
                    end
                end
            end

            5: begin
                if (gap_counter < GAP_CYCLES) begin
                    gap_counter <= gap_counter + 1;
                end else begin
                    state <= 0; // send next frame
                end
            end

            default: state <= 0;
        endcase
    end

endmodule
