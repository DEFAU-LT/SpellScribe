#include "Settings.h"
#include "engine/Codex.h"
#include "engine/LoreNotes.h"
#include "engine/Storage.h"
#include "engine/Strain.h"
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
