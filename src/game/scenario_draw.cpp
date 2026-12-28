#include "game/scenario.h"
#include "graphics/renderer.h"

void CScenarioData::Draw() {
    Images::iterator image;
    Portraits::iterator portrait;
    g_Renderer.SetBlendMode(kBlendAlpha);
    for (image = backgrounds.begin(); image != backgrounds.end(); ++image)
        image->sprite.Draw(0, 0);
    for (image = overlays.begin(); image != overlays.end(); ++image)
        image->sprite.Draw(0, 0);

    // Paint inactive portraits first so that the speaker overlaps them.
    for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait) {
        if (portrait->second.texture && !portrait->second.speaking)
            portrait->second.Draw();
    }
    for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait) {
        if (portrait->second.texture && portrait->second.speaking)
            portrait->second.Draw();
    }

    effects.Visit(&SystemEffectObjectBase::Render);
    g_Renderer.SetBlendMode(kBlendAlpha);
    window.Draw();

    if (window_height) {
        if (window_color) {
            g_Renderer.DrawRect(text_x, text_y, text_x + text_width, text_y + window_height * 2.0,
                                window_color, true);
            if (show_window) {
                for (image = text_layers.begin(); image != text_layers.end(); ++image) {
                    image->sprite.SetScale(1, window_height / 40.0);
                    image->sprite.Draw(text_x - 8.0, text_y + 2.0);
                }
            }
        } else if (show_window) {
            for (image = text_layers.begin(); image != text_layers.end(); ++image) {
                image->sprite.SetScale(1, 1);
                image->sprite.Draw(text_x - 8.0, text_y);
            }
        }
    }
    results.Draw();
}
