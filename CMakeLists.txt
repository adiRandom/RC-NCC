cmake_minimum_required(VERSION 3.20)
project(ncc_template_matching LANGUAGES CXX)

# ── Language standard ─────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)          # -std=c++20, not -std=gnu++20

# ── IDE type-checker support (clangd, IntelliSense, …) ──────────────────────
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

# ── Executable ────────────────────────────────────────────────────────────────
add_executable(ncc_matcher
    src/main.cpp
    src/image.cpp
    src/ncc.cpp
)

target_include_directories(ncc_matcher PRIVATE includes ${stb_SOURCE_DIR})

target_compile_options(ncc_matcher PRIVATE
    # GCC / Clang / AppleClang
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Release>:-O3 -DNDEBUG>
        $<$<CONFIG:Debug>:-g -fsanitize=address,undefined>
    >
    # MSVC
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4
        $<$<CONFIG:Release>:/O2>
    >
)

# Link the sanitizers in Debug (they need to be both compiled and linked).
target_link_options(ncc_matcher PRIVATE
    $<$<AND:$<CXX_COMPILER_ID:GNU,Clang,AppleClang>,$<CONFIG:Debug>>:
        -fsanitize=address,undefined
    >
)

# ── Summary ───────────────────────────────────────────────────────────────────
message(STATUS "Target     : ncc_matcher")
message(STATUS "Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ std    : C++${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler   : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
