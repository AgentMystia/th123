#include "fighters/marisa.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Marisa, MarisaObject>;

Marisa::Marisa(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Marisa, MarisaObject>(this);
}

void Marisa::ResetRound() {
    orbit_center.y = orbit_center.x = orbit_speed = orbit_angle = 0.0f;
    orbit_attack_time = orbit_time = orbit_mode = 0;
    orbit_locked = false;
    shadow_offset = -6.0f;
    CharacterEx::ResetRound();
}
