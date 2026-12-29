#include "framework/scenes.h"
#include "input/controls.h"
#include "game/mode.h"
#include "game/match.h"
#include "graphics/design_elements.h"

CTitle::CTitle() {
    design.Load("data/scene/title/title.dat");
    design.Find(label_anchor, 300);
    design.Find(gear_anchor, 200);
    design.Find(highlight, 210);
    highlight->visible = true;
    highlight->offset.y = 65535.0f;

    char path[MAX_PATH];
    unsigned w, h;
    for (int i = 0; i < kLayerCount; ++i) {
        wsprintfA(path, "data/scene/title/%02d_back.bmp", 15 - i);
        layer_textures[i] = g_TextureManager.Load(path, &w, &h);
        if (i == 2) {
            layers[i].SetTexture(layer_textures[i], 0, 0, w, h, w / 2, h);
        } else {
            layers[i].SetTexture(layer_textures[i], 0, 0, w, h);
        }
        design.Find(layer_anchors[i], (15 - i) * 10);
    }
    design.Find(headings[0], 400);
    design.Find(headings[1], 410);
    design.Find(panel, 420);

    label_textures[0] = g_TextureManager.Load("data/scene/title/2_menu_moji1.bmp", &w, &h);
    labels.SetTexture(label_textures[0], 0, 0, w, h / kCommandCount);
    row_height = h / static_cast<float>(kCommandCount);
    label_textures[1] = g_TextureManager.Load("data/scene/title/2_menu_moji2.bmp", &w, &h);
    selected_label.SetTexture(label_textures[1], 0, 0, w, h / kCommandCount);
    gear_texture = g_TextureManager.Load("data/scene/title/2_menu_gear.bmp", &w, &h);
    gear.SetTexture(gear_texture, 0, 0, w, h, w / 2, h / 2);

    cursor.Bind(MenuInput(), MenuCursor::kVertical, kCommandCount);
    state = kOpening;
    slide = 0;
    if (ReplayMode() == kReplayPlayback && GameMode() != kSpectatorMode) {
        cursor.index = kReplay;
    } else {
        switch (GameMode()) {
        case kStoryMode: cursor.index = kStory; break;
        case kArcadeMode: cursor.index = kArcade; break;
        case kVersusCpuMode: cursor.index = kVersusComputer; break;
        case kVersusPlayerMode: cursor.index = kVersusPlayer; break;
        case kHostMode:
        case kClientMode:
        case kSpectatorMode: cursor.index = kConnect; break;
        case kPracticeMode: cursor.index = kPractice; break;
        case kScenarioMode: cursor.index = kResults; break;
        }
    }

    opening.Initialize();
    opening.Load("data/scene/opening/opening.txt");
    frame = 0;
    after_ending = false;
    ending_frame = 0;
    panel->offset.x = -160.0f;
    label_anchor->offset.x = -160.0f;
}

CTitle::~CTitle() {
    opening.Clear();
    for (int i = 0; i < kLayerCount; ++i) {
        g_TextureManager.Release(layer_textures[i]);
    }
    g_TextureManager.Release(label_textures[0]);
    g_TextureManager.Release(label_textures[1]);
    g_TextureManager.Release(gear_texture);
    design.Clear();
}
