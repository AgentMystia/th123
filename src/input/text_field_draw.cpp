#include "input/text_field.h"
#include "input/ime.h"
#include "graphics/renderer.h"

static __forceinline int Column(float x, int height, int index) {
    return static_cast<int>(x) + height * index / 2;
}

void TextField::Draw(float x, float y) {
    if (!g_Ime.active) {
        return;
    }

    int caret = g_Ime.caret;
    int composition_bytes = static_cast<int>(strlen(g_Ime.composition));
    int bytes = max(static_cast<int>(strlen(g_Ime.text)), caret + composition_bytes);
    // A composition covers the underlying bytes from the caret through its last column.
    RECT rect;
    for (int i = 0; i < bytes; ++i) {
        int left = Column(x, height, i);
        if (i >= caret && i < caret + composition_bytes) {
            int top = static_cast<int>(y);
            SetRect(&rect, left, top, left + height / 2, top + height + 1);
            D3DCOLOR color;
            switch (g_Ime.attributes[i - caret]) {
            case ATTR_INPUT:
                color = 0xffffffff;
                SetRect(&rect, left, top + height, left + height / 2, top + height + 1);
                break;
            case ATTR_TARGET_CONVERTED:
                color = 0xff6060d0;
                break;
            case ATTR_CONVERTED:
                color = 0xff808080;
                break;
            case ATTR_TARGET_NOTCONVERTED:
                color = 0xff6060f0;
                SetRect(&rect, left, top + height, left + height / 2, top + height + 1);
                break;
            default:
                color = 0;
                break;
            }
            if (color) {
                g_Renderer.DrawRect(rect, color, true);
            }
            if (composition_texture) {
                composition.Draw(static_cast<float>(left), y, i - caret, 0);
            }
        } else if (text_texture) {
            text.Draw(static_cast<float>(left), y, i, 0);
        }
    }
    if (frames % 60 < 30) {
        int top = static_cast<int>(y);
        SetRect(&rect, Column(x, height, caret), top,
                Column(x, height, caret) + 1, top + height + 1);
        g_Renderer.DrawRect(rect, 0xffffffff, true);
    }
}
