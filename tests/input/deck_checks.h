#pragma once

#include "input/deck_edit.h"
#include "input/progress.h"

unsigned int g_CardWidth = 64;
unsigned int g_CardHeight = 96;
enum CardColor { kNoCards, kNormalCards, kEditorCards };
static CardColor system_color;

static void AddEditorCard(CardMap& cards, int id, char type, int order, unsigned short cost) {
    CardDefinition& card = cards[id];
    card.type = type;
    card.name = "Card";
    card.description = "Description";
    card.cost = cost;
    card.display_order = static_cast<short>(order);
}

void CardReader::ReleaseSystemCards() {
    g_SystemCards.clear();
    system_color = kNoCards;
}

bool CardReader::LoadSystemCards(unsigned char red, unsigned char green, unsigned char blue) {
    assert(system_color == kNoCards && green == 96);
    if (red == 96) {
        assert(blue == 255);
        system_color = kEditorCards;
    } else {
        assert(red == 255 && blue == 96);
        system_color = kNormalCards;
    }
    AddEditorCard(g_SystemCards, 1, 0, 4, 2);
    AddEditorCard(g_SystemCards, 13, 0, 6, 1);
    return true;
}

// IDs intentionally differ from their sort order in the editor.
static void LoadEditorCards(CardMap& cards, CardTextures& pool) {
    assert(system_color == kEditorCards && pool.empty());
    AddEditorCard(cards, 100, CardDefinition::kSkill, 5, 0);
    AddEditorCard(cards, 101, CardDefinition::kSkill, 1, 2);
    AddEditorCard(cards, 201, CardDefinition::kSpell, 3, 5);
    AddEditorCard(cards, 202, CardDefinition::kSpell, 2, 3);
    cards[101].image = NewTexture(g_CardWidth, g_CardHeight);
    pool.push_back(cards[101].image);
}

static CProfileDeckEdit* drawing_deck;
static int deck_tiles;

static void CheckDeckTile(CTile* tile, float x, float y, int column, int row) {
    CProfileDeckEdit& editor = *drawing_deck;
    if (tile == &editor.faces) {
        assert(!deck_tiles && row == 0 && column == editor.deck_cursor.index);
        assert(x == 246.0f && y == 106.0f);
    } else {
        assert(tile == &editor.digits && deck_tiles > 0);
        int line = (deck_tiles - 1) / 4;
        int digit = (deck_tiles - 1) % 4;
        assert(line < 6);
        const float positions[] = {71, 64, 50, 43};
        const int quantities[][4] = {
            {5, 0, 0, 0}, {9, 9, 9, 0}, {1, 0, 0, 0},
            // Only the final row belongs to the synthetic deck.
            {2, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, editor.deck_size}
        };
        assert(x == positions[digit] && y == 20.0f + line * 16.0f);
        assert(row == quantities[line][digit]);
        int highlight = (line == editor.card_cursor.index && editor.editing) ? 1 : 0;
        assert(column == highlight + (digit == 2 ? 2 : 0));
    }
    ++deck_tiles;
}

static void DrawDeckFrame(CProfileDeckEdit& editor) {
    // The test layouts contain anchors only. Skip their untextured objects.
    editor.design.cursor = editor.design.objects.end();
    g_ProfilePanel.cursor = g_ProfilePanel.objects.end();
    g_Log.draw_count = 0;
    deck_tiles = 0;
    drawing_deck = &editor;
    editor.Draw();
    drawing_deck = NULL;
    assert(deck_tiles == 25 && g_Renderer.state.filter == kFilterPoint);
    assert(DrawsForTexture(editor.name_texture) == 1);
    assert(DrawsForTexture(editor.digits_texture) == 2); // The two locked names.
}

static void TestDeckDraw(CProfileDeckEdit& editor) {
    AttachDevice();
    TextureHandle labels = NewTexture(320, 16);
    for (unsigned i = 0; i < editor.entries.size(); ++i) {
        CardDefinition& card = editor.entries[i]->second;
        card.text = labels;
        card.text_y = 0;
    }
    CardDefinition& selected = g_SystemCards[13];
    selected.image = NewTexture(g_CardWidth, g_CardHeight);

    assert(!editor.card_cursor.index && editor.deck_size == 1);
    DrawDeckFrame(editor);
    assert(editor.count_number->visible && !editor.full_number->visible);
    assert(DrawsForTexture(labels) == 5); // Four owned labels and the current card.
    assert(DrawsForTexture(editor.description_texture) == 1);
    const DrawCall& grid = FindDraw(selected.image);
    assert(grid.vertices[0].x == 185.5f && grid.vertices[0].y == 215.5f);
    assert(grid.vertices[3].x == 217.5f && grid.vertices[3].y == 263.5f);
    const DrawCall& preview = FindDraw(editor.preview.texture);
    assert(preview.vertices[0].x == 190.5f && preview.vertices[0].y == 90.5f);
    const DrawCall& label = FindDraw(labels);
    assert(label.vertices[0].x == 25.5f && label.vertices[0].y == 19.5f);

    // A single counted ID supplies both repeated grid sprites and one row digit.
    assert(editor.selected->size() == 1 && editor.selected->begin()->first == 13);
    for (int copies = 0; copies <= BattleDeck::kMaxCopies; ++copies) {
        editor.selected->begin()->second = static_cast<signed char>(copies);
        editor.deck_size = static_cast<char>(copies);
        DrawDeckFrame(editor);
        int drawn = 0;
        for (int i = 0; i < g_Log.draw_count; ++i) {
            const DrawCall& call = g_Log.draws[i];
            if (call.texture == selected.image) {
                assert(call.vertices[0].x == 185.5f + drawn * 36.0f);
                assert(call.vertices[0].y == 215.5f);
                ++drawn;
            }
        }
        assert(drawn == copies);
    }
    editor.selected->begin()->second = 1;
    editor.deck_size = 1;

    // An unavailable card hides the preview even when it belongs to the imported deck.
    editor.editing = true;
    editor.card_cursor.index = 5;
    DrawDeckFrame(editor);
    assert(editor.list_anchor->offset.y == 80.0f);
    assert(DrawsForTexture(labels) == 4 && !DrawsForTexture(editor.description_texture));
    assert(!DrawsForTexture(editor.preview.texture));
    editor.editing = false;
    editor.card_cursor.index = 0;

    for (unsigned i = 0; i < editor.entries.size(); ++i) {
        editor.entries[i]->second.text = 0;
    }
    g_TextureManager.Release(labels);
    g_TextureManager.Release(selected.image);
    selected.image = 0;
}

static void PrepareDeckEditor(PlayerProfile& profile, int character) {
    assert(profile.decks[character][0].front() == 13);
    profile.decks[character][1].clear();
    GameProgress::CardCounts& personal = g_GameProgress.character_cards[character];
    personal[101] = 5;
    personal[201] = 1;
    personal[202] = 1600;
    g_GameProgress.system_cards[1] = 2;
    g_GameProgress.system_cards[101] = 9;
}

static void TestDeckCounts(CProfileDeckEdit& editor) {
    CardDeck deck;
    deck.push_back(108);
    for (int i = 0; i < 6; ++i) {
        deck.push_back(-1);
    }
    CProfileDeckEdit::Counts counts;
    counts[99] = 1;
    editor.ImportDeck(&deck, &counts);
    assert(counts.size() == 2 && counts[-1] == 4 && counts[108] == 1);
    assert(editor.CountCards(&counts) == 5);
    counts[-1] = 5;
    counts[1] = 0;
    editor.SaveDeck(&deck, &counts);
    assert(deck.size() == 5 && deck[0] == -1 && deck[3] == -1 && deck[4] == 108);
}

static void TestDeckPreview(CProfileDeckEdit& editor) {
    const int ordered[] = { 101, 202, 201, 1, 100, 13 };
    const int owned[] = { 5, 999, 1, 2, 0, 0 };
    assert(editor.card_cursor.count == 6 && editor.card_cursor.visible == 15);
    for (int i = 0; i < 6; ++i) {
        assert(editor.entries[i]->first == ordered[i] && editor.OwnedCopies(i) == owned[i]);
    }
    assert(editor.preview.width == 64 && editor.preview.height == 96);
    assert(editor.skills[2]->visible && !editor.cost_number->visible);
    assert(!editor.system_icon->visible && !editor.spell_icon->visible);
    assert(editor.cost == 1 && editor.cost_number->number.value->Integer() == 1);
    unsigned texture = editor.description_texture;
    editor.SelectCategory(CProfileDeckEdit::kSpells);
    assert(editor.entries.size() == 2 && editor.entries.front()->first == 202);
    assert(editor.spell_icon->visible && !editor.skills[2]->visible && editor.cost == 3);
    assert(editor.cost_number->visible && !textures[texture].live);
    editor.SelectCategory(CProfileDeckEdit::kSystem);
    assert(editor.system_icon->visible && !editor.spell_icon->visible && editor.cost == 2);
    assert(editor.tabs[CProfileDeckEdit::kSystem]->visible);
    assert(!editor.tabs[CProfileDeckEdit::kSpells]->visible);

    // The locked system card already occurs in this profile. Its count can be reduced.
    InputCounters& held = g_MenuController->held;
    held.vertical = 1;
    assert(editor.Update() && editor.card_cursor.index == 1);
    assert(!editor.system_icon->visible && !editor.cost_number->visible);
    held.vertical = 0;
    held.buttons[0] = 1;
    assert(editor.Update() && editor.editing && editor.guides[1].visible);
    held.buttons[0] = 0;
    held.horizontal = 1;
    assert(editor.Update() && editor.deck_size == 1);
    held.horizontal = -1;
    assert(editor.Update() && editor.deck_size == 0);
    held.horizontal = 0;
    held.buttons[1] = 1;
    assert(editor.Update() && !editor.editing && !editor.confirming);
    held.buttons[1] = 0;
    held.buttons[0] = 1;
    assert(editor.Update() && !editor.editing);
    g_MenuController->Clear();
}

static void TestDeckMovement(CProfileDeckEdit& editor) {
    InputCounters& held = g_MenuController->held;
    editor.SelectCategory(CProfileDeckEdit::kAll);
    assert(editor.selected->empty());
    held.horizontal = -1;
    assert(editor.Update() && editor.category == CProfileDeckEdit::kSpells);
    held.horizontal = 1;
    assert(editor.Update() && editor.category == CProfileDeckEdit::kAll);
    held.horizontal = 0;
    held.vertical = -30;
    assert(editor.Update() && !editor.choosing_deck);
    held.vertical = -36;
    assert(editor.Update() && editor.choosing_deck);
    held.vertical = 0;
    held.horizontal = 1;
    assert(editor.Update() && editor.selected == &editor.decks[1]);
    assert(editor.deck_size == 0 && editor.guides[4].visible);
    held.horizontal = 0;
    held.vertical = -1;
    assert(editor.Update() && !editor.choosing_deck && editor.card_cursor.index == 5);
    held.vertical = 1;
    assert(editor.Update() && editor.choosing_deck);
    assert(editor.Update() && !editor.choosing_deck && editor.card_cursor.index == 0);
    g_MenuController->Clear();
}

static void TestDeckAdjustment(CProfileDeckEdit& editor) {
    InputCounters& held = g_MenuController->held;
    held.buttons[0] = 1;
    assert(editor.Update() && editor.editing && last_cue == kMenuConfirm);
    held.buttons[0] = 0;
    held.horizontal = 1;
    for (int i = 0; i < 5; ++i) {
        assert(editor.Update());
    }
    assert(editor.deck_size == 4 && editor.selected->size() == 1);
    assert(editor.count_number->number.value->Integer() == 4);
    assert(editor.full_number->number.value->Floating() == 4.0f);
    held.horizontal = 0;
    held.buttons[0] = 1;
    assert(editor.Update() && !editor.editing && editor.guides[0].visible);
    held.buttons[0] = 0;
    editor.SelectCategory(CProfileDeckEdit::kCurrentDeck);
    assert(editor.entries.size() == 1 && editor.entries[0]->first == 101);
    SetKeyHeld(DIK_F1, 1);
    assert(editor.Update() && editor.deck_size == 0 && last_cue == kMenuCancel);
    SetKeyHeld(DIK_F1, 0);
    assert(editor.selected->size() == 1 && editor.selected->begin()->second == 0);
    editor.SelectCategory(CProfileDeckEdit::kAll);
    assert(editor.selected->empty());
}

static void BeginSave(CProfileDeckEdit& editor) {
    InputCounters& held = g_MenuController->held;
    held.buttons[1] = 1;
    assert(editor.Update() && editor.confirming && !editor.editing && g_DialogCursor.index == 1);
    held.buttons[1] = 0;
    held.horizontal = -1;
    assert(editor.Update() && g_DialogCursor.index == 0);
    held.horizontal = 0;
    held.buttons[0] = 1;
}

static void TestDeckSave(CProfileDeckEdit& editor) {
    int before = saved;
    const short ids[] = { 1, 100, 101, 201, 202 };
    for (int slot = 0; slot < 4; ++slot) {
        editor.decks[slot].clear();
        for (int i = 0; i < 5; ++i) {
            editor.decks[slot][ids[i]] = 4;
        }
    }
    editor.decks[3][202] = 3;
    editor.SelectDeck(0);
    BeginSave(editor);
    assert(editor.Update() && !editor.confirming && editor.message && saved == before);
    assert(editor.profile->decks[editor.character][0].size() == 1);
    assert(editor.Update() && !editor.message);
    g_MenuController->Clear();

    editor.decks[3][202] = 4;
    BeginSave(editor);
    assert(!editor.Update() && saved == before + 1);
    for (int slot = 0; slot < 4; ++slot) {
        const CardDeck& stored = editor.profile->decks[editor.character][slot];
        assert(stored.size() == 20);
        for (int i = 0; i < 20; ++i) {
            assert(stored[i] == ids[i / 4]);
        }
    }
    g_MenuController->Clear();
}

static void TestDeckEditor(CProfileDeckEdit& editor) {
    g_MenuController->Clear();
    assert(system_color == kEditorCards && editor.selected == &editor.decks[0]);
    TestDeckCounts(editor);
    TestDeckDraw(editor);
    TestDeckPreview(editor);
    TestDeckMovement(editor);
    TestDeckAdjustment(editor);
    TestDeckSave(editor);
}

static void TestDeckDiscard(PlayerProfile& profile, int character, CSprite& portrait) {
    CProfileDeckEdit editor(&profile, character, &portrait);
    assert(editor.deck_size == 20);
    int before = saved;
    SetKeyHeld(DIK_F1, 1);
    assert(editor.Update() && editor.deck_size == 0);
    SetKeyHeld(DIK_F1, 0);
    InputCounters& held = g_MenuController->held;
    held.buttons[1] = 1;
    assert(editor.Update() && editor.confirming);
    assert(editor.Update() && !editor.confirming);
    assert(editor.Update() && editor.confirming);
    held.buttons[1] = 0;
    held.buttons[0] = 1;
    assert(!editor.Update() && saved == before);
    assert(profile.decks[character][0].size() == 20);
    g_MenuController->Clear();
}
