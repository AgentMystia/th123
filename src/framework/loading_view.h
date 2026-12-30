#pragma once

#include "graphics/renderer.h"
#include "graphics/sprite.h"

// Both loading scenes put the gear axes on the sprite's pixel-center convention.
// Convert the unsigned dimensions to float before taking the double-precision half.
static inline void CenterGear(CSprite& sprite, unsigned int width, unsigned int height) {
    sprite.transform.origin.x = static_cast<float>(float(width) * 0.5 - 0.5);
    sprite.transform.origin.y = static_cast<float>(float(height) * 0.5 - 0.5);
}

template<class Scene>
static __forceinline void LoadBackdrop(Scene& scene) {
    scene.backdrop_texture = g_TextureManager.Load("data/scene/logo/kitou.bmp", 0, 0);
    scene.backdrop.SetTexture(scene.backdrop_texture, 0, 0, 640, 480);
    unsigned int width, height;
    scene.gear_texture = g_TextureManager.Load("data/scene/logo/gear.bmp", &width, &height);
    scene.gear.SetTexture(scene.gear_texture, 0, 0, width, height);
    CenterGear(scene.gear, width, height);
}

template<class Scene>
static __forceinline void DrawBackdrop(Scene& scene) {
    g_Renderer.Clear();
    scene.backdrop.Draw(0, 0);
    g_Renderer.SetFilterMode(kFilterLinear);
    scene.gear.transform.rotation = static_cast<float>(scene.frame);
    scene.gear.Draw(582, 446);
    scene.gear.transform.rotation = -static_cast<float>(scene.frame);
    scene.gear.Draw(605, 428);
    g_Renderer.SetFilterMode(kFilterPoint);
}
