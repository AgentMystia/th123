#include "game/dialogue.h"
#include "game/character_manager.h"
#include "battle/character.h"
#include "battle/environment.h"

static inline void PositionPiece(CSprite& piece, float origin, float height, float scale) {
    piece.SetOrigin(origin, height);
    piece.SetScale(scale, scale);
}

void DialogueWindow::DrawLine(DialogueLine& line) {
    float width = left_width + right_width + (line.width < 0 ? 0 : line.width);
    float x, y;
    float anchor_x, anchor_y;
    if (line.character_slot >= 0 && line.character_slot <= 3) {
        Character* actor = g_CharacterManager->Get(line.character_slot);
        x = (actor->position.x + line.x + g_Camera.offset.x) * g_Camera.scale;
        anchor_x = x;
        x = x - width * 0.5;
        // Leave a margin on both sides. An oversized balloon is centered
        // even though one or both of its edges will fall outside the screen.
        const double margin = 16.0;
        float right = 640.0 - width - margin;
        const float left = margin;
        if (x < left) {
            if (margin > right)
                x = (right + margin) * 0.5;
            else
                x = left;
        } else if (x > right) {
            if (margin > right)
                x = (right + margin) * 0.5;
            else
                x = right;
        }
        // The tail tracks the actor even when the box itself stops moving.
        if (anchor_x < 48)
            anchor_x = 48;
        else if (anchor_x > 592 - center_width)
            anchor_x = 640.0 - float(center_width) - 32.0 - margin;
        y = (line.y - actor->position.y + g_Camera.offset.y - loop_height / g_Camera.scale)
             * g_Camera.scale;
        anchor_y = y + loop_height;
    } else {
        x = line.x;
        y = line.y;
        anchor_x = x + width * 0.5;
        anchor_y = y + loop_height / 2;
    }

    const int frame = 10 - line.opening_frames;
    float scale;
    if (frame <= 0)
        scale = 0;
    else if (frame >= 10)
        scale = 1;
    else
        scale = frame / 10.0;

    PositionPiece(sprites[kLeft], anchor_x - x, loop_height, scale);
    sprites[kLeft].Draw(anchor_x, anchor_y);

    if (line.target_width > 0) {
        sprites[kLoop].SetTexture(textures[kLoop], 0, 0, line.width, loop_height);
        PositionPiece(sprites[kLoop], anchor_x - x - left_width, loop_height, scale);
        sprites[kLoop].Draw(anchor_x, anchor_y);
        PositionPiece(sprites[kRight], anchor_x - x - left_width - line.width, loop_height, scale);
        sprites[kRight].Draw(anchor_x, anchor_y);
        x = x + 32.0;
    } else {
        PositionPiece(sprites[kRight], anchor_x - x - left_width, loop_height, scale);
        sprites[kRight].Draw(anchor_x, anchor_y);
        x = x + 32.0 - float(line.target_width / 2);
    }

    if (line.tail == 1) {
        PositionPiece(sprites[kCenter], 0, loop_height, scale);
        sprites[kCenter].Draw(anchor_x, anchor_y);
    } else if (line.tail == 2) {
        PositionPiece(sprites[kCenterB], 0, loop_height, scale);
        sprites[kCenterB].Draw(anchor_x, anchor_y);
    }
    line.sprite.Draw(x, y + 28.0);
}
