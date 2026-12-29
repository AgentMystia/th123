#include "input/menu_result.h"
#include "input/menu_assets.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/progress.h"
#include "battle/battle_manager.h"
#include "battle/screen_fade.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/save_replay.h"
#include "io/game_config.h"

// Apply the automatic modes now. Return true if the player should choose instead.
static __forceinline bool PromptForReplay() {
    if (GetGameConfig()->replay_save_mode == 0 || GetGameConfig()->replay_save_mode == 1) {
        SaveCurrentReplay();
    } else if (GetGameConfig()->replay_save_mode != 2 && GetGameConfig()->replay_save_mode != 3) {
        return true;
    }
    return false;
}

CMenuContinue::CMenuContinue(CBattleManagerStory* battle) : manager(battle) {
    design.Load("data/menu/continue/continue.dat");
    if (!battle->continued && PromptForReplay()) {
        state = kAskSave;
        return;
    }
    state = kAskContinue;
}

CMenuContinue::~CMenuContinue() {
    design.Clear();
}

void CMenuContinue::Draw() {
    design.Draw();
    DrawDialog();
}

bool CMenuContinue::Update() {
    CBattleManagerStory* battle = manager;
    switch (state) {
    case kAskSave:
        ShowConfirmation("リプレイを保存しますか？", true);
        state = kChooseSave;
        break;
    case kChooseSave:
        switch (UpdateConfirmation()) {
        case kDialogYes:
            ShowMessage("リプレイを保存しました");
            SaveCurrentReplay();
            state = kSaved;
            break;
        case kDialogNo:
        case kDialogCanceled:
            state = kAskContinue;
            break;
        }
        break;
    case kSaved:
        switch (UpdateMessage()) {
        case kDialogAccepted:
        case kDialogCanceled:
            state = kAskContinue;
            break;
        }
        break;
    case kAskContinue: {
        char text[1024];
        wsprintfA(text, "コンティニューしますか？   あと%d回", battle->remaining_continues);
        ShowConfirmation(text, true);
        state = kChooseContinue;
        break;
    }
    case kChooseContinue:
        switch (UpdateConfirmation()) {
        case kDialogYes:
            --battle->remaining_continues;
            battle->continued = true;
            state = kFade;
            break;
        case kDialogNo:
        case kDialogCanceled:
            SetReplayMode(kReplayOff);
            OpenMenu(new CMenuEnd(battle));
            break;
        }
        break;
    case kFade:
        FadeOut(0xff000000, 60);
        state = kRestart;
        break;
    case kRestart:
        if (!IsFadingOut()) {
            battle->RestartAfterContinue();
            FadeIn(0xff000000, 60);
            return false;
        }
        break;
    }
    return true;
}

CMenuEnd::CMenuEnd(CBattleManagerBase* battle) : manager(battle) {
    design.Load("data/menu/result/result.dat");
    if (GameMode() == kScenarioMode) {
        state = kAskSave;
        g_RewardCount = 0;
        GetGameProgress()->ClearRewards();
    } else {
        state = kResults;
        BuildRewards();
    }
    HideDialog();
    if (CurrentNetwork()) {
        g_UseNetworkNames = true;
    }
}

CMenuEnd::~CMenuEnd() {
    g_UseNetworkNames = false;
    design.Clear();
}

void CMenuEnd::Draw() {
    design.Draw();
    DrawRewards();
    DrawDialog();
}

static __forceinline void FinishResults(CBattleManagerBase* battle, bool after_prompt) {
    if (battle) {
        battle->outcome = after_prompt && GameMode() == kScenarioMode ? 2 : 1;
    } else {
        g_RequestedMenu = 2;
    }
}

bool CMenuEnd::Update() {
    CBattleManagerBase* battle = manager;
    if (battle && battle->outcome) {
        return true;
    }
    switch (state) {
    case kResults:
        if (MenuCounters()->buttons[0] == 1 || MenuCounters()->buttons[1] == 1 ||
            KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuConfirm);
            if (ReplayMode() == kReplayRecord) {
                if (PromptForReplay()) {
                    state = kAskSave;
                } else {
                    FinishResults(battle, false);
                }
            } else {
                FinishResults(battle, false);
            }
        }
        break;
    case kAskSave:
        ShowConfirmation("リプレイを保存しますか？", false);
        state = kChooseSave;
        break;
    case kChooseSave:
        switch (UpdateConfirmation()) {
        case kDialogYes:
            ShowMessage("リプレイを保存しました");
            SaveCurrentReplay();
            state = kSaved;
            break;
        case kDialogNo:
        case kDialogCanceled:
            FinishResults(battle, true);
            break;
        }
        break;
    case kSaved:
        switch (UpdateMessage()) {
        case kDialogAccepted:
        case kDialogCanceled:
            FinishResults(battle, true);
            break;
        }
        break;
    }
    return true;
}
