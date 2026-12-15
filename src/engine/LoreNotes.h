#pragma once

// The Mage's notes (docs/Design.md 6): a "Mage's Note" (SpellScribe.esp BOOK 0x802) may be among the
// loot of warlocks, wizards and draugr mages (its list, LVLI 0x803, joins their loot lists at load).
// Taken, it becomes a note of its own (a Dynamic Book Framework created book) with one of the drawings
// (tools/notes; core/LoreDesigns.inc), its spots filled with Mage Script letters the player does not
// know yet: the glyph and, beside it, its Latin letter. Reading it teaches them (Transcription
// Framework MasterLetter). Which note holds which drawing and letters is kept in the cosave.
namespace engine::LoreNotes
{
    void Connect();       // kPostPostLoad: the Dynamic Book Framework
    void Setup();         // kDataLoaded: loot lists, pickup and book events
    void OnGameLoaded();    // kPostLoadGame / kNewGame: notes that are gone forgotten; Urag's stock
    void OnInsightsDone();  // main thread: "Shalidor's Insights" done: Urag sells them (two now)
    void GiveTestNote();  // settings page: queued to the main thread

    void Save(SKSE::SerializationInterface* a_intfc);
    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
    void Revert();
}
