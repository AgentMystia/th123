#pragma once

#include "graphics/sprite.h"

class SpellCutIn {
public:
    enum Phase { kHidden = -1, kEntering, kHolding, kFading };

    ~SpellCutIn();
    // Load once with a registered character ID and a player index of zero or one.
    void Load(int id, int player);
    void Start();
    void Update();
    void Render();

    TextureHandle texture;
    CSprite sprite;
    int player;
    int phase;
    int time;
    float x;
    unsigned char alpha;
};

TH123_SIZE(SpellCutIn, 0xac);
TH123_OFFSET(SpellCutIn, phase, 0x9c);
TH123_OFFSET(SpellCutIn, alpha, 0xa8);
