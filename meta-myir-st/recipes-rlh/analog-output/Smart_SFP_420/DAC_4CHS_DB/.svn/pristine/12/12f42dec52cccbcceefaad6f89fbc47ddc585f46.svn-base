module checklinestatus(
              output reg enable,
              output reg[1:0] post_shk,
              input[1:0] shk_ch,
              input[1:0] rx_shk_ch,

              input clk8k);
              
//                , 挂机信号为 700ms(H) -- 50ms(L) -- 600ms(H)   
//                   CLK   8k   5600         400,      4800

parameter SMCHECKING =  7'b0000001, 
          SM1SDELAY =   7'b0000010, 
          SM700MSHIGH = 7'b0000100, 
          SM50MSLOW =   7'b0001000, 
          SM600MSHIGH = 7'b0010000,
          SMONHOOK =    7'b0100000,
          SM2SWAIT =    7'b1000000;

reg[13:0] cnt;

reg[6:0] cutoff_fsm;

reg working;

reg negative, positive;


initial
   begin
   enable = 1'b0;
   working = 1'b0;
   cutoff_fsm = SMONHOOK;
   negative = 1'b0;
   positive = 1'b0;
   end

always @(posedge clk8k)
begin
    if (shk_ch == 2'b11)
    begin
        working = 1'b0;
        enable = 1'b0;
        cutoff_fsm = SMONHOOK;
        negative = 1'b0;
        positive = 1'b0;
    end 
    
   
    case(cutoff_fsm)
        SMONHOOK:
           begin
                if (shk_ch == 2'b00)  //摘机后等2秒
                begin
                    cutoff_fsm = SM2SWAIT;  //为了等接收FXO线路状态稳定
                    cnt = 14'd0;
                end
           end
           
        SM2SWAIT:
           begin
              if (shk_ch == 2'b00)
              begin
                  if (cnt>= 14'h3000)
                    begin
                     cutoff_fsm = SMCHECKING;
                     cnt = 14'd0;  
                     if (rx_shk_ch[0] == 1'b0)
                         positive = 1'b1;
                     else 
                         positive = 1'b0;
                     if (rx_shk_ch[1] == 1'b0)
                         negative = 1'b1;
                     else 
                         negative = 1'b0;
                    end
                  cnt = cnt + 14'd1;
              end
              else 
                  cutoff_fsm = SMONHOOK;
           end  
            
        SMCHECKING:
           begin
            if (positive == 1'b1)
            begin
                  if (working == 1'b0 && rx_shk_ch[0] == 1'b1 && shk_ch == 2'b00)
                  begin
                   working = 1'b1;
                   enable = 1'b0;
                   cutoff_fsm = SM1SDELAY;
                   cnt = 14'd0;
                  end
            end
            
            else if (negative == 1'b1)
            begin
                if (working == 1'b0 && rx_shk_ch[1] == 1'b1 && shk_ch == 2'b00)
                   begin
                    working = 1'b1;
                    enable = 1'b0;
                    cutoff_fsm = SM1SDELAY;
                    cnt = 14'd0;
                   end
                end
          end
             
        
        SM1SDELAY:
           begin
               if (cnt >= 14'h2000)
                  begin
                   cnt = 14'h0; 
                   cutoff_fsm = SM700MSHIGH;
                   enable = 1'b1;
                  end
               cnt = cnt + 14'd1;
           end
        
        
        
        SM700MSHIGH:
          begin
            post_shk[1:0] = 2'b11;
            if (cnt >= 14'd5600)
              begin
               cnt = 14'h0; 
               cutoff_fsm = SM50MSLOW;  
              end
            cnt = cnt + 14'd1;
          end
        
        
        SM50MSLOW:
          begin
             post_shk[1:0] = 2'b10;
             if (cnt >= 14'd400)
              begin
                 cnt = 14'h0; 
                 cutoff_fsm = SM600MSHIGH;  
              end
            cnt = cnt + 14'd1;
          end
        
        SM600MSHIGH:
          begin
           post_shk[1:0] = 2'b11;
           if (cnt >= 14'd4800)
              begin
               cnt = 14'h0; 
               cutoff_fsm = SMONHOOK;  
               enable = 1'b0;
               working = 1'b0;
              end
           cnt = cnt + 14'd1;
          end
    endcase    
end

endmodule