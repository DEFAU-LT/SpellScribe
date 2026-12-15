#include "engine/LoreNotes.h"

#include "DynamicBookFrameworkAPI.h"
#include "SideNotesAPI.h"
#include "Settings.h"
#include "engine/Codex.h"
#include "engine/Tomes.h"

#include <optional>
#include <random>
#include <unordered_set>

namespace engine::LoreNotes
{
    namespace
    {
        struct Spot
        {
            std::array<float, 4> glyph;  // x, y, w, h in the drawing's pixels (DBF marks)
            std::array<float, 4> latin;
        };

        // A figure (1000 x 1000): circles round its letters' spots; set into a text page's box.
        struct Figure
        {
            const char*         name;
            const char*         image;
            float               minBox;  // the smallest box (in a note's pixels) its letters stay readable in
            int                 count;
            std::array<Spot, 8> spots;
        };

        // A text page in one shape: the scribbler's notes round an empty box (x, y, size: square).
        struct TextLayout
        {
            const char* image;
            float       width;
            float       height;
            float       boxX;
            float       boxY;
            float       box;
        };

        struct TextPage
        {
            const char* name;
            TextLayout  note;  // a note read on its own (about 400 x 454 on screen)
            TextLayout  page;  // a book's page it is laid on when browsed (about 300 x 475)
        };

        // tools/notes/designs.py; the order of each list is kept (saves refer to it)
        constexpr Figure kFigures[] = {
#define LORE_FIGURES
#include "core/LoreDesigns.inc"
#undef LORE_FIGURES
        };
        constexpr TextPage kTexts[] = {
#define LORE_TEXTS
#include "core/LoreDesigns.inc"
#undef LORE_TEXTS
        };
        // A whole note: drawn with its own text, letter spots in its own pixels (the Orrery).
        struct WholeLayout
        {
            const char*         image;
            float               width;
            float               height;
            std::array<Spot, 8> spots;
        };

        struct Whole
        {
            const char* name;
            int         count;
            WholeLayout note;
            WholeLayout page;
        };

        constexpr Whole kWholes[] = {
#define LORE_WHOLES
#include "core/LoreDesigns.inc"
#undef LORE_WHOLES
        };
        constexpr float        kFigureSize = 1000.0f;
        constexpr std::uint8_t kWholeBase = 100;  // a note's design from here: a whole note (kWholes)

        const Whole* WholeOf(std::uint8_t a_design)
        {
            return a_design >= kWholeBase && a_design - kWholeBase < std::size(kWholes) ? &kWholes[a_design - kWholeBase] : nullptr;
        }

        // how often a figure comes, among those with no more spots than letters left to learn
        int Weight(std::string_view a_name)
        {
            return a_name == "Monad" ? 40 : a_name == "Orrery" ? 30 : a_name == "Vesica" ? 25 : a_name == "Triad" ? 20 : a_name == "Pentacle" ? 10 : 5;  // Seal: rare
        }

        constexpr auto       kPlugin = "SpellScribe.esp";
        constexpr RE::FormID kBlankNote = 0x802;  // SpellScribe_MageNote: what drops
        constexpr RE::FormID kNoteLoot = 0x803;   // SpellScribe_LootMageNote
        constexpr RE::FormID kNoteLootRare = 0x804;  // SpellScribe_LootMageNoteRare
        // Skyrim.esm loot lists that hold a mage's spell tomes, each entry rolled on its own (use all)
        constexpr RE::FormID kMageLoot[] = {
            0x0010FACD,  // LootWarlockRandom
            0x0010E0E5,  // LootBanditRandomWizard
            0x0010FACC,  // DeathItemDraugrMage
            0x0010FACB,  // LootDraugrRandomMageBonus
        };
        // Skyrim.esm chests of mage lairs (warlocks and necromancers, hagravens, vampires): the note's list
        constexpr RE::FormID kMageChests[] = {
            0x0005418E,  // TreasWarlockChest
            0x0002065D,  // TreasWarlockChestBoss
            0x00020665,  // TreasHagravenChest
            0x00020667,  // TreasHagravenChestBoss
            0x00020662,  // TreasVampireChest
            0x00020664,  // TreasVampireChestBoss
        };
        // other dungeons' boss chests: the rare list
        constexpr RE::FormID kBossChests[] = {
            0x0002064F,  // TreasBanditChestBoss
            0x00020671,  // TreasDraugrChestBoss
            0x00020652,  // TreasDwarvenChestBoss
            0x0002065B,  // TreasFalmerChestBoss
            0x00020658,  // TreasForswornChestBoss
            0x000774C9,  // TreasOrcChestBoss
            0x000774BF,  // TreasGiantChestBoss
            0x0008EA5D,  // TreasAfflictedChestBoss
        };
        constexpr RE::FormID kUragChest = 0x0010C430;     // MerchantWCollegeUragChest: the Arcanaeum sells a few...
        constexpr RE::FormID kUragChestRef = 0x0010C431;  // ...once "Shalidor's Insights" is done (its placed chest)
        constexpr auto          kTitle = "Mage's Note";
        constexpr std::uint32_t kGlyphInk = 0x403727;  // the drawing's ink: the codex's olive brown
        constexpr std::uint32_t kLatinInk = 0x4A2E1C;  // the codex's letters' brown
        constexpr std::uint32_t kRecord = 'LORE';
        constexpr std::uint32_t kVersion = 2;  // 2: the text page

        struct Note
        {
            std::uint8_t design{ 0 };  // the figure (kFigures), or kWholeBase + a whole note (kWholes)
            std::uint8_t text{ 0 };    // the text page (kTexts) a figure is set into
            std::string  letters;  // A-Z, one per spot
            bool         read{ false };
        };

        bool Valid(const Note& a_note)
        {
            return WholeOf(a_note.design) || (a_note.design < std::size(kFigures) && a_note.text < std::size(kTexts));
        }

        std::string Describe(const Note& a_note)
        {
            if (const auto* whole = WholeOf(a_note.design)) {
                return whole->name;
            }
            return std::format("{} on {}", kFigures[a_note.design].name, kTexts[a_note.text].name);
        }

        std::mutex                             g_lock;
        std::unordered_map<RE::FormID, Note>   g_notes;
        DBF_API::IFramework1*                  g_dbf = nullptr;
        RE::TESObjectBOOK*                     g_blank = nullptr;

        bool Debug() { return Settings::Get().debug; }

        std::mt19937& Rng()
        {
            static std::mt19937 rng{ std::random_device{}() };
            return rng;
        }

        // Mage Script letters the player does not know, and no unread note promises already.
        std::string Unknown()
        {
            auto*                    trf = Tomes::Trf();
            std::unordered_set<char> promised;
            {
                std::scoped_lock lock(g_lock);
                for (const auto& [id, note] : g_notes) {
                    if (!note.read) {
                        promised.insert(note.letters.begin(), note.letters.end());
                    }
                }
            }
            std::string out;
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                if (!promised.contains(letter) && !(trf && trf->IsMastered(TRF_API::kMageScript, static_cast<std::uint32_t>(letter)))) {
                    out.push_back(letter);
                }
            }
            return out;
        }

        // A drawing and its letters: as many unknown letters as it has spots (a drawing that fits
        // what is left to learn); nothing left, a single letter already known (it teaches nothing).
        Note Choose()
        {
            auto unknown = Unknown();
            std::ranges::shuffle(unknown, Rng());
            const int        left = static_cast<int>(unknown.size());
            std::vector<int> fits, weights;
            for (int i = 0; i < static_cast<int>(std::size(kFigures)); ++i) {
                if (kFigures[i].count <= std::max(left, 1)) {
                    fits.push_back(i);
                    weights.push_back(Weight(kFigures[i].name));
                }
            }
            for (int i = 0; i < static_cast<int>(std::size(kWholes)); ++i) {
                if (kWholes[i].count <= std::max(left, 1)) {
                    fits.push_back(kWholeBase + i);
                    weights.push_back(Weight(kWholes[i].name));
                }
            }
            Note note;
            if (fits.empty()) {
                return note;
            }
            std::discrete_distribution<int> pick(weights.begin(), weights.end());
            note.design = static_cast<std::uint8_t>(fits[pick(Rng())]);
            const auto* whole = WholeOf(note.design);
            // any text page whose box holds the figure (its letters readable), at random
            std::vector<int> pages;
            for (int i = 0; !whole && i < static_cast<int>(std::size(kTexts)); ++i) {
                if (kTexts[i].note.box >= kFigures[note.design].minBox) {
                    pages.push_back(i);
                }
            }
            note.text = static_cast<std::uint8_t>(pages.empty() ? 0 : pages[std::uniform_int_distribution<std::size_t>(0, pages.size() - 1)(Rng())]);
            const auto count = static_cast<std::size_t>(whole ? whole->count : kFigures[note.design].count);
            if (left > 0) {
                note.letters = unknown.substr(0, count);
            } else {
                note.letters = std::string(1, static_cast<char>('A' + std::uniform_int_distribution<int>(0, 25)(Rng())));
            }
            return note;
        }

        void Sync(RE::FormID a_id);  // to Side Notes (below)

        // Main thread: a new note (created book), its drawing and letters recorded. 0: not made.
        RE::TESObjectBOOK* Make()
        {
            if (!g_dbf || !g_blank) {
                return nullptr;
            }
            const auto note = Choose();
            const auto id = g_dbf->CreateBook(g_blank->GetFormID(), kTitle);  // looks like the Mage's Note
            auto*      book = id != 0 ? RE::TESForm::LookupByID<RE::TESObjectBOOK>(id) : nullptr;
            if (!book) {
                logger::error("Lore notes: a note could not be made");
                return nullptr;
            }
            g_dbf->SetAccess(id, DBF_API::Access::kReadOnly);  // a drawing, not a page to write on
            {
                std::scoped_lock lock(g_lock);
                g_notes[id] = note;
            }
            logger::info("Lore notes: {:08X} made: {} with {}", id, Describe(note), note.letters);
            Sync(id);
            return book;
        }

        void Refresh(RE::PlayerCharacter* a_player, const RE::TESBoundObject* a_item)
        {
            RE::SendUIMessage::SendInventoryUpdateMessage(a_player, a_item);
            auto* ui = RE::UI::GetSingleton();
            if (!ui) {
                return;
            }
            const auto menu = ui->GetMenu<RE::InventoryMenu>();  // an open inventory shows the change
            if (auto* list = menu ? menu->GetRuntimeData().itemList : nullptr) {
                list->Update(a_player);
            }
        }

        // Main thread: the Mage's Notes just taken become notes of their own (quietly: the pickup
        // already said "Mage's Note added").
        void Turn(std::int32_t a_count)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !g_blank) {
                return;
            }
            const auto counts = player->GetInventoryCounts([](RE::TESBoundObject& a_object) { return &a_object == g_blank; });
            const auto it = counts.find(g_blank);
            const auto have = it == counts.end() ? 0 : it->second;
            const auto n = std::min(a_count, have);
            if (n <= 0) {
                return;
            }
            player->RemoveItem(g_blank, n, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
            Refresh(player, g_blank);
            for (std::int32_t i = 0; i < n; ++i) {
                if (auto* book = Make()) {
                    player->AddObjectToContainer(book, nullptr, 1, nullptr);
                    Refresh(player, book);
                }
            }
        }

        // What DBF draws for a note in one shape (a_page: laid on a book's page; else read on its own): the
        // picture, a figure layer set into its text page's box (none for a whole note), and the letters in
        // their spots: the glyphs, and their Latin letters (a_latin).
        struct Picture
        {
            const char*                     image{ nullptr };
            float                           width{ 0 };
            float                           height{ 0 };
            std::optional<DBF_API::PictureLayer> layer;
            std::vector<DBF_API::PageMark2> marks;
        };

        Picture PictureOf(const Note& a_note, bool a_page, bool a_latin)
        {
            Picture                    out;
            const std::array<Spot, 8>* spots = nullptr;
            int                        count = 0;
            float                      k = 1.0f, ox = 0.0f, oy = 0.0f;
            if (const auto* whole = WholeOf(a_note.design)) {
                const auto& l = a_page ? whole->page : whole->note;
                out.image = l.image;
                out.width = l.width;
                out.height = l.height;
                spots = &l.spots;
                count = whole->count;
            } else {
                const auto& figure = kFigures[a_note.design];
                const auto& l = a_page ? kTexts[a_note.text].page : kTexts[a_note.text].note;
                out.image = l.image;
                out.width = l.width;
                out.height = l.height;
                out.layer = DBF_API::PictureLayer{ figure.image, l.boxX, l.boxY, l.box, l.box };
                spots = &figure.spots;
                count = figure.count;
                k = l.box / kFigureSize;
                ox = l.boxX;
                oy = l.boxY;
            }
            const auto place = [&](const std::array<float, 4>& r) {
                return std::array<float, 4>{ ox + r[0] * k, oy + r[1] * k, r[2] * k, r[3] * k };
            };
            for (std::size_t i = 0; i < a_note.letters.size() && i < static_cast<std::size_t>(count); ++i) {
                const auto letter = static_cast<std::uint32_t>(static_cast<unsigned char>(a_note.letters[i]));
                const auto g = place((*spots)[i].glyph);
                const auto l = place((*spots)[i].latin);
                out.marks.push_back({ g[0], g[1], g[2], g[3], letter, 0, kGlyphInk });
                if (a_latin) {
                    out.marks.push_back({ l[0], l[1], l[2], l[3], letter, 1, kLatinInk });
                }
            }
            return out;
        }

        const char* kFonts[] = { "$MageScriptFont", "$HandwrittenFont" };

        SideNotes_API::ISideNotes1* g_sideNotes = nullptr;
        constexpr auto              kCodexPrefix = "SpellScribe:MageNote:";

        // A note handed to Side Notes (if installed): browsed with the notes (Shift+click) on any book while
        // the player carries it, laid on the page as the codex is. One not read yet shows its glyphs only:
        // its letters are learned by reading it. Any thread.
        void Sync(RE::FormID a_id)
        {
            if (!g_sideNotes) {
                return;
            }
            const auto          key = std::format("{}{:08X}", kCodexPrefix, a_id);
            std::optional<Note> note;
            {
                std::scoped_lock lock(g_lock);
                if (const auto it = g_notes.find(a_id); it != g_notes.end()) {
                    note = it->second;
                }
            }
            if (!note || !Valid(*note)) {
                g_sideNotes->RemoveCodex(key.c_str());
                return;
            }
            const auto                       pic = PictureOf(*note, true, note->read);  // laid on a book's page
            std::vector<SideNotes_API::Mark> marks;
            for (const auto& m : pic.marks) {
                marks.push_back({ m.x, m.y, m.width, m.height, m.letter, m.font, m.color });
            }
            SideNotes_API::Layer layer;
            if (pic.layer) {
                layer = { pic.layer->image, pic.layer->x, pic.layer->y, pic.layer->width, pic.layer->height };
            }
            SideNotes_API::Codex codex;
            codex.image = pic.image;
            codex.width = pic.width;
            codex.height = pic.height;
            codex.layers = pic.layer ? &layer : nullptr;
            codex.layerCount = pic.layer ? 1 : 0;
            codex.marks = marks.data();
            codex.markCount = static_cast<std::int32_t>(marks.size());
            codex.fonts = kFonts;
            codex.fontCount = 2;
            codex.color = kGlyphInk;
            codex.item = a_id;  // while carried, on the note's own model
            g_sideNotes->RegisterCodex(key.c_str(), codex);
        }

        void SyncAll()
        {
            if (!g_sideNotes) {
                return;
            }
            g_sideNotes->RemoveCodices(kCodexPrefix);  // the last save's
            std::vector<RE::FormID> ids;
            {
                std::scoped_lock lock(g_lock);
                for (const auto& [id, note] : g_notes) {
                    ids.push_back(id);
                }
            }
            for (const auto id : ids) {
                Sync(id);
            }
        }

        // The note read: its drawing with the glyphs and their Latin letters; the letters taught.
        void Show(RE::FormID a_book)
        {
            Note note;
            {
                std::scoped_lock lock(g_lock);
                const auto       it = g_notes.find(a_book);
                if (it == g_notes.end()) {
                    return;
                }
                note = it->second;
                it->second.read = true;
            }
            if (!note.read) {
                Sync(a_book);  // browsed with its Latin letters from now on
            }
            if (!Valid(note)) {
                return;
            }
            const auto pic = PictureOf(note, false, true);  // the note's own page
            const bool ok = g_dbf->ShowPagePicture3(0, pic.image, pic.width, pic.height, pic.layer ? &*pic.layer : nullptr, pic.layer ? 1 : 0,
                pic.marks.data(), static_cast<std::int32_t>(pic.marks.size()), kFonts, 2, kGlyphInk, false);
            if (Debug()) {
                logger::info("Lore notes: {:08X} read ({} with {}): {}", a_book, Describe(note), note.letters, ok);
            }
            auto* trf = Tomes::Trf();
            if (!trf || trf->Version() < 3) {
                logger::warn("Lore notes: the Transcription Framework is too old to teach letters (API 3 needed)");
                return;
            }
            for (const char letter : note.letters) {
                trf->MasterLetter(TRF_API::kMageScript, static_cast<std::uint32_t>(static_cast<unsigned char>(letter)));  // false if known
            }
        }

        void OnBookEvent(DBF_API::Event a_event, std::uint32_t a_book, void*)
        {
            if (a_event == DBF_API::Event::kBookOpened && a_book != 0) {
                Show(a_book);  // a Mage's note read
            }
        }

        class PickupSink : public RE::BSTEventSink<RE::TESContainerChangedEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::TESContainerChangedEvent* a_event, RE::BSTEventSource<RE::TESContainerChangedEvent>*) override
            {
                if (a_event && g_blank && a_event->newContainer == 0x14 && a_event->baseObj == g_blank->GetFormID() && a_event->itemCount > 0) {
                    const auto count = a_event->itemCount;
                    SKSE::GetTaskInterface()->AddTask([count] { Turn(count); });
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };
        PickupSink g_pickupSink;

        // The note's list joins a vanilla loot list, kept in level order (level 1: before the others).
        bool Inject(RE::TESLevItem* a_list, RE::TESForm* a_loot)
        {
            auto&      entries = a_list->entries;
            const auto n = static_cast<std::size_t>(a_list->numEntries);
            if (n != entries.size() || n >= 255) {
                return false;
            }
            for (const auto& entry : entries) {
                if (entry.form == a_loot) {
                    return true;  // already there
                }
            }
            entries.resize(n + 1);
            std::size_t at = 0;
            while (at < n && entries[at].level <= 1) {
                ++at;
            }
            for (std::size_t i = n; i > at; --i) {
                entries[i] = entries[i - 1];
            }
            entries[at] = RE::LEVELED_OBJECT{ a_loot, 1, 1, 0, nullptr };
            a_list->numEntries = static_cast<std::uint8_t>(n + 1);
            return true;
        }
    }

    void Connect()
    {
        DBF_API::Request request;
        SKSE::GetMessagingInterface()->Dispatch(DBF_API::kRequestMessage, &request, sizeof(request), DBF_API::kPluginName);
        g_dbf = request.api;
        if (!g_dbf || g_dbf->Version() < 7) {
            logger::warn("Lore notes: need the Dynamic Book Framework (API 7)");
            g_dbf = nullptr;
        }
        SideNotes_API::Request notes;
        SKSE::GetMessagingInterface()->Dispatch(SideNotes_API::kRequestMessage, &notes, sizeof(notes), SideNotes_API::kPluginName);
        g_sideNotes = notes.api;  // nullptr: the notes are read, not browsed
    }

    void Setup()
    {
        auto* data = RE::TESDataHandler::GetSingleton();
        g_blank = data ? data->LookupForm<RE::TESObjectBOOK>(kBlankNote, kPlugin) : nullptr;
        auto* loot = data ? data->LookupForm<RE::TESLevItem>(kNoteLoot, kPlugin) : nullptr;
        auto* rare = data ? data->LookupForm<RE::TESLevItem>(kNoteLootRare, kPlugin) : nullptr;
        if (!g_dbf || !g_blank || !loot || !rare) {
            logger::warn("Lore notes: off ({})", !g_dbf ? "no Dynamic Book Framework" : "SpellScribe.esp is not loaded");
            return;
        }
        g_dbf->AddListener(OnBookEvent, nullptr);
        if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) {
            events->AddEventSink<RE::TESContainerChangedEvent>(&g_pickupSink);
        }
        const auto& settings = Settings::Get();
        if (!settings.loreNotes) {
            logger::info("Lore notes: not among the loot (off in the settings)");
            return;
        }
        loot->chanceNone = static_cast<std::int8_t>(100 - std::min<std::uint32_t>(settings.loreNoteChance, 100));
        int joined = 0;
        for (const auto id : kMageLoot) {
            if (auto* list = RE::TESForm::LookupByID<RE::TESLevItem>(id); list && Inject(list, loot)) {
                ++joined;
            } else {
                logger::warn("Lore notes: loot list {:08X} not joined", id);
            }
        }
        // chests: their base contents get the list (a chest rolls it when it is filled: new ones, or at a reset)
        rare->chanceNone = static_cast<std::int8_t>(100 - std::min<std::uint32_t>(settings.loreNoteChestChance, 100));
        const auto stock = [](RE::FormID a_chest, RE::TESBoundObject* a_item, std::int32_t a_count) {
            auto* chest = RE::TESForm::LookupByID<RE::TESObjectCONT>(a_chest);
            return chest && (chest->GetObjectCount(a_item) > 0 || chest->AddObjectToContainer(a_item, a_count, nullptr));
        };
        int chests = 0;
        for (const auto id : kMageChests) {
            chests += stock(id, loot, 1) ? 1 : 0;
        }
        for (const auto id : kBossChests) {
            chests += stock(id, rare, 1) ? 1 : 0;
        }
        logger::info("Lore notes: among {} mage loot lists ({}%), in {} chests ({}% in mage lairs, {}% in other boss chests)", joined,
            settings.loreNoteChance, chests, settings.loreNoteChance, settings.loreNoteChestChance);
    }

    // Urag's stock (his chest's base contents, restocked from it): Mage's notes once "Shalidor's Insights"
    // is done in this game, none before. Not saved: set again on every load.
    void UpdateUrag()
    {
        auto* chest = RE::TESForm::LookupByID<RE::TESObjectCONT>(kUragChest);
        if (!chest || !g_blank) {
            return;
        }
        const bool sells = Settings::Get().loreNotes && Codex::InsightsDone();
        const auto have = chest->GetObjectCount(g_blank);
        if (sells && have == 0) {
            chest->AddObjectToContainer(g_blank, 2, nullptr);
        } else if (!sells && have > 0) {
            chest->RemoveObjectFromContainer(g_blank, have);
        }
        if (Debug()) {
            logger::info("Lore notes: Urag {}", sells ? "sells them" : "does not sell them yet");
        }
    }

    void OnGameLoaded()
    {
        {
            std::scoped_lock lock(g_lock);
            std::erase_if(g_notes, [](const auto& a_entry) { return !RE::TESForm::LookupByID<RE::TESObjectBOOK>(a_entry.first); });
        }
        SyncAll();
        UpdateUrag();
    }

    void OnInsightsDone()
    {
        UpdateUrag();  // his restocks
        if (!Settings::Get().loreNotes || !g_blank) {
            return;
        }
        // and two on his shelf now, not at the next restock (if he has none there)
        auto* chest = RE::TESForm::LookupByID<RE::TESObjectREFR>(kUragChestRef);
        if (!chest) {
            return;
        }
        const auto counts = chest->GetInventoryCounts([](RE::TESBoundObject& a_object) { return &a_object == g_blank; });
        if (const auto it = counts.find(g_blank); it == counts.end() || it->second <= 0) {
            chest->AddObjectToContainer(g_blank, nullptr, 2, nullptr);
            logger::info("Lore notes: Urag now sells Mage's notes");
        }
    }

    void GiveTestNote()
    {
        SKSE::GetTaskInterface()->AddTask([] {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (auto* book = player ? Make() : nullptr) {
                player->AddObjectToContainer(book, nullptr, 1, nullptr);
                RE::SendHUDMessage::ShowInventoryChangeMessage(book, 1, true, true);
                Refresh(player, book);
            }
        });
    }

    // record v2: u32 count; per note: u32 form, u8 figure (100+: a whole note), u8 text page, u8 read, u8 letters, letters
    // (v1: no text page: one is given by the form's number)
    void Save(SKSE::SerializationInterface* a_intfc)
    {
        std::scoped_lock lock(g_lock);
        if (g_notes.empty() || !a_intfc->OpenRecord(kRecord, kVersion)) {
            return;
        }
        a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_notes.size()));
        for (const auto& [id, note] : g_notes) {
            a_intfc->WriteRecordData(id);
            a_intfc->WriteRecordData(note.design);
            a_intfc->WriteRecordData(note.text);
            a_intfc->WriteRecordData(static_cast<std::uint8_t>(note.read ? 1 : 0));
            a_intfc->WriteRecordData(static_cast<std::uint8_t>(note.letters.size()));
            a_intfc->WriteRecordData(note.letters.data(), static_cast<std::uint32_t>(note.letters.size()));
        }
    }

    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t)
    {
        if (a_type != kRecord || (a_version != 1 && a_version != kVersion)) {
            return;
        }
        std::scoped_lock lock(g_lock);
        std::uint32_t    count = 0;
        a_intfc->ReadRecordData(count);
        for (std::uint32_t i = 0; i < count; ++i) {
            RE::FormID   stored = 0, id = 0;
            std::uint8_t design = 0, text = 0, read = 0, length = 0;
            a_intfc->ReadRecordData(stored);
            a_intfc->ReadRecordData(design);
            if (a_version >= 2) {
                a_intfc->ReadRecordData(text);
            } else {
                text = static_cast<std::uint8_t>(stored % std::size(kTexts));  // v1 notes: a text page of their own
                if (design == 2) {
                    design = kWholeBase;  // v1's Orrery (third): drawn whole again
                }
            }
            a_intfc->ReadRecordData(read);
            a_intfc->ReadRecordData(length);
            std::string letters(length, '\0');
            if (length > 0) {
                a_intfc->ReadRecordData(letters.data(), length);
            }
            if (Note note{ design, text, std::move(letters), read != 0 }; a_intfc->ResolveFormID(stored, id) && Valid(note)) {
                g_notes[id] = std::move(note);
            }
        }
    }

    void Revert()
    {
        std::scoped_lock lock(g_lock);
        g_notes.clear();
    }
}
