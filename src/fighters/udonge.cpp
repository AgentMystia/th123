#include "fighters/udonge.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Udonge, UdongeObject>;

Udonge::Udonge(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Udonge, UdongeObject>(this);
}

void Udonge::ResetRound() {
    shadow_offset = -6.0f;
    unknown_890 = 0;
    opacity = 255;
    opacity_scale = 1.0f;
    boost_level = 0;
    boost_frame = 0;
    cone_angle = 0.0f;
    fade_time = 0;
    image_time = 0;
    image_spacing = 200.0f;
    image_count = 0;
    image_spell_time = 0;
    fade_spell_time = 0;
    air_image_dash_used = false;
    CharacterEx::ResetRound();
}

void Udonge::RestoreOpacity() {
    opacity_scale = 1.0f;
    opacity = 255;
    channels.alpha = 255;
}
