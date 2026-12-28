#include "text/render.h"

// The original keeps separate identity transforms for letters and emphasis dots.
struct FontTransforms {
    MAT2 glyph;
    MAT2 accent;
};

TH123_SIZE(FontTransforms, 0x20);
TH123_OFFSET(FontTransforms, accent, 0x10);

extern const FontTransforms g_FontTransforms = {
    {{0, 1}, {0, 0}, {0, 0}, {0, 1}},
    {{0, 1}, {0, 0}, {0, 0}, {0, 1}}
};

// GGO_GRAY4_BITMAP returns 17 levels of coverage, with each scan line DWORD aligned.
static __forceinline unsigned Opacity(unsigned char coverage) {
    return ((coverage * 255u) / 16) << 24;
}

static void __stdcall DrawAccent(CFont& font, int x, int y) {
    GLYPHMETRICS metrics = {};
    DWORD size = GetGlyphOutlineA(font.dc, '.', GGO_GRAY4_BITMAP, &metrics,
                                  0, NULL, &g_FontTransforms.accent);
    if (size == GDI_ERROR) {
        return;
    }
    int width = metrics.gmBlackBoxX;
    int height = metrics.gmBlackBoxY;
    int pitch = (size / height) & ~3;
    int top = font.ascent - metrics.gmptGlyphOrigin.y;
    if (top + height + y >= font.height || top + y < 0) {
        return;
    }
    if (size) {
        unsigned char* bitmap = new unsigned char[size];
        unsigned char* src = bitmap;
        GetGlyphOutlineA(font.dc, '.', GGO_GRAY4_BITMAP, &metrics,
                         size, bitmap, &g_FontTransforms.accent);
        y += font.ascent - metrics.gmptGlyphOrigin.y;
        unsigned* dst = font.pixels + y * font.stride + x - metrics.gmBlackBoxX / 2;
        // Dots use the top color throughout their bitmap.
        if (font.gradient) {
            for (int row = 0; row < height; ++row) {
                for (int col = 0; col < width; ++col) {
                    *dst = Opacity(*src) | font.gradient[0];
                    ++src;
                    ++dst;
                }
                src += pitch - width;
                dst += font.stride - width;
            }
        } else {
            for (int row = 0; row < height; ++row) {
                for (int col = 0; col < width; ++col) {
                    *dst = Opacity(*src) | font.color;
                    ++src;
                    ++dst;
                }
                src += pitch - width;
                dst += font.stride - width;
            }
        }
        delete[] bitmap;
    }
}

void __stdcall DrawGlyph(CFont& font, unsigned code, int* text_width, int* text_height) {
    GLYPHMETRICS metrics = {};
    DWORD size = GetGlyphOutlineA(font.dc, code, GGO_GRAY4_BITMAP, &metrics,
                                  0, NULL, &g_FontTransforms.glyph);
    if (size == GDI_ERROR) {
        return;
    }
    int width = metrics.gmBlackBoxX;
    int height = metrics.gmBlackBoxY;
    int pitch = (size / height) & ~3;
    // Bounds are measured before wrapping, even if the glyph moves down.
    int right = font.x + metrics.gmptGlyphOrigin.x + width;
    int bottom = font.y + (font.ascent - metrics.gmptGlyphOrigin.y) + height;
    if (bottom >= font.height) {
        return;
    }
    if (right > font.width) {
        if (!font.style.wrap) {
            return;
        }
        NextTextLine(font);
    }
    if (size) {
        unsigned char* bitmap = new unsigned char[size];
        unsigned char* src = bitmap;
        GetGlyphOutlineA(font.dc, code, GGO_GRAY4_BITMAP, &metrics,
                         size, bitmap, &g_FontTransforms.glyph);
        unsigned* dst = font.pixels + (font.ascent - metrics.gmptGlyphOrigin.y + font.y) *
                        font.stride + font.x + metrics.gmptGlyphOrigin.x;
        if (font.gradient) {
            unsigned* gradient = font.gradient + font.ascent - metrics.gmptGlyphOrigin.y;
            for (int row = 0; row < height; ++row) {
                for (int col = 0; col < width; ++col) {
                    *dst = Opacity(*src) | *gradient;
                    ++src;
                    ++dst;
                }
                src += pitch - width;
                dst += font.stride - width;
                ++gradient;
            }
        } else {
            for (int row = 0; row < height; ++row) {
                for (int col = 0; col < width; ++col) {
                    *dst = Opacity(*src) | font.color;
                    ++src;
                    ++dst;
                }
                src += pitch - width;
                dst += font.stride - width;
            }
        }
        delete[] bitmap;
    }
    if (font.accent) {
        DrawAccent(font, font.x + metrics.gmCellIncX / 2, font.y - font.style.height);
    }
    font.x += font.style.spacing + metrics.gmCellIncX;
    if (text_width) {
        *text_width = max(*text_width, static_cast<unsigned>(right));
    }
    if (text_height) {
        *text_height = max(*text_height, static_cast<unsigned>(bottom));
    }
}
