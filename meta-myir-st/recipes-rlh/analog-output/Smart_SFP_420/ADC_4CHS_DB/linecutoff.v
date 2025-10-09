module checklinestatus(
              output reg[3:0] enable, 
              
              input[1:0] shk_ch1,
              input[1:0] shk_ch2,
              input[1:0] shk_ch3,
              input[1:0] shk_ch4,
              
              input[1:0] rx_shk_ch1,
              input[1:0] rx_shk_ch2,
              input[1:0] rx_shk_ch3,
              input[1:0] rx_shk_ch4,
              
              input[3:0] onoff);


always @(onoff[0], rx_shk_ch1[0], shk_ch1)
begin
    if (onoff[0] == 0)
    begin
       if (rx_shk_ch1[0] == 1'b1 && shk_ch1 == 2'b00)
           enable[0] = 1'b1;
        else 
           enable[0] = 1'b0;
    end
    else 
        enable[0] = 1'b0;
end

always @(onoff[1], rx_shk_ch2[0], shk_ch2)
begin
    if (onoff[1] == 0)
    begin
       if (rx_shk_ch2[0] == 1'b1 && shk_ch2 == 2'b00)
           enable[1] = 1'b1;
        else 
           enable[1] = 1'b0;
    end
    else 
        enable[1] = 1'b0;
end

always @(onoff[2], rx_shk_ch3[0], shk_ch3)
begin
    if (onoff[2] == 0)
    begin
       if (rx_shk_ch3[0] == 1'b1 && shk_ch3 == 2'b00)
           enable[2] = 1'b1;
        else 
           enable[2] = 1'b0;
    end
    else 
        enable[2] = 1'b0;
end

always @(onoff[3], rx_shk_ch4[0], shk_ch4)
begin
    if (onoff[3] == 0)
    begin
       if (rx_shk_ch4[0] == 1'b1 && shk_ch4 == 2'b00)
           enable[3] = 1'b1;
        else 
           enable[3] = 1'b0;
    end
    else 
        enable[3] = 1'b0;
end

endmodule