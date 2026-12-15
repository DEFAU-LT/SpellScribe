#include "engine/Storage.h"

#include "engine/Codex.h"
#include "engine/LoreNotes.h"
#include "engine/Strain.h"

namespace engine::Storage
{
    namespace
    {
        void OnSave(SKSE::SerializationInterface* a_intfc)
        {
            Codex::Save(a_intfc);
            LoreNotes::Save(a_intfc);
            Strain::Save(a_intfc);
        }

        void OnLoad(SKSE::SerializationInterface* a_intfc)
        {
            Codex::Revert();
            LoreNotes::Revert();
            Strain::Revert();
            std::uint32_t type = 0, version = 0, length = 0;
            while (a_intfc->GetNextRecordInfo(type, version, length)) {
                Codex::Load(a_intfc, type, version, length);
                LoreNotes::Load(a_intfc, type, version, length);
                Strain::Load(a_intfc, type, version, length);
            }
        }

        void OnRevert(SKSE::SerializationInterface*)
        {
            Codex::Revert();
            LoreNotes::Revert();
            Strain::Revert();
        }
    }

    void Register()
    {
        auto* serialization = SKSE::GetSerializationInterface();
        serialization->SetUniqueID('SPSC');
        serialization->SetSaveCallback(OnSave);
        serialization->SetLoadCallback(OnLoad);
        serialization->SetRevertCallback(OnRevert);
    }
}
