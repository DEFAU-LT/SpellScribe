"""The Mage's notes and the Mage Script Codex, drawn.

A note is made of parts, put together in the game (SpellScribe engine/LoreNotes, DBF picture layers):
  - a text page: the scribbler's notes laid out around an empty box (five layouts, each in two shapes:
    a note read on its own, 1000 x 1130; a book's page it is laid on when browsed, 1000 x 1580);
  - a figure set into that box: a circle of letter nodes (1000 x 1000), its spots in its own pixels;
  - the letters, written in by the game into the figure's spots.
The codex is one sheet per shape: every Mage Script glyph with an empty spot beside it for its letter.

python designs.py <textures folder> [--table core/LoreDesigns.inc] [--codex core/CodexKey.inc] [--preview folder]
"""
import math
import random
import sys
from pathlib import Path

import cairocffi as cairo
import cv2
import numpy as np

import art
import glyphs as G
from art import Drawing, INDIGO, SEPIA, INKBROWN, W, preview

FIGURE = 1000  # the figures' canvas (square)


def node(d, sep, x, y, r, rings=((0, 4.2), (-9, 1.6))):
    for dr, w in rings:
        d.circle(sep, x, y, r + dr, w)


# ---------------------------------------------------------------------- figures (letters: spots)
def triad(d):
    """Three letters: a transmutation circle (hexagram, three nodes)."""
    ink, sep = d.ctx(INDIGO), d.ctx(SEPIA)
    cx, cy, R = 500, 500, 420
    d.circle(ink, cx, cy, R + 34, 2.6, [9, 7])
    d.circle(ink, cx, cy, R + 18, 3.8)
    d.circle(ink, cx, cy, R, 2.4)
    d.ticks(ink, cx, cy, R, R + 18, 120, 1.5)
    d.circle(ink, cx, cy, R - 48, 2.4)
    d.rune_band(ink, cx, cy, R - 24, 28)
    r = R - 48
    hexagon = d.ring_pts(cx, cy, r, 6)
    d.poly(ink, hexagon, 3.6)
    d.poly(ink, hexagon[0::2], 3.0)
    d.poly(ink, hexagon[1::2], 3.0)
    for i in (1, 3, 5):
        vx, vy = hexagon[i]
        a = math.atan2(cy - vy, cx - vx)
        for k, rr in enumerate((96, 109, 122)):
            d.arc(ink, vx, vy, rr, a - 0.72, a + 0.72, 2.6 if k != 1 else 1.5, [7, 5] if k == 1 else None)
    for vx, vy in hexagon:
        d.dot(ink, vx, vy, 7)
    for p in d.ring_pts(cx, cy, r / math.sqrt(3), 6, -math.pi / 2 + math.pi / 6):
        d.circle(ink, p[0], p[1], 9, 1.8)
    rn = r * 0.62
    d.circle(sep, cx, cy, rn, 2.6, [10, 7])
    d.circle(sep, cx, cy, rn - 14, 1.8, [4, 6])
    for rr, w in ((114, 4.0), (101, 2.2), (88, 3.2), (59, 1.8)):
        d.circle(sep, cx, cy, rr, w)
    for p in d.ring_pts(cx, cy, 88, 6, -math.pi / 2):
        d.line(sep, (cx, cy), p, 2.4)
    inner = d.ring_pts(cx, cy, 59, 6)
    d.poly(sep, inner[0::2], 1.8)
    d.poly(sep, inner[1::2], 1.8)
    nodes = d.ring_pts(cx, cy, rn, 3)
    for i, (nx, ny) in enumerate(nodes):
        d.line(sep, (nx, ny), nodes[(i + 1) % 3], 2.2)
        d.line(sep, (nx, ny), (cx, cy), 1.6, [6, 6])
    for nx, ny in nodes:
        a = math.atan2(ny - cy, nx - cx)
        lx, ly = nx + 106 * math.cos(a), ny + 106 * math.sin(a)
        d.clear_disc(nx, ny, 68)
        d.clear_disc(lx, ly, 32)
        node(d, sep, nx, ny, 68)
        d.circle(sep, lx, ly, 32, 2.4)
        d.spot(d.glyph_spot(nx, ny, 90), d.latin_spot(lx, ly, 38))


def seal(d):
    """Eight letters: two squares crossed into an eight-point seal, an octagon of cells, lines out to the names."""
    ink, sep = d.ctx(INDIGO), d.ctx(SEPIA)
    cx, cy = 500, 500
    S = 292
    for rot in (0, math.pi / 4):
        d.poly(sep, d.ring_pts(cx, cy, S * math.sqrt(2), 4, rot + math.pi / 4), 5.4)
        d.poly(sep, d.ring_pts(cx, cy, S * math.sqrt(2) - 16, 4, rot + math.pi / 4), 2.0)
    ro, ri = 236, 120
    d.poly(sep, d.ring_pts(cx, cy, ro, 8, -math.pi / 2 + math.pi / 8), 3.8)
    d.poly(sep, d.ring_pts(cx, cy, ro - 12, 8, -math.pi / 2 + math.pi / 8), 1.6)
    d.poly(sep, d.ring_pts(cx, cy, ri, 8, -math.pi / 2 + math.pi / 8), 3.8)
    for k in range(8):
        ang = -math.pi / 2 + math.pi / 8 + k * math.pi / 4
        d.line(sep, (cx + ri * math.cos(ang), cy + ri * math.sin(ang)), (cx + (ro - 12) * math.cos(ang), cy + (ro - 12) * math.sin(ang)), 2.6)
    for rr, w in ((92, 2.6), (79, 1.6), (42, 2.8)):
        d.circle(ink, cx, cy, rr, w)
    d.ticks(ink, cx, cy, 42, 79, 16, 1.8)
    d.circle(ink, cx, cy, 448, 1.8, [3, 9])
    d.circle(ink, cx, cy, 464, 2.8)
    d.ticks(ink, cx, cy, 464, 476, 64, 1.6)
    names = d.ring_pts(cx, cy, 410, 8, -math.pi / 2)
    cells = d.ring_pts(cx, cy, (ro + ri) / 2 - 3, 8, -math.pi / 2)
    for (gx, gy), (lx, ly) in zip(cells, names):
        a = math.atan2(gy - cy, gx - cx)
        d.line(ink, (cx + 300 * math.cos(a), cy + 300 * math.sin(a)), (lx - 40 * math.cos(a), ly - 40 * math.sin(a)), 1.6, [5, 6])
        d.clear_disc(lx, ly, 36)
        d.circle(ink, lx, ly, 36, 2.6)
        d.circle(ink, lx, ly, 29, 1.2, [3, 4])
        d.spot(d.glyph_spot(gx, gy, 66), d.latin_spot(lx, ly, 38))


def monad(d):
    """One letter, large: the glyph in its own ring, orbits round it, its name below."""
    ink, sep = d.ctx(INDIGO), d.ctx(SEPIA)
    cx, cy = 500, 440
    d.circle(ink, cx, cy, 425, 2.2, [9, 7])
    d.rune_band(ink, cx, cy, 402, 25)
    d.circle(ink, cx, cy, 380, 3.4)
    for rr, shift, w in ((335, -14, 2.0), (290, 8, 1.6)):
        d.circle(ink, cx, cy + shift, rr, w, [10, 7] if rr == 335 else None)
    for a, rr in ((0.5, 335), (2.3, 290), (3.9, 335), (5.3, 290)):
        px, py = cx + rr * math.cos(a), cy + rr * math.sin(a)
        d.clear_disc(px, py, 16)
        d.dot(sep, px, py, 9)
        d.circle(sep, px, py, 16, 1.6)
    d.clear_disc(cx, cy, 232)
    d.circle(sep, cx, cy, 222, 1.6, [4, 6])
    d.arc(sep, cx, cy, 240, math.pi * 0.8, math.pi * 2.2, 3.6)
    d.ticks(sep, cx, cy, 240, 254, 60, 1.4)
    lx, ly = cx, cy + 470
    d.line(ink, (cx, cy + 256), (lx, ly - 60), 1.8, [6, 5])
    d.clear_disc(lx, ly, 52)
    d.circle(sep, lx, ly, 52, 4.0)
    d.circle(sep, lx, ly, 43, 1.4)
    d.spot(d.glyph_spot(cx, cy, 320), d.latin_spot(lx, ly, 64))


def pentacle(d):
    """Five letters: a pentagram in a double ring, a node on each point, names outside."""
    ink, sep = d.ctx(INDIGO), d.ctx(SEPIA)
    cx, cy, R = 500, 510, 300
    d.circle(ink, cx, cy, R + 120, 2.2, [8, 8])
    d.circle(ink, cx, cy, R + 104, 3.6)
    d.circle(ink, cx, cy, R + 60, 1.8)
    d.rune_band(ink, cx, cy, R + 82, 25)
    d.circle(ink, cx, cy, R, 3.4)
    pts = d.ring_pts(cx, cy, R, 5)
    d.poly(ink, [pts[i * 2 % 5] for i in range(5)], 3.4)
    d.poly(sep, d.ring_pts(cx, cy, R * 0.382, 5, math.pi / 2), 2.6)
    d.circle(sep, cx, cy, R * 0.30, 2.2, [5, 5])
    d.circle(sep, cx, cy, 46, 3.4)
    d.circle(sep, cx, cy, 34, 1.4)
    for p in d.ring_pts(cx, cy, 34, 10):
        d.line(sep, (cx, cy), p, 1.4)
    for px, py in pts:
        a = math.atan2(py - cy, px - cx)
        lx, ly = cx + (R + 150) * math.cos(a), cy + (R + 150) * math.sin(a)
        d.clear_disc(px, py, 64)
        node(d, sep, px, py, 64)
        d.arc(ink, px, py, 78, a - 1.1, a + 1.1, 1.8, [5, 5])
        d.clear_disc(lx, ly, 33)
        d.circle(ink, lx, ly, 33, 2.8)
        d.spot(d.glyph_spot(px, py, 80), d.latin_spot(lx, ly, 38))


def vesica(d):
    """Two letters: two circles overlapping (a vesica), each holding a glyph, the lens between them inscribed."""
    ink, sep = d.ctx(INDIGO), d.ctx(SEPIA)
    cx, cy, r, off = 500, 450, 255, 165
    c1, c2 = (cx - off, cy), (cx + off, cy)
    for (x, y) in (c1, c2):
        d.circle(ink, x, y, r, 3.6)
        d.circle(ink, x, y, r - 14, 1.6, [6, 5])
    d.circle(ink, cx, cy + 30, 455, 2.6)
    d.circle(ink, cx, cy + 30, 470, 1.6, [4, 6])
    d.rune_band(ink, cx, cy + 30, 434, 24)
    h = math.sqrt(r * r - off * off)
    top, bot = (cx, cy - h), (cx, cy + h)
    d.poly(sep, [top, c2, bot, c1], 2.6)
    d.line(sep, top, bot, 1.8, [6, 5])
    for rr, w in ((44, 3.4), (30, 1.6), (12, 2.6)):
        d.circle(sep, cx, cy, rr, w)
    for (x, y), side in ((c1, -1), (c2, 1)):
        gx = x + side * 72
        lx, ly = gx, cy + 310
        d.clear_disc(gx, y, 84)
        node(d, sep, gx, y, 84)
        d.line(ink, (gx, y + 94), (lx, ly - 36), 1.6, [5, 5])
        d.clear_disc(lx, ly, 36)
        d.circle(ink, lx, ly, 36, 2.8)
        d.spot(d.glyph_spot(gx, y, 108), d.latin_spot(lx, ly, 40))


# name: (draw, seed, smallest box it may be set into, in a note's pixels: the seal's letters need room).
# The order is kept: saved notes record a figure by its place in this list.
FIGURES = {
    "Triad": (triad, 11, 700),
    "Seal": (seal, 23, 800),
    "Monad": (monad, 37, 600),
    "Pentacle": (pentacle, 53, 700),
    "Vesica": (vesica, 71, 600),
}


# ---------------------------------------------------------------------- text pages (a box for the figure)
def arrow(d, c, p, q, w=1.8):
    d.line(c, p, q, w)
    a = math.atan2(q[1] - p[1], q[0] - p[0])
    for s in (-0.5, 0.5):
        d.line(c, q, (q[0] - 22 * math.cos(a + s), q[1] - 22 * math.sin(a + s)), w)


def rotated_block(d, c, x, y, w, lines, angle, size=23):
    c.save()
    c.translate(x, y)
    c.rotate(angle)
    d.scribble_block(c, 0, 0, w, lines, size, gap=1.4, indent=False)
    c.restore()


def lines_fit(top, bottom, size=25, gap=1.4):
    return max(0, int((bottom - top) // (size * gap)))


def bands(d, page):
    """Notes above and below a wide box."""
    txt = d.ctx(INKBROWN)
    H = art.H
    size = 880
    y = 150 if not page else (H - size) // 2
    d.scribble_block(txt, 80, 52, 840, lines_fit(52, y - 20), 25, gap=1.4)
    d.line(txt, (330, y - 12), (670, y - 14), 2.0)
    d.scribble_block(txt, 80, y + size + 30, 840, lines_fit(y + size + 30, H - 40), 25, gap=1.4)
    return (60, y, size)


def margin(d, page):
    """A scholar's margin: a narrow column down the left, the box beside it, a wide paragraph under."""
    txt = d.ctx(INKBROWN)
    H = art.H
    size = 680
    x, y = 300, 60 if not page else 120
    d.scribble_block(txt, 50, 70, 225, lines_fit(70, y + size, 22, 1.45), 22, gap=1.45, indent=False)
    d.line(txt, (282, 50), (282, y + size + 10), 1.6, [8, 6])
    d.scribble_block(txt, 60, y + size + 60, 880, lines_fit(y + size + 60, H - 40, 24), 24, gap=1.4)
    d.circle(txt, 168, y + size + 28, 10, 1.4)  # a reader's mark
    return (x, y, size)


def ledger(d, page):
    """A heading, two columns ruled apart, the box below."""
    txt = d.ctx(INKBROWN)
    H = art.H
    d.scribble_block(txt, 250, 70, 500, 1, 40, gap=1.4, indent=False)  # the heading, large, underlined twice
    d.line(txt, (220, 92), (780, 90), 2.6)
    d.line(txt, (260, 102), (740, 101), 1.4)
    size = 760 if not page else 840
    y = H - size - 30
    col_bottom = y - 30
    d.scribble_block(txt, 60, 140, 400, lines_fit(140, col_bottom, 22), 22, gap=1.4)
    d.scribble_block(txt, 540, 140, 400, lines_fit(140, col_bottom, 22), 22, gap=1.4)
    d.line(txt, (500, 130), (500, col_bottom), 1.6)
    return ((W - size) // 2, y, size)


def corner(d, page):
    """The box in the top corner, a column beside it, a long paragraph under both."""
    txt = d.ctx(INKBROWN)
    H = art.H
    size = 720
    x, y = 24, 24
    d.scribble_block(txt, 765, 60, 200, lines_fit(60, y + size - 10, 22), 22, gap=1.4, indent=False)
    d.line(txt, (60, y + size + 22), (940, y + size + 20), 1.6, [12, 8])
    d.scribble_block(txt, 60, y + size + 70, 880, lines_fit(y + size + 70, H - 40, 24), 24, gap=1.4)
    return (x, y, size)


def marginalia(d, page):
    """The box large in the middle, notes squeezed into the corners at angles, arrows to the figure."""
    txt = d.ctx(INKBROWN)
    H = art.H
    size = 820 if not page else 880
    x, y = (W - size) // 2, (H - size) // 2
    top_space, bottom_space = y - 40, H - (y + size) - 40
    if top_space > 90:
        rotated_block(d, txt, 60, 50, 380, lines_fit(0, top_space, 23), -0.05)
        rotated_block(d, txt, 560, 70, 380, lines_fit(0, top_space - 20, 23), 0.04)
    else:
        rotated_block(d, txt, 30, 40, 260, 3, -0.08, 21)
        rotated_block(d, txt, 720, 50, 250, 3, 0.07, 21)
    if bottom_space > 90:
        rotated_block(d, txt, 70, y + size + 50, 860, lines_fit(0, bottom_space - 20, 23), 0.02)
    else:
        rotated_block(d, txt, 40, H - 140, 280, 3, 0.06, 21)
        rotated_block(d, txt, 690, H - 130, 280, 3, -0.06, 21)
    arrow(d, txt, (300, max(170, y - 20)), (x + size * 0.18, y + size * 0.16))
    arrow(d, txt, (760, min(H - 170, y + size + 20)), (x + size * 0.84, y + size * 0.86))
    return (x, y, size)


# The order is kept: saved notes record a text page by its place in this list.
TEXTS = {
    "Bands": (bands, 101),
    "Margin": (margin, 103),
    "Ledger": (ledger, 107),
    "Corner": (corner, 109),
    "Marginalia": (marginalia, 113),
}


# ---------------------------------------------------------------------- whole notes (drawn with their own text)
def orrery(d):
    """One letter, large: the glyph in a ringed circle, its name in a small seal beside it, and an orrery of
    nested circles below, the notes running round them. Drawn whole (not a figure in a text page's box)."""
    H = art.H
    dy = (H - art.NOTE_H) / 2  # the page layout: the drawing in the middle, more notes above and below
    extra = int(dy // 35)
    ink, sep, txt = d.ctx(INDIGO), d.ctx(SEPIA), d.ctx(INKBROWN)
    gx, gy = 235, 235 + (dy if dy else 0) * 0.35
    d.circle(sep, gx, gy, 175, 1.6, [4, 6])
    d.arc(sep, gx, gy, 192, math.pi * 0.75, math.pi * 2.15, 3.4)
    d.ticks(sep, gx, gy, 192, 205, 48, 1.4)
    lx, ly = 500, gy + 50
    d.clear_disc(lx, ly, 54)
    d.circle(sep, lx, ly, 54, 3.8)
    d.circle(sep, lx, ly, 44, 1.4)
    d.line(sep, (gx + 192, gy + 12), (lx - 54, ly - 8), 1.8, [6, 5])
    d.spot(d.glyph_spot(gx, gy, 265), d.latin_spot(lx, ly, 66))
    if dy:
        d.scribble_block(txt, 80, 40, 840, lines_fit(40, gy - 215, 25), 25, gap=1.4)
    d.scribble_block(txt, 590, gy - 165, 340, 8 + extra // 2, 25, gap=1.4, indent=False)
    ox, oy = 640, 760 + dy
    d.line(ink, (ox, 420 + dy), (ox, 1100 + dy), 1.8, [10, 6])
    d.line(ink, (330, oy), (975, oy), 1.8, [10, 6])
    d.circle(ink, ox, oy, 305, 3.6)
    d.circle(ink, ox, oy, 266, 2.2)
    d.rune_band(ink, ox, oy, 286, 23)
    for rr, shift in ((218, -40), (174, -5), (130, 10), (88, 30), (50, 40)):
        d.circle(ink, ox, oy + shift, rr, 2.6 if rr % 2 else 1.8)
    d.circle(ink, ox, oy + 40, 34, 2.6)
    d.circle(ink, ox, oy + 40, 14, 1.8)
    d.dot(ink, ox, oy + 40, 6)
    for a in (0.3, 1.9, 3.6, 5.0):
        px, py = ox + 218 * math.cos(a), oy - 40 + 218 * math.sin(a)
        d.dot(sep, px, py, 10)
        d.circle(sep, px, py, 17, 1.6)
    d.scribble_block(txt, 60, 500 + dy, 250, 15, 24, gap=1.4, indent=False)
    d.scribble_block(txt, 80, 1110 + dy, 840, lines_fit(1110 + dy, H - 40, 25), 25, gap=1.4)


# The order is kept: saved notes record a whole note by its place in this list.
WHOLES = {
    "Orrery": (orrery, 37),
}


# ---------------------------------------------------------------------- the codex: the original key, re-inked
CODEX_SOURCE = Path(__file__).with_name("codex_source")


def catmull(points, per=24):
    """A smooth line through points (Catmull-Rom), per samples between each two."""
    p = np.asarray(points, np.float64)
    p = np.vstack([p[0] * 2 - p[1], p, p[-1] * 2 - p[-2]])
    out = []
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = p[i - 1], p[i], p[i + 1], p[i + 2]
        for t in np.linspace(0, 1, per, endpoint=False):
            t2, t3 = t * t, t * t * t
            out.append(0.5 * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    out.append(p[-2])
    return np.array(out)


# The codex's layout, from the original key drawing (codex_source/MageScriptKey.png, 800 x 1280): where
# each glyph stands (searched for in its ink) beside its letter's spot (MageScriptKey.inc).
CODEX_BIG = {  # the glyphs drawn large in the spiral's squares, and the two at the top: search windows
    "U": (220, 150, 305, 258), "T": (418, 180, 522, 332), "V": (205, 280, 265, 350),
    "W": (275, 298, 316, 340), "S": (285, 550, 415, 768),
}
CODEX_Q = [(20, 8, 145, 128), (672, 8, 796, 128)]
# the serpent's middle line, tail (bottom left) to head (curled in, top left)
CODEX_SPIRAL = [(140, 912), (230, 900), (330, 872), (430, 820), (520, 740), (590, 640), (636, 525), (652, 405),
                (632, 285), (575, 180), (480, 108), (365, 80), (262, 96), (190, 150), (160, 228), (178, 302),
                (228, 348), (282, 350), (314, 318), (312, 284), (290, 270)]


# The golden rectangle the serpent coils in (the original's frame, made exact): the squares cut from it,
# largest first, each (x, y, side, corner the spiral turns round, its start angle, end angle).
def golden_squares(x, y, w, count=6):
    squares = []
    rx, ry, rw, rh = x, y, w, w * (1 + 5 ** 0.5) / 2
    for i in range(count):
        k = i % 4
        if k == 0:    # at the bottom of what is left; the arc round its top left corner
            sd = rw; sq = (rx, ry + rh - sd, sd); c = (rx, ry + rh - sd); a = (90, 0); rh -= sd
        elif k == 1:  # at the right; round its bottom left
            sd = rh; sq = (rx + rw - sd, ry, sd); c = (rx + rw - sd, ry + sd); a = (0, -90); rw -= sd
        elif k == 2:  # at the top; round its bottom right
            sd = rw; sq = (rx, ry, sd); c = (rx + sd, ry + sd); a = (-90, -180); ry += sd; rh -= sd
        else:         # at the left; round its top right
            sd = rh; sq = (rx, ry, sd); c = (rx + sd, ry); a = (180, 90); rx += sd; rw -= sd
        squares.append((*sq, c, a))
    return squares


# What the codex's scribe wrote (readable, in the notes' hand). Marks: ~word~ written then struck through,
# {word} scratched out, [word] inked over.
CODEX_TEXT = (
    "Shalidor set down this script so that only the patient might read it. Every sign is a letter of our "
    "own tongue, ~drawn~ bent into the shape the old mages gave its sound. Learn them one by one and the "
    "tomes open of themselves; {force} hurry them and the words slip from the page like water. The "
    "Arch-Mage hid his insights in [Labyrinthian] and in places I will not ~name~ write. Read slowly. "
    "Set each letter beside its sign until the hand remembers what the eye forgets."
)
CODEX_FIB_TEXT = (
    "The script grows as the serpent coils, each sign {born} drawn from the two before it. So "
    "Shalidor ordered it, they say, that a student might climb from the great signs to the small. Copy "
    "the letters inward, never ~outward~ back. Where the coil closes the [last] sign waits, and the "
    "mind that reaches it reads any tome in the College."
)
CODEX_FIB_CORNER = "Urag swears the true key was lost. I say it was {burned} never written down at all."


def codex(d):
    """The Mage Script Codex, laid out anew with room round everything (1000 x 1580): the original key's
    rows (codex_source/MageScriptKey.inc: its reading order, its two-letter rows) down two mirrored
    columns at the edges, each row (its letters and its glyphs) centred on its column; a big Q heading
    the left column and closing the right. In the middle the serpent coiled along the golden spiral
    through dotted golden squares, the large glyphs one to a square, smaller as the squares shrink (S, T,
    U, V, W), each with its letter under it; then a paragraph centred in the space below. All drawn in
    the notes' brush and ink, the glyphs from the game's Mage Script font."""
    import re
    spots = [(int(a), int(b), int(c), int(e), ch) for a, b, c, e, ch in re.findall(
        r"\{ (\d+), (\d+), (\d+), (\d+), U'(.)' \}", (CODEX_SOURCE / "MageScriptKey.inc").read_text())]
    glyph_c, frame_c, body_c, txt_c = d.ctx(INDIGO), d.ctx(SEPIA), d.ctx(INDIGO), d.ctx(INKBROWN)

    def measure(letters, h, max_w):
        """the glyphs' scale and width at height h (no wider than max_w)"""
        size = 100.0
        parts = [(ch, G.bounds(G.MAGE, ch, size)) for ch in letters]
        gap = size * 0.14
        width = sum(b[2] - b[0] for _, b in parts) + gap * (len(parts) - 1)
        top, bottom = min(b[1] for _, b in parts), max(b[3] for _, b in parts)
        f = min(h / (bottom - top), max_w / width)
        return f, width * f, (bottom - top) * f, parts, gap, top

    def glyphs_at(letters, x, cy, h, max_w):
        """the glyphs from x rightwards, centred on cy; returns the width drawn"""
        f, w, gh_, parts, gap, top = measure(letters, h, max_w)
        y = cy - gh_ / 2
        d.keep_rects.append((x, y, w, gh_))
        for ch, b in parts:
            G.draw(glyph_c, G.MAGE, ch, x - b[0] * f, y - top * f, 100.0 * f, stroke=1.6 + 100.0 * f * 0.012)
            x += (b[2] - b[0] + gap) * f
        return w

    LH = 34.0  # a letter's spot height; its width by the letter (I is narrow)

    def letter_w(ch, lh=LH):
        return lh * (0.36 if ch == "I" else 0.8)

    def letters_at(letters, x, cy, lh=LH):
        """the letters' spots from x rightwards, centred on cy"""
        for ch in letters:
            w = letter_w(ch, lh)
            d.letter_spots.append((round(x, 1), round(cy - lh / 2, 1), round(w, 1), lh, ch))
            x += w + 3

    def letters_width(letters, lh=LH):
        return sum(letter_w(ch, lh) for ch in letters) + 3 * (len(letters) - 1)

    def row(letters, side, cy, h, max_w, lh=LH):
        """a key row: its letters centred on the letters' line (outside), its glyphs on the glyphs' line"""
        letters_c, glyphs_c = (46.0, 142.0) if side == "L" else (954.0, 858.0)
        gw = measure(letters, h, max_w)[1]
        letters_at(letters, letters_c - letters_width(letters, lh) / 2, cy, lh)
        glyphs_at(letters, glyphs_c - gw / 2, cy, h, max_w)

    # the key: the original's rows in its order, left column then right
    rows = {}
    for x, y, w, h, ch in spots:
        if (ch in CODEX_BIG and 150 < x < 650) or (ch == "Q" and y < 100):
            continue
        side = "L" if x < 400 else "R"
        key = next((r for r in rows if r[0] == side and abs(r[1] - y) < 12), (side, y))
        rows.setdefault(key, []).append((x, y, w, h, ch))
    left = ["".join(ch for *_, ch in sorted(v)) for (sd, y), v in sorted(rows.items()) if sd == "L"]
    right = ["".join(ch for *_, ch in sorted(v)) for (sd, y), v in sorted(rows.items()) if sd == "R"]
    d.keep_rects += [(0, 0, 230, art.H), (770, 0, 230, art.H)]  # no blot in the key's columns
    q_top, q_bottom, bottom = 110.0, 1480.0, 1490.0
    for side, rows_, y_a, y_b in (("L", left, 222.0, bottom), ("R", right, q_top, q_bottom - 112.0)):
        pitch = (y_b - y_a) / (len(rows_) - 1)
        for i, letters in enumerate(rows_):
            row(letters, side, y_a + i * pitch, 50.0, 104.0)
    row("Q", "L", q_top, 80.0, 104.0)
    row("Q", "R", q_bottom, 80.0, 104.0)

    # the middle: a golden rectangle (262, 212), 476 wide; its squares in dotted lines
    gx, gy, gw = 262.0, 212.0, 476.0
    gh = gw * (1 + 5 ** 0.5) / 2
    squares = golden_squares(gx, gy, gw, 7)
    lines = [((gx, gy), (gx + gw, gy)), ((gx + gw, gy), (gx + gw, gy + gh)), ((gx + gw, gy + gh), (gx, gy + gh)), ((gx, gy + gh), (gx, gy))]
    for sx, sy, sd, c, a in squares[:4]:  # the four the serpent turns through; the rest is W's room
        lines += [((sx, sy), (sx + sd, sy)), ((sx + sd, sy), (sx + sd, sy + sd)), ((sx + sd, sy + sd), (sx, sy + sd)), ((sx, sy + sd), (sx, sy))]
    seen = set()
    for p, q in lines:
        key = tuple(sorted((tuple(round(v) for v in p), tuple(round(v) for v in q))))
        if key not in seen:
            seen.add(key)
            d.line(frame_c, p, q, 1.0, [2.5, 7])

    # the serpent along the spiral: a quarter circle in each square, a tail running out past the frame
    pts = [np.array([[gx - 48, gy + gh + 4], [gx - 16, gy + gh + 1]])]
    for j, (sx, sy, sd, (cx, cy), (a0, a1)) in enumerate(squares[:5]):
        if j == 4:  # the head: just turning in
            a1 = a0 + (a1 - a0) * 0.3
        ang = np.radians(np.linspace(a0, a1, max(12, int(sd / 3))))
        pts.append(np.stack([cx + sd * np.cos(ang), cy + sd * np.sin(ang)], axis=1))
    mid = np.vstack(pts)
    n = len(mid)
    along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(mid, axis=0), axis=1))])
    t = along / along[-1]
    half = 2.5 + 17.5 * np.sin(np.clip(t * 1.6, 0, 1) * math.pi / 2) ** 0.6 * (1 - t) ** 0.8 + 1.5 * t
    tang = np.gradient(mid, axis=0)
    tang /= np.maximum(np.linalg.norm(tang, axis=1, keepdims=True), 1e-6)
    nrm = np.stack([-tang[:, 1], tang[:, 0]], axis=1)
    d.brush(body_c, mid + nrm * half[:, None], 3.2)
    d.brush(body_c, mid - nrm * half[:, None], 2.0)
    i = 6
    while i < n - 6:  # scales: chevrons pointing to the head
        h_ = half[i]
        if h_ > 4:
            tip = mid[i] + tang[i] * h_ * 0.55
            for side in (1, -1):
                root = mid[i] + side * nrm[i] * h_ * 0.9 - tang[i] * h_ * 0.35
                d.brush(body_c, np.linspace(root, tip, 8), 1.0 + h_ * 0.07)
        step = np.searchsorted(along, along[i] + max(9.0, h_ * 1.9))
        i = max(i + 1, step)
    d.dashed(body_c, mid[int(n * 0.08):int(n * 0.8)], 0.8, [3, 9])  # the spine
    hx, hy = mid[-1]
    d.dot(body_c, hx, hy, 3.5)  # the head's eye

    # the large glyphs, one to a square, in the quarter circle the serpent bends round; letter under each
    for i, (ch, (sx, sy, sd, (cx, cy), (a0, a1))) in enumerate(zip("STUVW", squares)):
        mid_a = math.radians((a0 + a1) / 2)
        r_in = sd - 26  # inside the band
        px, py = cx + 0.47 * r_in * math.cos(mid_a), cy + 0.47 * r_in * math.sin(mid_a)
        if i < 3:  # room enough: the letter under its glyph
            g = r_in * 0.36
            lh = max(26.0, min(46.0, sd * 0.1))
            space = 10 + g * 0.12  # between the glyph's foot and its letter
            block = g + space + lh
            gy0 = py - block / 2
            w = measure(ch, g, g * 1.4)[1]
            glyphs_at(ch, px - w / 2, gy0 + g / 2, g, g * 1.4)
            lw = letter_w(ch, lh)
            d.letter_spots.append((round(px - lw / 2, 1), round(gy0 + g + space, 1), round(lw, 1), round(lh, 1), ch))
        elif i == 3:  # V's small square: glyph and letter side by side
            g, lh = 32.0, 26.0
            px, py = sx + sd / 2 + 4, sy + sd / 2 - 4
            w = measure(ch, g, g * 1.4)[1]
            lw = letter_w(ch, lh)
            x = px - (w + 12 + lw) / 2
            glyphs_at(ch, x, py, g, g * 1.4)
            letters_at(ch, x + w + 12, py, lh)
        else:  # W: in the room left inside the coil, glyph over letter
            xs_ = [q[0] for q in squares[4:]] + [q[0] + q[2] for q in squares[4:]]
            ys_ = [q[1] for q in squares[4:]] + [q[1] + q[2] for q in squares[4:]]
            px, py = (min(xs_) + max(xs_)) / 2, (min(ys_) + max(ys_)) / 2
            g, lh = 30.0, 24.0
            w = measure(ch, g, g * 1.4)[1]
            top_ = py - (g + 4 + lh) / 2
            glyphs_at(ch, px - w / 2, top_ + g / 2, g, g * 1.4)
            lw = letter_w(ch, lh)
            d.letter_spots.append((round(px - lw / 2, 1), round(top_ + g + 4, 1), round(lw, 1), lh, ch))
    d.keep_rects.append((squares[2][0], squares[2][1], squares[2][2] * 1.6, squares[2][2] * 1.6))  # no blot in the coil
    d.keep_rects.append((squares[1][0], squares[1][1], squares[1][2], squares[1][2]))  # nor by T

    # the paragraph, centred in the space under the drawing
    top_free, bottom_free = gy + gh + 30, 1540.0
    lines_n, size, gap_ = 12, 25, 1.62
    used = d.text_block(cairo.Context(cairo.ImageSurface(cairo.FORMAT_ARGB32, 4, 4)), 272, 0, 456, lines_n, CODEX_TEXT, size, gap_)
    block_h = used * size * gap_
    py0 = top_free + (bottom_free - top_free - block_h) / 2 + size
    d.text_block(txt_c, 272, py0, 456, lines_n, CODEX_TEXT, size, gap_)
    d.keep_rects.append((262, py0 - 20, 476, block_h + 40))


def codex_fibonacci(d):
    """A second codex, all golden spiral (for fun; not used by the game unless chosen): the page itself
    (nearly 1 : phi) cut into its golden squares in dotted lines, the serpent coiling along the spiral
    through all of them, and the key's 26 letters A-Z riding along the inside of its coils, each glyph
    over its letter, shrinking as the coil tightens; scribbled notes in the corners the coil leaves."""
    H = art.H
    glyph_c, frame_c, body_c, txt_c = d.ctx(INDIGO), d.ctx(SEPIA), d.ctx(INDIGO), d.ctx(INKBROWN)
    margin = 44.0  # the serpent's band and the sheet's faded edge stay inside the picture
    gh = H - 2 * margin
    gw = gh * 2 / (1 + 5 ** 0.5)
    gx, gy = (W - gw) / 2, margin
    squares = golden_squares(gx, gy, gw, 8)
    seen = set()
    lines = [((gx, gy), (gx + gw, gy)), ((gx + gw, gy), (gx + gw, gy + gh)), ((gx + gw, gy + gh), (gx, gy + gh)), ((gx, gy + gh), (gx, gy))]
    for sx, sy, sd, c, a in squares[:7]:
        lines += [((sx, sy), (sx + sd, sy)), ((sx + sd, sy), (sx + sd, sy + sd)), ((sx + sd, sy + sd), (sx, sy + sd)), ((sx, sy + sd), (sx, sy))]
    for p, q in lines:
        key = tuple(sorted((tuple(round(v) for v in p), tuple(round(v) for v in q))))
        if key not in seen:
            seen.add(key)
            d.line(frame_c, p, q, 1.0, [2.5, 7])
    # the spiral: centre and radius along it, so the keys can sit inside the band
    path, centres, radii = [], [], []
    for j, (sx, sy, sd, (cx, cy), (a0, a1)) in enumerate(squares[:7]):
        if j == 6:
            a1 = a0 + (a1 - a0) * 0.45
        ang = np.radians(np.linspace(a0, a1, max(16, int(sd / 2.5))))
        path.append(np.stack([cx + sd * np.cos(ang), cy + sd * np.sin(ang)], axis=1))
        centres += [(cx, cy)] * len(ang)
        radii += [sd] * len(ang)
    mid, centres, radii = np.vstack(path), np.array(centres), np.array(radii, np.float64)
    n = len(mid)
    along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(mid, axis=0), axis=1))])
    t = along / along[-1]
    half = 4 + 22 * (1 - t) ** 1.2 * np.clip(t * 25, 0, 1) + 2 * t
    tang = np.gradient(mid, axis=0)
    tang /= np.maximum(np.linalg.norm(tang, axis=1, keepdims=True), 1e-6)
    nrm = np.stack([-tang[:, 1], tang[:, 0]], axis=1)
    inward = (centres - mid) / np.maximum(np.linalg.norm(centres - mid, axis=1, keepdims=True), 1e-6)
    d.brush(body_c, mid - inward * half[:, None], 3.4)
    d.brush(body_c, mid + inward * half[:, None], 2.2)
    i = 4
    while i < n - 6:
        h_ = half[i]
        if h_ > 4:
            tip = mid[i] + tang[i] * h_ * 0.55
            for side in (1, -1):
                root = mid[i] + side * nrm[i] * h_ * 0.9 - tang[i] * h_ * 0.35
                d.brush(body_c, np.linspace(root, tip, 8), 1.0 + h_ * 0.07)
        i = max(i + 1, int(np.searchsorted(along, along[i] + max(9.0, h_ * 1.9))))
    d.dashed(body_c, mid[int(n * 0.03):int(n * 0.85)], 0.9, [3, 9])
    d.dot(body_c, *mid[-1], 4)

    # the key along the inside of the coil, largest at the tail, smallest near the head
    def entry(ch, cx, cy, g):
        f_b = G.bounds(G.MAGE, ch, 100.0)
        f = g / (f_b[3] - f_b[1])
        if (f_b[2] - f_b[0]) * f > g * 1.5:
            f = g * 1.5 / (f_b[2] - f_b[0])
        gw_, gh_ = (f_b[2] - f_b[0]) * f, (f_b[3] - f_b[1]) * f
        lh = max(24.0, g * 0.55)
        space = 6 + g * 0.12
        top = cy - (gh_ + space + lh) / 2
        G.draw(glyph_c, G.MAGE, ch, cx - gw_ / 2 - f_b[0] * f, top - f_b[1] * f, 100.0 * f, stroke=1.6 + 100.0 * f * 0.012)
        lw = lh * (0.36 if ch == "I" else 0.8)
        d.letter_spots.append((round(cx - lw / 2, 1), round(top + gh_ + space, 1), round(lw, 1), round(lh, 1), ch))
        d.keep_rects.append((cx - max(gw_, lw) / 2, top, max(gw_, lw), gh_ + space + lh))

    # a fixed shuffle, not A to Z: in alphabetical order one known rune would give away its neighbours
    letters = "".join(random.Random(4127).sample("ABCDEFGHIJKLMNOPQRSTUVWXYZ", 26))
    # placed one after another along the coil; the room between two is measured where they sit (inside
    # the band, where the turn is tighter), the sizes eased down until all 26 fit before the head
    top_size = 82.0
    while True:
        sizes = np.linspace(top_size, top_size * 0.42, len(letters))
        placed, pos = [], along[-1] * 0.04
        for g_i, g in enumerate(sizes):
            j = min(int(np.searchsorted(along, pos)), n - 1)
            depth = min(half[j] + 20 + g * 1.0, radii[j] * 0.62)
            placed.append((j, depth))
            if g_i + 1 < len(sizes):
                need = (g + sizes[g_i + 1]) / 2 * 1.7 + 14  # glyph-over-letter blocks, side by side
                pos += need * radii[j] / max(radii[j] - depth, 1.0)
        if pos <= along[-1] * 0.93 or top_size < 40:
            break
        top_size *= 0.96
    for ch, g, (j, depth) in zip(letters, sizes, placed):
        cx, cy = mid[j] + inward[j] * depth
        entry(ch, cx, cy, g)

    s3_ = squares[2]
    d.keep_rects.append((s3_[0], s3_[1], s3_[2] * 1.7, s3_[2] * 1.7))  # none in the coil's tight turns either
    # notes in the corners the coil leaves: bottom right (the first square's) and top left (the third's)
    s1, s3 = squares[0], squares[2]
    d.text_block(txt_c, s1[0] + s1[2] * 0.73, s1[1] + s1[2] * 0.85, s1[2] * 0.25, 4, CODEX_FIB_CORNER, 21, 1.6, indent=False)
    d.keep_rects.append((s1[0] + s1[2] * 0.71, s1[1] + s1[2] * 0.81, s1[2] * 0.29, 4 * 21 * 1.6 + 20))
    d.keep_rects.append((s1[0] + s1[2] * 0.06, s1[1] + s1[2] * 0.12, s1[2] * 0.46, 9 * 24 * 1.65 + 30))
    # and the scribe's notes in the open middle of the great square
    d.text_block(txt_c, s1[0] + s1[2] * 0.08, s1[1] + s1[2] * 0.16, s1[2] * 0.42, 9, CODEX_FIB_TEXT, 24, 1.65)


# ---------------------------------------------------------------------- previews
def bgra(img):
    """The drawings come as RGBA; previews are written BGR."""
    return cv2.cvtColor(img, cv2.COLOR_RGBA2BGRA)


def on_paper(img):
    img = bgra(img)
    out = np.zeros(img.shape[:2] + (3,), np.float32)
    out[:] = (0.75, 0.86, 0.91)  # the paper, BGR
    a = img[..., 3:4].astype(np.float32) / 255
    return out * (1 - a) + img[..., :3].astype(np.float32) / 255 * a


def write_letters(out, marks):
    """marks: (x, y, w, h, letter, font, colour) as the game draws them (book.swf DrawMark)."""
    h, w = out.shape[:2]
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    c = cairo.Context(surf)
    for x, y, sw, sh, ch, font, colour in marks:
        size = sh * 1.45
        adv = G.glyph(font, ch)[1] * size / G.EM
        c.set_source_rgb(*colour)
        G.draw(c, font, ch, x + sw / 2 - adv / 2, y + sh / 2 + 0.34 * size, size)
    li = np.frombuffer(surf.get_data(), np.uint8).reshape(h, w, 4).astype(np.float32) / 255
    return out * (1 - li[..., 3:4]) + li[..., :3] * li[..., 3:4]


def compose_preview(text_img, slot, fig_img, fig_spots, letters, path):
    """A text page with a figure set into its box and letters in the spots, on paper."""
    out = on_paper(text_img)
    x, y, s = slot
    fig = cv2.resize(bgra(fig_img), (s, s), interpolation=cv2.INTER_AREA)
    a = fig[..., 3:4].astype(np.float32) / 255
    out[y:y + s, x:x + s] = out[y:y + s, x:x + s] * (1 - a) + fig[..., :3].astype(np.float32) / 255 * a
    k = s / FIGURE
    marks = []
    for spot, ch in zip(fig_spots, letters):
        for key, font, colour in (("glyph", G.MAGE, art.GLYPH_INK), ("latin", G.HAND, art.LATIN_INK)):
            sx, sy, sw, sh = spot[key]
            marks.append((x + sx * k, y + sy * k, sw * k, sh * k, ch, font, colour))
    cv2.imwrite(path, (np.clip(write_letters(out, marks), 0, 1) * 255).astype(np.uint8))


# ---------------------------------------------------------------------- output
def f(v):
    return "%.1ff" % v


def main(argv):
    out = argv.pop(0)
    opts = {}
    for key in ("--table", "--codex", "--preview"):
        if key in argv:
            i = argv.index(key)
            opts[key] = argv[i + 1]
            del argv[i:i + 2]
    figures, texts = {}, {}
    art.set_height(FIGURE)
    for name, (draw, seed, min_box) in FIGURES.items():
        d = Drawing("Figure_" + name, seed)
        draw(d)
        figures[name] = (d.save(out), d.spots, min_box)
        Path(f"{out}/{d.name}.json").unlink()
        print("figure", name, len(d.spots), "spots")
    for name, (layout, seed) in TEXTS.items():
        made = []
        for suffix, height, page in (("", art.NOTE_H, False), ("_Page", art.PAGE_H, True)):
            art.set_height(height)
            d = Drawing("Text_" + name + suffix, seed)
            slot = layout(d, page)
            img = d.save(out)
            Path(f"{out}/{d.name}.json").unlink()
            made.append((img, slot, height))
        texts[name] = made
        print("text", name, "boxes", made[0][1], made[1][1])
    wholes = {}
    for name, (draw, seed) in WHOLES.items():
        made = []
        for suffix, height in (("", art.NOTE_H), ("_Page", art.PAGE_H)):
            art.set_height(height)
            d = Drawing("Whole_" + name + suffix, seed)
            draw(d)
            img = d.save(out)
            Path(f"{out}/{d.name}.json").unlink()
            made.append((img, d.spots, height))
            if "--preview" in opts:
                preview(img, d.spots, "RLFAQZWXY", f'{opts["--preview"]}/Whole_{name}{suffix}.png')
        assert len(made[0][1]) == len(made[1][1])
        wholes[name] = made
        print("whole", name, len(made[0][1]), "spots")
    if "--preview" in opts:
        prev = opts["--preview"]
        rng = random.Random(5)
        combos = [("Bands", "Triad"), ("Margin", "Monad"), ("Ledger", "Pentacle"), ("Corner", "Vesica"), ("Marginalia", "Seal")]
        for t, fname in combos:
            for k, suffix in ((0, ""), (1, "_Page")):
                img, slot, _ = texts[t][k]
                fig, spots, _ = figures[fname]
                compose_preview(img, slot, fig, spots, "".join(rng.sample("ABCDEFGHIJKLMNOPQRSTUVWXYZ", 8)), f"{prev}/{t}_{fname}{suffix}.png")
    if "--table" in opts:
        lines = ["// Generated by tools/notes/designs.py: the Mage's notes' parts (the order of each list is kept: saves refer to it).",
                 "// Figures (1000 x 1000): { name, texture, smallest box (note pixels), spot count, {{ { { glyph x, y, w, h }, { latin x, y, w, h } }... }} }",
                 "#ifdef LORE_FIGURES"]
        for name, (img, spots, min_box) in figures.items():
            sp = ", ".join("{ { %s }, { %s } }" % (", ".join(f(v) for v in s["glyph"]), ", ".join(f(v) for v in s["latin"])) for s in spots)
            lines.append('{ "%s", "Textures/Interface/SpellScribe/Notes/Figure_%s.png", %d.0f, %d, {{ %s }} },' % (name, name, min_box, len(spots), sp))
        lines += ["#endif", "// Text pages: { name, note layout, page layout }; layout: { texture, width, height, box x, y, size }", "#ifdef LORE_TEXTS"]
        for name, made in texts.items():
            parts = []
            for (img, (x, y, s), height), suffix in zip(made, ("", "_Page")):
                parts.append('{ "Textures/Interface/SpellScribe/Notes/Text_%s%s.png", %d.0f, %d.0f, %d.0f, %d.0f, %d.0f }' % (name, suffix, W, height, x, y, s))
            lines.append('{ "%s", %s },' % (name, ", ".join(parts)))
        lines.append("#endif")
        lines += ["// Whole notes (drawn with their own text): { name, spot count, note layout, page layout };",
                  "// layout: { texture, width, height, {{ { { glyph x, y, w, h }, { latin x, y, w, h } }... }} }", "#ifdef LORE_WHOLES"]
        for name, made in wholes.items():
            parts = []
            for (img, spots, height), suffix in zip(made, ("", "_Page")):
                sp = ", ".join("{ { %s }, { %s } }" % (", ".join(f(v) for v in q["glyph"]), ", ".join(f(v) for v in q["latin"])) for q in spots)
                parts.append('{ "Textures/Interface/SpellScribe/Notes/Whole_%s%s.png", %d.0f, %d.0f, {{ %s }} }' % (name, suffix, W, height, sp))
            lines.append('{ "%s", %d, %s },' % (name, len(made[0][1]), ",\n    ".join(parts)))
        lines.append("#endif")
        Path(opts["--table"]).write_text("\n".join(lines) + "\n")
    if "--codex" in opts:
        # two codex sheets, page-shaped, each read on its own and laid on a book's page alike; the player
        # picks one (Settings: [Codex] sStyle, set by the installer)
        folder = out[:-len("/Notes")] if out.endswith("/Notes") else out
        lines = ["// Generated by tools/notes/designs.py: the Mage Script Codex sheets. Their spots:",
                 "// { x, y, width, height, letter } (TRF_API::CodexSpot)."]
        for macro, name, seed, draw in (("CODEX_CLASSIC", "Codex", 211, codex), ("CODEX_FIBONACCI", "Codex_Fibonacci", 233, codex_fibonacci)):
            art.set_height(art.PAGE_H)
            d = Drawing(name, seed)
            draw(d)
            img = d.save(folder)
            Path(f"{folder}/{d.name}.json").unlink()
            lines += ["#ifdef %s" % macro,
                      'inline constexpr const char* kImage = "Textures/Interface/SpellScribe/%s.png";' % name,
                      "inline constexpr float kImageWidth = %d.0f, kImageHeight = %d.0f;" % (W, art.PAGE_H),
                      "inline constexpr TRF_API::CodexSpot kSpots[] = {"]
            for x, y, w, h, ch in d.letter_spots:
                lines.append("    { %s, %s, %s, %s, '%s' }," % (f(x), f(y), f(w), f(h), ch))
            lines += ["};", "#endif"]
            if "--preview" in opts:
                marks = [(x, y, w, h, ch, G.HAND, art.LATIN_INK) for x, y, w, h, ch in d.letter_spots]
                cv2.imwrite(f'{opts["--preview"]}/{name}_preview.png', (np.clip(write_letters(on_paper(img), marks), 0, 1) * 255).astype(np.uint8))
            print(name, len(d.letter_spots), "spots")
        Path(opts["--codex"]).write_text("\n".join(lines) + "\n")

if __name__ == "__main__":
    main(sys.argv[1:])
