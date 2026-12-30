#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/spell_update.h"
#include "fighters/suwako_shots.h"

namespace suwako_update {

using namespace action_update;

__forceinline void CastAtEffect(Suwako& fighter) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    SpendSpellCard(fighter);
}

__forceinline void Spell600(Suwako& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastAtEffect(fighter);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        float params[3] = {0, 0, 3};
        ShotAtAnchor(fighter, 850, params, 3);
        fighter.CreateEffect(3, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                             fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(100);
        float params[3] = {0, 0, 0};
        fighter.Spawn(850, fighter.position.x, fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
    }
}

__forceinline void WaveStream(Suwako& fighter, bool airborne) {
    if (fighter.sequence < 3) {
        fighter.SetSpellBackground(0, 2);
    }
    if ((!airborne && !fighter.sequence && fighter.frame <= 6) || fighter.sequence == 4) {
        fighter.CheckLedge();
    } else if (ShotLanding(fighter, 4)) {
        return;
    }
    if (fighter.action_data[0] >= 1 && fighter.action_data[0] <= 60 &&
        fighter.position.y > fighter.GroundHeight()) {
        if (fighter.action_data[0] % 2 == 1) {
            float params[3] = {fighter.aim_angle + Sin(fighter.sequence_time * 10.0f) * 15, 25, 0};
            ShotAtAnchor(fighter, 851, params, 3);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            if (airborne) {
                fighter.action_values[0] = fighter.speed.x;
                fighter.action_values[1] = fighter.speed.y;
                fighter.Stop();
            }
            CastAtEffect(fighter);
        }
        if (airborne && EnteredFrame(fighter, 6)) {
            fighter.speed.x = fighter.action_values[0];
            fighter.speed.y = fighter.action_values[1];
        }
        if (EnteredFrame(fighter, 7)) {
            fighter.PlayCharacterSound(101);
            fighter.action_data[0] = 1;
            fighter.sequence_time = 0;
            fighter.gravity.y = 0.05f;
            if (airborne) {
                fighter.speed.y = 1;
                fighter.TrackOpponent(20, -20);
            } else {
                fighter.speed.x = -1;
                fighter.speed.y = 4;
                fighter.aim_angle = 10;
            }
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 2 == 0) {
            fighter.speed.x -= 2;
            if (fighter.speed.x < -2) {
                fighter.speed.x = -2;
            }
        }
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void EjectFragments(Suwako& fighter, float* params, bool left, bool downward, int count) {
    for (float i = 0; i < count; ++i) {
        params[0] = static_cast<float>(RandomRange(30));
        if (downward) {
            params[0] += 40;
        } else {
            params[0] = -40 - params[0];
        }
        params[1] = static_cast<float>(RandomRange(6));
        params[1] += 35;
        params[2] = 4;
        if (left) {
            fighter.Spawn(852, fighter.position.x - Cos(-params[0]) * 100,
                          fighter.position.y + Sin(-params[0]) * 20 - 150, -1,
                          1 - 2 * (Sin(-params[0]) >= 0), params, 3);
        } else {
            fighter.Spawn(852, fighter.position.x + Cos(-params[0]) * 100,
                          fighter.position.y + Sin(-params[0]) * 20 - 150, 1,
                          1 - 2 * (Sin(-params[0]) >= 0), params, 3);
        }
    }
}

__forceinline void CrushImpact(Suwako& fighter) {
    fighter.action_data[0] = 1;
    float params[3] = {0, 0, 2};
    fighter.ShakeCamera(12);
    fighter.PlayCharacterSound(107);
    fighter.Spawn(852, fighter.position.x, 150, fighter.direction, 1, params, 3);
    for (float i = 0; i < 10; ++i) {
        params[0] = i * 36 + static_cast<float>(RandomRange(20));
        params[1] = static_cast<float>(RandomRange(5));
        params[1] += 20;
        params[2] = 7;
        fighter.Spawn(852, fighter.position.x, fighter.position.y, fighter.direction,
                      1 - 2 * (Sin(params[0]) >= 0), params, 3);
    }
    EjectFragments(fighter, params, false, false, 2);
    EjectFragments(fighter, params, false, true, 1);
    EjectFragments(fighter, params, true, false, 2);
}

__forceinline void CrushingSpell(Suwako& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 2) {
        fighter.action_values[1] *= 0.92f;
    }
    if ((fighter.sequence == 3 && fighter.frame >= 1) || fighter.sequence == 4) {
        fighter.action_values[0] -= 25;
        if (fighter.action_values[0] <= 0) {
            fighter.action_values[0] = 0;
            if (!fighter.action_data[0]) {
                CrushImpact(fighter);
            }
        }
        if (fighter.action_data[0] && ++fighter.action_data[0] >= 30) {
            fighter.SetSequence(5);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastAtEffect(fighter);
    }
    if (EnteredSequence(fighter, 2)) {
        float params[3] = {0, 0, 0};
        fighter.ShakeCamera(8);
        fighter.Spawn(
            852, fighter.position.x - static_cast<float>(fighter.direction) * fighter.action_values[0],
            -350, fighter.direction, 1, params, 3);
        fighter.Spawn(
            852, fighter.position.x + static_cast<float>(fighter.direction) * fighter.action_values[0],
            350, -fighter.direction, 1, params, 3);
        fighter.PlayCharacterSound(105);
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 25) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 1)) {
        fighter.PlayCharacterSound(106);
        float params[3] = {0, 0, 3};
        fighter.Spawn(852, fighter.position.x, fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, params, 3);
    }
}

__forceinline void WaveShot(Suwako& fighter, float* params, float angle, bool reset) {
    params[0] = angle - Sin(fighter.sequence_time * 3.0f) * 20;
    params[1] = static_cast<float>(RandomRange(30)) * 0.1f + 10;
    if (reset) {
        params[2] = 0;
    }
    ShotAtAnchor(fighter, 853, params, 3);
}

__forceinline void WaveVolley(Suwako& fighter, bool airborne) {
    fighter.SetSpellBackground(0, 2);
    const short attack = airborne ? 1 : 3;
    if (fighter.sequence == attack) {
        if (fighter.sequence_time % 4 == 0 && fighter.action_data[1] > 0) {
            fighter.PlayCharacterSound(23);
            float params[3];
            WaveShot(fighter, params, -70, true);
            WaveShot(fighter, params, -90, true);
            WaveShot(fighter, params, -110, false);
            --fighter.action_data[1];
            fighter.action_values[0] += 1;
        }
        if (fighter.sequence_time % 3 == 0 && fighter.action_data[1] > 0) {
            float params[3] = {-70 - static_cast<float>(RandomRange(40)),
                               static_cast<float>(RandomRange(10)) * 0.1f + 14, 4};
            ShotAtAnchor(fighter, 853, params, 3);
        }
        if (fighter.sequence_time >= 75) {
            fighter.NextSequence();
            if (airborne) {
                fighter.gravity.y = 0.5f;
            }
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(airborne ? Character::kIdle : Character::kCrouching);
    }
    if ((airborne && !fighter.sequence && EnteredFrame(fighter, 4)) ||
        (!airborne && EnteredSequence(fighter, 1))) {
        CastAtEffect(fighter);
    }
    if (EnteredSequence(fighter, attack)) {
        fighter.action_data[1] = 30;
    }
}

__forceinline void SpellFan(Suwako& fighter, bool airborne) {
    fighter.SetSpellBackground(0, 2);
    if (airborne) {
        if (fighter.sequence == 4) {
            fighter.CheckLedge();
        } else if (ShotLanding(fighter, 4)) {
            return;
        }
    } else {
        if (fighter.sequence <= 2 || fighter.sequence == 5) {
            fighter.CheckLedge();
        } else if (ShotLanding(fighter, 5, false)) {
            return;
        }
        if (!fighter.input.buttons[1]) {
            fighter.charging = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (airborne) {
        if (!fighter.sequence && EnteredFrame(fighter, 1)) {
            fighter.speed.x = 2;
            fighter.speed.y = 17.5f;
            fighter.gravity.y = 0.75f;
        }
    } else if (!fighter.sequence && fighter.frame == 2 && fighter.frame_time >= 10) {
        fighter.NextSequence();
    }
    if (EnteredSequence(fighter, 1)) {
        if (airborne) {
            fighter.Stop();
        }
        CastAtEffect(fighter);
    }
    if (!airborne && EnteredSequence(fighter, 3)) {
        ShotLift(fighter);
    }
    if (fighter.sequence == (airborne ? 2 : 3) && EnteredFrame(fighter, airborne ? 2 : 1)) {
        fighter.PlayCharacterSound(102);
        if (airborne) {
            if (fighter.speed.x > -3) {
                fighter.speed.x -= 3;
                if (fighter.speed.x < -3) {
                    fighter.speed.x = -3;
                }
            }
            fighter.speed.y = 8.5f;
            fighter.gravity.y = 0.5f;
        }
        float params[4] = {airborne ? 75.0f : -10.0f, 12.5f, 0, airborne ? 4.0f : 5.0f};
        ShotAtAnchor(fighter, 854, params, 4);
        params[0] = airborne ? 50.0f : -35.0f;
        ShotAtAnchor(fighter, 854, params, 4);
        params[0] = airborne ? 25.0f : -60.0f;
        ShotAtAnchor(fighter, 854, params, 4);
    }
}

__forceinline void SpawnSideSpell(Suwako& fighter) {
    float params[3] = {0, 0, 5};
    fighter.Spawn(855, (fighter.direction == -1) * 1680.0f - 200, fighter.position.y, fighter.direction,
                  1, params, 3);
    fighter.PlayCharacterSound(111);
}

__forceinline void DelayedSpell(Suwako& fighter, bool side, bool crouching) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.Advance()) {
        fighter.SetAction(crouching || side ? Character::kCrouching : Character::kIdle);
    }
    if (side && crouching) {
        if (!fighter.sequence && EnteredFrame(fighter, 9)) {
            fighter.Stop();
            CastAtEffect(fighter);
        }
        if (fighter.sequence == 1) {
            if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame) {
                SpawnSideSpell(fighter);
            }
            if (fighter.sequence_time >= 150) {
                fighter.NextSequence();
            }
        }
        return;
    } else if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            fighter.Stop();
            CastAtEffect(fighter);
        }
        if (EnteredFrame(fighter, 5)) {
            if (side) {
                SpawnSideSpell(fighter);
            } else {
                fighter.PlayCharacterSound(110);
                float params[3] = {0, 0, 9};
                fighter.Spawn(856, fighter.position.x + fighter.direction * 150, fighter.position.y,
                              fighter.direction, 1, params, 3);
            }
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 150) {
        fighter.NextSequence();
    }
}

__forceinline void RadialShot(Suwako& fighter, float* params, int layer) {
    fighter.Spawn(857,
                  fighter.position.x +
                      fighter.direction * (Cos(-params[0]) * 100 + fighter.attack_frame->effect_x),
                  fighter.position.y - fighter.attack_frame->effect_y + Sin(-params[0]) * 100,
                  fighter.direction, layer, params, 4);
}

__forceinline void TwinSpell(Suwako& fighter, bool airborne) {
    fighter.SetSpellBackground(0, 2);
    if (airborne) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kLand);
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % 40 == 0) {
            float params[3] = {0, 0, 5};
            fighter.Spawn(859, fighter.position.x, fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, -1, params, 3);
        }
        if (fighter.sequence_time >= 180) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        if (airborne) {
            fighter.gravity.y = 0.5f;
        }
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(airborne ? Character::kFalling : Character::kCrouching);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.Stop();
        CastAtEffect(fighter);
        float params[3] = {0, 0.15f, 6};
        fighter.Spawn(859, fighter.position.x, fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, -1, params, 3);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        fighter.PlayCharacterSound(108);
        float params[4] = {fighter.position.x + fighter.direction * 350,
                           fighter.position.y + (airborne ? 129 : 187), 0, -10};
        ShotAtAnchor(fighter, 859, params, 4);
        params[0] = fighter.position.x - fighter.direction * 350;
        if (!airborne) {
            params[1] = fighter.position.y + 187;
        }
        params[3] = 20;
        ShotAtAnchor(fighter, 859, params, 4);
    }
}

__forceinline void HealingSpell(Suwako& fighter) {
    if (!fighter.sequence) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence <= 2) {
        fighter.position.y = fighter.GroundHeight();
    } else {
        fighter.CheckLedge();
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 1)) {
        CastAtEffect(fighter);
    }
    if (fighter.sequence != 1) {
        return;
    }
    if (fighter.sequence_time <= 250) {
        if (fighter.sequence_time % 120 == 40) {
            fighter.PlayCharacterSound(104);
        }
        int tick = fighter.sequence_time % 80;
        if (tick == 15 || tick == 30 || tick == 45) {
            float params[3] = {0, fighter.action_values[0] * 20, 0};
            fighter.Spawn(862, fighter.position.x, fighter.position.y, 1, 1, params, 3);
            ++fighter.action_values[0];
        }
        if (fighter.sequence_time % 50 == 0) {
            float params[3];
            params[0] = RandomRange(10) * 0.1f + 1;
            params[1] = RandomRange(360);
            params[2] = 1;
            fighter.Spawn(862, fighter.position.x, fighter.position.y, fighter.direction, 1, params, 3);
        }
        if (fighter.hp <= 9988) {
            fighter.hp += 12;
        } else {
            fighter.hp = 10000;
        }
    } else if (fighter.sequence_time >= 320) {
        fighter.NextSequence();
        fighter.collision = AttackObject::kHitContact;
    }
}

__forceinline void Spell613(Suwako& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 20) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && !fighter.frame_time) {
        if (fighter.frame == 3) {
            fighter.speed.x = 0;
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            CastWithTimeStop(fighter, -46, 150);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.PlayCharacterSound(7);
            fighter.speed.x = -4;
            fighter.speed.y = 8;
            fighter.gravity.y = 0.5f;
            float params[4] = {0, 0, 1, 0};
            fighter.Spawn(863, fighter.position.x + fighter.direction * 30, fighter.position.y + 62,
                          fighter.direction, 1, params, 4);
        }
    }
}

__forceinline void Spell619(Suwako& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if ((fighter.sequence == 1 && fighter.sequence_time >= 45) ||
        (fighter.sequence == 4 && fighter.sequence_time >= 90) ||
        (fighter.sequence == 5 && fighter.sequence_time >= 40)) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        fighter.Spawn(990, fighter.position.x - fighter.direction * 80, fighter.position.y + 130,
                      fighter.direction, 1, 0, 0);
    }
    if (!fighter.sequence && !fighter.frame_time) {
        if (fighter.frame == 3) {
            CastWithTimeStop(fighter, -16, 100);
        }
        if (EnteredFrame(fighter, 5)) {
            float params[3] = {0, 0, 11};
            fighter.Spawn(869, fighter.position.x + fighter.direction * 100, fighter.position.y + 105,
                          fighter.direction, 1, params, 3);
            fighter.PlayCharacterSound(10);
            ++fighter.action_data[1];
        }
    }
}

__forceinline void SystemStrike(Suwako& fighter) {
    fighter.CheckLedge();
    if (fighter.preserve_speed) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
            fighter.preserve_speed = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.frame_time) {
        if (fighter.frame == 4) {
            SpawnImpact(fighter, 1);
            fighter.ShakeCamera(3);
            fighter.PlayCharacterSound(10);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.PlayCommonSound(29);
            fighter.preserve_speed = 0;
        }
    }
}

} // namespace suwako_update
