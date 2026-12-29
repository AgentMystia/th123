#include "game/startup.h"
#include "battle/cards.h"
#include "effects/sprite_effects.h"
#include "game/common.h"
#include "game/network_display.h"
#include "game/scene.h"
#include "game/state.h"
#include "graphics/device.h"
#include "input/menu.h"
#include "input/profile.h"
#include "input/progress.h"
#include "io/game_config.h"
#include "io/system.h"
#include "sound/manager.h"

void CloseNetwork() {
    if (g_Network) {
        g_Network->ReleaseDisplay();
        delete g_Network;
        g_Network = 0;
    }
}

void ShutdownGame() {
    g_SceneWorker.SetPriority(THREAD_PRIORITY_NORMAL);
    g_SceneWorker.Join();
    g_GameProgress.Save();
    if (g_Network) {
        g_Network->ReleaseDisplay();
        if (g_Network) {
            delete g_Network;
            g_Network = 0;
        }
    }
    DestroyCommonManagers();
    ShutdownMenus();
    g_CardReader.ReleaseSystemCards();
    ReleaseSpriteEffects();
    g_PlayerProfiles[0].ReleaseNameTexture();
    g_PlayerProfiles[1].ReleaseNameTexture();
    g_TextureManager.Release(g_FrameRateTexture);
    for (int i = 0; i < 128; ++i) {
        g_SoundManager.Release(g_SystemSounds[i]);
    }

    // Leave exclusive mode before closing the window. Remember it for the next launch.
    g_Config.fullscreen = !g_GraphicsDevice.presentation.Windowed;
    if (g_Config.fullscreen) {
        SendMessageA(g_System.window, WM_SYSKEYDOWN, VK_RETURN, 0);
    }
    g_Config.player_one = g_PlayerProfiles[0].file_name;
    g_Config.player_two = g_PlayerProfiles[1].file_name;
    g_Config.Save();
}
