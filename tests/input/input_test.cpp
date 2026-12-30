#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_cursor.h"
#include "input/menu.h"
#include "input/font.h"
#include "battle/screen_fade.h"
#include <assert.h>
#include <string.h>

// Supply the states that the platform and game setup normally populate.
ScreenFade g_ScreenFade;
signed char g_PlayerDevices[2] = { kNoDevice, kNoDevice };
CInputManager* g_PlayerInputs[2] = {};

static int NextAxis(int previous, int direction) {
    return previous * direction > 0 ? previous + direction : direction;
}

static void TestKeyboardAndPlayback() {
    CInputManagerEx live;
    CInputManagerEx replay;
    assert(!live.playback && live.input == 0);
    replay.playback = true;

    InputBindings bindings = {
        kKeyboardDevice,
        { DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT, DIK_Z, DIK_X, DIK_C, DIK_A,
          DIK_S, DIK_D, DIK_ESCAPE, DIK_Q }
    };
    live.SetBindings(bindings);
    InputCounters expected = {};
    for (unsigned mask = 0; mask < 0x10000; ++mask) {
        // Low seven keyboard bits vary even on release.
        unsigned char* state = g_DirectInput.keyboard_state.keys;
        state[bindings.keys[kBindUp]] = mask & 1 ? 0xff : 0x7f;
        state[bindings.keys[kBindDown]] = mask & 2 ? 0x80 : 0;
        state[bindings.keys[kBindLeft]] = mask & 4 ? 0x81 : 1;
        state[bindings.keys[kBindRight]] = mask & 8 ? 0x80 : 0;
        for (int i = 0; i < 8; ++i) {
            bool pressed = (mask & (0x10 << i)) != 0;
            state[bindings.keys[kFirstButtonBinding + i]] = pressed ? 0x80 : 0x01;
            expected.buttons[i] = pressed ? expected.buttons[i] + 1 : 0;
        }
        int x = mask & 4 ? -1 : (mask & 8 ? 1 : 0);
        int y = mask & 1 ? -1 : (mask & 2 ? 1 : 0);
        expected.horizontal = NextAxis(expected.horizontal, x);
        expected.vertical = NextAxis(expected.vertical, y);

        live.Update();
        replay.input = static_cast<unsigned short>(mask);
        replay.Update();

        assert(memcmp(&live.held, &expected, sizeof(expected)) == 0);
        assert(memcmp(&replay.held, &expected, sizeof(expected)) == 0);
        assert(replay.output == mask);
        unsigned canonical = mask & 0xfff;
        if (x < 0) {
            canonical &= ~8U;
        }
        if (y < 0) {
            canonical &= ~2U;
        }
        assert(live.output == canonical);
    }

    // An incomplete axis mapping freezes both directions. Scan codes use the low byte.
    bindings.keys[kBindLeft] = -1;
    bindings.keys[kFirstButtonBinding + 1] = -1;
    bindings.keys[kFirstButtonBinding + 2] = DIK_C + 256;
    memset(g_DirectInput.keyboard_state.keys, 0, sizeof(g_DirectInput.keyboard_state.keys));
    g_DirectInput.keyboard_state.keys[DIK_C] = 0x80;
    live.SetBindings(bindings);
    live.Update();
    assert(live.held.horizontal == expected.horizontal);
    assert(live.held.vertical == 0);
    assert(live.held.buttons[0] == 0);
    assert(live.held.buttons[1] == expected.buttons[1]);
    assert(live.held.buttons[2] == expected.buttons[2] + 1);
}

static void TestGamepad() {
    g_DirectInput.pad_count = 1;
    g_DirectInput.pad_states.push_back(DIJOYSTATE());
    g_DirectInput.button_counts.push_back(32);
    DIJOYSTATE& pad = g_DirectInput.pad_states[0];
    memset(&pad, 0, sizeof(pad));
    assert(g_DirectInput.Gamepad(-1) == NULL);
    assert(g_DirectInput.Gamepad(0) == &pad);
    assert(g_DirectInput.Gamepad(1) == NULL);
    assert(g_DirectInput.ButtonCount(-1) == 0);
    assert(g_DirectInput.ButtonCount(0) == 32);
    assert(g_DirectInput.ButtonCount(1) == 0);

    CInputManagerEx input;
    InputBindings bindings = { 0, { -1, -1, -1, -1, 31, 0, 1, 2, 3, 4, 5, -1 } };
    input.SetBindings(bindings);
    pad.lX = -500;
    pad.lY = 500;
    pad.rgbButtons[31] = 1;
    pad.rgbButtons[0] = 0x80;
    input.Update();
    assert(input.output == 0x30);

    pad.lX = -501;
    pad.lY = 501;
    pad.rgbButtons[0] = 0;
    input.Update();
    input.Update();
    assert(input.output == 0x16);
    assert(input.held.horizontal == -2 && input.held.vertical == 2);
    assert(input.held.buttons[0] == 3 && input.held.buttons[1] == 0);

    pad.lX = 1000;
    pad.lY = -1000;
    input.Update();
    assert(input.held.horizontal == 1 && input.held.vertical == -1);

    // A lost pad retains state until a disabled binding is applied.
    g_DirectInput.pad_count = 0;
    input.Update();
    assert(input.output == 0x19 && input.held.buttons[0] == 4);
    input.SetBindings(bindings);
    assert(input.bindings.device == kNoDevice);
    assert(input.bindings.keys[kFirstButtonBinding + 0] == 0);
    input.Update();
    assert(input.output == 0);
    assert(input.held.horizontal == 0 && input.held.vertical == 0);
}

static void TestDeviceAssignment() {
    CInputManagerEx pad;
    pad.output = 0;
    pad.bindings.device = 0;
    g_Gamepads.push_back(pad);
    g_KeyboardInput.bindings.device = kKeyboardDevice;

    CInputManagerCluster& menu = *MenuInput();
    menu.sources.push_back(&g_KeyboardInput);
    menu.sources.push_back(&g_Gamepads[0]);
    g_KeyboardInput.held.horizontal = -4;
    g_KeyboardInput.held.buttons[0] = 3;
    g_Gamepads[0].held.horizontal = 4;
    g_Gamepads[0].held.buttons[0] = 3;
    menu.Update();
    assert(MenuCounters()->horizontal == -4);
    assert(ActiveDevice() == kKeyboardDevice);
    AssignDevice(0, true);
    assert(PlayerInput(0) == &g_KeyboardInput);
    AssignDevice(1, true);
    assert(PlayerDevice(1) == kNoDevice && !PlayerInput(1));

    // A win on any channel takes ownership. The merged counters need not all
    // come from the active device.
    g_Gamepads[0].held.vertical = 1;
    g_Gamepads[0].held.buttons[7] = 2;
    menu.Update();
    assert(ActiveDevice() == 0);
    assert(MenuCounters()->horizontal == -4 && MenuCounters()->vertical == 1);
    assert(MenuCounters()->buttons[0] == 3 && MenuCounters()->buttons[7] == 2);
    AssignDevice(0, false);
    assert(PlayerDevice(0) == kKeyboardDevice);
    AssignDevice(1, true);
    assert(PlayerInput(1) == &g_Gamepads[0]);
    ReleaseDevice(0);
    AssignDevice(0, false);
    assert(PlayerDevice(0) == 0 && PlayerInput(0) == &g_Gamepads[0]);
    assert(PlayerDevice(1) == kNoDevice && !PlayerInput(1));

    menu.sources.clear();
    menu.Update();
    assert(ActiveDevice() == 0 && MenuCounters()->buttons[7] == 0);
    assert(MenuCounters()->horizontal == 0 && MenuCounters()->vertical == 0);
    ReleaseDevice(0);
}

static void TestWatchedKeys() {
    Keyboard board;
    board.Reset();

    // Registering a key twice must not advance its counter twice in a frame.
    unsigned char* keys = g_DirectInput.keyboard_state.keys;
    memset(keys, 0x80, sizeof(g_DirectInput.keyboard_state.keys));
    for (int i = 255; i >= 0; --i) {
        board.Watch(static_cast<unsigned char>(i));
        board.Watch(static_cast<unsigned char>(i));
    }
    assert(board.watched.size() == 256);
    board.Update();
    for (int i = 0; i < 256; ++i) {
        assert(board.watched[i] == 255 - i);
        assert(board.held[i] == 1);
    }
    assert(board.shift && board.alt && board.control);

    board.Reset();
    assert(board.watched.empty());
    assert(!board.shift && !board.alt && !board.control);
    for (int i = 0; i < 256; ++i)
        assert(board.held[i] == 0);
    board.Watch(DIK_ESCAPE);
    board.Update();
    assert(board.held[DIK_ESCAPE] == 1 && board.held[DIK_F1] == 0);
    memset(keys, 0, sizeof(g_DirectInput.keyboard_state.keys));
}

static void TestChords() {
    g_Keyboard.Reset();
    g_Keyboard.Watch(DIK_F1);
    g_Keyboard.Watch(DIK_ESCAPE);
    SetKeyHeld(DIK_F2, 7);
    unsigned char* keys = g_DirectInput.keyboard_state.keys;
    memset(keys, 0, sizeof(g_DirectInput.keyboard_state.keys));
    keys[DIK_F1] = keys[DIK_LSHIFT] = keys[DIK_RMENU] = keys[DIK_LCONTROL] = 0x80;
    g_Keyboard.Update();
    assert(KeyPressed(DIK_F1, true, true, true));
    assert(g_Keyboard.held[DIK_F2] == 7);
    g_Keyboard.Update();
    assert(g_Keyboard.held[DIK_F1] == 2 && !KeyPressed(DIK_F1));

    memset(keys, 0, sizeof(g_DirectInput.keyboard_state.keys));
    keys[DIK_ESCAPE] = keys[DIK_RSHIFT] = keys[DIK_LMENU] = keys[DIK_RCONTROL] = 0xff;
    g_Keyboard.Update();
    assert(KeyPressed(DIK_ESCAPE, true, true, true));
    assert(g_Keyboard.held[DIK_F1] == 0);

    for (int held = 0; held < 8; ++held) {
        g_Keyboard.shift = (held & 1) != 0;
        g_Keyboard.alt = (held & 2) != 0;
        g_Keyboard.control = (held & 4) != 0;
        SetKeyHeld(DIK_F1, 1);
        for (int required = 0; required < 8; ++required) {
            bool pressed = KeyPressed(DIK_F1, (required & 1) != 0, (required & 2) != 0,
                                      (required & 4) != 0);
            assert(pressed == ((held & required) == required));
        }
        SetKeyHeld(DIK_F1, 2);
        assert(!KeyPressed(DIK_F1));
        SetKeyHeld(DIK_F1, 0);
        assert(!KeyPressed(DIK_F1));
    }
}

static void TestMenuRepeat() {
    int x = -1;
    int y = 1;
    MenuGrid grid = { { 4, 2, &x, 0, 0 }, { 3, 0, &y, 0, 0 } };
    assert(grid.Update() == 3);
    assert(grid.horizontal.index == 3 && grid.horizontal.first == 2);
    assert(grid.vertical.index == 1 && grid.vertical.first == 1);
    for (int frame = 2; frame < 36; ++frame) {
        x = -frame;
        y = frame;
        assert(grid.Update() == 0);
    }
    x = -36;
    y = 0;
    assert(grid.Update() == 1 && grid.horizontal.index == 2);
    x = -42;
    assert(grid.Update() == 1 && grid.horizontal.first == 1);
    grid.horizontal.axis = NULL;
    y = 36;
    assert(grid.Update() == 2 && grid.vertical.index == 2);
    y = 42;
    assert(grid.Update() == 2 && grid.vertical.index == 0);
}

static void TestMenuPaging() {
    int axis = 0;
    MenuCursor cursor = { 10, 4, &axis, 1, 0 };
    cursor.PageUp();
    assert(cursor.index == 7 && cursor.first == 6);
    cursor.PageDown();
    assert(cursor.index == 1 && cursor.first == 0);

    // A partial last page clamps to the final entry until a second page turn.
    cursor.index = 3;
    cursor.PageDown();
    assert(cursor.index == 7 && cursor.first == 4);
    cursor.PageDown();
    assert(cursor.index == 9 && cursor.first == 8);
    cursor.PageDown();
    assert(cursor.index == 1 && cursor.first == 0);

    cursor.first = 1;
    cursor.index = 2;
    cursor.PageUp();
    assert(cursor.first == 0 && cursor.index == 0);
    cursor.axis = NULL;
    cursor.PageDown();
    assert(cursor.first == 0 && cursor.index == 0);
    cursor.axis = &axis;
    cursor.visible = cursor.count + 1;
    cursor.PageUp();
    assert(cursor.first == 0 && cursor.index == 0);
}

static void TestFontStyles() {
    CFont font;
    assert(!font.gradient && !font.base_gradient);
    assert(font.gradients.empty());
    FontStyle style;
    memset(style.face, 0, sizeof(style.face));
    style.height = 3;
    style.red_top = style.red_bottom = 16;
    style.green_top = style.green_bottom = 32;
    style.blue_top = style.blue_bottom = 48;
    font.SetStyle(style);
    assert(font.color == 0x102030 && !font.gradient);

    // Each color component interpolates independently with integer division.
    style.red_bottom = 25;
    style.green_bottom = 0;
    style.blue_bottom = 1;
    font.SetStyle(style);
    assert(font.gradient == font.base_gradient);
    assert(font.gradient[0] == 0x102030);
    assert(font.gradient[1] == 0x141019);
    assert(font.gradient[2] == 0x190001);

    // A new style discards the temporary gradients used by inline color tags.
    font.gradients.push_back(new unsigned[3]);
    font.gradients.push_back(new unsigned[3]);
    style.height = 5;
    font.SetStyle(style);
    assert(font.gradients.empty());
    assert(font.gradient[2] == 0x141019 && font.gradient[4] == 0x190001);
}

// The menu logic runs here without the animated background.
void AnimateMenu() {}

struct MenuLog {
    int updates;
    int resumes;
    int closed;
    bool close;
};

class TestMenu : public Menu {
public:
    explicit TestMenu(MenuLog& events) : log(events) {}
    ~TestMenu() { ++log.closed; }
    void OnResume() { ++log.resumes; }
    bool Update() {
        ++log.updates;
        return !log.close;
    }
    void Draw() {}

private:
    MenuLog& log;
};

static void TestMenuStack() {
    g_MenuController = MenuInput();
    g_MenuController->Clear();
    MenuLog first = {};
    MenuLog child = {};
    assert(!HasVisibleMenu());
    PushMenu(new TestMenu(first));
    assert(HasVisibleMenu());
    UpdateMenus();
    assert(first.updates == 1 && g_MenuOpacity == 15);

    SuspendMenus(true);
    assert(!HasVisibleMenu());
    UpdateMenus();
    assert(first.updates == 1 && g_MenuOpacity == 0);
    PushMenu(new TestMenu(child));
    assert(HasVisibleMenu());
    UpdateMenus();
    assert(child.updates == 1 && first.updates == 1);
    CloseMenus();
    assert(child.closed == 1 && first.closed == 0 && !HasVisibleMenu());
    SuspendMenus(false);
    assert(HasVisibleMenu());
    assert(first.resumes == 1 && g_MenuOpacity == 255);

    g_RequestedMenu = 2;
    UpdateMenus();
    assert(first.updates == 1);
    g_RequestedMenu = kNoMenu;
    first.close = true;
    g_MenuController->held.buttons[0] = 1;
    UpdateMenus();
    assert(first.updates == 2 && first.closed == 0);
    UpdateMenus();
    g_MenuController->held.buttons[0] = 0;
    g_MenuController->held.buttons[1] = 2;
    UpdateMenus();
    g_MenuController->held.buttons[1] = 0;
    SetKeyHeld(DIK_ESCAPE, 1);
    UpdateMenus();
    assert(first.closed == 0 && first.updates == 2);
    SetKeyHeld(DIK_ESCAPE, 0);
    UpdateMenus();
    assert(first.closed == 1 && g_MenuOpacity == 255);
    UpdateMenus();
    assert(g_MenuOpacity == 240);
    CloseMenus();
    assert(g_MenuOpacity == 0);
}

static void TestInputTick() {
    g_Keyboard.Reset();
    g_Keyboard.Watch(DIK_F1);
    g_DirectInput.keyboard_state.keys[DIK_F1] = 0x80;
    SetKeyHeld(DIK_F1, 0);
    g_KeyboardInput.Clear();
    g_KeyboardInput.playback = true;
    g_KeyboardInput.input = kInputUp;
    g_Gamepads.resize(2);
    g_MenuInput.sources.push_back(&g_KeyboardInput);
    for (int i = 0; i < 2; ++i) {
        g_Gamepads[i].Clear();
        g_Gamepads[i].bindings.device = static_cast<signed char>(i);
        g_Gamepads[i].playback = true;
        g_Gamepads[i].input = kInputFirstButton << i;
        g_MenuInput.sources.push_back(&g_Gamepads[i]);
    }
    MenuLog log = {};
    PushMenu(new TestMenu(log));
    g_ScreenFade.alpha = 0.5f;
    g_ScreenFade.speed = 0.5f;
    UpdateInput();
    assert(log.updates == 1 && KeyPressed(DIK_F1));
    assert(MenuCounters()->vertical == -1);
    assert(MenuCounters()->buttons[0] == 1 && MenuCounters()->buttons[1] == 1);
    // Reaching either endpoint exactly leaves the speed intact for one more tick.
    assert(g_ScreenFade.alpha == 1.0f && g_ScreenFade.speed == 0.5f);
    UpdateInput();
    assert(log.updates == 2 && !KeyPressed(DIK_F1));
    assert(MenuCounters()->vertical == -2 && MenuCounters()->buttons[1] == 2);
    assert(g_ScreenFade.alpha == 1.0f && !g_ScreenFade.speed);
    g_ScreenFade.speed = -1.0f;
    UpdateInput();
    assert(g_ScreenFade.alpha == 0 && g_ScreenFade.speed == -1.0f);
    UpdateInput();
    assert(g_ScreenFade.alpha == 0 && !g_ScreenFade.speed);
    assert(log.updates == 4);
    CloseMenus();
    g_MenuInput.sources.clear();
}

int main() {
    TestKeyboardAndPlayback();
    TestGamepad();
    TestDeviceAssignment();
    TestWatchedKeys();
    TestChords();
    TestMenuRepeat();
    TestMenuPaging();
    TestMenuStack();
    TestInputTick();
    TestFontStyles();
    return 0;
}
