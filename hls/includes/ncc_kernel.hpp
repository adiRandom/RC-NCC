#pragma once

static constexpr int MAX_IMG_ROWS  = 256;
static constexpr int MAX_IMG_COLS  = 256;
static constexpr int MAX_TMPL_ROWS =  64;
static constexpr int MAX_TMPL_COLS =  64;
static constexpr int MAX_TMPL_SIZE = MAX_TMPL_ROWS * MAX_TMPL_COLS;

using pixel_t = float;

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
