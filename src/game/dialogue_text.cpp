#include "game/dialogue.h"

void DialogueWindow::Say(const char* text, CFont* font, int tail, int slot, float x, float y) {
    int previous = -2; // No previous line, distinct from the fixed-position slot.
    int previous_width;
    if (!lines.empty()) {
        previous = lines.front().character_slot;
        previous_width = lines.front().width;
        lines.pop_front();
    }
    lines.push_back(DialogueLine());
    DialogueLine& line = lines.back();
    int text_width, text_height;
    line.texture = g_TextureManager.CreateText(text, font, 1024, 128, &text_width, &text_height);
    line.sprite.SetTexture(line.texture, 0, 0, text_width + 4, text_height + 4);
    line.text_width = text_width;
    line.text_height = text_height;
    line.x = x;
    line.y = y;
    line.tail = tail;
    line.character_slot = slot;
    line.opacity = 0;
    line.sprite.SetColor(0);
    line.target_width = line.text_width - left_width - right_width + 64;
    if (previous == slot) {
        line.width = previous_width;
        line.opening_frames = 0;
        line.expansion_frames = 6;
    } else {
        line.width = line.target_width;
        line.opening_frames = 10;
        line.expansion_frames = 0;
    }
}
