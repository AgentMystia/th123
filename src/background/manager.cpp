#include "background/manager.h"
#include "background/background.h"
#include "battle/weather.h"

void BackgroundManager::DrawBack() {
    g_WeatherManager->DrawSky();
    g_WeatherManager->DrawEffects(-2);
    for (Layers::iterator it = layers.begin(); it != layers.end(); ++it) {
        (*it)->DrawBack();
    }
    DrawOverlay();
}

void BackgroundManager::DrawMiddle() {
    for (Layers::iterator it = layers.begin(); it != layers.end(); ++it) {
        (*it)->DrawMiddle();
    }
    g_WeatherManager->DrawEffects(-1);
}

void BackgroundManager::DrawFront() {
    for (Layers::iterator it = layers.begin(); it != layers.end(); ++it) {
        (*it)->DrawFront();
    }
    g_WeatherManager->DrawEffects(1);
}

void BackgroundManager::TransformShadow(CEffectSprite& sprite) {
    if (!layers.empty()) {
        layers.back()->TransformShadow(sprite);
    }
}
