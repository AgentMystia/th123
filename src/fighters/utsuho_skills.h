#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/utsuho.h"

#include <math.h>

namespace utsuho_update {

using namespace action_update;

__forceinline void TwinOrbs(Utsuho& fighter, bool wide) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    if (EnteredSequence(fighter, 1)) {
        fighter.collision = AttackObject::kHitContact;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            float radius = wide ? 180.0f : 120.0f;
            if (fighter.skill_levels[0] >= 2) {
                radius = wide ? 230.0f : 150.0f;
            }
            if (fighter.skill_levels[0] >= 4) {
                radius = wide ? 280.0f : 180.0f;
            }
            float args[4];
            args[0] = 0;
            args[1] = radius;
            args[2] = wide ? 0.0f : 4.0f;
            if (fighter.skill_levels[0] >= 3) {
                args[2] = wide ? 5.0f : 0.0f;
            }
            args[3] = wide ? 240.0f : 40.0f;
            fighter.Spawn(810, fighter.position.x + radius * fighter.direction,
                          fighter.position.y + 100, fighter.direction, 1, args, 4);
            args[0] = 180;
            args[1] = radius;
            fighter.Spawn(810, fighter.position.x - radius * fighter.direction,
                          fighter.position.y + 100, fighter.direction, 1, args, 4);
            args[2] = 3;
            fighter.Spawn(810, fighter.position.x, fighter.GroundHeight(),
                          fighter.direction, -1, args, 4);
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(20);
        }
        if (EnteredFrame(fighter, 7) && fighter.skill_levels[0] >= 3) {
            float args[] = {0, 0, 6};
            fighter.Spawn(810, fighter.position.x + 7 * fighter.direction,
                          fighter.position.y + 140, fighter.direction, 1, args, 3);
        }
    }
}

__forceinline void BrakeRush(Utsuho& fighter, bool air) {
    if (air) {
        // The air version shrinks the sprite vertically, leaving its fall speed intact.
        fighter.speed.x *= 0.98f;
        fighter.scale.y *= 0.98f;
    } else {
        fighter.speed.x *= 0.95f;
        fighter.speed.y *= 0.95f;
    }
}

__forceinline bool RushLanding(Utsuho& fighter) {
    fighter.skill_index = 4;
    // The two ranges overlap. The game tests for landing throughout the rush.
    if (fighter.sequence >= 2 || fighter.sequence <= 4) {
        fighter.speed.y -= fighter.gravity.y;
        return fighter.IsLanding();
    }
    return false;
}

__forceinline bool BeginAirWallRush(Utsuho& fighter) {
    if (RushLanding(fighter)) {
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.SetAction(Character::kLand);
        return false;
    }
    return true;
}

__forceinline void FinishWallRush(Utsuho& fighter, bool air) {
    if (fighter.sequence == 3 && fighter.frame <= 3) {
        BrakeRush(fighter, air);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            float args[] = {0, 0, 2};
            fighter.Spawn(811, fighter.position.x, fighter.position.y + 120,
                          fighter.direction, 1, args, 3);
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.clamp_horizontal = false;
            fighter.speed.x = 3;
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(26);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        float args[] = {90, 0, 1};
        fighter.Spawn(811, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = -90;
        args[1] = 0;
        args[2] = 1;
        fighter.Spawn(811, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(811, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 4)) {
        fighter.TurnKeepingSpeed();
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void HoldOpponent(Utsuho& fighter) {
    fighter.opponent->position.x = fighter.position.x + fighter.direction *
                                   fighter.attack_frame->effect_x;
    fighter.opponent->position.y = fighter.position.y;
}

__forceinline void ThrowEffect(Utsuho& fighter, short effect) {
    fighter.CreateEffect(effect, fighter.position.x + fighter.direction *
                         fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y,
                         fighter.direction, 1);
}

__forceinline void GroundImpact(Utsuho& fighter) {
    fighter.CreateEffect(58, fighter.position.x + fighter.direction *
                         fighter.attack_frame->effect_x, fighter.position.y,
                         fighter.direction, -1);
}

__forceinline void Throw(Utsuho& fighter) {
    fighter.skill_index = 8;
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (!fighter.sequence) {
        if (fighter.opponent->position.y <= fighter.opponent->GroundHeight()) {
            fighter.collision_limit =
                fighter.opponent->FrameFlags(CharacterFrameData::kStanding) != 0;
        } else {
            fighter.collision_limit = 0;
        }
        if (fighter.collision == AttackObject::kHitContact ||
            fighter.collision == AttackObject::kArmoredHit) {
            fighter.NextSequence();
            fighter.opponent->SetAction(fighter.attack_frame->unknown_a0[2]);
            fighter.opponent->Stop();
            fighter.opponent->clamp_horizontal = false;
            fighter.opponent->clamp_vertical = false;
            fighter.opponent->direction = -fighter.direction;
            return;
        }
    }
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (!fighter.frame) {
            if ((fighter.skill_levels[8] >= 4 && fighter.frame_time >= 4) ||
                (fighter.skill_levels[8] >= 3 && fighter.frame_time >= 6) ||
                (fighter.skill_levels[8] >= 2 && fighter.frame_time >= 8)) {
                fighter.NextFrame();
            }
        }
        if (EnteredFrame(fighter, 1)) {
            float args[] = {0, 0, 0};
            fighter.Spawn(812,
                          fighter.position.x + fighter.direction * fighter.attack_frame->anchor_x,
                          fighter.position.y + fighter.attack_frame->anchor_y,
                          fighter.direction, 1, args, 3);
            fighter.speed.x = 15;
            fighter.PlayCharacterSound(30);
        }
        if (EnteredFrame(fighter, 7)) {
            fighter.speed.x = 0;
            fighter.CreateEffect(58, fighter.position.x, fighter.position.y, fighter.direction, -1);
            fighter.ShakeCamera(4);
            fighter.PlayCommonSound(22);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(199);
        return;
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time) {
            fighter.opponent->SetAction(fighter.attack_frame->unknown_a0[2]);
        }
        if (EnteredFrame(fighter, 3)) {
            GroundImpact(fighter);
            ThrowEffect(fighter, 4);
            fighter.ShakeCamera(8);
            fighter.speed.x = 0;
            fighter.PlayCommonSound(4);
        }
        HoldOpponent(fighter);
    }
    if (fighter.sequence == 2) {
        HoldOpponent(fighter);
        if (fighter.sequence_time >= 30) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time <= 60) {
            if (fighter.sequence_time % 5 == 0) {
                GroundImpact(fighter);
                ThrowEffect(fighter, 3);
                fighter.ShakeCamera(4);
                fighter.PlayCommonSound(3);
                fighter.opponent->SetAction(fighter.attack_frame->unknown_a0[2]);
                float damage = 50;
                if (fighter.weather == Character::kFastRecharge && !fighter.owner->weather_immunity) {
                    damage *= 1.25f;
                }
                damage *= fighter.skill_levels[8] * 0.1f + 1;
                fighter.ApplyDamage(static_cast<int>(damage), 990, 1, true);
            }
            if (fighter.sequence_time % 10 == 0) {
                fighter.PlayCharacterSound(31);
            }
        }
        HoldOpponent(fighter);
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4) {
        if (EnteredFrame(fighter, 2)) {
            ThrowEffect(fighter, 4);
            fighter.ShakeCamera(10);
            fighter.PlayCommonSound(4);
            float damage = 1250;
            if (fighter.weather == Character::kFastRecharge && !fighter.owner->weather_immunity) {
                damage *= 1.25f;
            }
            damage *= fighter.skill_levels[8] * 0.1f + 1;
            fighter.opponent->recovery_delay = 6000;
            fighter.ApplyDamage(static_cast<int>(damage), 800, 1, true);
            fighter.opponent->direction = -fighter.direction;
            fighter.opponent->knockback.x = 24.5f;
            fighter.opponent->knockback.y = 12.5f;
            fighter.opponent->limit = 100;
            fighter.opponent->SetAction(fighter.attack_frame->unknown_a0[2]);
            fighter.PlayCharacterSound(32);
            fighter.ShakeCamera(10);
            fighter.opponent->clamp_horizontal = true;
            fighter.opponent->clamp_vertical = true;
        }
        if (fighter.frame <= 1) {
            HoldOpponent(fighter);
        }
    }
}

__forceinline void SpawnPillar(Utsuho& fighter, bool air) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(40);
    float args[] = {80, 0, 5};
    fighter.Spawn(815, fighter.position.x + 137 * fighter.direction,
                  fighter.position.y + (air ? 146 : 136), fighter.direction, 1, args, 3);
}

__forceinline void BeginPillar(Utsuho& fighter, int button) {
    fighter.skill_index = 1;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.collision = AttackObject::kHitContact;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.collision = AttackObject::kHitContact;
    }
    AdvanceOrIdle(fighter);
}

__forceinline void FinishPillar(Utsuho& fighter, bool air) {
    if (EnteredSequence(fighter, 1)) {
        SpawnPillar(fighter, air);
    }
    if (air && (fighter.sequence == 3 || fighter.sequence == 8) && EnteredFrame(fighter, 4)) {
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, 5)) {
        SpawnPillar(fighter, air);
    }
}

__forceinline void SpawnEruption(Utsuho& fighter, int offset, float* args) {
    fighter.Spawn(816, fighter.position.x + offset * fighter.direction,
                  fighter.GroundHeight(fighter.position.x + offset * fighter.direction),
                  fighter.direction, 1, args, 3);
}

__forceinline void Erupt(Utsuho& fighter, bool distant, bool sound) {
    float args[] = {distant ? -45.0f : 45.0f, 0, distant ? 3.0f : 0.0f};
    SpawnEruption(fighter, distant ? 500 : 125, args);
    args[0] = 0;
    args[2] = 6;
    fighter.Spawn(816, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
    if (sound) {
        fighter.PlayCharacterSound(41);
        fighter.ShakeCamera(5);
    }
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.collision = AttackObject::kHitContact;
}

__forceinline void Eruption(Utsuho& fighter, bool distant) {
    fighter.CheckLedge();
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            float args[] = {0, 0, 9};
            SpawnEruption(fighter, distant ? 500 : 125, args);
            fighter.PlayCharacterSound(41);
            fighter.ShakeCamera(5);
        }
        if (EnteredFrame(fighter, 7)) {
            Erupt(fighter, distant, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 5)) {
        Erupt(fighter, distant, true);
    }
}

__forceinline void SlowApproach(Utsuho& fighter) {
    fighter.speed.x -= 0.5f;
    if (fighter.speed.x < 7) {
        fighter.speed.x = 7;
    }
}

__forceinline void RushBlast(Utsuho& fighter, bool fast) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    if (fighter.sequence == 1) {
        SlowApproach(fighter);
        if (fighter.sequence_time >= 4) {
            if (fabs(fighter.position.x - fighter.opponent->position.x) < 200) {
                if (fighter.position.x > fighter.opponent->position.x && fighter.direction == -1) {
                    fighter.NextSequence();
                    return;
                }
                if (fighter.position.x < fighter.opponent->position.x && fighter.direction == 1) {
                    fighter.NextSequence();
                    return;
                }
            }
            if (fighter.sequence_time >= (fast ? 20 : 12)) {
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 2 && fighter.frame <= 1) {
        SlowApproach(fighter);
    }
    if (fighter.sequence == 3) {
        fighter.speed.x += 0.75f;
        if (fighter.speed.x > -2) {
            fighter.NextSequence();
            return;
        }
        if (!fast && fighter.sequence_time == 8) {
            fighter.collision = AttackObject::kHitContact;
        }
    }
    if (fighter.sequence == 4) {
        fighter.speed.x += 0.4f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 1)) {
        fighter.PlayCharacterSound(42);
        fighter.speed.x = fast ? 20.0f : 15.0f;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
    if (EnteredSequence(fighter, 1)) {
        float args[] = {0, 0, 0};
        fighter.Spawn(817, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        float args[] = {0, 15, 4};
        if (fighter.skill_levels[9] >= 3) {
            args[2] = 5;
        }
        if (fighter.skill_levels[9] >= 4) {
            args[2] = 6;
        }
        fighter.Spawn(817, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(43);
        if (fast) {
            fighter.collision = AttackObject::kHitContact;
        }
        fighter.speed.x = -15;
    }
}

__forceinline void OverheadOrb(Utsuho& fighter, int button, bool air, bool alternate) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.skill_index = alternate ? 6 : 2;
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 0) && !fighter.sequence_time) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            fighter.collision = AttackObject::kHitContact;
            float args[] = {0, 0, 0};
            fighter.Spawn(alternate ? 821 : 820, fighter.position.x + 38 * fighter.direction,
                          fighter.position.y + 294, fighter.direction, 1, args, 3);
            fighter.PlayCharacterSound(50);
        }
        if (fighter.sequence_time >= (alternate ? 4 : 20) &&
            (!fighter.charging || fighter.sequence_time >= (air ? 180 : 150))) {
            if (!alternate) {
                fighter.PlayCharacterSound(51);
            }
            fighter.NextSequence();
            return;
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 7)) {
        fighter.gravity.y = 0.5f;
    }
    if (alternate && fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(52);
    }
}

__forceinline void AirEruption(Utsuho& fighter) {
    if (fighter.sequence <= 1 && !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrFall(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 8) && fighter.charging == 1) {
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = AttackObject::kHitContact;
            fighter.PlayCharacterSound(7);
            fighter.speed.x = -4;
            fighter.speed.y = 8;
            fighter.gravity.y = 0.5f;
            fighter.Spawn(816, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 62, fighter.direction, 1, 0, 0);
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(50);
        }
    }
}

__forceinline void SpawnSatellite(Utsuho& fighter, float* args,
                                   float radius, float speed, float angle) {
    args[0] = radius;
    args[1] = speed;
    args[3] = angle;
    fighter.Spawn(822, fighter.position.x + 55 * fighter.direction,
                  fighter.position.y + 176, fighter.direction, 1, args, 4);
}

__forceinline void Satellites(Utsuho& fighter, bool air, bool wide) {
    // Only action 553 switches the slot to 11. Its timer still reads level 10.
    fighter.skill_index = air && wide ? 11 : 10;
    if (fighter.sequence <= 1 && !fighter.input.buttons[wide ? 2 : 1]) {
        fighter.charging = 0;
    }
    fighter.action_data[0] = (7 - fighter.skill_levels[10]) * 20;
    if (fighter.sequence == 1) {
        if ((fighter.sequence_time >= 12 && !fighter.charging) ||
            fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.collision = AttackObject::kHitContact;
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(63);
        float args[4];
        args[2] = 1;
        SpawnSatellite(fighter, args, 2, 1.5f, wide ? -10 : 0);
        SpawnSatellite(fighter, args, 2, -1.5f, wide ? 10 : 0);
        SpawnSatellite(fighter, args, 1, 3, wide ? -45 : -15);
        SpawnSatellite(fighter, args, 1, -3, wide ? 45 : 15);
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 11)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SetThrustAngle(Utsuho& fighter, int id) {
    if (id == 561) {
        fighter.action_values[4] = -170 - fighter.action_values[0];
    } else if (id == 563) {
        fighter.action_values[4] = fighter.action_values[0] - 170;
    } else {
        fighter.action_values[4] = fighter.action_values[0] - 10;
    }
}

__forceinline void JetFlight(Utsuho& fighter, int id) {
    const bool air = id >= 562;
    const float drag = air ? 0.9f : 0.85f;
    fighter.skill_index = 3;
    if (!fighter.input.buttons[(id == 560 || id == 562) ? 1 : 2]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1) {
        if (!fighter.action_data[0]) {
            fighter.action_values[0] *= 0.93f;
            fighter.action_values[2] *= drag;
            if (fighter.action_values[2] <= 4) {
                fighter.action_data[0] = 1;
            }
            SetThrustAngle(fighter, id);
            fighter.SetVelocity(fighter.action_values[4], fighter.action_values[1] + fighter.action_values[2]);
        }
        // The change of phase updates the two speed components again this tick.
        if (fighter.action_data[0] == 1) {
            fighter.action_values[0] *= 0.95f;
            fighter.action_values[1] += 0.75f;
            fighter.action_values[2] *= drag;
            if (fighter.action_values[1] >= 15) {
                fighter.action_values[1] = 15;
            }
            if (fighter.action_values[2] <= 0.05f) {
                fighter.action_data[0] = 1;
            }
            SetThrustAngle(fighter, id);
            fighter.SetVelocity(fighter.action_values[4], fighter.action_values[2] + fighter.action_values[1]);
        }
    }
    if (fighter.sequence == 2) {
        fighter.action_values[3] -= 0.2f;
        fighter.action_values[1] *= 0.98f;
        if (fighter.action_values[1] < 3) {
            fighter.action_values[1] = 3;
        }
        SetThrustAngle(fighter, id);
        fighter.SetVelocity(fighter.action_values[4], fighter.action_values[1]);
        fighter.speed.y = fighter.action_values[3] + fighter.speed.y;
    }
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetAction(Character::kLand);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.skill_levels[3] >= 1 && (!air || fighter.frame <= 3)) {
        fighter.Advance();
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        if (id == 560) {
            fighter.PlayCharacterSound(60);
            fighter.GainCardGauge(50);
        } else {
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(60);
        }
        float args[] = {0, 0, 0};
        fighter.Spawn(825, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, args, 3);
        args[0] = 180;
        fighter.Spawn(825, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, args, 3);
        fighter.action_values[0] = id == 562 ? 70.0f : -70.0f;
        fighter.action_values[1] = 2;
        fighter.action_values[2] = air ? 15.0f : 20.0f;
        fighter.collision = AttackObject::kHitContact;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.TurnKeepingSpeed();
    }
    if (fighter.sequence == 1) {
        if ((fighter.sequence_time >= 40 && !fighter.charging) || fighter.sequence_time >= 80) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 16) {
        fighter.NextSequence();
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void Burst(Utsuho& fighter, bool air, bool multiple) {
    fighter.skill_index = 7;
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            float args[] = {0, 0, 3};
            fighter.Spawn(826, fighter.position.x, fighter.position.y + 125,
                          fighter.direction, -1, args, 3);
        }
        if (!multiple) {
            if (EnteredFrame(fighter, 4) && fighter.skill_levels[7] >= 4) {
                fighter.SetFrame(7);
            }
            if (EnteredFrame(fighter, 5) && fighter.skill_levels[7] >= 3) {
                fighter.SetFrame(7);
            }
            if (EnteredFrame(fighter, 6) && fighter.skill_levels[7] >= 2) {
                fighter.SetFrame(7);
            }
        }
        if (EnteredFrame(fighter, multiple ? 14 : 8)) {
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(62);
            fighter.collision = AttackObject::kHitContact;
            fighter.SpendSpirit(200, 120);
            float args[] = {0, 0, 0};
            fighter.Spawn(826, fighter.position.x, fighter.position.y + 125,
                          fighter.direction, 1, args, 3);
            if (multiple) {
                if (fighter.skill_levels[7] <= 3) {
                    args[1] = 180;
                    fighter.Spawn(826, fighter.position.x, fighter.position.y + 125,
                                  fighter.direction, 1, args, 3);
                } else {
                    args[1] = 120;
                    fighter.Spawn(826, fighter.position.x, fighter.position.y + 125,
                                  fighter.direction, 1, args, 3);
                    args[1] = 240;
                    fighter.Spawn(826, fighter.position.x, fighter.position.y + 125,
                                  fighter.direction, 1, args, 3);
                }
            }
            for (int i = 0; i < 10; ++i) {
                args[0] = RandomRange(360);
                args[1] = RandomRange(12) + 6.0f;
                args[2] = 2;
                fighter.Spawn(826,
                              fighter.position.x + Cos(-args[0]) * (args[1] * 2) * fighter.direction,
                              fighter.position.y + Sin(-args[0]) * args[1] + 125,
                              fighter.direction, 1, args, 3);
            }
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.25f;
    }
}

__forceinline void SpawnOrb(Utsuho& fighter, float speed, float pose) {
    float args[] = {0, speed, pose};
    fighter.Spawn(827, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, 1, args, 3);
}

__forceinline void BeginOrb(Utsuho& fighter) {
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    fighter.skill_index = 11;
}

__forceinline void LaunchOrb(Utsuho& fighter, short delay) {
    fighter.PlayCharacterSound(65);
    fighter.SpendSpirit(200, delay);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(30);
    SpawnOrb(fighter, 0, 0);
}

__forceinline void GroundWave(Utsuho& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        float args[3];
        fighter.action_data[2] = RandomU32() % 35;
        args[0] = -20 - fighter.action_data[2];
        args[1] = static_cast<short>(RandomU32() % 5 + 10);
        args[2] = 0;
        fighter.Spawn(807, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, args, 3);
        args[0] = RandomU32() % 360;
        args[1] = 0;
        args[2] = 1;
        fighter.Spawn(801, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, args, 3);
        if (fighter.action_data[0] == 1) {
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 120);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 5)) {
        fighter.action_data[0] = 1;
    }
}

} // namespace utsuho_update
