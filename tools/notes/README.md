# Mage's notes and the codex, drawn

`designs.py` draws the parts the game puts together, and the codex:

    pip install cairocffi opencv-python-headless numpy
    set SKYRIM_FONTS_SWF=<path to fonts_en.swf>   (Interface\fonts_en.swf from Skyrim - Interface.bsa)
    python designs.py ..\..\dist\Textures\Interface\SpellScribe\Notes --table ..\..\src\core\LoreDesigns.inc --codex ..\..\src\core\CodexKey.inc [--preview <folder>]

- Figures (`Notes/Figure_<name>.png`, 1000 x 1000): circles round letter spots (Monad 1, Vesica 2, Triad 3,
  Pentacle 5, Seal 8), each with the smallest box its letters stay readable in.
- Text pages (`Notes/Text_<name>.png` 1000 x 1130 and `_Page` 1000 x 1580): the scribbler's notes round an
  empty square box (Bands, Margin, Ledger, Corner, Marginalia). In the game any figure goes into any box
  big enough for it (DBF picture layers), and the letters into the figure's spots.
- Whole notes (`Notes/Whole_<name>.png` and `_Page`): drawn with their own text, the figure not swapped
  (the Orrery). In the game they are picked alongside the figures.
- The codex, two sheets the player picks between: `../Codex.png` (the original key's rows and spiral,
  laid out anew) and `../Codex_Fibonacci.png` (all golden spiral: A-Z along the serpent's coil). Their
  paragraphs are readable (CODEX_TEXT...: ~struck~, {scratched}, [inked over] words marked in the text).
- `core/LoreDesigns.inc` and `core/CodexKey.inc`: the spots and boxes. Keep the order of FIGURES, TEXTS and WHOLES
  (saves refer to a note's figure and text page by their place); add new ones at the end.
- `glyphs.py` reads glyph outlines from the game's font swf with Dynamic Book Framework's
  `tools/fontgen/make_book_fonts.py` (env `DBF_FONTGEN`, else the DynamicBookFramework repo beside this one).
- `art.py`: the brush (every line drawn by hand), the codex's ink finish (grain, splats, specks), previews.
- `--preview` writes a few figures set into text pages, and the codex, on paper with sample letters.

The seeds are fixed: the same drawings come out every time.
