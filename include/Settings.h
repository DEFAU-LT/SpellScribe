#pragma once

// SpellScribe.ini (Data/SKSE/Plugins). Rewritten with all keys on every start; also changed from the
// SKSE Menu Framework page.

struct Settings
{
    static Settings& Get()
    {
        static Settings instance;
        return instance;
    }

    void Load();
    void Save() const;
    void ResetToDefaults();

    float         magickaCost = 10.0f;      // per Enter, for a novice spell
    bool          scaleCostWithLevel = true; // x1 / x1.5 / x2 / x3 / x4 for novice ... master
    bool          fromDescription = true;    // the words of the spell's magic menu description shape its incantation
    bool          useDescFiles = false;       // *_DESC.ini incantations (Read The Spell Incantation) override generated ones
    std::uint32_t maxLength = 104;           // characters a written incantation may have (master spells are the longest)
    std::uint32_t maxIniLength = 110;        // characters an incantation from an ini file may have (one book page)
    bool          strain = true;             // mental strain: attempts lower magicka regeneration (engine/Strain)
    float         strainPerMagicka = 1.0f;   // an attempt's strain: the share of max magicka it cost, times this
    float         strainLockSeconds = 60.0f; // at 100%: no regeneration this long, then it all clears
    float         strainFadeSeconds = 30.0f; // below 100%: one stack fades after this long without an attempt
    bool          strainWrongOnly = false;   // only attempts with a wrong letter strain the mind
    bool          strainClearOnSolve = true; // deciphering the tome clears the strain
    bool          strainMessages = true;     // HUD messages when it changes
    bool          loreNotes = true;          // Mage's notes drop among mage loot (engine/LoreNotes)
    std::uint32_t loreNoteChance = 20;       // percent: how often a mage's loot (or a mage lair's chest) holds one
    std::uint32_t loreNoteChestChance = 5;   // percent: how often another dungeon's boss chest holds one
    bool          magickaBar = true;         // our magicka bar under the book while a tome's puzzle is open (engine/MagickaBar)
    float         magickaBarWidth = 280.0f;  // its length (the HUD's stage pixels)
    float         magickaBarOffset = 64.0f;  // from the bottom of the screen
    bool          magickaBarCost = true;     // the part the next attempt would spend is marked (our own bar)
    float         magickaBarNudgeX = 0.0f;   // the player's own nudge on top of the HUD's placement (stage pixels)
    float         magickaBarNudgeY = 0.0f;
    bool          magickaBarHud = true;      // the HUD's own magicka bar moved under the book, when a layout finds it
    bool          codexOnTome = true;        // without Side Notes: the carried codex on a tome puzzle's right page
    std::uint32_t codexStyle = 0;            // the Mage Script Codex's sheet: 0 classic, 1 Fibonacci (SpellScribe_Codex.ini)
    bool          debug = false;             // extra logging
};
