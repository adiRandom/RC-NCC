# SPDX-License-Identifier: MIT
# Copyright (c) 2026 ARH Laboratory
# Author: Alexandru Ulmamei <alexandru.ulmamei@upb.ro>

set project_name "ncc_hls"
set solution_name "sol1"
set part_name "xc7z020clg400-1"
set clock_period_ns 10

set stage "all"
foreach arg $argv {
  if { $arg eq "csim" || $arg eq "csynth" || $arg eq "export" || $arg eq "all" } {
    set stage $arg
    break
  }
}

open_project -reset "${project_name}"
set_top ncc_kernel

add_files -cflags "-Iincludes" src/ncc_kernel.cpp
add_files includes/ncc_kernel.hpp

add_files -tb -cflags "-Iincludes" tb/ncc_tb.cpp
add_files -tb includes/image.hpp
add_files -tb includes/stb_image.h
add_files -tb includes/ncc.hpp
add_files -tb includes/ncc_kernel.hpp
add_files -tb -cflags "-Iincludes" src/image.cpp

open_solution -reset "${solution_name}"
set_part ${part_name}
create_clock -period ${clock_period_ns} -name default

if { $stage eq "csim" } {
  csim_design
} elseif { $stage eq "csynth" } {
  csynth_design
} elseif { $stage eq "export" } {
  csynth_design
  config_export -version 1.0.0
  export_design -format ip_catalog -output build/export
} elseif { $stage eq "all" } {
  csim_design
  csynth_design
  config_export -version 1.0.0
  export_design -format ip_catalog -output build/export
} else {
  puts "ERROR: Unknown stage '${stage}'. Use one of: csim, csynth, export, all"
  puts "INFO: argv was: $argv"
  exit 1
}

exit