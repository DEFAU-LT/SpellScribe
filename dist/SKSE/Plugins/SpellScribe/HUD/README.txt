SpellScribe: where each HUD keeps its magicka bar
=================================================

While a spell tome's puzzle is open, SpellScribe moves your HUD's own magicka bar (in its own look,
an overhaul's too) under the book and puts it back afterwards. It is centred by what it draws and
fitted to the Length setting (the settings page, "Magicka bar"), whatever size or place the HUD gives
it, so most HUDs need no file here: vanilla's names are built in, and HUDs that keep them (SkyHUD,
Oathvein UI...) are found as they are.

A file is for a HUD that keeps its bar under another name, or to nudge it: <HUD name>.ini

    [MagickaBar]
    sName = My HUD Overhaul
    iPriority = 10
    ; the bar's clip (moved, made visible), a path in the HUD menu's movie
    sElement = _root.HUDMovieBaseInstance.Magica
    ; the function that fills it, called as (percent 0-100, true)
    sPercentFunction = _root.HUDMovieBaseInstance.SetMagickaMeterPercent
    ; a path only this HUD has, when it shares the bar's path with other HUDs
    sRequire =
    ; or a file only this overhaul ships (checked on disk, e.g. Data/SKSE/Plugins/moreHUD/Oathvein.json)
    sRequireFile =
    ; nudge it from its place under the book (the HUD's pixels, 1280 x 720 screen)
    fOffsetX = 0
    fOffsetY = 0
    ; its size, times the Length setting
    fScale = 1.0
    ; the bar's frame label where it is fully shown, held so it does not fade out while the puzzle is
    ; open (vanilla: Pause); empty: the HUD fades it as it likes
    sKeepShownFrame =

When TrueHUD's player widget shows the bars (and hides the HUD's), SpellScribe makes a bar in
TrueHUD's look instead; its place for this overhaul:

    [TrueHUD]
    fOffsetX = 0
    fOffsetY = 0
    fScale = 1.0

The settings page also has "Nudge left/right" and "Nudge up/down", on top of all this, live.

Keys left out keep vanilla's paths; offsets, scale and sKeepShownFrame left out are 0, 1 and empty
(vanilla's own: 15 pixels higher, held on "Pause"). The highest iPriority whose sElement (and sRequire) is found
wins. When none is found (for instance TrueHUD's own bars), SpellScribe draws a bar of its own.
SpellScribe.log says which was used ("Magicka bar: ...").
