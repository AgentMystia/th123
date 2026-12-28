#include "battle/sprite_trail.h"
#include "battle/environment.h"
#include "graphics/renderer.h"

SpriteTrail::SpriteTrail() {
    capacity = 15;
    interval = 5;
    images.clear();
}

void SpriteTrail::SetInterval(char value) {
    interval = value;
}

void SpriteTrail::SetColorMask(unsigned long value) {
    color_mask = value;
}

void SpriteTrail::Pop() {
    if (images.size() > 0) {
        images.pop_front();
    }
}

void SpriteTrail::Add(const CSpriteEx& sprite, char blend) {
    images.push_back(Afterimage());
    images.back().sprite = sprite;
    images.back().blend = blend;
    if (static_cast<int>(images.size()) > capacity) {
        images.pop_front();
    }
}

void SpriteTrail::Draw() {
    if (images.size() == 0 || interval <= 0) {
        return;
    }
    std::list<Afterimage>::iterator it = images.begin();
    std::list<Afterimage>::iterator end = images.end();
    CSpriteEx sprite;
    // The first sample is one full interval into the history. Its opacity
    // still uses the zero-based index and the capacity, even during warmup.
    int index = 0;
    for (; it != end; ++it, ++index) {
        if (index % interval == interval - 1) {
            switch (it->blend) {
            case Afterimage::kAlpha: g_Renderer.SetBlendMode(kBlendAlpha); break;
            case Afterimage::kAdd: g_Renderer.SetBlendMode(kBlendAdd); break;
            case Afterimage::kSubtract: g_Renderer.SetBlendMode(kBlendSubtract); break;
            }
            unsigned long color = it->sprite.vertices[0].color;
            sprite = it->sprite;
            unsigned long alpha = (color >> 24) * index / capacity;
            sprite.vertices[0].color = sprite.vertices[1].color = sprite.vertices[2].color =
                sprite.vertices[3].color = (color & color_mask) | (alpha << 24);
            g_Camera.Apply(sprite);
            sprite.Draw();
        }
    }
}
