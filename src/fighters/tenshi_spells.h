#pragma once

#include "battle/environment.h"
#include "battle/info_manager.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/spell_update.h"
#include "fighters/tenshi.h"

#include <cmath>

namespace tenshi_update {

using namespace action_update;

// Retail evaluates x/y expressions inside both Spawn layer branches (e.g. calling
// GroundHeight() per rock in KeystoneDrop), so keep this as a macro rather than
// binding x/y by value.
#define SpawnRockBurst(fighter_expr, x_expr, y_expr, count_expr, step_expr, speed_expr, type_expr) \
    do {                                                                                           \
        Tenshi& rb_fighter = (fighter_expr);                                                       \
        float rb_args[3];                                                                          \
        rb_args[0] = 0;                                                                            \
        rb_args[1] = (speed_expr);                                                                 \
        rb_args[2] = (type_expr);                                                                  \
        for (float rb_i = 0; rb_i < (count_expr); ++rb_i) {                                        \
            rb_args[0] = rb_i * (step_expr) + RandomRange(30);                                     \
            if (rb_args[0] >= 0 && rb_args[0] <= 180) {                                            \
                rb_fighter.Spawn(848, (x_expr), (y_expr), rb_fighter.direction, 1, rb_args, 3);    \
            } else {                                                                               \
                rb_fighter.Spawn(848, (x_expr), (y_expr), rb_fighter.direction, -1, rb_args, 3);   \
            }                                                                                      \
        }                                                                                          \
    } while (0)

__forceinline void PaySkill(Tenshi& fighter, int delay = 120) {
    fighter.SpendSpirit(200, delay);
    fighter.GainCardGauge(50);
}

__forceinline void CastSpellBack(Tenshi& fighter, int offset, int height) {
    fighter.pending_time_stop = 40;
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115, fighter.position.x - offset * fighter.direction,
                         fighter.position.y + height, fighter.direction, 1);
    SpendSpellCard(fighter);
}

__forceinline void EarthPulse(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 8)) {
            CastSpell(fighter, 0, 190);
        }
        if (EnteredFrame(fighter, 10)) {
            float args[3] = {0, 10, 0};
            fighter.Spawn(850, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
            fighter.Spawn(850, fighter.position.x, fighter.position.y, -fighter.direction, 1, args, 3);
            fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
            fighter.CreateEffect(127, fighter.position.x, fighter.position.y, -fighter.direction, -1);
            fighter.ShakeCamera(10);
        }
    }
}

__forceinline void WorldCreationStrike(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    if (!fighter.sequence && fighter.collision == AttackObject::kHitContact) {
        fighter.opponent->SetAction(102);
        fighter.opponent->Stop();
        fighter.NextSequence();
        float args[3] = {0, 4, 0};
        fighter.Spawn(851, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                      1, 1, args, 3);
        fighter.PlayCharacterSound(51);
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            CastSpell(fighter, 50, 110);
        }
        if (EnteredFrame(fighter, 6)) {
            SpawnRockBurst(fighter, fighter.position.x + 110 * fighter.direction, fighter.position.y,
                           12, 30, 20, 3);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 3)) {
        float damage = 2000.0f;
        if (!fighter.weather_immunity && fighter.weather == 1) {
            damage = 2500.0f;
        }
        fighter.ApplyDamage(static_cast<int>(damage), 800, 1, true);
        fighter.opponent->knockback.x = 24;
        fighter.opponent->knockback.y = 15;
        fighter.opponent->SetAction(74);
        fighter.PlayCharacterSound(52);
        fighter.ShakeCamera(10);
        fighter.opponent->weather_immunity = 1200;
    }
}

__forceinline void RisingRockSlash(Tenshi& fighter) {
    fighter.SetSpellBackground(2, 2);
    if ((!fighter.sequence && fighter.frame <= 3) || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        float args[3];
        args[0] = RandomRange(60) + 80.0f;
        args[1] = RandomRange(10) + 5.0f;
        args[2] = 2;
        fighter.Spawn(852, fighter.position.x + 45 * fighter.direction,
                      fighter.position.y + 166, fighter.direction, 1, args, 3);
        if (fighter.sequence_time % 2 == 0) {
            args[1] = 0.5f;
            args[2] = 3;
            fighter.Spawn(852, fighter.position.x + 45 * fighter.direction,
                          fighter.position.y + 166, fighter.direction, 1, args, 3);
        }
        if (fighter.sequence_time >= 20) {
            fighter.NextSequence();
            fighter.speed.y *= 0.25f;
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        BrakeForward(fighter, 0.25f);
        if (fighter.IsLanding()) {
            fighter.SetSequence(4);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.sequence_time = 0;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            CastSpellBack(fighter, 25, 160);
        }
        if (EnteredFrame(fighter, 9)) {
            float args[3];
            args[0] = 0;
            args[1] = 25;
            args[2] = 3;
            for (float i = 0; i < 18; ++i) {
                args[0] = i * 20 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    fighter.Spawn(848, fighter.position.x + 100 * fighter.direction,
                                  fighter.position.y, fighter.direction, 1, args, 3);
                } else {
                    fighter.Spawn(848, fighter.position.x + 100 * fighter.direction,
                                  fighter.position.y, fighter.direction, -1, args, 3);
                }
            }
            fighter.speed.x = 15;
            fighter.speed.y = 35;
            fighter.gravity.y = 0.5f;
            fighter.PlayCharacterSound(50);
            args[2] = 4;
            fighter.Spawn(852, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
        }
    }
}

__forceinline void QuakeStomp(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 8)) {
            CastSpell(fighter, 0, 190);
        }
        if (EnteredFrame(fighter, 11)) {
            float args[3] = {0, 10, 0};
            fighter.Spawn(853, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
            fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
            fighter.CreateEffect(127, fighter.position.x, fighter.position.y, -fighter.direction, -1);
            fighter.ShakeCamera(3);
            fighter.PlayCharacterSound(10);
            args[1] = 20;
            args[2] = 1;
            for (float i = 0; i < 8; ++i) {
                args[0] = i * 45 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    fighter.Spawn(848, fighter.position.x, fighter.position.y,
                                  fighter.direction, 1, args, 3);
                } else {
                    fighter.Spawn(848, fighter.position.x, fighter.position.y,
                                  fighter.direction, -1, args, 3);
                }
            }
        }
    }
}

__forceinline void ScarletWeatherRapture(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    if (fighter.action_data[0] == 1) {
        fighter.action_values[0] = static_cast<float>(RandomRange(360));
        float args[3] = {fighter.action_values[0] + 180, 300, 3};
        fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            CastSpell(fighter, 50, 110);
            fighter.action_data[0] = 1;
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.action_data[0] = 0;
        }
        if (EnteredFrame(fighter, 6)) {
            if (fighter.action_data[1] == 0) {
                float args[3] = {0, 40, 0};
                fighter.Spawn(854, fighter.position.x + 120 * fighter.direction,
                              fighter.position.y + 90, fighter.direction, 1, args, 3);
            } else {
                if (g_WeatherId != Character::kNoWeather) {
                    g_WeatherTimer = 0;
                }
                float args[3] = {0, 60, 6};
                fighter.Spawn(854, fighter.position.x + 120 * fighter.direction,
                              fighter.position.y + 90, fighter.direction, 1, args, 3);
                for (int i = 0; i < 4; ++i) {
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(5) + 5.0f;
                    args[2] = 7;
                    fighter.Spawn(854, fighter.position.x + 120 * fighter.direction,
                                  fighter.position.y + 90, fighter.direction, 1, args, 3);
                }
            }
#ifdef TH123_MATCH_RETAIL_LAYOUT
            // The retail frame writes only args[2] before the ring loop initializes args[0..1].
            float args[3];
#else
            float args[3] = {0, 0, 0};
#endif
            args[2] = 1;
            fighter.Spawn(854, fighter.position.x + 120 * fighter.direction,
                          fighter.position.y + 90, fighter.direction, 1, args, 3);
            args[1] = 20;
            args[2] = 5;
            for (float i = 0; i < 12; ++i) {
                args[0] = i * 30 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    fighter.Spawn(854, fighter.position.x + 120 * fighter.direction,
                                  fighter.position.y + 90, fighter.direction, 1, args, 3);
                } else {
                    fighter.Spawn(854, fighter.position.x + 120 * fighter.direction,
                                  fighter.position.y + 90, fighter.direction, -1, args, 3);
                }
            }
            fighter.PlayCharacterSound(55);
        }
    }
}

__forceinline void KeystoneDrop(Tenshi& fighter) {
    if ((!fighter.sequence && fighter.frame <= 3) || fighter.sequence == 6) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(2, 2);
    if ((!fighter.sequence || fighter.sequence == 1) && fighter.collision != 0) {
        if (++fighter.action_data[0] >= 6) {
            fighter.action_data[0] = 0;
            fighter.collision = 0;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 20) {
        fighter.NextSequence();
        fighter.speed.y = 0;
        fighter.gravity.y = 1;
        return;
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 30) {
        fighter.NextSequence();
        fighter.speed.y = -50;
        fighter.collision_limit = 1;
        fighter.PlayCharacterSound(53);
        float args[3] = {0, 0, 0};
        fighter.Spawn(855, fighter.position.x, fighter.position.y,
                      fighter.direction, -1, args, 3);
        return;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.position.y <= fighter.GroundHeight() + 150) {
            fighter.Stop();
            fighter.ShakeCamera(20);
            fighter.SetSequence(4);
            fighter.position.y = fighter.GroundHeight() + 150;
            SpawnRockBurst(fighter, fighter.position.x + 100 * fighter.direction,
                           fighter.GroundHeight(), 18, 20, 25, 1);
            fighter.PlayCharacterSound(54);
            return;
        }
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(6);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.sequence_time = 0;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            CastSpell(fighter, -25, 160);
        }
        if (EnteredFrame(fighter, 9)) {
            SpawnRockBurst(fighter, fighter.position.x + 100 * fighter.direction,
                           fighter.position.y, 18, 20, 25, 3);
            fighter.speed.x = 7;
            fighter.speed.y = 35;
            fighter.gravity.y = 0.5f;
            fighter.PlayCharacterSound(50);
        }
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.speed.x = -5;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void CelestialArmor(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence == 1 && fighter.sequence_time >= 36) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.ShakeCamera(10);
        fighter.PlayCharacterSound(57);
        float args[3];
        for (float i = 0; i < 12; ++i) {
            args[0] = i * 30;
            args[1] = 30;
            args[2] = 1;
            if (sinf(args[0]) > 0.0f) {
                fighter.Spawn(856, fighter.position.x, fighter.position.y,
                              fighter.direction, -1, args, 3);
            } else {
                fighter.Spawn(856, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, args, 3);
            }
        }
        args[0] = 0;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(856, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        args[2] = 2;
        fighter.Spawn(856, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, -1, args, 3);
        args[2] = 3;
        fighter.Spawn(856, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastSpellBack(fighter, 72, 178);
    }
    if (fighter.sequence >= 1) {
        fighter.unknown_920[1] = 900;
    }
}

__forceinline void WeatherDrainBody(Tenshi& fighter, bool airborne) {
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.ShakeCamera(10);
        fighter.PlayCharacterSound(56);
        float args[3] = {15, 0, 3};
        fighter.Spawn(857, fighter.position.x + 90 * fighter.direction,
                      fighter.position.y + 130, fighter.direction, 1, args, 3);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        CastSpellBack(fighter, 55, 220);
    }
    if (airborne && fighter.sequence == 3 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void WeatherDrainSpell(Tenshi& fighter, bool airborne) {
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence == 1) {
        if (g_WeatherTimer >= 5) {
            g_WeatherTimer -= 5;
        }
        if (fighter.sequence_time >= 120) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= (airborne ? 40 : 60)) {
        fighter.NextSequence();
        return;
    }
    if (airborne && (fighter.sequence == 3 || fighter.sequence == 4)) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    WeatherDrainBody(fighter, airborne);
}

__forceinline void ScarletBladeCombo(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 1) {
        BrakeForward(fighter, 0.5f);
        if (EnteredFrame(fighter, 1)) {
            fighter.collision = 0;
            fighter.collision_limit = 1;
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.PlayCharacterSound(14);
            float args[3] = {0, 0, 1};
            fighter.Spawn(858, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 3);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = 0;
            fighter.collision_limit = 1;
        }
        if (EnteredFrame(fighter, 0)) {
            if (fighter.action_data[0] >= 4) {
                fighter.NextSequence();
                fighter.collision = 0;
                fighter.collision_limit = 1;
            } else {
                float args[3] = {0, 0, 0};
                fighter.Spawn(858, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, args, 3);
                fighter.PlayCharacterSound(14);
                ++fighter.action_data[0];
            }
        }
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 2)) {
            fighter.speed.x = 17.5f;
            float args[3] = {0, 0, 2};
            fighter.Spawn(858, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 3);
            fighter.PlayCharacterSound(17);
        }
        BrakeForward(fighter, 0.5f);
    }
}

__forceinline void SwordBarrageSpell(Tenshi& fighter, bool airborne) {
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time <= 90 && fighter.sequence_time % 2 == 0) {
            float args[3];
            args[0] = RandomRange(70) - 25.0f;
            args[1] = RandomRange(125) * 0.01f + 17.5f;
            args[2] = 0;
            fighter.Spawn(859,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, args, 3);
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(15) * 0.1f + 10.0f;
            args[2] = 1;
            fighter.Spawn(859,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, args, 3);
        }
        if (fighter.sequence_time >= 100) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 0) {
        fighter.NextSequence();
        return;
    }
    if (airborne && (fighter.sequence == 3 || fighter.sequence == 4)) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.ShakeCamera(3);
        fighter.PlayCharacterSound(56);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        CastSpell(fighter, -55, 220);
    }
    if (airborne && fighter.sequence == 3 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SystemCardFollowUp(Tenshi& fighter) {
    fighter.CheckLedge();
    if (fighter.frame > 5) {
        BrakeForward(fighter, 3);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 5)) {
        fighter.speed.x = 15;
        fighter.PlayCommonSound(29);
        fighter.preserve_speed = false;
    }
    if (EnteredFrame(fighter, 7)) {
        fighter.speed.x = 0;
    }
}

} // namespace tenshi_update
