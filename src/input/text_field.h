#pragma once

#include "graphics/tile.h"
#include <string>

class TextField {
public:
    enum Status { kInactive = -1, kEditing, kAccepted };

    TextField();
    ~TextField();
    // A field owns two textures while editing. Release them before destruction.
    void Bind(CFont* source, int max_bytes);
    void Release();
    signed char Update();
    void Draw(float x, float y);
    void Read(std::string& value);

    TextureHandle text_texture;
    TextureHandle composition_texture;
    CFont* font;
    CTile text;
    CTile composition;
    int height;
    int margin_x;
    int margin_y;
    int frames;
    int limit;
};

TH123_SIZE(TextField, 0x168);
TH123_OFFSET(TextField, text, 0x0c);
TH123_OFFSET(TextField, composition, 0xb0);
TH123_OFFSET(TextField, height, 0x154);
TH123_OFFSET(TextField, frames, 0x160);
TH123_OFFSET(TextField, limit, 0x164);
