#include "fighters/chirno.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Chirno, ChirnoObject>;

Chirno::Chirno(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Chirno, ChirnoObject>(this);
}

void Chirno::ResetRound() {
    shadow_offset = -6.0f;
    effect_timer = 0;
    CharacterEx::ResetRound();
}

void Chirno::ControlDescent() {
    if (speed.y <= 0 && input.vertical > 0) {
        SetAction(11);
        return;
    }
    if (speed.y < -1.5f) {
        speed.y = -1.5f;
        int horizontal = direction * input.horizontal;
        if (horizontal < 0) {
            if (speed.x > -7) {
                speed.x = -7;
            }
        } else if (horizontal > 0) {
            if (speed.x < 7) {
                speed.x = 7;
            }
        } else {
            speed.x *= 0.95f;
        }
    }
}
