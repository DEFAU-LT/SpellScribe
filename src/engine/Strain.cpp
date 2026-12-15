#include "engine/Strain.h"

#include "Settings.h"
#include "core/StrainModel.h"

#include <thread>

namespace engine::Strain
{
    namespace
    {
        constexpr std::uint32_t kRecord = 'STRN';
        constexpr std::uint32_t kVersion = 3;  // 3: each attempt's own strain; 2: stacks; 1: a temporary actor value modifier
        constexpr float         kOldStep = 15.0f;  // a stack of a version 1 or 2 save

        constexpr RE::FormID       kSpell = 0x801;  // SpellScribe_MentalStrain (ability)
        constexpr std::string_view kPlugin = "SpellScribe.esp";

        std::mutex        g_lock;
        core::StrainModel g_model;
        float             g_applied = 0.0f;  // percent of regeneration the ability takes (asked for)
        std::int32_t      g_typed = 0;       // letters typed in the attempt being judged
        std::uint32_t     g_typedBook = 0;
        float             g_typedStrain = 0.0f;  // its strain (percent of regeneration)
        bool              g_typedEmptied = false;  // it took the last of the player's magicka

        core::StrainRules Rules()
        {
            const auto& s = Settings::Get();
            return { std::max(1.0f, s.strainLockSeconds), std::max(1.0f, s.strainFadeSeconds), 90.0f };
        }

        RE::SpellItem* Spell()
        {
            static RE::SpellItem* spell = [] {
                auto* data = RE::TESDataHandler::GetSingleton();
                auto* found = data ? data->LookupForm<RE::SpellItem>(kSpell, kPlugin) : nullptr;
                if (!found) {
                    logger::warn("Strain: {} is not active: no mental strain", kPlugin);
                }
                return found;
            }();
            return spell;
        }

        // main thread: the ability at a_percent (gone at 0). Taken off and given again, since the game
        // reads its magnitude when the ability is added.
        void ApplyNow(float a_percent)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            auto* spell = Spell();
            if (!player || !spell) {
                return;
            }
            if (!spell->effects.empty() && spell->effects[0]) {
                spell->effects[0]->effectItem.magnitude = a_percent;
            }
            player->RemoveSpell(spell);
            if (a_percent > 0.0f) {
                player->AddSpell(spell);
            }
        }

        // Brings the ability to the model's penalty (g_lock held).
        void Apply(bool a_force = false)
        {
            const float target = Settings::Get().strain ? g_model.Penalty(Rules()) : 0.0f;
            if (!a_force && std::abs(target - g_applied) < 0.01f) {
                return;
            }
            g_applied = target;
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([target] { ApplyNow(target); });
            }
        }

        void Tell(core::StrainModel::Change a_change)
        {
            if (!Settings::Get().strainMessages) {
                return;
            }
            const auto  rules = Rules();
            std::string text;
            switch (a_change) {
            case core::StrainModel::Change::kStronger:
                text = std::format("Your mind strains: -{:.0f}% magicka regeneration.", g_model.Penalty(rules));
                break;
            case core::StrainModel::Change::kExhausted:
                text = std::format("Your magicka is spent and your mind exhausted: no regeneration for {:.0f} seconds.", rules.lockSeconds);
                break;
            case core::StrainModel::Change::kCleared:
                text = "Your mind clears.";
                break;
            default:
                return;  // a stack fading quietly
            }
            RE::SendHUDMessage::ShowHUDMessage(text.c_str());
        }

        void Tick(float a_seconds)
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || !RE::PlayerCharacter::GetSingleton()) {
                return;  // menus, loading: the strain waits
            }
            std::scoped_lock lock(g_lock);
            const auto       change = g_model.Tick(Rules(), a_seconds);
            if (change != core::StrainModel::Change::kNone) {
                Apply();
                Tell(change);
                if (Settings::Get().debug) {
                    logger::info("Strain: {} attempts, -{:.0f}% magicka regeneration", g_model.amounts.size(), g_applied);
                }
            }
        }
    }

    void Start()
    {
        static std::once_flag once;
        std::call_once(once, [] {
            std::thread([] {
                for (;;) {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    if (auto* tasks = SKSE::GetTaskInterface()) {
                        tasks->AddTask([] { Tick(1.0f); });
                    }
                }
            }).detach();
        });
    }

    void OnAttemptTyped(std::uint32_t a_book, std::int32_t a_letters, float a_cost, float a_maxMagicka, float a_magickaLeft)
    {
        std::scoped_lock lock(g_lock);
        g_typedBook = a_book;
        g_typed = a_letters;
        // its strain: the share of the player's magicka it cost (times fPerMagickaSpent)
        g_typedStrain = a_maxMagicka > 0.0f ? a_cost / a_maxMagicka * 100.0f * std::max(0.0f, Settings::Get().strainPerMagicka) : 0.0f;
        g_typedEmptied = a_magickaLeft < 0.5f;
    }

    void OnAttemptJudged(std::uint32_t a_book, std::uint32_t a_right)
    {
        const auto& settings = Settings::Get();
        if (!settings.strain) {
            return;
        }
        std::scoped_lock lock(g_lock);
        const bool ours = a_book == g_typedBook;
        const bool wrong = ours && g_typed > static_cast<std::int32_t>(a_right);
        g_typedBook = 0;
        if (!ours) {
            return;
        }
        auto change = core::StrainModel::Change::kNone;
        if (!settings.strainWrongOnly || wrong) {
            change = g_model.Add(Rules(), g_typedStrain);
        }
        if (g_typedEmptied) {
            change = g_model.Exhaust(Rules());  // the last of the magicka: only this exhausts the mind
        }
        if (change == core::StrainModel::Change::kNone) {
            return;
        }
        Apply();
        Tell(change);
        if (settings.debug) {
            logger::info("Strain: attempt ({} wrong, +{:.1f}%{}), -{:.0f}% magicka regeneration", wrong ? "some" : "none", g_typedStrain,
                g_typedEmptied ? ", magicka spent" : "", g_applied);
        }
    }

    void OnSolved()
    {
        if (Settings::Get().strainClearOnSolve && Penalty() > 0.0f) {
            Clear();
            Tell(core::StrainModel::Change::kCleared);
        }
    }

    void Clear()
    {
        std::scoped_lock lock(g_lock);
        g_model.Reset();
        Apply();
    }

    float Penalty()
    {
        std::scoped_lock lock(g_lock);
        return g_applied;
    }

    void OnGameLoaded()
    {
        std::scoped_lock lock(g_lock);
        Apply(true);
    }

    void Save(SKSE::SerializationInterface* a_intfc)
    {
        std::scoped_lock lock(g_lock);
        if (!a_intfc->OpenRecord(kRecord, kVersion)) {
            return;
        }
        a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_model.amounts.size()));
        for (const float amount : g_model.amounts) {
            a_intfc->WriteRecordData(amount);
        }
        a_intfc->WriteRecordData(g_model.lockLeft);
        a_intfc->WriteRecordData(g_model.fadeLeft);
    }

    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t)
    {
        if (a_type != kRecord || a_version < 1 || a_version > kVersion) {
            return;
        }
        std::scoped_lock lock(g_lock);
        std::uint32_t count = 0;
        a_intfc->ReadRecordData(count);
        g_model.amounts.clear();
        for (std::uint32_t i = 0; i < count && i < 4096; ++i) {
            float amount = kOldStep;  // an older save's stacks: the old default step each
            if (a_version >= 3) {
                a_intfc->ReadRecordData(amount);
            }
            g_model.amounts.push_back(amount);
        }
        a_intfc->ReadRecordData(g_model.lockLeft);
        a_intfc->ReadRecordData(g_model.fadeLeft);
        if (a_version == 1) {
            // a save from before the ability: give back what the old modifier took
            float oldModifier = 0.0f;
            a_intfc->ReadRecordData(oldModifier);
            if (oldModifier > 0.0f) {
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([oldModifier] {
                        if (auto* player = RE::PlayerCharacter::GetSingleton()) {
                            player->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMagickaRateMult,
                                oldModifier);
                        }
                    });
                }
            }
        }
    }

    void Revert()
    {
        std::scoped_lock lock(g_lock);
        g_model.Reset();
        g_applied = 0.0f;
        g_typedBook = 0;
    }
}
