#include "Settings.h"

#include "SimpleIni.h"
#include "Version.h"

namespace
{
    std::string IniPath() { return std::format("Data/SKSE/Plugins/{}.ini", Version::PROJECT); }
    // the codex's style: a file of its own, installed by the installer (its choice) and rewritten from the menu
    std::string CodexIniPath() { return std::format("Data/SKSE/Plugins/{}_Codex.ini", Version::PROJECT); }
    constexpr const char* kCodexStyles[] = { "Classic", "Fibonacci" };
}

void Settings::Load()
{
    CSimpleIniA ini;
    ini.SetUnicode();
    ini.LoadFile(IniPath().c_str());
    magickaCost = static_cast<float>(std::clamp(ini.GetDoubleValue("General", "fMagickaCost", magickaCost), 0.0, 1000.0));
    scaleCostWithLevel = ini.GetBoolValue("General", "bScaleCostWithLevel", scaleCostWithLevel);
    fromDescription = ini.GetBoolValue("General", "bFromDescription", fromDescription);
    useDescFiles = ini.GetBoolValue("General", "bUseDescFiles", useDescFiles);
    maxLength = static_cast<std::uint32_t>(std::clamp<long>(ini.GetLongValue("General", "iMaxWrittenLength", maxLength), 30, 110));
    maxIniLength = static_cast<std::uint32_t>(std::clamp<long>(ini.GetLongValue("General", "iMaxIniIncantationLength", maxIniLength), 12, 160));
    strain = ini.GetBoolValue("Strain", "bEnabled", strain);
    strainPerMagicka = static_cast<float>(std::clamp(ini.GetDoubleValue("Strain", "fPerMagickaSpent", strainPerMagicka), 0.0, 10.0));
    strainLockSeconds = static_cast<float>(std::clamp(ini.GetDoubleValue("Strain", "fExhaustedSeconds", strainLockSeconds), 1.0, 3600.0));
    strainFadeSeconds = static_cast<float>(std::clamp(ini.GetDoubleValue("Strain", "fFadeSeconds", strainFadeSeconds), 1.0, 3600.0));
    strainWrongOnly = ini.GetBoolValue("Strain", "bWrongAttemptsOnly", strainWrongOnly);
    strainClearOnSolve = ini.GetBoolValue("Strain", "bClearOnSolve", strainClearOnSolve);
    strainMessages = ini.GetBoolValue("Strain", "bMessages", strainMessages);
    loreNotes = ini.GetBoolValue("LoreNotes", "bEnabled", loreNotes);
    loreNoteChance = static_cast<std::uint32_t>(std::clamp<long>(ini.GetLongValue("LoreNotes", "iChance", loreNoteChance), 0, 100));
    loreNoteChestChance = static_cast<std::uint32_t>(std::clamp<long>(ini.GetLongValue("LoreNotes", "iBossChestChance", loreNoteChestChance), 0, 100));
    debug = ini.GetBoolValue("General", "bDebug", debug);
    codexOnTome = ini.GetBoolValue("Codex", "bOnTomePage", codexOnTome);
    magickaBar = ini.GetBoolValue("MagickaBar", "bEnabled", magickaBar);
    magickaBarWidth = static_cast<float>(std::clamp(ini.GetDoubleValue("MagickaBar", "fWidth", magickaBarWidth), 80.0, 900.0));
    magickaBarOffset = static_cast<float>(std::clamp(ini.GetDoubleValue("MagickaBar", "fOffsetFromBottom", magickaBarOffset), 10.0, 600.0));
    magickaBarCost = ini.GetBoolValue("MagickaBar", "bShowCost", magickaBarCost);
    magickaBarHud = ini.GetBoolValue("MagickaBar", "bUseHudBar", magickaBarHud);
    magickaBarNudgeX = static_cast<float>(std::clamp(ini.GetDoubleValue("MagickaBar", "fNudgeX", magickaBarNudgeX), -640.0, 640.0));
    magickaBarNudgeY = static_cast<float>(std::clamp(ini.GetDoubleValue("MagickaBar", "fNudgeY", magickaBarNudgeY), -360.0, 360.0));
    {
        CSimpleIniA codex;
        codex.SetUnicode();
        codex.LoadFile(CodexIniPath().c_str());
        const std::string_view style = codex.GetValue("Codex", "sStyle", kCodexStyles[0]);
        codexStyle = 0;
        for (std::uint32_t i = 0; i < std::size(kCodexStyles); ++i) {
            if (style.size() == std::string_view(kCodexStyles[i]).size() &&
                std::ranges::equal(style, std::string_view(kCodexStyles[i]), [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b)); })) {
                codexStyle = i;
            }
        }
        logger::info("Settings: codex style {}", kCodexStyles[codexStyle]);
    }
    logger::info("Settings: fMagickaCost={} bScaleCostWithLevel={} bFromDescription={} bUseDescFiles={} iMaxWrittenLength={} bDebug={}", magickaCost,
        scaleCostWithLevel, fromDescription, useDescFiles, maxLength, debug);
    Save();
}

void Settings::Save() const
{
    CSimpleIniA ini;
    ini.SetUnicode();
    ini.SetDoubleValue("General", "fMagickaCost", magickaCost, "; magicka each attempt (Enter) costs, for a novice spell");
    ini.SetBoolValue("General", "bScaleCostWithLevel", scaleCostWithLevel, "; higher spells cost more per attempt: novice x1, apprentice x1.5, adept x2, expert x3, master x4");
    ini.SetBoolValue("General", "bFromDescription", fromDescription,
        "; the words of the spell's magic menu description shape its incantation (\"astral\", \"molten\", \"abyss\" bring their imagery)");
    ini.SetBoolValue("General", "bUseDescFiles", useDescFiles,
        "; incantations from *_DESC.ini files in Data (Read The Spell Incantation, Description Framework format) replace the generated ones. Off by default.\n"
        "; Your own: Data/SKSE/Plugins/SpellScribe/*.ini, same format (0xFormID~Plugin.esp|incantation), always used, they win");
    ini.SetLongValue("General", "iMaxWrittenLength", maxLength, "; longest written incantation in characters (novice spells are short, master spells long)");
    ini.SetLongValue("General", "iMaxIniIncantationLength", maxIniLength,
        "; longest incantation from an ini file (Read The Spell Incantation's go up to about 104). Longer ones: a generated one instead");
    ini.SetBoolValue("General", "bDebug", debug, "; extra logging (every tome and its incantation)");
    ini.SetBoolValue("Strain", "bEnabled", strain, "; mental strain: each attempt lowers magicka regeneration");
    ini.SetDoubleValue("Strain", "fPerMagickaSpent", strainPerMagicka,
        "; an attempt strains the mind by the share of your magicka it cost, times this (1: spending 10% of your magicka takes 10% of its\n"
        "; regeneration). Attempts alone stop at 90%: only one that takes the last of your magicka exhausts you (100%)");
    ini.SetDoubleValue("Strain", "fExhaustedSeconds", strainLockSeconds, "; at 100%: seconds without any regeneration, then it all clears");
    ini.SetDoubleValue("Strain", "fFadeSeconds", strainFadeSeconds, "; below 100%: one attempt's strain fades after this many seconds without attempts");
    ini.SetBoolValue("Strain", "bWrongAttemptsOnly", strainWrongOnly, "; only attempts with at least one wrong letter count");
    ini.SetBoolValue("Strain", "bClearOnSolve", strainClearOnSolve, "; deciphering the tome clears the strain");
    ini.SetBoolValue("Strain", "bMessages", strainMessages, "; HUD messages when the strain changes");
    ini.SetBoolValue("LoreNotes", "bEnabled", loreNotes,
        "; Mage's notes drop among mage loot (warlocks, wizards, draugr mages); taken, one teaches Mage Script letters you do not know");
    ini.SetLongValue("LoreNotes", "iChance", loreNoteChance,
        "; percent: how often a mage's loot, or a chest in a mage lair (warlocks, hagravens, vampires), holds a note (next start)");
    ini.SetLongValue("LoreNotes", "iBossChestChance", loreNoteChestChance, "; percent: how often another dungeon's boss chest holds one (next start)");
    ini.SetBoolValue("Codex", "bOnTomePage", codexOnTome,
        "; without Side Notes (no notes browsed on books): while you carry the Mage Script Codex, a tome's puzzle shows it on its right page");
    ini.SetBoolValue("MagickaBar", "bEnabled", magickaBar, "; while a tome's puzzle is open: your magicka in a bar centred under the book");
    ini.SetDoubleValue("MagickaBar", "fWidth", magickaBarWidth, "; its length, in the HUD's pixels (1280 x 720 screen)");
    ini.SetDoubleValue("MagickaBar", "fOffsetFromBottom", magickaBarOffset, "; how far above the bottom of the screen");
    ini.SetBoolValue("MagickaBar", "bShowCost", magickaBarCost, "; the part of the bar the next attempt would spend is shown paler (our own bar)");
    ini.SetDoubleValue("MagickaBar", "fNudgeX", magickaBarNudgeX, "; your own nudge, on top of the HUD's placement (HUD pixels; + right)");
    ini.SetDoubleValue("MagickaBar", "fNudgeY", magickaBarNudgeY, "; (+ down)");
    ini.SetBoolValue("MagickaBar", "bUseHudBar", magickaBarHud,
        "; the HUD's own magicka bar (its skin, an overhaul's too) is moved under the book while the puzzle is open, and put back after.\n"
        "; Where each HUD keeps it: Data/SKSE/Plugins/SpellScribe/HUD/*.ini. Not found, or off: a bar of SpellScribe's own");
    if (ini.SaveFile(IniPath().c_str()) < 0) {
        logger::warn("Settings: could not write {}", IniPath());
    }
    CSimpleIniA codex;
    codex.SetUnicode();
    codex.SetValue("Codex", "sStyle", kCodexStyles[std::min<std::size_t>(codexStyle, std::size(kCodexStyles) - 1)],
        "; the Mage Script Codex's sheet: Classic (the original key's rows round the serpent) or Fibonacci (A-Z along its golden spiral)");
    if (codex.SaveFile(CodexIniPath().c_str()) < 0) {
        logger::warn("Settings: could not write {}", CodexIniPath());
    }
}

void Settings::ResetToDefaults()
{
    const auto style = codexStyle;  // the installer's choice is kept
    *this = Settings{};
    codexStyle = style;
}
