module phone_task(output reg ring,
                  output reg fxo_hook,
                  input rst_n,
                  input[1:0] sender_hook,
                  input sender,
                  input[1:0] shk,
                  input b_type,
                  input clk
             ); 

parameter SMONHOOK = 4'b0001, SMOFFHOOK = 4'b0010, SMRINGING = 4'b0100, SMONFFHOOK = 4'b1000;

parameter FXSONHOOK = 2'b11, FXSOFFHOOK = 2'b00;

parameter FXORINGING = 2'b00, FXONEGATIVEOFFHOOK = 2'b01,  FXOPOSITIVEOFFHOOK = 2'b10, FXOONHOOK = 2'b11; 

parameter FXS = 1'b0, FXO = 1'b1;  
     

reg[3:0] phone_fsm;

initial
   begin
   ring = 1'b0;
   phone_fsm = SMONHOOK;
   end

always @(posedge clk or negedge rst_n) 
begin
    if (!rst_n) begin
        ring = 1'b0;
        fxo_hook = 1'b0;
    end
    else begin
        if (b_type == FXS) 
        begin
             if (shk == 2'b00) //OFFHOOK
                  begin
                     if (phone_fsm == SMRINGING) 
                          ring = 1'b0; //stop ringing
                     phone_fsm = SMOFFHOOK;
                  end
             else if (shk == 2'b11) //ONHOOK
                 begin
                   if (phone_fsm == SMOFFHOOK & sender == FXS)
                   begin
                         phone_fsm = SMONFFHOOK;
                   end
                   else 
                         phone_fsm = SMONHOOK;
                 end
                  
             if (sender == FXS)
                begin
                   case(phone_fsm)
                      SMONHOOK:
                          begin
                              if (sender_hook == FXSOFFHOOK)
                                  begin
                                  phone_fsm = SMRINGING;
                                  ring = 1'b1;  //start to ring
                                  end 
                              else 
                                  ring = 1'b0;  //stop ringinging
                          end
                          
                      SMONFFHOOK:
                          begin
                               if (sender_hook == FXSONHOOK) ring = 1'b0;  //stop ringing
							   phone_fsm = SMONHOOK;  
                          end    
                       
                      SMRINGING: 
                          begin
                               if (sender_hook == FXSONHOOK) ring = 1'b0; //stop ringing
							   phone_fsm = SMONHOOK;
                          end
                      default:  
                          begin
                             ring = 1'b0;
                          end
                   endcase
                end
             else if(sender == FXO)
                begin
                    case(phone_fsm)
                      SMONHOOK:
                          begin
                              if (sender_hook == FXORINGING)
                                  begin
                                  phone_fsm = SMRINGING;
                                  ring = 1'b1;  //start to ring
                                  end
                              else 
                                  ring = 1'b0; 
                          end
                          
                          
                      SMRINGING: 
                          begin
                              if (sender_hook != FXORINGING) 
                              begin
                                  ring = 1'b0; //stop ringing
                              end
							  phone_fsm = SMONHOOK;
                          end
                      default:  
                          begin
                             ring = 1'b0;
                          end  
                   endcase
                end    
        end
        else if (b_type == FXO)
        begin
           if (sender == FXS)
           begin
                if (sender_hook == FXSONHOOK)
                begin
                      fxo_hook = 1'b0;
                end
                else if (sender_hook == FXSOFFHOOK)
                begin
                      fxo_hook = 1'b1; 
                end
           end
      end
   end
end

endmodule                