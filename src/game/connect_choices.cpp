#include "input/menu_connect.h"
#include "io/game_config.h"
#include <cstdarg>
#include <cstring>
#include <cwchar>

// Share the regular string implementation with the rest of the menu. Only
// the formatter and its three callers need whole-program optimization.
extern template std::string& std::string::assign(const char*, size_t);

int CMenuConnect::FormatAddress(wchar_t* address, size_t size, const wchar_t* format, ...) {
    va_list args;
    va_start(args, format);
    int length = _vswprintf_c_l(address, size, format, NULL, args);
    va_end(args);
    return length;
}

void CMenuConnect::UpdateClipboard() {
    switch (UpdateConfirmation()) {
    case kDialogYes:
        FormatAddress(address_text, MAX_PATH, L"%S", endpoint.c_str());
        step = kAskToPlay;
        break;
    case kDialogCanceled:
    case kDialogNo:
        state = kCommands;
        break;
    }
}

void CMenuConnect::UpdateAddress() {
    guides[2].visible = true;
    switch (EditAddress()) {
    case kDialogAccepted: {
        FormatAddress(address_text, MAX_PATH, L"%d.%d.%d.%d",
                      address[0], address[1], address[2], address[3]);
        char buffer[MAX_PATH];
        wsprintfA(buffer, "%d.%d.%d.%d", address[0], address[1], address[2], address[3]);
        endpoint.assign(buffer, std::strlen(buffer));
        for (int i = 0; i < 4; ++i) {
            config->address[i] = address[i];
        }
        config->client_port = port;
        step = kAskToPlay;
        break;
    }
    case kDialogCanceled:
        state = kCommands;
        break;
    }
}

void CMenuConnect::UpdateList() {
    guides[6].visible = true;
    switch (SelectEntry()) {
    case kDialogAccepted:
        FormatAddress(address_text, MAX_PATH, L"%S", endpoint.c_str());
        step = kAskToPlay;
        break;
    case kDialogCanceled:
        state = kCommands;
        break;
    }
}
