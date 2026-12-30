#pragma once

#include "input/input_manager.h"

// Bind axis to a signed hold counter or NULL. A bound cursor needs a positive
// count. With visible == 0, first follows index even when scrolling is unused.
struct MenuCursor {
    int count;
    int visible;
    const int* axis;
    int index;
    int first;

    enum Axis { kHorizontal, kVertical };
    void Bind(const CInputManager* controller, Axis direction, int items, int window = 0) {
        if (controller) {
            axis = direction == kHorizontal ? &controller->held.horizontal
                                            : &controller->held.vertical;
        } else {
            axis = NULL;
        }
        index = 0;
        first = 0;
        count = items;
        visible = window;
    }

    void BindHorizontal(const CInputManager* controller, int items, int window = 0);
    void BindVertical(const CInputManager* controller, int items, int window = 0);
    bool Update();
    void PageUp();
    void PageDown();

private:
    void KeepVisible();
};

// Update returns bit 0 for a horizontal step and bit 1 for a vertical step.
struct MenuGrid {
    MenuCursor horizontal;
    MenuCursor vertical;

    void Bind(const CInputManager* controller, int columns, int rows) {
        horizontal.Bind(controller, MenuCursor::kHorizontal, columns);
        vertical.Bind(controller, MenuCursor::kVertical, rows);
    }

    unsigned char Update() {
        return static_cast<unsigned>(horizontal.Update()) | (vertical.Update() << 1);
    }
};

TH123_SIZE(MenuCursor, 0x14);
TH123_OFFSET(MenuCursor, axis, 0x08);
TH123_OFFSET(MenuCursor, index, 0x0c);
TH123_SIZE(MenuGrid, 0x28);
