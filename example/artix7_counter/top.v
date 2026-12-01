module top (
  input wire clk,
  input wire rst_n,
  output wire [3:0] led
  );
  wire rst = ~rst_n;
  wire [31:0] state_c1;
  wire [31:0] state_c2;
  wire sel;
  wire div;

 counter c1 (
 .clk(clk),
 .rst(rst),
 .state(state_c1)
 ,.overflow(div)
 );
 counter c2 (
 .clk(div),
 .rst(rst),
 .state(state_c2)
 );

assign led[0] =  div;
assign led[3:1] = state_c2[2:0] ^ sel;
/*
debug_sink #(
  .WIDTH(16),
  .BUS_WIDTH(32)
) debug_sink(
  .debug_bits(state_c2)
  , .clk(clk)
  ,  .state(sel)
  );
*/
endmodule
