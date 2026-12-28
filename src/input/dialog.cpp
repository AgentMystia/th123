#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/font.h"
#include "core/sound.h"

CDesignBase g_DialogDesign;
CDesignSprite* g_DialogBox;
CDesignSprite* g_YesSelected;
CDesignSprite* g_NoSelected;
CDesignSprite* g_YesIdle;
CDesignSprite* g_NoIdle;
MenuCursor g_DialogCursor;
CFont g_DialogFont;
TextureHandle g_DialogTexture;
CSprite g_DialogText;

static __forceinline void SetMessage(const char* text) {
    g_TextureManager.Release(g_DialogTexture);
    g_DialogTexture = g_TextureManager.CreateText(text, &g_DialogFont, 512, 32, NULL, NULL);
    g_DialogText.SetTexture(g_DialogTexture, 0, 0, 307, 18);
    g_DialogBox->visible = true;
}

void Menu::ShowConfirmation(const char* text, bool select_yes) {
    SetMessage(text);
    g_NoSelected->visible = !select_yes;
    g_YesIdle->visible = g_NoSelected->visible;
    g_YesSelected->visible = select_yes;
    g_NoIdle->visible = select_yes;
    g_DialogCursor.index = !select_yes;
}

DialogResult Menu::UpdateConfirmation() {
    if (g_DialogCursor.Update()) {
        PlaySystemSound(kMenuMove);
        if (g_DialogCursor.index == 0) {
            g_NoSelected->visible = false;
            g_YesIdle->visible = false;
            g_YesSelected->visible = true;
            g_NoIdle->visible = true;
        } else {
            g_NoSelected->visible = true;
            g_YesIdle->visible = true;
            g_YesSelected->visible = false;
            g_NoIdle->visible = false;
        }
    } else if (g_MenuController->held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        HideDialog();
        return g_DialogCursor.index == 0 ? kDialogYes : kDialogNo;
    } else if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        HideDialog();
        return kDialogCanceled;
    }
    return kDialogWaiting;
}

void Menu::ShowMessage(const char* text) {
    SetMessage(text);
}

DialogResult Menu::UpdateMessage() {
    if (g_MenuController->held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        g_DialogBox->visible = false;
        return kDialogAccepted;
    }
    if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        g_DialogBox->visible = false;
        return kDialogCanceled;
    }
    return kDialogWaiting;
}

void Menu::HideDialog() {
    g_DialogBox->visible = false;
    g_NoSelected->visible = false;
    g_YesIdle->visible = false;
    g_YesSelected->visible = false;
    g_NoIdle->visible = false;
}

void Menu::DrawDialog() {
    if (g_DialogBox->visible) {
        g_DialogDesign.Draw();
        g_DialogText.Draw(g_DialogBox->position.x + 4.0, g_DialogBox->position.y + 10.0);
    }
}
