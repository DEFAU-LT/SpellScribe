// SpellScribe
// Copyright (C) 2026 DEFAU7LT
// SPDX-License-Identifier: GPL-3.0-or-later
// Source: https://github.com/DEFAU-LT/SpellScribe
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "Settings.h"
#include "engine/Codex.h"
#include "engine/LoreNotes.h"
#include "engine/Storage.h"
#include "engine/Strain.h"
#include "engine/TomeCards.h"
#include "engine/Tomes.h"
#include "features/SettingsMenu.h"

namespace
{
    void OnMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        switch (a_msg->type) {
        case SKSE::MessagingInterface::kPostLoad:
            features::SettingsMenu::Register();
            break;
        case SKSE::MessagingInterface::kPostPostLoad:
            engine::Tomes::Connect();  // the Transcription Framework answers from kPostLoad on
            engine::Codex::Connect();  // the Dynamic Book Framework too
            engine::LoreNotes::Connect();
            break;
        case SKSE::MessagingInterface::kDataLoaded:
            engine::Tomes::Setup();
            engine::TomeCards::Install();
            engine::Codex::Setup();
            engine::LoreNotes::Setup();
            engine::Strain::Start();
            break;
        case SKSE::MessagingInterface::kPostLoadGame:
        case SKSE::MessagingInterface::kNewGame:
            engine::Tomes::Reapply();
            engine::Codex::OnGameLoaded();
            engine::LoreNotes::OnGameLoaded();
            engine::Strain::OnGameLoaded();
            break;
        default:
            break;
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::InitInfo info{};
    info.logLevel = REX::ELogLevel::Info;
    SKSE::Init(a_skse, info);

    logger::info("Runtime {}, built {} {}", REL::Module::get().version(), __DATE__, __TIME__);
    Settings::Get().Load();
    engine::Storage::Register();
    if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
        logger::critical("Failed to register messaging listener");
        return false;
    }
    return true;
}
