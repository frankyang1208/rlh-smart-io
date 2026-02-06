module ADCControl(
    output [1:0] a0,
    output reg[1:0] cnvst,
    output reg[1:0] rd,
    output reg[1:0] ab,
    output reg[3:0] blink,
    output reg[3:0] led,
    output reg[63:0] data,
    output reg valid,
    input[15:0] datai1,
    input[15:0] datai2,
    input[1:0] busy,
    input[1:0] eoc,
    input clk,
    input wrfull
);

localparam FS_START      = 4'b0000,
           FS_CV_START   = 4'b0001,
           FS_CV_WAIT    = 4'b0010,
           FS_CV_END     = 4'b0011,
           FS_BUSY       = 4'b0100,
           FS_RD_START   = 4'b0101,
           FS_READ_A     = 4'b0110,
           FS_RD_START1  = 4'b0111,
           FS_READ_B     = 4'b1000,
           FS_WAIT       = 4'b1001,
           FS_AVG        = 4'b1010,
           FS_END        = 4'b1011;

reg [7:0] cnt;
reg [15:0] cnt1;
reg [3:0] state;
reg [63:0] pre_data;

reg [15:0] diff0, diff1, diff2, diff3; // ✅ Declare diffs as reg

assign a0[1:0] = 2'b00;

initial begin
    cnt = 0;
    cnt1 = 0;
    state = FS_START;
    rd = 2'b11;
    led = 4'b0000;
    blink = 4'b0000;
    cnvst = 2'b11;
    valid = 0;
    pre_data = 64'd0;
end

always @(posedge clk) begin
    case(state)
        FS_START: begin
            state <= FS_CV_START;
            valid <= 0;
            cnt = 0;
        end
        FS_CV_START: begin
            cnvst <= 2'b00;
            rd <= 2'b11;
            state <= FS_WAIT;
        end
        FS_WAIT: begin
            state <= FS_CV_END;
        end
        FS_CV_END: begin
            cnvst <= 2'b11;
            state <= FS_BUSY;
        end
        FS_BUSY: begin
            if (busy == 2'b00)
                state <= FS_RD_START;
            else if (busy == 2'b11) begin
                if (cnt > 128)
                    state <= FS_END;
                else
                    state <= FS_BUSY;
            end
        end
        FS_RD_START: begin
            rd <= 2'b00;
            ab <= 2'b11;
            state <= FS_READ_A;
        end
        FS_READ_A: begin
            //data[15:0] <= datai1;
            //data[47:32] <= datai2;
            data[15:0]  <= (datai1 < 16'h00AA) ? 16'h0000 : datai1;
            data[47:32] <= (datai2 < 16'h00AA) ? 16'h0000 : datai2;
            ab <= 2'b00;
            state <= FS_READ_B;
        end
        FS_READ_B: begin
            //data[31:16] <= datai1;
            //data[63:48] <= datai2;
            data[31:16] <= (datai1 < 16'h00AA) ? 16'h0000 : datai1;
            data[63:48] <= (datai2 < 16'h00AA) ? 16'h0000 : datai2;
            rd <= 2'b11;
            state <= FS_AVG;
        end
        FS_AVG: begin
            if (wrfull)
                valid <= 0;
            else begin
                diff0 <= (data[15:0] > pre_data[15:0]) ? (data[15:0] - pre_data[15:0]) : (pre_data[15:0] - data[15:0]);
                diff1 <= (data[31:16] > pre_data[31:16]) ? (data[31:16] - pre_data[31:16]) : (pre_data[31:16] - data[31:16]);
                diff2 <= (data[47:32] > pre_data[47:32]) ? (data[47:32] - pre_data[47:32]) : (pre_data[47:32] - data[47:32]);
                diff3 <= (data[63:48] > pre_data[63:48]) ? (data[63:48] - pre_data[63:48]) : (pre_data[63:48] - data[63:48]);

                //pre_data <= data;
                valid <= (diff0 > 16'd100 || diff1 > 16'd100 || diff2 > 16'd100 || diff3 > 16'd100 || cnt1 ==16'd3000);
                if (diff0 > 16'd100 || diff1 > 16'd100 || diff2 > 16'd100 || diff3 > 16'd100)
                    pre_data <= data;
						  
				if (cnt1 == 16'd3000) begin
				    cnt1 <= 16'd0;
			    end	
				cnt1 <= cnt1 + 1'd1;

                led[0] <= (data[15:0]   >= 16'ha0);
                blink[0] <= (data[15:0] > 16'h8ca0);
                led[1] <= (data[31:16]  >= 16'ha0);
                blink[1] <= (data[31:16] > 16'h8ca0);
                led[2] <= (data[47:32]  >= 16'ha0);
                blink[2] <= (data[47:32] > 16'h8ca0);
                led[3] <= (data[63:48]  >= 16'ha0);
                blink[3] <= (data[63:48] > 16'h8ca0);
            end
            state <= FS_END;
        end
        FS_END: begin
            valid <= 0;
            state <= FS_START;
        end
        default: state <= FS_START;
    endcase
    cnt <= cnt + 8'd1;
end

endmodule
