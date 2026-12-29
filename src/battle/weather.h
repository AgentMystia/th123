#pragma once

#include "battle/effect_manager.h"
#include "layout.h"

#include <deque>
#include <map>
#include <vector>

struct SkyLayer {
    unsigned char alpha;
    CEffectSprite* sprite;
};

class WeatherManager {
public:
    WeatherManager();
    ~WeatherManager();

    void Load();
    void Clear();
    void Reset();

    // Every stage supplies one signed sky index for each weather.
    // A negative entry removes the current sky.
    void ChangeStage(char stage);
    void SetWeather(int weather);
    void Update();
    void CreateEffect(short id, float x, float y, char direction, char layer);
    void DrawEffects(char layer);
    void DrawSky();

    int weather;
    char current_sky;
    std::vector<TextureHandle> textures;
    std::vector<CEffectSprite> sprites;
    std::deque<SkyLayer> layers;
    std::map<char, std::vector<char> > skies;
    WeatherEffects effects;
    float strength;
    Vec3 tint;

private:
    __forceinline void InitializeState();
};

TH123_SIZE(SkyLayer, 0x08);
TH123_OFFSET(WeatherManager, sprites, 0x18);
TH123_OFFSET(WeatherManager, layers, 0x28);
TH123_OFFSET(WeatherManager, skies, 0x3c);
TH123_OFFSET(WeatherManager, effects, 0x48);
TH123_OFFSET(WeatherManager, strength, 0xdc);
TH123_OFFSET(WeatherManager, tint, 0xe0);

extern WeatherManager* g_WeatherManager;
extern std::map<int, int> g_WeatherEffects;
// The visible sky can differ from the gameplay weather in g_WeatherId.
extern int g_VisibleWeather;

int WeatherEffectId(int weather);
