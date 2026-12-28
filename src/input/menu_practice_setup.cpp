#include "input/menu_practice.h"
#include "battle/practice.h"
#include "graphics/design_lookup.h"

CMenuPractice::CMenuPractice(CBattleManagerBase* battle) {
    manager = battle;
    settings = g_PracticeSettings;
    row_cursor.Bind(g_MenuController, MenuCursor::kVertical, kRowCount);
    design.Load("data/menu/practice/practice.dat");
    const int counts[kRowCount] = { 0, 1, 7, 4, 2, 5, 2, 4, 0, 0 };
    for (int i = 0; i < kRowCount; ++i) {
        design.Find(rows[i], 1000 + i * 100);
        rows[i]->visible = true;
        for (int j = 0; j < counts[i]; ++j) {
            CDesignSprite* choice;
            FindElement(design, choice, i * 100 + j);
            choices[i].push_back(choice);
            choices[i][j]->visible = true;
        }
    }
    unsigned w, h;
    weather_texture = g_TextureManager.Load("data/menu/practice/Weather_list.bmp", &w, &h);
    weather.SetTexture(weather_texture, 0, 0, w, 24);
    guide.Load(7);
    guide.visible = true;
    unknown_b0 = false;
    // A fallback for row zero would read the word before the options,
    // the recording length. Resume has no labels in this layout.
    if (!choices[kResume].empty()) {
        value_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, choices[kResume].size());
        value_cursor.index = settings->recording.size();
    } else {
        value_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, 1);
    }
    g_RequestedMenu = kNoMenu;
}

CMenuPractice::~CMenuPractice() {
    g_TextureManager.Release(weather_texture);
    design.Clear();
}
