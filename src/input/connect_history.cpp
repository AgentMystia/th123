#include "input/menu_connect.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_assets.h"
#include "core/sound.h"
#include "io/game_config.h"

bool CMenuConnect::BeginHistory() {
    g_TextureManager.Release(list_texture);
    list_texture = 0;
    entries.clear();
    if (config->history.empty()) {
        return false;
    }
    CTile& labels = list;
    std::string text;
    for (unsigned i = 0; i < config->history.size(); ++i) {
        entries.push_back(config->history[i]);
        text += config->history[i] + "<br>";
    }
    list_texture = g_TextureManager.CreateText(text.c_str(), &g_DialogFont, 256, 256, NULL, NULL);
    labels.SetTexture(list_texture, 0, 0, 256, 16);
    list_cursor.Bind(MenuInput(), MenuCursor::kVertical, entries.size(), 1);
    return true;
}

DialogResult CMenuConnect::SelectEntry() {
    if (list_cursor.Update()) {
        PlaySystemSound(kMenuMove);
    } else if (MenuCounters()->buttons[0] == 1) {
        g_DialogBox->visible = false;
        PlaySystemSound(kMenuConfirm);
        ReadEndpoint(entries[list_cursor.index]);
        return kDialogAccepted;
    } else if (MenuCounters()->buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        g_DialogBox->visible = false;
        PlaySystemSound(kMenuCancel);
        return kDialogCanceled;
    }
    return kDialogWaiting;
}

void CMenuConnect::ReadEndpoint(const std::string& entry) {
    char buffer[1024];
    strncpy_s(buffer, sizeof(buffer), entry.c_str(), sizeof(buffer) - 1);
    char delimiter[] = ":";
    char* rest;
    char* host = strtok_s(buffer, delimiter, &rest);
    if (host) {
        endpoint = host;
        if (rest && strlen(rest)) {
            port = atoi(strtok_s(NULL, delimiter, &rest));
            return;
        }
    } else {
        endpoint = "";
    }
    port = 10800;
}
