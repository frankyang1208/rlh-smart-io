module demux8(y0, y1, y2, y3, din, sel);
output[7:0] y0;
output[7:0] y1;
output[7:0] y2;
output[7:0] y3;
input[7:0] din;
input[3:0] sel;

reg[7:0] y0;
reg[7:0] y1;
reg[7:0] y2;
reg[7:0] y3;

always @(din, sel)
begin
    y0 = 8'h0;
    y1 = 8'h0;
    y2 = 8'h0;
    y3 = 8'h0;
 
    
    case(sel[3:0])
        4'b0001:   y0 = din;
        4'b0010:   y1 = din;
        4'b0100:   y2 = din;
        4'b1000:   y3 = din;
        default:;
   endcase
end

endmodule