#pragma once

#include "battle/weather.h"

#include "background/manager.h"
#include "battle/character.h"
#include "effects/stage_weather.h"

__forceinline void WeatherManager::InitializeState() {
    effects.ReleaseAll();
    current_sky = -2;
    weather = Character::kNoWeather;
    g_StageWeather = Character::kNoWeather;
    g_StageWeatherFrame = 0;
    strength = 1;
    layers.clear();
    ChangeStage(g_StageId);
    tint.x = 0;
    tint.y = 0;
    tint.z = 0;
}
