#include "input/ime.h"

ImeState g_Ime;

// Preserve the dynamic initializer that sets the 1023-byte default at startup.
__declspec(noinline) ImeState::ImeState() {
    context = NULL;
    unknown_04 = 0;
    limit = kCapacity - 1;
    memset(text, 0, sizeof(text));
    memset(composition, 0, sizeof(composition));
    entered = false;
    text_changed = false;
    composition_changed = false;
    active = false;
}

void AcceptImeInput() {
    if (!g_Ime.text_changed && !g_Ime.composition_changed) {
        memset(g_Ime.composition, 0, sizeof(g_Ime.composition));
        g_Ime.entered = true;
    }
}
