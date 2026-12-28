#include "battle/cut_in.h"
#include "core/character_name.h"
#include "core/math.h"

#include <windows.h>

SpellCutIn::~SpellCutIn() {
    if (texture) {
        g_TextureManager.Release(texture);
        texture = 0;
    }
}

void SpellCutIn::Load(int id, int player) {
    this->player = player;
    char path[MAX_PATH];
    wsprintfA(path, "data/stand/cutin/%s.bmp", CharacterName(id));
    unsigned int width;
    unsigned int height;
    texture = g_TextureManager.Load(path, &width, &height);
    sprite.SetTexture(texture, 0, 0, width - 1, height);
    if (this->player == 1) {
        sprite.SetScale(-1, 1);
    }
    phase = kHidden;
}

void SpellCutIn::Start() {
    phase = kEntering;
    x = -640;
    time = 0;
    alpha = 128;
    sprite.SetColor(0x80ffffff);
}

void SpellCutIn::Update() {
    int previous = phase;
    if (phase < 0) {
        return;
    }
    switch (phase) {
    case kEntering:
        x = static_cast<float>((Sin(time * 3) - 1.0) * 480.0 - 64.0);
        if (player == 1) {
            x = static_cast<float>(640.0 - x);
        }
        if (time == 30) {
            phase = kHolding;
        }
        break;
    // Entry lasts through tick 30. Holding consumes one more tick before fading.
    case kHolding:
        if (time == 0) {
            phase = kFading;
        }
        break;
    case kFading:
        if (alpha) {
            alpha -= 2;
        } else {
            phase = kHidden;
        }
        sprite.SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
        break;
    }
    if (previous == phase) {
        ++time;
    } else {
        time = 0;
    }
}

void SpellCutIn::Render() {
    if (phase >= 0) {
        sprite.Draw(x, 32.0f);
    }
}
