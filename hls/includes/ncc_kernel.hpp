#pragma once

static constexpr int MAX_IMG_ROWS  = 512;
static constexpr int MAX_IMG_COLS  = 512;
static constexpr int MAX_TMPL_ROWS = 512;
static constexpr int MAX_TMPL_COLS = 512;
static constexpr int MAX_TMPL_SIZE = MAX_TMPL_ROWS * MAX_TMPL_COLS; 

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
