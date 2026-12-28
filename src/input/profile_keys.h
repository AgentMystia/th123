#pragma once

#include "input/input_manager.h"
#include "input/menu_guide.h"
#include "graphics/tile.h"
#include "graphics/design_elements.h"
#include "input/menu.h"

class CProfileKeyConfig : public Menu {
public:
    enum { kSlotCount = kFirstButtonBinding + 7, kPadButtons = 16 };

    CProfileKeyConfig(PlayerProfile* profile, int player);
    virtual ~CProfileKeyConfig();
    virtual bool Update();
    virtual void Draw();

    // True while the menu is collecting bindings, false when the option is editable.
    bool Capture();

    PlayerProfile* profile;
    CDesignBase design;
    TextureHandle key_texture;
    CTile key_tiles;
    TextureHandle pad_texture;
    CTile pad_tiles;
    CDesignSprite* title;
    CDesignSprite* anchor;
    CDesignSprite* choices[2];
    MenuGuide guides[2];
    InputBindings bindings;
    unsigned char control_option;
    int slot;
    int held;  // Frames without releasing all input.
    int player;

private:
    __forceinline bool AlreadyBound(int first, int key) const {
        bool duplicate = false;
        for (int i = first; i < slot; ++i) {
            if (bindings.keys[i] == key) {
                duplicate = true;
            }
        }
        return duplicate;
    }

    __forceinline void ClearBindings(int first) {
        for (int i = first; i < kSlotCount; ++i) {
            bindings.keys[i] = -1;
        }
    }

    __forceinline void UpdateChoices() {
        if (control_option) {
            choices[0]->SetColor(0xff808080);
            choices[1]->SetColor(0xffffffff);
        } else {
            choices[0]->SetColor(0xffffffff);
            choices[1]->SetColor(0xff808080);
        }
    }
};

TH123_SIZE(CProfileKeyConfig, 0x330);
TH123_OFFSET(CProfileKeyConfig, design, 8);
TH123_OFFSET(CProfileKeyConfig, key_tiles, 0x40);
TH123_OFFSET(CProfileKeyConfig, pad_tiles, 0xe8);
TH123_OFFSET(CProfileKeyConfig, anchor, 0x190);
TH123_OFFSET(CProfileKeyConfig, guides, 0x19c);
TH123_OFFSET(CProfileKeyConfig, bindings, 0x2ec);
TH123_OFFSET(CProfileKeyConfig, slot, 0x324);
