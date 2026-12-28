#include "input/deck_edit.h"
#include "input/profile.h"
#include "input/menu_assets.h"
#include "input/font.h"
#include "core/character_name.h"
#include "graphics/design_lookup.h"

CProfileDeckEdit::CProfileDeckEdit(PlayerProfile* owner, int id, CSprite* image) {
    profile = owner;
    character = id;
    portrait = image;
    char path[MAX_PATH];
    unsigned w, h;
    wsprintfA(path, "data/profile/deck2/name/%s.bmp", CharacterName(character));
    name_texture = g_TextureManager.Load(path, &w, &h);
    name.SetTexture(name_texture, 0, 0, w, h);
    faces_texture = g_TextureManager.Load("data/scene/select/character/kidoairaku.bmp", &w, &h);
    faces.SetTexture(faces_texture, 0, 0, 32, 32);

    FontStyle style;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.height = 14;
    style.weight = FW_LIGHT;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = 128;
    style.green_bottom = 128;
    style.blue_bottom = 255;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;
    style.wrap = true;
    g_DialogFont.SetStyle(style);

    std::string text;
    for (int i = 0; i < 10; ++i) {
        char line[1024];
        wsprintfA(line, "%d  <color FF8080>%d</color>  /%d <color FF8080>/%d</color><br>",
                  i, i, i, i);
        text += line;
    }
    text += "<color 808080>？？？？？？？？</color>";
    digits_texture = g_TextureManager.CreateText(text.c_str(), &g_DialogFont, 256, 256, 0, 0);
    digits.SetTexture(digits_texture, 0, 0, 21, 16);

    design.Load("data/profile/deck2/deck2.dat");
    design.Find(list_anchor, 100);
    design.Find(layout[0], 106);
    design.Find(layout[1], 121);
    design.Find(layout[2], 141);
    for (int i = 0; i < 3; ++i) {
        layout[i]->visible = true;
    }
    FindElement(design, system_icon, 124);
    FindElement(design, spell_icon, 123);
    for (int i = 0; i < 5; ++i) {
        design.Find(skills[i], 200 + i);
    }
    for (int i = 0; i < kCategories; ++i) {
        design.Find(tabs[i], 101 + i);
    }
    FindElement(design, cost_number, 130);
    cost_number->number.Bind(&cost);
    cost_number->visible = true;
    FindElement(design, count_number, 1002);
    count_number->visible = true;
    count_number->number.Bind(&deck_size);
    FindElement(design, full_number, 1001);
    full_number->number.Bind(&deck_size);

    CardReader reader;
    reader.ReleaseSystemCards();
    reader.LoadSystemCards(96, 96, 255);
    catalog.LoadAll(character, false, true);
    character_cards = &catalog.definitions;
    system_cards = &g_SystemCards;
    message = false;
    confirming = false;
    editing = false;
    choosing_deck = false;
    category = 0;
    for (int i = 0; i < kSlots; ++i) {
        ImportDeck(profile->GetDeck(NULL, character, static_cast<signed char>(i)), &decks[i]);
    }
    guides[0].Load(13);
    guides[1].Load(14);
    guides[2].Load(2);
    guides[3].Load(10);
    guides[4].Load(23);

    tab_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, kCategories);
    deck_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, kSlots);
    selected = &decks[0];
    deck_size = static_cast<char>(CountCards(selected));
    SelectCategory(0);
}
