#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/aya.h"
#include "fighters/aya_skills.h"
#include "fighters/spell_update.h"

namespace aya_update {

using namespace action_update;

// Aya uses the timer setter here, even for the same 40-frame flash that
// other fighters write directly in CastSpell.
__forceinline void Cast(Aya& fighter, int offset, int height) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    if (offset > 0) {
        fighter.CreateEffect(115, fighter.position.x + offset * fighter.direction,
                             fighter.position.y + height, fighter.direction, 1);
    } else if (offset < 0) {
        fighter.CreateEffect(115, fighter.position.x - (-offset) * fighter.direction,
                             fighter.position.y + height, fighter.direction, 1);
    } else {
        fighter.CreateEffect(115, fighter.position.x, fighter.position.y + height,
                             fighter.direction, 1);
    }
    SpendSpellCard(fighter);
}

__forceinline void WindSpell(Aya& fighter, short object) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    if (object == 850 && fighter.sequence == 1 && fighter.sequence_time > 60) {
        fighter.NextSequence();
        return;
    }
    if (object == 851) {
        if (fighter.sequence == 1) {
            fighter.ShakeCamera(5);
            if (fighter.sequence_time > 90) {
                fighter.NextSequence();
                return;
            }
        }
        if (fighter.sequence == 2 && fighter.sequence_time > 90) {
            fighter.NextSequence();
            return;
        }
    }
    if (object == 852 && fighter.sequence == 1) {
        fighter.ShakeCamera(2);
        if (fighter.sequence_time > 30) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        if (object == 852 || object == 855) {
            fighter.SetSpellBackground(2, object == 852 ? 360 : 60);
        }
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            Cast(fighter, 44, 138);
        }
        if (EnteredFrame(fighter, 6)) {
            if (object == 850) {
                fighter.Spawn(850, fighter.position.x + 80 * fighter.direction,
                              fighter.position.y, fighter.direction, 1, 0, 0);
                fighter.PlayCharacterSound(9);
            } else if (object == 851) {
                fighter.Spawn(851, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, 0, 0);
                fighter.PlayCharacterSound(10);
            } else if (object == 852) {
                float args[3] = {0, 0, 0};
                fighter.Spawn(852, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, args, 3);
                fighter.PlayCharacterSound(11);
                fighter.crosswind_time = 300;
            } else {
                fighter.Spawn(855, fighter.position.x + 0, fighter.position.y + 100,
                              fighter.direction, 1, 0, 0);
                fighter.PlayCharacterSound(12);
            }
        }
    }
}

__forceinline void RisingColumn(Aya& fighter) {
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        return;
    }
    // The hold at the end of sequence 1 is checked twice in the retail update.
    if (fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence > 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetAction(Character::kLand);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        Cast(fighter, 0, 120);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(24);
        float args[3] = {0, 0, 8};
        fighter.Spawn(853, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 9;
        fighter.Spawn(853, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        fighter.speed.x = 0;
        fighter.speed.y = 17.5f;
        fighter.gravity.y = 0.75f;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        float args[3] = {0, 0, 0};
        fighter.PlayCharacterSound(6);
        fighter.Spawn(853, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
}

__forceinline void CrossedGusts(Aya& fighter, float angle) {
    fighter.PlayCharacterSound(2);
    float args[3] = {angle, -4, 0};
    fighter.Spawn(854, fighter.position.x + 116 * fighter.direction,
                  fighter.position.y + 105, fighter.direction, 1, args, 3);
    args[0] = -angle;
    args[1] = 4;
    args[2] = 0;
    fighter.Spawn(854, fighter.position.x + 116 * fighter.direction,
                  fighter.position.y + 105, fighter.direction, 1, args, 3);
}

__forceinline void GustFan(Aya& fighter) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.action_data[0] > 0) {
        if (fighter.action_data[0] == 1) {
            CrossedGusts(fighter, 30);
        }
        if (fighter.action_data[0] == 6) {
            CrossedGusts(fighter, 45);
        }
        if (fighter.action_data[0] == 11) {
            CrossedGusts(fighter, 60);
        }
        ++fighter.action_data[0];
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            Cast(fighter, 8, 176);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.action_data[0] = 1;
        }
    }
}

// Action 606 follows the opponent's horizontal position during the climb.
// The first two bursts have independent timers. Later bursts share a side
// counter so the next one always enters from the opposite side.
__forceinline void Climb(Aya& fighter) {
    if (fighter.action_values[0] == 0 && fighter.input.horizontal) {
        fighter.action_values[0] = static_cast<float>(fighter.input.horizontal);
        fighter.speed.y += 1;
    }
    if (fighter.action_values[0] > 0 && fighter.input.horizontal < 0) {
        fighter.action_values[0] = static_cast<float>(fighter.input.horizontal);
        fighter.speed.y += 1;
    }
    if (fighter.action_values[0] < 0 && fighter.input.horizontal > 0) {
        fighter.action_values[0] = static_cast<float>(fighter.input.horizontal);
        fighter.speed.y += 1;
    }
    if (fighter.speed.y > 15) {
        fighter.speed.y = 15;
    }
    fighter.speed.y -= 0.1f;
    if (fighter.speed.x < -6) {
        fighter.speed.x = -6;
    }
    if (fighter.IsLanding()) {
        fighter.speed.y = 0;
    }
    fighter.OverrideCameraX(true, fighter.opponent->position.x);
    fighter.OverrideCameraY(true, fighter.opponent->position.y);
    fighter.position.x = fighter.opponent->position.x;
}

__forceinline void CrossScreen(Aya& fighter, float* args, bool right, int spread,
                                float strength) {
    args[0] = 4.0f - RandomRange(8);
    args[1] = strength + RandomRange(50);
    args[2] = 2;
    fighter.Spawn(856, right ? 1380.0f : -100.0f,
                  fighter.position.y + RandomRange(spread) - spread / 2,
                  right ? -1 : 1, 1, args, 3);
}

__forceinline void ClimbCrossing(Aya& fighter, float* args, float x, char direction) {
    args[0] = 0;
    args[1] = 180;
    args[2] = 1;
    fighter.Spawn(856, x, fighter.position.y - 100 + RandomRange(200), direction, 1, args, 3);
    ++fighter.action_data[1];
    fighter.action_data[0] = 45 - fighter.action_data[1] * 4;
}

__forceinline void ClimbVolley(Aya& fighter, float* args, float x, char direction) {
    args[0] = 4.0f - RandomRange(8);
    args[1] = fighter.action_data[3] + 150.0f;
    args[2] = 3;
    fighter.Spawn(856, x, fighter.position.y + RandomRange(300) - 150,
                  direction, 1, args, 3);
    ++fighter.action_data[3];
    fighter.action_data[2] = 25 - fighter.action_data[3] * 2;
}

__forceinline void ClimbBursts(Aya& fighter, float* args) {
    --fighter.action_data[0];
    if (fighter.action_data[0] <= 0) {
        if (!fighter.action_data[1] && fighter.opponent->position.x < 640) {
            fighter.action_data[1] = 1;
            fighter.action_data[3] = 1;
            fighter.action_data[4] = 1;
        }
        if (fighter.position.y < 1280) {
            fighter.PlayCharacterSound(22);
            if (!(fighter.action_data[1] % 2)) {
                ClimbCrossing(fighter, args, 1380, -1);
            } else {
                ClimbCrossing(fighter, args, -100, 1);
            }
            if (fighter.action_data[0] < 9) {
                fighter.action_data[0] = 9;
            }
        }
    }
    if (fighter.sequence_time >= 30) {
        --fighter.action_data[2];
        if (fighter.action_data[2] <= 0 && fighter.position.y < 960) {
            if (!(fighter.action_data[3] % 2)) {
                ClimbVolley(fighter, args, 1380, -1);
            } else {
                ClimbVolley(fighter, args, -100, 1);
            }
            if (fighter.action_data[2] < 10) {
                fighter.action_data[2] = 10;
            }
        }
    }
    if (fighter.sequence_time >= 60) {
        if (!(fighter.sequence_time % 14) && fighter.position.y < 1280) {
            if (!(fighter.action_data[4] % 2)) {
                CrossScreen(fighter, args, true, 500, 180);
            } else {
                CrossScreen(fighter, args, false, 500, 180);
            }
            ++fighter.action_data[4];
        }
        if (!(fighter.sequence_time % 16) && fighter.sequence_time >= 90 &&
            fighter.position.y < 1280) {
            if (!(fighter.action_data[4] % 2)) {
                CrossScreen(fighter, args, true, 800, 200);
            } else {
                CrossScreen(fighter, args, false, 800, 200);
            }
            ++fighter.action_data[4];
        }
    }
}

__forceinline void ClimbingSpell(Aya& fighter) {
    if (!fighter.sequence || fighter.sequence == 4 || fighter.sequence == 9) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence == 1 && fighter.collision == AttackObject::kHitContact) {
        float args[3] = {0, 0, 0};
        fighter.Spawn(856, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        fighter.SetSequence(5);
        fighter.Stop();
        fighter.OverrideCameraX(true, fighter.opponent->position.x);
        fighter.OverrideCameraY(true, fighter.position.y);
        fighter.OverrideCameraScale(true, 0.5f);
        fighter.position.x = fighter.opponent->position.x;
        fighter.position.y = fighter.opponent->position.y;
        return;
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 5) {
            fighter.speed.x = 5;
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(4);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.PlayCommonSound(30);
            return;
        }
    }
    if (fighter.sequence == 5) {
        fighter.OverrideCameraX(true, fighter.opponent->position.x);
        fighter.OverrideCameraY(true, fighter.opponent->position.y);
        fighter.position.x = fighter.opponent->position.x;
        fighter.position.y = fighter.opponent->position.y;
        if (fighter.sequence_time >= 60) {
            fighter.position.y = fighter.opponent->position.y;
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 6) {
        Climb(fighter);
        float args[3];
        ClimbBursts(fighter, args);
        if (fighter.sequence_time >= 300) {
            args[0] = 90;
            args[1] = 30;
            args[2] = 5;
            fighter.Spawn(856, 640, fighter.position.y + 100, 1, 1, args, 3);
            args[0] = -90;
            fighter.Spawn(856, 640, fighter.position.y + 100, 1, 1, args, 3);
            args[2] = 4;
            fighter.Spawn(856, fighter.opponent->position.x, fighter.position.y + 100,
                          1, 1, args, 3);
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 7) {
        fighter.position.x = fighter.opponent->position.x;
        fighter.speed.y = 40;
        if (fighter.position.y > 1280) {
            fighter.position.y = 1280;
        }
        if (fighter.sequence_time >= 40) {
            fighter.speed.y = -30;
            fighter.gravity.y = 0.5f;
            fighter.NextSequence();
            fighter.OverrideCameraX(false, fighter.opponent->position.x);
            fighter.OverrideCameraY(false, fighter.position.y);
            fighter.OverrideCameraScale(false, 0.5f);
            return;
        }
    }
    if (fighter.sequence == 8) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.SetSpellBackground(2, 60);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(21);
        fighter.speed.x = 60;
        fighter.speed.y = 16;
        fighter.gravity.y = 0.15f;
        float args[3];
        LandingBurst(fighter, args, 36);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.speed.x *= 0.25f;
        fighter.speed.y = 2;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            fighter.PlayCharacterSound(22);
            float args[3] = {0, 0, 6};
            fighter.Spawn(856, fighter.position.x, fighter.position.y, fighter.direction, 1,
                          args, 3);
            SpendSpellCard(fighter);
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.SetTimeStop(40);
            fighter.PlayCommonSound(23);
            fighter.CreateEffect(115, fighter.position.x - 80 * fighter.direction,
                                 fighter.position.y + 130, fighter.direction, 1);
        }
    }
}

__forceinline void FeatherSpell(Aya& fighter, bool air, bool boost) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(2, 2);
    if (fighter.Advance()) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        fighter.SetSpellBackground(2, 60);
        if (air) {
            fighter.gravity.y = 0.6f;
        }
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            Cast(fighter, 32, 144);
        }
        if (EnteredFrame(fighter, 8)) {
            if (boost) {
                float args[3] = {0, 0, 0};
                fighter.Spawn(857, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, args, 3);
                fighter.speed_boost_time = air ? 450 : 360;
            } else {
                float args[3] = {fighter.position.y == 0 ? 0.0f : 1.0f, 0, 0};
                fighter.Spawn(861, fighter.position.x + 0, fighter.position.y + 100,
                              fighter.direction, 1, args, 3);
            }
            fighter.PlayCharacterSound(13);
        }
    }
}

__forceinline void FallingFlock(Aya& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(2, 2);
    if (air) {
        if (fighter.sequence == 3) {
            fighter.CheckLedge();
        } else {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.position.y = fighter.GroundHeight();
                fighter.Stop();
                fighter.SetSequence(3);
                return;
            }
        }
    }
    if (fighter.action_data[0] == 1) {
        if (!(fighter.action_data[1] % 3) && fighter.action_data[1] <= 180) {
            float args[3] = {45, 40.0f + RandomRange(8), 1};
            fighter.Spawn(858,
                          fighter.opponent->position.x + (RandomRange(400) - 1000.0f) *
                              fighter.direction,
                          900.0f + RandomRange(100), fighter.direction, 1, args, 3);
        }
        if (!(fighter.action_data[1] % 40)) {
            fighter.PlayCharacterSound(17);
        }
        if (fighter.action_data[1] >= 180) {
            fighter.SetSequence(2);
            fighter.action_data[0] = 2;
            return;
        }
        ++fighter.action_data[1];
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        Cast(fighter, 21, 142);
        fighter.action_data[0] = 1;
        fighter.action_data[1] = 0;
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 4)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SpellRush(Aya& fighter, bool air) {
    if (air ? fighter.sequence == 6 :
        !fighter.sequence || fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2) {
        fighter.SetSpellBackground(2, 2);
    }
    if (fighter.sequence == 1) {
        if (!(fighter.sequence_time % 5)) {
            fighter.CreateEffect(127, fighter.position.x, 0, fighter.direction, -1);
        }
        if (fighter.collision == AttackObject::kBlocked ||
            fighter.collision == AttackObject::kArmoredHit || fighter.WallDirection()) {
            fighter.NextSequence();
            fighter.speed.x = -10;
            fighter.speed.y = 14;
            return;
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3 ||
        (air && (fighter.sequence == 4 || fighter.sequence == 5))) {
        if (!air || fighter.sequence == 2 || fighter.sequence == 3) {
            fighter.speed.x += 0.15f;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        }
        fighter.speed.y -= 0.5f;
        if (fighter.IsLanding()) {
            fighter.SetSequence(air ? 6 : 5);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (!air && fighter.sequence == 4) {
        BrakeForward(fighter, 2.5f);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        Cast(fighter, air ? 0 : -77, air ? 115 : 144);
    }
    if (EnteredSequence(fighter, 1)) {
        float args[2] = {0, 0};
        fighter.Spawn(862, fighter.position.x, fighter.position.y + 45,
                      fighter.direction, 1, args, 2);
        if (!air || fighter.position.y - fighter.GroundHeight() <= 150) {
            fighter.CreateEffect(127, fighter.position.x,
                                 air ? fighter.GroundHeight() : fighter.position.y,
                                 fighter.direction, -1);
        }
        fighter.SetVelocity(0, 40);
        fighter.PlayCharacterSound(5);
    }
    if (air) {
        if (fighter.sequence == 1 && fighter.sequence_time > 20) {
            fighter.SetSequence(4);
            fighter.speed.x *= 0.5f;
        }
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 20) {
        fighter.SetSequence(4);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
    }
}

} // namespace aya_update
