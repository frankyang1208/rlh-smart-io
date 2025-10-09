module phone_task_1(output reg ring,
                  output reg fxo_hook,
                  output reg test,

                  input[1:0] sender_hook,
                  input[1:0] local_hook,
                  input sender,
                  input fxs_hook,
                  input b_type,
                  input clk
             ); 

parameter SMONHOOK = 4'b0001, SMOFFHOOK = 4'b0010, SMRINGING = 4'b0100, SMONFFHOOK = 4'b1000;

parameter FXSONHOOK = 2'b11, FXSOFFHOOK = 2'b00;

parameter FXORINGING = 2'b00, FXONEGATIVEOFFHOOK = 2'b01,  FXOPOSITIVEOFFHOOK = 2'b10, FXOONHOOK = 2'b11; 

parameter FXS = 1'b0, FXO = 1'b1;  
     

reg[3:0] phone_fsm;
reg[3:0] fxo_fsm;


initial
   begin
   ring = 1'b0;
   phone_fsm = SMONHOOK;
   fxo_fsm = SMONHOOK;

   end

always @(posedge clk) 
begin
  if (b_type == FXS) 
  begin
       if (fxs_hook == 1'b1) //OFFHOOK
            begin
               if (phone_fsm == SMRINGING) 
                    ring = 1'b0; //stop ringing
               phone_fsm = SMOFFHOOK;
               test = 1;
            end
       else if (fxs_hook == 1'b0) //ONHOOK
           begin
             test = 0;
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
                            begin
                            ring = 1'b0;  //stop to ring
                            end
                    end
                    
                SMONFFHOOK:
                    begin
                         if (sender_hook == FXSONHOOK)
                         begin
                             phone_fsm = SMONHOOK;  
                             ring = 1'b0;  //stop to ring
                         end
                    end    
                 
                SMRINGING: 
                    begin
                        if (sender_hook == FXSONHOOK) 
                            begin
                            phone_fsm = SMONHOOK;
                            ring = 1'b0; //stop ringing
                            end   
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
  /***
       if (sender == FXS)
       begin
            
            case(fxo_fsm)
                SMONHOOK:
                   if (sender_hook == FXSOFFHOOK)
                   begin
                        fxo_fsm = SMOFFHOOK;
                        fxo_hook = 1'b1;
                   end
                   
                SMOFFHOOK:
                   if (sender_hook == FXSONHOOK)
                   begin
                        fxo_fsm = SMONHOOK;
                        fxo_hook = 1'b0;
                   end
                   else if (sender_hook == FXSOFFHOOK)
                   if (local_hook
                
                
                
                
            endcase
            
       end
    ***/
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