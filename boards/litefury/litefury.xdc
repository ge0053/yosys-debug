# for AC7100B and TimeCard, xc7a100tffg484-1
# 100 MHz PCIe ref clk, via IBUFDS
set_property PACKAGE_PIN V22 [get_ports {clk}]
set_property IOSTANDARD LVCMOS33 [get_ports clk]

# Reset
set_property PACKAGE_PIN J1 [get_ports {rst_n}]
set_property PULLUP true [get_ports {rst_n}]
set_property IOSTANDARD LVCMOS33 [get_ports {rst_n}]

# Debug LEDs
set_property PACKAGE_PIN G3 [get_ports {led[0]}]
set_property IOSTANDARD LVCMOS33 [get_ports {led[0]}]
set_property PACKAGE_PIN H3  [get_ports {led[1]}]
set_property IOSTANDARD LVCMOS33 [get_ports {led[1]}]
set_property PACKAGE_PIN G4 [get_ports {led[2]}]
set_property IOSTANDARD LVCMOS33 [get_ports {led[2]}]
set_property PACKAGE_PIN H4 [get_ports {led[3]}]
set_property IOSTANDARD LVCMOS33 [get_ports {led[3]}]

# Clocks for Vivado
create_clock -name pcie_100mhz_refin -period 10 [get_nets clk]
