#pragma once

#include "graphics/sprite.h"

#include <list>

struct Afterimage {
    enum Blend { kAlpha, kAdd, kSubtract };

    CSpriteEx sprite;
    char blend;
};

class SpriteTrail {
public:
    SpriteTrail();
    // A value of zero or less suppresses the trail without discarding its images.
    void SetInterval(char value);
    // Set before drawing. Typically only the RGB channels are preserved here.
    void SetColorMask(unsigned long value);
    void Pop();
    void Add(const CSpriteEx& sprite, char blend);
    void Draw();

    std::list<Afterimage> images;
    char interval;
    short capacity;
    unsigned long color_mask;
};

TH123_SIZE(Afterimage, 0xec);
TH123_SIZE(SpriteTrail, 0x14);
