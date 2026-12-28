#include "input/ime.h"

void ImeState::SetActive(bool enable) {
    if (active == enable) {
        return;
    }
    active = enable;
    if (enable) {
        memset(text, 0, sizeof(text));
        memset(composition, 0, sizeof(composition));
        caret = 0;
    }
}

void ImeState::SetText(const char* value) {
    strcpy_s(text, sizeof(text), value);
    caret = 0;
}

const char* ImeState::ReadText() {
    text_changed = false;
    return text;
}

const char* ImeState::ReadComposition() {
    if (!composition_changed) {
        return NULL;
    }
    composition_changed = false;
    return composition;
}

bool ImeState::TakeEnter() {
    if (entered) {
        entered = false;
        return true;
    }
    return false;
}
