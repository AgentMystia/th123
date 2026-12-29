#pragma once

#include "battle/character.h"

namespace action_start {

enum {
    kAlternateFlight = 217,
    kStoryEntrance = 797,
    kStoryAppearance = 798
};

__forceinline void ResetShotCounters(CharacterEx& fighter) {
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 0;
    fighter.action_data[3] = 0;
}

// Attack startup leaves the third slot untouched.
__forceinline void ResetCounters(CharacterEx& fighter) {
    ResetShotCounters(fighter);
    fighter.action_data[4] = 0;
}

__forceinline void GroundAttack(CharacterEx& fighter, int hits) {
    if (!fighter.preserve_speed) {
        fighter.Stop();
    }
    fighter.collision = AttackObject::kNoContact;
    fighter.collision_limit = static_cast<char>(hits);
}

// Starting a new strike clears contact with the previous target. The
// remaining hit count belongs to this action, not to the combo as a whole.
__forceinline void SingleHit(CharacterEx& fighter) {
    fighter.action_data[0] = 0;
    fighter.collision = AttackObject::kNoContact;
    fighter.collision_limit = 1;
}

__forceinline void CancelSlide(CharacterEx& fighter) {
    if (!fighter.preserve_speed) {
        fighter.Stop();
    }
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.collision_limit = 1;
    fighter.unknown_7f4[0] = 1;
}

__forceinline void StationaryStrike(CharacterEx& fighter) {
    fighter.preserve_speed = false;
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    fighter.unknown_7f4[0] = 1;
}

__forceinline void Slow(CharacterEx& fighter, float factor) {
    fighter.speed.x *= factor;
    fighter.speed.y *= factor;
}

__forceinline void FlightMotion(CharacterEx& fighter, float speed, float center_y) {
    fighter.speed.x = 0;
    fighter.action_data[3] = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.6f;
    fighter.center.x = 0;
    fighter.center.y = center_y;
    fighter.action_values[0] = speed;
    fighter.action_values[4] = 0;
}

__forceinline void Flight(CharacterEx& fighter, float speed, float center_y) {
    fighter.Reset();
    FlightMotion(fighter, speed, center_y);
}

// Yuyuko and Namazu share the first two variants of their first skill.
// Starting the aerial version keeps one fifth of each velocity component.
__forceinline void StartSkillShot(CharacterEx& fighter, char slot, bool in_air) {
    fighter.skill_index = slot;
    if (in_air) {
        Slow(fighter, 0.2f);
        fighter.gravity.y = 0;
    } else {
        fighter.Stop();
    }
    fighter.preserve_speed = false;
    fighter.action_data[0] = 0;
    fighter.collision = AttackObject::kHitContact;
}

__forceinline void StartSkillStrike(CharacterEx& fighter, char slot) {
    fighter.skill_index = slot;
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    fighter.unknown_7f4[0] = 1;
}

__forceinline void StopAttack(CharacterEx& fighter, int contact) {
    fighter.collision = contact;
    fighter.Stop();
    ResetCounters(fighter);
}

__forceinline void StoryLeap(CharacterEx& fighter) {
    fighter.Stop();
    fighter.PlayCommonSound(31);
    fighter.speed.x = 12;
    fighter.action_data[0] = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.5f;
}

} // namespace action_start
