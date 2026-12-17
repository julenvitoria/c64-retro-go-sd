#!/usr/bin/env python3
"""Draw the core's two launcher logos: port/assets/header.png and pad.png.

    python3 tools/make_logos.py [--preview out.png]

The launcher shows them in one colour: pack_core.py takes every DARK pixel
as the drawing (r + g + b < 384), so both are black on white -- the other
way round, the whole background would light up.

- header (138x17), the system's name in its tab: "COMMODORE 64" in a 7-row
  pixel font drawn here, each of its pixels 2x2, at the left as the other
  systems' names are;
- pad (32x22), the picture beside it: the C64 itself, the "breadbin" seen
  from above and in front -- the wedge of its case lit, the keys, the
  function keys and the space bar holes in it.

Both are drawn from the grids below (no image or font of anyone else's).
--preview writes both enlarged 6x, light on dark as the launcher shows
them. Needs Pillow.
"""
import argparse
import os
from PIL import Image

# 7 rows; '#' lit, '.' not
FONT = {
    "C": [".###", "#...", "#...", "#...", "#...", "#...", ".###"],
    "O": [".##.", "#..#", "#..#", "#..#", "#..#", "#..#", ".##."],
    "M": ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
    "D": ["###.", "#..#", "#..#", "#..#", "#..#", "#..#", "###."],
    "R": ["###.", "#..#", "#..#", "###.", "#.#.", "#..#", "#..#"],
    "E": ["####", "#...", "#...", "###.", "#...", "#...", "####"],
    "6": [".##.", "#...", "#...", "###.", "#..#", "#..#", ".##."],
    "4": ["..#.", ".##.", "#.#.", "#.#.", "####", "..#.", "..#."],
    " ": ["..", "..", "..", "..", "..", "..", ".."],
}

# The breadbin, 32 x 22, drawn: the case a wedge (its top edge narrower
# than its front), lit; the keys holes in it, four staggered rows of them,
# the space bar below and the four function keys in a column at the right
def breadbin_grid():
    w, h = 32, 22
    top, bottom = 3, 18                     # the case's rows
    g = [[False] * w for _ in range(h)]
    for y in range(top, bottom + 1):
        inset = round(3 * (bottom - y) / (bottom - top))
        for x in range(inset, w - inset):
            g[y][x] = True
    for row, y in enumerate((6, 8, 10, 12)):
        x0 = 5 + (row % 2)
        for x in range(x0, 25, 2):
            g[y][x] = False
    for x in range(9, 21):                  # the space bar
        g[14][x] = False
    for y in (6, 8, 10, 12):                # F1-F7
        g[y][27] = g[y][28] = False
    return g


def text_grid(text):
    rows = [""] * 7
    for i, ch in enumerate(text):
        g = FONT[ch]
        for r in range(7):
            rows[r] += g[r] + ("." if i + 1 < len(text) else "")
    return [[c == "#" for c in row] for row in rows]


def scaled(grid, s):
    h, w = len(grid), len(grid[0])
    return [[grid[y // s][x // s] for x in range(w * s)] for y in range(h * s)]


def draw(grid, size, left=None):
    im = Image.new("RGB", size, "white")
    h, w = len(grid), len(grid[0])
    ox = left if left is not None else (size[0] - w) // 2
    oy = (size[1] - h) // 2
    for y in range(h):
        for x in range(w):
            if grid[y][x]:
                im.putpixel((ox + x, oy + y), (0, 0, 0))
    return im


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--preview", help="both logos enlarged into this PNG")
    a = ap.parse_args()
    d = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "port", "assets")
    os.makedirs(d, exist_ok=True)
    header = draw(scaled(text_grid("COMMODORE 64"), 2), (138, 17), left=1)
    pad = draw(breadbin_grid(), (32, 22))
    header.save(os.path.join(d, "header.png"))
    pad.save(os.path.join(d, "pad.png"))
    print("written", d)
    if a.preview:
        k = 6
        out = Image.new("RGB", ((138 + 8 + 32) * k, 22 * k), (30, 30, 30))
        for im, x in ((header, 0), (pad, 146)):
            lit = Image.eval(im.convert("L"), lambda v: 255 - v).convert("RGB")
            out.paste(lit.resize((im.width * k, im.height * k), Image.NEAREST), (x * k, 0))
        out.save(a.preview)


if __name__ == "__main__":
    main()
