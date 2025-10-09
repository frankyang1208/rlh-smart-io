module adc_dac_reset( output reg[1:0] rst,
             input clk
             ); 
           
localparam FS_START      = 3'b000,
          FS_RESET      = 3'b001,
          FS_KEEP_RST   = 3'b010,
          FS_RST_END    = 3'b011,
          FS_END        = 3'b100; 


reg [2:0] state;
			  
always @(posedge clk) 
begin
    case(state)
        FS_START:
           begin
              state <= FS_RESET;
              rst[1:0] <= 2'b00;
           end 
        FS_RESET: 
           begin
              state <= FS_KEEP_RST;
              rst[1:0] <= 2'b11;
           end
       FS_KEEP_RST:
           begin
              state <= FS_RST_END;
           end
       FS_RST_END:
           begin
              state <= FS_END;
              rst[1:0] <= 2'b00;
           end
       FS_END:
           begin
              state <= FS_END;
              rst[1:0] <= 2'b00;
           end  
       default:
            rst[1:0] <= 2'b00;    
    endcase 
end


endmodule                     

