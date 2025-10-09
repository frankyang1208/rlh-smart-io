# Clock constraints

create_generated_clock -name {clk8_r} -source [get_ports {clk}] -divide_by 10 -master_clock {clk} [get_registers {clk_8k:inst25|clk_8k}]

create_generated_clock -name {clk8192} -source [get_registers {clk_8k:inst25|clk_8k}] -master_clock {clk8_r} [get_ports {clk8192}]
# Automatically constrain PLL and other generated clocks
derive_pll_clocks -create_base_clocks

# Automatically calculate clock uncertainty to jitter and other effects.
derive_clock_uncertainty

# tsu/th constraints

# tco constraints

# tpd constraints