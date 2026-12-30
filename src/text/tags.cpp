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

__declspec(noinline) void CFont::SetTarget(unsigned* buffer, int columns,
                                           TextHeight row_count, int pitch) {
    pixels = destination = buffer;
    width = columns;
    height = row_count.rows;
    stride = pitch;
}

void CFont::SetTextColor(unsigned char red, unsigned char green, unsigned char blue) {
    // A color tag changes only the lower endpoint of a gradient.
    if (base_gradient) {
        gradients.push_front(new unsigned[style.height]);
        int last = style.height - 1;
        for (int i = 0; i <= last; ++i) {
            gradients.front()[i] =
                ((style.red_top + (red - style.red_top) * i / last) << 16) |
                ((style.green_top + (green - style.green_top) * i / last) << 8) |
                (style.blue_top + (blue - style.blue_top) * i / last);
        }
        gradient = gradients.front();
    } else {
        color = (red << 16) | (green << 8) | blue;
    }
}

// A closing color tag clears every nested override.
void CFont::ResetTextColor() {
    ClearGradients(*this);
    if (base_gradient) {
        gradient = base_gradient;
    } else {
        color = (style.red_top << 16) | (style.green_top << 8) | style.blue_top;
    }
}

unsigned char CFont::HexDigit(char value) {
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

int CFont::ParseTag(const char* text, int* text_width, int* text_height) {
    std::deque<std::string> fields;
    const char* end = strchr(text, '>');
    if (end) {
        int length = end - text;
        ReadTagFields(fields, text, length);

        if (fields[0] == "br") {
            NextTextLine(*this);
        } else if (fields[0] == "ruby") {
            if (fields.size() > 1) {
                ruby_x = x;
                ruby_y = y;
                ruby = fields[1];
                in_ruby = true;
            }
        } else if (fields[0] == "/ruby") {
            if (in_ruby) {
                // Place the reading directly above the annotated run.
                CFont annotation;
                FontStyle ruby_style;
                int ruby_height = style.height / 3;
                strcpy_s(ruby_style.face, style.face);
                ruby_style.height = ruby_height;
                CopyRubyColor(ruby_style, style.red_top, style.green_top, style.blue_top);
                if (ruby_y >= ruby_height) {
                    TextHeight target_height = {height};
                    int origin = (ruby_y - ruby_height) * stride + ruby_x;
                    annotation.SetTarget(pixels + origin, width, target_height, stride);
                    SetRubySpacing(*this, ruby_style, ruby_height);
                    annotation.SetStyle(ruby_style);
                    // The annotation reuses the outer measurement pointers.
                    annotation.Draw(ruby.c_str(), text_width, text_height);
                }
                in_ruby = false;
            }
        } else if (fields[0] == "accent") {
            accent = true;
        } else if (fields[0] == "/accent") {
            accent = false;
        } else if (fields[0] == "color") {
            if (fields.size() > 1) {
                unsigned char red = (HexDigit(fields[1].at(0)) << 4) | HexDigit(fields[1].at(1));
                unsigned char green = (HexDigit(fields[1].at(2)) << 4) | HexDigit(fields[1].at(3));
                unsigned char blue = (HexDigit(fields[1].at(4)) << 4) | HexDigit(fields[1].at(5));
                SetTextColor(red, green, blue);
            }
        } else if (fields[0] == "/color") {
            ResetTextColor();
        }
        return end - text + 1;
    }
    return strlen(text);
}
