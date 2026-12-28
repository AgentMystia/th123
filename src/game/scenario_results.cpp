#include "game/scenario_results.h"
#include "core/math.h"
#include "core/random.h"
#include "graphics/design_elements.h"
#include "graphics/renderer.h"
#include "input/menu.h"
#include "input/progress.h"

ScenarioResults::ScenarioResults() {
    design.Load("data/infoeffect/result/result.dat");
    design.Find(title, 6);
    design.Find(rows[0], 3);
    design.Find(rows[1], 4);
    design.Find(rows[2], 5);
    title->visible = true;
    rows[0]->visible = true;
    rows[1]->visible = true;
    rows[2]->visible = true;
    rank_texture = g_TextureManager.Load("data/infoeffect/result/rankFont.bmp", 0, 0);
    rank_tile.SetTexture(rank_texture, 0, 0, 64, 64, 32, 32);
    for (int row = 0; row < kRows; ++row) {
        design.Find(markers[row], (row + 1) * 10);
        ranks[row] = 3;
    }
    visible = false;
}

ScenarioResults::~ScenarioResults() {
    g_TextureManager.Release(rank_texture);
    design.Clear();
}

// Loading another script hides the panel but carries the three ranks forward.
// Only a full reset (including the last frame of dismissal) restores them.
void ScenarioResults::Hide() {
    for (int i = 0; i < kRows; ++i) {
        colors[i] = 0;
        CDesignSprite* row = rows[i];
        row->offset.x = 640;
        row->offset.y = 0;
    }
    phase = kFadeIn;
    frame = 0;
    opacity = 0;
    visible = false;
}

void ScenarioResults::Reset() {
    for (int i = 0; i < kRows; ++i)
        ranks[i] = 3;
    Hide();
}

void ScenarioResults::Show() {
    visible = true;
}

static inline int AddRank(int rank, int delta) {
    return rank + delta < 0 ? 0 : rank + delta;
}

void ScenarioResults::Adjust(int first, int second, int third) {
    ranks[0] = AddRank(ranks[0], first);
    ranks[1] = AddRank(ranks[1], second);
    ranks[2] = AddRank(ranks[2], third);
}

void ScenarioResults::Dismiss() {
    if (visible && phase == kWait) {
        phase = kFadeOut;
        frame = 0;
        // Every row advances the generator, including a rank of zero.
        for (int i = 0; i < kRows; ++i) {
            if (int(RandomRange(3)) < ranks[i])
                GetGameProgress()->QueueRandomReward();
        }
    }
}

static inline void SetRankScale(CTile& tile, float scale) {
    tile.transform.scale.x = scale;
    tile.transform.scale.y = scale;
}

void ScenarioResults::Draw() {
    if (!visible)
        return;
    if (opacity) {
        g_Renderer.DrawRect(0, 0, 640, 480, (opacity * 3 / 4) << 24, true);
        DrawMenuGears(opacity);
    }
    title->SetColor((opacity << 24) | 0xffffff);
    design.Draw();
    for (int i = 0; i < kRows; ++i) {
        rank_tile.SetColor(colors[i]);
        SetRankScale(rank_tile, scales[i]);
        rank_tile.Draw(markers[i]->position.x + rows[i]->offset.x,
                       markers[i]->position.y, ranks[i], 0);
    }
}

void ScenarioResults::AnimateRank(int row, int time) {
    if (time > 15)
        time = 15;
    else if (time < 0)
        return;
    if (ranks[row]) {
        colors[row] = 0xffffffff;
        scales[row] = float((15 - time) / 7.5 + 1.0);
    } else {
        scales[row] = 1;
        colors[row] = ((time * 255 / 15) << 24) | 0xffffff;
    }
}

bool ScenarioResults::Update() {
    if (!visible)
        return false;
    signed char previous = phase;
    switch (phase) {
    case kFadeIn:
        if (frame <= 30) {
            opacity = static_cast<unsigned char>(frame * 255 / 30);
            if (frame == 30)
                phase = kReveal;
        }
        break;
    case kReveal:
        for (int i = 0; i < kRows; ++i) {
            if (frame >= i * 15 + 15 && frame <= i * 15 + 45) {
                CDesignSprite* row = rows[i];
                row->offset.x = (1.0 - Sin((frame - i * 15 - 15) * 3)) * 640.0;
                row->offset.y = 0;
            }
            AnimateRank(i, frame - i * 15 - 15);
        }
        if (frame == 75)
            phase = kWait;
        break;
    case kFadeOut:
        if (frame <= 60)
            opacity = static_cast<unsigned char>((60 - frame) * 255 / 60);
        for (int i = 0; i < kRows; ++i) {
            int angle = (frame - i * 10 - 10) * 3;
            if (angle > 0 && angle < 90) {
                CDesignSprite* row = rows[i];
                row->offset.x = (1.0 - Cos(angle)) * -640.0;
                row->offset.y = 0;
            }
        }
        if (frame == 60)
            Reset();
        break;
    default:
        return true;
    }
    if (phase == previous)
        ++frame;
    else
        frame = 0;
    return true;
}
