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
    unknown_8a0 = 0;
    unknown_8a4 = 0;
    unknown_89c = 0.0f;
    unknown_898 = 0;
    unknown_89a = 0;
    unknown_8ac = 200.0f;
    unknown_8a8 = 0;
    unknown_8b0 = 0;
    unknown_8b2 = 0;
    unknown_8b4 = false;
    CharacterEx::ResetRound();
}

void Udonge::RestoreOpacity() {
    opacity_scale = 1.0f;
    opacity = 255;
    channels.alpha = 255;
}
