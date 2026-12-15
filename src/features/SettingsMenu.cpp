#include "features/SettingsMenu.h"

#include "Settings.h"
#include "engine/Codex.h"
#include "engine/LoreNotes.h"
#include "engine/Strain.h"
#include "engine/Tomes.h"

// SKSEMenuFramework.h includes <windows.h>: keep it in this file only, after the game headers.
#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include <cfloat>

#include "../../external/SKSEMenuFramework/SKSEMenuFramework.h"

namespace features::SettingsMenu
{
    namespace
    {
        namespace ImGui = ImGuiMCP;

        constexpr const char* kLevels[] = { "Novice", "Apprentice", "Adept", "Expert", "Master" };

        std::array<char, 64>         g_filter{};
        std::vector<engine::Tomes::Info> g_tomes;

        void Changed() { Settings::Get().Save(); }

        void Tooltip(const char* a_text)
        {
            ImGui::SameLine();
            ImGui::TextDisabled("(?)");
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", a_text);
            }
        }

        void __stdcall RenderSettings()
        {
            auto& settings = Settings::Get();
            ImGui::SeparatorText("Attempts");
            ImGui::SetNextItemWidth(240.0f);
            if (ImGui::SliderFloat("Magicka per attempt", &settings.magickaCost, 0.0f, 100.0f, "%.0f")) {
                Changed();
            }
            Tooltip("Every Enter in a spell tome costs this much magicka (for a novice spell). Without enough, the attempt is refused.");
            if (ImGui::Checkbox("Higher spells cost more", &settings.scaleCostWithLevel)) {
                Changed();
            }
            ImGui::TextDisabled("Novice %.0f, apprentice %.0f, adept %.0f, expert %.0f, master %.0f", engine::Tomes::CostFor(0), engine::Tomes::CostFor(1),
                engine::Tomes::CostFor(2), engine::Tomes::CostFor(3), engine::Tomes::CostFor(4));

            ImGui::SeparatorText("Mental strain");
            if (ImGui::Checkbox("Attempts strain the mind", &settings.strain)) {
                Changed();
                if (!settings.strain) {
                    engine::Strain::Clear();
                }
            }
            Tooltip("Each attempt lowers your magicka regeneration. At 100% you cannot regenerate magicka at all for a while.");
            if (settings.strain) {
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Regeneration lost per attempt (%)", &settings.strainStep, 1.0f, 100.0f, "%.0f")) {
                    Changed();
                }
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Exhausted for (seconds)", &settings.strainLockSeconds, 5.0f, 600.0f, "%.0f")) {
                    Changed();
                }
                Tooltip("At 100%: no magicka regeneration this long, then the strain is gone.");
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("One attempt fades after (seconds)", &settings.strainFadeSeconds, 5.0f, 600.0f, "%.0f")) {
                    Changed();
                }
                Tooltip("Below 100%: one attempt's strain fades after this long without another attempt.");
                if (ImGui::Checkbox("Only attempts with a wrong letter", &settings.strainWrongOnly)) {
                    Changed();
                }
                if (ImGui::Checkbox("Deciphering the tome clears it", &settings.strainClearOnSolve)) {
                    Changed();
                }
                if (ImGui::Checkbox("Messages", &settings.strainMessages)) {
                    Changed();
                }
                const float now = engine::Strain::Penalty();
                ImGui::TextDisabled("Now: -%.0f%% magicka regeneration", now);
                if (now > 0.0f) {
                    ImGui::SameLine();
                    if (ImGui::Button("Clear")) {
                        engine::Strain::Clear();
                    }
                }
            }

            ImGui::SeparatorText("Mage Script Codex");
            if (engine::Codex::Book() != 0) {
                ImGui::Text("%s", engine::Codex::Carried() ? "In your inventory." : "Given, but not carried now.");
            } else {
                ImGui::TextDisabled("Not found yet: Urag copies it out once \"Shalidor's Insights\" is done.");
                ImGui::SameLine();
                if (ImGui::Button("Give it now")) {
                    engine::Codex::GiveNow();
                }
            }
            Tooltip("A note with the key to the Mage Script: your mastered letters are written into it.\n"
                    "Carried, it is browsed with your notes on any open book (Shift+click); during a spell tome puzzle it comes first.");
            {
                const char* styles[] = { "Classic", "Fibonacci" };
                int         style = static_cast<int>(std::min<std::uint32_t>(settings.codexStyle, 1));
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::Combo("Codex style", &style, styles, 2)) {
                    settings.codexStyle = static_cast<std::uint32_t>(style);
                    Changed();
                    engine::Codex::ApplyStyle();
                }
                Tooltip("Classic: the original key's rows down both sides of the serpent and its golden squares.\n"
                        "Fibonacci: the whole page a golden spiral, A to Z along the serpent's coil.\n"
                        "Shown the next time a book is opened; your mastered letters carry over.");
            }

            ImGui::SeparatorText("Mage's notes");
            if (ImGui::Checkbox("Mage's notes among mage loot", &settings.loreNotes)) {
                Changed();
            }
            Tooltip("Warlocks, wizards and draugr mages may carry a Mage's Note, and the chests of their lairs hold them;\n"
                    "other dungeons' boss chests now and then. Once \"Shalidor's Insights\" is done, Urag sells a few in the Arcanaeum. Taken, a note becomes a drawing\n"
                    "that teaches Mage Script letters you do not know yet (one to eight); reading it teaches them.\n"
                    "Applies at the next start; chests already filled keep what they hold until they reset.");
            int chance = static_cast<int>(settings.loreNoteChance);
            ImGui::SetNextItemWidth(240.0f);
            if (ImGui::SliderInt("Chance (percent)", &chance, 0, 100)) {
                settings.loreNoteChance = static_cast<std::uint32_t>(chance);
                Changed();
            }
            Tooltip("How often a mage's loot, or a chest in a mage lair, holds a note. Applies at the next start.");
            int bossChance = static_cast<int>(settings.loreNoteChestChance);
            ImGui::SetNextItemWidth(240.0f);
            if (ImGui::SliderInt("Other boss chests (percent)", &bossChance, 0, 100)) {
                settings.loreNoteChestChance = static_cast<std::uint32_t>(bossChance);
                Changed();
            }
            Tooltip("How often another dungeon's boss chest (bandits, draugr, Dwemer, Falmer...) holds a note. Applies at the next start.");
            if (ImGui::Button("Give me a Mage's Note")) {
                engine::LoreNotes::GiveTestNote();
            }
            Tooltip("For testing: one note into your inventory, turned into a drawing as any note you pick up.");

            ImGui::SeparatorText("Incantations (apply after a restart)");
            if (ImGui::Checkbox("Read the spell's description", &settings.fromDescription)) {
                Changed();
            }
            Tooltip("The words of a spell's magic menu text shape its incantation (\"astral\", \"molten\", \"abyss\"...).\n"
                    "Off: only its school, element and kind of effect.");
            if (ImGui::Checkbox("Use *_DESC.ini incantations", &settings.useDescFiles)) {
                Changed();
            }
            Tooltip(
                "Read The Spell Incantation and other Description Framework files replace the generated incantations.\n"
                "Your own files in Data/SKSE/Plugins/SpellScribe/*.ini (same format) are always used.");
            int maxLength = static_cast<int>(settings.maxLength);
            ImGui::SetNextItemWidth(240.0f);
            if (ImGui::SliderInt("Longest written incantation (characters)", &maxLength, 30, 110)) {
                settings.maxLength = static_cast<std::uint32_t>(maxLength);
                Changed();
            }
            Tooltip("Master spells get the longest lines; a lower limit makes them shorter.");

            ImGui::SeparatorText("Troubleshooting");
            if (ImGui::Checkbox("Extra logging", &settings.debug)) {
                Changed();
            }
            if (ImGui::Button("Reset all settings to defaults")) {
                settings.ResetToDefaults();
                Changed();
            }
        }

        void __stdcall RenderTomes()
        {
            if (g_tomes.empty() || ImGui::Button("Refresh")) {
                g_tomes = engine::Tomes::List();
            }
            ImGui::SameLine();
            ImGui::Text("%zu spell tomes", g_tomes.size());
            ImGui::SetNextItemWidth(300.0f);
            ImGui::InputTextWithHint("##filter", "Search a tome or spell", g_filter.data(), g_filter.size());
            std::string filter(g_filter.data());
            std::ranges::transform(filter, filter.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
            if (ImGui::BeginTable("tomes", 5)) {
                ImGui::TableSetupColumn("Tome");
                ImGui::TableSetupColumn("Level");
                ImGui::TableSetupColumn("Incantation");
                ImGui::TableSetupColumn("From");
                ImGui::TableSetupColumn("Magic menu description");
                ImGui::TableHeadersRow();
                for (const auto& tome : g_tomes) {
                    if (!filter.empty()) {
                        std::string hay = tome.name + " " + tome.spell;
                        std::ranges::transform(hay, hay.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
                        if (hay.find(filter) == std::string::npos) {
                            continue;
                        }
                    }
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::Text("%s", tome.name.c_str());
                    ImGui::TableNextColumn();
                    ImGui::Text("%s", kLevels[std::clamp(tome.level, 0, 4)]);
                    ImGui::TableNextColumn();
                    ImGui::Text("%s", tome.incantation.c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("%s", tome.source.c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("%s", tome.description.c_str());
                }
                ImGui::EndTable();
            }
        }
    }

    void Register()
    {
        if (!SKSEMenuFramework::IsInstalled()) {
            logger::info("SKSE Menu Framework not installed: no in-game settings page (the ini still works)");
            return;
        }
        SKSEMenuFramework::SetSection("SpellScribe");
        SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);
        SKSEMenuFramework::AddSectionItem("Spell tomes", RenderTomes);
        logger::info("In-game settings added to SKSE Menu Framework");
    }
}
