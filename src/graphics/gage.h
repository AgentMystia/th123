#pragma once

#include "graphics/sprite.h"

#include <new>

struct IGageValue {
    virtual float Fraction() = 0;
};

template<class Pointer> class TGageValue : public IGageValue {
public:
    TGageValue(Pointer pointer, float minimum, float maximum)
        : value(pointer), minimum(minimum), range(maximum - minimum) {}

    virtual float Fraction() {
        return (*value - minimum) / range;
    }

    Pointer value;
    float minimum;
    float range;
};

class CGage : public CSprite {
public:
    enum Direction {
        kFromRight,
        kFromBottom,
        kFromLeft
    };

    CGage() : value(0) {}

    virtual ~CGage() {
        // IGageValue has no virtual destructor. Both adapters contain only borrowed data.
        if (value) {
            ::operator delete(value);
        }
    }

    void SetFillTexture(TextureHandle handle, int w, int h, Direction from);
    virtual void Draw(float x, float y);
    virtual void DrawWorld(float x, float y);

    template<class Pointer> void Bind(Pointer pointer, float minimum, float maximum) {
        if (value) {
            ::operator delete(value);
        }
        value = new TGageValue<Pointer>(pointer, minimum, maximum);
    }

    float uv_width;
    float uv_height;
    Direction direction;
    // Owns the value adapter. The game statistic it points to is borrowed.
    IGageValue* value;

private:
    CGage(const CGage&);
    CGage& operator=(const CGage&);
};

TH123_SIZE(CGage, 0xa4);
TH123_OFFSET(CGage, uv_width, 0x94);
TH123_OFFSET(CGage, direction, 0x9c);
TH123_OFFSET(CGage, value, 0xa0);
