#include "battle/character.h"

void Character::BeginFrame() {
    if (time_stop) {
        --time_stop;
    }
    if (pending_time_stop) {
        time_stop = pending_time_stop;
        pending_time_stop = 0;
    }
    recoil_x = 0;
    movement_scale.x = 1;
    movement_scale.y = 1;
    if (hp < 0) {
        hp = 0;
    }
    if (previous_hp < 0) {
        previous_hp = 0;
    }
    if (hp > max_hp) {
        hp = max_hp;
    }
    if (!IsHit()) {
        previous_hp = hp;
    }
    cut_in.Update();
    if (trail_time > 0) {
        --trail_time;
    }
    if (weather_immunity) {
        weather = kNoWeather;
    } else {
        weather = g_WeatherId;
    }
    UpdateSkills();
}

void Character::UpdateTimers() {
    if (opponent->time_stop) {
        return;
    }
    if (hit_stop) {
        --hit_stop;
        return;
    }
    if (background_time > 0) {
        --background_time;
    }
    if (timer_4bc) {
        --timer_4bc;
    }
    if (limit && ((action >= kFirstWakeup && action <= kLastWakeup) ||
                  (!limit_delay && !IsHit()))) {
        limit = 0;
        limit_delay = 0;
    }
    if (limit_delay) {
        if (IsHit()) {
            limit_delay = 0;
        } else {
            --limit_delay;
        }
    }

    if (strike_immunity) {
        --strike_immunity;
    }
    if (throw_immunity) {
        --throw_immunity;
    }
    if (attack_frame->frame_flags & CharacterFrameData::kNoThrow) {
        throw_immunity = 10;
    }
    if (projectile_immunity) {
        --projectile_immunity;
    }
    if (guard_lock) {
        --guard_lock;
    }
    if (graze_time) {
        --graze_time;
    }
    if (story_time > 0) {
        --story_time;
    }
    if (timer_524 > 0) {
        --timer_524;
    }
    if (weather_immunity > 0) {
        --weather_immunity;
    }

    // A full hand discards progress. Drawing a card consumes the whole gauge.
    if (card_gauge >= kCardCost && cards < kHandSize && control_mode != kStoryOpponent) {
        DrawCard();
        PlayCommonSound(kCardSound);
        card_gauge = 0;
    } else if (cards >= kHandSize) {
        card_gauge = 0;
    }
    UpdateSpirit();
}
