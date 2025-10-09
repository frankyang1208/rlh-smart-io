module checklinecutoff(
              input clk8k, 
              input btype,
              input[1:0] rx_shk_ch,
              input[1:0] shk_ch,
              output reg enable
              );
              
parameter SMCHECKING =  4'b0001, 
          SM1SDELAY =   4'b0010, 
          SMONHOOK =    4'b0100,
          SM2SWAIT =    4'b1000;

reg[15:0] cnt;

reg[3:0] cutoff_fsm;

reg working;

reg negative, positive;


initial
   begin
   enable = 1'b0;
   working = 1'b0;
   cutoff_fsm = SMONHOOK;
   negative = 1'b0;
   positive = 1'b0;
   cnt = 16'd0;
   end

always @(posedge clk8k)
begin
  if (btype == 1'b0) //FXS only
  begin
       if (shk_ch == 2'b11 && !working)
       begin
           working <= 1'b0;
           enable <= 1'b0;
           cutoff_fsm <= SMONHOOK;
           negative <= 1'b0;
           positive <= 1'b0;
       end 
       
   
       case(cutoff_fsm)
           SMONHOOK:
              begin
                   if (shk_ch == 2'b00)  
                   begin
                       cutoff_fsm <= SM2SWAIT; 
                       cnt <= 16'd0;
                   end
				   enable <= 1'b0;
              end
              
           SM2SWAIT:
              begin
                 if (shk_ch == 2'b00)
                 begin
                     if (cnt>= 16'h3000) begin
                        cutoff_fsm <= SMCHECKING;
						//cnt <= 16'h0;
                        cnt <= 16'd0;  
                        if (rx_shk_ch[0] == 1'b0)
                            positive <= 1'b1;
                        else 
                            positive <= 1'b0;
                        if (rx_shk_ch[1] == 1'b0)
                            negative <= 1'b1;
                        else 
                            negative <= 1'b0;
                    end
                    else 
                        cnt <= cnt + 16'd1;
					enable <= 1'b0;
                 end
                 else 
                     cutoff_fsm <= SMONHOOK;
              end  
               
           SMCHECKING:
              begin
                /**** 
				 if (((rx_shk_ch[1] ^ rx_shk_ch[0]) == 1'b0) && shk_ch == 2'b00) begin
					    if (cnt >= 16'h1500) begin
						    working <= 1'b1;
                            enable <= 1'b0;
                            cutoff_fsm <= SM1SDELAY;
                            cnt <= 16'd0;
						end
						else begin
						    cnt <= cnt + 1'd1;    
							enable <= 1'b0;
						end
                     end
					 else begin
					    cnt <= 16'd0;
						enable <= 1'b0;
					 end
				****/	 
					 
					 
					    
                if (positive == 1'b1) begin
                    if (working == 1'b0 && rx_shk_ch[0] == 1'b1 && shk_ch == 2'b00) begin
						if (cnt >= 16'h1500) begin
						    working <= 1'b1;
                            enable <= 1'b0;
                            cutoff_fsm <= SM1SDELAY;
                            cnt <= 16'd0;
						end
						else begin
						    cnt <= cnt + 1'd1;    
							enable <= 1'b0;
						end
                    end
					else begin
					    cnt <= 16'd0;
						enable <= 1'b0;
					end
                end
               
                else if (negative == 1'b1) begin
                    if (working == 1'b0 && rx_shk_ch[1] == 1'b1 && shk_ch == 2'b00) begin
					   if (cnt >= 16'h1500) begin
						    working <= 1'b1;
                            enable <= 1'b0;
                            cutoff_fsm <= SM1SDELAY;
                            cnt <= 16'd0;
						end
						else begin
						    cnt <= cnt + 1'd1;    
							enable <= 1'b0;
						end
                     end
					 else begin
					    cnt <= 16'd0;
						enable <= 1'b0;
					 end
                end

             end
                
           
           SM1SDELAY:
              begin
                    if (cnt >= 16'h2fff) begin
                        cnt <= 16'h0; 
                        cutoff_fsm <= SMONHOOK;
                        enable <= 1'b0;
                        working <= 1'b0;
                    end
                    else begin
					    cnt <= cnt + 16'd1;
						enable <= 1'b1;
					end
              end
              
       endcase    
  end
  else 
     begin
        enable <= 1'b0;
        working <= 1'b0;
        cnt <= 16'd0; 
     end
end

endmodule