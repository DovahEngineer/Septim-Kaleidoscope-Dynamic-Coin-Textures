#include "pch.h"

#include "Utilities/Logger.h"
#include "Core/ModManager.h"
#include "Bindings/P/Player.h"

namespace
{
    std::unique_ptr<ModManager> modManager;

    std::filesystem::path modsDirectory;

    bool modsLoaded = false;

    // Runs the scripts from disk again, so edits apply on the next load.
    // Call after Player::OnPostLoadGame(true), which drops the old Lua callbacks.
    void ReloadMods()
    {
        modManager->LoadMods(modsDirectory);
        modManager->DispatchEvent("DataLoaded");
    }
}

void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
{
    if (!a_msg || !modManager) {
        return;
    }

    switch (a_msg->type)
    {
        case SKSE::MessagingInterface::kDataLoaded:
        {
            if (modsLoaded) {
                return;
            }

            modManager->LoadMods(modsDirectory);

            modsLoaded = true;

            modManager->DispatchEvent("DataLoaded");

            break;
        }

        case SKSE::MessagingInterface::kSaveGame:
        {
            Player::OnSaveGame();
            break;
        }

        case SKSE::MessagingInterface::kPreLoadGame:
        {
            Player::OnPreLoadGame();

            if (modsLoaded) {
                modManager->DispatchEvent("PreLoadGame");
            }

            break;
        }

        case SKSE::MessagingInterface::kPostLoadGame:
        {
            const bool success = a_msg->data != nullptr;
            Player::OnPostLoadGame(success);

            if (modsLoaded && success) {
                ReloadMods();
                modManager->DispatchEvent("SaveLoaded");
            }

            break;
        }

        case SKSE::MessagingInterface::kNewGame:
        {
            Player::OnPostLoadGame(true);

            if (modsLoaded) {
                ReloadMods();
                modManager->DispatchEvent("NewGame");
            }

            break;
        }

        default:
            break;
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);

    if (!logger::Initialize()) {
        return false;
    }

    LOG_INFO("Runtime initialized successfully.");

    modManager = std::make_unique<ModManager>();

    modsDirectory =
        std::filesystem::current_path() /
        "Data" / "SKSE" / "Plugins" / "Mods";

    Player::RegisterShoutSerialization();

    auto messaging = SKSE::GetMessagingInterface();
    
    if (!messaging->RegisterListener(OnSKSEMessage)) {
        return false;
    }

    return true;
}
