#include "text/render.h"
#include "io/text.h"
#include <deque>

// Both growth attempts in string::_Copy use the one-argument allocator.
template __declspec(noinline) char* std::allocator<char>::allocate(size_t);
// Growing the field map calls the two-argument allocation helper directly.
template __declspec(noinline) std::string** std::_Allocate(size_t, std::string**);
// VC8 expands token insertion but calls the checked string comparison.
template __forceinline void std::deque<std::string>::push_back(const std::string&);
template __declspec(noinline) int std::string::compare(size_t, size_t, const char*, size_t) const;

// Width and stride count pixels. A distinct row count type keeps height
// on the stack in VC8's private calling convention.
struct TextHeight {
    int rows;
};

TH123_SIZE(TextHeight, 4);

static __declspec(noinline) void __stdcall SetTarget(CFont& font, unsigned* pixels,
                                                     int width, TextHeight height, int stride) {
    font.pixels = font.destination = pixels;
    font.width = width;
    font.height = height.rows;
    font.stride = stride;
}

static void __stdcall SetTextColor(CFont& font, unsigned char red, unsigned char green,
                                   unsigned char blue) {
    // A color tag changes only the lower endpoint of a gradient.
    if (font.base_gradient) {
        font.gradients.push_front(new unsigned[font.style.height]);
        int last = font.style.height - 1;
        for (int i = 0; i <= last; ++i) {
            font.gradients.front()[i] =
                ((font.style.red_top + (red - font.style.red_top) * i / last) << 16) |
                ((font.style.green_top + (green - font.style.green_top) * i / last) << 8) |
                (font.style.blue_top + (blue - font.style.blue_top) * i / last);
        }
        font.gradient = font.gradients.front();
    } else {
        font.color = (red << 16) | (green << 8) | blue;
    }
}

// A closing color tag clears every nested override.
static void __stdcall ResetTextColor(CFont& font) {
    ClearGradients(font);
    if (font.base_gradient) {
        font.gradient = font.base_gradient;
    } else {
        font.color = (font.style.red_top << 16) | (font.style.green_top << 8) |
                     font.style.blue_top;
    }
}

static unsigned char HexDigit(char value) {
    if (value >= '0' && value <= '9') {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f') {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'F') {
        return value - 'A' + 10;
    }
    return 0;
}

static __forceinline void CopyRubyColor(FontStyle& style, unsigned char red, unsigned char green,
                                        unsigned char blue) {
    style.red_top = style.red_bottom = red;
    style.green_top = style.green_bottom = green;
    style.blue_top = style.blue_bottom = blue;
}

static __forceinline int CountRubyCharacters(const std::string& ruby) {
    int bytes = ruby.size();
    const char* reading = ruby.c_str();
    int i = 0;
    int count = 0;
    for (; i < bytes; ++count) {
        if (IsSjisLeadByte(reading[i])) {
            i += 2;
        } else {
            ++i;
        }
    }
    return count;
}

static __forceinline void SetRubySpacing(const CFont& font, FontStyle& style, int height) {
    int span = font.x - font.style.spacing - font.ruby_x;
    if (span > 0) {
        int bytes = font.ruby.size();
        int count = CountRubyCharacters(font.ruby);
        // The estimated width uses bytes, but the gaps use character count.
        int gap = (span - bytes * height / 2) / (count + 1);
        style.margin_x = gap;
        style.margin_y = 0;
        style.spacing = gap;
        style.line_spacing = 0;
    }
}

static __forceinline void ReadTagFields(std::deque<std::string>& fields, const char* text,
                                        int length) {
    char* tag = new char[length + 1];
    strncpy_s(tag, length + 1, text, length);
    tag[length] = '\0';
    char delimiters[] = " =\t\n";
    char* context;
    char* field = strtok_s(tag, delimiters, &context);
    while (field) {
        fields.push_back(field);
        field = strtok_s(NULL, delimiters, &context);
    }
    delete[] tag;
}

int __stdcall ParseTag(CFont& font, const char* text, int* text_width, int* text_height) {
    std::deque<std::string> fields;
    const char* end = strchr(text, '>');
    if (end) {
        int length = end - text;
        ReadTagFields(fields, text, length);

        if (fields[0] == "br") {
            NextTextLine(font);
        } else if (fields[0] == "ruby") {
            if (fields.size() > 1) {
                font.ruby_x = font.x;
                font.ruby_y = font.y;
                font.ruby = fields[1];
                font.in_ruby = true;
            }
        } else if (fields[0] == "/ruby") {
            if (font.in_ruby) {
                // Place the reading directly above the annotated run.
                CFont annotation;
                FontStyle style;
                int height = font.style.height / 3;
                strcpy_s(style.face, font.style.face);
                style.height = height;
                CopyRubyColor(style, font.style.red_top, font.style.green_top, font.style.blue_top);
                if (font.ruby_y >= height) {
                    TextHeight target_height = {font.height};
                    int origin = (font.ruby_y - height) * font.stride + font.ruby_x;
                    SetTarget(annotation, font.pixels + origin, font.width,
                              target_height, font.stride);
                    SetRubySpacing(font, style, height);
                    annotation.SetStyle(style);
                    // The annotation reuses the outer measurement pointers.
                    annotation.Draw(font.ruby.c_str(), text_width, text_height);
                }
                font.in_ruby = false;
            }
        } else if (fields[0] == "accent") {
            font.accent = true;
        } else if (fields[0] == "/accent") {
            font.accent = false;
        } else if (fields[0] == "color") {
            if (fields.size() > 1) {
                unsigned char red = (HexDigit(fields[1].at(0)) << 4) | HexDigit(fields[1].at(1));
                unsigned char green = (HexDigit(fields[1].at(2)) << 4) | HexDigit(fields[1].at(3));
                unsigned char blue = (HexDigit(fields[1].at(4)) << 4) | HexDigit(fields[1].at(5));
                SetTextColor(font, red, green, blue);
            }
        } else if (fields[0] == "/color") {
            ResetTextColor(font);
        }
        return end - text + 1;
    }
    return strlen(text);
}
