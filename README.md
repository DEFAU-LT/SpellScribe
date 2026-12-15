# SpellScribe 2

Spell tomes no longer teach their spell the moment you read them. A tome opens like a book, written
in Mage Script: decipher its incantation by typing the letters under the runes, and you learn the
spell. Built on the **Transcription Framework** and **Dynamic Book Framework 2**.

- Every spell tome, vanilla or from any mod, found at game start (no patch list).
- An incantation per spell, written for it: SpellScribe reads what the spell is (school, element, kind
  of effect, the words of its name and magic menu description: "astral", "molten", "abyss"...) and
  writes a line in the voice of the old spell tomes, often rhyming: "In winter's bite, let Frost Vortex
  take flight". Short for novice spells, three parts for master ones; a mod's spells do not repeat
  each other. The same spell always reads the same.
- *Read The Spell Incantation* (or any Description Framework `*_DESC.ini`) incantations are used
  instead when present. Your own: `Data/SKSE/Plugins/SpellScribe/*.ini`, same format
  (`0xFormID~Plugin.esp|incantation`), keyed by the tome or the spell; they win.
- Every attempt (Enter) costs magicka, more for higher spells. Without enough, the attempt is refused.
- The tome is not consumed: the solved transcription stays in it.
- Letters you master (Transcription Framework) fill themselves in on later tomes.

Requirements: SKSE, Address Library, Dynamic Book Framework 2, Transcription Framework. Recommended: Side Notes
(the codex and the Mage's notes browsed on any book; without it the codex shows on a tome's right page).
Optional: SKSE Menu Framework (settings, and a list of every tome with its incantation).
No SkyPatcher patch and no PrismaUI needed any more (remove the old SpellScribe files).

## Release

Run `build.cmd`, then `package.cmd`: `build/SpellScribe-<version>.zip`, an archive with a FOMOD installer
(the player picks the codex style: Classic or Fibonacci; requires the Dynamic Book Framework and the
Transcription Framework).

## Settings (`Data/SKSE/Plugins/SpellScribe.ini`)

| Key | Default | |
|---|---|---|
| fMagickaCost | 10 | magicka per attempt for a novice spell |
| bScaleCostWithLevel | true | x1 / x1.5 / x2 / x3 / x4 from novice to master |
| bUseDescFiles | true | use `*_DESC.ini` incantations |
| iMaxWrittenLength | 104 | longest written incantation |
| bFromDescription | true | the words of the magic menu description shape the incantation |
| iMaxIniIncantationLength | 110 | longest incantation from an ini file |
| bDebug | false | log every tome and its incantation |
