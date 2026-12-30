#include "input/menu_connect.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "io/game_config.h"
#include "core/sound.h"
#include "framework/scenes.h"
#include "game/mode.h"
#include "game/network_display.h"

bool CMenuConnect::UpdateHost() {
    switch (step) {
    case kEnterPort:
        guides[2].visible = true;
        switch (EditPort()) {
        case kDialogAccepted:
            step = kAllowSpectators;
            config->host_port = port;
            ShowConfirmation("観戦を有効にしますか？", true);
            break;
        case kDialogCanceled:
            state = kCommands;
            break;
        }
        break;
    case kAllowSpectators:
        guides[3].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogYes:
            allow_spectators = true;
            step = kWaitingForPlayer;
            ShowMessage("接続受付中");
            StartHost();
            break;
        case kDialogNo:
            allow_spectators = false;
            step = kWaitingForPlayer;
            ShowMessage("接続受付中");
            StartHost();
            break;
        case kDialogCanceled:
            BeginPort();
            step = kEnterPort;
            break;
        }
        break;
    case kWaitingForPlayer:
        guides[4].visible = true;
        if (network->host_ready) {
            PlaySystemSound(57);
            g_RequestedMenu = kSceneSelectSV;
            g_ActiveMenu = 4;
            step = kLeaving;
            return true;
        }
        if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuCancel);
            HideDialog();
            CloseNetwork();
            network = NULL;
            step = kEnterPort;
            BeginPort();
        }
        break;
    }
    return true;
}

bool CMenuConnect::UpdateClient() {
    switch (step) {
    case kChooseEndpoint:
        switch (state) {
        case kAddress:
            UpdateAddress();
            break;
        case kFavorites:
        case kHistory:
            UpdateList();
            break;
        case kClipboard:
            UpdateClipboard();
            break;
        }
        break;
    case kAskToPlay:
        ShowConfirmation("対戦をしますか？", true);
        step = kChooseMode;
        break;
    case kChooseMode:
        guides[3].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogYes:
            step = kWaitingToPlay;
            playing = true;
            break;
        case kDialogNo:
            step = kWaitingToWatch;
            playing = false;
            break;
        case kDialogCanceled:
            state = kCommands;
            return true;
        default:
            return true;
        }
        ShowMessage("接続中");
        StartClient();
        break;
    case kWaitingToPlay:
        guides[4].visible = true;
        switch (network->session.Status()) {
        case 0:
            PlaySystemSound(kMenuConfirm);
            g_RequestedMenu = kSceneSelectCL;
            g_ActiveMenu = 5;
            RememberAddress();
            step = kLeaving;
            return true;
        case 6:
            step = kError;
            ShowMessage("接続に失敗しました");
            break;
        case 9:
            switch (network->reply) {
            case 0:
                step = kError;
                ShowMessage("すでに対戦中です");
                break;
            case 1:
                step = kOfferWatch;
                ShowConfirmation("すでに対戦中です 観戦しますか？", true);
                break;
            default:
                step = kError;
                ShowMessage("接続に失敗しました");
                break;
            }
            break;
        }
        if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuCancel);
            state = kCommands;
            HideDialog();
            CloseNetwork();
            network = NULL;
        }
        break;
    case kOfferWatch:
        guides[3].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogYes:
            step = kWaitingToWatch;
            playing = false;
            ShowMessage("接続中");
            StartClient();
            break;
        case kDialogNo:
        case kDialogCanceled:
            state = kCommands;
            CloseNetwork();
            network = NULL;
            break;
        }
        break;
    case kWaitingToWatch:
        guides[4].visible = true;
        switch (network->session.Status()) {
        case 0:
            PlaySystemSound(kMenuConfirm);
            g_RequestedMenu = kSceneLoadingWatch;
            g_ActiveMenu = 6;
            RememberAddress();
            step = kLeaving;
            return true;
        case 6:
            step = kError;
            ShowMessage("接続に失敗しました");
            break;
        case 9:
            switch (network->reply) {
            case 0:
                ShowMessage("観戦を受け付けていません");
                break;
            case 1:
                ShowMessage("対戦が行われていません");
                break;
            default:
                ShowMessage("接続に失敗しました");
                break;
            }
            step = kError;
            break;
        }
        if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuCancel);
            state = kCommands;
            HideDialog();
            CloseNetwork();
            network = NULL;
        }
        break;
    case kError:
        guides[7].visible = true;
        if (UpdateMessage() != kDialogWaiting) {
            state = kCommands;
            CloseNetwork();
            network = NULL;
        }
        break;
    }
    return true;
}
