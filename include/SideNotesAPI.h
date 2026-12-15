#pragma once

// Side Notes 1 - public API for SKSE plugins.
// Copy this one header into your plugin; no library or other header is needed.
//
// Side Notes lays notes on the open book (Shift+Left / Shift+Right click) and browses them, round one
// list: the codices marked relevant, the book's own notes, the other codices, the notes on other
// books, an empty note to write on. A codex is yours: a picture on a note (a key to a script, a map,
// a recipe...), with letters written into it that you change as the player learns them.
//
//     #include "SideNotesAPI.h"
//
//     // in your SKSE message listener, at kPostPostLoad (or later):
//     SideNotes_API::Request request;
//     SKSE::GetMessagingInterface()->Dispatch(SideNotes_API::kRequestMessage, &request, sizeof(request),
//                                             SideNotes_API::kPluginName);
//     auto* notes = request.api;  // nullptr: Side Notes is not installed (or older than this header)
//
// Threads: every function may be called from any thread. Nothing you register is saved: register
// again every game start (kDataLoaded, or after a load if it depends on the save). Strings are copied.
//
// Example 1: a treasure map, browsed while the player carries it (a BOOK form of your plugin).
//
//     SideNotes_API::Codex map;
//     map.image = "Textures/Interface/MyMod/Map_Riften.png";  // any texture the game can load
//     map.width = 1000;                                        // its size in pixels
//     map.height = 1580;                                       // a book's page: about 1000 x 1580
//     map.item = myMapNoteFormID;                              // its note model is the item's own
//     notes->RegisterCodex("MyMod:RiftenMap", map);
//
// Example 2: a key to a script, with the letters learned written into their spots, the puzzle's own
// key first while a puzzle in that script is open.
//
//     const char* fonts[] = { "$MageScriptFont", "$HandwrittenFont" };  // marks name one by index
//     std::vector<SideNotes_API::Mark> marks;
//     for (const auto& spot : mySpots) {                                // spots: your drawing's boxes
//         if (Learned(spot.letter)) {
//             marks.push_back({ spot.x, spot.y, spot.w, spot.h, spot.letter, 1 });  // in the handwriting
//         }
//     }
//     SideNotes_API::Codex key;
//     key.image = "Textures/Interface/MyMod/Key.png";
//     key.width = 1000;
//     key.height = 1580;
//     key.marks = marks.data();
//     key.markCount = static_cast<std::int32_t>(marks.size());
//     key.fonts = fonts;
//     key.fontCount = 2;
//     key.color = 0x4A2E1C;           // brown ink
//     key.item = myKeyNoteFormID;     // 0: always browsed, on the model in key.model
//     notes->RegisterCodex("MyMod:Key", key);
//     ...
//     notes->SetCodexMarks("MyMod:Key", marks.data(), count);  // a letter learned: redrawn if it is up
//     notes->SetCodexRelevant("MyMod:Key", true);              // first in the list (a puzzle opened)
//     notes->SetCodexRelevant("MyMod:Key", false);             // back among the others
//
// Example 3: notes about books. A note is a book item (e.g. a Dynamic Book Framework created book);
// pinned to a book, it is browsed first there, and leaves the book if it leaves the player.
//
//     notes->PinNote(skyrimBookFormID, myNoteFormID);
//     std::uint32_t pinned[16];
//     const auto count = notes->GetNotes(skyrimBookFormID, pinned, 16);  // in order; count may exceed 16

#include <cstddef>
#include <cstdint>

namespace SideNotes_API
{
    inline constexpr std::uint32_t kVersion = 1;
    inline constexpr const char*   kPluginName = "SideNotes";
    inline constexpr std::uint32_t kRequestMessage = 0x534E4F31;  // 'SNO1'

    class ISideNotes1;

    // Sent with SKSE's messaging interface; answered before Dispatch returns.
    struct Request
    {
        std::uint32_t version{ kVersion };  // the version your code was written for
        ISideNotes1*  api{ nullptr };       // filled in by Side Notes
    };

    // A letter written on the picture, in its own pixels: centred in the box x, y, width, height.
    struct Mark
    {
        float         x{ 0 };
        float         y{ 0 };
        float         width{ 0 };
        float         height{ 0 };
        std::uint32_t letter{ 0 };          // Unicode (BMP)
        std::int32_t  font{ 0 };            // index into Codex::fonts
        std::uint32_t color{ 0xFFFFFFFF };  // 0xRRGGBB; 0xFFFFFFFF: Codex::color
    };

    // An image drawn over the picture, fitted into the box x, y, width, height (its pixels); the layers
    // are drawn in order, then the marks.
    struct Layer
    {
        const char* image{ nullptr };
        float       x{ 0 };
        float       y{ 0 };
        float       width{ 0 };
        float       height{ 0 };
    };

    struct Codex
    {
        const char*        image{ nullptr };  // texture path, e.g. "Textures/Interface/MyMod/Key.png"
        float              width{ 0 };        // its size in pixels (the note's paper is a book's page)
        float              height{ 0 };
        const Layer*       layers{ nullptr };
        std::int32_t       layerCount{ 0 };
        const Mark*        marks{ nullptr };
        std::int32_t       markCount{ 0 };
        const char* const* fonts{ nullptr };  // font names; none: "$HandwrittenFont"
        std::int32_t       fontCount{ 0 };
        std::uint32_t      color{ 0 };        // 0xRRGGBB: the marks' ink
        std::uint32_t      item{ 0 };         // browsed while the player carries this item (FormID); 0: always
        const char*        model{ nullptr };  // the note model it lies on; nullptr: the item's inventory model
    };

    class ISideNotes1
    {
    public:
        [[nodiscard]] virtual std::uint32_t Version() const = 0;

        // A codex browsed on every book (while its item is carried). a_id: your name for it, e.g.
        // "MyMod:Key". Registered again (same id): replaced, redrawn if it is up. False: a bad codex
        // (no image or size; no model and no item).
        virtual bool RegisterCodex(const char* a_id, const Codex& a_codex) = 0;
        // The marks only (a letter learned): redrawn if it is up. False: no such codex.
        virtual bool SetCodexMarks(const char* a_id, const Mark* a_marks, std::int32_t a_count) = 0;
        // First in the list (e.g. while its puzzle is open). False: no such codex.
        virtual bool SetCodexRelevant(const char* a_id, bool a_relevant) = 0;
        virtual void RemoveCodex(const char* a_id) = 0;
        virtual void RemoveCodices(const char* a_prefix) = 0;  // every id starting with it, e.g. "MyMod:"

        // Notes about books: a_note (a book item) pinned to a_book, last in its list. False: not books.
        virtual bool PinNote(std::uint32_t a_book, std::uint32_t a_note) = 0;
        // The notes pinned to a_book, in order, into a_out (up to a_max); returns how many there are.
        virtual std::size_t GetNotes(std::uint32_t a_book, std::uint32_t* a_out, std::size_t a_max) const = 0;

    protected:
        ~ISideNotes1() = default;
    };
}
