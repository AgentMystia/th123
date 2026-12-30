#pragma once

#include "graphics/tile.h"

#include <new>

struct INumberValue {
    virtual int Integer() = 0;
    virtual float Floating() = 0;
};

template<class Pointer> class TNumberValue : public INumberValue {
public:
    explicit TNumberValue(Pointer pointer) : value(pointer) {}

    virtual int Integer() {
        return int(*value);
    }

    virtual float Floating() {
        return float(*value);
    }

    Pointer value;
};

// Draw decimal digits from a tile sheet, anchored at the right edge.
class CNumber : public IColor {
public:
    CNumber() { value = 0; }

    virtual ~CNumber() {
        // Adapters borrow a pointer and have no nontrivial destructor.
        if (value) {
            ::operator delete(value);
        }
    }

    virtual void SetColor(unsigned long color);
    virtual void SetColors(const unsigned long* colors);
    virtual void MultiplyColor(unsigned long color);

    template<class Pointer> void Bind(Pointer pointer) {
        if (value) {
            ::operator delete(value);
        }
        value = new TNumberValue<Pointer>(pointer);
    }

    void SetTexture(TextureHandle handle, int left, int top, int right, int bottom, int columns,
                    float spacing, int digits, int decimals, bool show_plus);
    // A positive digit count pads with zeros or keeps only the lowest digits.
    void DrawInteger(int number, float x, float y, int digits, char show_sign);

    float width;
    float spacing;
    Vec2 scale;
    int columns;
    int digits;
    int decimals;
    bool show_plus;
    INumberValue* value; // Owned adapter. Its target belongs to the caller.
    CTile tile;

private:
    friend class CDesignNumber;

    // Private renderer entry points use the calling convention selected by LTCG.
    void Draw(float x, float y);
    void DrawGlyph(int glyph, float x, float y);
    void DrawFloat(float input, float x, float y, int digits, int decimals, char show_sign);
    // Consume the remaining digits and advance the right-to-left cursor.
    void DrawWhole(int& number, float& cursor, float y, int& digits, char sign);

    CNumber(const CNumber&);
    CNumber& operator=(const CNumber&);
};

TH123_SIZE(CNumber, 0xcc);
TH123_OFFSET(CNumber, scale, 0x0c);
TH123_OFFSET(CNumber, columns, 0x14);
TH123_OFFSET(CNumber, value, 0x24);
TH123_OFFSET(CNumber, tile, 0x28);
