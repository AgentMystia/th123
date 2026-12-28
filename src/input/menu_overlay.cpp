#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/profile.h"
#include "graphics/renderer.h"
#include "game/mode.h"
#include "game/network_display.h"
#include <list>

extern std::list<Menu*> g_Menus;
extern unsigned char g_HiddenMenus;
bool g_UseNetworkNames;

bool DrawMenuOverlay() {
    if (!g_MenuOpacity || (g_HiddenMenus >= g_Menus.size() && g_HiddenMenus > 0)) {
        return true;
    }
    if (!g_Renderer.BeginScene()) {
        return false;
    }

    g_Renderer.SetBlendMode(kBlendAlpha);
    unsigned long color = (static_cast<unsigned>(g_MenuOpacity) << 24) | 0xffffff;
    DrawMenuDoors(g_MenuOpacity);
    DrawMenuGears(g_MenuOpacity);
    g_ProfileSelection.SetColor(color);
    g_ProfileSelection.Draw();

    CSprite* names[2];
    if (CurrentNetwork() && g_UseNetworkNames) {
        names[0] = &CurrentNetwork()->name_sprites[0];
        names[1] = &CurrentNetwork()->name_sprites[1];
    } else {
        names[0] = &Profile(0)->name_sprite;
        names[1] = &Profile(1)->name_sprite;
    }
    for (int i = 0; i < 2; ++i) {
        names[i]->SetColor(color);
        names[i]->Draw(g_ProfileSlots[i]->position.x + 88.0f,
                       g_ProfileSlots[i]->position.y + 10.0f);
        names[i]->SetColor(0xffffffff);
    }

    if (!g_Menus.empty()) {
        g_Menus.back()->Draw();
    }
    g_Renderer.EndScene();
    return true;
}
