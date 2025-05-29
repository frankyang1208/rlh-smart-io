module reset( output reg rst,
             input clk
             ); 
           
localparam FS_RESET_START    = 2'b00,
          FS_KEEP_LOW_RST   = 2'b01,
          FS_RST_END        = 2'b10;


reg [1:0] state;
reg [32:0] count;

initial
begin
   rst <= 1'b0;
   state <= FS_RESET_START;
end
 
always @(posedge clk) 
begin
    case(state)
        FS_RESET_START: 
            begin
                state <= FS_KEEP_LOW_RST;
                rst <= 1'b0;
                count <= 32'b0;
            end
  
        FS_KEEP_LOW_RST:  //at least 20ms to keep low pulse when power up
            begin
               if (count == 32'h1fffff)
               begin
                   state <= FS_RST_END;
                   rst <= 1'b1;
                   count <= 32'b0;
               end
               else 
               begin
                   count <= count + 1'b1;
                   state <= FS_KEEP_LOW_RST;
               end
            end
        FS_RST_END:
            begin
                rst <= 1'b1;
                state <= FS_RST_END;
            end
        default:
            begin
                rst <= 1'b1;  
				state <= FS_RESET_START;
            end
    endcase 
end


endmodule                     

