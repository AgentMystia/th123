#include "game/dialogue.h"
#include "core/math.h"

ScenarioPortrait::~ScenarioPortrait() {
    g_TextureManager.Release(texture);
}

void ScenarioPortrait::Draw() {
    if (visible) {
        if (speaking)
            sprite.SetColor(0xffffffff);
        else
            sprite.SetColor(0x80ffffff);
        sprite.Draw(x - ((1.0 - Cos(slide * 3)) * distance + inactive_offset) * direction,
                    y + offset_y + inactive_offset);
    }
}

void ScenarioPortrait::Update() {
    if (showing) {
        if (slide > 0)
            --slide;
        visible = true;
    } else if (slide < 30) {
        if (++slide >= 30)
            visible = false;
    }
    if (speaking) {
        if (inactive_offset > 0)
            inactive_offset -= 2;
    } else if (inactive_offset < 20) {
        inactive_offset += 2;
    }
}

DialogueWindow::DialogueWindow() {}
DialogueWindow::~DialogueWindow() {}

void DialogueWindow::Draw() {
    for (Lines::iterator it = lines.begin(); it != lines.end(); ++it)
        DrawLine(*it);
}

void DialogueWindow::Release() {
    lines.clear();
    for (int i = 0; i < kPieces; ++i) {
        g_TextureManager.Release(textures[i]);
        textures[i] = 0;
    }
}

void DialogueWindow::Reset() {
    lines.clear();
}

void DialogueWindow::Load() {
    unsigned int width, height;
    textures[kLeft] = g_TextureManager.Load("data/scenario/effect/windowLeft.bmp", &width, &height);
    sprites[kLeft].SetTexture(textures[kLeft], 0, 0, width, height);
    left_width = width;

    textures[kRight] = g_TextureManager.Load("data/scenario/effect/windowRight.bmp", &width, &height);
    sprites[kRight].SetTexture(textures[kRight], 0, 0, width, height);
    right_width = width;

    // The tiled middle is stretched to fit the current line at draw time.
    textures[kLoop] = g_TextureManager.Load("data/scenario/effect/windowLoop.bmp", &width, &loop_height);

    textures[kCenter] = g_TextureManager.Load("data/scenario/effect/windowCenter.bmp", &center_width, &height);
    sprites[kCenter].SetTexture(textures[kCenter], 0, 0, center_width, height);
    textures[kCenterB] = g_TextureManager.Load("data/scenario/effect/windowCenterB.bmp", &width, &height);
    sprites[kCenterB].SetTexture(textures[kCenterB], 0, 0, width, height);
}

void DialogueWindow::Update() {
    for (Lines::iterator line = lines.begin(); line != lines.end(); ++line) {
        if (line->opening_frames) {
            --line->opening_frames;
        } else if (line->expansion_frames) {
            --line->expansion_frames;
        } else {
            if (line->opacity < 225)
                line->opacity += 30;
            else
                line->opacity = 255;
            line->sprite.SetColor((line->opacity << 24) | 0xffffff);
        }
        int target = line->target_width < 0 ? 0 : line->target_width;
        if (line->expansion_frames)
            line->width -= (line->width - target) / line->expansion_frames;
        else
            line->width = target;
    }
}
