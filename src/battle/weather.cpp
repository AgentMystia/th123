#include "battle/character.h"
#include "battle/info_manager.h"
#include "battle/weather.h"
#include "battle/environment.h"

#include "background/manager.h"
#include "core/random.h"
#include "core/sound.h"
#include "graphics/renderer.h"

void WeatherManager::ChangeStage(char stage) {
    char sky = skies.find(stage)->second[weather];
    if (sky != current_sky) {
        current_sky = sky;
        SkyLayer layer;
        layer.alpha = 255;
        if (sky >= 0) {
            layer.sprite = &sprites[sky];
        } else {
            layer.sprite = 0;
        }
        layers.push_front(layer);
    }
}

void WeatherManager::SetWeather(int id) {
    if (weather != id) {
        weather = id;
        ChangeStage(g_StageId);
    }
}

int WeatherEffectId(int weather) {
    return g_WeatherEffects.find(weather)->second;
}

void WeatherManager::Update() {
    std::deque<SkyLayer>::iterator it = layers.begin();
    // ChangeStage always installs a front layer, even for a missing sky.
    ++it;
    while (it != layers.end()) {
        if (it->alpha) {
            it->alpha -= 15;
            ++it;
        } else {
            it = layers.erase(it);
        }
    }
    effects.Update();
}

void WeatherManager::DrawSky() {
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    // A missing sky leaves the background untouched when it is the first
    // layer. Later missing layers draw black using their outgoing alpha.
    for (std::deque<SkyLayer>::iterator it = layers.begin(); it != layers.end(); ++it) {
        CEffectSprite* sprite = it->sprite;
        if (sprite) {
            sprite->ResetTransform();
            sprite->ScaleX(3);
            sprite->ScaleY(3);
            sprite->ScaleZ(3);
            sprite->Translate(0, -100, 0);
            g_Camera.Apply(*sprite, 1, 1);
            sprite->SetColor((static_cast<unsigned long>(it->alpha) << 24) | 0xffffff);
            sprite->Draw();
        } else if (it != layers.begin()) {
            g_Renderer.DrawRect(0, 0, 640, 480, static_cast<unsigned long>(it->alpha) << 24, true);
        }
    }
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    g_Renderer.SetFilterMode(kFilterPoint);
}

void Environment::ActivateWeather(int weather, bool update_sky) {
    if (update_sky) {
        SetWeather(weather);
    }
    if (weather != Character::kNoWeather) {
        PlaySystemSound(53);
        g_InfoManager->CreateEffect(WeatherEffectId(weather) + 2, 320, 32, 1, 1);
    }
    g_ForecastId = weather;
    g_WeatherId = weather;
    if (weather == Character::kRandomWeather) {
        g_WeatherId = RandomRange(Character::kRandomWeather);
    }
}
