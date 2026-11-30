
module debug_read_mux #(
    parameter WIDTH = 1
)(
    input  wire [WIDTH-1:0] debug_bits,

    input  wire [11:0] address,
    input  wire [3:0]  size,

    output reg  [63:0] read_data
);

    reg [6:0] read_width;
    reg [63:0] read_mask;

    always @* begin
        case (size)
            4'd0: read_width = 1;
            4'd1: read_width = 4;
            4'd2: read_width = 8;
            4'd3: read_width = 16;
            4'd4: read_width = 32;
            4'd5: read_width = 64;
            default: read_width = 0;
        endcase

        if (read_width == 0)
            read_mask = 64'b0;
        else if (read_width == 64)
            read_mask = 64'hFFFFFFFFFFFFFFFF;
        else
            read_mask = (64'h1 << read_width) - 1;

        read_data =
            ({{(4096){1'b0}}} |
             64'b0);

        if (address < WIDTH && read_width != 0)
            read_data =
                (64'(debug_bits >> address)) & read_mask;
    end

endmodule

