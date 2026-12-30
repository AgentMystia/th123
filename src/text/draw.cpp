#include "text/render.h"
#include "io/system.h"
#include "io/text.h"

void CFont::BeginText() {
    const HWND& window = g_System.window;
    font = CreateFontA(style.height, 0, 0, 0, style.weight, style.italic,
                       FALSE, FALSE, SHIFTJIS_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       PROOF_QUALITY, FIXED_PITCH | FF_MODERN, style.face);
    dc = GetDC(window);
    previous = SelectObject(dc, font);
    TEXTMETRICA metrics;
    GetTextMetricsA(dc, &metrics);
    ascent = metrics.tmAscent;
    x = style.margin_x + style.outline;
    y = style.margin_y + style.outline;
    accent = false;
    in_ruby = false;
    gradient = base_gradient;
    ClearGradients(*this);
}

void CFont::EndText() {
    ClearGradients(*this);
    DeleteObject(SelectObject(dc, previous));
    ReleaseDC(g_System.window, dc);
    font = NULL;
    previous = NULL;
    dc = NULL;
}

struct TextPixel {
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    unsigned char alpha;
};

TH123_SIZE(TextPixel, 4);

// Darken partially covered glyph cells and give empty neighbors a one-pixel
// outline. Preserve the outer border and any padding at the end of each row.
void CFont::AddOutline(unsigned* source, unsigned* output) {
    const int rows = height;
    const int columns = width;
    const int pitch = stride;
    TextPixel* src = reinterpret_cast<TextPixel*>(source) + pitch;
    TextPixel* dst = reinterpret_cast<TextPixel*>(output) + pitch;
    for (int row = 1; row < rows - 1; ++row) {
        ++src;
        ++dst;
        int col;
        for (col = 1; col < columns - 1; ++col) {
            if (src->alpha) {
                unsigned intensity = src->alpha + 33;
                if (intensity >= 256) {
                    intensity = 256;
                }
                dst->alpha = 255;
                dst->blue = (src->blue * intensity) >> 8;
                dst->green = (src->green * intensity) >> 8;
                dst->red = (src->red * intensity) >> 8;
            } else {
                dst->alpha = src[-1].alpha;
                dst->alpha = max(dst->alpha, src[1].alpha);
                dst->alpha = max(dst->alpha, src[-pitch].alpha);
                dst->alpha = max(dst->alpha, src[pitch].alpha);
            }
            ++src;
            ++dst;
        }
        src += pitch - col;
        dst += pitch - col;
    }
}

void CFont::Draw(const char* text, int* text_width, int* text_height) {
    int offset = 0;
    int length = strlen(text);
    // The caller binds a fresh pixel target before each draw. In outline mode
    // the rasterizer writes into a temporary surface with the same row stride.
    unsigned* scratch = NULL;
    if (style.outline) {
        scratch = new unsigned[height * stride];
        memset(scratch, 0, height * stride * sizeof(unsigned));
        pixels = scratch;
    }
    if (text_width) {
        *text_width = 0;
    }
    if (text_height) {
        *text_height = 0;
    }
    BeginText();
    while (length > offset) {
        unsigned code;
        unsigned char advance;
        if (IsSjisLeadByte(text[offset])) {
            // GetGlyphOutlineA expects the lead byte in the high half of the code.
#ifdef TH123_MATCH_RETAIL_LAYOUT
            // The original fetches four bytes at a lead byte and uses the low word.
            DWORD pair;
#else
            WORD pair;
#endif
            memcpy(&pair, text + offset, sizeof(pair));
            code = (LOBYTE(pair) << 8) | HIBYTE(pair);
            advance = 2;
        } else {
            code = text[offset];
            advance = 1;
        }
        offset += advance;
        switch (code) {
        case 0:
            length = 0;
            break;
        case '<':
            offset += ParseTag(text + offset, text_width, text_height);
            break;
        default:
            // A lead byte at the very end of the string produces no glyph.
            if (length >= offset) {
                DrawGlyph(*this, code, text_width, text_height);
            }
        }
    }
    EndText();
    if (style.outline) {
        AddOutline(scratch, destination);
        delete[] scratch;
    }
}
