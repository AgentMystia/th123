#include "framework/scenes.h"
#include "input/menu.h"
#include "game/mode.h"
#include "game/scene_menus.h"
#include "core/sound.h"

void CTitle::Enter(int previous_id) {
    if (previous_id == kSceneLogo) {
        state = kOpening;
        opening.Update();
    } else if (previous_id == kSceneEnding) {
        headings[0]->visible = true;
        headings[1]->visible = true;
        panel->visible = true;
        state = kPrompt;
        after_ending = true;
    } else {
        if (previous_id != kSceneSelectScenario && previous_id != kSceneOpening) {
            PlayStageTrack("data/bgm/op2.ogg");
        }
        state = kCommands;
    }
    CloseNetwork();
    SuspendSceneMenus(false);
}

void CTitle::Leave(int next_id) {
    if (HasVisibleMenu()) {
        SuspendSceneMenus(true);
    }
}
