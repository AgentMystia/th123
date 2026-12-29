#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/meirin.h"
#include "fighters/meirin_update.h"
#include "fighters/spell_update.h"

namespace meirin_update {

using namespace action_update;

__forceinline void SpawnMirror(Meirin& fighter, short action) {
    float parameters[] = {0, 0, 0};
    fighter.Spawn(action, fighter.position.x, fighter.position.y,
                  -fighter.direction, 1, parameters, 3);
}

__forceinline void SpellRing(Meirin& fighter, bool grounded) {
    float parameters[3];
    parameters[2] = 1;
    parameters[1] = grounded ? 30.0f : 15.0f;
    const float offset = grounded ? static_cast<float>(RandomRange(360)) : 0.0f;
    for (float i = 0; i < 8; ++i) {
        if (grounded) {
            parameters[0] = i * 45 + 22.5f + offset;
        } else {
            parameters[0] = i * 45 + 22.5f;
        }
        fighter.Spawn(grounded ? 851 : 850, fighter.position.x,
                      grounded ? fighter.GroundHeight() : fighter.position.y,
                      fighter.direction, 1 - 2 * (Sin(parameters[0]) >= 0), parameters, 3);
    }
}

__forceinline void RearmAfterHit(Meirin& fighter, int delay) {
    if (fighter.collision != AttackObject::kNoContact) {
        ++fighter.action_data[0];
        if (fighter.action_data[0] >= delay) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
        }
    }
}

__forceinline void GroundSpin(Meirin& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 1) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time > 60) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time % 16 == 0) {
            SpawnMirror(fighter, 850);
        }
        if (fighter.sequence_time % 25 == 0) {
            SpellRing(fighter, false);
        }
        RearmAfterHit(fighter, 6);
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 0.1f);
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        CastSpell(fighter, -13, 74);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(100);
        fighter.speed.x = 3;
    }
}

__forceinline void SpawnSpiral(Meirin& fighter) {
    fighter.action_values[2] = static_cast<float>(RandomRange(200)) + 100;
    float parameters[] = {fighter.action_values[1], 3, fighter.action_values[0] + 2};
    fighter.Spawn(851,
                  fighter.position.x + fighter.direction *
                      (Cos(-fighter.action_values[1]) * fighter.action_values[2]),
                  fighter.position.y + 150 +
                      Sin(-fighter.action_values[1]) * (fighter.action_values[2] * 0.25f),
                  fighter.direction, 1 - 2 * (Sin(fighter.action_values[1]) >= 0), parameters, 3);
    parameters[0] = -fighter.action_values[1];
    fighter.action_values[2] = static_cast<float>(RandomRange(250)) + 200;
    fighter.Spawn(851,
                  fighter.position.x + fighter.direction *
                      (Cos(fighter.action_values[1]) * fighter.action_values[2]),
                  fighter.position.y + 150 +
                      Sin(fighter.action_values[1]) * (fighter.action_values[2] * 0.25f),
                  fighter.direction, 1 - 2 * (Sin(-fighter.action_values[1]) >= 0), parameters, 3);
    fighter.action_values[1] -= 30;
    ++fighter.action_values[0];
    if (fighter.action_values[0] > 6) {
        fighter.action_values[0] -= 7;
    }
}

__forceinline void AirSpin(Meirin& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (fighter.sequence <= 2) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (fighter.sequence == 1 && fighter.sequence_time % 6 == 0) {
            SpellRing(fighter, true);
        }
        if (fighter.sequence_time > 120 && fighter.sequence == 2) {
            fighter.gravity.y = 0.2f;
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time % 2 == 0) {
            SpawnSpiral(fighter);
        }
        if (fighter.sequence_time % 16 == 0) {
            SpawnMirror(fighter, 851);
        }
        RearmAfterHit(fighter, 4);
        fighter.speed.y -= 0.5f;
        if (fighter.speed.y < 2) {
            fighter.speed.y = 2;
        }
    }
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(5);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        CastSpell(fighter, -13, 74);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(101);
        fighter.speed.y = 12.5f;
    }
}

__forceinline void LaunchSpell(Meirin& fighter, short id, int sound, int sequence, int frame) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.pending_time_stop = 40;
        fighter.PlayCommonSound(23);
        fighter.PlayCharacterSound(sound);
        fighter.CreateEffect(
            115, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
            fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
        SpendSpellCard(fighter);
        SpawnAtEffectPoint(fighter, id, 0);
    }
    if (fighter.sequence == sequence && EnteredFrame(fighter, frame)) {
        fighter.PlayCharacterSound(sound + 1);
    }
}

__forceinline void ImpactChain(Meirin& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1 && EnteredFrame(fighter, 8)) {
        fighter.speed.x = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (fighter.collision == AttackObject::kHitContact) {
            fighter.NextSequence();
            ResetContact(fighter);
            return;
        }
        if (EnteredFrame(fighter, 3)) {
            CastAtAnchor(fighter, true);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.PlayCharacterSound(106);
            float parameters[] = {0, 0, 0};
            EmitAtFrame(fighter, 855, parameters);
            parameters[2] = 1;
            EmitAtFrame(fighter, 855, parameters);
            fighter.CreateEffect(58, fighter.position.x + fighter.direction * 75,
                                 fighter.position.y, fighter.direction, -1);
            fighter.ShakeCamera(10);
        }
    }
    if (EnteredSequence(fighter, 1) && fighter.collision != AttackObject::kHitContact) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 8)) {
        fighter.speed.x = 100;
        fighter.PlayCharacterSound(106);
        float parameters[] = {-60, 0, 0};
        EmitAtFrame(fighter, 855, parameters);
        parameters[2] = 1;
        EmitAtFrame(fighter, 855, parameters);
        parameters[2] = 2;
        EmitAtFrame(fighter, 855, parameters);
        fighter.CreateEffect(58, fighter.position.x + fighter.direction * 100,
                             fighter.position.y, fighter.direction, -1);
        fighter.ShakeCamera(10);
    }
    if (EnteredSequence(fighter, 2)) {
        if (fighter.collision == AttackObject::kNoContact) {
            fighter.SetAction(Character::kIdle);
            return;
        }
        ResetContact(fighter);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(107);
        float parameters[] = {-45, 0, 0};
        EmitAtFrame(fighter, 855, parameters);
        parameters[2] = 1;
        EmitAtFrame(fighter, 855, parameters);
        parameters[2] = 2;
        EmitAtFrame(fighter, 855, parameters);
        for (float i = 0; i < 20; ++i) {
            parameters[0] = i * 18;
            parameters[1] = 65;
            parameters[2] = 4;
            ImpactRay(fighter, parameters);
        }
        parameters[2] = 1;
        parameters[1] = 30;
        const float offset = static_cast<float>(RandomRange(360));
        for (float i = 0; i < 8; ++i) {
            parameters[0] = i * 45 + 22.5f + offset;
            fighter.Spawn(851, fighter.position.x, fighter.position.y, fighter.direction,
                          1 - 2 * (Sin(parameters[0]) >= 0), parameters, 3);
        }
    }
}

__forceinline void EmitVolley(Meirin& fighter, float (&parameters)[4]) {
    fighter.Spawn(856, fighter.position.x + fighter.direction * (40 + Cos(-parameters[0]) * 20),
                  fighter.position.y + 115 + Sin(-parameters[0]) * 20,
                  fighter.direction, 1, parameters, 4);
}

__forceinline void WalkingVolley(Meirin& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 2)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 20 == 0) {
            fighter.CreateEffect(127, fighter.position.x + 0, fighter.position.y,
                                 fighter.direction, -1);
        }
        if (fighter.direction * fighter.input.horizontal > 0) {
            fighter.speed.x = 2;
        }
        if (fighter.direction * fighter.input.horizontal < 0) {
            fighter.speed.x = -2;
        }
        if (fighter.input.horizontal == 0) {
            fighter.speed.x = 0;
        }
        RearmAfterHit(fighter, 6);
        if (!fighter.frame_time) {
            fighter.PlayCharacterSound(108);
            float parameters[4];
            parameters[0] = Sin(fighter.action_values[0] * 25) * 45 + RandomRange(18) - 9;
            parameters[1] = 15;
            parameters[2] = 14;
            parameters[3] = static_cast<float>(static_cast<int>(fighter.action_values[0]) % 7);
            EmitVolley(fighter, parameters);
            parameters[0] = RandomRange(18) - Sin(fighter.action_values[0] * 25) * 45 - 9;
            EmitVolley(fighter, parameters);
            ++fighter.action_values[0];
        }
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            fighter.speed.x = 0;
        }
    }
}

__forceinline void KickFlash(Meirin& fighter, float (&parameters)[3]) {
    fighter.Spawn(857, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, -1, parameters, 3);
}

__forceinline void KickStartup(Meirin& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            CastAtAnchor(fighter, true);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.speed.x = 48;
        }
        if (fighter.frame_time == 0 && fighter.frame == 6) {
            fighter.speed.x = 48;
            fighter.ShakeCamera(10);
            fighter.PlayCharacterSound(111);
            float parameters[] = {0, 0.5f, 2};
            KickFlash(fighter, parameters);
            parameters[2] = 4;
            KickFlash(fighter, parameters);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(112);
        fighter.action_values[0] = 30;
        fighter.collision = AttackObject::kNoContact;
        fighter.collision_limit = 1;
        float parameters[] = {0, 0, 0};
        fighter.Spawn(857, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        parameters[2] = 1;
        fighter.Spawn(857, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
}

__forceinline void EaseOutKick(Meirin& fighter, short sequence) {
    fighter.speed.x *= 0.25f;
    fighter.speed.y *= 0.5f;
    fighter.gravity.y = 0.5f;
    fighter.SetSequence(sequence);
}

__forceinline void SustainedKick(Meirin& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 5)) {
            fighter.speed.x = 0;
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.speed.x = 0;
        }
    }
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    KickStartup(fighter);

    if (fighter.sequence == 1) {
        fighter.SetVelocity(-25, fighter.action_values[0]);
        if (fighter.collision != AttackObject::kNoContact && !fighter.action_data[0]) {
            fighter.action_data[0] = 1;
            fighter.action_values[0] = 1.5f;
            fighter.collision_limit = 16;
        }
        float parameters[3];
        if (fighter.action_data[0] == 1) {
            if (fighter.collision != AttackObject::kNoContact) {
                if (++fighter.action_data[1] >= 4) {
                    fighter.collision = AttackObject::kNoContact;
                    ++fighter.action_data[2];
                    fighter.action_data[1] = 0;
                    if (fighter.collision_limit <= 0) {
                        fighter.collision_limit = 1;
                        fighter.NextSequence();
                        for (float i = 0; i < 30; ++i) {
                            parameters[0] = i * 12;
                            parameters[1] = 40;
                            parameters[2] = 4;
                            ImpactRay(fighter, parameters);
                        }
                        fighter.action_values[0] = 40;
                    }
                }
            } else if (++fighter.action_data[1] >= 10) {
                EaseOutKick(fighter, 2);
                fighter.collision_limit = 0;
                fighter.action_values[0] = 40;
                return;
            }
        }
        if (fighter.sequence_time >= 20 && !fighter.action_data[0]) {
            EaseOutKick(fighter, 3);
            return;
        }
        parameters[0] = static_cast<float>(RandomRange(360));
        parameters[1] = 10;
        parameters[2] = 4;
        ImpactRay(fighter, parameters);
    }
    if (fighter.sequence == 2) {
        float parameters[] = {static_cast<float>(RandomRange(360)), 10, 4};
        ImpactRay(fighter, parameters);
        fighter.action_values[0] -= 1;
        if (fighter.action_values[0] <= 10) {
            fighter.speed.x *= 0.5f;
            fighter.speed.y *= 0.5f;
            fighter.gravity.y = 0.5f;
            fighter.NextSequence();
            return;
        }
        fighter.SetVelocity(-25, fighter.action_values[0]);
    }
}

__forceinline bool WithinReach(Meirin& fighter) {
    if (fighter.direction == 1 && fighter.position.x < fighter.opponent->position.x &&
        fighter.opponent->position.x - fighter.position.x <= 200) {
        return true;
    }
    if (fighter.direction == -1 && fighter.position.x > fighter.opponent->position.x &&
        fighter.position.x - fighter.opponent->position.x <= 200) {
        return true;
    }
    return false;
}

__forceinline void CaptureOpponent(Meirin& fighter) {
    float parameters[] = {0, 0.5f, 3};
    EmitAtFrame(fighter, 859, parameters);
    for (float i = 0; i < 20; ++i) {
        parameters[0] = i * 18;
        parameters[1] = 30;
        parameters[2] = 4;
        EmitAtFrame(fighter, 859, parameters);
    }
    fighter.opponent->recovery_delay = 6000;
    fighter.opponent->Stop();
    fighter.opponent->SetAction(102);
    fighter.PlayCharacterSound(113);
    fighter.NextSequence();
}

template<int Count>
__forceinline void AtOpponent(Meirin& fighter, float (&parameters)[Count]) {
    fighter.Spawn(859, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                  fighter.direction, 1, parameters, Count);
}

__forceinline void ThrowOpponent(Meirin& fighter) {
    float damage = 4500;
    if (fighter.weather == Character::kShortenOnCardUse) {
        damage *= 1.25f;
    }
    fighter.ApplyDamage(static_cast<int>(damage), 750, 1, true);
    fighter.opponent->limit = 100;
    fighter.opponent->knockback.x = 0;
    fighter.opponent->knockback.y = 25;
    fighter.opponent->recovery_delay = 6000;
    fighter.opponent->SetAction(77);
    fighter.CreateEffect(4, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                         fighter.direction, 1);
    fighter.NextSequence();
    fighter.ShakeCamera(20);
    fighter.PlayCharacterSound(115);
    float parameters[] = {0, 0.2f, 5};
    AtOpponent(fighter, parameters);
    for (int i = 0; i < 25; ++i) {
        parameters[0] = static_cast<float>(RandomRange(360));
        parameters[1] = static_cast<float>(RandomRange(40)) + 12.5f;
        parameters[2] = 7;
        AtOpponent(fighter, parameters);
    }
}

__forceinline void CaptureSpell(Meirin& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        CastAtAnchor(fighter, true);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 17.5f;
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time >= 30 || WithinReach(fighter)) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 3)) {
            SkillFlash(fighter, -1);
        }
        if (fighter.collision == AttackObject::kHitContact) {
            CaptureOpponent(fighter);
            return;
        }
        BrakeForward(fighter, 0.75f);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time == 30) {
            fighter.PlayCharacterSound(114);
            float parameters[] = {0, 0, 6, 0};
            AtOpponent(fighter, parameters);
        }
        if (fighter.sequence_time % 15 == 0 && fighter.action_values[0] < 7 &&
            fighter.sequence_time >= 15) {
            float parameters[] = {fighter.action_values[0] * 360 / 7, 0, 0,
                                  fighter.action_values[0] * 360 / 7};
            AtOpponent(fighter, parameters);
            ++fighter.action_values[0];
        }
        if (fighter.sequence_time == 180) {
            ThrowOpponent(fighter);
            return;
        }
        fighter.action_values[1] += 0.5f;
        BrakeForward(fighter, 0.5f);
    }
}

__forceinline void CounterSpell(Meirin& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 4) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence >= 3) {
        fighter.counter_time = 480;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 2 && fighter.sequence_time % 10 == 0) {
        float parameters[] = {0, fighter.sequence_time * 2.0f, 1};
        fighter.Spawn(861, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
    if (EnteredSequence(fighter, 2)) {
        CastAtAnchor(fighter, true);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(110);
        SkillFlash(fighter, -1);
        fighter.collision = AttackObject::kHitContact;
        float parameters[] = {0, 0, 0};
        fighter.Spawn(861, fighter.position.x, fighter.position.y,
                      fighter.direction, -1, parameters, 3);
        parameters[2] = 2;
        fighter.Spawn(861, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        fighter.forced_counters = 256;
        fighter.counter_time = 480;
        fighter.counter_tint_angle = 0;
    }
}

} // namespace meirin_update
