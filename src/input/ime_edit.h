#pragma once

#include "input/ime.h"
#include "io/text.h"

// Limit includes only bytes of text. Leave room for the trailing NUL.
static __forceinline void TrimImeText() {
    if (IsSjisLeadByte(g_Ime.text[g_Ime.limit - 1])) {
        g_Ime.text[g_Ime.limit - 1] = 0;
        g_Ime.text[g_Ime.limit] = 0;
    } else {
        g_Ime.text[g_Ime.limit] = 0;
    }
}

static __forceinline void CopyToCaret(const char* value) {
    strncpy_s(g_Ime.text + g_Ime.caret, ImeState::kCapacity - g_Ime.caret, value,
              min(ImeState::kCapacity - g_Ime.caret, static_cast<int>(strlen(value))));
}
