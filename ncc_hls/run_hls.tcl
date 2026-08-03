# ─────────────────────────────────────────────────────────────────────────────
# Vitis HLS synthesis script – NCC kernel
#
# Usage (from the ncc_hls/ project root):
#   vitis_hls -f run_hls.tcl
#
# Stages executed:
#   1. csim_design   – C simulation (verifies functional correctness)
#   2. csynth_design – HLS synthesis  (generates RTL + timing/area report)
#   3. export_design – packages RTL as a Vivado IP-catalog entry
#
# RTL co-simulation (cosim_design) is commented out by default because it
# requires a licensed RTL simulator.  Uncomment to enable.
# ─────────────────────────────────────────────────────────────────────────────

# ── Project setup ─────────────────────────────────────────────────────────────
open_project ncc_hls_project
set_top ncc_kernel

# Kernel source (synthesized)
add_files hls/ncc_kernel.cpp \
    -cflags "-I./hls -std=c++17"

# Testbench sources (C-sim / co-sim only, never synthesized)
add_files -tb tb/ncc_tb.cpp \
    -cflags "-I./hls -I./includes -std=c++17"
add_files -tb src/image.cpp \
    -cflags "-I./includes -std=c++17"
add_files -tb src/ncc.cpp \
    -cflags "-I./includes -std=c++17"

# ── Solution configuration ────────────────────────────────────────────────────
# Target: Zynq-7020 (ZedBoard / Zybo Z7-20).
# Change set_part for your board:
#   xc7z045ffg900-2   – Zynq-7045  (ZC706)
#   xcu50-fsvh2104-2-e – Alveo U50
#   xczu9eg-ffvb1156-2-e – Zynq UltraScale+ ZU9EG (ZCU102)
open_solution "solution1" -flow_target vivado
set_part {xc7z020clg400-1}
create_clock -period 10 -name default    ;# 100 MHz

# ── C simulation ──────────────────────────────────────────────────────────────
# Run gen_test_data.py first to populate tb/benchmarks/ with .bmp test cases.
# The path is relative to the Vitis HLS solution working directory; adjust if
# your benchmarks live elsewhere.
csim_design -argv "tb/benchmarks"

# ── HLS synthesis ─────────────────────────────────────────────────────────────
csynth_design

# ── RTL co-simulation (optional) ─────────────────────────────────────────────
# Requires a licensed RTL simulator (Xcelium, Questa, VCS, or XSim).
# cosim_design -rtl verilog -tool xsim

# ── Export as Vivado IP ───────────────────────────────────────────────────────
export_design -format ip_catalog -output ncc_ip

exit
