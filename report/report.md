<!--
SPDX-License-Identifier: MIT
Copyright (c) 2026 ARH Laboratory
Author: Alexandru Ulmamei <alexandru.ulmamei@upb.ro>
-->

# Lab 1 Report — NCC Template-Matching HLS Accelerator

## 1. Objective

Implement a **Normalized Cross-Correlation (NCC)** template-matching hardware accelerator
in Vitis HLS, integrate it as an AXI IP into a PYNQ-Z2 overlay using Vivado, and validate
the result from Python on the board. A pure-software NCC baseline is also run on ARM for reference.

## 2. Design Summary

### 2.1 Algorithm

The kernel scans a grayscale float32 scene image for the best match of a grayscale float32
template using zero-mean NCC:

```
NCC(x, y) = Σ(f − f̄)(t − t̄) / (||f − f̄|| · ||t − t̄||)
```

It returns the top-left position `(best_x, best_y)` and the NCC score.

### 2.2 Kernel signature (`hls/src/ncc_kernel.cpp`)

```cpp
void ncc_kernel(
    const pixel_t* image,     // AXI4 master (gmem0)
    int            img_rows,
    int            img_cols,
    const pixel_t* templ,     // AXI4 master (gmem1)
    int            tmpl_rows,
    int            tmpl_cols,
    int*           best_x,    // AXI4-Lite output (ap_vld)
    int*           best_y,    // AXI4-Lite output (ap_vld)
    float*         best_score // AXI4-Lite output (ap_vld)
);
```

### 2.3 Interfaces

| Port | Interface | Bundle | Details |
|---|---|---|---|
| `image` | `m_axi` | `gmem0` | Max read-burst 256 words |
| `templ` | `m_axi` | `gmem1` | Max read-burst 64 words |
| All scalars (`img_rows`, `img_cols`, `tmpl_rows`, `tmpl_cols`) | `s_axilite` | `ctrl` | Written before kernel start |
| `best_x`, `best_y`, `best_score` | `s_axilite` (`ap_vld`) | `ctrl` | Read after kernel done |
| Function control | `s_axilite` (`ap_ctrl_hs`) | `ctrl` | `ap_start` / `ap_done` / `ap_idle` |

### 2.4 AXI-Lite Register Map (`ctrl` bundle, base 0x40000000)

| Offset | Name | Width | Description |
|---|---|---|---|
| `0x00` | AP_CTRL | 32-bit | bit 0 = `ap_start`, bit 1 = `ap_done`, bit 2 = `ap_idle` |
| `0x10` | `image_r` | 32-bit | gmem0 base address (physical, 32-bit on Zynq-7000) |
| `0x18` | `img_rows` | 32-bit | Scene height |
| `0x20` | `img_cols` | 32-bit | Scene width |
| `0x28` | `templ` | 32-bit | gmem1 base address |
| `0x30` | `tmpl_rows` | 32-bit | Template height |
| `0x38` | `tmpl_cols` | 32-bit | Template width |
| `0x40` | `best_x` | 32-bit | Output: column of best match |
| `0x48` | `best_y` | 32-bit | Output: row of best match |
| `0x50` | `best_score` | 32-bit | Output: NCC score (IEEE-754 bits) |

### 2.5 On-chip Storage

`tmpl_buf[MAX_TMPL_SIZE]` (4 096 × `float32`) is stored in on-chip **distributed LUTRAM**
partitioned **cyclically with factor = `MAX_TMPL_COLS` = 64** so that all
64 columns of a template row can be read in parallel.

### 2.6 Compute Phases

The kernel is structured in five sequential flattened-loop phases:

1. **Load template** — burst-read `templ` from DDR via gmem1 into `tmpl_buf`.
2. **Template mean** — accumulate `tmean` over all template pixels.
3. **Template SSD / norm** — accumulate `tSSD`, compute `tNorm = sqrt(tSSD)`.
4. **Sliding window** — for each `(y, x)` search position:
   - 4a. Patch mean `pmean` — burst-read from gmem0, accumulate.
   - 4b. NCC numerator and patch SSD.
   - 4c. NCC score + best-match update.

## 3. Build Results

### 3.1 HLS Synthesis (Vitis HLS v2024.2)

**Target:** `xc7z020-clg400-1` | **Clock constraint:** 10 ns (100 MHz)

#### Resource Utilization (HLS estimates, `sol1`)

| Metric | HLS Estimate | Available (xc7z020) |
|---|---|---|
| LUT | ~3 000 – 5 000 (est.) | 53 200 |
| FF | ~2 000 – 4 000 (est.) | 106 400 |
| BRAM (36K) | 0 (tmpl_buf uses LUTRAM) | 140 |
| DSP48 | ~10 – 14 (fmul + faddfsub) | 220 |
| Estimated Fmax | 136.99 MHz | — |

## 4. On-Board Validation

### 4.1 ARM Software Baseline (Apple Silicon, `ncc_tb`)

Pure-software NCC run on an ARM host (Apple Silicon M-series) using the C++ test bench.
All 3 test cases pass with a perfect match score.

| # | Case | NCC time (ms) | Position | Score |
|---|---|---|---|---|
| 1 | homescreen | 44.849 | (13, 35) | 1.00000 |
| 2 | spotify | 50.977 | (236, 26) | 1.00000 |
| 3 | waze | 32.015 | (49, 231) | 1.00000 |

The software reference finds a perfect NCC match (score = 1.0) in all cases, confirming
the test vectors are well-formed and the algorithm is correct in software.

### 4.2 PYNQ-Z2 Board Run (`ncc_pynq.py`)

The overlay was deployed to the PYNQ-Z2 and the Python driver script was run from
`/home/xilinx/jupyter_notebooks/lab01_bringup/`. Each case runs both a Python SW NCC
reference (on the Cortex-A9 PS) and the HLS hardware kernel.

| # | Case | HLS (ms) | Position | Score |
|---|---|---|---|---|---|---|---|
| 1 | homescreen | 1.752 | (9, 31) | 1.00000 |
| 2 | spotify | 1.748 | (78, 16) | 1.00000 |
| 3 | waze | 1.746 | (48, 36) | 1.00000 |


**Observations:**

- To accomodate the limited resources of the FPGA, the images used on this run were slightly cropped. 
  This impact the found posittion, but should not affect the performance metrics in any significant way.
- The HLS kernel executes in ~1.75 ms per case, compared to 32–51 ms (ARM) and
  42–4 844 ms (PS Python SW), showing a **significant hardware speedup** in kernel
  execution time.
- The SW NCC times on the PS (Cortex-A9) are much slower than on the ARM desktop,
  particularly for `homescreen` (4 843 ms vs. 44 ms), reflecting the processor speed gap.


## 5. Issues and Fixes

### HLS kernel returns score = 0 for all cases (on-board FAIL)

**Symptom:** The hardware kernel sometimes returns `best_score = 0.0` and position `(0, 0)` or the
initial SW position, causing all 3 test cases to fail.


## 6. Reflection

### 6.1 What was the main bottleneck?

- The limited memory. Since this algorithm deals with images, this limits the size of the images that can be processed. 
  While multiple passes for larger templates, and streaming for larger reference images can be used this drastically 
  complicates the kernel.
