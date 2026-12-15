#pragma once

// The Mage Script Codex (docs/Design.md 5): a note with the key to the Mage Script, Shalidor's own,
// copied out by Urag once "Shalidor's Insights" (MGR21) is done. The Transcription Framework (API
// v2) writes the mastered letters into it and hands it to the book browsing (Shift+click); this file owns
// the drawing, when the note is given, and the note itself (a Dynamic Book Framework created book
// that looks like a vanilla note: no plugin file).
namespace engine::Codex
{
    void Connect();       // kPostPostLoad: the Dynamic Book Framework
    void Setup();         // kDataLoaded: the drawing registered, quest stage events
    void OnGameLoaded();  // kPostLoadGame / kNewGame: the framework told which book; given if due

    [[nodiscard]] RE::FormID Book();  // 0: not given yet
    [[nodiscard]] bool       Carried();
    [[nodiscard]] bool       InsightsDone();  // "Shalidor's Insights" (MGR21) done once
    void                     GiveNow();  // settings page: queued to the main thread
    void                     ApplyStyle();  // settings page: the chosen sheet registered again

    // Without Side Notes: the codex (carried) on the open tome puzzle's right page, the letters mastered
    // written in. Any thread (queued to the UI thread); again after a letter is learned.
    [[nodiscard]] bool SideNotesInstalled();
    void               ShowOnTome();

    void Save(SKSE::SerializationInterface* a_intfc);
    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
    void Revert();
}
