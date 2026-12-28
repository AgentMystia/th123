#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/file_list.h"

CProfileList g_ProfileList;
TextureHandle g_RewardsTexture;
extern unsigned char g_HiddenMenus;

void ShutdownMenus() {
    g_HiddenMenus = 0;
    CloseMenus();
    g_ProfileList.Clear();
    g_ProfileSelection.Clear();
    g_ProfilePanel.Clear();
    g_DialogDesign.Clear();
    g_UpperGears.Clear();
    g_LowerGears.Clear();
    g_TextureManager.Release(g_DoorTextures[0]);
    g_TextureManager.Release(g_DoorTextures[1]);
    g_TextureManager.Release(g_RewardsTexture);
    g_TextureManager.Release(g_ProfileSeatTexture);
    g_TextureManager.Release(g_MenuCursorTextures[kCursorBar]);
    g_TextureManager.Release(g_MenuCursorTextures[kCursorRight]);
    g_TextureManager.Release(g_MenuCursorTextures[kCursorLeft]);
    g_TextureManager.Release(g_DialogTexture);
}
