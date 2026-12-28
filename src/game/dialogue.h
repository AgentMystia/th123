#pragma once

#include "graphics/sprite.h"

#include <list>
#include <string>

struct ScenarioPortrait {
    ScenarioPortrait();
    ~ScenarioPortrait();
    void Draw();
    void Update();

    TextureHandle texture;
    CSprite sprite;
    std::string name;
    unsigned char unknown_b4;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    int x;
    int y;
    int distance;
    int offset_y;
    int inactive_offset;
    int slide;
    int action;
    signed char side;
    signed char direction;
    bool showing;
    bool speaking;
    bool waiting_for_action;
    bool visible;
};

struct ScenarioImage {
    ScenarioImage() : opacity(0), fade_step(5) { texture = 0; }
    ~ScenarioImage() { g_TextureManager.Release(texture); }

    TextureHandle texture;
    CSprite sprite;
    unsigned char opacity;
    signed char fade_step;
};

struct DialogueLine {
    DialogueLine() { texture = 0; }
    ~DialogueLine() {
        if (texture)
            g_TextureManager.Release(texture);
    }

    TextureHandle texture;
    CSprite sprite;
    int tail;
    int opening_frames;
    int expansion_frames;
    int character_slot;
    int text_width;
    int text_height;
    float x;
    float y;
    unsigned char opacity;
    int target_width;
    int width;
};

class DialogueWindow {
public:
    enum Piece { kLeft, kRight, kLoop, kCenter, kCenterB, kPieces };
    typedef std::list<DialogueLine> Lines;

    DialogueWindow();
    ~DialogueWindow();
    void Load();
    void Release();
    void Reset();
    void Draw();
    void DrawLine(DialogueLine& line);
    // Slots 0..3 follow a character. Use -1 for a fixed position.
    void Say(const char* text, CFont* font, int tail, int slot, float x, float y);
    void Update();

    TextureHandle textures[kPieces];
    CSprite sprites[kPieces];
    int left_width;
    int right_width;
    unsigned int center_width;
    unsigned int loop_height;
    Lines lines;
};

TH123_SIZE(ScenarioPortrait, 0xdc);
TH123_OFFSET(ScenarioPortrait, red, 0xb5);
TH123_OFFSET(ScenarioPortrait, distance, 0xc0);
TH123_OFFSET(ScenarioPortrait, visible, 0xd9);
TH123_SIZE(ScenarioImage, 0x9c);
TH123_OFFSET(ScenarioImage, opacity, 0x98);
TH123_SIZE(DialogueLine, 0xc4);
TH123_SIZE(DialogueWindow, 0x314);
TH123_OFFSET(DialogueWindow, lines, 0x308);
