#pragma once

#include "graphics/sprite.h"

// Load before updating. The fade reaches its endpoints in 17 frames.
struct MenuGuide {
    MenuGuide();
    ~MenuGuide();

    void Load(int id);
    void Update();
    void Draw();

    bool visible;
    TextureHandle texture;
    CSprite sprite;
    float x;
    float width;
    unsigned char alpha;

private:
    void SetAlpha(unsigned char value) {
        alpha = value;
        sprite.SetColor((static_cast<unsigned>(value) << 24) | 0xffffff);
    }

    MenuGuide(const MenuGuide&);
    MenuGuide& operator=(const MenuGuide&);
};

TH123_SIZE(MenuGuide, 0xa8);
TH123_OFFSET(MenuGuide, sprite, 0x08);
TH123_OFFSET(MenuGuide, alpha, 0xa4);
