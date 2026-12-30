#include "input/menu_connect.h"
#include "input/connection_pattern.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "io/game_config.h"
#include "io/system.h"
#include "core/sound.h"

bool CMenuConnect::UpdateCommands() {
    const InputCounters* held = &g_MenuController->held;
    if (command_cursor.Update()) {
        PlaySystemSound(kMenuMove);
    }
    if (held->buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        step = kChooseEndpoint;
        switch (command_cursor.index) {
        case kOpenHost:
            port = config->host_port;
            state = kHost;
            BeginPort();
            break;
        case kEnterAddress:
            for (int i = 0; i < 4; ++i) {
                address[i] = config->address[i];
            }
            port = config->client_port;
            state = kAddress;
            BeginAddress();
            break;
        case kFromFavorites:
            if (BeginFavorites()) {
                ShowMessage("接続先を選択してください");
                state = kFavorites;
            }
            break;
        case kFromHistory:
            if (BeginHistory()) {
                ShowMessage("接続先を選択してください");
                state = kHistory;
            }
            break;
        case kFromClipboard: {
            char text[1024];
            g_System.ReadClipboardText(text, sizeof(text));
            std::string input(text);
            pattern::Expression address_pattern(
                "(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
            pattern::Matches match;
            if (pattern::Search(input, match, address_pattern)) {
                state = kClipboard;
                std::string prompt;
                prompt = match.Text() + " へ接続します";
                ReadEndpoint(match.Text());
                ShowConfirmation(prompt.c_str(), true);
            }
            break;
        }
        case kChooseProfile:
            state = kProfiles;
            break;
        case kBack:
            return false;
        }
    } else if (held->buttons[1] == 1) {
        PlaySystemSound(kMenuCancel);
        return false;
    }
    if (KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return false;
    }
    return true;
}
