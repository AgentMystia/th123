#include "battle/weather_state.h"

#include "graphics/texture.h"
#include "io/csv.h"

#include <windows.h>

void WeatherManager::Clear() {
    skies.clear();
    for (unsigned int i = 0; i < textures.size(); ++i) {
        g_TextureManager.Release(textures[i]);
    }
    effects.Clear();
}

void WeatherManager::Load() {
    enum { kSkyCount = 22 };
    effects.Load("data/weather/effect/effect.pat", 0);
    textures.assign(kSkyCount, TextureHandle());
    sprites.assign(kSkyCount, CEffectSprite());
    for (int i = 0; i < kSkyCount; ++i) {
        char path[MAX_PATH];
        wsprintfA(path, "data/weather/%02d.bmp", i);
        unsigned int width, height;
        textures[i] = g_TextureManager.Load(path, &width, &height);
        sprites[i].SetTexture(textures[i], 0, 0, width, height, width / 2, height);
    }

    Csv csv;
    csv.Load("data/csv/background/sky.csv");
    for (;;) {
        char stage = static_cast<char>(csv.ReadInt());
        std::vector<char> row;
        row.assign(kSkyCount, 0);
        for (int i = 0; i <= Character::kNoWeather; ++i) {
            row[i] = static_cast<char>(csv.ReadInt());
        }
        skies.insert(std::pair<char, std::vector<char> >(stage, row));
        if (!csv.NextRow()) {
            break;
        }
    }
    InitializeState();
}
