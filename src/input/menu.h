#pragma once

#include <string>

class CInputManager;
struct PlayerProfile;

enum MenuSound {
    kMenuMove = 39,
    kMenuConfirm = 40,
    kMenuCancel = 41
};

extern CInputManager* g_MenuController;
bool InitializeMenus(CInputManager* controller);
void ShutdownMenus();
void AnimateMenu();
bool DrawMenuOverlay();
void DrawMenuDoors(unsigned char opacity);
void DrawMenuGears(unsigned char opacity);
void DrawMenuCursor(float x, float y, float width);

extern int g_RequestedMenu;
extern int g_ActiveMenu;
extern unsigned char g_MenuOpacity;
const int kNoMenu = 22;

enum DialogResult {
    kDialogWaiting,
    kDialogAccepted,
    kDialogCanceled,
    kDialogYes,
    kDialogNo
};

class Menu {
public:
    Menu() { g_RequestedMenu = kNoMenu; }
    virtual ~Menu() { g_RequestedMenu = kNoMenu; }
    virtual void OnResume() {}
    // Return false to close once the confirm and cancel buttons have been released.
    virtual bool Update() = 0;
    virtual void Draw() = 0;
    // A horizontal cursor step takes priority over confirmation and cancellation.
    void ShowConfirmation(const char* text, bool select_yes);
    DialogResult UpdateConfirmation();
    void ShowMessage(const char* text);
    DialogResult UpdateMessage();
    void HideDialog();
    void DrawDialog();
    void DrawProfile(PlayerProfile* profile, float x, float y);
    void BuildRewards();
    void DrawRewards();
    void OpenProfileList();
    void DrawProfileList(bool show_cursor);
    // The list must contain an item before accepting the selection.
    DialogResult UpdateProfileList(std::string& file_name, std::string& display_name);
};

// The stack owns every menu passed to PushMenu. PopMenu needs a nonempty stack.
bool HasVisibleMenu();
void PushMenu(Menu* menu);
void OpenMenu(Menu* menu);
void PopMenu();
void UpdateMenus();

// Suspending hides existing menus while allowing new ones to run above them.
// CloseMenus removes only the visible portion of the stack.
void SuspendMenus(bool suspend);
void CloseMenus();
