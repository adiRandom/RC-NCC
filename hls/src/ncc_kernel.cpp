#include "ncc_kernel.hpp"

#include <cmath>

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
) {
    // ── AXI interface directives ──────────────────────────────────────────────
    // image / templ: AXI4 master – burst reads from off-chip DDR/HBM.
    //   gmem0 and gmem1 use separate AXI ports to allow concurrent access.
    // Scalars / return value: AXI4-Lite slave register map (ctrl bundle).
#pragma HLS INTERFACE m_axi     port=image      bundle=gmem0  max_read_burst_length=256
#pragma HLS INTERFACE m_axi     port=templ      bundle=gmem1  max_read_burst_length=64
#pragma HLS INTERFACE s_axilite port=img_rows   bundle=ctrl
#pragma HLS INTERFACE s_axilite port=img_cols   bundle=ctrl
#pragma HLS INTERFACE s_axilite port=tmpl_rows  bundle=ctrl
#pragma HLS INTERFACE s_axilite port=tmpl_cols  bundle=ctrl
#pragma HLS INTERFACE s_axilite port=best_x     bundle=ctrl
#pragma HLS INTERFACE s_axilite port=best_y     bundle=ctrl
#pragma HLS INTERFACE s_axilite port=best_score bundle=ctrl
#pragma HLS INTERFACE s_axilite port=return     bundle=ctrl

    // ── On-chip BRAM for the template ────────────────────────────────────────
    // Fixed row stride (MAX_TMPL_COLS) so that the cyclic partition maps each
    // column tx to a dedicated memory bank, enabling a full-row parallel read.
    pixel_t tmpl_buf[MAX_TMPL_SIZE];
#pragma HLS ARRAY_PARTITION variable=tmpl_buf cyclic factor=MAX_TMPL_COLS dim=1

    // ── 1. Burst-load template from DDR into on-chip BRAM ────────────────────
    // Outer loop: rows of the template.
    // Inner loop: columns – pipelined, one AXI read per cycle from gmem1.
    load_tmpl_y: for (int ty = 0; ty < MAX_TMPL_ROWS; ++ty) {
        load_tmpl_x: for (int tx = 0; tx < MAX_TMPL_COLS; ++tx) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=MAX_TMPL_COLS max=MAX_TMPL_COLS
            const bool valid = (ty < tmpl_rows) && (tx < tmpl_cols);
            // Store with fixed stride; pad unused entries with 0.
            tmpl_buf[ty * MAX_TMPL_COLS + tx] = valid ? templ[ty * tmpl_cols + tx] : 0.0f;
        }
    }

    // ── 2. Pre-compute template mean and norm (constant for all windows) ─────
    const int   tmpl_n = tmpl_rows * tmpl_cols;
    const float invN   = 1.0f / static_cast<float>(tmpl_n);

    float tmean = 0.0f;
    tmean_y: for (int ty = 0; ty < MAX_TMPL_ROWS; ++ty) {
        tmean_x: for (int tx = 0; tx < MAX_TMPL_COLS; ++tx) {
#pragma HLS PIPELINE
#pragma HLS LOOP_TRIPCOUNT min=MAX_TMPL_COLS max=MAX_TMPL_COLS
            if (ty < tmpl_rows && tx < tmpl_cols)
                tmean += tmpl_buf[ty * MAX_TMPL_COLS + tx];
        }
    }
    tmean *= invN;

    float tSSD = 0.0f;
    tssd_y: for (int ty = 0; ty < MAX_TMPL_ROWS; ++ty) {
        tssd_x: for (int tx = 0; tx < MAX_TMPL_COLS; ++tx) {
#pragma HLS PIPELINE
#pragma HLS LOOP_TRIPCOUNT min=MAX_TMPL_COLS max=MAX_TMPL_COLS
            if (ty < tmpl_rows && tx < tmpl_cols) {
                const float d = tmpl_buf[ty * MAX_TMPL_COLS + tx] - tmean;
                tSSD += d * d;
            }
        }
    }
    const float tNorm = sqrtf(tSSD);

    // ── 3. Sliding window ─────────────────────────────────────────────────────
    const int searchH = img_rows - tmpl_rows + 1;
    const int searchW = img_cols - tmpl_cols + 1;

    float best_s = -2.0f;   // NCC ∈ [−1, 1]; −2 is safely below any valid score
    int   bx = 0, by = 0;

    search_y: for (int y = 0; y < searchH; ++y) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=MAX_IMG_ROWS avg=256
        search_x: for (int x = 0; x < searchW; ++x) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=MAX_IMG_COLS avg=256

            // ── 3a. Patch mean ────────────────────────────────────────────────
            // Two separate passes keep the data-path simple and let the tool
            // pipeline each pass independently.
            float pmean = 0.0f;
            pmean_y: for (int ty = 0; ty < MAX_TMPL_ROWS; ++ty) {
                pmean_x: for (int tx = 0; tx < MAX_TMPL_COLS; ++tx) {
#pragma HLS PIPELINE
#pragma HLS LOOP_TRIPCOUNT min=MAX_TMPL_COLS max=MAX_TMPL_COLS
                    if (ty < tmpl_rows && tx < tmpl_cols)
                        pmean += image[(y + ty) * img_cols + (x + tx)];
                }
            }
            pmean *= invN;

            // ── 3b. NCC numerator  Σ(f−f̄)(t−t̄)  and patch variance Σ(f−f̄)² ──
            float numerator = 0.0f;
            float pSSD      = 0.0f;
            ncc_y: for (int ty = 0; ty < MAX_TMPL_ROWS; ++ty) {
                ncc_x: for (int tx = 0; tx < MAX_TMPL_COLS; ++tx) {
#pragma HLS PIPELINE
#pragma HLS LOOP_TRIPCOUNT min=MAX_TMPL_COLS max=MAX_TMPL_COLS
                    if (ty < tmpl_rows && tx < tmpl_cols) {
                        const float fd = image[(y + ty) * img_cols + (x + tx)] - pmean;
                        const float td = tmpl_buf[ty * MAX_TMPL_COLS + tx] - tmean;
                        numerator += fd * td;
                        pSSD      += fd * fd;
                    }
                }
            }

            // ── 3c. NCC score and best-match update ───────────────────────────
            const float denom = sqrtf(pSSD) * tNorm;
            const float ncc   = (denom > 1e-10f) ? (numerator / denom) : 0.0f;

            if (ncc > best_s) {
                best_s = ncc;
                bx     = x;
                by     = y;
            }
        }
    }

    *best_x     = bx;
    *best_y     = by;
    *best_score = best_s;
}
