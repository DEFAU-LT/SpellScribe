#include "features/SettingsMenu.h"

#include "Settings.h"
#include "engine/Codex.h"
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
            Tooltip("Each Enter in a spell tome costs this much (for a novice spell). Not enough magicka: no attempt.");
            if (ImGui::Checkbox("Higher spells cost more", &settings.scaleCostWithLevel)) {
                Changed();
            }
            ImGui::TextDisabled("Novice %.0f, apprentice %.0f, adept %.0f, expert %.0f, master %.0f", engine::Tomes::CostFor(0), engine::Tomes::CostFor(1),
                engine::Tomes::CostFor(2), engine::Tomes::CostFor(3), engine::Tomes::CostFor(4));

            ImGui::SeparatorText("Magicka bar");
            if (ImGui::Checkbox("Show magicka under the book", &settings.magickaBar)) {
                Changed();
            }
            Tooltip("A magicka bar under the open spell tome.");
            if (settings.magickaBar) {
                ImGui::Indent();
                if (ImGui::Checkbox("Use my HUD's own bar", &settings.magickaBarHud)) {
                    Changed();
                }
                Tooltip("Moves your HUD's magicka bar under the book, in its own style.\n"
                        "If your HUD isn't supported, SpellScribe draws its own bar.");
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Length", &settings.magickaBarWidth, 80.0f, 900.0f, "%.0f")) {
                    Changed();
                }
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Height above the bottom", &settings.magickaBarOffset, 10.0f, 600.0f, "%.0f")) {
                    Changed();
                }
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Move left / right", &settings.magickaBarNudgeX, -300.0f, 300.0f, "%.0f")) {
                    Changed();
                }
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Move up / down", &settings.magickaBarNudgeY, -300.0f, 300.0f, "%.0f")) {
                    Changed();
                }
                Tooltip("Open a spell tome to see changes live.");
                if (ImGui::Checkbox("Show the cost of the next attempt", &settings.magickaBarCost)) {
                    Changed();
                }
                Tooltip("The part of the bar the next attempt will use is shown paler.");
                ImGui::Unindent();
            }

            ImGui::SeparatorText("Mental strain");
            if (ImGui::Checkbox("Attempts strain the mind", &settings.strain)) {
                Changed();
                if (!settings.strain) {
                    engine::Strain::Clear();
                }
            }
            Tooltip("Attempts slow your magicka regeneration.\n"
                    "Using up your last magicka stops it completely for a while.");
            if (settings.strain) {
                ImGui::Indent();
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Strength", &settings.strainPerMagicka, 0.0f, 3.0f, "x%.2f")) {
                    Changed();
                }
                Tooltip("x1: an attempt costing 10% of your magicka slows regeneration by 10% (up to 90%).");
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Exhausted for (s)", &settings.strainLockSeconds, 5.0f, 600.0f, "%.0f")) {
                    Changed();
                }
                Tooltip("After using up your last magicka: no regeneration for this long.");
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderFloat("Wears off after (s)", &settings.strainFadeSeconds, 5.0f, 600.0f, "%.0f")) {
                    Changed();
                }
                Tooltip("Each attempt's strain wears off after this long without another attempt.");
                if (ImGui::Checkbox("Only attempts with a wrong letter", &settings.strainWrongOnly)) {
                    Changed();
                }
                if (ImGui::Checkbox("Solving the tome clears it", &settings.strainClearOnSolve)) {
                    Changed();
                }
                if (ImGui::Checkbox("Messages", &settings.strainMessages)) {
                    Changed();
                }
                ImGui::TextDisabled("Now: -%.0f%% magicka regeneration", engine::Strain::Penalty());
                ImGui::Unindent();
            }

            ImGui::SeparatorText("Mage Script Codex");
            if (engine::Codex::Book() != 0) {
                ImGui::Text("%s", engine::Codex::Carried() ? "You have it." : "Found, but not in your inventory.");
            } else {
                ImGui::TextDisabled("Not found yet. Urag gives it once \"Shalidor's Insights\" is done.");
            }
            Tooltip("A key to the Mage Script. The runes you master are written into it.");
            if (!engine::Codex::SideNotesInstalled()) {
                if (ImGui::Checkbox("Show the codex on the tome's right page", &settings.codexOnTome)) {
                    Changed();
                }
                Tooltip("Without Side Notes, the codex you carry shows on the right page of a spell tome.");
            }
            {
                const char* styles[] = { "Classic", "Fibonacci" };
                int         style = static_cast<int>(std::min<std::uint32_t>(settings.codexStyle, 1));
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::Combo("Codex style", &style, styles, 2)) {
                    settings.codexStyle = static_cast<std::uint32_t>(style);
                    Changed();
                    engine::Codex::ApplyStyle();
                }
                Tooltip("Classic: runes down both sides of the serpent.\n"
                        "Fibonacci: runes along a golden spiral.");
            }

            ImGui::SeparatorText("Mage's notes");
            if (ImGui::Checkbox("Mage's notes in loot", &settings.loreNotes)) {
                Changed();
            }
            Tooltip("Mages, their lairs and some boss chests may hold a Mage's Note. Urag sells a few after \"Shalidor's Insights\".\n"
                    "Reading one teaches you new Mage Script runes. Applies from the next game start.");
            if (settings.loreNotes) {
                ImGui::Indent();
                int chance = static_cast<int>(settings.loreNoteChance);
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderInt("Mages and their lairs (%)", &chance, 0, 100)) {
                    settings.loreNoteChance = static_cast<std::uint32_t>(chance);
                    Changed();
                }
                int bossChance = static_cast<int>(settings.loreNoteChestChance);
                ImGui::SetNextItemWidth(240.0f);
                if (ImGui::SliderInt("Other boss chests (%)", &bossChance, 0, 100)) {
                    settings.loreNoteChestChance = static_cast<std::uint32_t>(bossChance);
                    Changed();
                }
                ImGui::Unindent();
            }

            ImGui::SeparatorText("Incantations (after a restart)");
            if (ImGui::Checkbox("Use the spell's description", &settings.fromDescription)) {
                Changed();
            }
            Tooltip("Words from the spell's description shape its incantation.");
            if (ImGui::Checkbox("Use *_DESC.ini incantations", &settings.useDescFiles)) {
                Changed();
            }
            Tooltip("Incantations from Read The Spell Incantation and similar mods replace the written ones.");
            int maxLength = static_cast<int>(settings.maxLength);
            ImGui::SetNextItemWidth(240.0f);
            if (ImGui::SliderInt("Longest incantation (characters)", &maxLength, 30, 110)) {
                settings.maxLength = static_cast<std::uint32_t>(maxLength);
                Changed();
            }

            ImGui::SeparatorText("Troubleshooting");
            if (ImGui::Checkbox("Extra logging", &settings.debug)) {
                Changed();
            }
            Tooltip("More detail in SpellScribe.log, for bug reports.");

            ImGui::Spacing();
            if (ImGui::Button("Reset to defaults")) {
                settings.ResetToDefaults();
                Changed();
            }
            ImGui::TextDisabled("Changes apply at once.");
        }

        void __stdcall RenderTomes()
        {
            if (g_tomes.empty() || ImGui::Button("Refresh")) {
                g_tomes = engine::Tomes::List();
            }
            ImGui::SameLine();
            ImGui::Text("%zu spell tomes", g_tomes.size());
            ImGui::SetNextItemWidth(300.0f);
            ImGui::InputTextWithHint("##filter", "Search", g_filter.data(), g_filter.size());
            std::string filter(g_filter.data());
            std::ranges::transform(filter, filter.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
            if (ImGui::BeginTable("tomes", 5)) {
                ImGui::TableSetupColumn("Tome");
                ImGui::TableSetupColumn("Level");
                ImGui::TableSetupColumn("Incantation");
                ImGui::TableSetupColumn("From");
                ImGui::TableSetupColumn("Description");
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
