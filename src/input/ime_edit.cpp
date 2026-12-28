#include "input/ime_edit.h"

void __stdcall InsertImeByte(char value) {
    if (strlen(g_Ime.composition) == 0) {
        g_Ime.composition[1] = 0;
        char tail[ImeState::kCapacity];
        strcpy_s(tail, sizeof(tail), g_Ime.text + g_Ime.caret);
        g_Ime.text[g_Ime.caret] = value;
        ++g_Ime.caret;
        CopyToCaret(tail);
        if (g_Ime.caret > g_Ime.limit) {
            --g_Ime.caret;
        }
        TrimImeText();
        g_Ime.text_changed = true;
    }
}

void DeleteImeCharacter() {
    if (g_Ime.text[g_Ime.caret]) {
        char tail[ImeState::kCapacity];
        if (IsSjisLeadByte(g_Ime.text[g_Ime.caret])) {
            strcpy_s(tail, sizeof(tail), g_Ime.text + g_Ime.caret + 2);
        } else {
            strcpy_s(tail, sizeof(tail), g_Ime.text + g_Ime.caret + 1);
        }
        g_Ime.text[g_Ime.caret] = 0;
        strncpy_s(g_Ime.text + g_Ime.caret, ImeState::kCapacity - g_Ime.caret, tail,
                  min(ImeState::kCapacity - 1 - g_Ime.caret, static_cast<int>(strlen(tail)) + 2));
        TrimImeText();
        g_Ime.text_changed = true;
    }
}
