"""Mage's notes: ink drawings for SpellScribe's lore notes, drawn procedurally.

Each drawing is a transparent PNG laid over a note's paper (DBF ShowPagePicture) with spots: a Mage
Script glyph spot and a Latin letter spot per letter the note teaches, filled in at runtime (DBF draws
the letters as marks). Spot rule (book.swf DrawMark): font size = 1.45 * spot height, the letter centred
horizontally, its baseline at spot middle + 0.34 * size.
"""
import json
import math
import random
import sys

import cairocffi as cairo
import cv2
import numpy as np

import glyphs as G

SWF = G.SWF
_extra = G.m.load_fonts({(SWF, 'Dragon_script'), (SWF, 'SkyrimBooks_Unreadable')})
DRAGON = _extra[(SWF, 'Dragon_script')]
SCRIBBLE = _extra[(SWF, 'SkyrimBooks_Unreadable')]

# the note page: a picture on a note is fitted into about 400 x 454 pixels (book.swf: the page field's
# width, the stage height), so a drawing of that shape fills it
W, H = 1000, 1130
NOTE_H, PAGE_H = 1130, 1580  # the two layouts: a note read on its own (about 400 x 454 on screen), a
                             # book's page it is laid on when browsed (about 300 x 475)


def set_height(h):
    """The canvas height for the drawings that follow (W stays 1000)."""
    global H
    H = h


STROKE = 2.3  # every line this much heavier: the codex's strokes are bold
# one ink, the codex's (MageScriptKey.png): an olive brown; a lighter wash of it for the finer lines
INDIGO = (0.20, 0.165, 0.11)
SEPIA = (0.27, 0.21, 0.135)
INKBROWN = (0.20, 0.165, 0.11)
GLYPH_INK = (0.25, 0.214, 0.155)  # the letters as the game draws them (LoreNotes.cpp: kGlyphInk, kLatinInk)
LATIN_INK = (0.29, 0.18, 0.11)


class Drawing:
    def __init__(self, name, seed):
        self.name = name
        self.rng = random.Random(seed)
        self.layers = {}
        self.spots = []  # [{"glyph": [x, y, w, h], "latin": [x, y, w, h]}]
        self.letter_spots = []  # the codex's: (x, y, w, h, letter)
        self.keep_rects = []    # other places no splat may land (the codex's glyphs)
        self.splats = True      # blots of its own (the codex's art has its own already)

    def ctx(self, colour):
        if colour not in self.layers:
            surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
            self.layers[colour] = surf
        c = cairo.Context(self.layers[colour])
        c.set_source_rgb(*colour)
        c.set_line_cap(cairo.LINE_CAP_ROUND)
        c.set_line_join(cairo.LINE_JOIN_ROUND)
        return c

    # ------------------------------------------------------------------ the brush
    # Every line is drawn by hand, as the codex's: its width swells and thins along it, its path wanders
    # a little, open strokes taper at their ends, dashes come out uneven.
    def smooth_noise(self, n, wavelength_pts, amp=1.0):
        """n values of a slow random wave (about wavelength_pts samples per swell), -amp..amp."""
        knots = max(3, int(n / max(wavelength_pts, 1)) + 3)
        k = np.array([self.rng.uniform(-1, 1) for _ in range(knots)], np.float64)
        x = np.linspace(0, knots - 1, n)
        i = np.clip(x.astype(int), 0, knots - 2)
        t = x - i
        t = t * t * (3 - 2 * t)
        return (k[i] * (1 - t) + k[i + 1] * t) * amp

    def brush(self, c, pts, w, closed=False, taper=True):
        """A stroke along pts (dense points): a filled outline of varying width."""
        pts = np.asarray(pts, np.float64)
        n = len(pts)
        if n < 2:
            return
        w = w * STROKE
        d = np.gradient(pts, axis=0)
        norm = np.linalg.norm(d, axis=1, keepdims=True)
        d = d / np.maximum(norm, 1e-6)
        nrm = np.stack([-d[:, 1], d[:, 0]], axis=1)
        step = max(np.mean(np.linalg.norm(np.diff(pts, axis=0), axis=1)), 0.5)
        wander = self.smooth_noise(n, 70 / step, 1.0 + w * 0.12)  # the hand drifts off the line a little
        width = w * (1.0 + self.smooth_noise(n, 45 / step, 0.42)) * 0.5
        if taper and not closed:
            ramp = np.minimum(np.arange(n), np.arange(n)[::-1]) * step
            width *= 0.35 + 0.65 * np.clip(ramp / (6 + w * 3), 0, 1)
        centre = pts + nrm * wander[:, None]
        left = centre + nrm * width[:, None]
        right = centre - nrm * width[:, None]
        c.new_path()
        c.move_to(*left[0])
        for p in left[1:]:
            c.line_to(*p)
        if closed:
            c.close_path()
            c.move_to(*right[0])
            for p in right[1:]:
                c.line_to(*p)
            c.close_path()
            c.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
        else:
            for p in right[::-1]:
                c.line_to(*p)
            c.close_path()
            c.set_fill_rule(cairo.FILL_RULE_WINDING)
        c.fill()
        if not closed and taper:  # round, inky ends
            for p, r in ((centre[0], width[0]), (centre[-1], width[-1])):
                c.arc(p[0], p[1], r, 0, 2 * math.pi)
                c.fill()

    def dashed(self, c, pts, w, dash, closed=False):
        """Uneven dashes (or dots, for short ones) along pts."""
        pts = np.asarray(pts, np.float64)
        seg = np.linalg.norm(np.diff(pts, axis=0), axis=1)
        along = np.concatenate([[0], np.cumsum(seg)])
        total = along[-1]
        on, off = dash[0], dash[1]
        pos = self.rng.uniform(0, on + off)
        while pos < total:
            length = on * self.rng.uniform(0.55, 1.45)
            a, b = pos, min(total, pos + length)
            idx = np.where((along >= a) & (along <= b))[0]
            if length < 4.5 or len(idx) < 2:
                p = pts[min(np.searchsorted(along, a), len(pts) - 1)]
                r = max(1.2, w * STROKE * self.rng.uniform(0.45, 0.7))
                c.new_path()
                c.arc(p[0], p[1], r, 0, 2 * math.pi)
                c.fill()
            else:
                self.brush(c, pts[idx], w, taper=True)
            pos = b + off * self.rng.uniform(0.6, 1.5)

    @staticmethod
    def arc_pts(x, y, r, a0, a1):
        n = max(8, int(abs(a1 - a0) * r / 3))
        a = np.linspace(a0, a1, n)
        return np.stack([x + r * np.cos(a), y + r * np.sin(a)], axis=1)

    # ------------------------------------------------------------------ primitives
    def circle(self, c, x, y, r, w=3.0, dash=None):
        start = self.rng.uniform(0, 2 * math.pi)
        if dash:
            self.dashed(c, self.arc_pts(x, y, r, start, start + 2 * math.pi), w, dash)
        else:
            # drawn round once, the end overlapping the start a little (never quite closed)
            self.brush(c, self.arc_pts(x, y, r, start, start + 2 * math.pi + self.rng.uniform(0.05, 0.18)), w, taper=True)

    def arc(self, c, x, y, r, a0, a1, w=3.0, dash=None):
        pts = self.arc_pts(x, y, r, a0, a1)
        if dash:
            self.dashed(c, pts, w, dash)
        else:
            self.brush(c, pts, w)

    def line(self, c, p, q, w=3.0, dash=None):
        p, q = np.asarray(p, np.float64), np.asarray(q, np.float64)
        length = float(np.linalg.norm(q - p))
        n = max(4, int(length / 3))
        if not dash:  # a hand's straight line overshoots a touch
            u = (q - p) / max(length, 1e-6)
            p, q = p - u * self.rng.uniform(0, 4), q + u * self.rng.uniform(0, 4)
        pts = np.linspace(p, q, n)
        if dash:
            self.dashed(c, pts, w, dash)
        else:
            self.brush(c, pts, w)

    def poly(self, c, pts, w=3.0, close=True):
        pts = list(pts)
        edges = list(zip(pts, pts[1:] + (pts[:1] if close else [])))
        for p, q in edges:
            self.line(c, p, q, w)

    @staticmethod
    def ring_pts(x, y, r, n, a0=-math.pi / 2):
        return [(x + r * math.cos(a0 + 2 * math.pi * i / n), y + r * math.sin(a0 + 2 * math.pi * i / n)) for i in range(n)]

    def ticks(self, c, x, y, r0, r1, n, w=1.6, a0=0):
        for i in range(n):
            a = a0 + 2 * math.pi * i / n
            self.line(c, (x + r0 * math.cos(a), y + r0 * math.sin(a)), (x + r1 * math.cos(a), y + r1 * math.sin(a)), w)

    def rune_band(self, c, x, y, r, size, font=None, count=None, a0=0.0):
        """Decorative glyphs (dragon script: no Mage Script letter is given away) standing round a circle."""
        font = font or DRAGON
        letters = [chr(cp) for cp in font['codes'] if 65 <= cp <= 90] or [chr(cp) for cp in font['codes'] if 33 < cp < 127]
        circumference = 2 * math.pi * r
        count = count or int(circumference / (size * 0.95))
        for i in range(count):
            a = a0 + 2 * math.pi * i / count
            ch = self.rng.choice(letters)
            c.save()
            c.translate(x + r * math.cos(a), y + r * math.sin(a))
            c.rotate(a + math.pi / 2)
            b = G.bounds(font, ch, size)
            if b:
                G.draw(c, font, ch, -(b[0] + b[2]) / 2, size * 0.32, size)
            c.restore()

    def hand_word(self, c, word, cx, base, size, draw=True):
        """A word in the notes' hand at (cx, base), slanted and wandering; its width on the page."""
        if draw:
            c.save()
            c.translate(cx, base + self.rng.uniform(-1.5, 1.5))
            c.transform(cairo.Matrix(0.78, 0, -0.22, 1, 0, 0))
            c.rotate(self.rng.uniform(-0.02, 0.02))
        wx = 0.0
        for ch in word:
            if draw:
                adv = G.draw(c, G.HAND, ch, wx, 0, size)
            else:
                g = G.glyph(G.HAND, ch)
                adv = g[1] * size / G.EM if g else size * 0.3
            wx += max(adv * 0.86, size * 0.2)
        if draw:
            c.restore()
        return wx * 0.78

    def text_block(self, c, x, y, w, lines, text, size=30, gap=1.45, indent=True):
        """Readable handwriting: text word-wrapped into at most lines lines. Its corrections are marked in the
        text: ~word~ written then struck through, {word} scratched out, [word] inked over (a name kept
        back); the sentence goes on after them. Returns the number of lines used."""
        import re as _re
        tokens = _re.findall(r"~[^~]+~|\{[^}]+\}|\[[^\]]+\]|\S+", text)
        space = size * 0.42
        line, cx = 0, x + (size * 1.6 if indent else 0)
        for tok in tokens:
            kind, word = (tok[0], tok[1:-1]) if tok[0] in "~{[" else ("", tok)
            width = self.hand_word(c, word, 0, 0, size, draw=False)
            if cx + width > x + w and cx > x + (size * 1.6 if indent and line == 0 else 0) + 1:
                line += 1
                cx = x
            if line >= lines:
                print(f"text_block: text cut after {lines} lines at {word!r}")
                return lines
            base = y + line * size * gap
            self.hand_word(c, word, cx, base, size)
            if kind == "~":
                self.strike(c, cx - 4, base - size * 0.28, width + 8)
            elif kind == "{":
                self.scratch_out(c, cx - 3, base, width + 6, size)
            elif kind == "[":
                self.ink_over(c, cx - 4, base, width + 8, size)
            cx += width + space
        return line + 1

    def scribble_block(self, c, x, y, w, lines, size=30, gap=1.45, indent=True):
        """Unreadable handwriting: a paragraph's worth of lines, with the writer's corrections (words
        scratched out, struck through or inked over)."""
        letters = [chr(cp) for cp in G.HAND['codes'] if 97 <= cp <= 122]  # gibberish in the hand of the notes
        for i in range(lines):
            cx = x + (size * 1.6 if indent and i == 0 else 0)
            end = x + w * (self.rng.uniform(0.45, 0.8) if i == lines - 1 else self.rng.uniform(0.92, 1.0))
            base = y + i * size * gap
            line_start = cx
            while cx < end:
                word = self.rng.randint(2, 8)
                # a hurried hand: slanted, squeezed, the baseline wandering a little
                c.save()
                c.translate(cx, base + self.rng.uniform(-1.5, 1.5))
                c.transform(cairo.Matrix(0.78, 0, -0.22, 1, 0, 0))
                c.rotate(self.rng.uniform(-0.025, 0.025))
                wx = 0.0
                for _ in range(word):
                    adv = G.draw(c, G.HAND, self.rng.choice(letters), wx, 0, size)
                    wx += max(adv * 0.86, size * 0.2)
                c.restore()
                width = wx * 0.78
                roll = self.rng.random()
                if roll < 0.06:
                    self.scratch_out(c, cx - 3, base, width + 6, size)
                elif roll < 0.11:
                    self.strike(c, cx - 4, base - size * 0.28, width + 8)
                elif roll < 0.13:
                    self.ink_over(c, cx - 4, base, width + 8, size)
                cx += width + size * 0.42
            if self.rng.random() < 0.08:  # a whole line taken back
                self.strike(c, line_start, base - size * 0.3, min(cx, end) - line_start)

    def scratch_out(self, c, x, base, w, size):
        """A word scratched out: a tight zigzag over it, back and forth."""
        c.new_path()
        c.set_line_width(size * 0.075)
        top, bottom = base - size * 0.62, base + size * 0.05
        n = max(4, int(w / (size * 0.16)))
        c.move_to(x, bottom)
        for k in range(1, n + 1):
            px = x + w * k / n + self.rng.uniform(-2, 2)
            c.line_to(px, (top if k % 2 else bottom) + self.rng.uniform(-3, 3))
        for k in range(n, -1, -2):  # and back, less carefully
            c.line_to(x + w * k / n + self.rng.uniform(-4, 4), base - size * 0.3 + self.rng.uniform(-size * 0.25, size * 0.25))
        c.stroke()

    def strike(self, c, x, y, w):
        """One stroke through: a little wavy, thicker where the pen pressed."""
        c.new_path()
        c.set_line_width(self.rng.uniform(2.0, 3.2))
        c.move_to(x, y + self.rng.uniform(-2, 2))
        c.curve_to(x + w * 0.33, y + self.rng.uniform(-4, 4), x + w * 0.66, y + self.rng.uniform(-4, 4), x + w, y + self.rng.uniform(-3, 3))
        c.stroke()

    def ink_over(self, c, x, base, w, size):
        """A word blotted out: a rough, filled bar of ink."""
        c.new_path()
        top, bottom = base - size * 0.66, base + size * 0.1
        c.move_to(x, top + self.rng.uniform(-3, 3))
        steps = max(3, int(w / 14))
        for k in range(1, steps + 1):
            c.line_to(x + w * k / steps, top + self.rng.uniform(-4, 3))
        for k in range(steps, -1, -1):
            c.line_to(x + w * k / steps, bottom + self.rng.uniform(-3, 4))
        c.close_path()
        c.fill()

    def dot(self, c, x, y, r):
        c.new_path()
        c.arc(x, y, r, 0, 2 * math.pi)
        c.fill()

    def clear_disc(self, x, y, r):
        """Nothing under a spot: lines stop at its edge (a clean ground for the letter)."""
        for layer in self.layers.values():
            c = cairo.Context(layer)
            c.set_operator(cairo.OPERATOR_CLEAR)
            c.arc(x, y, r, 0, 2 * math.pi)
            c.fill()

    def clear_rect(self, x, y, w, h):
        for layer in self.layers.values():
            c = cairo.Context(layer)
            c.set_operator(cairo.OPERATOR_CLEAR)
            c.rectangle(x, y, w, h)
            c.fill()

    def letter_spot(self, cx, cy, height, letter):
        """A spot for a letter written in by the game (the codex's Latin letters)."""
        h = height / 1.16
        self.letter_spots.append((round(cx - h, 1), round(cy - h / 2, 1), round(2 * h, 1), round(h, 1), letter))

    def spot(self, glyph, latin):
        self.spots.append({"glyph": [round(v, 1) for v in glyph], "latin": [round(v, 1) for v in latin]})

    @staticmethod
    def glyph_spot(cx, cy, height):
        """A spot whose Mage Script glyph (about 1.41 x spot height tall) is centred on (cx, cy) and height tall."""
        h = height / 1.41
        return [cx - h, cy - h / 2, 2 * h, h]

    @staticmethod
    def latin_spot(cx, cy, height):
        h = height / 1.16
        return [cx - h, cy - h / 2, 2 * h, h]

    # ------------------------------------------------------------------ finishing
    def spot_mask(self, margin=14):
        """1 where the game will write a letter (or a codex glyph stands): no blots there."""
        mask = np.zeros((H, W), np.float32)
        rects = [r for spot in self.spots for r in (spot["glyph"], spot["latin"])] + [s[:4] for s in self.letter_spots] + self.keep_rects
        for x, y, w, h in rects:
            cv2.rectangle(mask, (int(x - margin), int(y - h * 0.4 - margin)), (int(x + w + margin), int(y + h * 1.4 + margin)), 1.0, -1)
        return cv2.GaussianBlur(mask, (0, 0), 6)

    @staticmethod
    def noise(rs, sigma, shape=None):
        shape = shape or (H, W)
        n = cv2.GaussianBlur(rs.rand(*shape).astype(np.float32), (0, 0), sigma)
        return (n - n.min()) / (np.ptp(n) + 1e-6)

    def splat(self, layer, rs, keep):
        """Ink splats as on the codex: a spiky blob, droplets thrown round it, now and then a flick."""
        for _ in range(self.rng.randint(2, 4)):
            for _try in range(40):
                cx, cy = self.rng.uniform(70, W - 70), self.rng.uniform(70, H - 70)
                if keep[int(cy), int(cx)] < 0.05:
                    break
            r = self.rng.uniform(9, 26)
            pts = []
            n = 40
            for k in range(n):
                a = 2 * math.pi * k / n
                rr = r * (self.rng.uniform(0.75, 1.1) + (self.rng.uniform(0.4, 1.3) if self.rng.random() < 0.18 else 0))
                pts.append([cx + rr * math.cos(a), cy + rr * math.sin(a)])
            cv2.fillPoly(layer, [np.array(pts, np.int32)], 1.0, cv2.LINE_AA)
            for _ in range(self.rng.randint(8, 22)):
                a = self.rng.uniform(0, 2 * math.pi)
                d = r * self.rng.uniform(1.3, 4.5)
                cv2.circle(layer, (int(cx + d * math.cos(a)), int(cy + d * math.sin(a))), self.rng.randint(1, max(2, int(r / 5))), 1.0, -1, cv2.LINE_AA)
            if self.rng.random() < 0.5:  # the pen flicked: a thinning streak
                a = self.rng.uniform(0, 2 * math.pi)
                length = r * self.rng.uniform(4, 9)
                for t in np.linspace(0, 1, 30):
                    cv2.circle(layer, (int(cx + length * t * math.cos(a)), int(cy + length * t * math.sin(a))), max(1, int(r * 0.35 * (1 - t))), 1.0, -1, cv2.LINE_AA)
        # loose specks over the page
        for _ in range(self.rng.randint(25, 50)):
            x, y = self.rng.randint(30, W - 31), self.rng.randint(30, H - 31)
            if keep[y, x] < 0.05:
                cv2.circle(layer, (x, y), self.rng.randint(1, 3), self.rng.uniform(0.6, 1.0), -1, cv2.LINE_AA)
        layer *= 1 - keep

    def render(self, glow=False):
        """Layers -> RGBA uint8 in the codex's manner: one olive-brown ink, rough strokes, a grainy stipple,
        worn patches, splats and specks. Transparent wherever nothing is drawn (the note's own paper,
        with its folds and edges, shows through), and nothing reaches the picture's edges."""
        rs = np.random.RandomState(self.rng.randint(0, 2 ** 31))
        keep = self.spot_mask()
        # the strokes, each layer's colour kept
        rgb = np.zeros((H, W, 3), np.float32)
        alpha = np.zeros((H, W), np.float32)
        for colour, surf in self.layers.items():
            a = np.frombuffer(surf.get_data(), np.uint8).reshape(H, W, 4)[..., 3].astype(np.float32) / 255.0
            rgb = rgb * (1 - a[..., None]) + np.array(colour, np.float32) * a[..., None]
            alpha = a + alpha * (1 - a)
        # rough edges: the lines pushed about by a pixel or two, as a quill on rough paper
        dx = (self.noise(rs, 2.0) - 0.5) * 2.5
        dy = (self.noise(rs, 2.0) - 0.5) * 2.5
        yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
        mapx, mapy = xx + dx, yy + dy
        alpha = cv2.remap(alpha, mapx, mapy, cv2.INTER_LINEAR)
        rgb = cv2.remap(rgb, mapx, mapy, cv2.INTER_LINEAR)
        # splats and specks (in the main ink)
        spl = np.zeros((H, W), np.float32)
        if self.splats:
            self.splat(spl, rs, keep)
        rgb = rgb * (1 - spl[..., None]) + np.array(INDIGO, np.float32) * spl[..., None]
        alpha = spl + alpha * (1 - spl)
        # the codex's grain: a fine stipple of lighter ink, the paper showing through in pinholes
        stipple = self.noise(rs, 0.7)
        holes = np.clip((stipple - 0.74) * 6, 0, 1)
        grain = 0.90 + 0.10 * self.noise(rs, 1.1)
        # worn: some patches a little paler, the ink rubbed thin
        fade = 0.90 + 0.10 * np.clip(self.noise(rs, 60) * 1.6 - 0.2, 0, 1)
        out_a = alpha * grain * fade * (1 - holes * 0.85)
        edge = np.minimum(np.minimum(xx, W - 1 - xx), np.minimum(yy, H - 1 - yy))
        out_a = out_a * np.clip((edge - 2) / 14, 0, 1)
        out_a = np.where(out_a < 4 / 255, 0, out_a)
        out = np.dstack([rgb, out_a])
        return (np.clip(out, 0, 1) * 255).astype(np.uint8)

    def ink_alpha(self, colour, alpha):
        """Lay ready-made ink (an alpha map, H x W, 0-1) into a colour's layer: the codex's original art."""
        self.ctx(colour)
        surf = self.layers[colour]
        surf.flush()
        buf = np.ndarray((H, W, 4), np.uint8, buffer=surf.get_data())
        a = np.clip(alpha * 255, 0, 255).astype(np.uint8)
        buf[..., 3] = np.maximum(buf[..., 3], a)
        surf.mark_dirty()

    def save(self, folder):
        img = self.render()
        cv2.imwrite(f"{folder}/{self.name}.png", cv2.cvtColor(img, cv2.COLOR_RGBA2BGRA))
        with open(f"{folder}/{self.name}.json", "w") as f:
            json.dump({"image": f"{self.name}.png", "width": W, "height": H, "spots": self.spots}, f, indent=1)
        return img


def preview(img, spots, letters, path, paper=True):
    """The drawing on paper with letters in its spots, as the game would draw them."""
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    c = cairo.Context(surf)
    if paper:
        c.set_source_rgb(0.91, 0.86, 0.75)
        c.paint()
    rgba = img.astype(np.float32) / 255.0
    pre = np.dstack([rgba[..., 2] * rgba[..., 3], rgba[..., 1] * rgba[..., 3], rgba[..., 0] * rgba[..., 3], rgba[..., 3]])
    pic = cairo.ImageSurface.create_for_data(bytearray((pre * 255).astype(np.uint8).tobytes()), cairo.FORMAT_ARGB32, W, H)
    c.set_source_surface(pic)
    c.paint()
    for spot, ch in zip(spots, letters):
        for key, font, colour in (("glyph", G.MAGE, GLYPH_INK), ("latin", G.HAND, LATIN_INK)):
            x, y, w, h = spot[key]
            size = h * 1.45
            adv = G.glyph(font, ch)[1] * size / G.EM
            c.set_source_rgb(*colour)
            G.draw(c, font, ch, x + w / 2 - adv / 2, y + h / 2 + 0.34 * size, size)
    surf.write_to_png(path)
