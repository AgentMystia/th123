#include "game/scenario.h"

// Layers without a texture act as black fades, all other layers retain RGB.
static __forceinline void ApplyOpacity(CScenarioData::Images::iterator it) {
    if (it->texture)
        it->sprite.SetColor((it->opacity << 24) | 0xffffff);
    else
        it->sprite.SetColor(it->opacity << 24);
}

void CScenarioData::AdvanceImages(Images& images) {
    for (Images::iterator it = images.begin(); it != images.end(); ) {
        if (it->fade_step > 0) {
            if (it->fade_step + it->opacity < 255) {
                it->opacity += it->fade_step;
            } else {
                it->opacity = 255;
                it->fade_step = 0;
            }
            ApplyOpacity(it);
        } else if (it->fade_step < 0) {
            if (it->opacity < -it->fade_step) {
                it = images.erase(it);
                continue;
            }
            it->opacity += it->fade_step;
            ApplyOpacity(it);
        }
        ++it;
    }
}

void CScenarioData::FadeText() {
    int speed = 20;
    if (auto_advance)
        speed = 4;
    while (text_layers.size() > 1)
        text_layers.pop_front();
    if (!text_layers.empty())
        text_layers.front().fade_step = -speed;
}

void CScenarioData::SetText(const std::string& message) {
    if (balloon_tail) {
        show_window = false;
        text_layers.clear();
        window.Say(message.c_str(), &font, balloon_tail, speaker_slot, balloon_x, balloon_y);
    } else {
        while (text_layers.size() > 1)
            text_layers.pop_front();
        text_layers.push_back(ScenarioImage());
        int width, height;
        text_layers.back().texture = g_TextureManager.CreateText(message.c_str(), &font, 1024, 128,
                                                                &width, &height);
        text_layers.back().sprite.SetTexture(text_layers.back().texture, 0, 0, 640, height + 4, -32, 0);
        text_layers.back().sprite.SetColor(0xffffff);
        text_layers.back().fade_step = static_cast<signed char>(text_fade_step);
    }
}
