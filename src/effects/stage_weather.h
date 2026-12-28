#pragma once

// The stage can temporarily suppress the effects associated with visible weather.
extern int g_StageWeather;
extern unsigned int g_StageWeatherFrame;

void UpdateStageWeather(int weather);
void CreateStageEffect(short id, float x, float y, char direction, char layer);
