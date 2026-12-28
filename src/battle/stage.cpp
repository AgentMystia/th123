#include "battle/environment.h"
#include "battle/character.h"

#include "battle/info_manager.h"
#include "background/manager.h"
#include "battle/weather.h"

void Environment::ChangeStage(int stage, int fade_frames) {
    g_BackgroundManager->ChangeStage(stage, fade_frames, true);
    g_WeatherManager->ChangeStage(stage);
}

void Environment::SetBackgroundOffset(float x, float y) {
    g_BackgroundManager->offset.x = x;
    g_BackgroundManager->offset.y = y;
}

void Environment::SetWeather(int weather) {
    g_VisibleWeather = weather;
    g_InfoManager->CreateEffect(WeatherEffectId(weather), 320, 42, 1, 1);
    g_WeatherManager->SetWeather(weather);
}

void Environment::SetForecast(int weather) {
    if (weather != Character::kNoWeather) {
        g_ForecastId = weather;
        g_InfoManager->CreateEffect(WeatherEffectId(weather) + 4, 320, 32, 1, 1);
    }
}

void AnimationObject::ShakeCamera(float amplitude) {
    g_Camera.Shake(amplitude);
}
