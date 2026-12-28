#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "graphics/design_elements.h"
#include <vector>

class CBattleManagerBase;

class CMenuBattle : public Menu {
public:
    enum Command { kResume, kKeysOne, kKeysTwo, kSelect, kTitle, kCommandCount };
    enum State {
        kCommands,
        kAskSelect = 10 * kSelect, kSavedSelect,
        kAskTitle = 10 * kTitle, kSavedTitle
    };

    explicit CMenuBattle(CBattleManagerBase* battle);
    virtual ~CMenuBattle();
    virtual bool Update();
    virtual void Draw();

    signed char state;
    CDesignBase design;
    CDesignSprite* rows[kCommandCount];
    MenuCursor cursor;
    std::vector<unsigned> commands;
    CBattleManagerBase* manager;

private:
    __forceinline void LeaveBattle(unsigned command);

    __forceinline void FindRows() {
        for (unsigned i = 0; i < commands.size(); ++i) {
            design.Find(rows[i], 100 + i * 10);
            rows[i]->visible = true;
        }
    }
};

TH123_SIZE(CMenuBattle, 0x78);
TH123_OFFSET(CMenuBattle, rows, 0x3c);
TH123_OFFSET(CMenuBattle, cursor, 0x50);
TH123_OFFSET(CMenuBattle, commands, 0x64);
TH123_OFFSET(CMenuBattle, manager, 0x74);
