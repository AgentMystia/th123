#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/chirno.h"
#include "fighters/spell_update.h"

namespace chirno_update {

using namespace action_update;

__forceinline void Spell600(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 3) {
        fighter.SetSpellBackground(0, 2);
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 1) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(850, fighter.position.x, fighter.position.y + 220,
                      fighter.direction, 1, params, 3);
    }
    if (EnteredSequence(fighter, 1)) {
        CastSpell(fighter, 0, 220);
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time > 90) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time < 60 && fighter.sequence_time % 3 == 0) {
            fighter.PlayCharacterSound(5);
            float params[3] = {static_cast<float>(RandomRange(30)) - 15.0, 40.0f, 5.0f};
            fighter.Spawn(850, fighter.position.x + 65 * fighter.direction,
                          fighter.position.y + 117, fighter.direction, 1, params, 3);
            params[2] = 4.0f;
            fighter.Spawn(850, fighter.position.x + 65 * fighter.direction,
                          fighter.position.y + 117, fighter.direction, 1, params, 3);
        }
    }
}

__forceinline void Spell650(Chirno& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (fighter.sequence <= 3) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(9);
        return;
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 1) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(850, fighter.position.x, fighter.position.y + 220,
                      fighter.direction, 1, params, 3);
    }
    if (EnteredSequence(fighter, 1)) {
        CastSpell(fighter, 0, 220);
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time <= 90) {
            if (fighter.sequence_time < 60 && fighter.sequence_time % 3 == 0) {
                fighter.PlayCharacterSound(5);
                float params[3] = {static_cast<float>(RandomRange(30)) - 15.0, 40.0f, 5.0f};
                fighter.Spawn(850, fighter.position.x + 65 * fighter.direction,
                              fighter.position.y + 117, fighter.direction, 1, params, 3);
                params[2] = 4.0f;
                fighter.Spawn(850, fighter.position.x + 65 * fighter.direction,
                              fighter.position.y + 117, fighter.direction, 1, params, 3);
            }
        } else {
            fighter.gravity.y = 0.5f;
            fighter.NextSequence();
            return;
        }
    }
}

__forceinline void Spell601(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, 0, 195);
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.PlayCharacterSound(100);
        float params[3] = {0, 0, 10.0f};
        fighter.Spawn(851, fighter.position.x + 100 * fighter.direction,
                      fighter.GroundHeight(), fighter.direction, 1, params, 3);
        fighter.Spawn(851, fighter.position.x + 100 * fighter.direction,
                      fighter.GroundHeight(), -fighter.direction, 1, params, 3);
    }
}

__forceinline void SpawnFrostNova(Chirno& fighter) {
    fighter.PlayCharacterSound(101);
    float params[3] = {0, 4.5f, 1.0f};
    fighter.Spawn(852, fighter.position.x + 30 * fighter.direction,
                  fighter.position.y + 120, fighter.direction, 1, params, 3);
    for (float i = 0; i < 12; ++i) {
        params[0] = i * 30.0;
        params[1] = Sin(-params[0]) * 20.0 + 7.0;
        params[2] = 4.0f;
        fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 120, fighter.direction, 1, params, 3);
    }
}

__forceinline void Spell602(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.frame_time && fighter.frame == 3) {
        CastWithTimeStop(fighter, 20, 100);
    }
    if (!fighter.frame_time && fighter.frame == 5) {
        SpawnFrostNova(fighter);
    }
}

__forceinline void Spell652(Chirno& fighter) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(1);
            return;
        }
    }
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 3) {
            CastWithTimeStop(fighter, 20, 100);
        }
        if (!fighter.frame_time && fighter.frame == 5) {
            SpawnFrostNova(fighter);
        }
        if (!fighter.frame_time && fighter.frame == 14) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Spell603(Chirno& fighter) {
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    if (fighter.action_data[0] % 2 == 0 && fighter.sequence <= 3 && !fighter.time_stop) {
        float params[3] = {static_cast<float>(RandomRange(360)),
                           static_cast<float>(RandomRange(2)) + 6.0, 2.0f};
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 3) {
        if (!fighter.time_stop) {
            float params[3] = {static_cast<float>(RandomRange(360)),
                               static_cast<float>(RandomRange(5)) + 10.0, 3.0f};
            fighter.Spawn(817, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, params, 3);
        }
        if (fighter.collision == AttackObject::kHitContact) {
            fighter.Stop();
            fighter.SetSequence(5);
            return;
        } else if (fighter.collision != AttackObject::kNoContact) {
            fighter.speed.x = -4.0f;
            fighter.speed.y = 7.0f;
            fighter.gravity.y = 0.4f;
            fighter.SetSequence(6);
            return;
        }
    }
    if (fighter.sequence == 5) {
        float params[3] = {static_cast<float>(RandomRange(360)),
                           static_cast<float>(RandomRange(4)) + 10.0, 2.0f};
        fighter.Spawn(817, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 65, fighter.direction, 1, params, 3);
        params[0] = static_cast<float>(RandomRange(360));
        params[1] = static_cast<float>(RandomRange(5)) + 15.0;
        params[2] = 3.0f;
        fighter.Spawn(817, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 65, fighter.direction, 1, params, 3);
        if (fighter.collision != AttackObject::kNoContact) {
            fighter.action_data[2] = 0;
            if (++fighter.action_data[1] >= 4) {
                fighter.action_data[1] = 0;
                fighter.collision = AttackObject::kNoContact;
                fighter.collision_limit = 1;
            }
        }
        ++fighter.action_data[2];
        if (fighter.action_data[2] >= 5 || fighter.sequence_time >= 60) {
            fighter.speed.x = -4.0f;
            fighter.speed.y = 7.0f;
            fighter.gravity.y = 0.4f;
            fighter.SetSequence(6);
            return;
        }
    }
    ++fighter.action_data[0];
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.speed.x = 0;
        fighter.speed.y = 18.5f;
        fighter.gravity.y = 0.5f;
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 3) {
        fighter.Stop();
        CastWithTimeStop(fighter, 10, 116);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(12);
        fighter.collision_limit = 1;
        fighter.collision = AttackObject::kNoContact;
        fighter.speed.x = 25.0f;
        fighter.speed.y = -25.0f;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(0);
    }
}

__forceinline void SpawnIceColumnBurst(Chirno& fighter) {
    fighter.action_data[0] = 1;
    fighter.PlayCharacterSound(100);
    float params[3] = {0, 0, 12.0f};
    fighter.Spawn(854, fighter.position.x - 7 * fighter.direction,
                  fighter.position.y + 115, fighter.direction, 1, params, 3);
    params[2] = 13.0f;
    fighter.Spawn(854, fighter.position.x - 7 * fighter.direction,
                  fighter.position.y + 115, fighter.direction, 1, params, 3);
    params[1] = 0.075f;
    params[2] = 14.0f;
    fighter.Spawn(854, 320.0f, 480.0f, 1, 1, params, 3);
    fighter.ShakeCamera(8.0f);
}

__forceinline void Spell604(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 4) {
        CastWithTimeStop(fighter, 0, 300);
        float params[3] = {0, 0, 0};
        fighter.Spawn(854, fighter.position.x, fighter.position.y + 300,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 90) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 10) {
        SpawnIceColumnBurst(fighter);
    }
}

__forceinline void Spell654(Chirno& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence <= 2) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.Advance()) {
        fighter.SetAction(3);
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 4) {
        CastWithTimeStop(fighter, 0, 300);
        float params[3] = {0, 0, 0};
        fighter.Spawn(854, fighter.position.x, fighter.position.y + 300,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 90) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 10) {
            SpawnIceColumnBurst(fighter);
        }
        if (!fighter.frame_time && fighter.frame == 24) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void SpawnDiamondDustRing(Chirno& fighter) {
    fighter.PlayCharacterSound(103);
    float params[3];
    for (float i = 0; i < 12; ++i) {
        params[0] = i * 30.0 + 15.0;
        params[1] = 25.0f;
        params[2] = 5.0f;
        fighter.Spawn(855,
                      fighter.position.x + Cos(-params[0]) * 80.0 * fighter.direction,
                      Sin(-params[0]) * 20.0 + fighter.position.y + 100.0,
                      fighter.direction, 1, params, 3);
        params[2] = 4.0f;
        fighter.Spawn(855,
                      fighter.position.x + Cos(-params[0]) * 80.0 * fighter.direction,
                      Sin(-params[0]) * 20.0 + fighter.position.y + 100.0,
                      fighter.direction, 1, params, 3);
    }
}

__forceinline void Spell605(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence < 4) {
        fighter.SetSpellBackground(0, 2);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, 0, 115);
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time <= 40 && fighter.sequence_time % 17 == 0) {
            SpawnDiamondDustRing(fighter);
        }
        if (fighter.sequence_time >= 44) {
            fighter.NextSequence();
        }
    }
}

__forceinline void Spell655(Chirno& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
        if (fighter.sequence < 4) {
            fighter.SetSpellBackground(0, 2);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(9);
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, 0, 115);
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time <= 40 && fighter.sequence_time % 17 == 0) {
            SpawnDiamondDustRing(fighter);
        }
        if (fighter.sequence_time >= 44) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4 && !fighter.frame_time && fighter.frame == 6) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void Spell606(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence < 5) {
        fighter.SetSpellBackground(0, 2);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, 0, 115);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(104);
        float params[3] = {0, 0, 0};
        fighter.Spawn(856, fighter.position.x, fighter.position.y + 115,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 150) {
        fighter.NextSequence();
    }
}

__forceinline void Spell607(Chirno& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 3) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence == 1) {
        fighter.action_values[1] *= 0.92f;
        if (fighter.action_values[1] < 1.0f) {
            fighter.action_values[1] = 1.0f;
        }
        fighter.SetVelocity(fighter.action_values[0], fighter.action_values[1]);
    }
    if (fighter.sequence == 3 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            float params[3] = {0, 0, 0};
            fighter.Spawn(858, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, params, 3);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        CastWithTimeStop(fighter, -30, 130);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.action_values[0] = -60.0f;
        fighter.action_values[1] = 30.0f;
        fighter.SetVelocity(fighter.action_values[0], fighter.action_values[1]);
        float params[3] = {0, 0, 7.0f};
        fighter.Spawn(857, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 10 == 0) {
            fighter.PlayCharacterSound(105);
        }
        if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] >= 10) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
        if (fighter.sequence_time >= 48) {
            fighter.NextSequence();
            fighter.speed.x = 0;
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            float params[3] = {0, 0, 9.0f};
            fighter.Spawn(857, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, params, 3);
            return;
        }
        float params[3] = {0, 0, 6.0f};
        fighter.Spawn(857,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.position.y - fighter.attack_frame->effect_y + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.direction, 1, params, 3);
        params[1] = 3.0f;
        fighter.Spawn(857,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.position.y - fighter.attack_frame->effect_y + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.direction, 1, params, 3);
        params[1] = 4.0f;
        fighter.Spawn(857,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x + 20.0 - static_cast<float>(RandomRange(40)),
                      fighter.position.y - fighter.attack_frame->effect_y + 20.0 - static_cast<float>(RandomRange(40)),
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 1) {
            fighter.PlayCharacterSound(106);
            fighter.ShakeCamera(10.0f);
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
        }
        if (!fighter.frame_time && fighter.frame == 11) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Spell608(Chirno& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            float params[3] = {0, 0, 0};
            fighter.Spawn(858, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, params, 3);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        CastWithTimeStop(fighter, -30, 130);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 4.0f;
        fighter.speed.y = 40.0f;
        fighter.gravity.y = 5.0f;
    }
    if (fighter.sequence == 1) {
        float params[3] = {0, 0, 6.0f};
        fighter.Spawn(858,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.position.y - fighter.attack_frame->effect_y + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.direction, 1, params, 3);
        params[1] = 3.0f;
        fighter.Spawn(858,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.position.y - fighter.attack_frame->effect_y + 40.0 - static_cast<float>(RandomRange(80)),
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 1) {
        fighter.PlayCharacterSound(107);
        fighter.ShakeCamera(10.0f);
    }
}

__forceinline void Spell610(Chirno& fighter, bool airborne) {
    if (!airborne) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(0, 2);
    if (fighter.effect_timer != 0) {
        fighter.effect_timer = 180;
    }
    if (fighter.Advance()) {
        fighter.SetAction(airborne ? 9 : 0);
        if (airborne) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        CastWithTimeStop(fighter, 0, 125);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(108);
        fighter.effect_timer = 180;
        float params[3] = {0, 0, 0};
        fighter.Spawn(860, fighter.position.x, fighter.position.y + 110,
                      fighter.direction, -1, params, 3);
    }
}

__forceinline void Spell613(Chirno& fighter, bool airborne) {
    fighter.SetSpellBackground(0, 2);
    if (!airborne) {
        fighter.CheckLedge();
    }
    if (fighter.Advance()) {
        fighter.SetAction(airborne ? 9 : 0);
        if (airborne) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, 0, 215);
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.PlayCharacterSound(109);
        float params[3] = {0, 35.0f, 0};
        fighter.Spawn(863,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, params, 3);
        params[0] = -30.0f;
        fighter.Spawn(863,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, params, 3);
        params[0] = 30.0f;
        fighter.Spawn(863,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
    }
}

__forceinline void Spell695(Chirno& fighter) {
    SystemCard(fighter, 3);
}

__forceinline void Spell696(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.frame > 5) {
        fighter.speed.x -= 3.0;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.frame_time && fighter.frame == 4) {
        fighter.speed.x = 15.0f;
    }
    if (!fighter.frame_time && fighter.frame == 5) {
        fighter.PlayCommonSound(29);
        fighter.preserve_speed = false;
    }
    if (!fighter.frame_time && fighter.frame == 6) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(990,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, params, 3);
    }
}

} // namespace chirno_update
