#pragma once

#include "core/Incantation.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// The incantation writer (docs/Design.md 2): reads a spell into concepts (school, element, kind of
// effect, and the words of its name and magic menu description: "astral", "molten", "abyss"...),
// then writes a line from the phrase library (core/Lexicon.inc) in many shapes:
//   "In winter's bite, let Frost Vortex take flight"        (scene, the spell named, a rhyme)
//   "Spirit of the void, answer my call"                     (what is summoned, spoken to)
//   "By Mara's grace, mend this flesh, so it is spoken"      (order and closing)
// Novice spells get one short line; each level adds a part, master spells three. Within one Scribe
// (SpellScribe uses one per plugin) phrases already used are avoided, so a mod's spells do not share
// openings. Choices depend only on the spell (its seed) and the spells written before it.
namespace core
{
    class Scribe
    {
    public:
        // a_description: the magic menu text (may be empty). At most a_maxChars characters.
        std::string Write(const SpellTraits& a_spell, std::string_view a_description, std::size_t a_maxChars = 104);

        // The concepts a spell is read into (first: what it does), for logs and tests.
        [[nodiscard]] static std::vector<std::string> ConceptsOf(const SpellTraits& a_spell, std::string_view a_description);

        void Forget() { _used.clear(); }  // a new plugin: nothing used yet

        // The rhyme class of a phrase's last word ("bite", "flight", "light" -> the same).
        [[nodiscard]] static std::string RhymeOf(std::string_view a_phrase);

    private:
        std::unordered_map<std::string, int> _used;
    };
}
