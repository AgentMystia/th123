#include "input/menu_cursor.h"

static const int kRepeatDelay = 30;

void MenuCursor::BindHorizontal(const CInputManager* controller, int items, int window) {
    Bind(controller, kHorizontal, items, window);
}

void MenuCursor::BindVertical(const CInputManager* controller, int items, int window) {
    Bind(controller, kVertical, items, window);
}

inline void MenuCursor::KeepVisible() {
    if (index >= first + visible) {
        first = index - visible + 1;
    }
    if (index < first) {
        first = index;
    }
}

bool MenuCursor::Update() {
    if (!axis) {
        return false;
    }

    int repeat_interval = 6;
    int held = *axis;
    int next;
    if (held == 1 || (held % repeat_interval == 0 && held > kRepeatDelay)) {
        next = (index + 1) % count;
    } else if (held == -1 || (held % repeat_interval == 0 && held < -kRepeatDelay)) {
        next = (count + index - 1) % count;
    } else {
        return false;
    }

    index = next;
    KeepVisible();
    return true;
}

void MenuCursor::PageUp() {
    if (!axis || visible <= 0 || count < visible) {
        return;
    }

    index -= visible;
    if (index < 0) {
        if (first == 0) {
            index += count;
            first = count - visible;
        } else {
            index = 0;
            first = 0;
        }
    } else {
        first -= visible;
    }
    if (first < 0) {
        first += count;
    }
    KeepVisible();
}

void MenuCursor::PageDown() {
    if (!axis || visible <= 0 || count < visible) {
        return;
    }

    index += visible;
    first += visible;
    if (index >= count) {
        if (first < count) {
            index = count - 1;
        } else {
            index -= first;
            first = 0;
        }
    }
    if (first >= count) {
        first -= count;
    }
    KeepVisible();
}
