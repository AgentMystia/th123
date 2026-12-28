#pragma once

#include "graphics/design.h"

#include <deque>

class Character;

struct ComboLabel {
    float offset;
    int slide_time;
    unsigned char index;
};

TH123_SIZE(ComboLabel, 0x0c);

class ComboLayout {
public:
    void Load();
    void Clear();
    void Render(float x, float y, Character* player, std::deque<ComboLabel>& entries);

    CDesignBase design;
    unsigned char unknown_34[0x10];
    CDesignSprite* labels[6];
    int hits;
    int damage;
    float rate;
    int limit;
};

TH123_SIZE(ComboLayout, 0x6c);

class ComboDisplay {
public:
    // Initialize binds the character. Reset starts a new combo on the same side.
    void Initialize(ComboLayout* layout, Character* player);
    void Reset();
    void Update();
    void Render();

    ComboLayout* layout;
    Character* player;
    float offset;
    float y;
    int hits;
    int slide_time;
    int time;
    unsigned char flags;
    std::deque<ComboLabel> labels;
};

TH123_SIZE(ComboDisplay, 0x34);
