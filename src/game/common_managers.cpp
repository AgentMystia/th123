#include "game/common.h"
#include "background/manager.h"
#include "battle/info_manager.h"
#include "battle/pattern.h"
#include "battle/practice.h"
#include "battle/weather.h"
#include "core/resource_key.h"
#include "game/battle_loader.h"
#include "game/character_manager.h"

#include <cstring>

std::map<unsigned int, short> g_TrackLabels;

void CreateCommonManagers() {
    LoadCommonPatterns();
    g_CharacterManager = new CharacterManager;
    g_BackgroundManager = new BackgroundManager;
    g_WeatherManager = new WeatherManager;
    g_EffectManager = new CEffectManager<EffectObject>;
    g_PracticeSettings = new PracticeSettings;
    g_EffectManager->Load("data/effect/effect.pat", 256);
    g_WeatherManager->Load();

    // HUD labels use the resource key of the stage track.
    char tracks[] = {
        0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        30, 31, 32, 33, 34, 35, 40, 41, 42, 43
    };
    char path[MAX_PATH];
    for (unsigned int i = 0; i < sizeof(tracks); ++i) {
        wsprintfA(path, "data/bgm/st%02d.ogg", tracks[i]);
        unsigned int key = ResourceKey(path, strlen(path));
        g_TrackLabels.insert(std::make_pair(key, static_cast<short>(900 + tracks[i])));
    }
}

void DestroyCommonManagers() {
    DestroyBattleManagers();
    g_WeatherManager->Clear();
    g_EffectManager->Clear();
    delete g_PracticeSettings;
    delete g_EffectManager;
    delete g_WeatherManager;
    delete g_BackgroundManager;
    delete g_CharacterManager;
    ReleaseCommonPatterns();
}
