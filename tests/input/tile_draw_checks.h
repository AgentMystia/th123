#pragma once

#include "input/menu_music.h"
#include "input/menu_connect.h"

// Capture the tile calls made by each menu against its synthetic layout and textures.
static int reward_draws;
static bool drawing_rewards;
static CSelectScenario* drawing_scenario;
static CSelect* drawing_versus;
static int deck_columns[5];
static int deck_icons;
static CTitle* drawing_title;
static int title_rows;
static CMenuMusic* drawing_music;
static int music_labels;
static CMenuConnect* drawing_connect;
static int address_labels;
static TextField* drawing_field;
static int field_draws;

static CMenuPractice* drawing_practice;
static int weather_tiles;

static ResultList* drawing_results;
static int result_rows;

// The profile fixture supplies the tile boundary for all synthetic layouts.
void CDesignNumber::Draw() { assert(false); }
void CDesignNumber::Draw(float, float) { assert(false); }

void CTile::Draw(float x, float y, int column, int row) {
    if (drawing_versus) {
        assert(this == &drawing_versus->deck_icons && row == 0);
        assert(column >= 0 && column <= CSelect::kDeckSlots);
        ++deck_columns[column];
        return;
    }
    if (drawing_scenario) {
        assert(this == &drawing_scenario->deck_icons);
        assert(x == 360 && y == 240 && row == 0 && column == drawing_scenario->deck_cursor.index);
        ++deck_icons;
        return;
    }
    if (drawing_title) {
        bool selected = title_rows == CTitle::kCommandCount;
        assert(this == (selected ? &drawing_title->selected_label : &drawing_title->labels));
        assert(column == 0 && row == (selected ? drawing_title->cursor.index : title_rows));
        assert(x == -150.0f && y == 20.0f + 24.0f * row);
        ++title_rows;
        return;
    }
    if (drawing_connect) {
        if (this == &drawing_connect->list) {
            assert(x == g_DialogBox->position.x + 44 && y == g_DialogBox->position.y + 40);
            assert(!column && row == drawing_connect->list_cursor.index);
            ++address_labels;
        } else {
            assert(x == 392 && y == 128 + row * 16 && column == 0);
        }
        return;
    }
    if (drawing_music) {
        int side = music_labels % 2;
        int line = music_labels / 2;
        int index = drawing_music->grid.vertical.first + line + side * drawing_music->rows;
        assert(this == &drawing_music->files.pages[index / CFileList::kRowsPerPage]);
        assert(row == index % CFileList::kRowsPerPage && !column);
        assert(x == 14.0f + 256.0f * side && y == 20.0f + line * 16.0f);
        ++music_labels;
        return;
    }
    if (drawing_results) {
        int index = result_rows + 1;
        assert(this == &drawing_results->pages[index / CFileList::kRowsPerPage]);
        assert(row == index % CFileList::kRowsPerPage && column == 0);
        assert(x == 74.0f && y == 20.0f + result_rows * 16.0f);
        ++result_rows;
        return;
    }
    if (drawing_practice) {
        assert(this == &drawing_practice->weather && x == 28.0f && y == 20.0f);
        assert(column == 0 && row == drawing_practice->settings->weather);
        ++weather_tiles;
        return;
    }
    if (drawing_deck) {
        CheckDeckTile(this, x, y, column, row);
        return;
    }
    if (drawing_field) {
        bool composing = field_draws == 1;
        assert(this == (composing ? &drawing_field->composition : &drawing_field->text));
        assert(x == 10.0f + field_draws * drawing_field->height / 2 && y == 20.0f);
        assert(row == 0 && column == (composing ? 0 : field_draws));
        ++field_draws;
        return;
    }
    assert(drawing_rewards && texture == g_RewardsTexture);
    assert(width == 512 && height == 16);
    assert(row == reward_draws && column == 0);
    assert(x == (row < 16 ? 60.0f : 320.0f));
    assert(y == 125.0f + 16.0f * (row % 16));
    ++reward_draws;
}
