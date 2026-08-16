#pragma once

// xc7z020 has ~17 400 LUT-RAM sites and 53 200 LUTs total.
// tmpl_buf uses cyclic-partitioned distributed RAM:
//   banks = MAX_TMPL_COLS, depth = MAX_TMPL_ROWS, width = 32 b
//   RAMS64E needed ≈ MAX_TMPL_COLS * MAX_TMPL_ROWS * 32 / 64
//                  = 64 * 64 * 32 / 64 = 2 048  (well within 17 400)
// Image is streamed from DDR via m_axi, so MAX_IMG_* is free.
static constexpr int MAX_IMG_ROWS  = 256;
static constexpr int MAX_IMG_COLS  = 256;
static constexpr int MAX_TMPL_ROWS =  64;
static constexpr int MAX_TMPL_COLS =  64;
static constexpr int MAX_TMPL_SIZE = MAX_TMPL_ROWS * MAX_TMPL_COLS;  // 4 096 floats 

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
