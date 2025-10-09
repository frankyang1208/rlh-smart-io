module incode(pcm_out,
              clk_2048k,
              incode_en,
              code_in
             ); 
           
//===============================================	                                                        
// ¼Ä´æÆ÷    
reg [7:0] count;
reg fclk;



initial
begin
   count = 8'd0;
end


always @(posedge clk_2048k) 
begin
        if (incode_en)
        begin
            count = count +  8'd1; 
            if (count == 0)
                incode <= 1'b1;  //generate a 8k incode synchronous pulse
            else 
                incode <= 1'b0;

            if (count == 8'd0)
                pcm_out <= code_in[7];
            else if (count == 8'd1)  
                pcm_out <= code_in[6]; 
            else if (count == 8'd2)  
                pcm_out <= code_in[5];
            else if (count == 8'd3)  
                pcm_out <= code_in[4];
            else if (count == 8'd4)  
                pcm_out <= code_in[3];
            else if (count == 8'd5)  
                pcm_out <= code_in[2];
            else if (count == 8'd6)  
                pcm_out <= code_in[1];
            else if (count == 8'd7)  
                pcm_out <= code_in[0];
            else if (count > 8'd7 & count< 8'd16)  
                pcm_out <= 1'bz;  
        end
        else 
            begin
              incode <= 1'b0;
              pcm_out <= 1'bz;
            end 
end