#include "engine/Codex.h"

#include "DynamicBookFrameworkAPI.h"
#include "SideNotesAPI.h"
#include "Settings.h"
#include "engine/LoreNotes.h"
#include "engine/Tomes.h"

namespace engine::Codex
{
    namespace
    {
        // The two key sheets (tools/notes/designs.py), the player's pick (Settings codexStyle); each serves the
        // codex read on its own and laid on a book's page alike. PNGs: registered under their paths (DBF 10j).
        namespace classic
        {
#define CODEX_CLASSIC
#include "core/CodexKey.inc"
#undef CODEX_CLASSIC
        }
        namespace fibonacci
        {
#define CODEX_FIBONACCI
#include "core/CodexKey.inc"
#undef CODEX_FIBONACCI
        }

        template <class Sheet>
        void RegisterSheet(TRF_API::ITranscription1* a_trf)
        {
            a_trf->RegisterCodex(TRF_API::kMageScript, Sheet::kImage, Sheet::kImageWidth, Sheet::kImageHeight, Sheet::kSpots,
                static_cast<std::int32_t>(std::size(Sheet::kSpots)));
            if (a_trf->Version() >= 4) {
                a_trf->RegisterCodexPage(TRF_API::kMageScript, Sheet::kImage, Sheet::kImageWidth, Sheet::kImageHeight, Sheet::kSpots,
                    static_cast<std::int32_t>(std::size(Sheet::kSpots)));
            }
        }

        struct Classic
        {
            static constexpr auto& kImage = classic::kImage;
            static constexpr auto& kImageWidth = classic::kImageWidth;
            static constexpr auto& kImageHeight = classic::kImageHeight;
            static constexpr auto& kSpots = classic::kSpots;
        };
        struct Fibonacci
        {
            static constexpr auto& kImage = fibonacci::kImage;
            static constexpr auto& kImageWidth = fibonacci::kImageWidth;
            static constexpr auto& kImageHeight = fibonacci::kImageHeight;
            static constexpr auto& kSpots = fibonacci::kSpots;
        };

        void RegisterStyle(TRF_API::ITranscription1* a_trf)
        {
            if (Settings::Get().codexStyle == 1) {
                RegisterSheet<Fibonacci>(a_trf);
            } else {
                RegisterSheet<Classic>(a_trf);
            }
        }
        constexpr auto          kTitle = "Mage Script Codex";
        constexpr auto          kQuest = "MGR21";  // Shalidor's Insights (Urag gro-Shub, radiant)
        constexpr std::uint16_t kQuestDone = 200;
        constexpr std::uint32_t kRecord = 'CODX';

        DBF_API::IFramework1*   g_dbf = nullptr;
        constexpr std::uint32_t kInk = 0x4A2E1C;  // the Transcription Framework's brown (the codex read)
        bool                    g_sideNotes = false;  // Side Notes installed: it browses the codex (no tome page then)

        // The sheet on the right page of the open book, its mastered letters written in (UI thread).
        template <class Sheet>
        void ShowSheet(TRF_API::ITranscription1* a_trf)
        {
            std::vector<DBF_API::PageMark> marks;
            for (const auto& spot : Sheet::kSpots) {
                if (a_trf->IsMastered(TRF_API::kMageScript, spot.letter)) {
                    marks.push_back({ spot.x, spot.y, spot.width, spot.height, spot.letter });
                }
            }
            const bool ok = g_dbf->ShowPagePicture(1, Sheet::kImage, Sheet::kImageWidth, Sheet::kImageHeight, marks.data(),
                static_cast<std::int32_t>(marks.size()), "$HandwrittenFont", kInk, false);
            if (Settings::Get().debug) {
                logger::info("Codex: on the tome's right page with {} letters: {}", marks.size(), ok);
            }
        }

        std::atomic<RE::FormID> g_book{ 0 };

        RE::TESQuest* Quest()
        {
            static RE::TESQuest* quest = [] {
                auto* q = RE::TESForm::LookupByEditorID<RE::TESQuest>(kQuest);
                if (auto* data = RE::TESDataHandler::GetSingleton(); !q && data) {
                    for (auto* candidate : data->GetFormArray<RE::TESQuest>()) {  // editor ID not in the global map
                        if (candidate && candidate->GetFormEditorID() && std::string_view(candidate->GetFormEditorID()) == kQuest) {
                            q = candidate;
                            break;
                        }
                    }
                }
                if (!q) {
                    logger::warn("Codex: quest {} not found: the codex can only be given from the settings page", kQuest);
                }
                return q;
            }();
            return quest;
        }

        bool QuestDone()
        {
            const auto* quest = Quest();
            return quest && (quest->IsCompleted() || quest->GetCurrentStageID() >= kQuestDone);
        }

        bool ContainsNoCase(std::string_view a_text, std::string_view a_part)
        {
            const auto lower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
            return !std::ranges::search(a_text, a_part, {}, lower, lower).empty();
        }

        // A plain note of the base game to look like (Note01, 00015475): found by its model, since the
        // book data does not tell notes apart (TESObjectBOOK::IsNoteScroll never matches; the type byte
        // is 0 for every vanilla book). Its reading model is the folding note the codex is laid as.
        const RE::TESObjectBOOK* NoteLook()
        {
            static const RE::TESObjectBOOK* look = [] {
                const RE::TESObjectBOOK* pick = nullptr;
                auto*                    data = RE::TESDataHandler::GetSingleton();
                if (!data) {
                    return pick;
                }
                for (auto* book : data->GetFormArray<RE::TESObjectBOOK>()) {
                    const auto* file = book ? book->GetFile(0) : nullptr;
                    const char* model = book ? book->GetModel() : nullptr;
                    if (!file || !ContainsNoCase(file->GetFilename(), "Skyrim.esm") || book->TeachesSpell() || !model || !*model) {
                        continue;
                    }
                    const std::string_view path = model;
                    if (ContainsNoCase(path, "note") && !ContainsNoCase(path, "scroll") && !ContainsNoCase(path, "journal") &&
                        (!pick || book->GetFormID() < pick->GetFormID())) {
                        pick = book;
                    }
                }
                if (!pick) {
                    logger::error("Codex: no note in Skyrim.esm to look like");
                }
                return pick;
            }();
            return look;
        }

        void Tell()
        {
            if (auto* trf = Tomes::Trf(); trf && trf->Version() >= 2) {
                trf->SetCodexBook(TRF_API::kMageScript, g_book);
            }
        }

        // Main thread.
        void Give(const char* a_message)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!g_dbf || !player || g_book != 0) {
                return;
            }
            const auto* look = NoteLook();
            if (!look) {
                return;
            }
            const auto id = g_dbf->CreateBook(look->GetFormID(), kTitle);
            auto*      book = id != 0 ? RE::TESForm::LookupByID<RE::TESObjectBOOK>(id) : nullptr;
            if (!book) {
                logger::error("Codex: the note could not be made");
                return;
            }
            g_book = id;
            g_dbf->SetAccess(id, DBF_API::Access::kReadOnly);
            player->AddObjectToContainer(book, nullptr, 1, nullptr);
            Tell();
            RE::SendHUDMessage::ShowInventoryChangeMessage(book, 1, true, true);  // as picking it up: "<name> added", its sound
            RE::SendUIMessage::SendInventoryUpdateMessage(player, book);          // an open inventory shows it
            if (a_message) {
                RE::SendHUDMessage::ShowHUDMessage(a_message);
            }
            logger::info("Codex: given ({:08X}, looks like {:08X} '{}')", id, look->GetFormID(), look->GetModel());
        }

        // A first test build made the codex without a look (it crashed when read) and kept it
        // elsewhere: such copies leave the inventory.
        void RemoveStrays()
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!g_dbf || !player) {
                return;
            }
            const auto ours = g_book.load();
            const auto stray = [ours](RE::TESBoundObject& a_object) {
                return a_object.GetFormType() == RE::FormType::Book && a_object.GetFormID() != ours && g_dbf->IsCreatedBook(a_object.GetFormID()) &&
                       a_object.GetName() && std::string_view(a_object.GetName()) == kTitle;
            };
            for (const auto& [object, count] : player->GetInventoryCounts(stray)) {
                if (object && count > 0) {
                    player->RemoveItem(object, count, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
                    RE::SendUIMessage::SendInventoryUpdateMessage(player, object);
                    logger::info("Codex: removed a stray copy {:08X}", object->GetFormID());
                }
            }
        }

        class QuestSink : public RE::BSTEventSink<RE::TESQuestStageEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::TESQuestStageEvent* a_event, RE::BSTEventSource<RE::TESQuestStageEvent>*) override
            {
                const auto* quest = Quest();
                if (a_event && quest && a_event->formID == quest->GetFormID() && a_event->stage >= kQuestDone) {
                    SKSE::GetTaskInterface()->AddTask([] {
                        if (g_book == 0) {
                            Give("Urag has copied out Shalidor's key to the Mage Script for you.");
                        }
                        LoreNotes::OnInsightsDone();  // the Arcanaeum sells Mage's notes from now on
                    });
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };
        QuestSink g_questSink;
    }

    void Connect()
    {
        DBF_API::Request request;
        SKSE::GetMessagingInterface()->Dispatch(DBF_API::kRequestMessage, &request, sizeof(request), DBF_API::kPluginName);
        g_dbf = request.api;
        if (!g_dbf) {
            logger::warn("Dynamic Book Framework not found: no Mage Script Codex");
        }
        SideNotes_API::Request notes;
        SKSE::GetMessagingInterface()->Dispatch(SideNotes_API::kRequestMessage, &notes, sizeof(notes), SideNotes_API::kPluginName);
        g_sideNotes = notes.api != nullptr;
        if (g_sideNotes) {
            logger::info("Codex: Side Notes browses it with the notes");
        } else {
            logger::info("Codex: no Side Notes: shown on a tome puzzle's right page");
        }
    }

    bool SideNotesInstalled() { return g_sideNotes; }

    void ShowOnTome()
    {
        if (g_sideNotes || !g_dbf || !Settings::Get().codexOnTome) {
            return;
        }
        SKSE::GetTaskInterface()->AddUITask([] {
            auto* trf = Tomes::Trf();
            if (!trf || !Carried() || g_dbf->GetOpenBook() == 0 || trf->GetActivePuzzle() != g_dbf->GetOpenBook()) {
                return;  // not carried, or no puzzle up
            }
            if (Settings::Get().codexStyle == 1) {
                ShowSheet<Fibonacci>(trf);
            } else {
                ShowSheet<Classic>(trf);
            }
        });
    }

    void Setup()
    {
        auto* trf = Tomes::Trf();
        if (!trf || trf->Version() < 2 || !g_dbf) {
            logger::warn("Codex: needs the Transcription Framework (API 2) and the Dynamic Book Framework");
            return;
        }
        RegisterStyle(trf);
        if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) {
            events->AddEventSink<RE::TESQuestStageEvent>(&g_questSink);
        }
        Quest();  // looked up once, logged if missing
    }

    void ApplyStyle()
    {
        auto* trf = Tomes::Trf();
        if (trf && trf->Version() >= 2 && g_dbf) {
            RegisterStyle(trf);  // the next opened book shows it
        }
    }

    void OnGameLoaded()
    {
        if (!g_dbf) {
            return;
        }
        if (g_book != 0 && !RE::TESForm::LookupByID<RE::TESObjectBOOK>(g_book)) {
            g_book = 0;  // gone with the save it was made in
        }
        RemoveStrays();
        Tell();
        if (g_book == 0 && QuestDone()) {
            Give("Among your papers: Shalidor's key to the Mage Script, as Urag copied it out.");
        }
    }

    RE::FormID Book() { return g_book; }

    bool InsightsDone() { return QuestDone(); }

    bool Carried()
    {
        auto*      player = RE::PlayerCharacter::GetSingleton();
        const auto id = g_book.load();
        auto*      book = id != 0 ? RE::TESForm::LookupByID<RE::TESBoundObject>(id) : nullptr;
        if (!player || !book) {
            return false;
        }
        const auto counts = player->GetInventoryCounts([book](RE::TESBoundObject& a_object) { return &a_object == book; });
        const auto it = counts.find(book);
        return it != counts.end() && it->second > 0;
    }

    void GiveNow()
    {
        SKSE::GetTaskInterface()->AddTask([] { Give("You now carry the Mage Script Codex."); });
    }

    void Save(SKSE::SerializationInterface* a_intfc)
    {
        const RE::FormID id = g_book;
        if (id != 0 && a_intfc->OpenRecord(kRecord, 1)) {
            a_intfc->WriteRecordData(&id, sizeof(id));
        }
    }

    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
    {
        RE::FormID stored = 0;
        if (a_type != kRecord || a_version != 1 || a_length != sizeof(stored) || a_intfc->ReadRecordData(&stored, sizeof(stored)) != sizeof(stored)) {
            return;
        }
        RE::FormID id = 0;
        if (a_intfc->ResolveFormID(stored, id)) {
            g_book = id;
        }
    }

    void Revert() { g_book = 0; }
}
