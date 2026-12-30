#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/reimu.h"
#include "fighters/reimu_skills.h"
#include "fighters/spell_update.h"

namespace reimu_update {

using namespace action_update;

__forceinline void FinishSpell(Reimu& fighter, int fade) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.SetSpellBackground(6, fade);
    }
}

__forceinline void CastSeal(Reimu& fighter, short frame) {
    if (!fighter.sequence && fighter.frame == frame && !fighter.frame_time) {
        CastWithTimeStop(fighter, -2, 120);
    }
}

__forceinline void SealObject(Reimu& fighter, short id, float* parameters) {
    fighter.Spawn(id, fighter.position.x + fighter.direction * 18, fighter.position.y + 120,
                  fighter.direction, 1, parameters, 3);
}

template<bool air>
__forceinline void PairMember(Reimu& fighter, float* parameters, int angle) {
    parameters[0] = static_cast<float>(angle);
    parameters[1] = 15;
    parameters[2] = fighter.action_data[0] % 3 + 3.0f;
    if (air) {
        SealObject(fighter, 850, parameters);
    } else {
        fighter.Spawn(850,
                      fighter.position.x + fighter.direction * (18 + Cos(-parameters[0]) * 35),
                      fighter.position.y + 120 + Sin(-parameters[0]) * 35,
                      fighter.direction, 1, parameters, 3);
    }
}

template<bool air>
__forceinline void PairedSeals(Reimu& fighter) {
    if (fighter.sequence == 1 && fighter.action_data[0] < 5 && fighter.sequence_time % 5 == 0) {
        fighter.PlayCharacterSound(8);
        float parameters[3];
        PairMember<air>(fighter, parameters, fighter.action_data[0] * 30 - 225);
        PairMember<air>(fighter, parameters, 225 - fighter.action_data[0] * 30);
        ++fighter.action_data[0];
    }
}

__forceinline void OrbitingSeals(Reimu& fighter, bool air) {
    if (fighter.sequence == 1 && fighter.action_data[0] < 10 && fighter.sequence_time % 5 == 0) {
        fighter.PlayCharacterSound(8);
        float parameters[] = {fighter.action_data[0] * (air ? -45.0f : -36.0f), 0,
                              static_cast<float>(fighter.action_data[0] % 3)};
        SealObject(fighter, 853, parameters);
        parameters[0] = 0;
        parameters[1] = 0;
        SealObject(fighter, 890, parameters);
        ++fighter.action_data[0];
    }
}

__forceinline void BarrierSpell(Reimu& fighter, int id) {
    if (!fighter.sequence && fighter.frame == 6 && !fighter.frame_time) {
        CastWithTimeStop(fighter, 7, 226);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float parameters[] = {0};
        if (id == 855) {
            fighter.Spawn(855, fighter.position.x + fighter.direction * 75, fighter.position.y,
                          fighter.direction, 1, parameters, 1);
            fighter.Spawn(855, fighter.position.x - fighter.direction * 75, fighter.position.y,
                          -fighter.direction, 1, parameters, 1);
        } else {
            fighter.Spawn(id, fighter.position.x, fighter.position.y, fighter.direction,
                          1, parameters, 1);
        }
        fighter.PlayCharacterSound(id == 854 ? 22 : 9);
    }
}

__forceinline void SpiralSeals(Reimu& fighter) {
    if (fighter.sequence == 1 && fighter.action_values[0] < 15 && fighter.sequence_time % 5 == 0) {
        fighter.PlayCharacterSound(23);
        for (float i = 0; i < 4; ++i) {
            const double angle = i * 90.0;
            float parameters[] = {static_cast<float>(angle + fighter.action_values[0] * 25.0),
                                  fighter.action_values[0] * 15 + 10, 0};
            SealObject(fighter, 857, parameters);
        }
        ++fighter.action_values[0];
    }
    AdvanceOrIdle(fighter);
    CastSeal(fighter, 5);
}

__forceinline void CastAfterPayment(Reimu& fighter, int duration) {
    SpendSpellCard(fighter);
    fighter.SetTimeStop(duration);
    SpellFlash(fighter, 24, 144);
}

__forceinline void FallingSeals(Reimu& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            CastAfterPayment(fighter, 40);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.speed.x = -2;
            fighter.speed.y = 7.5f;
            fighter.gravity.y = 0.3f;
        }
        if (EnteredFrame(fighter, 10)) {
            fighter.action_data[0] = 1;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (fighter.action_data[0] > 0 && --fighter.action_data[1] <= 0 && fighter.action_data[2] < 3) {
        float parameters[] = {fighter.action_data[2] * 10.0f - 80, 0, 0};
        fighter.Spawn(858, fighter.position.x + fighter.direction * 78, fighter.position.y + 120,
                      fighter.direction, 1, parameters, 3);
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 2;
        fighter.Spawn(858, fighter.position.x + fighter.direction * 78, fighter.position.y + 120,
                      fighter.direction, 1, parameters, 3);
        fighter.PlayCharacterSound(11);
        fighter.action_data[1] = 6;
        ++fighter.action_data[2];
    }
}

__forceinline void PhantomKick(Reimu& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            fighter.center.x = 0;
            fighter.center.y = 50;
            ShowFighter(fighter);
            fighter.channels.red = 255;
            fighter.channels.green = 255;
            fighter.channels.blue = 255;
            fighter.PlayCharacterSound(2);
        }
        if (fighter.frame > 0) {
            if (fighter.scale.x > 0) {
                fighter.scale.x -= 0.1f;
                fighter.scale.y += 0.2f;
            }
            if (fighter.channels.alpha > 25) {
                fighter.channels.alpha -= 25;
            } else {
                fighter.channels.alpha = 0;
            }
        }
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame) {
            Reappear(fighter);
        }
        if (fighter.frame < 3) {
            fighter.speed.y -= 0.7f;
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.collision != AttackObject::kNoContact && fighter.collision_limit > 0) {
            fighter.collision = AttackObject::kNoContact;
        }
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        SpendSpellCard(fighter);
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.position.x = fighter.opponent->position.x - fighter.direction * 180;
        fighter.position.y = 150;
        fighter.speed.x = 6;
        fighter.speed.y = 8;
        fighter.PlayCharacterSound(6);
    }
    if (fighter.sequence == 2 && fighter.frame == 3 && !fighter.frame_time) {
        fighter.speed.x = 7.5f;
        fighter.speed.y = -24;
    }
}

__forceinline void RepeatedKicks(Reimu& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            CastAfterPayment(fighter, 40);
        }
        if (EnteredFrame(fighter, 3)) {
            KickEffect(fighter);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.collision = AttackObject::kNoContact;
        fighter.collision_limit = 1;
        fighter.speed.x = 6;
        fighter.speed.y = 10;
        fighter.gravity.y = 1.25f;
    }
    if (EnteredSequence(fighter, 4) && fighter.action_data[0] < 2) {
        ++fighter.action_data[0];
        fighter.SetSequence(0);
        fighter.frame_time = 0;
        fighter.frame = 3;
        KickEffect(fighter);
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 2)) {
        KickEffect(fighter);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.collision = AttackObject::kNoContact;
        fighter.collision_limit = 1;
        fighter.speed.x = 6;
        fighter.speed.y = 18.5f;
        fighter.gravity.y = 0.5f;
    }
    if (fighter.sequence == 5) {
        if (EnteredFrame(fighter, 5)) {
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            float parameters[] = {-75, 12, 1};
            fighter.Spawn(825, fighter.position.x + fighter.direction * 85, fighter.position.y + 117,
                          fighter.direction, 1, parameters, 3);
            fighter.PlayCharacterSound(10);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.gravity.y = 0.1f;
            fighter.speed.x *= 0.5f;
            fighter.speed.y *= 0.5f;
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void RidingOrb(Reimu& fighter) {
    if (fighter.sequence == 8) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(6, 2);
    switch (fighter.sequence) {
    case 1:
    case 2:
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() + 300 &&
            fighter.speed.y < 0) {
            fighter.Stop();
            fighter.SetSequence(3);
            fighter.position.y = fighter.GroundHeight() + 280;
            float parameters[3];
            parameters[2] = 2;
            for (float i = 0; i < 8; ++i) {
                parameters[0] = i * 45;
                parameters[1] = 30;
                fighter.Spawn(866, fighter.position.x, fighter.GroundHeight(),
                              fighter.direction, 1, parameters, 3);
            }
            return;
        }
        break;
    case 3:
        fighter.position.y = fighter.GroundHeight() + 280 + fighter.action_values[0];
        fighter.action_values[0] += 2;
        if (fighter.action_values[0] > 20) {
            fighter.action_values[0] = 20;
        }
        break;
    case 4:
    case 5:
        fighter.speed.x += 0.2f;
        if (fighter.speed.x > 8) {
            fighter.speed.x = 8;
        }
        if (fighter.position.y > fighter.GroundHeight() + 300) {
            fighter.speed.y -= 0.2f;
            if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() + 300) {
                fighter.position.y = fighter.GroundHeight() + 300;
                fighter.speed.y = 0;
            }
        }
        if (fighter.sequence == 5 && fighter.sequence_time >= 120) {
            fighter.NextSequence();
            fighter.speed.y = 4.5f;
            fighter.speed.x = -4;
            fighter.gravity.y = 0.5f;
        }
        break;
    case 6:
    case 7:
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(8);
        }
        break;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 0;
        fighter.speed.y = 25;
        fighter.gravity.y = 0.7f;
        float parameters[] = {0, 0, 0};
        fighter.Spawn(866, fighter.position.x, fighter.GroundHeight() + 150, fighter.direction,
                      -1, parameters, 3);
        CastAfterPayment(fighter, 120);
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 5)) {
        fighter.SetTimeStop(1);
    }
}

__forceinline void StartFantasyNature(Reimu& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            SpendSpellCard(fighter);
            fighter.SetTimeStop(40);
            SpellFlash(fighter, 0, 120);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.PlayCharacterSound(22);
            for (float i = 0; i < 7; ++i) {
                float parameters[] = {i * 51.4f, 0, 0, i};
                if (Sin(parameters[0]) > 0) {
                    fighter.Spawn(869, fighter.position.x, fighter.GroundHeight() + 150,
                                  fighter.direction, -1, parameters, 4);
                } else {
                    fighter.Spawn(869, fighter.position.x, fighter.GroundHeight() + 150,
                                  fighter.direction, 1, parameters, 4);
                }
            }
            fighter.fantasy_time = 900;
            fighter.fantasy_hits = 0;
            fighter.fantasy_hit_locked = 0;
        }
    }
}

__forceinline void FireFantasyOrb(Reimu& fighter, float* parameters, float angle) {
    parameters[0] = angle;
    parameters[1] = 30;
    parameters[2] = 3;
    fighter.Spawn(869, fighter.position.x + Cos(-parameters[0]) * 80 * fighter.direction,
                  fighter.position.y + 100 + Sin(-parameters[0]) * 80,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void FantasyVolley(Reimu& fighter) {
    if (fighter.sequence_time % 2 == 0) {
        float parameters[3];
        for (float i = 0; i < 3; ++i) {
            FireFantasyOrb(fighter, parameters, i * 120 + fighter.action_values[0]);
        }
        for (float j = 0; j < 4; ++j) {
            FireFantasyOrb(fighter, parameters, j * 90 - fighter.action_values[0]);
        }
        fighter.action_values[0] += 4;
    }
    if (fighter.sequence_time % 8 == 0) {
        float parameters[] = {0, 0, 4};
        fighter.Spawn(869, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
    }
    if (fighter.sequence_time % 10 == 0) {
        float parameters[] = {static_cast<float>(RandomRange(360)), 0, 5};
        fighter.Spawn(869, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
    }
}

} // namespace reimu_update
