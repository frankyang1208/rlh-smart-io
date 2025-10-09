module flashled(   output reg flash,
                 input rc,
                 input[1:0] shk
             ); 


initial
   begin
   flash = 1'b0;
   end
   


always @(*) 
begin
  //if (b_type == 0)  // fxo
  begin 
    if (rc == 0 && shk == 2'b00)
    begin
          flash = 1;  
    end
    else if (rc == 1)
          flash = rc;
    else 
          flash = 0;
  end
  //else //if (b_type == 1)  // fxs
  //begin
       //flash = rc; 
	//	flash = 0;  
  //end
end
endmodule                