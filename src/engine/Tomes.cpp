#include "engine/Tomes.h"

#include "engine/Codex.h"
#include "engine/MagickaBar.h"
#include "engine/Strain.h"

#include "Settings.h"
#include "core/DescIni.h"
#include "core/Incantation.h"
#include "core/Scribe.h"

namespace engine::Tomes
{
    namespace
    {
        struct Tome
        {
            RE::SpellItem* spell{ nullptr };
            Info           info;
        };

        TRF_API::ITranscription1*             g_trf = nullptr;
        std::mutex                            g_lock;
        std::unordered_map<RE::FormID, Tome>  g_tomes;

        core::School SchoolOf(RE::ActorValue a_skill)
        {
            switch (a_skill) {
            case RE::ActorValue::kAlteration: return core::School::kAlteration;
            case RE::ActorValue::kConjuration: return core::School::kConjuration;
            case RE::ActorValue::kDestruction: return core::School::kDestruction;
            case RE::ActorValue::kIllusion: return core::School::kIllusion;
            case RE::ActorValue::kRestoration: return core::School::kRestoration;
            default: return core::School::kOther;
            }
        }

        bool NameHas(std::string_view a_name, std::string_view a_word)
        {
            return a_name.find(a_word) != std::string_view::npos;
        }

        core::Theme ThemeOf(const RE::EffectSetting* a_effect, core::School a_school, std::string_view a_spellName)
        {
            using A = RE::EffectSetting::Archetype;
            switch (a_effect->GetArchetype()) {
            case A::kSummonCreature: return core::Theme::kSummon;
            case A::kReanimate: return core::Theme::kReanimate;
            case A::kBoundWeapon: return core::Theme::kBoundWeapon;
            case A::kSoulTrap: return core::Theme::kSoulTrap;
            case A::kCommandSummoned: return core::Theme::kCommand;
            case A::kBanish: return core::Theme::kBanish;
            case A::kCalm: return core::Theme::kCalm;
            case A::kDemoralize: return core::Theme::kFear;
            case A::kFrenzy: return core::Theme::kFrenzy;
            case A::kRally: return core::Theme::kCourage;
            case A::kInvisibility: return core::Theme::kInvisibility;
            case A::kNightEye: return core::Theme::kNightEye;
            case A::kGuide: return core::Theme::kGuide;
            case A::kCureDisease:
            case A::kCurePoison:
            case A::kCureParalysis: return core::Theme::kCure;
            case A::kCloak: return core::Theme::kCloak;
            case A::kLight: return core::Theme::kLight;
            case A::kDetectLife: return core::Theme::kDetect;
            case A::kTelekinesis: return core::Theme::kTelekinesis;
            case A::kParalysis: return core::Theme::kParalysis;
            case A::kTurnUndead: return core::Theme::kTurnUndead;
            case A::kSlowTime: return core::Theme::kSlowTime;
            case A::kEtherealize: return core::Theme::kEtherealize;
            case A::kSpawnHazard: return core::Theme::kWall;
            default: break;
            }
            // by name (vanilla's English names; mods mostly follow them)
            if (NameHas(a_spellName, "Rune")) {
                return core::Theme::kRune;
            }
            if (NameHas(a_spellName, "Wall")) {
                return core::Theme::kWall;
            }
            if (NameHas(a_spellName, "Cloak")) {
                return core::Theme::kCloak;
            }
            // value modifiers: what they change
            switch (a_effect->data.primaryAV) {
            case RE::ActorValue::kHealth:
            case RE::ActorValue::kMagicka:
            case RE::ActorValue::kStamina:
                return a_effect->IsDetrimental() ? core::Theme::kDamage : core::Theme::kHeal;
            case RE::ActorValue::kDamageResist: return core::Theme::kArmor;
            case RE::ActorValue::kWardPower: return core::Theme::kWard;
            case RE::ActorValue::kMovementNoiseMult: return core::Theme::kMuffle;
            case RE::ActorValue::kWaterBreathing: return core::Theme::kWaterBreathing;
            default: break;
            }
            if (a_school == core::School::kDestruction) {
                return core::Theme::kDamage;
            }
            return core::Theme::kGeneric;
        }

        core::SpellTraits TraitsOf(RE::SpellItem* a_spell)
        {
            core::SpellTraits traits;
            const char*       name = a_spell->GetName() ? a_spell->GetName() : "";
            const auto*       file = a_spell->GetFile(0);
            traits.name = name;
            traits.seed = core::Seed(std::format("{}:{:X}", file ? file->GetFilename() : std::string_view("?"), a_spell->GetLocalFormID()));
            traits.delivery = static_cast<core::Delivery>(std::min(static_cast<int>(a_spell->GetDelivery()), 4));
            auto* item = a_spell->GetCostliestEffectItem();
            if (!item || !item->baseEffect) {
                return traits;
            }
            const auto* effect = item->baseEffect;
            traits.school = SchoolOf(effect->GetMagickSkill());
            traits.level = core::LevelFromSkill(effect->GetMinimumSkillLevel());
            traits.area = item->GetArea() > 0;
            switch (effect->data.resistVariable) {
            case RE::ActorValue::kResistFire: traits.element = core::Element::kFire; break;
            case RE::ActorValue::kResistFrost: traits.element = core::Element::kFrost; break;
            case RE::ActorValue::kResistShock: traits.element = core::Element::kShock; break;
            default: break;
            }
            traits.theme = ThemeOf(effect, traits.school, name);
            return traits;
        }

        // What the magic menu shows: the spell's own description, else its main effect's.
        std::string DescriptionOf(RE::SpellItem* a_spell)
        {
            RE::BSString text;
            a_spell->GetDescription(text, a_spell);
            std::string out = text.c_str() ? text.c_str() : "";
            if (out.find_first_not_of(" \t\r\n") == std::string::npos) {
                const auto* item = a_spell->GetCostliestEffectItem();
                out = item && item->baseEffect && item->baseEffect->magicItemDescription.c_str() ? item->baseEffect->magicItemDescription.c_str() : "";
            }
            return out;
        }

        // Incantations from ini files: Description Framework *_DESC.ini in Data (bUseDescFiles) and our
        // own SKSE/Plugins/SpellScribe/*.ini (always, they win). Keyed by the tome or by the spell.
        struct Override
        {
            std::string text;
            int         priority{ std::numeric_limits<int>::min() };
            std::string source;
        };

        bool EqualNoCase(std::string_view a, std::string_view b)
        {
            return a.size() == b.size() &&
                   std::ranges::equal(a, b, [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y)); });
        }

        bool EndsWithNoCase(std::string_view a_name, std::string_view a_suffix)
        {
            if (a_name.size() < a_suffix.size()) {
                return false;
            }
            const auto tail = a_name.substr(a_name.size() - a_suffix.size());
            return std::ranges::equal(tail, a_suffix, [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == b; });
        }

        // a path's name as UTF-8. path::string() converts to the system code page and throws
        // (std::system_error, "No mapping for the Unicode character...") for a name with a character
        // that code page can't hold: a file named in another script anywhere in Data
        std::string Utf8(const std::filesystem::path& a_path)
        {
            const auto text = a_path.u8string();
            return std::string(reinterpret_cast<const char*>(text.data()), text.size());
        }

        // the files in a folder; never throws (a range-for over directory_iterator throws on a bad entry)
        std::vector<std::filesystem::path> FilesIn(const std::filesystem::path& a_dir)
        {
            std::vector<std::filesystem::path> files;
            std::error_code                    ec;
            std::filesystem::directory_iterator it(a_dir, ec), end;
            for (; !ec && it != end; it.increment(ec)) {
                std::error_code fileEc;
                if (it->is_regular_file(fileEc)) {
                    files.push_back(it->path());
                }
            }
            return files;
        }

        void ReadOverrides(const std::filesystem::path& a_file, int a_bonus, std::unordered_map<RE::FormID, Override>& a_out)
        {
            std::ifstream in(a_file, std::ios::binary);
            if (!in) {
                return;
            }
            const std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            auto*       data = RE::TESDataHandler::GetSingleton();
            std::string lastName;  // Read The Spell Incantation's comment above each entry
            std::size_t used = 0;
            for (const auto& line : core::DescLines(content)) {
                if (const auto name = core::ParseDescComment(line)) {
                    lastName = *name;
                    continue;
                }
                const auto entry = core::ParseDescLine(line);
                if (!entry) {
                    continue;
                }
                const auto text = core::CleanIncantation(entry->text);
                if (core::LetterCount(text) == 0) {
                    continue;
                }
                RE::TESForm* form = nullptr;
                if (!entry->editorID.empty()) {
                    form = RE::TESForm::LookupByEditorID(entry->editorID);  // editor ids are kept by po3's Tweaks
                } else {
                    form = data->LookupForm(entry->formID, entry->plugin);
                }
                std::vector<RE::FormID> books;
                if (form && g_tomes.contains(form->GetFormID())) {
                    books.push_back(form->GetFormID());
                } else if (form && form->Is(RE::FormType::Spell)) {
                    for (const auto& [id, tome] : g_tomes) {
                        if (tome.spell == form) {
                            books.push_back(id);
                        }
                    }
                } else if (!form && !entry->editorID.empty() && !lastName.empty()) {
                    // editor id not found (not loaded, or not kept): the spell's name from the comment
                    for (const auto& [id, tome] : g_tomes) {
                        if (EqualNoCase(tome.info.spell, lastName)) {
                            books.push_back(id);
                        }
                    }
                }
                for (const auto id : books) {
                    auto& o = a_out[id];
                    if (entry->priority + a_bonus >= o.priority) {
                        o = { text, entry->priority + a_bonus, Utf8(a_file.filename()) };
                        ++used;
                    }
                }
            }
            if (used > 0) {
                logger::info("{}: {} incantations", Utf8(a_file.filename()), used);
            }
        }

        std::unordered_map<RE::FormID, Override> LoadOverrides()
        {
            std::unordered_map<RE::FormID, Override> out;
            if (Settings::Get().useDescFiles) {
                for (const auto& file : FilesIn("Data")) {
                    if (EndsWithNoCase(Utf8(file.filename()), "_desc.ini")) {
                        ReadOverrides(file, 0, out);
                    }
                }
            }
            for (const auto& file : FilesIn("Data/SKSE/Plugins/SpellScribe")) {
                if (file.extension() == ".ini") {
                    ReadOverrides(file, 1'000'000, out);
                }
            }
            return out;
        }

        // ---- the puzzle events --------------------------------------------------------------------

        bool OnAttempt(std::uint32_t a_book, std::int32_t a_letters, void*)
        {
            std::scoped_lock lock(g_lock);
            const auto       it = g_tomes.find(a_book);
            if (it == g_tomes.end()) {
                return true;  // not ours
            }
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player) {
                return true;
            }
            const float cost = CostFor(it->second.info.level);
            auto*       values = player->AsActorValueOwner();
            const float magicka = values->GetActorValue(RE::ActorValue::kMagicka);
            if (magicka < cost) {
                MagickaBar::Refused();
                RE::PlaySound("MAGFailSD");
                RE::SendHUDMessage::ShowHUDMessage("Your magicka is too depleted to channel the script.");
                logger::info("{}: attempt refused, {:.0f} magicka of {:.0f}", it->second.info.name, magicka, cost);
                return false;
            }
            values->DamageActorValue(RE::ActorValue::kMagicka, cost);
            const float max = values->GetPermanentActorValue(RE::ActorValue::kMagicka) +
                              player->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMagicka);
            Strain::OnAttemptTyped(a_book, a_letters, cost, max, magicka - cost);  // judged next: kAttempt
            if (Settings::Get().debug) {
                logger::info("{}: attempt, -{:.0f} magicka ({:.0f} left)", it->second.info.name, cost, magicka - cost);
            }
            return true;
        }

        void OnTranscription(TRF_API::Event a_event, std::uint32_t a_book, std::uint32_t a_value, void*)
        {
            if (a_event == TRF_API::Event::kPuzzleOpened || a_event == TRF_API::Event::kPuzzleClosed || a_event == TRF_API::Event::kPuzzleSolved) {
                std::optional<float> cost;  // one of our tomes opened: its cost per attempt
                {
                    std::scoped_lock lock(g_lock);
                    if (const auto it = g_tomes.find(a_book); it != g_tomes.end() && a_event == TRF_API::Event::kPuzzleOpened) {
                        cost = CostFor(it->second.info.level);
                    }
                }
                if (cost) {
                    MagickaBar::Show(*cost);
                    Codex::ShowOnTome();  // without Side Notes: the codex on the right page
                } else {
                    MagickaBar::Hide();
                }
            }
            if (a_event == TRF_API::Event::kLetterMastered) {
                bool ours = false;
                {
                    std::scoped_lock lock(g_lock);
                    ours = g_trf && g_tomes.contains(g_trf->GetActivePuzzle());
                }
                if (ours) {
                    Codex::ShowOnTome();  // written in at once
                }
                return;
            }
            if (a_event == TRF_API::Event::kAttempt) {
                bool ours = false;
                {
                    std::scoped_lock lock(g_lock);
                    ours = g_tomes.contains(a_book);
                }
                if (ours) {
                    Strain::OnAttemptJudged(a_book, a_value);
                }
                return;
            }
            if (a_event != TRF_API::Event::kPuzzleSolved) {
                return;
            }
            bool ours = false;
            {
                std::scoped_lock lock(g_lock);
                ours = g_tomes.contains(a_book);
            }
            if (ours) {
                Strain::OnSolved();
            }
            std::scoped_lock lock(g_lock);
            const auto       it = g_tomes.find(a_book);
            auto*            player = RE::PlayerCharacter::GetSingleton();
            if (it == g_tomes.end() || !player || !it->second.spell) {
                return;
            }
            const auto& tome = it->second;
            if (player->HasSpell(tome.spell)) {
                RE::PlaySound("UIActivateFail");
                RE::SendHUDMessage::ShowHUDMessage(std::format("You already know {}.", tome.info.spell).c_str());
                return;
            }
            player->AddSpell(tome.spell);
            // as the game does for a read tome: the sound now (the book is still open), the message on the HUD
            RE::PlaySound("UISpellLearned");
            RE::SendHUDMessage::ShowHUDMessage(std::format("New Spell Learned: {}", tome.info.spell).c_str());
            logger::info("{}: deciphered, {} learned", tome.info.name, tome.info.spell);
        }
    }

    float CostFor(int a_level)
    {
        static constexpr float kScale[] = { 1.0f, 1.5f, 2.0f, 3.0f, 4.0f };
        const auto&            settings = Settings::Get();
        return settings.magickaCost * (settings.scaleCostWithLevel ? kScale[std::clamp(a_level, 0, 4)] : 1.0f);
    }

    bool Connect()
    {
        TRF_API::Request request;
        SKSE::GetMessagingInterface()->Dispatch(TRF_API::kRequestMessage, &request, sizeof(request), TRF_API::kPluginName);
        g_trf = request.api;
        if (!g_trf) {
            logger::critical("Transcription Framework not found (or too old): spell tomes stay vanilla");
            return false;
        }
        logger::info("Transcription Framework API v{}", g_trf->Version());
        return true;
    }

    TRF_API::ITranscription1* Trf() { return g_trf; }

    void Reapply()
    {
        std::scoped_lock lock(g_lock);
        int              restored = 0;
        for (const auto& [id, tome] : g_tomes) {
            auto* book = RE::TESForm::LookupByID<RE::TESObjectBOOK>(id);
            if (book && book->TeachesSpell()) {
                book->data.flags.reset(RE::OBJ_BOOK::Flag::kTeachesSpell);
                ++restored;
            }
        }
        if (restored > 0) {
            logger::info("{} spell tomes had their teaching flag back: taken off again", restored);
        }
    }

    bool IsTome(RE::FormID a_book)
    {
        std::scoped_lock lock(g_lock);
        return g_tomes.contains(a_book);
    }

    void Setup()
    {
        if (!g_trf) {
            return;
        }
        auto* data = RE::TESDataHandler::GetSingleton();
        std::scoped_lock lock(g_lock);
        g_tomes.clear();
        for (auto* book : data->GetFormArray<RE::TESObjectBOOK>()) {
            if (!book || !book->TeachesSpell()) {
                continue;
            }
            auto* spell = book->GetSpell();
            if (!spell) {
                continue;
            }
            // reading opens the book instead of teaching the spell (in memory only, every start)
            book->data.flags.reset(RE::OBJ_BOOK::Flag::kTeachesSpell);
            Tome tome;
            tome.spell = spell;
            tome.info.book = book->GetFormID();
            tome.info.name = book->GetName() ? book->GetName() : "";
            tome.info.spell = spell->GetName() ? spell->GetName() : "";
            g_tomes[book->GetFormID()] = std::move(tome);
        }
        const auto overrides = LoadOverrides();

        // written mod by mod, in a fixed order (plugin, then id): a mod's spells avoid each other's
        // phrases, and the same load order always gives the same lines
        struct Entry
        {
            std::string plugin;
            RE::FormID  local{ 0 };
            RE::FormID  book{ 0 };
        };
        std::vector<Entry> order;
        for (const auto& [id, tome] : g_tomes) {
            const auto* file = tome.spell->GetFile(0);
            order.push_back({ file ? std::string(file->GetFilename()) : std::string(), tome.spell->GetLocalFormID(), id });
        }
        std::ranges::sort(order, [](const Entry& a, const Entry& b) { return std::tie(a.plugin, a.local, a.book) < std::tie(b.plugin, b.local, b.book); });

        std::size_t  written = 0, fromIni = 0, failed = 0;
        core::Scribe scribe;
        std::string  plugin;
        for (const auto& entry : order) {
            auto&      tome = g_tomes[entry.book];
            const auto id = entry.book;
            const auto traits = TraitsOf(tome.spell);
            tome.info.level = traits.level;
            tome.info.description = DescriptionOf(tome.spell);
            if (entry.plugin != plugin) {
                plugin = entry.plugin;
                scribe.Forget();
            }
            const auto o = overrides.find(id);
            if (o != overrides.end() && o->second.text.size() <= Settings::Get().maxIniLength) {
                tome.info.incantation = o->second.text;
                tome.info.source = o->second.source;
                ++fromIni;
            } else {
                if (o != overrides.end()) {
                    logger::warn("{}: the incantation from {} is too long for a page ({} characters), a written one is used", tome.info.name,
                        o->second.source, o->second.text.size());
                }
                const auto description = Settings::Get().fromDescription ? std::string_view(tome.info.description) : std::string_view();
                tome.info.incantation = scribe.Write(traits, description, Settings::Get().maxLength);
                if (tome.info.incantation.empty()) {
                    tome.info.incantation = core::Generate(traits, Settings::Get().maxLength);
                }
                tome.info.source = "written";
                ++written;
            }
            if (!g_trf->SetPuzzle(id, TRF_API::kMageScript, tome.info.incantation.c_str(), nullptr)) {
                ++failed;
                logger::warn("{}: could not be made a puzzle", tome.info.name);
            }
            if (Settings::Get().debug) {
                std::string concepts;
                for (const auto& c : core::Scribe::ConceptsOf(traits, tome.info.description)) {
                    concepts += (concepts.empty() ? "" : " ") + c;
                }
                logger::info("{:08X} {} [{}] ({}): {}  <- \"{}\"", id, tome.info.name, tome.info.source, concepts, tome.info.incantation,
                    tome.info.description);
            }
        }
        g_trf->AddAttemptFilter(OnAttempt, nullptr);
        g_trf->AddListener(OnTranscription, nullptr);
        logger::info("{} spell tomes are puzzles now ({} incantations from ini files, {} written, {} failed)", g_tomes.size(), fromIni, written,
            failed);
    }

    std::vector<Info> List()
    {
        std::scoped_lock  lock(g_lock);
        std::vector<Info> out;
        for (const auto& [id, tome] : g_tomes) {
            out.push_back(tome.info);
        }
        std::ranges::sort(out, {}, &Info::name);
        return out;
    }
}
