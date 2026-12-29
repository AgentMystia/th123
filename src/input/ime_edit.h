#pragma once

#include "input/ime.h"
#include "io/text.h"

// Limit counts text bytes. A lead byte at the boundary also gets a NUL
// because the following byte has no room in the field.
static __forceinline void TrimImeText() {
    char* last = &g_Ime.text[g_Ime.limit - 1];
    if (IsSjisLeadByte(*last)) {
        *last = 0;
        g_Ime.text[g_Ime.limit] = 0;
    } else {
        last[1] = 0;
    }
}

static __forceinline void CopyToCaret(const char* value) {
    strncpy_s(g_Ime.text + g_Ime.caret, ImeState::kCapacity - g_Ime.caret, value,
              min(ImeState::kCapacity - g_Ime.caret, static_cast<int>(strlen(value))));
}
