#include "background/manager.h"
#include "background/background.h"
#include "battle/weather.h"
#include "effects/stage_weather.h"

void BackgroundManager::Update() {
    if (visibility_delta) {
        int next = visibility + visibility_delta;
        if (next > 255) {
            visibility = 255;
        } else if (next < 60) {
            visibility = 60;
        } else {
            visibility = static_cast<unsigned char>(next);
        }
        visibility_delta = 0;
        UpdateStageWeather(21);
    } else {
        if (visibility < 245) {
            visibility += 10;
        } else {
            visibility = 255;
        }
        UpdateStageWeather(g_WeatherManager->weather);
    }

    u[0] += 0.005f;
    v[0] += 0.005f;
    u[1] += 0.005f;
    v[1] += 0.005f;
    if (tint.x < g_WeatherManager->tint.x * g_WeatherManager->strength) {
        tint.x = min(tint.x + 0.01f, g_WeatherManager->tint.x * g_WeatherManager->strength);
    } else if (tint.x > g_WeatherManager->tint.x * g_WeatherManager->strength) {
        tint.x = max(tint.x - 0.01f, g_WeatherManager->tint.x * g_WeatherManager->strength);
    }
    if (tint.y < g_WeatherManager->tint.y * g_WeatherManager->strength) {
        tint.y = min(tint.y + 0.01f, g_WeatherManager->tint.y * g_WeatherManager->strength);
    } else if (tint.y > g_WeatherManager->tint.y * g_WeatherManager->strength) {
        tint.y = max(tint.y - 0.01f, g_WeatherManager->tint.y * g_WeatherManager->strength);
    }
    // Blue compares against the unscaled channel when decreasing.
    if (tint.z < g_WeatherManager->tint.z * g_WeatherManager->strength) {
        tint.z = min(tint.z + 0.01f, g_WeatherManager->tint.z * g_WeatherManager->strength);
    } else if (tint.z > g_WeatherManager->tint.z) {
        tint.z = max(tint.z - 0.01f, g_WeatherManager->tint.z * g_WeatherManager->strength);
    }
    g_WeatherManager->Update();

    if (!layers.empty()) {
        if (layers.size() > 1) {
            Layers::iterator it = layers.begin();
            while (it != layers.end()) {
                (*it)->SetTint(tint.x, tint.y, tint.z);
                (*it)->SetOffset(offset.x, offset.y);
                (*it)->UpdateFade();
                if ((*it)->fade == BackgroundBase::kHidden) {
                    retiring.push_back(*it);
                    SetEvent(release_ready);
                    it = layers.erase(it);
                } else {
                    (*it)->Update();
                    ++it;
                }
            }
        } else {
            layers.front()->SetTint(tint.x, tint.y, tint.z);
            layers.front()->SetOffset(offset.x, offset.y);
            layers.front()->UpdateFade();
            layers.front()->Update();
        }
    }
    ++frame;
}
