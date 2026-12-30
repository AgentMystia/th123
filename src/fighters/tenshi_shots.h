#pragma once

#include "core/math.h"
#include "fighters/action_update.h"
#include "fighters/tenshi.h"
#include "fighters/tenshi_spells.h"

namespace tenshi_update {

using namespace action_update;

__forceinline void PayShot(Tenshi& fighter, int delay = 45) {
    fighter.SpendSpirit(200, delay);
    fighter.GainCardGauge(30);
}

__forceinline void AimShot(Tenshi& fighter, float min_angle, float max_angle) {
    fighter.action_values[2] = -Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < min_angle) {
        fighter.action_values[2] = min_angle;
    }
    if (fighter.action_values[2] > max_angle) {
        fighter.action_values[2] = max_angle;
    }
}

__forceinline void SpawnAimedShot(Tenshi& fighter, int offset_x, float offset_y,
                                  float speed, float type, float extra) {
    float args[4] = {fighter.action_values[2], speed, type, extra};
    fighter.Spawn(800, fighter.position.x + offset_x * fighter.direction,
                  fighter.position.y + offset_y, fighter.direction, 1, args, 4);
}

__forceinline void SpawnAimedShot3(Tenshi& fighter, int offset_x, float offset_y,
                                   float speed, float type) {
    float args[3] = {fighter.action_values[2], speed, type};
    fighter.Spawn(800, fighter.position.x + offset_x * fighter.direction,
                  fighter.position.y + offset_y, fighter.direction, 1, args, 3);
}

__forceinline void ChargeEffectAtAnchor(Tenshi& fighter) {
    fighter.NextSequence();
    fighter.CreateEffect(62,
                         fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y,
                         fighter.direction, 1);
}

__forceinline void LightShot(Tenshi& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        AimShot(fighter, -30, 30);
        fighter.action_data[0] = 1;
        SpawnAimedShot3(fighter, 50, 110, 15, 6);
        fighter.GainCardGauge(30);
        fighter.collision = 1;
        fighter.PlayCharacterSound(0);
        fighter.SpendSpirit(200, 45);
    }
}

__forceinline void HeavyShot(Tenshi& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3) && fighter.charging) {
            ChargeEffectAtAnchor(fighter);
            return;
        }
        if (EnteredFrame(fighter, 6)) {
            AimShot(fighter, -20, 20);
            fighter.action_data[0] = 1;
            SpawnAimedShot(fighter, 50, 110, 17.5f, 4, 0);
            fighter.GainCardGauge(30);
            fighter.collision = 1;
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 45);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 4)) {
        AimShot(fighter, -20, 20);
        fighter.action_data[0] = 1;
        SpawnAimedShot(fighter, 50, 110, 17.5f, 4, 1);
        fighter.GainCardGauge(30);
        fighter.collision = 1;
        fighter.PlayCharacterSound(0);
        fighter.SpendSpirit(200, 45);
    }
}

__forceinline void StrongShot(Tenshi& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (EnteredFrame(fighter, 3)) {
        fighter.collision = 1;
        AimShot(fighter, -70, -45);
        fighter.action_data[0] = 1;
        SpawnAimedShot(fighter, 70, 50, 17.5f, 4, 0);
        fighter.collision = 1;
        fighter.PlayCharacterSound(0);
        PayShot(fighter);
    }
}

__forceinline void AirShotFrames(Tenshi& fighter, bool heavy, float min_angle, float max_angle,
                                 float speed, float type) {
    if (!fighter.sequence) {
        if (heavy && EnteredFrame(fighter, 3) && fighter.charging) {
            ChargeEffectAtAnchor(fighter);
            return;
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = 1;
            AimShot(fighter, min_angle, max_angle);
            if (heavy) {
                SpawnAimedShot(fighter, 70, 115, speed, type, 0);
            } else {
                SpawnAimedShot3(fighter, 70, 115, speed, type);
            }
            fighter.PlayCharacterSound(0);
            PayShot(fighter);
        }
        if (EnteredFrame(fighter, heavy ? 15 : 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (heavy && fighter.sequence == 1) {
        if (EnteredFrame(fighter, 4)) {
            fighter.collision = 1;
            AimShot(fighter, min_angle, max_angle);
            SpawnAimedShot(fighter, 70, 115, speed, type, 1);
            fighter.PlayCharacterSound(0);
            PayShot(fighter);
        }
        if (EnteredFrame(fighter, 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void DrillShot(Tenshi& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence == 3) {
        fighter.speed.x -= 0.5f;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (fighter.sequence_time % 14 == 0) {
            fighter.PlayCommonSound(28);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if ((fighter.sequence == 1 || fighter.sequence == 2) &&
        (fighter.frame == 0 || fighter.frame == 4) && !fighter.frame_time) {
        fighter.collision = 0;
    }
}

__forceinline void AirDrillFall(Tenshi& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.SetAction(Character::kLand);
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        return;
    }
    AdvanceOrFall(fighter);
}

__forceinline void GroundLaserShot(Tenshi& fighter, bool strong) {
    fighter.CheckLedge();
    if (fighter.sequence == 1 && fighter.sequence_time >= 16) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 12) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float args[3] = {-10, 20, 4};
        fighter.Spawn(801, fighter.position.x + 70 * fighter.direction,
                      fighter.position.y + 115, fighter.direction, 1, args, 3);
        PaySkill(fighter, 60);
    }
    (void)strong;
}

__forceinline void AirLaserShot(Tenshi& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 16) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 12) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(4);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float args[3] = {-10, 20, 4};
        fighter.Spawn(801, fighter.position.x + 70 * fighter.direction,
                      fighter.position.y + 115, fighter.direction, 1, args, 3);
        PaySkill(fighter, 60);
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SpawnSwordRing(Tenshi& fighter, float height) {
    fighter.collision = 1;
    float args[4];
    for (float i = 0; i < 10; ++i) {
        args[3] = i * 36 + 18;
        args[0] = args[3] + 90;
        args[1] = 15;
        args[2] = 0;
        fighter.Spawn(801, fighter.position.x + Cos(-args[3]) * 80 * fighter.direction,
                      fighter.position.y + Sin(-args[3]) * 80 + height,
                      fighter.direction, 1, args, 3);
        args[2] = 2;
        fighter.Spawn(801, fighter.position.x + Cos(-args[3]) * 80 * fighter.direction,
                      fighter.position.y + Sin(-args[3]) * 80 + height,
                      fighter.direction, 1, args, 3);
    }
    fighter.owner->PlayCharacterSound(1);
    PaySkill(fighter, 60);
}

__forceinline void GroundSwordRing(Tenshi& fighter) {
    fighter.CheckLedge();
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        SpawnSwordRing(fighter, 100);
    }
}

__forceinline void AirSwordRing(Tenshi& fighter) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.sequence < 1 && fighter.IsLanding()) {
        fighter.SetSequence(1);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            SpawnSwordRing(fighter, 120);
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void ChargeDashEnd(Tenshi& fighter) {
    fighter.CheckLedge();
    if (fighter.frame >= 5) {
        fighter.speed.x -= 0.4f;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 4)) {
        fighter.PlayCommonSound(29);
        fighter.preserve_speed = false;
    }
}

} // namespace tenshi_update
