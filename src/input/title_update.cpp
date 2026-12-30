#include "framework/scenes.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_connect.h"
#include "input/menu_music.h"
#include "input/menu_config.h"
#include "input/menu_replay.h"
#include "input/menu_result.h"
#include "input/profile_menu.h"
#include "input/story_results.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "replay/replay.h"
#include "sound/track.h"

int CTitle::Update() {
    Animate();
    switch (g_RequestedMenu) {
    case kSceneSelectSV:
        BeginMatch(kHostMode, kReplayRecord);
        return kSceneSelectSV;
    case kSceneSelectCL:
        BeginMatch(kClientMode, kReplayRecord);
        return kSceneSelectCL;
    case kSceneLoadingWatch:
        BeginMatch(kSpectatorMode, kReplayPlayback);
        return kSceneLoadingWatch;
    case kSceneLoading:
        if (g_ActiveMenu != 7) {
            if (CurrentReplay()->header.mode == kStoryMode) {
                BeginMatch(kStoryMode, kReplayPlayback);
            } else if (CurrentReplay()->header.mode == kScenarioMode) {
                BeginMatch(kScenarioMode, kReplayPlayback);
            } else {
                BeginMatch(kVersusPlayerMode, kReplayPlayback);
            }
        }
        FadeOutStageTrack(1000, 0);
        return kSceneLoading;
    case kSceneTitle:
        PopMenu();
        PlayStageTrack("data/bgm/op2.ogg");
        break;
    }
    if (HasVisibleMenu()) {
        return kSceneTitle;
    }

    if (after_ending) {
        ++ending_frame;
        if (ending_frame > 300 || MenuCounters()->buttons[0] == 1
            || MenuCounters()->buttons[2] == 1 || KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(61);
            OpenMenu(new CMenuEnd(NULL));
            after_ending = false;
        }
        return kSceneTitle;
    }
    if (MenuCounters()->buttons[0] == 1) {
        PlaySystemSound(61);
        headings[0]->visible = true;
        headings[1]->visible = true;
        panel->visible = true;
        state = kCommands;
    }
    if (state == kOpening) {
        if (!opening.Update()) {
            headings[0]->visible = true;
            headings[1]->visible = true;
            panel->visible = true;
            state = kPrompt;
        }
        return kSceneTitle;
    }
    if (slide < kSlideFrames) {
        return kSceneTitle;
    }

    const InputCounters* held = MenuCounters();
    if (cursor.Update()) {
        PlaySystemSound(59);
    }
    if (held->buttons[0] == 1) {
        PlaySystemSound(61);
        switch (cursor.index) {
        case kStory:
            BeginMatch(kStoryMode, kReplayRecord);
            return kSceneSelectScenario;
        case kArcade:
            BeginMatch(kArcadeMode, kReplayOff);
            return kSceneSelectScenario;
        case kVersusComputer:
            BeginMatch(kVersusCpuMode, kReplayRecord);
            return kSceneSelect;
        case kVersusPlayer:
            BeginMatch(kVersusPlayerMode, kReplayRecord);
            return kSceneSelect;
        case kConnect:
            OpenMenu(new CMenuConnect);
            break;
        case kPractice:
            BeginMatch(kPracticeMode, kReplayOff);
            return kSceneSelect;
        case kReplay:
            OpenMenu(new CMenuReplay);
            break;
        case kMusic:
            OpenMenu(new CMenuMusic);
            break;
        case kResults:
            OpenMenu(new CMenuResult);
            break;
        case kProfile:
            OpenMenu(new CProfileMenu);
            break;
        case kConfig:
            OpenMenu(new CMenuConfig);
            break;
        case kExit:
            return -1;
        }
    }
    if (held->buttons[1] == 1) {
        PlaySystemSound(kMenuCancel);
        cursor.index = kExit;
    }
    return kSceneTitle;
}
