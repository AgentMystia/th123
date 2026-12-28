#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/profile.h"
#include "graphics/renderer.h"

CDesignBase g_ProfilePanel;
CSprite g_MenuCursors[3];

void Menu::DrawProfile(PlayerProfile* profile, float x, float y) {
    g_ProfilePanel.Draw(x, y);
    profile->name_sprite.Draw(g_ProfileAnchor->position.x + 88.0 + x,
                              g_ProfileAnchor->position.y + 10.0 + y);
}

void DrawMenuCursor(float x, float y, float width) {
    g_MenuCursors[kCursorBar].transform.scale.x = width / 512.0;
    g_MenuCursors[kCursorBar].transform.scale.y = 1.0;
    double start = x - 7.0;
    g_MenuCursors[kCursorBar].Draw(start, y);

    g_Renderer.SetFilterMode(kFilterLinear);
    g_MenuCursors[kCursorRight].transform.rotation = g_CursorPhase * 4.0;
    g_MenuCursors[kCursorRight].Draw(start, y + 8.0);
    g_MenuCursors[kCursorLeft].transform.rotation = -g_CursorPhase * 4.0;
    g_MenuCursors[kCursorLeft].Draw(start - 14.0, y - 1.0);
    g_Renderer.SetFilterMode(kFilterPoint);
}
