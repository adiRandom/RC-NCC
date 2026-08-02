cmake_minimum_required(VERSION 3.20)
project(ncc_hls_sim LANGUAGES CXX)

# ── Language standard ─────────────────────────────────────────────────────────
# C++17: Vitis HLS supports up to C++14/17 depending on version; C++17 is safe.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── IDE type-checker support ──────────────────────────────────────────────────
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── Dependencies ────────────────────────────────────────────────────────────────
include(FetchContent)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(stb)

# ── Default build type ────────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ── SW simulation executable ──────────────────────────────────────────────────
# Compiles the HLS kernel as plain C++ so the testbench can be run and
# debugged without needing Vitis HLS.  The #pragma HLS directives are
# silently ignored by a standard compiler.
add_executable(ncc_sim
    tb/ncc_tb.cpp        # testbench (uses full stdlib)
    hls/ncc_kernel.cpp   # kernel under test
    src/image.cpp        # image loader (host-side)
    src/ncc.cpp          # software reference NCC
)

target_include_directories(ncc_sim PRIVATE
    includes             # image.hpp, ncc.hpp
    hls                  # ncc_kernel.hpp
    ${stb_SOURCE_DIR}    # stb_image.h
)

target_compile_options(ncc_sim PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:
        -Wall -Wextra
        -Wno-unknown-pragmas    # HLS pragmas are intentionally ignored in SW sim
        -Wno-unused-label       # named loop labels are required by the HLS tool
        $<$<CONFIG:Release>:-O3 -DNDEBUG>
        $<$<CONFIG:Debug>:-g -fsanitize=address,undefined>
    >
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4
        $<$<CONFIG:Release>:/O2>
    >
)

target_link_options(ncc_sim PRIVATE
    $<$<AND:$<CXX_COMPILER_ID:GNU,Clang,AppleClang>,$<CONFIG:Debug>>:
        -fsanitize=address,undefined
    >
)

# ── Summary ───────────────────────────────────────────────────────────────────
message(STATUS "[ncc_hls_sim] Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "[ncc_hls_sim] C++ std    : C++${CMAKE_CXX_STANDARD}")
message(STATUS "[ncc_hls_sim] Compiler   : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
