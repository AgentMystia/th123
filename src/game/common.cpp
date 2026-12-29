#include "game/common.h"
#include "game/scene_tasks.h"
#include "sound/manager.h"

CNumber g_FrameRateNumber;
TextureHandle g_FrameRateTexture;
ResourceHandle g_SystemSounds[128];

void LoadCommonResources() {
    g_FrameRateTexture = g_TextureManager.Load("data/number/0000.bmp", 0, 0);
    g_FrameRateNumber.SetTexture(g_FrameRateTexture, 0, 148, 10, 162, 9, 0, 0, 0, false);
    char path[MAX_PATH];
    for (int i = 0; i < 128; ++i) {
        wsprintfA(path, "data/se/%03d.wav", i);
        g_SystemSounds[i] = g_SoundManager.Load(path);
    }
    CreateCommonManagers();
}
