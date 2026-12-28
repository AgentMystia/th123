#include "input/ime_edit.h"

// The original assumes the IME returns successful byte counts that fit the buffers.
void CommitImeComposition() {
    LONG bytes = ImmGetCompositionStringA(g_Ime.context, GCS_RESULTSTR, g_Ime.composition,
                                          ImeState::kCompositionCapacity - 1);
    g_Ime.composition[bytes] = 0;
    char tail[ImeState::kCapacity];
    strcpy_s(tail, sizeof(tail), g_Ime.text + g_Ime.caret);
    CopyToCaret(g_Ime.composition);
    g_Ime.caret += bytes;
    CopyToCaret(tail);
    if (g_Ime.caret > g_Ime.limit) {
        g_Ime.caret -= bytes;
    }
    TrimImeText();
    memset(g_Ime.composition, 0, sizeof(g_Ime.composition));
    g_Ime.text_changed = true;
}

void UpdateImeComposition() {
    if (ImmGetCompositionStringA(g_Ime.context, GCS_RESULTREADSTR, NULL, 0)) {
        CommitImeComposition();
    }
    LONG bytes = ImmGetCompositionStringA(g_Ime.context, GCS_COMPSTR, g_Ime.composition,
                                          ImeState::kCompositionCapacity - 1);
    g_Ime.composition[bytes] = 0;
    ImmGetCompositionStringA(g_Ime.context, GCS_COMPATTR, g_Ime.attributes,
                             ImeState::kCompositionCapacity - 1);
    ImmGetCompositionStringA(g_Ime.context, GCS_CURSORPOS, NULL, 0);
    g_Ime.composition_changed = true;
}
