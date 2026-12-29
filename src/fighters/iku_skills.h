#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/iku.h"
#include "fighters/iku_shots.h"
#include "fighters/input_actions.h"

namespace iku_update {

using namespace action_update;

__forceinline void SleeveRush(Iku& fighter, float speed, short wait) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    if (fighter.sequence == 0 && fighter.frame >= 8) {
        fighter.speed.x -= 0.75f;
        if (fighter.frame <= 11) {
            if (fighter.speed.x < 1) {
                fighter.speed.x = 1;
            }
        } else if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
        if (fighter.collision != AttackObject::kNoContact) {
            ++fighter.action_data[0];
            if (fighter.collision_limit > 0 && fighter.action_data[0] >= 5) {
                fighter.action_data[0] = 0;
                fighter.collision = AttackObject::kNoContact;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 7) && fighter.skill_levels[0] >= 1) {
            fighter.NextFrame();
        }
        if (EnteredFrame(fighter, 9)) {
            fighter.Spawn(810, fighter.position.x + 130 * fighter.direction,
                          fighter.position.y + 125, fighter.direction, 1, 0, 0);
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            fighter.speed.x = speed;
            fighter.PlayCharacterSound(10);
        }
        if (fighter.frame == 13 && fighter.skill_levels[0] >= 3 && fighter.frame_time >= wait) {
            fighter.NextFrame();
        }
    }
}

__forceinline void SpawnOrb(Iku& fighter, int height, float pose) {
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = pose;
    fighter.Spawn(815, fighter.position.x + 150 * fighter.direction, fighter.position.y + height,
                  fighter.direction, 1, shot, 3);
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 120);
    DrawSparks(fighter, shot, 55, 20);
    fighter.PlayCharacterSound(19);
}

__forceinline void OrbShot(Iku& fighter, int button, int height, float pose) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 7) && fighter.charging == 1) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - 41 * fighter.direction,
                                 fighter.position.y + 192, fighter.direction, 1);
            return;
        }
        if (EnteredFrame(fighter, 10)) {
            SpawnOrb(fighter, height, pose);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 4)) {
        SpawnOrb(fighter, height, button == 1 ? 1 : 4);
    }
}

__forceinline void LightningDash(Iku& fighter, bool back) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    if (fighter.sequence == 2) {
        if (back) {
            fighter.speed.x += 0.75f;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        } else {
            BrakeForward(fighter, 0.75f);
        }
        // Both variants accept a new 236 command during recovery.
        if (fighter.spirit >= 200 && fighter.skill_levels[8] >= 2) {
            if ((fighter.skill_commands & fighter_input::k236C) && fighter.skill_levels[8] >= 1 &&
                (fighter.action == 510 || fighter.action == 511)) {
                fighter.SetAction(511);
                return;
            }
            if ((fighter.skill_commands & fighter_input::k236B) && fighter.skill_levels[8] >= 1 &&
                (fighter.action == 510 || fighter.action == 511)) {
                fighter.SetAction(510);
                return;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(20);
        if (fighter.skill_levels[8] >= 4) {
            fighter.SpendSpirit(200, 45);
        } else if (fighter.skill_levels[8] >= 3) {
            fighter.SpendSpirit(200, 60);
        } else {
            fighter.SpendSpirit(200, 120);
        }
        fighter.speed.x = back ? -20 : 20;
        fighter.PlayCharacterSound(24);
        float spark[3];
        spark[0] = 0;
        spark[1] = 0;
        spark[2] = 0;
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, spark, 3);
        DrawSparks(fighter, spark, 55, 25);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(17);
        fighter.speed.x = back ? -10 : 10;
    }
}

__forceinline void Discharge(Iku& fighter, float pose) {
    if (EnteredFrame(fighter, 3)) {
        fighter.SpendSpirit(200, 120);
    }
    if (EnteredFrame(fighter, 10)) {
        float spark[3];
        DrawSparks(fighter, spark, 55, 25);
        spark[0] = 0;
        spark[1] = 0;
        spark[2] = pose;
        fighter.GainCardGauge(50);
        fighter.Spawn(811, fighter.position.x, fighter.position.y, fighter.direction, -1, spark, 3);
        fighter.PlayCharacterSound(11);
    }
}

__forceinline void LightningPillar(Iku& fighter, bool fast) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    if (fast && fighter.frame == 5 && fighter.unknown_49d) {
        fighter.NextFrame();
        return;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        Discharge(fighter, 1);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 1) {
        Discharge(fighter, 2);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 2) {
        Discharge(fighter, 3);
    }
}

__forceinline bool LandAirSkill(Iku& fighter) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.NextSequence();
            return true;
        }
    }
    return false;
}

__forceinline void ElectricWave(Iku& fighter, ShotHeight stance, float pose) {
    if (stance == kAirShot) {
        if (LandAirSkill(fighter)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (stance == kAirShot && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 4)) {
            float shot[3];
            shot[0] = 0;
            shot[1] = 10;
            shot[2] = pose;
            fighter.Spawn(816, fighter.position.x + 90 * fighter.direction,
                          fighter.position.y + 105, fighter.direction, 1, shot, 3);
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            fighter.PlayCharacterSound(16);
            fighter.collision = AttackObject::kHitContact;
        }
        if (stance == kAirShot && EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void AlignOpponent(Iku& fighter) {
    fighter.opponent->direction = -fighter.direction;
    fighter.opponent->position.x = fighter.position.x +
                                   fighter.direction * fighter.attack_frame->effect_x;
    fighter.opponent->position.y = fighter.position.y - fighter.attack_frame->effect_y;
}

__forceinline void PinOpponent(Iku& fighter) {
    fighter.opponent->SetAction(fighter.attack_frame->unknown_a0[2]);
    AlignOpponent(fighter);
}

__forceinline void CaptureOpponent(Iku& fighter, bool reset) {
    fighter.opponent->clamp_horizontal = false;
    if (reset) {
        fighter.SetSequence(1);
    } else {
        fighter.NextSequence();
    }
    fighter.opponent->Stop();
    PinOpponent(fighter);
    float arc[3];
    arc[0] = 0;
    arc[1] = 0;
    arc[2] = 3;
    fighter.Spawn(821, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y - 75, fighter.direction, 1,
                  arc, 3);
}

__forceinline int CaptureDamage(const Iku& fighter, int base) {
    float damage = ((fighter.skill_levels[9] >= 4) * 0.2f + 1) * base *
                   ((fighter.weather == Character::kFastRecharge) * 0.25f + 1);
    return static_cast<int>(damage);
}

__forceinline void ShockOpponent(Iku& fighter) {
    fighter.PlayCommonSound(3);
    fighter.ApplyDamage(CaptureDamage(fighter, 100), 990, 1, true);
    fighter.CreateEffect(2,
        fighter.position.x + fighter.direction * fighter.attack_frame->effect_x +
            100 - RandomRange(200),
        fighter.position.y - fighter.attack_frame->effect_y + 50 - RandomRange(150),
        fighter.direction, 1);
    float arc[3];
    arc[0] = 0;
    arc[1] = 0;
    arc[2] = 0;
    fighter.Spawn(821,
        fighter.position.x + fighter.direction * fighter.attack_frame->effect_x +
            100 - RandomRange(200),
        fighter.position.y - fighter.attack_frame->effect_y + 50 - RandomRange(150),
        fighter.direction, 1, arc, 3);
}

__forceinline void ThrowOpponent(Iku& fighter, int base) {
    fighter.PlayCommonSound(29);
    fighter.opponent->knockback.x = 24;
    fighter.opponent->knockback.y = -24;
    fighter.opponent->recovery_delay = 6000;
    fighter.opponent->limit = 100;
    fighter.opponent->SetAction(73);
    AlignOpponent(fighter);
    fighter.ApplyDamage(CaptureDamage(fighter, base), 850, 1, true);
    for (int angle = 0; angle < 360; angle += 30) {
        float spark[3];
        spark[0] = angle + 30.0f + RandomRange(30);
        spark[1] = 25;
        spark[2] = 2;
        fighter.Spawn(815, fighter.position.x + 55 * fighter.direction, fighter.position.y,
                      fighter.direction, 1 - 2 * (Sin(-spark[0]) >= 0), spark, 3);
    }
    fighter.opponent->clamp_horizontal = true;
}

// The two commands enter the capture differently from sequence 4. The
// first advances to 5 and the second restarts at 1.
__forceinline void ElectricThrow(Iku& fighter, bool reset) {
    if (fighter.sequence == 0) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 9;
    if (fighter.sequence == 0 && fighter.collision == AttackObject::kHitContact) {
        CaptureOpponent(fighter, reset);
        return;
    }
    if (fighter.sequence == 4) {
        if (fighter.collision == AttackObject::kHitContact) {
            CaptureOpponent(fighter, reset);
            return;
        }
        if (fighter.frame >= 4 && fighter.action_data[1] <= 6) {
            float arc[3];
            arc[0] = 0;
            arc[1] = 0;
            arc[2] = 5;
            float x = fighter.position.x + fighter.action_data[1] * 40.0f * fighter.direction +
                      RandomRange(30);
            float y = fighter.position.y + 125 + fighter.action_data[1] * 25.0f + RandomRange(75);
            fighter.Spawn(821, x, y, fighter.direction, 1, arc, 3);
            ++fighter.action_data[1];
        }
    }
    AdvanceOrIdle(fighter);
    if ((fighter.sequence == 0 || fighter.sequence == 4) && EnteredFrame(fighter, 5)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(16);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 2) {
        PinOpponent(fighter);
        if (fighter.sequence_time % 5 == 0 && fighter.sequence_time <= 80 &&
            fighter.sequence_time >= 30) {
            ShockOpponent(fighter);
        }
        if (fighter.sequence_time >= 100) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.frame == 0) {
            PinOpponent(fighter);
        }
        if (EnteredFrame(fighter, 1)) {
            ThrowOpponent(fighter, reset ? 600 : 900);
        }
    }
}

__forceinline void DropLightning(Iku& fighter, bool spell = false) {
    const short object = spell ? 852 : 812;
    if (EnteredFrame(fighter, 8)) {
        if (!spell) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
        }
        float bolt[3];
        bolt[0] = 0;
        bolt[1] = 0;
        bolt[2] = 1;
        fighter.Spawn(object, fighter.position.x, fighter.position.y + 320 + 1000,
                      fighter.direction, 1, bolt, 3);
    }
    if (EnteredFrame(fighter, 12)) {
        fighter.collision = AttackObject::kHitContact;
        float bolt[3];
        bolt[0] = 0;
        bolt[1] = 0;
        bolt[2] = 2;
        fighter.Spawn(object, fighter.position.x,
                      spell ? fighter.position.y : fighter.position.y + 320, fighter.direction, 1,
                      bolt, 3);
        bolt[2] = 3;
        fighter.Spawn(object, fighter.position.x,
                      spell ? fighter.position.y : fighter.position.y + 320, -fighter.direction, 1,
                      bolt, 3);
        fighter.PlayCharacterSound(spell ? 12 : 13);
        fighter.action_values[0] = static_cast<float>(RandomRange(360));
        for (int angle = 0; angle < 360; angle += 45) {
            bolt[0] = angle + 22.5f + fighter.action_values[0];
            bolt[1] = spell ? 40 : 30;
            bolt[2] = 4;
            if (bolt[0] >= 0 && bolt[0] <= 180) {
                fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction, 1,
                              bolt, 3);
            } else {
                fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction, -1,
                              bolt, 3);
            }
        }
    }
}

__forceinline void Thunderbolt(Iku& fighter, bool guarded) {
    fighter.CheckLedge();
    fighter.skill_index = 2;
    if (!fighter.input.buttons[guarded ? 2 : 1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (guarded) {
            if (fighter.frame >= 2 && fighter.frame <= 13 && fighter.skill_levels[2] >= 4) {
                fighter.strike_immunity = 2;
            }
            if (fighter.frame >= 6 && fighter.frame <= 13 && fighter.skill_levels[2] >= 2) {
                fighter.strike_immunity = 2;
            }
        } else {
            if (EnteredFrame(fighter, 3) && fighter.skill_levels[2] >= 3) {
                fighter.NextFrame();
                return;
            }
            if (fighter.frame == 4 && fighter.skill_levels[2] >= 1 && fighter.frame_time >= 2) {
                fighter.NextFrame();
                return;
            }
        }
        DropLightning(fighter);
    }
    if (fighter.sequence == 1 && fighter.frame == 0 && !fighter.charging) {
        fighter.SetSequence(0);
        fighter.frame = 7;
    }
}

__forceinline void LightningPair(Iku& fighter, float speed) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredFrame(fighter, 12)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        float bolt[3];
        bolt[0] = 0;
        bolt[1] = speed;
        bolt[2] = 0;
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 320, fighter.direction, 1, bolt,
                      3);
        bolt[2] = 5;
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 320, fighter.direction, 1, bolt,
                      3);
        fighter.PlayCharacterSound(17);
    }
}

__forceinline void SpawnField(Iku& fighter, float* parameters, int count) {
    fighter.Spawn(822, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                  parameters, count);
}

__forceinline void ElectricField(Iku& fighter, bool extended) {
    fighter.CheckLedge();
    fighter.skill_index = 10;
    if (!fighter.input.buttons[extended ? 2 : 1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        float flash[3];
        flash[0] = 0;
        flash[1] = 0;
        flash[2] = 2;
        SpawnField(fighter, flash, 3);
        fighter.PlayCharacterSound(14);
    }
    if (fighter.sequence == 1) {
        if (!fighter.sequence_time) {
            float field[4];
            field[0] = 0;
            field[1] = 0.25f;
            if (fighter.skill_levels[10] >= 2) {
                field[1] = 0.3f;
            }
            if (fighter.skill_levels[10] >= 4) {
                field[1] = 0.35f;
            }
            field[2] = 1;
            field[3] = 0;
            SpawnField(fighter, field, 4);
        }
        int duration = 60;
        if (extended) {
            duration = 90;
            if (fighter.skill_levels[10] >= 2) {
                duration = 110;
            }
            if (fighter.skill_levels[10] >= 3) {
                duration = 140;
            }
            if (fighter.skill_levels[10] >= 4) {
                duration = 180;
            }
        }
        if (fighter.sequence_time >= duration) {
            fighter.NextSequence();
        }
    }
}

// Store the angle to the opponent separately. The projectile itself leaves
// the hand along the fixed heading of the selected variant.
__forceinline void DirectedShot(Iku& fighter, float first, float low, float high) {
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
                                    (fighter.opponent->position.x - fighter.position.x) *
                                    fighter.direction);
    if (fighter.action_values[2] < low) {
        fighter.action_values[2] = low;
    }
    if (fighter.action_values[2] > high) {
        fighter.action_values[2] = high;
    }
    fighter.GainCardGauge(50);
    float shot[3];
    shot[0] = first;
    shot[1] = 17.5f;
    shot[2] = 0;
    if (fighter.skill_levels[3] >= 2) {
        shot[2] = 6;
    }
    fighter.Spawn(813, fighter.position.x + 99 * fighter.direction, fighter.position.y + 145,
                  fighter.direction, 1, shot, 3);
    fighter.collision = AttackObject::kHitContact;
    fighter.PlayCharacterSound(14);
    fighter.SpendSpirit(200, 120);
}

__forceinline void FireLightning(Iku& fighter, ShotHeight stance, int button) {
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 5) && fighter.skill_levels[3] >= 1) {
            fighter.NextFrame();
            return;
        }
        if (EnteredFrame(fighter, 7)) {
            if (button == 1) {
                DirectedShot(fighter, 0, -10, 10);
            } else if (stance == kAirShot) {
                DirectedShot(fighter, 45, 45, 60);
            } else {
                DirectedShot(fighter, -45, -60, -45);
            }
        }
        if (EnteredFrame(fighter, 8) && fighter.charging) {
            fighter.NextSequence();
            return;
        }
        if (stance == kAirShot && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (stance == kAirShot && fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void GroundLightning(Iku& fighter, int button) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    FireLightning(fighter, kGroundShot, button);
}

__forceinline void WindShot(Iku& fighter, ShotHeight stance, float speed) {
    if (stance == kGroundShot || fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 11;
    if (stance == kAirShot && fighter.sequence < 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(1);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (stance == kAirShot && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 7)) {
            float shot[3];
            shot[0] = speed;
            shot[1] = 0;
            shot[2] = 2;
            fighter.Spawn(823, fighter.position.x + 99 * fighter.direction,
                          fighter.position.y + 145, fighter.direction, 1, shot, 3);
            fighter.collision = AttackObject::kHitContact;
            if (stance == kAirShot && speed < 0) {
                fighter.PlayCharacterSound(22);
                fighter.GainCardGauge(50);
            } else {
                fighter.GainCardGauge(50);
                fighter.PlayCharacterSound(22);
            }
            fighter.SpendSpirit(200, 120);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void PairedBolts(Iku& fighter, float* shot, float angle, float second, float speed) {
    shot[0] = angle;
    shot[1] = speed;
    fighter.Spawn(818, fighter.position.x + 99 * fighter.direction, fighter.position.y + 145,
                  fighter.direction, 1, shot, 3);
    shot[0] = second;
    fighter.Spawn(818, fighter.position.x + 99 * fighter.direction, fighter.position.y + 145,
                  fighter.direction, 1, shot, 3);
}

// action_data tracks the release flag, elapsed ticks and number of pairs.
// A charged volley has one extra pair at the narrowest angle.
__forceinline void EmitVolley(Iku& fighter, bool charged) {
    if (fighter.action_data[1] % 6 == 0 && fighter.action_data[2] < (charged ? 4 : 3)) {
        float shot[3];
        shot[2] = 0;
        if (fighter.action_data[2] == 0) {
            PairedBolts(fighter, shot, -30, -15, 10);
        }
        if (fighter.action_data[2] == 1) {
            PairedBolts(fighter, shot, -20, -10, 20);
        }
        if (fighter.action_data[2] == 2) {
            PairedBolts(fighter, shot, -10, -5, 30);
        }
        if (charged && fighter.action_data[2] == 3) {
            PairedBolts(fighter, shot, -5, -2.5f, 40);
        }
        ++fighter.action_data[2];
    }
    ++fighter.action_data[1];
}

__forceinline void ReleaseVolley(Iku& fighter, int button) {
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 120);
    if (button == 2) {
        fighter.collision = AttackObject::kHitContact;
    }
    fighter.GainCardGauge(50);
    if (button == 1) {
        fighter.collision = AttackObject::kHitContact;
    }
    fighter.PlayCharacterSound(18);
}

__forceinline void AdvanceVolley(Iku& fighter, int button) {
    fighter.skill_index = 7;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (fighter.action_data[0] == 1) {
        if (fighter.sequence == 0) {
            EmitVolley(fighter, false);
        }
        if (fighter.sequence == 1) {
            EmitVolley(fighter, true);
        }
    }
    AdvanceOrIdle(fighter);
}

} // namespace iku_update
