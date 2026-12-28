#include "input/file_list.h"
#include "input/font.h"

static unsigned PageWidth(size_t bytes) {
    return 7 * bytes + 4;
}

void CFileList::BuildLabels() {
    CFont font;
    FontStyle style;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.height = 14;
    style.weight = FW_LIGHT;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = 160;
    style.green_bottom = 160;
    style.blue_bottom = 255;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;
    font.SetStyle(style);

    std::string text;
    Names::iterator item = names.begin();
    for (size_t i = 0; i < textures.size(); ++i) {
        g_TextureManager.Release(textures[i]);
    }
    textures.clear();
    pages.clear();
    if (item == names.end()) {
        return;
    }

    size_t longest = 0;
    unsigned rows = 0;
    for (;;) {
        size_t length = AppendLabel(text, item);
        if (longest < length) {
            longest = length;
        }
        text += "<br>";
        ++item;
        if (++rows < kRowsPerPage && item != names.end()) {
            continue;
        }

        TextureHandle texture = g_TextureManager.CreateText(text.c_str(), &font,
                                                            PageWidth(longest), 256, 0, 0);
        textures.push_back(texture);
        CTile page;
        page.SetTexture(texture, 0, 0, PageWidth(longest), 16);
        pages.push_back(page);
        text = "";
        rows = 0;
        longest = 0;
        if (item == names.end()) {
            break;
        }
    }
}
