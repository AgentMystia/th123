#pragma once

#include "core/vector.h"
#include "graphics/renderer.h"

struct FrameStyle {
    BlendMode blend;
    unsigned long color;
    Vec2 scale;
    Vec3 rotation;
};

TH123_SIZE(FrameStyle, 0x1c);
