#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// Compile-time dimension limits
//
// These drive BRAM allocation and loop-unroll budgets at synthesis time.
// Increase MAX_IMG_* for larger scenes; increase MAX_TMPL_* for larger
// templates (each doubling roughly doubles DSP/BRAM usage for the kernel).
// ─────────────────────────────────────────────────────────────────────────────
static constexpr int MAX_IMG_ROWS  = 1080;
static constexpr int MAX_IMG_COLS  = 1920;
static constexpr int MAX_TMPL_ROWS = 32;
static constexpr int MAX_TMPL_COLS = 32;
static constexpr int MAX_TMPL_SIZE = MAX_TMPL_ROWS * MAX_TMPL_COLS;  // 1024

// float maps to the IEEE-754 32-bit floating-point IP core in Xilinx fabric.
// Swap for ap_fixed<W,I> from <ap_fixed.h> if fixed-point is preferred.
using pixel_t = float;

// ─────────────────────────────────────────────────────────────────────────────
// ncc_kernel – top-level HLS function
//
// Scans `image` for the best match of `templ` using Normalized
// Cross-Correlation and returns the top-left position and NCC score.
//
// Arguments
//   image      – flat row-major scene,  img_rows  × img_cols  elements
//   templ      – flat row-major template, tmpl_rows × tmpl_cols elements
//   img_rows/cols   – runtime dimensions of the scene
//   tmpl_rows/cols  – runtime dimensions of the template
//   best_x/y   – top-left column/row of the highest-scoring window
//   best_score – NCC value at that window, in [−1, 1]
// ─────────────────────────────────────────────────────────────────────────────
void ncc_kernel(
    const pixel_t* image,
    int            img_rows,
    int            img_cols,
    const pixel_t* templ,
    int            tmpl_rows,
    int            tmpl_cols,
    int*           best_x,
    int*           best_y,
    float*         best_score
);
