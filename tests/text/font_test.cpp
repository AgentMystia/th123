#include "input/font.h"
#include "io/system.h"
#include <assert.h>
#include <vector>

// GetDC(NULL) selects the desktop. No game window or texture manager is needed.
CSystem g_System;

static const int kWidth = 120;
static const int kStride = 128;
static const int kHeight = 96;
static const unsigned kSolid = 0xfda163;
static unsigned pixels[kHeight * kStride];
static unsigned baseline[kHeight * kStride];

static FontStyle MakeStyle() {
    FontStyle style;
    strcpy_s(style.face, "Arial");
    style.height = 24;
    style.margin_x = 6;
    style.margin_y = 30;
    style.spacing = 5;
    style.line_spacing = 3;
    style.red_top = style.red_bottom = 0xfd;
    style.green_top = style.green_bottom = 0xa1;
    style.blue_top = style.blue_bottom = 0x63;
    return style;
}

static void SetTarget(CFont& font, const FontStyle& style) {
    memset(pixels, 0, sizeof(pixels));
    font.SetStyle(style);
    font.pixels = font.destination = pixels;
    font.width = kWidth;
    font.height = kHeight;
    font.stride = kStride;
}

static int Covered(int top, int bottom) {
    int count = 0;
    for (int y = top; y < bottom; ++y) {
        for (int x = 0; x < kStride; ++x) {
            if (pixels[y * kStride + x] >> 24) {
                ++count;
            }
        }
    }
    return count;
}

static void TestGlyph() {
    FontStyle style = MakeStyle();
    CFont font;
    SetTarget(font, style);

    // Measure the installed font independently. GDI may substitute a different
    // face on Wine, so a fixed screenshot or a hard-coded advance is unsuitable.
    HDC dc = GetDC(NULL);
    HFONT face = CreateFontA(style.height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_MODERN, style.face);
    HGDIOBJ old = SelectObject(dc, face);
    TEXTMETRICA line;
    assert(GetTextMetricsA(dc, &line));
    MAT2 identity = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    GLYPHMETRICS box;
    DWORD size = GetGlyphOutlineA(dc, 'W', GGO_GRAY4_BITMAP, &box, 0, NULL, &identity);
    assert(size && size != GDI_ERROR);
    std::vector<unsigned char> bitmap(size);
    assert(GetGlyphOutlineA(dc, 'W', GGO_GRAY4_BITMAP, &box, size, &bitmap[0], &identity) == size);
    GLYPHMETRICS dot;
    DWORD dot_size = GetGlyphOutlineA(dc, '.', GGO_GRAY4_BITMAP, &dot, 0, NULL, &identity);
    assert(dot_size && dot_size != GDI_ERROR);
    std::vector<unsigned char> mark(dot_size);
    assert(GetGlyphOutlineA(dc, '.', GGO_GRAY4_BITMAP, &dot, dot_size, &mark[0],
                            &identity) == dot_size);
    GLYPHMETRICS kana;
    DWORD kana_size = GetGlyphOutlineA(dc, 0x82a0, GGO_GRAY4_BITMAP, &kana, 0, NULL, &identity);
    SelectObject(dc, old);
    DeleteObject(face);
    ReleaseDC(NULL, dc);

    int width = -1, height = -1;
    font.Draw("W", &width, &height);
    assert(!font.dc && !font.previous && !font.font && font.gradients.empty());
    int left = style.margin_x + box.gmptGlyphOrigin.x;
    int top = style.margin_y + line.tmAscent - box.gmptGlyphOrigin.y;
    assert(width == left + static_cast<int>(box.gmBlackBoxX));
    assert(height == top + static_cast<int>(box.gmBlackBoxY));
    assert(font.x == style.margin_x + box.gmCellIncX + style.spacing);
    assert(font.y == style.margin_y && font.ascent == line.tmAscent);
    int pitch = (box.gmBlackBoxX + 3) & ~3;
    assert(Covered(top, height) > 0);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kStride; ++x) {
            unsigned expected = 0;
            if (x >= left && x < width && y >= top && y < height) {
                unsigned sample = bitmap[(y - top) * pitch + x - left];
                assert(sample <= 16);
                expected = ((sample * 255 / 16) << 24) | kSolid;
            }
            assert(pixels[y * kStride + x] == expected);
        }
    }
    memcpy(baseline, pixels, sizeof(pixels));

    // An accent is centered on the cell advance, independently of the
    // left bearing of either glyph. It does not change the measured bounds.
    SetTarget(font, style);
    int accent_width, accent_height;
    font.Draw("<accent>W</accent>", &accent_width, &accent_height);
    assert(width == accent_width && height == accent_height && !font.accent);
    int dot_x = style.margin_x + box.gmCellIncX / 2 - static_cast<int>(dot.gmBlackBoxX / 2);
    int dot_y = style.margin_y - style.height + line.tmAscent - dot.gmptGlyphOrigin.y;
    int dot_pitch = (dot.gmBlackBoxX + 3) & ~3;
    assert(dot_x >= 0 && dot_y >= 0);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kStride; ++x) {
            unsigned expected = baseline[y * kStride + x];
            if (x >= dot_x && y >= dot_y && x - dot_x < static_cast<int>(dot.gmBlackBoxX) &&
                y - dot_y < static_cast<int>(dot.gmBlackBoxY)) {
                unsigned sample = mark[(y - dot_y) * dot_pitch + x - dot_x];
                expected = ((sample * 255 / 16) << 24) | kSolid;
            }
            assert(pixels[y * kStride + x] == expected);
        }
    }

    // Check a complete Shift JIS pair against one GDI request. A substituted
    // face can legitimately lack a glyph for this code.
    SetTarget(font, style);
    // Keep a nonzero byte beyond the terminator for the retail DWORD fetch.
    font.Draw("\x82\xa0\0X", &width, &height);
    if (kana_size == GDI_ERROR) {
        assert(width == 0 && height == 0 && font.x == style.margin_x);
    } else {
        assert(font.x == style.margin_x + kana.gmCellIncX + style.spacing);
        assert(width == style.margin_x + kana.gmptGlyphOrigin.x + static_cast<int>(kana.gmBlackBoxX));
        assert(height == style.margin_y + line.tmAscent - kana.gmptGlyphOrigin.y +
                         static_cast<int>(kana.gmBlackBoxY));
    }

    // A double-byte character consumes exactly two bytes, even when the
    // same load also sees the next glyph.
    const int after_kana = font.x;
    SetTarget(font, style);
    font.Draw("\x82\xa0W", NULL, NULL);
    assert(font.x == after_kana + box.gmCellIncX + style.spacing);

    SetTarget(font, style);
    const char truncated[] = {'W', static_cast<char>(0x81), 0, 'X', 'Y'};
    font.Draw(truncated, NULL, NULL);
    assert(memcmp(baseline, pixels, sizeof(pixels)) == 0);
    SetTarget(font, style);
    font.Draw("<unknown>W<unfinished", NULL, NULL);
    assert(memcmp(baseline, pixels, sizeof(pixels)) == 0);

    SetTarget(font, style);
    font.Draw("", &width, &height);
    assert(width == 0 && height == 0 && font.x == style.margin_x && font.y == style.margin_y);
}

static void TestLayout() {
    CFont font;
    FontStyle style = MakeStyle();
    SetTarget(font, style);
    int width, height;
    font.Draw("W", &width, &height);
    int advance = font.x - style.margin_x;
    int line = style.height + style.line_spacing;
    int first = Covered(0, kHeight);
    int w, h;

    SetTarget(font, style);
    font.width = width;
    font.Draw("WW", &w, &h);
    assert(w == width && h == height && Covered(0, kHeight) == first);
    assert(font.x == style.margin_x + advance && font.y == style.margin_y);

    SetTarget(font, style);
    font.height = height;
    font.Draw("W", &w, &h);
    assert(w == 0 && h == 0 && !Covered(0, kHeight));

    style.wrap = true;
    SetTarget(font, style);
    font.width = width;
    font.Draw("WW", &w, &h);
    // The reported bounds precede auto-wrap. The pen and pixels move down.
    assert(w == width + advance && h == height);
    assert(font.x == style.margin_x + advance && font.y == style.margin_y + line);
    assert(Covered(0, kHeight) == 2 * first);
    memcpy(baseline, pixels, sizeof(pixels));
    SetTarget(font, style);
    font.Draw("W<br>W", &w, &h);
    assert(w == width && h == height + line);
    assert(memcmp(baseline, pixels, sizeof(pixels)) == 0);
}

static void TestMarkup() {
    CFont font;
    FontStyle style = MakeStyle();
    SetTarget(font, style);
    font.Draw("W", NULL, NULL);
    int second = font.x;
    int baseline_count = Covered(0, kHeight);
    SetTarget(font, style);
    font.Draw("<color = 0f97E1>W</color>W", NULL, NULL);
    assert(font.color == kSolid && font.gradients.empty());
    assert(Covered(0, kHeight) == 2 * baseline_count);
    for (int i = 0; i < kHeight * kStride; ++i) {
        if (pixels[i]) {
            assert((pixels[i] & 0xffffff) == (i % kStride < second ? 0x0f97e1 : kSolid));
        }
    }

    // More than 16 fields grow the deque twice beyond the initial map.
    // Only the first value controls the color, even for heap-backed fields.
    memcpy(baseline, pixels, sizeof(pixels));
    SetTarget(font, style);
    font.Draw("<color = 0f97E1 1 2 3 4 5 6 7 8\t9 10 11 12 13 14 15 16 "
              "abcdefghijklmnop 18>W</color>W", NULL, NULL);
    assert(font.color == kSolid && font.gradients.empty());
    assert(memcmp(baseline, pixels, sizeof(pixels)) == 0);

    SetTarget(font, style);
    font.Draw("<ruby=AB>WWW</ruby>", NULL, NULL);
    assert(!font.in_ruby && strcmp(font.ruby.c_str(), "AB") == 0);
    assert(font.ruby_x == style.margin_x && font.ruby_y == style.margin_y);
    assert(Covered(0, style.margin_y) > 0);
    assert(Covered(style.margin_y, kHeight) == 3 * baseline_count);
    style.margin_y = 0;
    SetTarget(font, style);
    font.Draw("<ruby=AB>W</ruby>", NULL, NULL);
    assert(!font.in_ruby && Covered(0, kHeight) == baseline_count);

    style = MakeStyle();
    style.red_bottom = 0x20;
    style.green_bottom = 0x40;
    style.blue_bottom = 0x80;
    SetTarget(font, style);
    font.Draw("<accent>W</accent>", NULL, NULL);
    assert(!font.accent && Covered(0, style.margin_y) > 0);
    for (int i = 0; i < kHeight * kStride; ++i) {
        if (pixels[i]) {
            int row = max(0, i / kStride - style.margin_y);
            assert(row < style.height && (pixels[i] & 0xffffff) == font.base_gradient[row]);
        }
    }

    SetTarget(font, style);
    font.Draw("<color=123456><color=AbgZ09>W</color>W", NULL, NULL);
    assert(font.gradients.empty() && font.gradient == font.base_gradient);
    for (int i = 0; i < kHeight * kStride; ++i) {
        if (pixels[i]) {
            int row = i / kStride - style.margin_y;
            assert(row >= 0 && row < style.height);
            unsigned expected = font.base_gradient[row];
            if (i % kStride < second) {
                // Non-hex digits contribute zero. Closing a nested color resets
                // the entire gradient stack, leaving the second glyph unchanged.
                unsigned r = 0xfd + (0xab - 0xfd) * row / (style.height - 1);
                unsigned g = 0xa1 - 0xa1 * row / (style.height - 1);
                unsigned b = 0x63 + (0x09 - 0x63) * row / (style.height - 1);
                expected = (r << 16) | (g << 8) | b;
            }
            assert((pixels[i] & 0xffffff) == expected);
        }
    }
}

static void CheckRuby(const char* tag, const char* reading, int characters) {
    FontStyle style = MakeStyle();
    style.red_bottom = 0x32;
    CFont font;
    SetTarget(font, style);
    font.Draw("WWW", NULL, NULL);
    memcpy(baseline, pixels, sizeof(pixels));
    const int span = font.x - style.spacing - style.margin_x;

    // Rasterize a second, independent font into the expected position.
    // Width estimation uses the byte count, while gaps use characters.
    FontStyle smaller;
    strcpy_s(smaller.face, style.face);
    smaller.height = style.height / 3;
    smaller.red_top = smaller.red_bottom = style.red_top;
    smaller.green_top = smaller.green_bottom = style.green_top;
    smaller.blue_top = smaller.blue_bottom = style.blue_top;
    int bytes = static_cast<int>(strlen(reading));
    smaller.margin_x = smaller.spacing = (span - bytes * smaller.height / 2) / (characters + 1);
    CFont label;
    label.SetStyle(smaller);
    label.width = kWidth;
    label.height = kHeight;
    label.stride = kStride;
    label.pixels = label.destination = baseline +
        (style.margin_y - smaller.height) * kStride + style.margin_x;
    int expected_width, expected_height;
    label.Draw(reading, &expected_width, &expected_height);

    SetTarget(font, style);
    int width, height;
    font.Draw(tag, &width, &height);
    assert(!font.in_ruby && font.ruby == reading);
    assert(width == expected_width && height == expected_height);
    assert(!memcmp(pixels, baseline, sizeof(pixels)));
}

static void TestOutline() {
    CFont font;
    FontStyle style = MakeStyle();
    SetTarget(font, style);
    font.Draw("W", NULL, NULL);
    int first = Covered(0, kHeight);
    memcpy(baseline, pixels, sizeof(pixels));
    // A one-pixel inset is added automatically in outline mode.
    --style.margin_x;
    --style.margin_y;
    style.outline = true;
    SetTarget(font, style);
    font.Draw("W", NULL, NULL);
    assert(Covered(0, kHeight) > first);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kStride; ++x) {
            int i = y * kStride + x;
            if (x == 0 || x >= kWidth - 1 || y == 0 || y == kHeight - 1) {
                assert(pixels[i] == 0);
            } else if (baseline[i] >> 24) {
                unsigned gain = min(256u, (baseline[i] >> 24) + 33);
                assert((pixels[i] >> 24) == 255);
                for (int shift = 0; shift < 24; shift += 8) {
                    unsigned before = (baseline[i] >> shift) & 255;
                    assert(((pixels[i] >> shift) & 255) == before * gain / 256);
                }
            } else {
                unsigned horizontal = max(baseline[i - 1], baseline[i + 1]);
                unsigned vertical = max(baseline[i - kStride], baseline[i + kStride]);
                assert(pixels[i] == (max(horizontal, vertical) & 0xff000000));
            }
        }
    }
}

int main() {
    TestGlyph();
    TestLayout();
    TestMarkup();
    CheckRuby("<ruby=A\x82\xa0W>WWW</ruby>", "A\x82\xa0W", 3);
    CheckRuby("<ruby=iiiiiiiiiiiiiiii>WWW</ruby>", "iiiiiiiiiiiiiiii", 16);
    TestOutline();
    return 0;
}
