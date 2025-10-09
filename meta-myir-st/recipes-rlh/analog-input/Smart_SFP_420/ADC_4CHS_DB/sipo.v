module sipo( output reg[39:0] data,
             output reg wrreq,
	           output reg[3:0] fsx,
             input rst_n, 
			 input [3:0] din,
             input [1:0] shk_ch1,
             input [1:0] shk_ch2,
             input [1:0] shk_ch3,
             input [1:0] shk_ch4,
             input clk2m
             ); 
           

reg[7:0] count;

reg[7:0] wcount;    //debug the dcfifo

always @(posedge clk2m or negedge rst_n) 
begin
    if (!rst_n) begin
	    fsx <= 4'b0000;
	    count <= 0;
	end
	else begin
        count = count +  8'd1; 
        if (count == 8'd0)
            fsx <= 4'b1111;  
        else 
            fsx <= 4'b0000;
	end 
end

always @(posedge clk2m or negedge rst_n)  
begin
    if (!rst_n) begin
	    data[39:0] <= 40'b0;
	    wrreq <= 1'b0;
	end
	else begin
        if (count >8'd0 && count < 8'd9)
        begin
            //data[23:0] <= 24'h55_55_55;
	    	//data[31:24] <= {data[6:0],din[0]};
	    	data[7:0]   <= {data[6:0], din[0]};
            data[15:8]  <= {data[14:8],din[1]};
            data[23:16] <= {data[22:16],din[2]};
            data[31:24] <= {data[30:24],din[3]};
            data[39:32] <= {shk_ch4[1],shk_ch4[0], shk_ch3[1], shk_ch3[0], shk_ch2[1], shk_ch2[0], shk_ch1[1], shk_ch1[0]};
	    	 //data[39:0] <= 40'h12_34_56_78_9a;
        end 
        else if (count == 8'd9)
        begin
             wrreq <= 1'b1;
	    	 wcount <= wcount + 1'b1;
        end 
        else 
        begin
            wrreq <= 1'b0;
            data[39:0] <= 40'h0;
        end 
    end	
end


endmodule                     

