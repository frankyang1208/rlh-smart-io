module ctrled(clk10,
          clk8k
             ); 
           
output clk10;

input clk8k;


//===============================================	                                                        
// �Ĵ���    
reg [8:0] pck_cyc;
reg clk10;



initial
begin
   pck_cyc = 9'd0;
end




always @(posedge clk8k) 
        pck_cyc = pck_cyc +  9'd1;  

always @(posedge clk8k) 

        if (pck_cyc==0)
            clk10 = 1'b1;
        else if (pck_cyc == 230)
		  //else if (pck_cyc == 399)
            clk10 = 1'b0; 
endmodule