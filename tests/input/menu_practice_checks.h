#pragma once

PracticeSettings* g_PracticeSettings;

static void TestPracticeMenu() {
    PracticeSettings settings;
    memset(settings.options, 0, sizeof(settings.options));
    settings.weather = 19;
    settings.spirit_level = 6;
    settings.position = PracticeSettings::kKeepPosition;
    g_PracticeSettings = &settings;
    g_MenuController->Clear();
    InputCounters& held = g_MenuController->held;
    TestStory battle;
    unsigned texture;
    {
        CMenuPractice menu(&battle);
        assert(menu.settings == &settings && menu.manager == &battle);
        texture = menu.weather_texture;
        assert(textures[texture].live && menu.weather.height == 24);
        assert(menu.row_cursor.count == CMenuPractice::kRowCount && !menu.row_cursor.index);
        assert(menu.value_cursor.count == 1 && !menu.value_cursor.index);
        for (int row = 0; row < CMenuPractice::kRowCount; ++row) {
            assert(menu.rows[row]->visible);
        }
        const CMenuPractice::Choices& position = menu.choices[CMenuPractice::kPosition];
        const CMenuPractice::Choices& spirit = menu.choices[CMenuPractice::kSpirit];
        assert(menu.Update() && menu.guide.alpha == 15);
        assert(!position[1]->visible && position[0]->sprite.vertices[0].color == 0xff808080);
        assert(spirit[6]->sprite.vertices[0].color == 0xffffffff);

        // The weather list is a tile sheet with a single layout anchor.
        held.horizontal = held.vertical = 1;
        assert(menu.Update() && last_cue == kMenuMove && settings.weather == 19);
        assert(menu.value_cursor.count == 20 && menu.value_cursor.index == 19);
        held.vertical = 0;
        assert(menu.Update() && !settings.weather);
        for (int row = CMenuPractice::kSpirit; row <= CMenuPractice::kAirRecovery; ++row) {
            held.vertical = 1;
            assert(menu.Update() && menu.row_cursor.index == row);
            int count = row == CMenuPractice::kPosition ? 17 : menu.choices[row].size();
            assert(menu.value_cursor.count == count);
            int old = settings.options[row - 1];
            assert(old == menu.value_cursor.index);
            held.vertical = 0;
            assert(menu.Update() && settings.options[row - 1] == (old + 1) % count);
        }
        assert(settings.spirit_level == 0 && spirit[0]->sprite.vertices[0].color == 0xffffffff);
        assert(spirit[6]->sprite.vertices[0].color == 0xff808080);
        assert(settings.position == 0 && position[1]->visible);
        assert(position[0]->sprite.vertices[0].color == 0xffffffff);

        settings.position = 9;
        settings.weather = 12;
        AttachDevice();
        menu.design.cursor = menu.design.objects.end();
        g_Log.draw_count = 0;
        drawing_practice = &menu;
        menu.Draw();
        drawing_practice = NULL;
        assert(weather_tiles == 1 && position[1]->offset.x == 144.0f);

        held.horizontal = 0;
        held.buttons[0] = 1;
        assert(!menu.Update() && last_cue == kMenuConfirm && !battle.outcome);
        held.vertical = 1;
        assert(menu.Update() && menu.row_cursor.index == CMenuPractice::kSelect);
        held.vertical = 0;
        assert(menu.Update() && battle.outcome == 1);
        g_MenuController->Clear();
        held.buttons[1] = 1;
        assert(menu.Update() && last_cue == kMenuConfirm);
        battle.outcome = 0;
        assert(!menu.Update() && last_cue == kMenuCancel);
    }
    assert(!textures[texture].live);
    {
        CMenuPractice menu(&battle);
        g_MenuController->Clear();
        SetKeyHeld(DIK_ESCAPE, 1);
        assert(!menu.Update() && last_cue == kMenuCancel);
        SetKeyHeld(DIK_ESCAPE, 0);
        held.vertical = -1;
        assert(menu.Update() && menu.row_cursor.index == CMenuPractice::kTitle);
        held.vertical = 0;
        held.buttons[0] = 1;
        assert(menu.Update() && battle.outcome == 2);
    }
    g_MenuController->Clear();
    g_PracticeSettings = NULL;
}
