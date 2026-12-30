#include "input/menu_connect.h"
#include "input/menu_assets.h"

void CMenuConnect::OnResume() {
    state = kCommands;
    g_DialogBox->visible = false;
    g_RequestedMenu = kNoMenu;
}

bool CMenuConnect::Update() {
    for (int i = 0; i < kGuideCount; ++i) {
        guides[i].Update();
        guides[i].visible = false;
    }
    if (state != kProfiles) {
        for (int i = 0; i < kCommandCount; ++i) {
            commands[i]->SetColor(0xffffffff);
        }
    } else {
        for (int i = 0; i < kCommandCount; ++i) {
            if (command_cursor.index == i) {
                commands[i]->SetColor(0xffffffff);
            } else {
                commands[i]->SetColor(0xff808080);
            }
        }
    }
    switch (state) {
    case kCommands:
        guides[0].visible = true;
        return UpdateCommands();
    case kHost:
        return UpdateHost();
    case kAddress:
    case kHistory:
    case kFavorites:
    case kClipboard:
        return UpdateClient();
    case kProfiles:
        guides[1].visible = true;
        return UpdateProfiles();
    }
    return true;
}

void CMenuConnect::Draw() {
    if (state == kProfiles) {
        DrawProfileList(true);
    } else {
        DrawProfileList(false);
        CDesignSprite* command = commands[command_cursor.index];
        DrawMenuCursor(command->position.x, command->position.y + 5.0, 256.0f);
    }
    design.Draw();
    DrawDialog();
    switch (state) {
    case kHost:
        if (step == 0) {
            float x = g_DialogBox->position.x + 192.0;
            float y = g_DialogBox->position.y + 32.0;
            number.DrawInteger(port, x, y, 5, 0);
            marker.Draw(x - (4 - editor.horizontal.index) * 14, y);
        }
        break;
    case kAddress:
        if (step == 0) {
            float x = g_DialogBox->position.x + 32.0;
            float y = g_DialogBox->position.y + 32.0;
            separators.Draw(x, y);
            for (int i = 0; i < 4; ++i) {
                number.DrawInteger(address[i], x + 42.0 + i * 49.0, y, 3, 0);
            }
            number.DrawInteger(port, x + 266.0, y, 5, 0);
            // Each digit spans two cells. The three dots and colon each take one.
            int offset = editor.horizontal.index * 2;
            offset += (editor.horizontal.index >= 3);
            offset += (editor.horizontal.index >= 6);
            offset += (editor.horizontal.index >= 9);
            offset += (editor.horizontal.index >= 12);
            marker.Draw(x + 14.0 + offset * 7.0, y);
        }
        break;
    case kHistory:
    case kFavorites:
        if (step == 0) {
            list.Draw(g_DialogBox->position.x + 300.0 - 256.0, g_DialogBox->position.y + 40.0,
                      0, list_cursor.index);
        }
        break;
    }
    for (int i = 0; i < kGuideCount; ++i) {
        guides[i].Draw();
    }
}
