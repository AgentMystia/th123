#pragma once

#include "input/font.h"

void __stdcall DrawGlyph(CFont& font, unsigned code, int* text_width, int* text_height);
int __stdcall ParseTag(CFont& font, const char* text, int* text_width, int* text_height);

static __forceinline void NextTextLine(CFont& font) {
    font.x = font.style.margin_x + font.style.outline;
    font.y += font.style.line_spacing + font.style.height;
}

static __forceinline void ClearGradients(CFont& font) {
    while (!font.gradients.empty()) {
        delete[] font.gradients.front();
        font.gradients.pop_front();
    }
}
