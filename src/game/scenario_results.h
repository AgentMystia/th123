#pragma once

#include "graphics/design.h"
#include "graphics/tile.h"

// Three independently scored rows in the scenario result display.
struct ScenarioResults {
    enum { kRows = 3 };
    enum Phase { kFadeIn, kReveal, kWait, kFadeOut };

    ScenarioResults();
    ~ScenarioResults();
    void Reset();
    void Hide();
    void Show();
    void Adjust(int first, int second, int third);
    void Dismiss();
    bool Update();
    void Draw();
    void AnimateRank(int row, int time);

    bool visible;
    signed char phase;
    int frame;
    CDesignBase design;
    CDesignSprite* title;
    CDesignSprite* rows[kRows];
    CDesignObjectBase* markers[kRows];
    TextureHandle rank_texture;
    CTile rank_tile;
    int ranks[kRows];
    unsigned int colors[kRows];
    float scales[kRows];
    unsigned char opacity;
};

TH123_SIZE(ScenarioResults, 0x128);
TH123_OFFSET(ScenarioResults, design, 0x08);
TH123_OFFSET(ScenarioResults, rows, 0x40);
TH123_OFFSET(ScenarioResults, rank_texture, 0x58);
TH123_OFFSET(ScenarioResults, ranks, 0x100);
TH123_OFFSET(ScenarioResults, opacity, 0x124);
