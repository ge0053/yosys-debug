module counter (
    input  wire clk
    ,input  wire rst
    ,output wire [31:0] state
    ,output wire overflow
);

    (* mark_debug = "true" *)
    reg [31:0] counter = 32'd0;
    wire overflow_int;
    always @(posedge clk) begin
        if (rst)
            counter <= 32'd0;
        else
            counter <= counter + 1'b1;
    end
    always begin
      if (counter < 32'h80000000) begin
          overflow_int <= 1;
        end  else begin
          overflow_int <= 0;
        end
    end
    assign overflow = overflow_int;
    assign state=32'hffffffff;
    //assign state = counter;
endmodule
