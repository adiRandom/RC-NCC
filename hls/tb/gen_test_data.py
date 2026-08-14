#!/usr/bin/env python3
"""
Generate synthetic NCC benchmark test cases as 24-bit BMP files.

Usage:
    python3 gen_test_data.py [output_dir]

Output directory defaults to 'tb/benchmarks' (relative to the script location).
Each generated case contains:
    <case_dir>/source.bmp    – scene image with the template planted at a known position
    <case_dir>/template.bmp  – the template patch

The template is a sinusoidal pattern so it has non-zero variance (required for
a meaningful NCC score). All cases are generated deterministically from a seed.
"""

import math
import os
import random
import struct
import sys


def write_bmp24(pixels_gray: list[list[int]], path: str) -> None:
    """Write a grayscale image as a 24-bit BMP (R=G=B, top-down scanlines)."""
    h, w = len(pixels_gray), len(pixels_gray[0])
    row_stride = ((w * 3 + 3) // 4) * 4        # pad each row to 4-byte boundary
    pixel_offset = 14 + 40                       # file header + DIB header
    file_size = pixel_offset + row_stride * h

    with open(path, "wb") as f:
        # ── BMP file header (14 bytes) ────────────────────────────────────────
        f.write(b"BM")
        f.write(struct.pack("<I", file_size))
        f.write(struct.pack("<HH", 0, 0))        # reserved
        f.write(struct.pack("<I", pixel_offset))

        # ── BITMAPINFOHEADER (40 bytes) ───────────────────────────────────────
        f.write(struct.pack("<IiiHHIIiiII",
            40,     # header size
            w,
            -h,     # negative height = top-down scanlines
            1,      # color planes
            24,     # bits per pixel
            0,      # compression (none)
            0,      # image size (0 = auto)
            0, 0,   # X/Y pixels per meter
            0, 0,   # colors used / important
        ))

        # ── Pixel data ────────────────────────────────────────────────────────
        padding = b"\x00" * (row_stride - w * 3)
        for row in pixels_gray:
            f.write(b"".join(bytes([v, v, v]) for v in row))
            f.write(padding)


def make_case(
    out_dir: str,
    img_w: int, img_h: int,
    tmpl_w: int, tmpl_h: int,
    ox: int, oy: int,
    seed: int,
) -> None:
    """Create one benchmark case (source.bmp + template.bmp) in out_dir."""
    os.makedirs(out_dir, exist_ok=True)
    rng = random.Random(seed)

    # Template: 2-D sinusoidal pattern → guaranteed non-zero variance
    templ = [
        [int(127 + 100 * math.sin(tx * 0.7) * math.cos(ty * 0.7))
         for tx in range(tmpl_w)]
        for ty in range(tmpl_h)
    ]

    # Scene: uniform random noise with the template stamped at (ox, oy)
    scene = [[rng.randint(40, 180) for _ in range(img_w)] for _ in range(img_h)]
    for ty in range(tmpl_h):
        for tx in range(tmpl_w):
            scene[oy + ty][ox + tx] = templ[ty][tx]

    write_bmp24(scene,  os.path.join(out_dir, "source.bmp"))
    write_bmp24(templ,  os.path.join(out_dir, "template.bmp"))

    name = os.path.basename(out_dir)
    print(f"  {name:<12}  scene {img_w}x{img_h}  "
          f"template {tmpl_w}x{tmpl_h}  planted at ({ox},{oy})")


if __name__ == "__main__":
    script_dir = os.path.dirname(os.path.abspath(__file__))
    default_out = os.path.join(script_dir, "benchmarks")
    out_root = sys.argv[1] if len(sys.argv) > 1 else default_out

    print(f"Generating benchmark cases in '{out_root}' ...\n")

    # (out_dir,  img_w, img_h, tmpl_w, tmpl_h,  ox,  oy, seed)
    cases = [
        ("case_01",  320,  240,  16, 16,   80,  60,  1),
        ("case_02",  640,  480,  32, 32,  200, 150,  2),
        ("case_03",  800,  600,  24, 24,  400, 300,  3),
        ("case_04", 1024,  768,  20, 20,  512, 384,  4),
        ("case_05",  160,  120,   8,  8,   50,  40,  5),
    ]

    for (name, *params) in cases:
        make_case(os.path.join(out_root, name), *params)

    print(f"\nDone. Run benchmark with:\n"
          f"  ./build/ncc_sim '{out_root}'")
