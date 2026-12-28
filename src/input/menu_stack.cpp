#include "input/menu.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include <list>

std::list<Menu*> g_Menus;
CInputManager* g_MenuController;
int g_RequestedMenu = kNoMenu;
int g_ActiveMenu = -1;
bool g_MenuClosePending;
unsigned char g_HiddenMenus;
unsigned char g_MenuOpacity;

bool HasVisibleMenu() {
    return g_Menus.size() - g_HiddenMenus > 0;
}

void PushMenu(Menu* menu) {
    g_Menus.push_back(menu);
}

void PopMenu() {
    delete g_Menus.back();
    g_Menus.pop_back();
}

void SuspendMenus(bool suspend) {
    if (suspend) {
        g_HiddenMenus = static_cast<unsigned char>(g_Menus.size());
        g_MenuOpacity = 0;
        return;
    }
    if (!g_Menus.empty()) {
        g_Menus.back()->OnResume();
        g_MenuOpacity = 255;
    }
    g_HiddenMenus = 0;
}

void CloseMenus() {
    unsigned char count = static_cast<unsigned char>(g_Menus.size() - g_HiddenMenus);
    while (count) {
        delete g_Menus.back();
        g_Menus.pop_back();
        --count;
    }
    if (g_Menus.empty()) {
        g_MenuOpacity = 0;
        g_MenuClosePending = false;
    }
}

void UpdateMenus() {
    AnimateMenu();

    if (g_Menus.size() - g_HiddenMenus) {
        if (g_MenuOpacity < 255) {
            g_MenuOpacity += 15;
        }
    } else if (g_MenuOpacity) {
        g_MenuOpacity -= 15;
    }

    if (g_Menus.empty()) {
        return;
    }
    // Wait for the closing input to clear before revealing the parent menu.
    if (g_MenuClosePending) {
        if (!g_MenuController->held.buttons[0] && !g_MenuController->held.buttons[1] &&
            !KeyPressed(DIK_ESCAPE)) {
            PopMenu();
            g_MenuClosePending = false;
        }
    } else if (g_HiddenMenus < g_Menus.size() && g_RequestedMenu == kNoMenu) {
        if (!g_Menus.back()->Update()) {
            g_MenuClosePending = true;
        }
    }
}
