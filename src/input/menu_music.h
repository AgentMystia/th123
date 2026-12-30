#pragma once

#include "input/file_list.h"
#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "graphics/design_elements.h"

class MusicList : public CFileList {
public:
    MusicList();
    virtual void Refresh();

    Names paths;
    Names unknown_c8;
};

class CMenuMusic : public Menu {
public:
    enum { kColumns = 2, kVisibleRows = 16 };

    CMenuMusic();
    virtual ~CMenuMusic();
    virtual bool Update();
    virtual void Draw();

    MusicList files;
    CDesignBase design;
    CDesignSprite* list;
    unsigned char unknown_118[4];
    MenuGrid grid;
    int count;
    int rows;
    MenuGuide guide;

private:
    bool UpdateSelection();
};

TH123_SIZE(MusicList, 0xdc);
TH123_OFFSET(MusicList, paths, 0xb4);
TH123_OFFSET(MusicList, unknown_c8, 0xc8);
TH123_SIZE(CMenuMusic, 0x1f4);
TH123_OFFSET(CMenuMusic, files, 0x04);
TH123_OFFSET(CMenuMusic, design, 0xe0);
TH123_OFFSET(CMenuMusic, list, 0x114);
TH123_OFFSET(CMenuMusic, grid, 0x11c);
TH123_OFFSET(CMenuMusic, count, 0x144);
TH123_OFFSET(CMenuMusic, rows, 0x148);
TH123_OFFSET(CMenuMusic, guide, 0x14c);
