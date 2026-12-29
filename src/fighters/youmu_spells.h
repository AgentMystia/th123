#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/youmu.h"

// Spell card and story action sequences from action 600 onward.
namespace youmu_update {

using namespace action_update;

__forceinline void CastSpell(Youmu& fighter, int offset, int height) {
    fighter.pending_time_stop = 40;
    fighter.PlayCommonSound(23);
    if (offset) {
        fighter.CreateEffect(115, fighter.position.x + offset * fighter.direction,
                             fighter.position.y + height, fighter.direction, 1);
    } else {
        fighter.CreateEffect(115, fighter.position.x, fighter.position.y + height,
                             fighter.direction, 1);
    }
    fighter.UseCard(0, 0, 60);
    fighter.ReduceCardWeather();
    fighter.AdvanceWeather();
}

__forceinline void CastAtAnchor(Youmu& fighter, bool consume) {
    fighter.pending_time_stop = 40;
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115,
                         fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    if (consume) {
        fighter.UseCard(0, 0, 60);
        fighter.ReduceCardWeather();
        fighter.AdvanceWeather();
    }
}

// Horizontal stretch during the rush, then restore the normal aspect as
// the fighter reappears. The movement values remain in world coordinates.
__forceinline void Stretch(Youmu& fighter, short vanish, short appear) {
    if (fighter.frame == vanish) {
        fighter.scale.x += 0.2f;
        fighter.scale.y -= 0.2f;
        if (fighter.scale.y < 0) {
            fighter.scale.y = 0;
        }
        if (fighter.scale.x > 3) {
            fighter.scale.x = 3;
        }
    }
    if (fighter.frame == appear) {
        fighter.scale.x -= 0.2f;
        fighter.scale.y += 0.2f;
        if (fighter.scale.y > 1) {
            fighter.scale.y = 1;
        }
        if (fighter.scale.x < 1) {
            fighter.scale.x = 1;
        }
    }
}

__forceinline void DashSpell(Youmu& fighter, int id) {
    if (EnteredFrame(fighter, 5)) {
        CastSpell(fighter, 20, 107);
    }
    if (EnteredFrame(fighter, 7)) {
        if (id == 606) {
            fighter.PlayCharacterSound(9);
        }
        fighter.speed.x = id == 603 ? 40.0f : 30.0f;
        fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction,
                             fighter.position.y, fighter.direction, -1);
        fighter.center.x = 35;
        fighter.center.y = 70;
        if (id == 600) {
            fighter.PlayCharacterSound(50);
        }
    }
    if (EnteredFrame(fighter, 9)) {
        fighter.speed.x = 25;
    }
    Stretch(fighter, 7, 9);
    if (fighter.frame >= 9) {
        BrakeForward(fighter, 1);
    }
    if (EnteredFrame(fighter, 10)) {
        fighter.Reset();
    }
}

__forceinline void WheelSpell(Youmu& fighter, short object, int sound) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(3, 2);
    if (fighter.collision != AttackObject::kNoContact && fighter.collision_limit > 0) {
        if (++fighter.action_data[0] >= 2) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 2)) {
            CastSpell(fighter, 63, 87);
        }
        if (EnteredFrame(fighter, 3)) {
            float parameters[] = {0, 0, 0};
            fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction,
                          1, parameters, 3);
        }
        if (EnteredFrame(fighter, 11)) {
            fighter.PlayCharacterSound(sound);
        }
        if (EnteredFrame(fighter, 12)) {
            for (float i = 0; i < 8; ++i) {
                float parameters[] = {i * 45 + 22.5f + RandomRange(18), 20, 2};
                if (parameters[0] >= 0 && parameters[0] <= 180) {
                    fighter.Spawn(821, fighter.position.x + 150 * fighter.direction,
                                  fighter.position.y, fighter.direction, 1, parameters, 3);
                } else {
                    fighter.Spawn(821, fighter.position.x + 175 * fighter.direction,
                                  fighter.position.y, fighter.direction, -1, parameters, 3);
                }
            }
        }
    }
}

__forceinline void EchoSpell(Youmu& fighter, short object, bool extended) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(3, 2);
    if (!extended && fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.sequence_time = 0;
        CastSpell(fighter, 0, 100);
        fighter.PlayCharacterSound(54);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.echo_time = extended ? 600 : 240;
        if (!extended) {
            fighter.suppress_card_gain = 1;
        }
        float parameters[] = {0, 0, 0};
        fighter.Spawn(object, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
        parameters[0] = static_cast<float>(RandomRange(extended ? 600 : 360));
        parameters[2] = 1;
        fighter.Spawn(object, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
        parameters[0] = static_cast<float>(RandomRange(360));
        fighter.Spawn(object, fighter.position.x, fighter.position.y + 100, -fighter.direction,
                      1, parameters, 3);
        for (float i = 0; i < 6; ++i) {
            if (extended) {
                parameters[0] = static_cast<float>(RandomRange(360));
                parameters[1] = 0;
                parameters[2] = 2;
                fighter.Spawn(object, fighter.position.x, fighter.position.y + 100,
                              fighter.direction, 1, parameters, 3);
            } else {
                parameters[0] = 30 + i * 60;
                parameters[1] = 15;
                parameters[2] = 2;
                if (parameters[0] >= 0 && parameters[0] <= 180) {
                    fighter.Spawn(821, fighter.position.x, fighter.position.y,
                                  fighter.direction, 1, parameters, 3);
                } else {
                    fighter.Spawn(821, fighter.position.x, fighter.position.y,
                                  fighter.direction, -1, parameters, 3);
                }
            }
        }
    }
}

// The sixteen slashes alternate across the target, repeating the eight
// bearings after the first revolution.
__forceinline void FlurryStrike(Youmu& fighter) {
    float parameters[] = {0, 0, 2};
    fighter.Spawn(853, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                  fighter.direction, 1, parameters, 3);
    parameters[2] = 1;
    if (fighter.action_data[0] == 0 || fighter.action_data[0] == 8) {
        parameters[0] = 0;
    }
    if (fighter.action_data[0] == 1 || fighter.action_data[0] == 9) {
        parameters[0] = 180;
    }
    if (fighter.action_data[0] == 2 || fighter.action_data[0] == 10) {
        parameters[0] = 90;
    }
    if (fighter.action_data[0] == 3 || fighter.action_data[0] == 11) {
        parameters[0] = 270;
    }
    if (fighter.action_data[0] == 4 || fighter.action_data[0] == 12) {
        parameters[0] = 45;
    }
    if (fighter.action_data[0] == 5 || fighter.action_data[0] == 13) {
        parameters[0] = 225;
    }
    if (fighter.action_data[0] == 6 || fighter.action_data[0] == 14) {
        parameters[0] = 135;
    }
    if (fighter.action_data[0] == 7 || fighter.action_data[0] == 15) {
        parameters[0] = 315;
    }
    fighter.Spawn(853, fighter.opponent->position.x + fighter.direction *
                      (Cos(90 - parameters[0]) * 200 - Cos(-parameters[0]) * 150),
                  fighter.opponent->position.y + 100 + Sin(90 - parameters[0]) * 200 -
                      Sin(-parameters[0]) * 150,
                  fighter.direction, 1, parameters, 3);
    parameters[2] = 3;
    fighter.Spawn(853, fighter.opponent->position.x +
                      Cos(90 - parameters[0]) * 250 * fighter.direction,
                  fighter.opponent->position.y + 100 + Sin(90 - parameters[0]) * 250,
                  fighter.direction, 1, parameters, 3);
    ++fighter.action_data[0];
}

__forceinline void FlurrySpell(Youmu& fighter) {
    fighter.SetSpellBackground(3, 2);
    if (fighter.sequence == 5 ||
        (fighter.sequence == 0 && (fighter.frame <= 6 || fighter.frame >= 10))) {
        fighter.CheckLedge();
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (fighter.collision == AttackObject::kHitContact) {
            float parameters[] = {0, 0, 0};
            fighter.Spawn(853, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, parameters, 3);
            fighter.Stop();
            fighter.NextSequence();
            fighter.position.x = fighter.opponent->position.x;
            fighter.Reset();
            fighter.collision = AttackObject::kNoContact;
        }
        if (fighter.frame <= 8 && fighter.collision != AttackObject::kNoContact) {
            fighter.SetFrame(9);
            fighter.speed.x = 25;
            return;
        }
        if (fighter.frame <= 6 || fighter.frame >= 11) {
            fighter.CheckLedge();
        }
        DashSpell(fighter, 603);
    }
    if (fighter.sequence == 2) {
        if (fighter.sequence_time % 5 == 0 && fighter.action_data[0] < 16) {
            FlurryStrike(fighter);
        }
        if (fighter.action_data[0] >= 16) {
            fighter.NextSequence();
        }
    }
    if (fighter.sequence == 3) {
        if (EnteredFrame(fighter, 1)) {
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            fighter.speed.x = 0;
            fighter.speed.y = 60;
        }
        if (fighter.collision == AttackObject::kHitContact) {
            float parameters[] = {-90, 0, 0};
            fighter.Spawn(853, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, parameters, 3);
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 0;
        }
        if (fighter.frame >= 3) {
            fighter.speed.y -= 1;
        }
    }
    if (fighter.sequence == 4) {
        fighter.speed.y -= 1;
    }
    if ((fighter.sequence == 3 || fighter.sequence == 4) && fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetSequence(5);
    }
}

__forceinline void DashParticles(Youmu& fighter) {
    if (fighter.action_data[0] % 2 == 0) {
        float parameters[] = {10.0f - RandomRange(45), 0, 2};
        fighter.action_values[0] = fighter.position.y + 20 - RandomRange(40);
        fighter.Spawn(856, fighter.position.x + RandomRange(100) - 50,
                      fighter.action_values[0], fighter.direction,
                      2 * (fighter.position.y >= fighter.action_values[0]) - 1, parameters, 3);

        // The trail uses a constant radius in this version, even late in the dash.
        const double growth = 0.0;
        parameters[0] = 0;
        parameters[1] = static_cast<float>(45 + fighter.action_data[0] * growth);
        parameters[2] = 5;
        fighter.Spawn(856, fighter.position.x, fighter.position.y, fighter.direction,
                      1, parameters, 3);
    }
    ++fighter.action_data[0];
}

__forceinline void LockCounterTarget(Youmu& fighter) {
    fighter.opponent->hit_stop = 60;
    fighter.opponent->projectile_immunity = 3;
}

__forceinline void CounterImpact(Youmu& fighter) {
    fighter.PlayCharacterSound(58);
    fighter.NextSequence();
    fighter.Stop();
    fighter.position.y = fighter.GroundHeight();
    float parameters[] = {0, 0.3f, 8};
    fighter.Spawn(858, fighter.opponent->position.x, fighter.GroundHeight(),
                  fighter.direction, 1, parameters, 3);
    parameters[1] = 0.6f;
    parameters[2] = 9;
    fighter.Spawn(858, fighter.opponent->position.x, fighter.GroundHeight(),
                  fighter.direction, -1, parameters, 3);
    fighter.ShakeCamera(15);
    for (float i = 0; i < 20; ++i) {
        parameters[0] = i * 18;
        parameters[1] = RandomRange(30) * 0.1f + 17;
        parameters[2] = 0;
        char layer = 1 - 2 * (Sin(-parameters[0]) > 0);
        fighter.Spawn(822, fighter.opponent->position.x, fighter.position.y,
                      fighter.direction, layer, parameters, 3);
    }
    for (int i = 0; i < 25; ++i) {
        parameters[0] = -static_cast<float>(RandomRange(60)) - 60;
        parameters[1] = static_cast<float>(RandomRange(20)) + 15;
        parameters[2] = 5;
        fighter.Spawn(858, fighter.opponent->position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
}

__forceinline void CounterSpell(Youmu& fighter) {
    if (fighter.sequence != 3) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(3, 2);
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 2)) {
            fighter.PlayCharacterSound(10);
        }
        if (fighter.collision == AttackObject::kParried) {
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            fighter.NextSequence();
            fighter.PlayCharacterSound(11);
            return;
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.collision == AttackObject::kHitContact) {
            fighter.action_data[0] = 1;
        }
        if (fighter.action_data[0] == 1) {
            LockCounterTarget(fighter);
        }
    }
    if (fighter.sequence == 2) {
        if (fighter.action_data[0] == 1) {
            LockCounterTarget(fighter);
        }
        fighter.speed.x = (fighter.opponent->position.x - fighter.position.x) * 0.15f *
                          fighter.direction;
        if (fighter.sequence_time == 60) {
            fighter.action_data[1] = 1;
        }
        if (fighter.sequence_time == 90) {
            fighter.action_data[1] = 2;
            fighter.action_data[0] = 2;
        }
        if (fighter.sequence_time == 120) {
            fighter.action_data[1] = 3;
            fighter.SetSequence(3);
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            fighter.position.y = 640;
            fighter.position.x = fighter.opponent->position.x - 30 * fighter.direction;
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.y = -60;
        if (fighter.IsLanding()) {
            CounterImpact(fighter);
            return;
        }
    }

    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 5)) {
        CastAtAnchor(fighter, false);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 12) &&
        fighter.collision != AttackObject::kHitContact) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        float parameters[4];
        parameters[2] = 0;
        parameters[3] = 0;
        fighter.PlayCharacterSound(56);
        for (float i = 0; i < 5; ++i) {
            parameters[0] = i * 72;
            parameters[1] = 0;
            parameters[3] = i;
            fighter.Spawn(858, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, parameters, 4);
        }
    }
}

__forceinline void ResetStrike(Youmu& fighter) {
    fighter.collision = AttackObject::kNoContact;
    fighter.collision_limit = 1;
}

__forceinline void RepeatedStrike(Youmu& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(3, 2);
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 3)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 0)) {
            fighter.strike_immunity = 2;
            fighter.projectile_immunity = 2;
            fighter.speed.x = 5;
            fighter.PlayCharacterSound(4);
            float parameters[] = {0, 0, 1};
            fighter.Spawn(862, fighter.position.x, fighter.position.y, fighter.direction,
                          1, parameters, 3);
            SkillFlash(fighter, -1);
            ++fighter.action_data[0];
            ResetStrike(fighter);
        }
        if (EnteredFrame(fighter, 1)) {
            ResetStrike(fighter);
        }
        if (EnteredFrame(fighter, 2)) {
            ResetStrike(fighter);
        }
        if (EnteredFrame(fighter, 5) && fighter.action_data[0] >= 5) {
            ResetStrike(fighter);
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        if (fighter.frame < 4) {
            BrakeForward(fighter, 0.35f);
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.speed.x = 20;
            fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction,
                                 fighter.position.y, fighter.direction, -1);
            fighter.center.x = 35;
            fighter.center.y = 70;
            fighter.PlayCharacterSound(50);
            for (float i = 0; i < 12; ++i) {
                float parameters[] = {i * 30, RandomRange(20) * 0.1f + 12, 2};
                char layer = 1 - 2 * (Sin(-parameters[0]) > 0);
                fighter.Spawn(862, fighter.position.x, fighter.position.y, fighter.direction,
                              layer, parameters, 3);
            }
        }
        if (EnteredFrame(fighter, 7)) {
            fighter.speed.x = 15;
        }
        Stretch(fighter, 5, 7);
        if (fighter.frame >= 7) {
            fighter.speed.x -= 0.75f;
            if (fighter.frame <= 8) {
                if (fighter.speed.x < 2) {
                    fighter.speed.x = 2;
                }
            } else if (fighter.speed.x < 0) {
                fighter.speed.x = 0;
            }
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.Reset();
        }
    }
}

// Story actions share the spell animations but return to story idle.
__forceinline void AdvanceStory(Youmu& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void StoryWheel(Youmu& fighter) {
    fighter.CheckLedge();
    AdvanceStory(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 7)) {
        float parameters[] = {-120, 0, 0};
        fighter.Spawn(900, fighter.position.x + 140 * fighter.direction, fighter.position.y + 20,
                      fighter.direction, 1, parameters, 3);
        if (g_Difficulty == 3) {
            parameters[0] = -95;
            parameters[1] = 0;
            parameters[2] = 0;
            fighter.Spawn(900, fighter.position.x + 140 * fighter.direction,
                          fighter.position.y + 20, fighter.direction, 1, parameters, 3);
        }
        fighter.PlayCharacterSound(12);
        for (float i = 0; i < 8; ++i) {
            parameters[0] = 22.5f + i * 45 + RandomRange(18);
            parameters[1] = 20;
            parameters[2] = 5;
            if (parameters[0] >= 0 && parameters[0] <= 180) {
                fighter.Spawn(900, fighter.position.x + 140 * fighter.direction, fighter.position.y,
                              fighter.direction, 1, parameters, 3);
            } else {
                fighter.Spawn(900, fighter.position.x + 140 * fighter.direction, fighter.position.y,
                              fighter.direction, -1, parameters, 3);
            }
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 5)) {
        fighter.action_data[0] = 1;
        fighter.PlayCharacterSound(15);
        for (float i = 0; i < 8; ++i) {
            float parameters[] = {22.5f + i * 45 + RandomRange(18), 20, 5};
            if (parameters[0] >= 0 && parameters[0] <= 180) {
                fighter.Spawn(900, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, parameters, 3);
            } else {
                fighter.Spawn(900, fighter.position.x, fighter.position.y,
                              fighter.direction, -1, parameters, 3);
            }
        }
    }
}

__forceinline void StoryDash(Youmu& fighter, bool command) {
    if (EnteredFrame(fighter, 7)) {
        fighter.speed.x = 30;
        fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction,
                             fighter.position.y, fighter.direction, -1);
        fighter.center.x = 35;
        fighter.center.y = 70;
        fighter.PlayCharacterSound(50);
        if (command) {
            fighter.companion_command = 10;
        }
    }
    if (fighter.frame == 7) {
        fighter.scale.x += 0.2f;
        fighter.scale.y -= 0.2f;
        if (fighter.scale.y < 0) {
            fighter.scale.y = 0;
        }
        if (fighter.scale.x > 3) {
            fighter.scale.x = 3;
        }
    }
}

__forceinline void ReturnFromDash(Youmu& fighter) {
    BrakeForward(fighter, 1);
    if (fighter.sequence_time >= 270) {
        fighter.SetSequence(3);
        fighter.direction = -fighter.direction;
        fighter.speed.x = 25;
    }
}

__forceinline void StoryBarrage(Youmu& fighter) {
    if ((fighter.sequence == 0 && fighter.frame <= 6) ||
        (fighter.sequence == 3 && fighter.frame >= 1)) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time == 30) {
            float parameters[] = {0, 20, 6};
            fighter.Spawn(901, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                          fighter.direction, 1, parameters, 3);
        }
        ReturnFromDash(fighter);
    }
    if (fighter.sequence == 2) {
        if (fighter.sequence_time >= 60 && fighter.sequence_time % fighter.action_data[1] == 0 &&
            fighter.action_data[0] < fighter.action_data[2]) {
            float parameters[] = {static_cast<float>(RandomRange(360)), 20, 8};
            fighter.Spawn(901, RandomRange(1200) + 40.0f, RandomRange(640) + 100.0f,
                          fighter.direction, 1, parameters, 3);
            ++fighter.action_data[0];
        }
        ReturnFromDash(fighter);
    }
    AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1) && RandomRange(100) <= 50) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[1] = 10;
            fighter.action_data[2] = 20;
            break;
        case 2:
            fighter.action_data[1] = 13;
            fighter.action_data[2] = 15;
            break;
        case 1:
            fighter.action_data[1] = 16;
            fighter.action_data[2] = 12;
            break;
        case 0:
            fighter.action_data[1] = 20;
            fighter.action_data[2] = 10;
            break;
        }
        // The original overwrites the interval and count for every difficulty.
        fighter.action_data[1] = 10;
        fighter.action_data[2] = 20;
        fighter.SetSequence(2);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (fighter.sequence == 0) {
        StoryDash(fighter, false);
    }
    if (fighter.sequence == 3) {
        if (fighter.frame == 0) {
            fighter.scale.x -= 0.2f;
            fighter.scale.y += 0.2f;
            if (fighter.scale.y > 1) {
                fighter.scale.y = 1;
            }
            if (fighter.scale.x < 1) {
                fighter.scale.x = 1;
            }
        }
        if (fighter.frame >= 2) {
            BrakeForward(fighter, 0.5f);
        }
        if (EnteredFrame(fighter, 1)) {
            fighter.Reset();
        }
    }
}

__forceinline bool ApproachCenter(Youmu& fighter) {
    if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame) {
        fighter.Reset();
    }
    fighter.speed.x = (640 - fighter.position.x) / 30 * fighter.direction;
    fighter.speed.y = (350 - fighter.position.y) / 30;
    if (fighter.speed.x > 30) {
        fighter.speed.x = 30;
    }
    if (fighter.speed.x < -30) {
        fighter.speed.x = -30;
    }
    if (fighter.speed.y > 30) {
        fighter.speed.y = 30;
    }
    if (fighter.speed.y < -30) {
        fighter.speed.y = -30;
    }
    if (fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return true;
    }
    return false;
}

__forceinline void StoryEntrance(Youmu& fighter, bool opponent) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.PlayCommonSound(30);
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        BrakeForward(fighter, 0.2f);
        if (opponent) {
            if (fighter.position.x < 800) {
                fighter.position.x = 800;
                fighter.speed.x = 0;
            }
        } else if (fighter.position.x > 480) {
            fighter.position.x = 480;
            fighter.speed.x = 0;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(opponent ? Character::kStoryIdle : Character::kIdle);
    }
}

} // namespace youmu_update
