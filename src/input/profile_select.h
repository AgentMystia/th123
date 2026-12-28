#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "graphics/design_elements.h"

class CMenuSelect : public Menu {
public:
    enum State { kCommands, kProfiles };
    enum Command {
        kFirstProfile, kSecondProfile, kFirstDeck, kSecondDeck,
        kFirstKeys, kSecondKeys, kOptions, kBack, kCommandCount
    };

    CMenuSelect();
    virtual ~CMenuSelect();
    virtual bool Update();
    virtual void Draw();

    signed char state;
    unsigned char unknown_05;
    CDesignBase design;
    CDesignSprite* commands[kCommandCount];
    MenuCursor cursor;
    signed char player;
    MenuGuide guides[2];

private:
    bool UpdateCommands();
    bool UpdateProfiles();
};

class CProfileCharacterSelect : public Menu {
public:
    enum { kColumns = 3, kCharacterSlots = 20, kBack = kCharacterSlots };

    explicit CProfileCharacterSelect(PlayerProfile* owner);
    virtual ~CProfileCharacterSelect();
    virtual bool Update();
    virtual void Draw();

    TextureHandle portrait_texture;
    CSprite portrait;
    PlayerProfile* profile;
    int character;
    TextureHandle unknown_a4;
    CSprite unknown_a8;
    TextureHandle name_textures[kCharacterSlots + 1];
    CSprite names[kCharacterSlots + 1];
    CDesignBase design;
    CDesignObjectBase* anchors[kCharacterSlots + 1];
    MenuGrid grid;
    MenuGuide guide;
    int count;
    int last_row;

private:
    int SelectedSlot() const {
        return grid.vertical.index * kColumns + grid.horizontal.index;
    }

    void UpdatePortrait();
};

TH123_SIZE(CMenuSelect, 0x1c4);
TH123_OFFSET(CMenuSelect, design, 0x08);
TH123_OFFSET(CMenuSelect, commands, 0x3c);
TH123_OFFSET(CMenuSelect, cursor, 0x5c);
TH123_OFFSET(CMenuSelect, player, 0x70);
TH123_OFFSET(CMenuSelect, guides, 0x74);
TH123_SIZE(CProfileCharacterSelect, 0xf14);
TH123_OFFSET(CProfileCharacterSelect, profile, 0x9c);
TH123_OFFSET(CProfileCharacterSelect, name_textures, 0x13c);
TH123_OFFSET(CProfileCharacterSelect, names, 0x190);
TH123_OFFSET(CProfileCharacterSelect, design, 0xdb4);
TH123_OFFSET(CProfileCharacterSelect, anchors, 0xde8);
TH123_OFFSET(CProfileCharacterSelect, grid, 0xe3c);
TH123_OFFSET(CProfileCharacterSelect, guide, 0xe64);
TH123_OFFSET(CProfileCharacterSelect, last_row, 0xf10);
