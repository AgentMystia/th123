#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/chirno.h"

namespace chirno_update {

using namespace action_update;

__forceinline void SpawnShotWave(Chirno& fighter, float* params, float count, float angle_step,
                                 float angle_bias, unsigned int angle_range,
                                 float base_speed, bool group_bias) {
    for (float i = 0; i < count; ++i) {
        const float offset = group_bias
            ? (RandomRange(angle_range) * 0.1f + (i * angle_step - angle_bias))
            : (RandomRange(angle_range) * 0.1f + i * angle_step - angle_bias);
        params[0] = offset + fighter.aim_angle;
        params[1] = RandomRange(50) * 0.1f + base_speed;
        params[2] = 0;
        fighter.Spawn(800, fighter.position.x + 71 * fighter.direction,
                      fighter.position.y + 107, fighter.direction, 1, params, 3);
    }
}

__forceinline void Shot400(Chirno& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && !fighter.frame && !fighter.sequence_time) {
            if (!fighter.charging) {
                fighter.NextSequence();
                return;
            }
            fighter.CreateEffect(62, fighter.position.x + 7 * fighter.direction,
                                 fighter.position.y + 110, fighter.direction, 1);
        }
        ++fighter.action_data[0];
        if (!fighter.charging && fighter.sequence_time >= 15) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 75) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 1) {
        fighter.PlayCharacterSound(0);
        fighter.GainCardGauge(30);
        fighter.SpendSpirit(200, 45);
        float params[3] = {0, 0, 1};
        fighter.Spawn(800, fighter.position.x + 71 * fighter.direction,
                      fighter.position.y + 107, fighter.direction, 1, params, 3);
        fighter.TrackOpponent(15.0f, -15.0f);
        fighter.collision = AttackObject::kHitContact;
        if (fighter.action_data[0] >= 60) {
            SpawnShotWave(fighter, params, 5, 4.0, 11.0, 20, 12.5, true);
            SpawnShotWave(fighter, params, 4, 5.0, 9.0, 30, 10.0, false);
        } else if (fighter.action_data[0] >= 15) {
            SpawnShotWave(fighter, params, 6, 4.0, 11.0, 20, 12.5, true);
        } else if (fighter.action_data[0] == 0) {
            SpawnShotWave(fighter, params, 4, 5.0, 9.0, 30, 10.0, false);
        }
    }
}

__forceinline void Shot401(Chirno& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && !fighter.frame && !fighter.sequence_time && !fighter.charging) {
            fighter.NextSequence();
            return;
        }
        ++fighter.action_data[0];
        if (!fighter.charging && fighter.sequence_time >= 15) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 1) {
        fighter.PlayCharacterSound(0);
        fighter.GainCardGauge(30);
        fighter.SpendSpirit(200, 45);
        fighter.collision = AttackObject::kHitContact;
        float params[3];
        if (fighter.action_data[0] >= 15) {
            fighter.TrackOpponent(10.0f, -10.0f);
            params[0] = fighter.aim_angle;
            params[1] = 20.0f;
            params[2] = 0;
            fighter.Spawn(801, fighter.position.x + 71 * fighter.direction,
                          fighter.position.y + 107, fighter.direction, 1, params, 3);
        } else if (fighter.action_data[0] == 0) {
            fighter.TrackOpponent(10.0f, -10.0f);
            params[0] = fighter.aim_angle;
            params[1] = 20.0f;
            params[2] = 0;
            fighter.Spawn(801, fighter.position.x + 71 * fighter.direction,
                          fighter.position.y + 107, fighter.direction, 1, params, 3);
        }
    }
}

__forceinline void Shot402(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.Advance()) {
        fighter.SetAction(2);
    }
    if (!fighter.frame_time && fighter.frame == 5) {
        fighter.GainCardGauge(30);
        fighter.SpendSpirit(200, 45);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(0);
        float params[3] = {60.0f, 27.5f, 7.0f};
        fighter.Spawn(802, fighter.position.x + 51 * fighter.direction,
                      fighter.position.y + 36, fighter.direction, 1, params, 3);
    }
}

__forceinline void Shot404(Chirno& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 3) {
        fighter.SetSequence(3);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && !fighter.frame && !fighter.sequence_time) {
            if (!fighter.charging) {
                fighter.NextSequence();
                return;
            }
            fighter.CreateEffect(62, fighter.position.x + 7 * fighter.direction,
                                 fighter.position.y + 110, fighter.direction, 1);
        }
        ++fighter.action_data[0];
        if (!fighter.charging && fighter.sequence_time >= 15) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 75) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 1) {
            fighter.PlayCharacterSound(0);
            fighter.GainCardGauge(30);
            fighter.SpendSpirit(200, 45);
            fighter.collision = AttackObject::kHitContact;
            float params[3] = {0, 0, 1};
            fighter.Spawn(800, fighter.position.x + 71 * fighter.direction,
                          fighter.position.y + 107, fighter.direction, 1, params, 3);
            fighter.TrackOpponent(15.0f, -15.0f);
            if (fighter.action_data[0] >= 60) {
                SpawnShotWave(fighter, params, 5, 4.0, 11.0, 20, 12.5, true);
                SpawnShotWave(fighter, params, 4, 5.0, 9.0, 30, 10.0, false);
                return;
            } else if (fighter.action_data[0] >= 15) {
                SpawnShotWave(fighter, params, 6, 4.0, 11.0, 20, 12.5, true);
                return;
            } else if (fighter.action_data[0] == 0) {
                SpawnShotWave(fighter, params, 4, 5.0, 9.0, 30, 10.0, false);
            }
        }
        if (!fighter.frame_time && fighter.frame == 6) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Shot405(Chirno& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 3) {
        fighter.SetSequence(3);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && !fighter.frame && !fighter.sequence_time && !fighter.charging) {
            fighter.NextSequence();
            return;
        }
        ++fighter.action_data[0];
        if (!fighter.charging && fighter.sequence_time >= 15) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 1) {
            fighter.PlayCharacterSound(0);
            fighter.GainCardGauge(30);
            fighter.SpendSpirit(200, 45);
            fighter.collision = AttackObject::kHitContact;
            float params[3];
            if (fighter.action_data[0] >= 15) {
                fighter.TrackOpponent(10.0f, -10.0f);
                params[0] = fighter.aim_angle;
                params[1] = 20.0f;
                params[2] = 0;
                fighter.Spawn(801, fighter.position.x + 71 * fighter.direction,
                              fighter.position.y + 107, fighter.direction, 1, params, 3);
                return;
            } else if (fighter.action_data[0] == 0) {
                fighter.TrackOpponent(10.0f, -10.0f);
                params[0] = fighter.aim_angle;
                params[1] = 20.0f;
                params[2] = 0;
                fighter.Spawn(801, fighter.position.x + 71 * fighter.direction,
                              fighter.position.y + 107, fighter.direction, 1, params, 3);
            }
        }
        if (!fighter.frame_time && fighter.frame == 6) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Shot406(Chirno& fighter) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 1) {
        fighter.SetSequence(1);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 5) {
            fighter.GainCardGauge(30);
            fighter.SpendSpirit(200, 45);
            fighter.collision = AttackObject::kHitContact;
            fighter.PlayCharacterSound(0);
            float params[3] = {60.0f, 27.5f, 7.0f};
            fighter.Spawn(802, fighter.position.x + 43 * fighter.direction,
                          fighter.position.y + 96, fighter.direction, 1, params, 3);
        }
        if (!fighter.frame_time && fighter.frame == 7) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Shot408(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence >= 1) {
        BrakeForward(fighter, 0.35);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 3 == 0) {
            float params[3] = {static_cast<float>(RandomRange(90)) - 45.0,
                               static_cast<float>(RandomRange(5)) + 20.0, 1.0f};
            fighter.Spawn(848, fighter.position.x + 58 * fighter.direction,
                          fighter.position.y + 107, fighter.direction, 1, params, 3);
        }
        if (fighter.sequence_time % 6 == 0) {
            fighter.PlayCharacterSound(53);
        }
        if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] >= 5 &&
            fighter.collision_limit > 0) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    AdvanceOrIdle(fighter);
}

__forceinline void Shot409(Chirno& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.SetAction(10);
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        return;
    }
    AdvanceOrFall(fighter);
}

__forceinline void Shot410(Chirno& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(0);
        return;
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        float params[3] = {0, 27.5f, 0};
        fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 120, fighter.direction, 1, params, 3);
        params[0] = 40.0f;
        fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 120, fighter.direction, 1, params, 3);
        params[0] = -40.0f;
        fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 120, fighter.direction, 1, params, 3);
        fighter.PlayCharacterSound(2);
        fighter.SpendSpirit(200, 60);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        for (float i = 0; i < 12; ++i) {
            params[0] = i * 30.0;
            params[1] = Sin(-params[0]) * 20.0 + 7.0;
            params[2] = 4.0f;
            fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, params, 3);
        }
    }
}

__forceinline void Shot411(Chirno& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(0);
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(2);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 60);
        float params[3] = {0, 40.0f, 0};
        fighter.Spawn(806, fighter.position.x + 68 * fighter.direction,
                      fighter.position.y + 108, fighter.direction, 1, params, 3);
        for (float i = 0; i < 12; ++i) {
            params[0] = i * 30.0;
            params[1] = Sin(-params[0]) * 20.0 + 7.0;
            params[2] = 4.0f;
            fighter.Spawn(806, fighter.position.x + 68 * fighter.direction,
                          fighter.position.y + 108, fighter.direction, 1, params, 3);
        }
    }
}

__forceinline void Shot412(Chirno& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 1) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(808,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                      params, 3);
    }
    if (fighter.sequence == 1 && (!fighter.charging || fighter.sequence_time >= 40)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 1) {
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
    }
}

__forceinline void Shot414Body(Chirno& fighter) {
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 3) {
            float params[3] = {0, 27.5f, 0};
            fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, params, 3);
            params[0] = 40.0f;
            fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, params, 3);
            params[0] = -40.0f;
            fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, params, 3);
            fighter.PlayCharacterSound(2);
            fighter.SpendSpirit(200, 60);
            fighter.collision = AttackObject::kHitContact;
            fighter.GainCardGauge(50);
            for (float i = 0; i < 12; ++i) {
                params[0] = i * 30.0;
                params[1] = Sin(-params[0]) * 20.0 + 7.0;
                params[2] = 4.0f;
                fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                              fighter.position.y + 120, fighter.direction, 1, params, 3);
            }
        }
        if (!fighter.frame_time && fighter.frame == 12) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Shot415(Chirno& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.SetSequence(2);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || EnteredSequence(fighter, 2)) {
        fighter.SetAction(9);
        return;
    }
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 3) {
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(2);
            fighter.collision = AttackObject::kHitContact;
            fighter.SpendSpirit(200, 60);
            float params[3] = {0, 40.0f, 0};
            fighter.Spawn(806, fighter.position.x + 68 * fighter.direction,
                          fighter.position.y + 108, fighter.direction, 1, params, 3);
            for (float i = 0; i < 12; ++i) {
                params[0] = i * 30.0;
                params[1] = Sin(-params[0]) * 20.0 + 7.0;
                params[2] = 4.0f;
                fighter.Spawn(806, fighter.position.x + 68 * fighter.direction,
                              fighter.position.y + 108, fighter.direction, 1, params, 3);
            }
        }
        if (!fighter.frame_time && fighter.frame == 13) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Shot416Body(Chirno& fighter) {
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 1) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(808,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                      params, 3);
    }
    if (fighter.sequence == 1 && (!fighter.charging || fighter.sequence_time >= 40)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 1) {
            fighter.collision = AttackObject::kHitContact;
            fighter.SpendSpirit(200, 60);
            fighter.GainCardGauge(50);
        }
        if (!fighter.frame_time && fighter.frame == 6) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Shot418(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.frame >= 2) {
        fighter.speed.x -= 0.5;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.frame_time && fighter.frame == 1) {
        float params[3] = {0, 0, 7.0f};
        fighter.Spawn(848,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                      params, 3);
    }
    if (!fighter.frame_time && fighter.frame == 2) {
        fighter.PlayCommonSound(29);
        fighter.preserve_speed = false;
    }
}

} // namespace chirno_update
