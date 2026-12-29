#include "game/common.h"
#include "game/network_display.h"
#include "game/state.h"
#include "framework/application.h"
#include "io/game_config.h"

void DrawFrameRate() {
    if (g_Config.show_fps) {
        g_FrameRateNumber.DrawInteger(g_Application.update_fps, 640, 466, 0, 0);
        if (g_Network) {
            g_FrameRateNumber.DrawInteger(g_Network->FrameValue(), 10, 466, 0, 0);
        }
    }
}
