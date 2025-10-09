module uarttx_frame_sender_repeat (
    input clk,
    output tx
);

    reg [7:0] frame[0:9];  // 10-byte frame buffer
    reg [3:0] index = 0;   // index to current byte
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
        // Define the 10-byte frame
        frame[0] = 8'h1A; // Start byte
        frame[1] = 8'h01;
        frame[2] = 8'h02;
        frame[3] = 8'h03;
        frame[4] = 8'h04;
        frame[5] = 8'h05;
        frame[6] = 8'h06;
        frame[7] = 8'h07;
        frame[8] = 8'h08;
        frame[9] = 8'h1C; // End byte
    end

    reg [2:0] state = 0;

    always @(posedge clk) begin
        case (state)
            0: begin // Wait for idle to start new byte
                if (!uart_idle) begin
                    current_byte <= frame[index];
                    wrsig <= 1;
                    state <= 1;
                end
            end

            1: begin // De-assert wrsig
                wrsig <= 0;
                state <= 2;
            end

            2: begin // Wait for byte to finish
                if (uart_idle) begin
                    index <= (index == 9) ? 0 : (index + 1);
                    state <= 0;
                end
            end
        endcase
    end

endmodule
