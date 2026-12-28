#pragma once

#include "input/file_list.h"
#include "input/font.h"
#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "graphics/design_elements.h"
#include <list>

class CMenuReplay : public Menu {
public:
    enum Command { kPlay, kDelete, kBack, kCommandCount };
    enum State { kChooseCommand, kChooseReplay, kChooseDeletion };
    enum DeleteStep { kBrowsing, kConfirming, kMessage };
    enum { kVisibleRows = 12 };

    CMenuReplay();
    virtual ~CMenuReplay();
    virtual void OnResume();
    virtual bool Update();
    virtual void Draw();

    signed char state;
    signed char deletion;
    CFont font;
    TextureHandle seat_texture;
    CSprite seat;
    TextureHandle path_texture;
    CSprite path;
    CReplayList files;
    CDesignBase design;
    CDesignSprite* commands[kCommandCount];
    MenuCursor command_cursor;
    MenuCursor file_cursor;
    MenuGuide guides[2];
    std::list<int> parents; // Cursor at each parent directory, nearest last.

private:
    // The caller supplies MAX_PATH bytes. A valid selection and a path that fits are required.
    __forceinline void FormatPath(char* full) {
        wsprintfA(full, "%s/%s", files.CurrentDirectory().c_str(),
                  files.Name(file_cursor.index)->c_str());
    }

    void UpdatePath();
    void Refresh();
    bool UpdateCommands();
    bool UpdatePlayback();
    bool UpdateDelete();
};

TH123_SIZE(CMenuReplay, 0x544);
TH123_OFFSET(CMenuReplay, font, 0x08);
TH123_OFFSET(CMenuReplay, seat, 0x1a0);
TH123_OFFSET(CMenuReplay, path, 0x238);
TH123_OFFSET(CMenuReplay, files, 0x2cc);
TH123_OFFSET(CMenuReplay, design, 0x380);
TH123_OFFSET(CMenuReplay, command_cursor, 0x3c0);
TH123_OFFSET(CMenuReplay, file_cursor, 0x3d4);
TH123_OFFSET(CMenuReplay, guides, 0x3e8);
TH123_OFFSET(CMenuReplay, parents, 0x538);
