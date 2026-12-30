#pragma once

#include "input/connection_pattern.h"
#include "input/menu_connect.h"
#include "io/system.h"

// The real reader is exercised separately by file_test. Menu tests never
// open the system clipboard.
static const char* clipboard_text;

void CSystem::ReadClipboardText(char* buffer, size_t capacity) const {
    assert(clipboard_text && capacity == 1024);
    assert(strcpy_s(buffer, capacity, clipboard_text) == 0);
}

namespace pattern {

struct TestControl : ControlBlock {
    int released;
    int destroyed;

    virtual void Dispose() { ++released; }
    virtual void Destroy() { ++destroyed; }
};

static TestControl test_control;

void Expression::Compile(const char* first, const char* last, unsigned flags) {
    assert(!flags && !storage.object && !storage.control);
    assert(std::string(first, last) ==
           "(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    test_control.references = test_control.weak_references = 1;
    storage.control = &test_control;
}

// Supply the captures for one fixed example. The menu uses index zero for
// the whole match and strips the surrounding text.
bool SearchRange(std::string::const_iterator first, std::string::const_iterator last,
                 Matches& result, const Expression& expression, unsigned flags,
                 std::string::const_iterator base) {
    assert(first == base && !flags && result.captures.empty());
    if (std::string(first, last) == "no address") {
        return false;
    }
    assert(std::string(first, last) == "host=192.0.2.1:12000!");
    result.captures.resize(4);
    result.captures[1].first = first;
    result.captures[1].last = first + 5;
    result.captures[1].matched = true;
    result.captures[2].first = first + 5;
    result.captures[2].last = last - 1;
    result.captures[2].matched = true;
    assert(result.Text(-1) == "host=" && result.Text(-2).empty());
    assert(result.Text(1).empty() && result.Text(2).empty());
    return true;
}

}

static void TestConnectCommands(CMenuConnect& menu) {
    InputCounters& held = g_MenuController->held;
    menu.config->host_port = 10990;
    menu.config->client_port = 10991;
    menu.config->address[0] = 192;
    menu.config->address[1] = 0;
    menu.config->address[2] = 2;
    menu.config->address[3] = 1;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuConnect::kHost && !menu.step);
    assert(menu.port == 10990 && menu.guides[0].visible);
    menu.OnResume();

    held.vertical = 1;
    assert(menu.Update() && menu.state == CMenuConnect::kAddress && !menu.step);
    assert(menu.port == 10991 && menu.address[0] == 192 && menu.address[3] == 1);
    held.vertical = 0;
    menu.OnResume();

    menu.command_cursor.index = CMenuConnect::kFromFavorites;
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    menu.command_cursor.index = CMenuConnect::kFromHistory;
    menu.config->history.clear();
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    menu.config->history.push_back("first");
    assert(menu.Update() && menu.state == CMenuConnect::kHistory && g_DialogBox->visible);
    menu.OnResume();

    menu.command_cursor.index = CMenuConnect::kFromClipboard;
    clipboard_text = "no address";
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    clipboard_text = "host=192.0.2.1:12000!";
    assert(menu.Update() && menu.state == CMenuConnect::kClipboard);
    assert(menu.endpoint == "192.0.2.1" && menu.port == 12000);
    assert(g_YesSelected->visible && pattern::test_control.released == 2);
    assert(pattern::test_control.destroyed == 2);
    clipboard_text = NULL;
    menu.OnResume();

    menu.command_cursor.index = CMenuConnect::kChooseProfile;
    assert(menu.Update() && menu.state == CMenuConnect::kProfiles);
    menu.OnResume();
    menu.command_cursor.index = CMenuConnect::kBack;
    assert(!menu.Update());
    g_MenuController->Clear();
    held.buttons[1] = 1;
    assert(!menu.Update());
    g_MenuController->Clear();
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(!menu.Update());
    SetKeyHeld(DIK_ESCAPE, 0);
}
