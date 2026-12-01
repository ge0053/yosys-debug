module debug_sink #(
    parameter WIDTH = 32,
    parameter BUS_WIDTH= 32
)(
    input  wire [WIDTH-1:0] debug_bits,
    input wire clk
    ,output wire state

);
    reg [WIDTH-1:0] capture_reg = 0; //capture the state of the signal

    wire capture;
    wire shift;
    wire update;
    wire drck;
    wire tdi;
    wire sel;

    reg [BUS_WIDTH-1:0] shift_reg   = 0;
    reg [BUS_WIDTH-1:0] address_reg   = 0;

    wire tdo;

    BSCANE2 #(
    //see https://github.com/MatthieuMichon/bscan-waves
    /*
     * the general transitions are:
     * capture -> shift
     * shift -> update
     * update -> capture
     *
     * = Capture
     * Capture the state of the signal/FPGA and store it in the shift register
     *
     * = Shift
     * the phase where we shift in data from TDI and shift out data to TDO.
     *
     * = Updata
     * Update the internal state based on what is in the shift register.
     * */
        .JTAG_CHAIN(1)
    ) bscan_i (
        .CAPTURE(capture),
        .DRCK(drck),
        .RESET(),
        .RUNTEST(),
        .SEL(sel),
        .SHIFT(shift),
        .TCK(),
        .TDI(tdi),
        .TMS(),
        .UPDATE(update),
        .TDO(tdo)
    );
always @(posedge clk) begin
  if (capture) begin
    capture_reg<= debug_bits;
  end
  end
    // capture the next address
always @(posedge update) begin
  if (sel)
   address_reg <= shift_reg;
end
// code to send it
    always @(posedge drck) begin
        //update the state
        if (capture) begin
            //shift_reg <= capture_reg[address_reg+BUS_WIDTH-1:address_reg];
            //shift_reg <= debug_bits[address_reg+BUS_WIDTH-1:address_reg];
            shift_reg <= debug_bits[address_reg*8+BUS_WIDTH-1:address_reg*8];
            //shift_reg <= debug_bits[BUS_WIDTH-1:0];
            //shift_reg <= capture_reg[BUS_WIDTH-1:0];
            //shift_reg <= 16'h1234;
        end else if (sel && shift) begin
            //shift_reg <= {1'b1, shift_reg[BUS_WIDTH-1:1]};
            shift_reg <= {tdi, shift_reg[BUS_WIDTH-1:1]};
        end
    end

    assign tdo = shift_reg[0];
    //assign tdo = 1'b1;
    assign state = sel;


endmodule

