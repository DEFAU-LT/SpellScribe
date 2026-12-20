#pragma once

#include "TranscriptionFrameworkAPI.h"

// Spell tomes as transcription puzzles (docs/Design.md 2-4).
namespace engine::Tomes
{
    // kPostPostLoad: the Transcription Framework's API.
    bool Connect();
    TRF_API::ITranscription1* Trf();  // nullptr: not installed

    // kDataLoaded: every spell tome stops teaching on reading, gets an incantation and becomes a
    // puzzle; solving it teaches the spell, every attempt costs magicka.
    void Setup();

    // kNewGame / kPostLoadGame: the game can put the "teaches a spell" flag back (a new game started
    // after a save was loaded did): taken off again, or the tome teaches and is used up on reading.
    void Reapply();

    // a spell tome made a puzzle (its teaching flag taken off)
    [[nodiscard]] bool IsTome(RE::FormID a_book);

    struct Info
    {
        RE::FormID  book{ 0 };
        std::string name;         // the tome's name
        std::string spell;        // the spell's name
        std::string incantation;
        std::string source;       // "description", "generated" or the ini file it came from
        std::string description;  // the spell's magic menu description
        int         level{ 0 };
    };
    std::vector<Info> List();  // settings page
    float             CostFor(int a_level);
}
