#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/suwako_shots.h"

namespace suwako_update {

using namespace action_update;

__forceinline void RingOfWater(Suwako& fighter, bool airborne) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    if (!airborne) {
        fighter.speed.y = 15;
        fighter.speed.x = 0;
    }
    fighter.collision = AttackObject::kHitContact;
    fighter.PlayCharacterSound(20);
    float params[3];
    params[0] = 0;
    params[1] = 1;
    if (fighter.skill_levels[0] >= 1) {
        params[1] = 1.25f;
    }
    if (fighter.skill_levels[0] >= 3) {
        params[1] = 1.5f;
    }
    if (fighter.skill_levels[0] >= 4) {
        params[1] = 2;
    }
    params[2] = airborne ? 3.0f : 0.0f;
    fighter.Spawn(810, fighter.position.x, fighter.position.y, fighter.direction, 1, params, 3);
}

__forceinline bool LandSkill(Suwako& fighter, short landing) {
    if (fighter.sequence == landing) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(landing);
            return true;
        }
    }
    return false;
}

__forceinline void HeavyAirRing(Suwako& fighter) {
    if (fighter.input.buttons[2] <= 0) {
        fighter.charging = 0;
    }
    // Even on touchdown these two actions advance the landing animation.
    LandSkill(fighter, 5);
    fighter.skill_index = 0;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        RingOfWater(fighter, true);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1) {
        ++fighter.action_data[0];
        if ((fighter.sequence_time >= 5 && !fighter.charging) || fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 3)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void Skill104(Suwako& fighter, float variant, bool crouching) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    if (fighter.Advance()) {
        fighter.SetAction(crouching ? Character::kCrouching : Character::kIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 7)) {
        fighter.PlayCharacterSound(21);
        fighter.GainCardGauge(50);
        float params[3] = {variant, 10, 1};
        ShotAtAnchor(fighter, 811, params, 3);
        fighter.SpendSpirit(200, 120);
    }
}

__forceinline void SprayPair(Suwako& fighter, bool heavy) {
    fighter.PlayCharacterSound(23);
    float params[3];
    if (heavy) {
        params[0] = fighter.action_values[0] * 0.5f + (static_cast<float>(RandomRange(10)) * 0.1f + 12);
        params[1] = static_cast<float>(RandomRange(30)) * 0.1f + 27.5f;
    } else {
        params[0] = fighter.action_values[0] * 0.4f + (static_cast<float>(RandomRange(10)) * 0.1f + 6);
        params[1] = static_cast<float>(RandomRange(30)) * 0.1f + 22.5f;
    }
    params[2] = 5;
    if (fighter.skill_levels[8] >= 2) {
        params[2] = 0;
    }
    if (fighter.skill_levels[8] >= 4) {
        params[2] = 7;
    }
    ShotAtAnchor(fighter, 812, params, 3);
    params[0] = static_cast<float>(RandomRange(160));
    params[0] = -10 - params[0];
    params[1] = static_cast<float>(RandomRange(30)) * 0.1f + 3;
    params[2] = 1;
    ShotAtAnchor(fighter, 812, params, 3);
    --fighter.action_data[1];
    fighter.action_values[0] += 0.5f;
}

__forceinline void Spray(Suwako& fighter, bool heavy, bool crouching) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    if (!fighter.input.buttons[heavy ? 2 : 1]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % 3 == 0 && fighter.action_data[1] > 0) {
            SprayPair(fighter, heavy);
        }
        if ((!fighter.charging && fighter.sequence_time >= 12) || fighter.action_data[1] <= 0) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(crouching ? Character::kCrouching : Character::kIdle);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        fighter.action_data[1] = crouching ? 21 : 27;
    }
}

// VC8 compares the four-frame version against the existing one in BL.
// The longer version tests the same signed counter against zero.
__forceinline void RepeatSkillHit(Suwako& fighter, int interval) {
    if (fighter.collision != AttackObject::kNoContact &&
        (interval == 8 ? fighter.collision_limit > 0 : fighter.collision_limit >= 1)) {
        if (++fighter.action_data[0] >= interval) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
}

__forceinline void StartColumn(Suwako& fighter) {
    fighter.PlayCharacterSound(30);
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    float params[3] = {0, 0, 3};
    if (fighter.skill_levels[1] >= 1) {
        params[2] = 6;
    }
    if (fighter.skill_levels[1] >= 3) {
        params[2] = 9;
    }
    fighter.Spawn(815, fighter.position.x, fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, 1, params, 3);
}

__forceinline void StartCurse(Suwako& fighter) {
    fighter.PlayCharacterSound(50);
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 120);
    fighter.collision = AttackObject::kHitContact;
}

__forceinline void SelectCurse(Suwako& fighter, float* params, bool diagonal = false) {
    params[2] = 8;
    if (diagonal) {
        params[3] = 0;
    }
    if (fighter.skill_levels[3] >= 1) {
        params[2] = 0;
    }
    if (fighter.skill_levels[3] >= 3) {
        params[2] = 9;
    }
}

__forceinline void CurseShot(Suwako& fighter, bool heavy, bool crouching, bool diagonal) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    if (fighter.input.buttons[heavy ? 2 : 1] <= 0) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(crouching ? Character::kCrouching : Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(crouching ? Character::kCrouching : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            ChargeFlash(fighter);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            StartCurse(fighter);
            float params[4];
            params[0] = diagonal ? -45.0f : 0.0f;
            params[1] = 0;
            SelectCurse(fighter, params, diagonal);
            if (!diagonal) {
                params[3] = 0;
            }
            ShotAtAnchor(fighter, 825, params, 4);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        StartCurse(fighter);
        float params[4];
        params[0] = diagonal ? -45.0f : 0.0f;
        params[1] = 0;
        SelectCurse(fighter, params);
        params[3] = 1;
        ShotAtAnchor(fighter, 825, params, 4);
        params[0] = diagonal ? -135.0f : 180.0f;
        params[1] = 0;
        SelectCurse(fighter, params);
        ShotAtAnchor(fighter, 825, params, 4);
    }
}

__forceinline void LaunchCurse(Suwako& fighter, float* params, bool charged) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    params[0] = 0;
    params[1] = fighter.skill_levels[7] * 0.25f + (charged ? 1.25f : 0.75f);
    params[2] = 0;
    ShotAtAnchor(fighter, 826, params, 3);
}

__forceinline void ChargeCurse(Suwako& fighter, int button) {
    fighter.CheckLedge();
    fighter.skill_index = 7;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            ChargeFlash(fighter);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 8)) {
            float params[3];
            LaunchCurse(fighter, params, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 5)) {
        float params[3];
        LaunchCurse(fighter, params, true);
    }
}

__forceinline void JumpCurse(Suwako& fighter, float x, float y) {
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float params[3];
        LaunchCurse(fighter, params, false);
        fighter.PlayCharacterSound(8);
        fighter.ShakeCamera(8);
        for (float i = 0; i < 10; ++i) {
            params[0] = i * 36 + static_cast<float>(RandomRange(20));
            params[1] = static_cast<float>(RandomRange(5));
            params[1] += 15;
            params[2] = 4;
            fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction,
                          1 - 2 * (Sin(params[0]) >= 0), params, 3);
        }
        fighter.speed.x = x;
        fighter.speed.y = y;
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void OrbFan(Suwako& fighter, float* params, float offset, bool airborne) {
    fighter.Spawn(827, fighter.position.x + 44 * fighter.direction, fighter.position.y + 85,
                  fighter.direction, 1, params, 3);
    const int x = airborne ? 48 : 44;
    const int y = airborne ? 104 : 85;
    for (float i = 0; i < 3; ++i) {
        params[1] = i * 5 + offset;
        params[2] = fighter.skill_levels[11] <= 3 ? 0.0f : 6.0f;
        fighter.Spawn(827, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                      fighter.direction, 1, params, 3);
    }
    for (float i = 0; i < 3; ++i) {
        params[1] = -i * 5 - offset;
        params[2] = fighter.skill_levels[11] <= 3 ? 0.0f : 6.0f;
        fighter.Spawn(827, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                      fighter.direction, 1, params, 3);
    }
}

__forceinline void BonusOrbs(Suwako& fighter, bool airborne, bool heavy) {
    if (!airborne || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 11;
    if (airborne) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 5) {
            fighter.SetSequence(5);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence < 2 && !fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(34);
        fighter.SpendSpirit(200, 60);
        float params[3] = {heavy ? 45.0f : 30.0f, 0, 4};
        // Both animation variants emit the same fan in this version.
        if (fighter.action_data[4] == 1) {
            OrbFan(fighter, params, heavy ? 20 : 10, airborne);
        } else {
            OrbFan(fighter, params, heavy ? 20 : 10, airborne);
        }
    }
    AdvanceOrIdle(fighter);
    if (airborne && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 2) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 3 && fighter.sequence_time > (heavy ? 20 : 10)) {
        fighter.NextSequence();
    }
    if (airborne && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.6f;
    }
}

__forceinline void Skill599(Suwako& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        fighter.action_data[2] = static_cast<short>(RandomU32() % 35);
        float params[3];
        params[0] = -20 - fighter.action_data[2];
        params[1] = static_cast<short>(RandomU32() % 5 + 10);
        params[2] = 0;
        fighter.Spawn(807, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, params, 3);
        params[0] = static_cast<float>(RandomU32() % 360);
        params[1] = 0;
        params[2] = 1.0f;
        fighter.Spawn(801, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, params, 3);
        if (fighter.action_data[0] == 1) {
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 120);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (!fighter.frame_time && fighter.frame == 5) {
        fighter.action_data[0] = 1;
    }
}

} // namespace suwako_update
