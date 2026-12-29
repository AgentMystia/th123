#include "object_support.h"

#include "effects/stage_weather.h"
#include "io/text_resource.h"

#include <string>

int g_StageWeather;
unsigned int g_StageWeatherFrame;

namespace {

void AppendStage(std::string& table, int stage, int normal_sky) {
    char field[32];
    wsprintfA(field, "%d", stage);
    table += field;
    for (int weather = 0; weather < Character::kNoWeather; ++weather) {
        wsprintfA(field, ",%d", weather ? weather : -1);
        table += field;
    }
    wsprintfA(field, ",%d\n", normal_sky);
    table += field;
}

} // namespace

// Use the real parser and weather lookup with a repeated stage and a blank sky.
bool __fastcall TextResource::Open(const char* path) {
    assert(!strcmp(path, "data/csv/background/sky.csv"));
    std::string table;
    AppendStage(table, 3, 17);
    AppendStage(table, 4, 7);
    AppendStage(table, 3, 9);
    size = table.size();
    text = new char[size + 1];
    memcpy(text, table.c_str(), size + 1);
    return true;
}

int main() {
    g_StageId = 3;
    g_StageWeather = 5;
    g_StageWeatherFrame = 18;
    {
        WeatherManager manager;
        assert(g_WeatherManager == &manager);
        manager.Load();
        assert(capture.sky_patterns == 1);
        assert(capture.skies_loaded == 22 && capture.skies_bound == 22);
        assert(manager.textures.size() == 22 && manager.sprites.size() == 22);
        assert(manager.skies.size() == 2 && manager.skies[3].size() == 22);
        assert(manager.skies[3][0] == -1 && manager.skies[4][20] == 20);
        assert(manager.weather == Character::kNoWeather && manager.current_sky == 17);
        assert(g_StageWeather == Character::kNoWeather && !g_StageWeatherFrame);
        assert(manager.layers.size() == 1 && manager.layers[0].alpha == 255);
        assert(manager.layers[0].sprite == &manager.sprites[17]);
        assert(manager.layers[0].sprite->texture == 517);
        manager.ChangeStage(4);
        assert(manager.current_sky == 7 && manager.layers.size() == 2);
        manager.SetWeather(0);
        assert(manager.current_sky == -1 && !manager.layers[0].sprite);
        manager.Clear();
        assert(manager.skies.empty() && capture.skies_released == 22);
        assert(capture.releases == 1);
        // Releasing the handles leaves both vectors allocated.
        assert(manager.textures.size() == 22 && manager.sprites.size() == 22);
    }
    g_WeatherManager = 0;
    return 0;
}
