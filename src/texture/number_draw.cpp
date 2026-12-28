#include "graphics/design_elements.h"

#include <math.h>

// The sheet stores 0-9 followed by plus, minus and the decimal point.
enum { kMinus = 2, kLastDigit = 9, kDecimalPoint = 12 };

void CDesignNumber::Draw() {
    if (visible) {
        number.Draw(position.x + offset.x, position.y + offset.y);
    }
}

void CDesignNumber::Draw(float x, float y) {
    if (visible) {
        number.Draw(position.x + offset.x + x, position.y + offset.y + y);
    }
}

// Preserve the shared dispatch used by both virtual design draw methods.
__declspec(noinline) void CNumber::Draw(float x, float y) {
    if (decimals) {
        DrawFloat(value->Floating(), x, y, digits, decimals, show_plus);
    } else {
        DrawInteger(value->Integer(), x, y, digits, show_plus);
    }
}

__forceinline void CNumber::DrawWhole(int& number, float& cursor, float y, int& digits, char sign) {
    if (digits > 0) {
        while (digits > 0) {
            int digit = number % 10;
            DrawGlyph(digit, cursor, y);
            cursor -= (spacing + width) * scale.x;
            number /= 10;
            --digits;
        }
    } else {
        while (number >= 0) {
            int digit = number % 10;
            DrawGlyph(digit, cursor, y);
            number = number < 10 ? -1 : number / 10;
            cursor -= (spacing + width) * scale.x;
        }
    }
    if (sign) {
        int glyph = kLastDigit + sign;
        DrawGlyph(glyph, cursor, y);
    }
}

__forceinline void CNumber::DrawGlyph(int glyph, float x, float y) {
    tile.Draw(x, y, glyph % columns, glyph / columns);
}

void CNumber::DrawFloat(float input, float x, float y, int digits, int decimals, char show_sign) {
    char sign;
    if (input < 0) {
        input = -input;
        sign = kMinus;
    } else {
        sign = show_sign != 0;
    }
    // Match the 64-byte aligned stack frame used by this x87 conversion path.
    __declspec(align(64)) int number = int(input);
    float cursor = x - scale.x * width;
    if (decimals > 0) {
        int factor = 1;
        for (int i = 0; i < decimals; ++i) {
            factor *= 10;
        }
        int fraction = int(fmod(double(input), 1.0) * factor);
        while (decimals > 0) {
            int digit = fraction % 10;
            DrawGlyph(digit, cursor, y);
            cursor -= (spacing + width) * scale.x;
            fraction /= 10;
            --decimals;
        }
        // The point occupies 33% of a normal cell.
        cursor += (width + spacing) * scale.x * (1.0f - 0.33f);
        DrawGlyph(kDecimalPoint, cursor, y);
        cursor -= (spacing + width) * scale.x;
    }
    DrawWhole(number, cursor, y, digits, sign);
}

void CNumber::DrawInteger(int number, float x, float y, int digits, char sign) {
    if (number < 0) {
        number = -number;
        sign = kMinus;
    } else {
        sign = sign != 0;
    }
    float cursor = x - scale.x * width;
    DrawWhole(number, cursor, y, digits, sign);
}
