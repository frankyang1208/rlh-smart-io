module delay(
              output reg [3:0] onoff,
              input[3:0] enable,
              input clk);  //8k
                 
reg [14:0] cnt1;
reg [14:0] cnt2;
reg [14:0] cnt3;
reg [14:0] cnt4;

reg[3:0] cutoff;


always @(posedge clk)
begin
       if (enable[0])
           cutoff[0] = 1;

       if (enable[1])
           cutoff[1] = 1;
       if (enable[2])
           cutoff[2] = 1;
       if (enable[3])
           cutoff[3] = 1;


      if (cutoff[0])
      begin
          cnt1 = cnt1 + 15'd1;
          if (cnt1[14])
          begin
             cutoff[0] = 0;
             onoff[0]= 0;
          end
          else 
             onoff[0] = 1;
      end
      else 
          begin
          cnt1 = 15'd0;
          onoff[0] = 0;
          end


      if (cutoff[1])
      begin
          cnt2 = cnt2 + 15'd1;
          if (cnt2[14])
          begin
             cutoff[1] = 0;
             onoff[1]= 0;
          end
          else 
             onoff[1] = 1;
      end
      else 
          begin
          cnt2 = 15'd0;
          onoff[1] = 0;
          end
          

      if (cutoff[2])
      begin
          cnt3 = cnt3 + 15'd1;
          if (cnt3[14])
          begin
             cutoff[2] = 0;
             onoff[2]= 0;
          end
          else 
             onoff[2] = 1;
      end
      else 
          begin
          cnt3 = 15'd0;
          onoff[2] = 0;
          end

      if (cutoff[3])
      begin
          cnt4 = cnt4 + 15'd1;
          if (cnt4[14])
          begin
             cutoff[3] = 0;
             onoff[3]= 0;
          end
          else 
             onoff[3] = 1;
      end
      else 
          begin
          cnt4 = 15'd0;
          onoff[3] = 0;
          end
end
endmodule