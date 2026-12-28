#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "graphics/design_elements.h"

struct GameConfig;

class CMenuConfig : public Menu {
public:
    enum Row { kDifficulty, kMusicVolume, kSoundVolume, kFullscreen, kFrameSkip, kShowFps,
               kReplaySave, kBack, kRowCount };
    enum { kDifficulties = 4, kSaveChoices = 5, kVolumeSteps = 21, kVolumeStep = 5 };

    CMenuConfig();
    virtual ~CMenuConfig();
    virtual bool Update();
    virtual void Draw();
    void BindValue(int row);

    GameConfig* config;
    MenuGuide guide;
    bool unknown_b0;
    TextureHandle meter_texture;
    CSprite meters[2];
    unsigned width;
    unsigned height;
    CDesignBase design;
    unsigned char unknown_21c[8];
    CDesignSprite* rows[kRowCount];
    CDesignSprite* difficulties[kDifficulties];
    CDesignSprite* tracks[2];
    CDesignSprite* display_modes[2];
    CDesignSprite* frame_skips[2];
    CDesignSprite* fps_modes[2];
    CDesignSprite* replay_modes[kSaveChoices];
    MenuCursor row_cursor;
    MenuCursor value_cursor;

private:
    __forceinline void SetMeter(int index, int percent) {
        meters[index].SetTexture(meter_texture, 0, 0, width * percent / 100, height);
    }
};

TH123_SIZE(CMenuConfig, 0x2b0);
TH123_OFFSET(CMenuConfig, meters, 0xb8);
TH123_OFFSET(CMenuConfig, design, 0x1e8);
TH123_OFFSET(CMenuConfig, rows, 0x224);
TH123_OFFSET(CMenuConfig, tracks, 0x254);
TH123_OFFSET(CMenuConfig, row_cursor, 0x288);
TH123_OFFSET(CMenuConfig, value_cursor, 0x29c);
