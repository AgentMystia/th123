#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "input/profile.h"
#include "input/text_field.h"
#include "graphics/design_elements.h"

class CProfileMenu : public Menu {
public:
    enum State {
        kCommands, kCreating, kEditingDeck, kEditingKeys, kCopying, kDeleting, kRenaming
    };
    enum Command { kDeck, kKeys, kCreate, kCopy, kDelete, kRename, kBack, kCommandCount };
    enum Step { kChoose, kSuccess, kFailure, kConfirm, kEnterName };
    enum { kGuideCount = 5 };

    CProfileMenu();
    virtual ~CProfileMenu();
    virtual bool Update();
    virtual void Draw();

    PlayerProfile profile;
    int state;
    signed char step;
    CDesignBase design;
    CDesignSprite* name_box;
    CDesignSprite* commands[kCommandCount];
    MenuCursor cursor;
    TextField field;
    std::string file_name;
    std::string display_name;
    std::string new_file;
    std::string new_name;
    std::string message;
    MenuGuide guides[kGuideCount];

private:
    bool UpdateCommands();
    bool UpdateCreate();
    bool UpdateDeck();
    bool UpdateKeys();
    template<Command action> __forceinline bool UpdateFileOperation();
    bool UpdateCopy();
    bool UpdateDelete();
    bool UpdateRename();
    bool CreateProfile();
    bool CopyProfile();
    bool DeleteProfile();
    bool RenameProfile();
};

TH123_SIZE(CProfileMenu, 0xd9c);
TH123_OFFSET(CProfileMenu, profile, 0x04);
TH123_OFFSET(CProfileMenu, state, 0x7f0);
TH123_OFFSET(CProfileMenu, step, 0x7f4);
TH123_OFFSET(CProfileMenu, design, 0x7f8);
TH123_OFFSET(CProfileMenu, name_box, 0x82c);
TH123_OFFSET(CProfileMenu, cursor, 0x84c);
TH123_OFFSET(CProfileMenu, field, 0x860);
TH123_OFFSET(CProfileMenu, file_name, 0x9c8);
TH123_OFFSET(CProfileMenu, message, 0xa38);
TH123_OFFSET(CProfileMenu, guides, 0xa54);
