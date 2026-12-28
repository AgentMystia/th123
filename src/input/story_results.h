#pragma once

#include "input/file_list.h"
#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "core/card_deck.h"
#include "core/character_id.h"
#include "graphics/design_elements.h"
#include <vector>

class ResultList : public CFileList {
public:
    ResultList();
    virtual void Refresh();

    int character;
    Names labels;
    std::deque<unsigned> opponents;
    std::deque<unsigned> difficulties;
    CardDeck cards;
};

TH123_SIZE(ResultList, 0x108);
TH123_OFFSET(ResultList, character, 0xb4);
TH123_OFFSET(ResultList, labels, 0xb8);
TH123_OFFSET(ResultList, opponents, 0xcc);
TH123_OFFSET(ResultList, difficulties, 0xe0);
TH123_OFFSET(ResultList, cards, 0xf4);

// Story card records, reached from the title screen.
class CMenuResult : public Menu {
public:
    enum { kVisibleRows = 16 };

    CMenuResult();
    virtual ~CMenuResult();
    virtual void OnResume();
    virtual bool Update();
    virtual void Draw();

    TextureHandle portrait_texture;
    CSprite portrait;
    std::vector<CharacterId> characters;
    int character_count;
    MenuCursor character_cursor;
    int character;
    ResultList results[kPlayableCharacters];
    bool loaded[kPlayableCharacters];
    CDesignBase design;
    CDesignSprite* anchor;
    unsigned char unknown_15b4[4];
    MenuCursor card_cursor;
    MenuGuide guide;

private:
    void Refresh();
    bool UpdateCards();
};

TH123_SIZE(CMenuResult, 0x1674);
TH123_OFFSET(CMenuResult, characters, 0x9c);
TH123_OFFSET(CMenuResult, character_cursor, 0xb0);
TH123_OFFSET(CMenuResult, results, 0xc8);
TH123_OFFSET(CMenuResult, loaded, 0x1568);
TH123_OFFSET(CMenuResult, design, 0x157c);
TH123_OFFSET(CMenuResult, card_cursor, 0x15b8);
TH123_OFFSET(CMenuResult, guide, 0x15cc);
