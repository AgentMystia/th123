#pragma once

#include "input/menu_connect.h"
#include "io/game_config.h"
#include "io/ini.h"
#include "../support/session_fixture.h"
#include "connect_command_checks.h"

static int connect_numbers;
static int session_requests;

// The texture module's number renderer has its own tests. Check the menu's
// coordinates and digit counts at the call boundary.
void CNumber::SetTexture(TextureHandle handle, int left, int top, int right, int bottom,
                         int columns, float spacing, int digits, int decimals, bool show_plus) {
    assert(testing_connect && handle && left == 1 && !top && right == 15 && bottom == 16);
    assert(columns == 10 && !spacing && !digits && !decimals && !show_plus);
}

void CNumber::DrawInteger(int value, float x, float y, int digits, char sign) {
    CMenuConnect& menu = *drawing_connect;
    assert(this == &menu.number && !sign && y == g_DialogBox->position.y + 32);
    if (menu.state == CMenuConnect::kHost) {
        assert(x == g_DialogBox->position.x + 192 && digits == 5 && value == int(menu.port));
    } else if (connect_numbers < 4) {
        assert(x == g_DialogBox->position.x + 74 + 49 * connect_numbers && digits == 3);
        assert(value == menu.address[connect_numbers]);
    } else {
        assert(x == g_DialogBox->position.x + 298 && digits == 5 && value == int(menu.port));
    }
    ++connect_numbers;
}

// Keep these tests local. The menu owns the dialogs and observes a simulated
// session. No network resources are created.
// The session remains a local fixture. Only the menu logic and the
// profile-name copy run here, without a transport or a real INI file.
IniFile g_Ini;

bool IniFile::Open(const char* filename) {
    assert(testing_connect && !strcmp(filename, "configex123.ini"));
    return standalone;
}

int IniFile::ReadInt(const char* section, const char* key) const {
    assert(standalone && !strcmp(section, "network") && !strcmp(key, "clientport"));
    return 65536 + 1234;
}

SessionVersion LinkedVersion() {
    SessionVersion version = { { 10, 11, 12, 13 } };
    return version;
}

SessionVersion StandaloneVersion() {
    SessionVersion version = { { 20, 21, 22, 23 } };
    return version;
}

CNetworkBase* CreateHost() {
    assert(testing_connect && g_Network && session_requests == 0);
    ++session_requests;
    return g_Network;
}

CNetworkBase* CreateClient() {
    assert(testing_connect && g_Network && session_requests >= 1);
    ++session_requests;
    return g_Network;
}

bool CNetworkUDP::Open(const SessionVersion& selected, unsigned short port) {
    assert(this == &g_Network->session);
    if (session_requests == 1) {
        assert(port == 10800 && selected.words[0] == 10);
    } else {
        assert(port == (standalone ? 1234 : 0));
        assert(selected.words[0] == (standalone ? 20 : 10));
    }
    version = alternate = selected;
    peer_limit = 16;
    return true;
}

bool CNetworkUDP::Request(const char* address, unsigned short port,
                               const SessionRequest* request, unsigned short size) {
    assert(this == &g_Network->session && peer_limit == 1);
    assert(!strcmp(address, "test-host") && port == 10800 && size == 40);
    assert(alternate.words[3] == (standalone ? 13 : 23));
    if (session_requests == 2) {
        assert(request->playing && request->name_length == 31);
        assert(Profile(0)->display_name == request->name);
    } else {
        assert(session_requests == 3 && !request->playing && !request->name_length);
    }
    return true;
}

static void CheckConnectDraw(CMenuConnect& menu, int numbers, int labels) {
    AttachDevice();
    g_Log.draw_count = 0;
    g_DialogDesign.cursor = g_DialogDesign.objects.begin();
    drawing_connect = &menu;
    connect_numbers = address_labels = 0;
    menu.Draw();
    drawing_connect = NULL;
    assert(connect_numbers == numbers && address_labels == labels);
}

static void TestConnectEditor(CMenuConnect& menu) {
    InputCounters& held = g_MenuController->held;
    menu.state = CMenuConnect::kAddress;
    menu.step = CMenuConnect::kChooseEndpoint;
    menu.address[0] = 123;
    menu.address[1] = menu.address[2] = menu.address[3] = 0;
    menu.port = 10800;
    menu.BeginAddress();
    assert(menu.editor.horizontal.count == 17 && menu.editor.vertical.index == 8);
    held.horizontal = held.vertical = 1;
    assert(menu.EditAddress() == kDialogWaiting && menu.editor.horizontal.index == 1);
    assert(menu.editor.vertical.index == 7 && menu.address[0] == 123);
    held.horizontal = 0;
    assert(menu.EditAddress() == kDialogWaiting && menu.address[0] == 113);
    g_MenuController->Clear();
    menu.editor.horizontal.index = 11;
    held.horizontal = 1;
    assert(menu.EditAddress() == kDialogWaiting && menu.editor.vertical.index == 8);
    held.horizontal = 0;
    held.vertical = -1;
    assert(menu.EditAddress() == kDialogWaiting && menu.port == 20800);
    g_MenuController->Clear();
    CheckConnectDraw(menu, 5, 0);
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(menu.EditAddress() == kDialogCanceled && !g_DialogBox->visible);
    SetKeyHeld(DIK_ESCAPE, 0);
    menu.BeginAddress();
    held.buttons[0] = 1;
    assert(menu.Update() && menu.step == CMenuConnect::kAskToPlay);
    assert(menu.endpoint == "113.0.0.0" && !wcscmp(menu.address_text, L"113.0.0.0"));
    assert(menu.config->address[0] == 113 && menu.config->client_port == 20800);
    g_MenuController->Clear();
}

static void TestConnectLists(CMenuConnect& menu) {
    InputCounters& held = g_MenuController->held;
    menu.state = CMenuConnect::kHistory;
    menu.step = CMenuConnect::kChooseEndpoint;
    menu.config->history.clear();
    assert(!menu.BeginHistory() && !menu.list_texture && menu.entries.empty());
    menu.config->history.push_back("first");
    menu.config->history.push_back("second:12000");
    assert(menu.BeginHistory() && menu.entries.size() == 2);
    assert(menu.list_cursor.count == 2 && menu.list_cursor.visible == 1);
    held.vertical = held.buttons[0] = 1;
    assert(menu.SelectEntry() == kDialogWaiting && menu.list_cursor.index == 1);
    CheckConnectDraw(menu, 0, 1);
    held.vertical = 0;
    assert(menu.Update() && menu.step == CMenuConnect::kAskToPlay);
    assert(menu.guides[6].visible && !wcscmp(menu.address_text, L"second"));
    assert(menu.endpoint == "second" && menu.port == 12000);
    g_MenuController->Clear();
    menu.ReadEndpoint("first");
    assert(menu.endpoint == "first" && menu.port == 10800);

    menu.state = CMenuConnect::kFavorites;
    assert(!menu.BeginFavorites() && !menu.list_texture && menu.entries.empty());
    HANDLE file = CreateFileA("address.txt", GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0);
    assert(file != INVALID_HANDLE_VALUE);
    std::string text = "one:1234\r\n\ntwo\n";
    for (int i = 0; i < 20; ++i) {
        text += "other\r\n";
    }
    DWORD written;
    assert(WriteFile(file, text.c_str(), text.size(), &written, 0));
    assert(written == text.size() && CloseHandle(file));
    assert(menu.BeginFavorites() && menu.entries.size() == 16);
    assert(menu.entries[0] == "one:1234" && menu.entries[1] == "two");
    assert(menu.list_cursor.count == 16 && !menu.list_cursor.index);
    held.buttons[1] = 1;
    assert(menu.SelectEntry() == kDialogCanceled);
    g_MenuController->Clear();
    assert(DeleteFileA("address.txt"));

    // This entry is supplied directly, without accessing the clipboard.
    menu.state = CMenuConnect::kClipboard;
    menu.step = CMenuConnect::kChooseEndpoint;
    menu.ReadEndpoint("temporary-entry:1234");
    menu.ShowConfirmation("Connect?", false);
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    menu.state = CMenuConnect::kClipboard;
    menu.ShowConfirmation("Connect?", true);
    assert(menu.Update() && menu.step == CMenuConnect::kAskToPlay);
    assert(!wcscmp(menu.address_text, L"temporary-entry"));

    // A shorter entry replaces the entire previous label, including its suffix.
    menu.step = CMenuConnect::kChooseEndpoint;
    menu.ReadEndpoint("test-host:11111");
    menu.ShowConfirmation("Connect?", true);
    assert(menu.Update() && menu.step == CMenuConnect::kAskToPlay);
    assert(!wcscmp(menu.address_text, L"test-host"));
    g_MenuController->Clear();
}

static void TestConnectDialogs(CMenuConnect& menu, SessionFixture& peer) {
    InputCounters& held = g_MenuController->held;
    const std::string original_name = Profile(0)->display_name;
    Profile(0)->display_name.assign(31, 'x');
    const int previous_closes = network_closes;
    standalone = true;
    menu.state = CMenuConnect::kHost;
    menu.step = CMenuConnect::kEnterPort;
    menu.port = 10809;
    menu.BeginPort();
    assert(menu.editor.horizontal.count == 5 && menu.editor.vertical.index == 8);
    held.horizontal = -1;
    assert(menu.Update() && menu.editor.horizontal.index == 4 && !menu.editor.vertical.index);
    held.horizontal = 0;
    held.vertical = -1;
    assert(menu.Update() && menu.port == 10800 && menu.guides[2].visible);
    g_MenuController->Clear();
    CheckConnectDraw(menu, 1, 0);
    held.buttons[0] = 1;
    assert(menu.Update() && menu.config->host_port == 10800 && g_YesSelected->visible);
    assert(menu.Update() && menu.allow_spectators && session_requests == 1);
    g_MenuController->Clear();
    assert(peer.allow_spectators && peer.identity.names[0] == Profile(0)->display_name);
    assert(peer.session.alternate.words[0] == 20 && peer.session.peer_limit == 1);
    peer.host_ready = true;
    assert(menu.Update() && menu.step == CMenuConnect::kLeaving);
    assert(g_RequestedMenu == kSceneSelectSV && g_ActiveMenu == 4);
    menu.OnResume();
    assert(menu.state == CMenuConnect::kCommands && !g_DialogBox->visible);
    assert(g_RequestedMenu == kNoMenu);

    menu.state = CMenuConnect::kHistory;
    menu.step = CMenuConnect::kAskToPlay;
    assert(menu.Update() && menu.step == CMenuConnect::kChooseMode);
    held.buttons[0] = 1;
    assert(menu.Update() && menu.playing && session_requests == 2);
    g_MenuController->Clear();
    peer.session.status = 9;
    standalone = false;
    peer.reply = 1;
    assert(menu.Update() && menu.step == CMenuConnect::kOfferWatch);
    held.buttons[0] = 1;
    assert(menu.Update() && !menu.playing && session_requests == 3);
    g_MenuController->Clear();
    assert(network_closes == previous_closes + 3);
    standalone = true;
    Profile(0)->display_name = original_name;
    peer.session.status = 0;
    menu.ReadEndpoint("second:12000");
    assert(menu.Update() && menu.step == CMenuConnect::kLeaving);
    assert(menu.config->history.size() == 2 && menu.config->history[0] == "second:12000");
    assert(menu.config->history[1] == "first");
    assert(g_RequestedMenu == kSceneLoadingWatch && g_ActiveMenu == 6);
    menu.OnResume();

    menu.config->history.push_back("third");
    menu.config->history.push_back("fourth");
    menu.config->history.push_back("fifth");
    menu.ReadEndpoint("new");
    menu.state = CMenuConnect::kHistory;
    menu.step = CMenuConnect::kWaitingToPlay;
    assert(menu.Update() && menu.step == CMenuConnect::kLeaving);
    assert(g_RequestedMenu == kSceneSelectCL && g_ActiveMenu == 5);
    assert(menu.config->history.size() == 5 && menu.config->history.front() == "new:10800");
    assert(menu.config->history.back() == "fourth");
    menu.OnResume();

    menu.state = CMenuConnect::kHistory;
    menu.step = CMenuConnect::kWaitingToPlay;
    peer.session.status = 6;
    assert(menu.Update() && menu.step == CMenuConnect::kError && g_DialogBox->visible);
    int closes = network_closes;
    held.buttons[1] = 1;
    assert(menu.Update() && !menu.network && network_closes == closes + 1);
    assert(menu.state == CMenuConnect::kCommands);
    g_MenuController->Clear();
}

static void TestConnectMenu() {
    testing_connect = true;
    SessionFixture peer;
    g_Network = &peer;
    g_MenuController->Clear();
    int active = g_ActiveMenu;
    {
        CMenuConnect menu;
        assert(menu.network == &peer && menu.config == &g_Config);
        assert(menu.command_cursor.count == 7 && menu.commands[6]->visible);
        assert(menu.number.value->Integer() == 0);
        GameConfig settings;
        menu.config = &settings;
        TestConnectCommands(menu);
        TestConnectEditor(menu);
        TestConnectLists(menu);
        TestConnectDialogs(menu, peer);
        menu.state = CMenuConnect::kProfiles;
        menu.command_cursor.index = CMenuConnect::kChooseProfile;
        g_ProfileCursor.index = g_ProfileList.FindName("example.pf");
        assert(g_ProfileCursor.index >= 0);
        int saves = selection_saves;
        load_succeeds = true;
        g_MenuController->held.buttons[0] = 1;
        assert(menu.Update() && menu.state == CMenuConnect::kCommands && menu.guides[1].visible);
        assert(selection_saves == saves + 1 && menu.commands[0]->sprite.vertices[0].color == 0xff808080);
        g_MenuController->Clear();
    }
    g_Network = NULL;
    g_ActiveMenu = active;
    testing_connect = false;
}
