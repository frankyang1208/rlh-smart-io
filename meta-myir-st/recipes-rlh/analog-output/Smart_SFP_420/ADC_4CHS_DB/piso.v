module piso(output reg[3:0] dr,
            output reg[3:0] fsr,
            output reg[1:0] shk1,
	         output reg[1:0] shk2,
	         output reg[1:0] shk3,
	         output reg[1:0] shk4,
            
	         output reg rdreq,
            input rst_n,
            input[39:0] data,
            input valid,
            input status,
	         input clk2m); 
           

reg[7:0] cnt=0;
//reg [39:0] q = 40'b0;
reg[7:0] data0;
reg[7:0] data1;
reg[7:0] data2;
reg[7:0] data3;
reg dataok;

always @(posedge clk2m or negedge rst_n) 
//always @(negedge clk2m) 
begin
    if (!rst_n) begin
          shk1[1:0] <= 2'b11;
		  shk2[1:0] <= 2'b11;
		  shk3[1:0] <= 2'b11;
		  shk4[1:0] <= 2'b11;
		  fsr <= 4'b0000;
		  cnt <= 0;
		  dataok <= 0;
    end
	else begin
	    if (!status) begin
          shk1[1:0] <= 2'b00;
		  shk2[1:0] <= 2'b00;
		  shk3[1:0] <= 2'b00;
		  shk4[1:0] <= 2'b00;
		  fsr <= 4'b0000;
		  cnt <= 0;	
          dataok <= 0;
		end
		else begin
            if (cnt == 8'd0)
            begin
                if (valid) begin                 
				   rdreq <= 1'b1;
				   dataok <= 1;
				end
                else 
                    dataok <= 0;				
            end
            else if (cnt == 8'd1)
            begin
                  rdreq <= 1'b0;
                  //q = data;
				  
                  data0[7:0] <= data[7:0];
                  data1[7:0] <= data[15:8];
                  data2[7:0] <= data[23:16];
                  data3[7:0] <= data[31:24];
				  if (dataok) begin
                     shk1[1:0]  <= data[33:32];
                     shk2[1:0]  <= data[35:34];
                     shk3[1:0]  <= data[37:36];
                     shk4[1:0]  <= data[39:38];
				  end
				  else begin
				     shk1[1:0]  <= 2'b11;
                     shk2[1:0]  <= 2'b11;
                     shk3[1:0]  <= 2'b11;
                     shk4[1:0]  <= 2'b11;
				  end
            end
            else if (cnt == 8'd2)
            begin
                fsr <= 4'b1111;
            end
            else if (cnt > 8'd2  && cnt < 8'd11)
            begin   
                if (status)  
                begin
                   data0[7:1]   <= data0[6:0]; 
                   dr[0]    <= data0[7];
                   
                   data1[7:1]   <= data1[6:0]; 
                   dr[1]    <= data1[7];
                   
                   data2[7:1]   <= data2[6:0]; 
                   dr[2]    <= data2[7];
                   
                   data3[7:1]   <= data3[6:0]; 
                   dr[3]    <= data3[7];
                   fsr <= 4'b0000;
				   
                end
                else 
                     dr[3:0] <= 4'bzzzz;
            end
            cnt <= cnt +  8'd1; 
	    end
	end
end


endmodule                     
