#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/patchouli.h"
#include "fighters/story_defense.h"

namespace patchouli_update {

using namespace action_update;

__forceinline void StoryDefense(Patchouli& fighter) {
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
            story::ApplyArmor(fighter, 0.25f, 2, 3, 6);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            story::ApplyArmor(fighter, 0.25f, 1, 4, 7);
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            story::ApplyArmor(fighter, 0.25f, 1, 3, 6);
            break;
        }
    }
    if (fighter.story_armor_state == 1) {
        if (fighter.accumulated_damage >= fighter.max_hp && !fighter.knocked_out) {
            story::StartBreak(fighter);
            if (fighter.cards >= 1) {
                switch (fighter.hand[0].id) {
                case 0:
                case 1:
                case 2:
                case 3:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 8:
                case 9:
                case 10:
                case 11:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                }
            }
        }
        if (fighter.hp <= 0) {
            fighter.story_armor_state = 2;
        }
    }
    story::UpdateBreak(fighter);
}

__forceinline void UpdateArmor(Patchouli& fighter) {
    if (fighter.armor_time > 0) {
        --fighter.armor_time;
        fighter.stagger_scale = 0;
        fighter.defense_scale *= 0.9f - fighter.skill_levels[14] * 0.1f;
        if (!fighter.yellow_tint_time && !fighter.rainbow_time &&
            fighter.render_mode != kGrayscale) {
            if (fighter.render_mode == kNormal) {
                fighter.render_mode = kColor;
            }
            fighter.counter_tint_angle += 8;
            fighter.mode_color.green = fighter.mode_color.red =
                static_cast<unsigned char>(127 - Cos(fighter.counter_tint_angle) * 127);
            fighter.mode_color.blue = 0;
        }
        if (fighter.accumulated_damage > 0) {
            fighter.armor_time = 0;
        }
    } else if (!fighter.yellow_tint_time && !fighter.rainbow_time &&
               fighter.render_mode != kGrayscale && fighter.render_mode != kNormal) {
        fighter.render_mode = kNormal;
    }
}

__forceinline void UpdateSpells(Patchouli& fighter) {
    if (fighter.spell_606_time > 0) {
        --fighter.spell_606_time;
        fighter.card_gain_scale = 0;
        if (fighter.owner->hp <= 0 || fighter.opponent->hp <= 0) {
            fighter.spell_606_time = 0;
        }
    }
    if (fighter.spell_605_time > 0) {
        --fighter.spell_605_time;
        fighter.card_gain_scale = 0;
        if (fighter.action >= 600 && fighter.action <= 689 &&
            (fighter.action != 605 || fighter.sequence < 1)) {
            fighter.spell_605_time = 0;
        }
        if (fighter.owner->hp <= 0 || fighter.opponent->hp <= 0) {
            fighter.spell_605_time = 0;
        }
    }
}

__forceinline void UpdatePush(Patchouli& fighter) {
    if (fighter.push_strength > 0) {
        fighter.push_strength -= 0.4f - fighter.skill_levels[2] * 0.05f;
        if (fighter.push_strength < 0) {
            fighter.push_strength = 0;
        }
        fighter.recoil_x = -fighter.push_strength;
        if ((fighter.opponent->position.x > fighter.position.x &&
             fighter.opponent->direction == 1) ||
            (fighter.opponent->position.x < fighter.position.x &&
             fighter.opponent->direction == -1)) {
            fighter.recoil_x = fighter.push_strength;
        }
    }
    if (fighter.shard_redirect_time > 0) {
        --fighter.shard_redirect_time;
    }
}

__forceinline void AdvanceAngles(const float& speed, float& clockwise, float& counterclockwise) {
    clockwise += speed;
    counterclockwise -= speed;
}

__forceinline void Rotate(Patchouli& fighter, float acceleration, float limit) {
    fighter.action_values[1] += acceleration;
    if (fighter.action_values[1] >= limit) {
        fighter.action_values[1] = limit;
    }
    AdvanceAngles(fighter.action_values[1], fighter.action_values[0], fighter.action_values[2]);
}

__forceinline void SpawnOrbit(Patchouli& fighter, int index, float kind, float trail) {
    float shot[3] = {RandomRange(10) + fighter.action_values[index] - 5, 25, kind};
    fighter.Spawn(900, fighter.position.x
        + Cos(-fighter.action_values[index]) * 150 * fighter.direction,
                  fighter.position.y + 100 + Sin(-fighter.action_values[index]) * 150,
                  fighter.direction, 1, shot, 3);
    for (int i = 0; i < 2; ++i) {
        shot[0] = RandomRange(360);
        shot[1] = RandomRange(4) + 8.0f;
        shot[2] = trail;
        fighter.Spawn(900, fighter.position.x
            + Cos(-fighter.action_values[index]) * 150 * fighter.direction,
                      fighter.position.y + 100 + Sin(-fighter.action_values[index]) * 150,
                      fighter.direction, 1, shot, 3);
    }
}

// Both orbits advance even while the main action is frozen.
__forceinline void UpdateOrbits(Patchouli& fighter) {
    if (fighter.action == 710 && fighter.sequence == 1) {
        ++fighter.action_data[2];
        switch (g_Difficulty) {
        case 3:
            Rotate(fighter, 0.05f, 5);
            break;
        case 2:
            Rotate(fighter, 0.04f, 4);
            break;
        case 1:
            Rotate(fighter, 0.03f, 4);
            break;
        case 0:
            Rotate(fighter, 0.02f, 2);
            break;
        }
        if (fighter.action_data[2] % 2 == 0 &&
            (fighter.speed.y > 0 || (fighter.speed.y < 0 && fighter.position.y >= 100))) {
            SpawnOrbit(fighter, 0, 0, 4);
            if (g_Difficulty == 3 || g_Difficulty == 2) {
                SpawnOrbit(fighter, 2, 2, 5);
            }
        }
    }
}

__forceinline void JumpWithApex(Patchouli& fighter, float x) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (!fighter.sequence && !fighter.preserve_speed) {
        fighter.Stop();
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            Land(fighter);
            return;
        }
    }
    if (fighter.sequence == 1 && fighter.speed.y < 4) {
        fighter.NextSequence();
    }
    fighter.Advance();
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = 13;
        fighter.gravity.y = 0.4f;
        fighter.preserve_speed = false;
    }
}

__forceinline void Backstep(Patchouli& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 2) {
        fighter.speed.x += 2;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
    }
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(2);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && fighter.frame == 1 && !fighter.frame_time) {
        fighter.SetHorizontalSpeed(-10);
        fighter.speed.y = 3;
        fighter.gravity.y = 0.3f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Patchouli& fighter, bool back, bool escape) {
    if (back) {
        fighter.SetHorizontalSpeed(escape ? -11 : -8);
        fighter.speed.y = escape ? 4 : 3;
        fighter.gravity.y = escape ? 0.5f : 0.4f;
        BackDashBurst(fighter, 120);
    } else {
        fighter.SetHorizontalSpeed(8);
        fighter.speed.y = 3;
        fighter.gravity.y = 0.4f;
        DashBurst(fighter, 80, 110);
    }
}

__forceinline void SpendFlightSpirit(CharacterEx& fighter, int delay) {
    if (fighter.weather == Character::kFreeGuardEscape) {
        fighter.SpendSpirit(4, 1);
    } else {
        fighter.SpendSpirit(8, delay);
    }
}

// The original distinguishes negative angles before testing the front half
// of the ring. Both paths draw in front, even below -180 degrees.
__forceinline void SetRingLayer(Patchouli& fighter, const float& angle) {
    if (angle < 0 || angle < 180) {
        fighter.action_data[0] = 1;
    } else {
        fighter.action_data[0] = -1;
    }
}

// The front and back halves of the ring use opposite drawing layers.
__forceinline void StrikeRing(Patchouli& fighter, float* particle, int offset, float speed) {
    particle[2] = 0;
    particle[1] = speed;
    for (int angle = 0; angle < 360; angle += 45) {
        particle[0] = RandomRange(30) + angle;
        SetRingLayer(fighter, particle[0]);
        fighter.Spawn(820, fighter.position.x + Cos(-particle[0]) * 50 + offset * fighter.direction,
                      fighter.position.y + Sin(-particle[0]) * 50 * 0.25f, fighter.direction,
                      fighter.action_data[0], particle, 3);
    }
}

__forceinline void StartStrike(Patchouli& fighter) {
    if (InterruptGroundAttack(fighter, false)) {
        return;
    }
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 3)) {
        fighter.PlayCommonSound(27);
        fighter.preserve_speed = false;
    }
}

__forceinline void ReopenContact(Patchouli& fighter, int delay) {
    if (fighter.collision != AttackObject::kNoContact &&
        ++fighter.action_data[0] >= delay && fighter.collision_limit > 0) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
}

} // namespace patchouli_update
