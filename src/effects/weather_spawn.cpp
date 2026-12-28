#include "effects/stage_weather.h"
#include "battle/weather.h"

int g_StageWeather = 21;
unsigned int g_StageWeatherFrame;

void CreateStageEffect(short id, float x, float y, char direction, char layer) {
    g_WeatherManager->CreateEffect(id, x, y, direction, layer);
}
