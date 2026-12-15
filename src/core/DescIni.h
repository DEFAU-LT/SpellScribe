#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Description Framework ini lines ("*_DESC.ini"):
//     0xFormID~Plugin.esp|Text|Priority      (priority optional, higher wins)
//     EditorID|Text|Priority                  (Read The Spell Incantation's form: spells by editor id)
// Lines starting with ';' or '#' are comments. Read The Spell Incantation writes a comment with the
// spell's name above every entry: "# Bane of the Undead [FormID: 0x08C1AB] #" (ParseDescComment).
namespace core
{
    struct DescEntry
    {
        std::uint32_t formID{ 0 };  // as written: the id inside the plugin (0 when an editor id is given)
        std::string   plugin;
        std::string   editorID;     // the EditorID form
        std::string   text;
        int           priority{ 0 };
    };

    [[nodiscard]] std::optional<DescEntry> ParseDescLine(std::string_view a_line);

    // A whole file as logical lines: an entry whose quoted text runs over line breaks (some Read The
    // Spell Incantation files) is joined into one line; '\r' removed.
    [[nodiscard]] std::vector<std::string> DescLines(std::string_view a_file);

    // "# Bane of the Undead [FormID: 0x08C1AB] #" -> "Bane of the Undead"
    [[nodiscard]] std::optional<std::string> ParseDescComment(std::string_view a_line);

    // A description as an incantation: the last quoted part when there is one (Read The Spell
    // Incantation gives the words twice: in Mage Script capitals, then readable in quotes), markup
    // removed (<...>, [pagebreak]), a leading "Incantation:" label dropped, white space collapsed.
    [[nodiscard]] std::string CleanIncantation(std::string_view a_text);

    // Letters only (what the puzzle gets blanks for), for length checks.
    [[nodiscard]] std::size_t LetterCount(std::string_view a_text);
}
