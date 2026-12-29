#include "fighters/utsuho.h"

void Utsuho::Draw() {
    if (limit_effects) {
        AnimationObject::Draw();
        return;
    }

    // The backdrop scrolls diagonally and mirrors with the frame on the X axis.
    float left = position.x - direction * attack_frame->origin_x - background_offset;
    float top = background_offset - (attack_frame->origin_y + position.y);
    float width = float(attack_frame->width) * direction * 2.0f;
    float height = float(attack_frame->height) * 2.0f;
    const EffectColor& effect = mode_color;
    switch (render_mode) {
    case kNormal:
        g_TextureManager.Bind(background, 1);
        sprite.DrawRegion(left, top, width, height);
        break;
    case kGrayscale:
        g_TextureManager.Bind(background, 1);
        sprite.DrawRegionGrayscale(left, top, width, height, 0.299f, 0.587f, 0.114f);
        break;
    case kTint:
        sprite.DrawTint(effect.alpha / 255.0f, effect.red / 255.0f, effect.green / 255.0f,
                        effect.blue / 255.0f);
        return;
    case kColor:
        g_TextureManager.Bind(background, 1);
        sprite.DrawRegionColor(left, top, width, height, effect.red / 255.0f,
                               effect.green / 255.0f, effect.blue / 255.0f);
        break;
    default:
        return;
    }
    g_TextureManager.Bind(0, 1);
}
