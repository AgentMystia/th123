#pragma once

#include <windows.h>
#include <list>
#include <string>
#include "layout.h"

struct FontStyle {
    FontStyle() {
        weight = FW_NORMAL;
        italic = false;
        outline = false;
        wrap = false;
        spacing = 0;
        line_spacing = 0;
        margin_x = 0;
        margin_y = 0;
        unknown_114 = 100000;
    }

    char face[256];
    unsigned char red_top;
    unsigned char red_bottom;
    unsigned char green_top;
    unsigned char green_bottom;
    unsigned char blue_top;
    unsigned char blue_bottom;
    int height;
    int weight;
    bool italic;
    bool outline;
    bool wrap;
    int unknown_114;
    int margin_x;
    int margin_y;
    int spacing;
    int line_spacing;
};

class CFont {
public:
    CFont();
    ~CFont();
    // Gradients interpolate between the first and last rows and need height >= 2.
    void SetStyle(const FontStyle& config);
    void Draw(const char* text, int* text_width, int* text_height);

    HDC dc;
    HFONT font;
    HGDIOBJ previous;
    FontStyle style;
    int x;
    int y;
    int ascent;
    unsigned* pixels;
    unsigned* destination;
    int height;
    int width;
    int stride;
    unsigned* gradient;
    unsigned* base_gradient;
    std::list<unsigned*> gradients;
    unsigned color;
    bool accent;
    bool in_ruby;
    std::string ruby;
    int ruby_x;
    int ruby_y;

private:
    // Width and stride count pixels. A distinct row count type keeps
    // height on the stack in VC8's private calling convention.
    struct TextHeight {
        int rows;
    };
    TH123_SIZE(TextHeight, 4);

    void SetTarget(unsigned* buffer, int columns, TextHeight row_count, int pitch);
    void BeginText();
    void EndText();
    void AddOutline(unsigned* source, unsigned* output);

    int ParseTag(const char* text, int* text_width, int* text_height);
    void SetTextColor(unsigned char red, unsigned char green, unsigned char blue);
    void ResetTextColor();
    static unsigned char HexDigit(char value);

    CFont(const CFont&);
    CFont& operator=(const CFont&);
};

TH123_SIZE(FontStyle, 0x128);
TH123_OFFSET(FontStyle, height, 0x108);
TH123_OFFSET(FontStyle, unknown_114, 0x114);
TH123_SIZE(CFont, 0x194);
TH123_OFFSET(CFont, style, 0x0c);
TH123_OFFSET(CFont, pixels, 0x140);
TH123_OFFSET(CFont, gradients, 0x15c);
TH123_OFFSET(CFont, ruby, 0x170);
TH123_OFFSET(CFont, ruby_x, 0x18c);
