#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/patchouli.h"
#include "fighters/patchouli_shots.h"
#include "fighters/patchouli_update.h"

namespace patchouli_update {

using namespace action_update;

// The normal grounded shot changes at skill level 3. Its second sequence
// always uses the recoil variant, regardless of skill level.
__forceinline void GroundFlame(Patchouli& fighter, float speed, float kind) {
    float shot[] = {0, speed, kind};
    fighter.Spawn(810, fighter.position.x + 60 * fighter.direction,
                  fighter.position.y + 114, fighter.direction, 1, shot, 3);
    fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction,
                         fighter.position.y, fighter.direction, -1);
}

__forceinline void CastGroundFlame(Patchouli& fighter, int button, float speed) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x += 0.75f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 7)) {
        if (fighter.skill_levels[0] >= 3) {
            GroundFlame(fighter, speed, 6);
        } else {
            GroundFlame(fighter, speed, 0);
        }
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 60);
        fighter.PlayCharacterSound(3);
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        GroundFlame(fighter, speed, 1);
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        fighter.speed.x = -10;
        fighter.PlayCharacterSound(3);
    }
}

__forceinline void AirFlame(Patchouli& fighter, float angle, float kind) {
    float shot[] = {angle, 15, kind};
    fighter.Spawn(810, fighter.position.x + 40 * fighter.direction,
                  fighter.position.y + 45, fighter.direction, 1, shot, 3);
}

__forceinline void FlameRecoil(Patchouli& fighter) {
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(3);
    fighter.speed.x = -6;
    fighter.speed.y = 8;
    fighter.gravity.y = 0.45f;
}

__forceinline void CastAirFlame(Patchouli& fighter, int button, float angle, float followup) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 0;
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (AdvanceSpread(fighter, true)) {
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        if (fighter.skill_levels[0] >= 3) {
            AirFlame(fighter, angle, 6);
        } else {
            AirFlame(fighter, angle, 0);
        }
        FlameRecoil(fighter);
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 1)) {
        AirFlame(fighter, followup, 0);
        FlameRecoil(fighter);
    }
}

// Channelled shots can be released after 20 ticks. Higher levels raise
// the maximum hold time without changing the three-tick firing interval.
__forceinline void FlameStream(Patchouli& fighter, int button, bool air) {
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 3 == 0) {
            float shot[3];
            if (button == 1) {
                shot[0] = Sin(static_cast<float>(fighter.sequence_time * 10)) * 20 + 10;
                shot[1] = 18;
            } else {
                shot[0] = Sin(static_cast<float>(fighter.sequence_time * 10)) * 20
                    + (air ? 45 : -45);
                shot[1] = 20;
            }
            shot[2] = 0;
            fighter.Spawn(811, fighter.position.x + (air ? 71 : 66) * fighter.direction,
                          fighter.position.y + (air ? 114 : 117), fighter.direction, 1, shot, 3);
        }
        if (fighter.sequence_time >= (fighter.skill_levels[5] + 4) * 10 ||
            (fighter.sequence_time >= 20 && !fighter.charging)) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(11);
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 6)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void FlameWheel(Patchouli& fighter, float angle, bool first) {
    fighter.speed.x = 10;
    float shot[] = {angle, 0, 2};
    if (fighter.skill_levels[10] >= 3) {
        shot[2] = 0;
    }
    fighter.Spawn(812, fighter.position.x, fighter.position.y, fighter.direction, 1, shot, 3);
    if (first) {
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
    }
    fighter.collision = AttackObject::kHitContact;
    fighter.PlayCharacterSound(11);
    for (float i = 0; i < 12; ++i) {
        shot[0] = i * 30;
        shot[1] = RandomRange(30) * 0.1f + 15;
        shot[2] = 1;
        fighter.Spawn(812, fighter.position.x, fighter.position.y, fighter.direction,
                      1 - (Sin(-shot[0]) >= 0) * 2, shot, 3);
    }
}

__forceinline void CastFlameWheel(Patchouli& fighter, bool third) {
    fighter.skill_index = 10;
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            FlameWheel(fighter, 0, true);
        }
        if (EnteredFrame(fighter, 11)) {
            FlameWheel(fighter, 45, false);
        }
        if (third && EnteredFrame(fighter, 22)) {
            FlameWheel(fighter, 45, false);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void GroundColumn(Patchouli& fighter, bool keep_distance) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        float shot[] = {0, 30, 4};
        float x = fighter.opponent->position.x;
        const double distance = fighter.opponent->position.x - fighter.position.x;
        if (keep_distance) {
            if (distance <= 512 && distance > 0) {
                x = fighter.position.x + 512;
            } else if (distance >= -512 && distance < 0) {
                x = fighter.position.x - 512;
            }
        } else if (distance >= 512) {
            x = fighter.position.x + 512;
        } else if (distance <= -512) {
            x = fighter.position.x - 512;
        }
        fighter.Spawn(815, x, fighter.opponent->GroundHeight(), fighter.direction, 1, shot, 3);
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
    }
}

__forceinline void IceShot(Patchouli& fighter, bool air, float speed, int x, int y) {
    fighter.skill_index = 6;
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            float shot[] = {air ? 10 : -10, speed, 0};
            if (fighter.skill_levels[6] >= 4) {
                shot[2] = 3;
            }
            fighter.Spawn(816, fighter.position.x + x * fighter.direction,
                          fighter.position.y + y, fighter.direction, 1, shot, 3);
            fighter.SpendSpirit(200, 60);
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(12);
            fighter.collision = AttackObject::kHitContact;
        }
        if (air && EnteredFrame(fighter, 15)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void IceStream(Patchouli& fighter, bool air, float angle) {
    fighter.skill_index = 11;
    if (fighter.action_data[0] && fighter.frame <= 12 && (!air || !fighter.sequence)) {
        int interval = 5;
        if (fighter.skill_levels[11] >= 2) {
            interval = 4;
        }
        if (fighter.skill_levels[11] >= 3) {
            interval = 3;
        }
        if (fighter.action_data[0] % interval == 1) {
            float shot[] = {RandomRange(15) + angle,
                            RandomRange(3) + 12.0f + fighter.skill_levels[11],
                            0, fighter.skill_levels[11] * 10.0f + 50};
            fighter.Spawn(817, fighter.position.x + (air ? 71 : 62) * fighter.direction,
                          fighter.position.y + (air ? 115 : 118), fighter.direction, 1, shot, 4);
            fighter.PlayCharacterSound(2);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            fighter.SpendSpirit(200, 60);
            fighter.GainCardGauge(50);
            fighter.collision = AttackObject::kHitContact;
            fighter.action_data[0] = 1;
        }
        if (air && EnteredFrame(fighter, 15)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void WindLift(Patchouli& fighter, int button, float height, float speed, float push) {
    if (!fighter.sequence || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (fighter.sequence < 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(4);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 5 == 0) {
            float shot[] = {0, 0, 1};
            fighter.Spawn(820, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, shot, 3);
        }
        if (fighter.sequence_time % 10 == 0 &&
            fighter.position.y - fighter.GroundHeight() < height) {
            float shot[3];
            shot[2] = 0;
            shot[1] = 12;
            for (int angle = 0; angle < 360; angle += 45) {
                shot[0] = RandomRange(30) + angle;
                SetRingLayer(fighter, shot[0]);
                fighter.Spawn(820, fighter.position.x + Cos(-shot[0]) * 75,
                              fighter.GroundHeight() + Sin(-shot[0]) * 75 * 0.25f,
                                            fighter.direction,
                              fighter.action_data[0], shot, 3);
            }
        }
        if (fighter.sequence_time >= 34) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(6);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 60);
        fighter.speed.y = speed;
        fighter.gravity.y = 0.4f;
        fighter.push_strength = push;
    }
}

__forceinline void AdvanceShield(Patchouli& fighter, int button, bool air) {
    if (air && button == 2 && !fighter.frame) {
        fighter.gravity.y = 0.5f;
    }
    fighter.NextFrame();
    if (air && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline bool WindShield(Patchouli& fighter, int button, bool air) {
    fighter.skill_index = 7;
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (fighter.sequence == 1) {
        if (fighter.charging &&
            (fighter.input.buttons[0] > 0 || fighter.input.buttons[3 - button] > 0)) {
            fighter.SetSequence(3);
            return false;
        }
        if (fighter.sequence_time >= 120 || !fighter.charging) {
            fighter.NextSequence();
            return false;
        }
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return false;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        float shot[] = {0, 0, 0};
        fighter.Spawn(821, fighter.position.x + 100 * fighter.direction,
                      fighter.position.y + 110, fighter.direction, 1, shot, 3);
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(14);
        fighter.collision = AttackObject::kHitContact;
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 9)) {
        fighter.gravity.y = 0.5f;
    }
    return true;
}

__forceinline void SpawnMirror(Patchouli& fighter, float* shot) {
    fighter.Spawn(822, fighter.position.x + fighter.attack_frame->effect_x * fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y,
                                fighter.direction, 1, shot, 4);
}

__forceinline void MirrorPair(Patchouli& fighter, float high, float low) {
    fighter.ShakeCamera(2);
    fighter.PlayCharacterSound(22);
    fighter.action_data[0] = 1;
    float shot[] = {high, 0, 4, 1};
    SpawnMirror(fighter, shot);
    shot[0] = low;
    SpawnMirror(fighter, shot);
}

__forceinline void StartMirrors(Patchouli& fighter, bool vertical) {
    fighter.ShakeCamera(2);
    fighter.PlayCharacterSound(22);
    fighter.action_data[0] = 1;
    float shot[] = {vertical ? 90 : 0, 0, 3, 1};
    SpawnMirror(fighter, shot);
    shot[2] = 2;
    SpawnMirror(fighter, shot);
    if (vertical) {
        for (int angle = 0; angle < 360; angle += 45) {
            shot[0] = RandomRange(30) + angle;
            SetRingLayer(fighter, shot[0]);
            shot[1] = 12;
            shot[2] = 0;
            fighter.Spawn(820, fighter.position.x + Cos(-shot[0]) * 75,
                          fighter.GroundHeight() + Sin(-shot[0]) * 75 * 0.25f, fighter.direction,
                          fighter.action_data[0], shot, 3);
        }
    }
}

__forceinline void MirrorLeap(Patchouli& fighter, bool vertical) {
    if (!fighter.sequence || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    // Motion is tagged as skill 10, while the extra pairs use skill 12.
    fighter.skill_index = 10;
    if (fighter.sequence <= 3 && fighter.sequence >= 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 1 && fighter.speed.y < 1) {
            fighter.speed.y = 1;
        }
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 1) {
            fighter.speed.x = 1;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(4);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (!fighter.sequence && fighter.skill_levels[12] >= 2) {
        fighter.strike_immunity = 3;
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time == 25) {
            StartMirrors(fighter, vertical);
        }
        if (fighter.sequence_time == 28 && fighter.skill_levels[12] >= 3) {
            MirrorPair(fighter, vertical ? 110 : 10, vertical ? 70 : -10);
        }
        if (fighter.sequence_time == 31 && fighter.skill_levels[12] >= 4) {
            MirrorPair(fighter, vertical ? 135 : 25, vertical ? 45 : -25);
        }
        if (fighter.sequence_time >= 35) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(21);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 60);
        fighter.collision = AttackObject::kHitContact;
        fighter.speed.x = 12.5f;
        fighter.speed.y = vertical ? 10.5f : 12.5f;
        fighter.gravity.y = 0.5f;
        float shot[] = {0, 0, 0};
        fighter.Spawn(822, fighter.position.x + fighter.attack_frame->effect_x * fighter.direction,
                      fighter.position.y + fighter.attack_frame->effect_y,
                      fighter.direction, 1, shot, 3);
    }
}

__forceinline void MetalShot(Patchouli& fighter, float* shot) {
    fighter.Spawn(825,
        fighter.position.x + (Cos(-shot[0]) * 200 - 100) * fighter.direction,
        fighter.position.y + Sin(-shot[0]) * 200 + 100, fighter.direction, 1, shot, 3);
}

__forceinline void MetalStream(Patchouli& fighter, bool wide) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    if (!fighter.input.buttons[wide ? 2 : 1]) {
        fighter.charging = false;
    }
    if (fighter.sequence <= 1) {
        if (fighter.action_data[0] == 1) {
            int interval = 7;
            float limit;
            if (wide) {
                if (fighter.skill_levels[3] <= 3) {
                    limit = 4;
                }
                if (fighter.skill_levels[3] <= 2) {
                    limit = 3;
                }
                if (fighter.skill_levels[3] <= 0) {
                    limit = 2;
                }
                if (fighter.skill_levels[3] >= 4) {
                    limit = 5;
                }
            } else {
                limit = 2;
                if (fighter.skill_levels[3] == 2) {
                    limit = 3;
                    interval = 6;
                }
                if (fighter.skill_levels[3] == 3) {
                    limit = 4;
                    interval = 5;
                }
                if (fighter.skill_levels[3] >= 4) {
                    limit = 5;
                    interval = 4;
                }
                if (fighter.charging != 1) {
                    limit = 2;
                }
            }
            if (fighter.action_data[1] % interval == 0 && fighter.action_values[2] <= limit) {
                fighter.PlayCharacterSound(0);
                if (wide) {
                    float shot[] = {fighter.action_values[2] * 7 + 20, 40, 0};
                    MetalShot(fighter, shot);
                    shot[0] = fighter.action_values[2] * -7 - 20;
                    MetalShot(fighter, shot);
                } else if (fighter.action_values[2] == 0) {
                    float shot[] = {0, 40, 0};
                    MetalShot(fighter, shot);
                } else {
                    float shot[] = {fighter.action_values[2] * 6, 40, 0};
                    MetalShot(fighter, shot);
                    shot[0] = fighter.action_values[2] * -6;
                    MetalShot(fighter, shot);
                }
                ++fighter.action_values[2];
            }
        }
        ++fighter.action_data[1];
        if ((!fighter.charging && fighter.sequence_time >= 10) || fighter.sequence_time >= 90) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 60);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[0] = 1;
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        fighter.action_data[0] = 2;
        fighter.PlayCharacterSound(8);
    }
}

__forceinline void AimedMetal(Patchouli& fighter, bool air, bool split) {
    if (!air || fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 8;
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 1) {
            fighter.SetSequence(1);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (!fighter.input.buttons[split && !air ? 2 : 1]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            fighter.PlayCharacterSound(16);
            fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
                (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
            if (fighter.action_values[2] < -45) {
                fighter.action_values[2] = -45;
            }
            if (fighter.action_values[2] > 45) {
                fighter.action_values[2] = 45;
            }
            if (split) {
                float shot[] = {fighter.action_values[2] + 45, 15, 0};
                fighter.Spawn(826, fighter.position.x + (air ? 60 : 70) * fighter.direction,
                              fighter.position.y + 110, fighter.direction, 1, shot, 3);
                shot[0] = fighter.action_values[2] - 45;
                shot[1] = 15;
                shot[2] = 0;
                fighter.Spawn(826, fighter.position.x + (air ? 60 : 70) * fighter.direction,
                              fighter.position.y + 110, fighter.direction, 1, shot, 3);
            } else {
                float shot[] = {fighter.action_values[2], 15, 0};
                fighter.Spawn(826, fighter.position.x + (air ? 60 : 70) * fighter.direction,
                              fighter.position.y + 110, fighter.direction, 1, shot, 3);
            }
            fighter.SpendSpirit(200, 60);
            fighter.GainCardGauge(50);
            fighter.collision = AttackObject::kHitContact;
        }
        if (air && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void MetalRain(Patchouli& fighter, int button) {
    fighter.CheckLedge();
    fighter.skill_index = 13;
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (fighter.sequence == 1) {
        if (fighter.action_data[0] < fighter.action_data[1] && fighter.sequence_time % 3 == 0) {
            float shot[] = {RandomRange(30) + (button == 1 ? 30.0f : 5.0f), 40,
                            button == 1 ? 0 : 1, fighter.sequence_time};
            fighter.Spawn(827, fighter.position.x + RandomRange(300) - 150,
                          fighter.position.y + RandomRange(75) + 200,
                          fighter.direction, 1, shot, 4);
            ++fighter.action_data[0];
        }
        if (fighter.sequence_time >= 24) {
            if (fighter.charging) {
                fighter.SetSequence(4);
            } else {
                fighter.NextSequence();
            }
            return;
        }
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 16) {
        fighter.NextSequence();
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(23);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 60);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[1] = 6;
        if (fighter.skill_levels[13] >= 2) {
            fighter.action_data[1] = 7;
        }
        if (fighter.skill_levels[13] >= 4) {
            fighter.action_data[1] = 8;
        }
    }
}

__forceinline void StoneRing(Patchouli& fighter, float offset) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    if (fighter.action_data[0] == 1) {
        // All valid levels (0..4) set the limit below. Only the close
        // variant preloads the counter in the retail code.
#ifdef TH123_MATCH_RETAIL_LAYOUT
        float limit;
        if (offset == 200) {
            limit = 4;
        }
#else
        float limit = 4;
#endif
        if (fighter.skill_levels[4] == 4) {
            limit = 7;
        }
        if (fighter.skill_levels[4] <= 3) {
            limit = 6;
        }
        if (fighter.skill_levels[4] <= 2) {
            limit = 5;
        }
        if (fighter.skill_levels[4] <= 0) {
            limit = 4;
        }
        if (fighter.action_data[1] % 5 == 0 && fighter.action_values[2] <= limit) {
            float shot[] = {0, 0, 0, fighter.action_values[2] * 4};
            fighter.Spawn(830,
                fighter.position.x + (Cos(-fighter.action_values[2] * 140) * 100 + offset)
                    * fighter.direction,
                Sin(-fighter.action_values[2] * 140) * 25, fighter.direction, 1, shot, 4);
            ++fighter.action_values[2];
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 60);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[0] = 1;
        fighter.PlayCharacterSound(9);
    }
}

__forceinline void StoneColumn(Patchouli& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (fighter.frame == 2 && fighter.skill_levels[9] >= 2 && fighter.frame_time >= 4) {
            fighter.NextFrame();
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.ShakeCamera(5);
            fighter.PlayCharacterSound(17);
            float shot[4];
            shot[0] = -95;
            shot[1] = 100;
#ifndef TH123_MATCH_RETAIL_LAYOUT
            // The original passes four values but initializes only three.
            shot[3] = 0;
#endif
            if (fighter.skill_levels[9] >= 4) {
                shot[2] = 3;
                fighter.Spawn(831, fighter.position.x - 110, fighter.position.y - 380,
                              1, 1, shot, 4);
            } else {
                shot[2] = 0;
                fighter.Spawn(831, fighter.position.x - 100, fighter.position.y - 320,
                              1, 1, shot, 4);
            }
            fighter.SpendSpirit(200, 60);
            fighter.GainCardGauge(50);
            fighter.collision = AttackObject::kHitContact;
        }
    }
}

__forceinline void StoneFragments(Patchouli& fighter, float* shot, int side, bool rising) {
    for (float i = 0; i < (rising ? 2 : 1); ++i) {
        if (rising) {
            shot[0] = -40.0f - RandomRange(30);
        } else {
            shot[0] = RandomRange(30) + 40.0f;
        }
        shot[1] = RandomRange(6) + 65.0f;
        shot[2] = 2;
        if (side == 1) {
            fighter.Spawn(832, fighter.position.x + Cos(-shot[0]) * 60,
                          fighter.position.y + Sin(-shot[0]) * 20 - 150, 1,
                          1 - (Sin(-shot[0]) >= 0) * 2, shot, 3);
        } else {
            fighter.Spawn(832, fighter.position.x - Cos(-shot[0]) * 60,
                          fighter.position.y + Sin(-shot[0]) * 20 - 150, -1,
                          1 - (Sin(-shot[0]) >= 0) * 2, shot, 3);
        }
    }
}

__forceinline void StoneArmor(Patchouli& fighter, bool strong) {
    fighter.CheckLedge();
    fighter.skill_index = 14;
    if (fighter.sequence == 1 &&
        fighter.sequence_time >= (11 - fighter.skill_levels[14]) * (strong ? 4 : 3)) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (fighter.frame == 5 &&
            fighter.frame_time >= (strong ? 28 - fighter.skill_levels[14] * 3 :
                                           11 - fighter.skill_levels[14])) {
            fighter.NextFrame();
        }
        if (EnteredFrame(fighter, 6)) {
            float shot[] = {0, 0, 0};
            fighter.Spawn(832, fighter.position.x + fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, shot, 3);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.ShakeCamera(5);
        fighter.PlayCharacterSound(19);
        float shot[3];
        StoneFragments(fighter, shot, 1, true);
        StoneFragments(fighter, shot, 1, false);
        StoneFragments(fighter, shot, -1, true);
        StoneFragments(fighter, shot, -1, false);
        shot[0] = 0;
        shot[1] = 0;
        shot[2] = 1;
        fighter.Spawn(832, fighter.position.x, fighter.position.y, fighter.direction, 1, shot, 3);
        shot[1] = 25;
        shot[2] = 1;
        for (float i = 0; i < 10; ++i) {
            // Preserve the unsigned wrap also used by StartColumn.
            shot[0] = i * 36 + (RandomRange(40) - 20);
            fighter.Spawn(831, fighter.position.x, fighter.position.y, fighter.direction,
                          1 - (Sin(-shot[0]) > 0) * 2, shot, 3);
        }
        fighter.counter_tint_angle = 0;
        fighter.armor_time += strong ? 270 : 180;
        if (fighter.skill_levels[14] >= 2) {
            fighter.armor_time += strong ? 360 : 240;
        }
        if (fighter.skill_levels[14] >= 3) {
            fighter.armor_time += strong ? 420 : 280;
        }
        if (fighter.skill_levels[14] >= 4) {
            fighter.armor_time += strong ? 465 : 310;
        }
        if (fighter.armor_time > (strong ? 480 : 320) + fighter.skill_levels[14] * 60) {
            fighter.armor_time = (strong ? 480 : 320) + fighter.skill_levels[14] * 60;
        }
        fighter.accumulated_damage = 0;
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
    }
}

__forceinline void ScatterShots(Patchouli& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        fighter.action_data[2] = RandomU32() % 35;
        float shot[] = {-20 - fighter.action_data[2], static_cast<short>(RandomU32() % 5 + 10), 0};
        fighter.Spawn(807,
                      fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, shot, 3);
        shot[0] = RandomU32() % 360;
        shot[1] = 0;
        shot[2] = 1;
        fighter.Spawn(801,
                      fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, shot, 3);
        if (fighter.action_data[0] == 1) {
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 60);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 5)) {
        fighter.action_data[0] = 1;
    }
}

} // namespace patchouli_update
