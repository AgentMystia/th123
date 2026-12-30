#pragma once

#include "input/menu.h"
#include "layout.h"

// The title scene knows the size of these menus and hands ownership to the stack.
class CMenuConnect : public Menu {
public:
    CMenuConnect();
    virtual ~CMenuConnect();
    virtual void OnResume();
    virtual bool Update();
    virtual void Draw();

    unsigned char unknown_04[0x1188];
};

TH123_SIZE(CMenuConnect, 0x118c);
