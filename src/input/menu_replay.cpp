#include "input/menu_replay.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "core/sound.h"

void CMenuReplay::OnResume() {
    g_RequestedMenu = kNoMenu;
}

bool CMenuReplay::Update() {
    guides[0].Update();
    guides[1].Update();
    if (state == kChooseCommand) {
        guides[0].visible = true;
        guides[1].visible = false;
    } else {
        guides[0].visible = false;
        guides[1].visible = true;
    }
    if (KeyPressed(DIK_ESCAPE)) {
        return false;
    }
    switch (state) {
    case kChooseCommand:
        return UpdateCommands();
    case kChooseReplay:
        return UpdatePlayback();
    case kChooseDeletion:
        return UpdateDelete();
    }
    return true;
}

bool CMenuReplay::UpdateCommands() {
    InputCounters& held = g_MenuController->held;
    if (command_cursor.Update()) {
        PlaySystemSound(kMenuMove);
    }
    if (held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        switch (command_cursor.index) {
        case kPlay:
            if (files.Count()) {
                state = kChooseReplay;
                commands[kDelete]->SetColor(0xff808080);
                commands[kBack]->SetColor(0xff808080);
            }
            break;
        case kDelete:
            if (files.Count()) {
                state = kChooseDeletion;
                deletion = kBrowsing;
                commands[kPlay]->SetColor(0xff808080);
                commands[kBack]->SetColor(0xff808080);
            }
            break;
        case kBack:
            return false;
        }
    } else if (held.buttons[1] == 1) {
        PlaySystemSound(kMenuCancel);
        return false;
    }
    return true;
}

void CMenuReplay::Draw() {
    seat.Draw(40.0f, 88.0f);
    if (state == kChooseCommand) {
        DrawMenuCursor(commands[command_cursor.index]->position.x,
                       commands[command_cursor.index]->position.y + 5.0f, 128.0f);
    } else {
        path.Draw(72.0f, 376.0f);
        DrawMenuCursor(304.0f, (file_cursor.index - file_cursor.first) * 16.0f + 128.0f,
                       256.0f);
    }
    if (files.Count()) {
        for (unsigned i = 0; i < kVisibleRows; ++i) {
            files.DrawName(304.0f, i * 16.0f + 128.0f, file_cursor.first + i);
        }
    }
    design.Draw();
    guides[0].Draw();
    guides[1].Draw();
    DrawDialog();
}
