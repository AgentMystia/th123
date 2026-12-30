#pragma once

#include "input/connection_matcher.h"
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
static Program program;
static int searches;

void Expression::Compile(const char* first, const char* last, unsigned flags) {
    assert(!flags && !storage.object && !storage.control);
    assert(std::string(first, last) ==
           "(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    test_control.references = test_control.weak_references = 1;
    program.length = last - first;
    program.word_class = 24;
    storage.object = &program;
    storage.control = &test_control;
}

void ThrowInvalid(const std::invalid_argument& error) {
    throw error;
}

// Supply one result at the boundary of the search engine. The menu uses
// capture zero for the whole match and strips the surrounding text.
bool Matcher::FindNext() {
    ++searches;
    assert(first == base && position == first && flags == kPerl);
    assert(active == &output && !temporary.value && !partial);
    assert(!state && !saved_count && !stack && !stack_top);
    assert(repeat == &root && !root.previous && root.id == -1 && root.count == 0);
    assert(dot_mask == 3 && word_class == 24 && !ignore_case);
    Matches& result = *active;
    assert(result.captures.empty());
    if (std::string(first, last) == "no address") {
        return false;
    }
    assert(std::string(first, last) == "host=192.0.2.1:12000!");
    result.Reset(4, first, last);
    assert(result.captures.size() == 6);
    assert(result.Length(-1) == std::distance(first, last));
    assert(result.Text(-1).empty() && !result.Length(-2));
    for (size_t i = 2; i < result.captures.size(); ++i) {
        assert(!result.captures[i].matched);
        assert(result.captures[i].first == last && result.captures[i].last == last);
    }
    result.last_closed = 3;
    result.captures[2].matched = true;
    result.Reset(2, first, last);
    assert(!result.last_closed && !result.captures[2].matched);
    assert(result.captures.size() == 4 && result.captures[1].first == first);
    result.captures[2].first = first;
    result.Reset(2, first, last);
    assert(result.captures[2].first == last);
    assert(test_control.references == 1);
    {
        Shared owner = expression.Storage();
        owner = owner;
        assert(owner.object == &program && test_control.references == 2);
        result.SetNames(owner);
        assert(result.names.control == &test_control && test_control.references == 3);
    }
    assert(test_control.references == 2);
    result.SetNames(Shared());
    assert(test_control.references == 1 && !result.names.control);

    result.captures[1].last = first + 5;
    result.captures[1].matched = true;
    result.captures[2].first = first + 5;
    result.captures[2].last = last - 1;
    result.captures[2].matched = true;
    assert(result.Text(-1) == "host=" && result.Text(-2).empty());
    assert(result.Length(-1) == 5 && result.Length() == 15);
    assert(!result.Length(1) && !result.Length(2));
    assert(result.Text(1).empty() && result.Text(2).empty());
    return true;
}

static void TestMatcher() {
    Expression expression("(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    Matches output;
    std::string text("input");
    program.flags = kFailed;
    int before = searches;
    assert(!Search(text, output, expression));
    assert(searches == before);

    program.flags = 0;
    program.status = 1;
    bool rejected = false;
    try {
        Search(text, output, expression);
    } catch (const std::invalid_argument& error) {
        rejected = true;
        assert(!strcmp(error.what(), "Invalid regular expression object"));
    }
    assert(rejected && searches == before);
    program.status = 0;

    program.flags = kIgnoreCase | 1;
    program.length = 4;
    {
        Matcher m(text.begin(), text.end(), output, expression, 0x40, text.begin());
        assert(m.flags == (kPosix | 0x40) && m.ignore_case && m.dot_mask == 2);
        assert(m.temporary.value && m.active == m.temporary.value);
        assert(m.max_steps == 100080);
        {
            Repeat nested(m.repeat);
            nested.previous = m.repeat;
            m.repeat = &nested;
        }
        assert(m.repeat == &m.root);
    }
    {
        Matcher m(text.begin(), text.end(), output, expression, kPerl, text.begin());
        assert(m.flags == kPerl && m.active == &output);
    }

    program.flags = 0x1001;
    program.length = 0;
    {
        Matcher m(text.begin(), text.end(), output, expression, 0, text.begin());
        assert(m.flags == kPerl && m.max_steps == 100025);
    }
    {
        Matcher m(text.end(), text.end(), output, expression, 0, text.begin());
        assert(m.max_steps == 100001);
    }
    {
        std::string long_input(20000, 'x');
        Matcher m(long_input.begin(), long_input.end(), output, expression, 0, long_input.begin());
        assert(m.max_steps == 100000000);
    }
    program.length = ~0u;
    {
        Matcher m(text.begin(), text.end(), output, expression, 0, text.begin());
        assert(m.max_steps == ~static_cast<unsigned __int64>(0) - 2);
    }
    program.flags = 0;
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
    pattern::TestMatcher();
    assert(pattern::test_control.released == 3 && pattern::test_control.destroyed == 3);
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
