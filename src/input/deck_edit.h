#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "battle/cards.h"
#include "graphics/design_elements.h"

// The selector keeps the portrait alive while the deck editor is on the stack.
class CProfileDeckEdit : public Menu {
public:
    enum { kSlots = 4, kCategories = 5, kCopies = BattleDeck::kMaxCopies, kGuides = 5 };
    enum { kVisibleRows = 15, kMaxVisible = 40 };
    enum Category { kAll, kSystem, kSkills, kSpells, kCurrentDeck };
    // The profile stores repeated card IDs. Each editing slot keeps one count per ID.
    typedef std::map<short, signed char> Counts;
    typedef std::deque<CardMap::iterator> Entries;

    CProfileDeckEdit(PlayerProfile* owner, int id, CSprite* portrait);
    virtual ~CProfileDeckEdit();
    virtual bool Update();
    virtual void Draw();

    void ImportDeck(CardDeck* deck, Counts* cards);
    void SaveDeck(CardDeck* deck, Counts* cards);
    int CountCards(Counts* cards);
    int OwnedCopies(unsigned index);
    void SetPreview(CardDefinition* card);
    void UpdatePreview();
    void SelectDeck(int slot);
    void SelectCategory(char choice);

    PlayerProfile* profile;
    int character;
    CSprite* portrait;
    CDesignBase design;
    CDesignSprite* list_anchor;
    CDesignSprite* layout[3];
    CDesignSprite* unknown_54;
    CDesignObjectBase* system_icon;
    CDesignObjectBase* spell_icon;
    CDesignSprite* tabs[kCategories];
    CDesignSprite* skills[5];
    CDesignNumber* cost_number;
    CDesignNumber* count_number;
    CDesignNumber* full_number;
    TextureHandle description_texture;
    CSprite description;
    TextureHandle unknown_12c;
    CSprite unknown_130;
    CSprite preview;
    TextureHandle digits_texture;
    CTile digits;
    TextureHandle name_texture;
    CSprite name;
    TextureHandle faces_texture;
    CTile faces;
    CardCatalog catalog;
    CardMap* character_cards;
    CardMap* system_cards;
    Counts* selected; // Points into decks.
    Counts decks[kSlots];
    Entries entries; // Borrowed from the two catalogues, in display order.
    char cost;
    char deck_size;
    MenuCursor card_cursor;
    MenuCursor tab_cursor;
    MenuCursor deck_cursor;
    char category;
    bool message;
    bool confirming;
    bool editing; // The direction keys change a count instead of moving the cursor.
    bool choosing_deck; // The cursor has crossed the top or bottom of the card list.
    MenuGuide guides[kGuides];

private:
    int DigitColumn(int row) const {
        return card_cursor.first + row == card_cursor.index && editing ? 1 : 0;
    }

    void HideSkills() {
        for (int i = 0; i < 5; ++i) {
            skills[i]->visible = false;
        }
    }

    void HidePreview() {
        cost_number->visible = false;
        system_icon->visible = false;
        spell_icon->visible = false;
        HideSkills();
    }
};

TH123_SIZE(CProfileDeckEdit, 0x840);
TH123_OFFSET(CProfileDeckEdit, design, 0x10);
TH123_OFFSET(CProfileDeckEdit, description, 0x98);
TH123_OFFSET(CProfileDeckEdit, preview, 0x1c4);
TH123_OFFSET(CProfileDeckEdit, digits, 0x25c);
TH123_OFFSET(CProfileDeckEdit, catalog, 0x440);
TH123_OFFSET(CProfileDeckEdit, selected, 0x468);
TH123_OFFSET(CProfileDeckEdit, decks, 0x46c);
TH123_OFFSET(CProfileDeckEdit, entries, 0x49c);
TH123_OFFSET(CProfileDeckEdit, cost, 0x4b0);
TH123_OFFSET(CProfileDeckEdit, card_cursor, 0x4b4);
TH123_OFFSET(CProfileDeckEdit, category, 0x4f0);
TH123_OFFSET(CProfileDeckEdit, guides, 0x4f8);
