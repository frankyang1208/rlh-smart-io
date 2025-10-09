module txsel(  output reg      tx,
					     output reg[3:0] fsx,
               input           v1,
               input           v2,
               
               input           tx_new,
               input[3:0]      fsx_new,
               input           tx_old,  
               input[3:0]      fsx_old 
             ); 
           
always @(*) 
begin
    if (v1 == 1 && v2 == 0)
    begin
         tx  = tx_old;
         fsx = fsx_old;
    end
    else if (v2 == 1 && v1 == 0)
    begin
         tx  = tx_new;
         fsx = fsx_new;
    end
    else 
    begin
         tx  = tx_new;
         fsx = fsx_new;
    end
end


endmodule                     
