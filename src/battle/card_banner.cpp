#include "battle/info_manager.h"
#include "graphics/renderer.h"

void CardBanner::Initialize(CardCatalog* catalog, char player) {
    cards = catalog;
    side = player;
    unsigned int width, height;
    g_TextureManager.GetSize(g_CardBannerTexture, &width, &height);
    background.SetTexture(g_CardBannerTexture, 0, 0, width, height);
    active = false;
    alpha = 0;
    text_alpha = 0;
    time = 0;
}

void CardBanner::Show(int id, int frames) {
    if (frames == 0) {
        active = false;
        return;
    }
    x = 0;
    y = 360;
    time = 0;
    x_speed = 12;
    alpha = 15;
    text_alpha = 5;
    scale = 7;
    y_speed = 21;
    CardDefinition* card = cards->Find(id);
    // The font uses the encoded byte count. The right-hand origin uses the
    // full name even when the texture rectangle is cropped.
    int width = static_cast<int>(card->name.size() * 8) < 272 ? card->name.size() * 8 : 272;
    if (side == 0) {
        title.SetTexture(card->text, 0, card->text_y, width, 16, 10, 9);
    } else {
        title.SetTexture(card->text, 0, card->text_y, width, 16, card->name.size() * 7 - 10, 9);
    }
    active = true;
    duration = frames;
}

void CardBanner::Update() {
    if (!active) {
        if (alpha > 0) {
            alpha -= 5;
            x -= 10;
            if (text_alpha > 0) {
                text_alpha -= 5;
            }
        }
        return;
    }
    if (time < 80) {
        if (y_speed > 0 && time >= 40) {
            y -= y_speed;
            y_speed -= 0.75f;
        }
        if (alpha < 255) {
            alpha += 12;
        }
        if (text_alpha < 255) {
            text_alpha += 25;
        }
        if (x_speed > 0 && time >= 30) {
            x_speed -= 1.2f;
        }
        if (scale > 1) {
            scale -= 0.2f;
            if (scale < 1) {
                scale = 1;
            }
        }
    }
    ++time;
    if (duration > 0 && time > duration + 80) {
        active = false;
    }
}

void CardBanner::Render() {
    if (!active && !alpha) {
        return;
    }
    g_Renderer.SetBlendMode(kBlendAlpha);
    background.SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
    title.SetColor((static_cast<unsigned long>(text_alpha) << 24) | 0xffffff);
    float text_scale = scale;
    title.SetScale(text_scale, text_scale);
    if (!side) {
        background.Draw(x, y);
        title.Draw(x + 20, y + 20);
    } else {
        background.Draw(440 - x, y);
        title.Draw(620 - x, y + 20);
    }
}
