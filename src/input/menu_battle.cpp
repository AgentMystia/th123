#include "input/menu_battle.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/profile.h"
#include "input/profile_keys.h"
#include "battle/battle_manager.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/save_replay.h"
#include "io/game_config.h"

CMenuBattle::CMenuBattle(CBattleManagerBase* battle) {
    manager = battle;
    commands.clear();
    if (GameMode() == kStoryMode || GameMode() == kArcadeMode || GameMode() == kVersusCpuMode) {
        design.Load("data/menu/battle/pauseStory.dat");
        commands.push_back(kResume);
        commands.push_back(kKeysOne);
        commands.push_back(kSelect);
        commands.push_back(kTitle);
        FindRows();
    } else if (GameMode() == kScenarioMode) {
        design.Load("data/menu/battle/pausePractice.dat");
        commands.push_back(kResume);
        commands.push_back(kKeysOne);
        commands.push_back(kTitle);
        FindRows();
    } else {
        design.Load("data/menu/battle/pause.dat");
        commands.push_back(kResume);
        commands.push_back(kKeysOne);
        commands.push_back(kKeysTwo);
        commands.push_back(kSelect);
        commands.push_back(kTitle);
        FindRows();
    }
    cursor.Bind(g_MenuController, MenuCursor::kVertical, commands.size());
    state = kCommands;
}

CMenuBattle::~CMenuBattle() {
    design.Clear();
}

void CMenuBattle::Draw() {
    DrawMenuCursor(rows[cursor.index]->position.x, rows[cursor.index]->position.y + 5.0f, 256.0f);
    design.Draw();
    DrawDialog();
}

__forceinline void CMenuBattle::LeaveBattle(unsigned command) {
    if (command == kSelect) {
        manager->outcome = 1;
    } else {
        manager->outcome = 2;
    }
}

bool CMenuBattle::Update() {
    if (manager->outcome) {
        return true;
    }
    InputCounters& held = g_MenuController->held;
    switch (state) {
    case kCommands:
        if (cursor.Update()) {
            PlaySystemSound(kMenuMove);
        }
        if (held.buttons[0] == 1) {
            PlaySystemSound(kMenuConfirm);
            switch (commands[cursor.index]) {
            case kResume:
                return false;
            case kKeysOne:
                OpenMenu(new CProfileKeyConfig(Profile(0), 0));
                break;
            case kKeysTwo:
                OpenMenu(new CProfileKeyConfig(Profile(1), 1));
                break;
            case kSelect:
            case kTitle:
                if (ReplayMode() == kReplayRecord) {
                    if (GetGameConfig()->replay_save_mode == 0 ||
                        GetGameConfig()->replay_save_mode == 1) {
                        SaveCurrentReplay();
                        LeaveBattle(commands[cursor.index]);
                    } else if (GetGameConfig()->replay_save_mode == 4) {
                        state = static_cast<signed char>(commands[cursor.index] * 10);
                        if (commands[cursor.index] == kSelect) {
                            ShowConfirmation("セレクトへ戻ります。リプレイを保存しますか？", false);
                        } else {
                            ShowConfirmation("タイトルに戻ります。リプレイを保存しますか？", false);
                        }
                    } else {
                        LeaveBattle(commands[cursor.index]);
                    }
                } else {
                    LeaveBattle(commands[cursor.index]);
                }
                break;
            }
        } else if (held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuCancel);
            return false;
        }
        break;
    case kAskSelect:
    case kAskTitle:
        switch (UpdateConfirmation()) {
        case kDialogYes:
            ++state;
            SaveCurrentReplay();
            ShowMessage("リプレイを保存しました");
            break;
        case kDialogNo:
            if (state == kAskSelect) {
                manager->outcome = 1;
            } else {
                manager->outcome = 2;
            }
            // Fall through to leave the prompt on either negative answer.
        case kDialogCanceled:
            state = kCommands;
            break;
        }
        break;
    case kSavedSelect:
    case kSavedTitle:
        if (UpdateMessage() != kDialogWaiting) {
            if (state == kSavedSelect) {
                manager->outcome = 1;
            } else {
                manager->outcome = 2;
            }
        }
        break;
    }
    return true;
}
