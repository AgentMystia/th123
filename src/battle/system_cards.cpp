#include "battle/cards.h"
#include "battle/info_manager.h"
#include "input/font.h"

#include <string.h>

bool CardReader::LoadSystemCards(unsigned char red, unsigned char green, unsigned char blue) {
    g_CardBannerTexture = g_TextureManager.Load("data/battle/cardbar.bmp", 0, 0);

    FontStyle style;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.height = 14;
    style.weight = FW_LIGHT;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = red;
    style.green_bottom = green;
    style.blue_bottom = blue;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;
    g_CardFont.SetStyle(style);

    ReadAll("common", "data/csv/common/spellcard.csv", &g_SystemCardTextures, &g_SystemCards);
    return true;
}

void CardReader::ReleaseSystemCards() {
    for (CardTextures::iterator it = g_SystemCardTextures.begin();
         it != g_SystemCardTextures.end(); ++it) {
        g_TextureManager.Release(*it);
    }
    g_SystemCardTextures.clear();
    g_TextureManager.Release(g_CardBannerTexture);
    g_SystemCards.clear();
}
