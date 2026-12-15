"""Mage Script / handwriting glyph outlines from the vanilla fonts_en.swf, drawn with cairo.

The font swf: env SKYRIM_FONTS_SWF (Interface/fonts_en.swf taken out of Skyrim - Interface.bsa). The swf
reader is Dynamic Book Framework's (tools/fontgen/make_book_fonts.py): env DBF_FONTGEN, else the
DynamicBookFramework repo next to this one.
"""
import os
import sys
from pathlib import Path

_here = Path(__file__).resolve()
sys.path.insert(0, os.environ.get("DBF_FONTGEN", str(_here.parents[3] / "DynamicBookFramework" / "tools" / "fontgen")))
import make_book_fonts as m  # noqa: E402

SWF = os.environ.get("SKYRIM_FONTS_SWF", "fonts_en.swf")
_fonts = m.load_fonts({(SWF, 'Mage Script'), (SWF, 'SkyrimBooks_Handwritten_Bold')})
MAGE = _fonts[(SWF, 'Mage Script')]
HAND = _fonts[(SWF, 'SkyrimBooks_Handwritten_Bold')]
EM = 1024 * 20


def glyph(font, ch):
    try:
        i = font['codes'].index(ord(ch))
    except ValueError:
        return None
    return font['shapes'][i], font['advances'][i]


def draw(ctx, font, ch, x, y, size, stroke=0.0):
    """Glyph ch with its baseline at (x, y), size px per em; fills with the current source (and strokes
    its outline stroke px wide: bolder, as drawn with a brush)."""
    g = glyph(font, ch)
    if not g:
        return 0
    contours, adv = g
    k = size / EM
    for (sx, sy), segs in contours:
        ctx.move_to(x + sx * k, y + sy * k)
        cx0, cy0 = sx, sy
        for s in segs:
            if s[0] == 'L':
                ctx.line_to(x + s[1] * k, y + s[2] * k)
                cx0, cy0 = s[1], s[2]
            else:
                _, qx, qy, ex, ey = s
                c1x, c1y = cx0 + 2 / 3 * (qx - cx0), cy0 + 2 / 3 * (qy - cy0)
                c2x, c2y = ex + 2 / 3 * (qx - ex), ey + 2 / 3 * (qy - ey)
                ctx.curve_to(x + c1x * k, y + c1y * k, x + c2x * k, y + c2y * k, x + ex * k, y + ey * k)
                cx0, cy0 = ex, ey
        ctx.close_path()
    ctx.set_fill_rule(0)  # winding
    if stroke > 0:
        ctx.fill_preserve()
        ctx.set_line_width(stroke)
        ctx.stroke()
    else:
        ctx.fill()
    return adv * k


def bounds(font, ch, size):
    g = glyph(font, ch)
    if not g:
        return None
    k = size / EM
    xs, ys = [], []
    for (sx, sy), segs in g[0]:
        xs.append(sx); ys.append(sy)
        for s in segs:
            xs += s[1::2]; ys += s[2::2]
    return min(xs) * k, min(ys) * k, max(xs) * k, max(ys) * k
