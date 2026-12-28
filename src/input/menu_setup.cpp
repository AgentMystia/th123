#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/font.h"
#include "input/input_manager.h"

CDesignBase g_UpperGears;
CDesignBase g_LowerGears;
CDesignBase g_ProfileSelection;
CDesignSprite* g_ProfileSlots[2];
CDesignSprite* g_ProfileAnchor;
CSprite g_MenuDoors[2];
TextureHandle g_DoorTextures[2];
TextureHandle g_MenuCursorTextures[3];
CSprite g_ProfileSeat;
TextureHandle g_ProfileSeatTexture;

// The two largest size bands both use the 48-tooth ratio.
static __forceinline void SetGearTeeth(int index, int size) {
    if (size > 350) {
        g_GearTeeth[index] = 48.0f;
    } else if (size > 300) {
        g_GearTeeth[index] = 48.0f;
    } else if (size > 150) {
        g_GearTeeth[index] = 24.0f;
    } else if (size > 100) {
        g_GearTeeth[index] = 48.0f;
    } else if (size > 70) {
        g_GearTeeth[index] = 12.0f;
    } else if (size > 50) {
        g_GearTeeth[index] = 24.0f;
    } else {
        g_GearTeeth[index] = 12.0f;
    }
}

bool InitializeMenus(CInputManager* controller) {
    unsigned w, h;
    g_MenuController = controller;
    FontStyle style;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.height = 14;
    style.weight = FW_LIGHT;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = 160;
    style.green_bottom = 160;
    style.blue_bottom = 255;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;
    g_DialogFont.SetStyle(style);

    g_UpperGears.Load("data/menu/gear/gearUpper.dat");
    g_LowerGears.Load("data/menu/gear/gearLower.dat");
    for (int i = 0; i < kGearCount; ++i) {
        if (i >= kUpperGearCount) {
            g_LowerGears.Find(g_Gears[i], 200 + i - kUpperGearCount);
        } else {
            g_UpperGears.Find(g_Gears[i], 100 + i);
        }
        g_Gears[i]->visible = true;
        int size = static_cast<int>(g_Gears[i]->sprite.width);
        float half = size * 0.5f;
        g_Gears[i]->position.x += half;
        g_Gears[i]->position.y += half;
        g_Gears[i]->sprite.SetOrigin(half - 0.5f, half - 0.5f);
        SetGearTeeth(i, size);
    }
    g_LowerGears.Find(g_GearArms[0], 300);
    g_LowerGears.Find(g_GearArms[1], 301);
    g_GearArms[0]->visible = true;
    g_GearArms[1]->visible = true;

    g_ProfileSelection.Load("data/menu/menuProfile.dat");
    g_ProfileSelection.Find(g_ProfileSlots[0], 100);
    g_ProfileSelection.Find(g_ProfileSlots[1], 101);
    g_ProfileSlots[0]->visible = true;
    g_ProfileSlots[1]->visible = true;

    g_DialogDesign.Load("data/menu/menuWindow.dat");
    g_DialogDesign.Find(g_DialogBox, 21);
    g_DialogDesign.Find(g_YesIdle, 122);
    g_DialogDesign.Find(g_NoIdle, 222);
    g_DialogDesign.Find(g_YesSelected, 123);
    g_DialogDesign.Find(g_NoSelected, 223);
    g_ProfilePanel.Load("data/menu/menuProfileEdit.dat");
    g_ProfilePanel.Find(g_ProfileAnchor, 100);
    g_ProfileAnchor->visible = true;

    g_DoorTextures[0] = g_TextureManager.Load("data/menu/door_l.bmp", &w, &h);
    g_MenuDoors[0].SetTexture(g_DoorTextures[0], 0, 0, w, h);
    g_DoorTextures[1] = g_TextureManager.Load("data/menu/door_r.bmp", &w, &h);
    g_MenuDoors[1].SetTexture(g_DoorTextures[1], 0, 0, w, h, w, 0);

    g_MenuCursorTextures[kCursorBar] = g_TextureManager.Load("data/menu/cursor.bmp", &w, &h);
    g_MenuCursors[kCursorBar].SetTexture(g_MenuCursorTextures[kCursorBar], 0, 0, w, h);
    g_MenuCursorTextures[kCursorRight] = g_TextureManager.Load("data/menu/cursor3.bmp", &w, &h);
    g_MenuCursors[kCursorRight].SetTexture(g_MenuCursorTextures[kCursorRight], 0, 0, w, h);
    g_MenuCursors[kCursorRight].SetOrigin(9.5f, 9.5f);
    g_MenuCursorTextures[kCursorLeft] = g_TextureManager.Load("data/menu/cursor4.bmp", &w, &h);
    g_MenuCursors[kCursorLeft].SetTexture(g_MenuCursorTextures[kCursorLeft], 0, 0, w, h);
    g_MenuCursors[kCursorLeft].SetOrigin(9.5f, 9.5f);

    g_DialogCursor.Bind(g_MenuController, MenuCursor::kHorizontal, 2);

    g_ProfileSeatTexture = g_TextureManager.Load("data/menu/profile_list_seat.bmp", &w, &h);
    g_ProfileSeat.SetTexture(g_ProfileSeatTexture, 0, 0, w, h);
    return true;
}
