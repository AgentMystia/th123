#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/utsuho.h"
#include "fighters/spell_update.h"
#include "fighters/utsuho_warning.h"

namespace utsuho_update {

using namespace action_update;

__forceinline void SpendAtAnchor(Utsuho& fighter) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    SpendSpellCard(fighter);
    fighter.CreateEffect(115, fighter.position.x +
                         fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
}

__forceinline void Spell600(Utsuho& fighter, bool air) {
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetTimeStop(60);
        SpellFlash(fighter, 3, 120);
        SpendSpellCard(fighter);
        float args[4];
        utsuho::SpawnWarning(fighter, args, 60);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        float args[] = {air ? 45.0f : 0.0f, 0, 7};
        fighter.Spawn(850, fighter.position.x + (air ? 51 : 85) * fighter.direction,
                      fighter.position.y + (air ? 108 : 136), fighter.direction, 1, args, 3);
        args[2] = 6;
        fighter.Spawn(850, fighter.position.x + (air ? 51 : 23) * fighter.direction,
                      fighter.position.y + (air ? 108 : 136), fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(100);
        fighter.ShakeCamera(5);
        if (air) {
            fighter.speed.x = -5;
            fighter.speed.y = 12.5f;
            fighter.gravity.y = 0.3f;
        }
    }
}

__forceinline void Spell601(Utsuho& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 2) {
        fighter.speed.x += 0.5f;
        if (fighter.speed.x > -1) {
            fighter.speed.x = -1;
        }
        if (fighter.sequence_time % 5 == 0) {
            float args[] = {0, 0, 6};
            SpawnAtAnchor(fighter, 851, args);
        }
        if (fighter.sequence_time % 3 == 0) {
            float args[3];
            args[0] = RandomRange(160) - 80.0f;
            args[1] = RandomRange(45) + 20.0f;
            args[2] = 11;
            SpawnAtAnchor(fighter, 851, args);
        }
        if (fighter.sequence_time >= 120) {
            fighter.speed.x = 0;
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetTimeStop(60);
        fighter.PlayCharacterSound(101);
        SpellFlash(fighter, 114, 137);
        SpendSpellCard(fighter);
        float args[4];
        utsuho::SpawnWarning(fighter, args, 60);
        args[0] = 0;
        args[1] = 0;
        args[2] = 7;
        SpawnAtAnchor(fighter, 851, args);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(102);
        fighter.speed.x = -10;
    }
}

__forceinline void Spawn852(Utsuho& fighter, float* args) {
    fighter.Spawn(852, fighter.position.x + 25 * fighter.direction, fighter.position.y + 150,
                  fighter.direction, 1, args, 3);
}

__forceinline void Spell602(Utsuho& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 10 == 0 && fighter.sequence_time <= 90) {
            float args[] = {0, 0, 5};
            Spawn852(fighter, args);
            fighter.CreateEffect(127, fighter.position.x - 100 * fighter.direction,
                                 fighter.position.y, fighter.direction, -1);
        }
        if (fighter.sequence_time > 120) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 3 && !fighter.frame_time) {
        CastWithTimeStop(fighter, 18, 83);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.Spawn(990, fighter.position.x - 80 * fighter.direction,
                      fighter.position.y + 130, fighter.direction, 1, 0, 0);
        fighter.PlayCharacterSound(11);
        float args[] = {0, 0, 0};
        Spawn852(fighter, args);
        args[2] = 2;
        Spawn852(fighter, args);
        args[2] = 4;
        Spawn852(fighter, args);
    }
}

__forceinline void Spell603(Utsuho& fighter, bool air) {
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        SpendAtAnchor(fighter);
        float args[] = {0, 0, 0};
        fighter.Spawn(853, fighter.position.x + 40 * fighter.direction,
                      fighter.position.y + 320, fighter.direction, 1, args, 3);
        if (!air) {
            fighter.PlayCharacterSound(117);
        }
    }
    if (fighter.sequence == 3) {
        if (EnteredFrame(fighter, 2)) {
            fighter.PlayCharacterSound(103);
        }
        if (air && EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Spell604(Utsuho& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && !fighter.frame_time) {
        if (fighter.frame == 4) {
            CastWithTimeStop(fighter, 0, 111);
        }
        if (EnteredFrame(fighter, 5)) {
            float args[] = {0, 0, 2};
            fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, -1, args, 3);
            args[2] = 3;
            fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, -1, args, 3);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 0)) {
        fighter.PlayCharacterSound(104);
        float args[] = {0, 0, 4};
        fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        for (float i = 0; i < 5; ++i) {
            args[0] = i * 72;
            args[1] = 0;
            args[2] = 0;
            fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, args, 3);
        }
        for (float i = 0; i < 5; ++i) {
            args[0] = i * 72;
            args[1] = 0;
            args[2] = 5;
            fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, args, 3);
        }
    }
}

__forceinline void Spell605(Utsuho& fighter, bool air) {
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 2 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        SpendAtAnchor(fighter);
        float args[] = {0, 0, 4};
        fighter.Spawn(855, fighter.position.x + 40 * fighter.direction,
                      fighter.position.y + 220, fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(105);
    }
    if (EnteredSequence(fighter, 2)) {
        float args[] = {0, 0.4f, 0};
        SpawnAtAnchor(fighter, 855, args);
    }
    if (air && fighter.sequence == 3 && EnteredFrame(fighter, 10)) {
        fighter.gravity.y = 0.5f;
    }
    if (air && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void Spell606(Utsuho& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence < 4) {
        fighter.SetSpellBackground(0, 2);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 1)) {
        float args[] = {0, 0, 4};
        fighter.Spawn(856, fighter.position.x + 40 * fighter.direction,
                      fighter.position.y + 220, fighter.direction, 1, args, 3);
    }
    if (EnteredSequence(fighter, 1)) {
        SpendAtAnchor(fighter);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(107);
        float args[] = {0, 0, 0};
        SpawnAtAnchor(fighter, 856, args);
    }
}

__forceinline void Spell607(Utsuho& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence < 4) {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 90) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
        SpendSpellCard(fighter);
        fighter.CreateEffect(115, fighter.position.x + 17 * fighter.direction,
                             fighter.position.y + 297, fighter.direction, 1);
    }
    if (EnteredSequence(fighter, 3)) {
        float args[] = {0, 0, 8};
        fighter.Spawn(857, fighter.position.x + 82 * fighter.direction,
                      fighter.position.y, fighter.direction, 1, args, 3);
    }
}

__forceinline void Spell608(Utsuho& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1) {
        if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] >= 5) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
        }
        if (fighter.sequence_time >= 6) {
            fighter.speed.x *= 0.5f;
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 0.1f);
    }
    if (fighter.sequence == 3) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < -3) {
            fighter.speed.x = -3;
        }
        if (fighter.sequence_time >= 45) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4) {
        fighter.speed.x += 0.1f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && !fighter.frame_time) {
        if (fighter.frame == 3) {
            fighter.SetTimeStop(40);
            fighter.PlayCommonSound(23);
            SpendSpellCard(fighter);
            fighter.CreateEffect(115, fighter.position.x + 3 * fighter.direction,
                                 fighter.position.y + 120, fighter.direction, 1);
        }
        if (EnteredFrame(fighter, 15)) {
            fighter.PlayCharacterSound(42);
            fighter.speed.x = 17.5f;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        float args[] = {0, 0, 0};
        fighter.Spawn(858, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(110);
        float args[] = {0, 15, 3};
        SpawnAtAnchor(fighter, 858, args);
    }
}

__forceinline void Spell609(Utsuho& fighter, bool air) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
        BrakeForward(fighter, 2);
    } else if (fighter.sequence >= 1) {
        fighter.SetSpellBackground(0, 2);
    }
    if (!air && !fighter.sequence) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        if (fighter.IsLanding()) {
            fighter.SetSequence(4);
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            return;
        }
        if (fighter.collision != AttackObject::kNoContact &&
            fighter.collision != AttackObject::kParried && fighter.collision_limit > 0 &&
            ++fighter.action_data[0] >= 2) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
        fighter.speed.x = fighter.action_values[0] * 18;
        fighter.speed.y = fighter.action_values[0] * -10;
        fighter.action_values[0] += 0.2f;
        if (fighter.action_values[0] > 1) {
            fighter.action_values[0] = 1;
        }
    }
    AdvanceOrIdle(fighter);
    if (!air && !fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            fighter.speed.y = 13.5f;
            fighter.gravity.y = 0.3f;
            for (float i = 0; i < 15; ++i) {
                float args[3];
                args[0] = i * 24 + RandomRange(10);
                args[1] = RandomRange(4) + 12.5f;
                args[2] = 3;
                fighter.Spawn(859, fighter.position.x, fighter.position.y, fighter.direction,
                              1 - 2 * (Sin(-args[0]) > 0), args, 3);
            }
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.UseCard(0, 0, 60);
            fighter.ReduceCardWeather();
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.collision = AttackObject::kNoContact;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        if (air) {
            fighter.UseCard(0, 0, 60);
            fighter.ReduceCardWeather();
        }
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
        fighter.AdvanceWeather();
        fighter.CreateEffect(115, fighter.position.x + 6 * fighter.direction,
                             fighter.position.y + 135, fighter.direction, 1);
        fighter.Stop();
        fighter.collision = AttackObject::kNoContact;
        fighter.collision_limit = 7;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(111);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        float args[] = {0, 0, 0};
        fighter.Spawn(859, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        args[2] = 1;
        fighter.Spawn(859, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
        args[2] = 2;
        fighter.Spawn(859, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
    }
}

__forceinline void Spell658(Utsuho& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.SetSpellBackground(0, 2);
    }
    if (fighter.action_data[0] > 0) {
        if (fighter.sequence <= 3 && fighter.action_data[0] % 4 == 1) {
            fighter.PlayCharacterSound(19);
            float args[4];
            args[0] = RandomRange(40) - 20.0f;
            args[1] = 10;
            args[2] = RandomRange(4);
            args[3] = 0;
            fighter.Spawn(859, fighter.position.x + 25 * fighter.direction,
                          fighter.position.y + 107, fighter.direction, 1, args, 4);
        }
        ++fighter.action_data[0];
    }
    if ((fighter.sequence == 1 && fighter.sequence_time > 40) ||
        (fighter.sequence == 3 && fighter.sequence_time > 40)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(5);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, -23, 106);
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.3f;
    }
}

__forceinline void Spell610(Utsuho& fighter) {
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence >= 3 || fighter.sequence <= 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetAction(Character::kFalling);
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x += 3;
        if (fighter.speed.x > 75) {
            fighter.speed.x = 75;
        }
        fighter.clamp_horizontal = false;
        fighter.clamp_vertical = false;
        if (fighter.WallDirection() * fighter.direction < 0) {
            fighter.strike_immunity = 2;
            fighter.projectile_immunity = 2;
            if ((fighter.position.x > 2280 && fighter.direction > 0) ||
                (fighter.position.x < -800 && fighter.direction < 0)) {
                if (fighter.action_data[0] < 3) {
                    fighter.PlayCharacterSound(112);
                    ++fighter.action_data[0];
                    fighter.collision_limit = 4;
                    fighter.collision = AttackObject::kNoContact;
                    fighter.direction = -fighter.direction;
                } else {
                    fighter.NextSequence();
                    fighter.speed.y = 1;
                    fighter.speed.x = -fighter.speed.x * 0.25f;
                    return;
                }
            }
            if (fighter.action_data[0] < 4) {
                if (fighter.opponent->position.y - fighter.position.y > 50) {
                    fighter.speed.y = 10;
                } else if (fighter.opponent->position.y - fighter.position.y < -50) {
                    fighter.speed.y = -10;
                } else {
                    fighter.speed.y = 0;
                }
                if (fighter.position.y > 480 && fighter.speed.y > 0) {
                    fighter.speed.y = 0;
                }
            }
        } else {
            fighter.speed.y = 0;
        }
        if (fighter.collision != AttackObject::kNoContact &&
            fighter.collision != AttackObject::kParried && ++fighter.action_data[2] >= 2) {
            fighter.action_data[2] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    if (fighter.sequence == 2) {
        if (fighter.WallDirection() * fighter.direction < 0) {
            fighter.strike_immunity = 2;
            fighter.projectile_immunity = 2;
        } else {
            fighter.gravity.y = 0.25f;
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.speed.y < 1) {
                fighter.speed.y = 1;
            }
            fighter.speed.x *= 0.95f;
            fighter.clamp_horizontal = true;
            fighter.clamp_vertical = true;
            if (++fighter.action_data[1] >= 20) {
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetAction(Character::kLand);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            float args[] = {0, 0, 5};
            fighter.Spawn(860, fighter.position.x, fighter.position.y + 120,
                          fighter.direction, 1, args, 3);
            CastWithTimeStop(fighter, 0, 120);
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = 3;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(112);
        float args[] = {90, 0, 0};
        fighter.Spawn(860, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = -90;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(860, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 3;
        fighter.Spawn(860, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(860, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
}

// Both variants round the effect and object origins to float on the x87.
// Keep the zero offsets: the effect subtracts its offset and the object adds it.
__forceinline void Spell611(Utsuho& fighter, bool barrier) {
    if (barrier && fighter.barrier_time) {
        fighter.barrier_time = 600;
    }
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1 && fighter.sequence_time >= 20) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
        fighter.CreateEffect(115, fighter.position.x - 0.0f,
                             fighter.position.y + 110, fighter.direction, 1);
        SpendSpellCard(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        if (barrier) {
            fighter.PlayCharacterSound(16);
        }
        float args[] = {0, 25, 0};
        fighter.Spawn(barrier ? 866 : 861, fighter.position.x + 0.0f,
                      fighter.position.y + 150, fighter.direction, -1, args, 3);
        if (barrier) {
            fighter.barrier_time = 600;
        } else {
            fighter.PlayCharacterSound(113);
        }
    }
}

__forceinline void Spell612(Utsuho& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(0, 2);
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetAction(Character::kLand);
            return;
        }
        AdvanceOrFall(fighter);
    } else {
        AdvanceOrIdle(fighter);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, air ? 5 : 4)) {
            CastWithTimeStop(fighter, 0, 111);
        }
        if (EnteredFrame(fighter, air ? 8 : 7)) {
            fighter.PlayCharacterSound(114);
            float args[] = {0, 0, 5};
            fighter.Spawn(862, 640, 0, fighter.direction, -1, args, 3);
        }
    }
}

__forceinline void Spell613(Utsuho& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastWithTimeStop(fighter, 3, 120);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 0)) {
        float args[] = {0, 10, 0};
        fighter.Spawn(863, fighter.position.x + 20 * fighter.direction,
                      fighter.position.y + 136, fighter.direction, 1, args, 3);
        fighter.ShakeCamera(5);
    }
}

__forceinline void FlashAtAnchor(Utsuho& fighter) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115, fighter.position.x +
                         fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
}

__forceinline void Spell614(Utsuho& fighter) {
    fighter.SetSpellBackground(0, 2);
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 5 || fighter.sequence == 6) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kLand);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        FlashAtAnchor(fighter);
        SpendSpellCard(fighter);
        float args[] = {0, 0, 4};
        fighter.Spawn(864, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, -1, args, 3);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        FlashAtAnchor(fighter);
        float args[] = {0, 2, 3};
        fighter.Spawn(864, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, -1, args, 3);
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        float args[] = {0, 0, 0};
        fighter.Spawn(864, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, -1,
                      args, 3);
        args[2] = 10;
        fighter.Spawn(864, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, -1,
                      args, 3);
        fighter.PlayCharacterSound(116);
    }
    if (fighter.sequence == 4) {
        fighter.glow_intensity -= 5;
        if (fighter.glow_intensity < 0) {
            fighter.glow_intensity = 0;
        }
        if (fighter.sequence_time >= 150) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 5 && EnteredFrame(fighter, 7)) {
        fighter.gravity.y = 0.3f;
    }
}

__forceinline void Spell696(Utsuho& fighter) {
    fighter.CheckLedge();
    if (fighter.frame > 5) {
        BrakeForward(fighter, 3);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 4)) {
        fighter.speed.x = 15;
        float args[] = {0, 0, 0};
        fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
    if (EnteredFrame(fighter, 5)) {
        fighter.PlayCommonSound(29);
        fighter.preserve_speed = false;
    }
}

} // namespace utsuho_update
