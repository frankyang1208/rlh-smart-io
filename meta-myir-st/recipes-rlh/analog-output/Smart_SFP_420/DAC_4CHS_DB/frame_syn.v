/*************************************/ 
// File:            frame_syn.v  // Author:          Xu Jinliang 
// Class:           2010211204 // Number:          10210929 
// Create Date:    06/21/2013  
// Version:        Cadence 16.5  
// Port Description:  
//                frame 
//             ------------ 
//      clk-->  |             | 
//              |             | 
//        pcm-->|             |-->lfa 
//              |             | 
//       rst--> |             | 
//             ------------ 
/*************************************/ 
module frame_syn(lfa,pcm,clk,rst); 
    input     pcm,clk,rst; //define 3 inputs     
    output    lfa;        //define output      reg       lfa;      
    reg[8:0]  NUM;  //counter 
    reg[7:0]  shift_reg8;   //8 bit shift register, store recent PCM codes     
    reg[6:0]  even_head7; 
    reg[5:0]  state;       //define state, Distinguish between different state     
  parameter S0=6'b000001,//initial state              
            S1=6'b000010,//syn_confirm1              
            S2=6'b000100,//syn_confirm2
            S3=6'b001000,//syn_hold 
            S4=6'b010000,//loss_confirm1 
            S5=6'b100000;//loss_confirm2
            
            
always @(posedge clk or posedge rst)     
begin       
      if(rst==1)                 //reset all signals         
      begin 
            shift_reg8<=0;
            state<=S0; 
            NUM<=0;
            lfa<=1;
      end            
      else if(clk==1)
      begin 
            shift_reg8<={shift_reg8[6:0],pcm};
            even_head7<={shift_reg8[5:0],pcm}; 
            NUM<=NUM+1;
            case(state) 
                S0:if(even_head7==7'b0011011)
                    begin 
                      state<=S1; 
                      NUM<=0;         //first time find the framing signal(even), state=1 
                    end                            
               S1:if(NUM==248) 
                    if(pcm==1)         //second time find the framing signal(odd), state=2 
                      begin 
                         state<=S2;
                         NUM<=0;
                      end 
                    else 
                      state<=S0;         //else: out of frame 
               S2:if(NUM==262) 
                    if(even_head7==7'b0011011)
                    begin                         
                        lfa<=0;                         
                        state<=S3; 
                        NUM<=0;     //third time find the framing signal(even), state=3 
                    end                      
                    else 
                         state<=S0;         //else: out of frame 
 
              S3:if(NUM==511) 
                     if(even_head7==7'b0011011)
                         begin 
                         state<=S3; 
                         NUM<=0;     //check every two frames                        
                         end                       
                     else                        
                          begin 
                          state<=S4; 
                          NUM<=0;     //can not find the framing signal, state=4                        
                          end                                            
              S4:if(NUM==511) 
                      if(even_head7==7'b0011011)
                          begin 
                          state<=S3; 
                          NUM<=0;         //find the next framing signal(even)
                          end 
                      else 
                        state<=S5;         //can not find, state=5                         
              S5:if(NUM==511) 
                      if(even_head7==7'b0011011) 
                          begin 
                          state<=S3;         //find the next framing signal(even)                           
                          NUM<=0; 
                          end 
                      else
                          begin 
                          state<=S0;         //can not find, out of frame, state=0 
                          lfa<=1; 
                          end                     
           endcase  
     end
end       
endmodule         