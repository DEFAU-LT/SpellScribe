# SpellScribe 2 — design

Rebuilt 2026-12-12 (old source lost; old version: SkyPatcher turned tomes into books, PrismaUI typed
the answer, a watched file carried it, a hand-kept list of spell mods).

## 1. Tomes
At kDataLoaded every BOOK with the teaches-spell flag and a spell: the flag is cleared in memory (each
start; nothing saved), so reading opens the Book Menu; the spell is remembered per tome. Tomes from
any plugin, no list.

## 2. Incantations
Per tome, first match wins:
1. `Data/SKSE/Plugins/SpellScribe/*.ini` (ours, Description Framework format, priority + 1e6)
2. `Data/*_DESC.ini` (bUseDescFiles; Read The Spell Incantation), highest priority wins
3. written by `core::Scribe` (2026-12-12; the user: "a really sophisticated generator that would not
   feel repetitive and be flavored and cool")
Ini entries may name the tome or the spell, by `0xFormID~Plugin` or by EditorID (Read The Spell
Incantation: 37 files, ~2,000 spells, vanilla and most spell mods; editor ids need po3's Tweaks; if
not found, the spell's name from the "# Name [FormID: ...] #" comment above the entry). Its entries
hold the words twice (Mage Script capitals, then readable in quotes): the quoted copy is used; quotes
that run over a line break are joined. Ini incantations up to iMaxIniIncantationLength (110).

### The Scribe
- Phrase library: `core/Lexicon.inc` (45 concepts: elements, holy sun, shadow, void, summoning,
  raising, turning undead, healing, wards, armor and its materials, bound weapons, fear, calm,
  frenzy, courage, invisibility, silence, sight, mind, motion, time, earth, water, wind, souls, stars,
  moons, blood, decay, draining, curses, nature, light, cure, banish, cloaks, runes, walls, change).
  Per concept: words that bring it in, its kind (harm / self / other / ally / summon / any), scenes,
  images, rises, strikes, targets, whole clauses. Rule: every phrase says what the spell does (no
  storm in a ward, not even "the storm of spells").
- Reading a spell: the primary concept from its kind of effect (theme, element), else the strongest
  words; others from its element and the words of its name (counted twice; "Moonbeam" speaks of the
  moon) and description (exception clauses removed: "but not undead"). Others must agree with the
  primary (no harm concept on a kindly spell); a known element keeps the other elements out (Fire
  Storm is no lightning).
- Shapes: "let <the spell's name | an image> <rise>", "<strike> <target>", "<Image>, <rise>"
  (spoken to; best as a whole line), whole clauses ("turn my flesh to ebony"). A concept's rises go
  with its own images. Summoned and bound things are often called by name.
- By level: novice one clause; apprentice / adept scene + clause; expert + closing; master scene +
  clause + a second clause of another shape. Lines rhyme where the parts allow (rhyme classes from
  word endings, `Scribe::RhymeOf`); seven spells in ten care for rhyme, the rest less.
- No repetition: one Scribe per plugin, tomes in a fixed order (plugin, local id); every phrase used
  costs more next time; no word (or word stem) twice in a line.
- Stable: the same load order gives the same lines (puzzle progress is tied to the text).
- Checked by tests: limits, stability, variety within a mod (12 fire spells: 12 different lines),
  reading (Moonbeam -> moon, Fire Storm without lightning, Healing Hands without undead).
The first generator (`core::Generate`) remains only as a last resort.

## 3. Playing (Transcription Framework)
- Puzzle per tome (script MageScript), registered at kDataLoaded.
- Attempt filter: cost = fMagickaCost x level scale (bScaleCostWithLevel). Not enough magicka:
  refused (typed letters stay), fail sound, message. Otherwise the magicka is spent. The Book Menu
  pauses the game, so magicka does not regenerate during a puzzle.
- kPuzzleSolved: the spell is added (or "You already know ..."); the tome keeps the transcription.

## 3b. Magicka bar (2026-12-15)
`engine/MagickaBar`: while one of SpellScribe's tomes has its puzzle open (TF kPuzzleOpened; hidden on
kPuzzleSolved / kPuzzleClosed), the player's magicka in a bar of our own, centred under the book
([MagickaBar] fOffsetFromBottom above the visible bottom, fWidth long, in the HUD movie's stage
pixels). The book menu's own movie is drawn onto the book's pages, so the bar goes into the HUD menu
(on screen over the book: the rune notifications show there too): a clip "SpellScribeMagicka" made
in its _root with ActionScript's drawing calls (createEmptyMovieClip, beginFill, curveTo...), so no
SWF of ours and nothing of the HUD's own touched: it looks the same over vanilla, SkyHUD, TrueHUD or
an overhaul. Ground, fill (the HUD's magicka blue, a glint), brass frame with diamond ends; the fill
shrinks to the middle, eased; bShowCost: the ends the next attempt would spend (its cost / max
magicka: permanent + temporary modifier) paler; an attempt refused for want of magicka flashes it
red. A ticker thread posts a UI task every 33 ms while it is shown or fading (0.25 s); removed once
faded out.

The HUD's own bar first ([MagickaBar] bUseHudBar): its magicka element, wherever the HUD keeps it
(a layout: vanilla built in, `_root.HUDMovieBaseInstance.Magica` filled by its
`SetMagickaMeterPercent(percent, true)`, the game's own entry point that overhauls keep; others in
Data/SKSE/Plugins/SpellScribe/HUD/*.ini, [MagickaBar] sElement, sPercentFunction, fOffsetX/Y, fScale,
iPriority, sRequire: a path only that HUD has, the highest found wins), is moved under the book while
the puzzle is open: centred by its bounds on the stage (getBounds(_root); the move converted to its
parent's space with globalToLocal), fitted to fWidth by its drawn width when found (SkyHUD-based HUDs
scale their bars: Oathvein UI's is at 0.67) times fScale, made visible, faded in, filled every tick; then put back as it was (place, scale, alpha,
visibility) and filled with the real value. So it wears the HUD's skin, an overhaul's too, and each
HUD's placement is a file (dist/SKSE/Plugins/SpellScribe/HUD/README.txt); most need none (Oathvein
UI, read 2026-12-15: _root.HUDMovieBaseInstance.Magica with MagickaMeter_mc, SetMagickaMeterPercent
in its pool, as vanilla). Skipped when TrueHUD.dll is loaded with its player widget on
and set to hide the vanilla bars (MCM/Config/TrueHUD/settings.ini, then MCM/Settings/TrueHUD.ini:
bEnablePlayerWidget and bPlayerWidgetHideVanillaBars or ...ForceHideVanillaBars; Oathvein UI ships
both on: the bars it shows are TrueHUD's, in TrueHUD's own menu), or when the moved bar is found hidden
again on 3 ticks running (another mod keeps it hidden): put back, ours shown.

TrueHUD's look (2026-12-15): when TrueHUD's player widget is what the player sees (the check above),
its bar is made in the HUD instead: a clip of ours in the HUD's _root loads Interface/TrueHUD_Widgets.swf
(loadMovie; whatever skin replaced it, Oathvein UI's here; it imports its art from TrueHUD_Assets0/1),
and attaches its "LargeBar" symbol (registered to Widgets.TrueHUD_Bar; read from the compiled file:
init(showPhantom, phantomDuration, direction, standalone, shadow, shapeMask, flash, penalty),
setColor(bar, phantom, background, penalty, flash), setWidth(w), updatePercent(0..1, instant),
playFlash(long)). Set up with direction 1 (shrinks to the middle), the colours and phantom duration of
TrueHUD's settings ([Colors] sMagicka*Color, [PlayerWidget] fPlayerWidgetPhantomDuration,
bPlayerWidgetDisplayPhantomBars; its defaults, then the player's file), fWidth wide; filled every tick
(its own phantom and tween play), centred under the book by its coloured body's bounds (bar.Bar: the
whole bar's bounds hold its flash texture and shadow, wider and lower than what shows); a refused
attempt plays its flash. Its place per overhaul: the layout files' [TrueHUD] fOffsetX/Y, fScale, the
first layout that applies (sRequire found in the HUD, sRequireFile on disk: Oathvein UI's by its
moreHUD profile, SKSE/Plugins/moreHUD/Oathvein.json); [MagickaBar] fNudgeX/Y (settings page, live) on
top of every placement. Not loaded within 3 s: our own bar. Removed once faded out; TrueHUD's own widget is not touched. Not found (TrueHUD's own
bars, an overhaul without a layout): our own bar as above.

## 4. Mage Script Codex (2026-12-13)
`engine/Codex`. The key drawing (a PNG, as a DDS would not be found by its path; see below for the
sheets) and its letters' spots (`core/CodexKey.inc`) are registered with the Transcription Framework (API v2 RegisterCodex), which writes the mastered
letters in and hands it to Side Notes (if installed: its note browsing, Shift+click, on any book). The note: a Dynamic Book Framework created book that looks
like the first Skyrim.esm book whose model is a note (00015475, Clutter\Books\Note01.nif; every
book's type byte reads 00 in memory, so the type cannot tell notes apart), else a note the player
carries, read-only, given when Shalidor's Insights (MGR21) reaches stage 200, or on load when that
quest is completed; "Give it now" on the settings page. Its FormID is in SpellScribe's co-save
('SPSC', record CODX) and handed to the framework after every load (SetCodexBook). Stray copies
named "Mage Script Codex" (the first test build's look-less one) are removed on load.

Without Side Notes (Codex::Connect asks for its API; none: nothing browses notes), the codex is shown
on the right page of an open tome's puzzle while the player carries it (ShowPagePicture, side 1, the
chosen sheet, the mastered letters in the handwriting, TF's brown), drawn again when a letter is learned
(TF kLetterMastered while one of our tomes is the active puzzle). Settings codexOnTome ([Codex]
bOnTomePage, default on; the settings page hides it when Side Notes is installed).

Two sheets (tools/notes/designs.py; 1000 x 1580, each serving the codex read on its own and laid on a
book's page alike, RegisterCodex and RegisterCodexPage with TF API 4), the player's pick: Settings
codexStyle, kept in `SKSE/Plugins/SpellScribe_Codex.ini` ([Codex] sStyle = Classic | Fibonacci), a file
the FOMOD installs (its choice) and the settings page rewrites (the sheet registered again at once:
shown from the next book opened; mastered letters carry over, they are TF's). Without it: Classic.
- `Codex.png`, Classic: the original key (tools/notes/codex_source: its rows, their order, its spiral)
  laid out anew, every line in the notes' brush and ink. Two mirrored columns at the edges, letters on
  a line outside and glyphs (the game's Mage Script font, bold) on a line inside: the left with its big
  Q at the top and 17 rows under it, the right with 18 rows and its big Q at the bottom. In the middle
  an exact golden rectangle in dotted squares, the serpent coiling along the golden spiral through four;
  the large glyphs one to a square (S, T, U with their letters under them, V beside), W inside the coil.
- `Codex_Fibonacci.png`: the whole page a golden rectangle (44 px clear of its edges), the serpent
  coiling through all its squares, A-Z along the inside of its coil, each glyph over its letter,
  shrinking as it closes (placed by the room measured where they sit).
- Both paragraphs are readable: a scribe's notes on Shalidor and the script (CODEX_TEXT, CODEX_FIB_TEXT,
  CODEX_FIB_CORNER), with words struck through, scratched out and inked over, as the notes' hand does.

Packaging: `package.cmd` (scripts/package.ps1), after build.cmd: `build/SpellScribe-<version>.zip`, a
FOMOD (fomod/: info.xml, ModuleConfig.xml, images; options/Codex Classic|Fibonacci hold the ini) with
Core (dist and the DLL) always installed and one codex style picked.

## 4b. Mage's notes (2026-12-14)

`engine/LoreNotes`. SpellScribe.esp (Skyrim.esm master since then; own forms written with index 1, so
their runtime IDs did not change) has a "Mage's Note" (BOOK 0x802: Note01's look, sounds and inventory
art) and a list holding it (LVLI 0x803, chance none = 100 - [LoreNotes] iChance). At kDataLoaded that
list joins four Skyrim.esm loot lists that hold a mage's spell tomes and roll every entry (use all):
LootWarlockRandom 10FACD, LootBanditRandomWizard 10E0E5, DeathItemDraugrMage 10FACC,
LootDraugrRandomMageBonus 10FACB; inserted in level order (TESLeveledList entries resized), so no plugin
overrides them. Chests (TESContainer::AddObjectToContainer on the base forms, at kDataLoaded): the
list in mage lairs' chests (TreasWarlockChest 5418E, TreasWarlockChestBoss 2065D, TreasHagravenChest
20665, TreasHagravenChestBoss 20667, TreasVampireChest 20662, TreasVampireChestBoss 20664), a rarer
list (LVLI 0x804, chance none = 100 - iBossChestChance) in other boss chests (bandit, draugr, Dwemer,
Falmer, Forsworn, orc, giant, afflicted). A chest rolls them when it is filled. Urag sells two once
"Shalidor's Insights" (MGR21) is done: on every load (base contents are not saved) his merchant chest
(MerchantWCollegeUragChest 10C430) gets them in its base contents if the quest is done and loses them
if not; at the quest's stage 200 (Codex's quest sink) two go into his placed chest (10C431) at once if
it holds none. Taken (TESContainerChangedEvent into the player), a Mage's Note is swapped quietly for a
DBF created book that looks like it (read-only), with a drawing and letters: Mage Script letters the
player has not mastered and no unread note promises, as many as the drawing has spots (drawings whose
spots fit what is left, weighted: Orrery 1 letter 40, Vesica 2 25, Triad 3 20, Pentacle 5 10, Seal 8 5;
nothing left: an Orrery with a known letter). Read (DBF kBookOpened): ShowPagePicture2 (DBF API 5) draws
the drawing with each glyph in $MageScriptFont (indigo) and its Latin letter in $HandwrittenFont (sepia),
then TF MasterLetter (API 3) teaches every letter (the rune notice, the codex writes them in). Browsed: on
Side Notes (if installed): every note is registered as a codex (RegisterCodex, id
"SpellScribe:MageNote:<form>", its item the note: browsed while carried, not relevant: after the book's
own notes), its glyphs only until it has been read; again when made or read, all of them after a load
(RemoveCodices of the prefix first). Cosave
LORE v1: note form, drawing, read, letters.

The notes are put together in the game from parts (generated: `tools/notes`, cairo + OpenCV, see its
README), so any text can carry any figure: a text page (`Notes/Text_<name>.png`: Bands, Margin, Ledger,
Corner, Marginalia: the scribbler's notes laid out differently round an empty square box; each in two
shapes, 1000 x 1130 for the note read on its own and `_Page` 1000 x 1580 for a book's page it is laid
on when browsed), a figure set into the box as a DBF picture layer (`Notes/Figure_<name>.png`, 1000 x
1000: Monad 1 letter, Vesica 2, Triad 3, Pentacle 5, Seal 8; each with a smallest box its letters stay
readable in), and the letters as marks in the figure's spots, scaled into the box. A note records its
figure and text page (cosave LORE v2; v1 notes get a text page from their form number); the figure is
chosen by the letters left (weights as above, Monad for Orrery), the text page at random among those
whose box holds it. Whole notes are drawn with their own text (`Notes/Whole_<name>.png` and `_Page`:
the Orrery, 1 letter, weight 30): a note's figure byte 100+ names one (no text page, no layer); v1
saves' Orrery notes (figure 2) become it again. Read: ShowPagePicture3 (DBF API 7: picture layers) with the note layout; browsed:
SetBookCodex3 with the page layout. The drawing style is the codex's (below): one olive-brown ink,
every line by a brush, grain, splats; `core/LoreDesigns.inc` holds both lists (their order is kept:
saves refer to it).

## 5. Planned

## Mental strain (2026-12-13; linked to the cost 2026-12-15)
`engine/Strain` (rules in `core/StrainModel.h`, tested). Each attempt in a tome (Enter, after the
magicka cost is paid; bWrongAttemptsOnly: only attempts with a wrong letter, from the attempt filter's
typed count and kAttempt's right count) strains the mind by the share of the player's maximum magicka
it cost (permanent + temporary modifier) times [Strain] fPerMagickaSpent (1: 10% of the magicka spent,
10% of its regeneration taken); together they take up to 90%, never 100%. Only an attempt that takes
the last of the magicka (less than 0.5 left) exhausts the mind: no regeneration for fExhaustedSeconds
(an attempt then starts that time over), then all clears. Not exhausted, the oldest attempt's strain
fades after fFadeSeconds without an attempt. Deciphering the tome clears it (bClearOnSolve). Time: a
1 s timer thread posts a task; nothing counts while the game is paused or in the main menu.
Applied as the ability "Mental Strain" of SpellScribe.esp (light plugin made by
tools/makeesp/make_esp.py, no Creation Kit: MGEF 0x800 value modifier on MagickaRateMult (156;
100 = normal), detrimental and recover; SPEL 0x801 ability), so it shows under Active Effects. Its
magnitude is the percent taken: set on the spell's effect, then the ability taken off and given again
(the game reads the magnitude when it is added); on a loaded game it is applied again, since the
magnitude is not saved. Each attempt's strain and the timers are in the co-save (record STRN v3: count,
each strain, lock, fade; v2 had stacks, read as 15% each; v1 had a temporary modifier instead, given
back on load). HUD messages on a new stack, on exhaustion and when
it clears. The lore notes will go in the same plugin.
