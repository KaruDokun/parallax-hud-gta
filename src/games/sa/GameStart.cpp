#include "games/sa/GameStart.h"

#include <plugin.h>
#include <C_PcSave.h>
#include <CGame.h>
#include <CGenericGameStorage.h>
#include <CMenuManager.h>
#include <RenderWare.h>

#include "core/Log.h"

namespace parallax::sa::game_start
{
    namespace
    {
        constexpr int kSlotCount = 8;

        // What the stock menu does before any new world: resets radio and stats, and sets
        // CMenuManager::m_bStartGameLoading. On the next frame the main loop sees that flag, stops the
        // current game and restarts.
        void RequestRestart()
        {
            PrepareNewWorld();
            FrontEndMenuManager.m_bShutDownFrontEndRequested = true; // CMenuManager::m_bDontDrawFrontEnd
        }
    }

    void PrepareNewWorld()
    {
        CGame::bMissionPackGame = false;
        const char station = FrontEndMenuManager.m_nPrefsRadioStation;
        FrontEndMenuManager.DoSettingsBeforeStartingAGame();
        // 0 is the police and ambulance radio: the menu picks it up when opened in such a vehicle, but the
        // player can't choose it, so then the game's random station stays.
        if (station > 0)
        {
            FrontEndMenuManager.m_nPrefsRadioStation = station;
        }
    }

    bool LoadSave(int slot)
    {
        if (slot < 1 || slot > kSlotCount)
        {
            log::Warning("No save slot {}", slot);
            return false;
        }

        // Checks the file and remembers its name for the loader. The game's slots count from 0.
        const int index = slot - 1;
        if (!CGenericGameStorage::CheckSlotDataValid(index, false))
        {
            log::Warning("Save slot {} is empty or damaged", slot);
            return false;
        }

        log::Info("Loading save slot {}", slot);
        FrontEndMenuManager.m_nSelectedSaveGame = static_cast<char>(index);
        if (FrontEndMenuManager.m_bGameNotLoaded)
        {
            // In the start menu there is no game to stop yet. As the stock menu does it: only leave, and the game then
            // loads its world with the save.
            CGame::bMissionPackGame = false;
            FrontEndMenuManager.m_bShutDownFrontEndRequested = true; // CMenuManager::m_bDontDrawFrontEnd
        }
        else
        {
            RequestRestart();
        }
        // CMenuManager::m_bLoadingData: the restart loads the save instead of starting a new game.
        FrontEndMenuManager.m_bWantToLoad = true;
        return true;
    }

    bool SaveGame(int slot)
    {
        if (slot < 1 || slot > kSlotCount)
        {
            log::Warning("No save slot {}", slot);
            return false;
        }
        const int index = slot - 1;
        FrontEndMenuManager.m_nSelectedSaveGame = static_cast<char>(index);
        // plugin-sdk names this well for the other calls, but here true means an error (0x619060).
        const bool failed = PcSaveHelper.SaveSlot(index);
        PcSaveHelper.PopulateSlotInfo(); // the game's own list of saves
        if (failed)
        {
            log::Error("The game couldn't write save slot {}", slot);
            return false;
        }
        log::Info("Saved into slot {}", slot);
        return true;
    }

    void StartNewGame()
    {
        log::Info("Starting a new game");
        RequestRestart();
    }

    void QuitToDesktop()
    {
        log::Info("Quitting the game");
        RsGlobal.quit = true;
    }
}
