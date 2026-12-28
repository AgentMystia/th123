#include "input/menu_practice.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "core/sound.h"
#include "battle/practice.h"
#include "battle/battle_manager.h"

void CMenuPractice::Draw() {
    DrawMenuCursor(rows[row_cursor.index]->position.x, rows[row_cursor.index]->position.y + 5.0,
                   256.0f);
    choices[kPosition][1]->offset.x = settings->position * 16.0;
    design.Draw();
    weather.Draw(choices[kWeather][0]->position.x + 18.0, choices[kWeather][0]->position.y,
                 0, settings->weather);
    guide.Draw();
}

void CMenuPractice::BindValue(int row) {
    switch (row) {
    case kWeather:
        value_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, 20);
        value_cursor.index = settings->weather;
        break;
    case kPosition:
        value_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, 17);
        value_cursor.index = settings->position;
        break;
    default:
        if (!choices[row].empty()) {
            value_cursor.BindHorizontal(g_MenuController, choices[row].size());
            value_cursor.index = settings->options[row - 1];
        } else {
            value_cursor.BindHorizontal(g_MenuController, 1);
        }
        break;
    }
}

bool CMenuPractice::Update() {
    if (manager->outcome) {
        return true;
    }
    guide.Update();
    const InputCounters& held = g_MenuController->held;
    if (row_cursor.Update()) {
        PlaySystemSound(kMenuMove);
        BindValue(row_cursor.index);
    } else if (value_cursor.Update() && !held.vertical) {
        PlaySystemSound(kMenuMove);
        switch (row_cursor.index) {
        case kWeather:
        case kSpirit:
        case kStance:
        case kPosition:
        case kGuardStyle:
        case kCounterHit:
        case kAirRecovery:
            settings->options[row_cursor.index - 1] = value_cursor.index;
            break;
        }
    } else if (held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        if (row_cursor.index == kSelect) {
            manager->outcome = 1;
        } else if (row_cursor.index == kTitle) {
            manager->outcome = 2;
        } else {
            return false;
        }
    } else if (held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return false;
    }
    const unsigned selected = 0xffffffff;
    const unsigned normal = 0xff808080;
    for (int i = kSpirit; i < kSelect; ++i) {
        if (i == kPosition) {
            if (settings->position == PracticeSettings::kKeepPosition) {
                choices[kPosition][0]->SetColor(normal);
                choices[kPosition][1]->visible = false;
            } else {
                choices[kPosition][0]->SetColor(selected);
                choices[kPosition][1]->visible = true;
            }
        } else {
            for (unsigned j = 0; j < choices[i].size(); ++j) {
                choices[i][j]->SetColor(static_cast<int>(j) == settings->options[i - 1] ? selected : normal);
            }
        }
    }
    return true;
}
