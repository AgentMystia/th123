#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/alice.h"

namespace alice_update {

using namespace action_update;

__forceinline void DollLaunch(Alice& fighter, short object, float angle, float speed,
                               int x, int y, int sound) {
    float parameters[] = {angle, speed, 0};
    fighter.collision = AttackObject::kHitContact;
    fighter.Spawn(object, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, parameters, 3);
    fighter.PlayCharacterSound(sound);
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(30);
}

__forceinline void GroundLaunch(Alice& fighter, bool alternate, float angle) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, alternate ? 7 : 3)) {
        if (alternate) {
            DollLaunch(fighter, 811, angle, 25, 8, 100, 10);
        } else {
            DollLaunch(fighter, 810, angle, 30, 8, 100, 3);
        }
    }
}

__forceinline void AirLaunch(Alice& fighter, float angle) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(3);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            fighter.speed.x = -5;
            fighter.speed.y = 5;
            fighter.gravity.y = 0.5f;
        }
        if (EnteredFrame(fighter, 6)) {
            DollLaunch(fighter, 811, angle, 25, 17, 104, 10);
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void OrbitDolls(Alice& fighter, bool airborne, float variant) {
    if (EnteredSequence(fighter, 1)) {
        float count = 4;
        if (fighter.skill_levels[8] >= 2) {
            count = 5;
        }
        if (fighter.skill_levels[8] >= 4) {
            count = 6;
        }
        // The initial angle selects whether the doll starts behind Alice.
        float i = 0;
        const double limit = count;
        for (; i < limit; ++i) {
            float parameters[] = {i * 360 / count, 0, 0, variant};
            fighter.Spawn(812, fighter.position.x, fighter.position.y + 120, fighter.direction,
                          1 - (Sin(-parameters[0]) > 0 ? 1 : 0) * 2, parameters, 4);
        }
        fighter.PlayCharacterSound(3);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
    if (airborne) {
        if (EnteredSequence(fighter, 3)) {
            fighter.gravity.y = 0.5f;
        }
        if (EnteredSequence(fighter, 4)) {
            fighter.SetAction(Character::kFalling);
        }
    }
}

// The charged volley adds one doll at every skill level. Each doll draws
// its angle separately, so the number of RNG calls depends on the level.
__forceinline void ScatterDolls(Alice& fighter, bool charged, bool high) {
    switch (fighter.skill_levels[1]) {
    case 0:
        fighter.action_data[1] = charged ? 4 : 3;
        break;
    case 1:
    case 2:
        fighter.action_data[1] = charged ? 5 : 4;
        break;
    case 3:
    case 4:
        fighter.action_data[1] = charged ? 6 : 5;
        break;
    }
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
    for (int i = 0; i < fighter.action_data[1]; ++i) {
        float parameters[] = {high ? RandomRange(45) - (charged ? 10.0f : 30.0f)
                                   : RandomRange(45) + (charged ? 30.0f : 20.0f),
                              15, 0};
        fighter.Spawn(815, fighter.position.x + 14 * fighter.direction, fighter.position.y + 111,
                      fighter.direction, 1, parameters, 3);
    }
    fighter.PlayCharacterSound(5);
    fighter.SpendSpirit(200, 120);
}

__forceinline void JumpVolley(Alice& fighter, bool airborne, bool high) {
    if ((!airborne && (fighter.sequence == 0 || fighter.sequence == 4)) ||
        fighter.sequence == 8) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[high ? 2 : 1]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1 || fighter.sequence == 2 || fighter.sequence == 3 ||
        fighter.sequence == 5 || fighter.sequence == 6 || fighter.sequence == 7) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(8);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3) && fighter.charging == 1) {
        fighter.SetSequence(4);
        fighter.CreateEffect(62, fighter.position.x - 4 * fighter.direction,
                             fighter.position.y + 116, fighter.direction, -1);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = -7.5f;
        fighter.speed.y = 12.5f;
        fighter.gravity.y = 0.7f;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.speed.x = -6;
        fighter.speed.y = 17.5f;
        fighter.gravity.y = 0.7f;
    }
    if (EnteredSequence(fighter, 2)) {
        ScatterDolls(fighter, false, high);
    }
    if (EnteredSequence(fighter, 6)) {
        ScatterDolls(fighter, true, high);
    }
}

// The charged light-button version really does check levels 6 and 7.
// Level 6 keeps the default count. The other versions use levels 3 and 4.
__forceinline void Barrage(Alice& fighter, bool heavy, bool charged) {
    int count = charged ? 5 : 4;
    if (charged && !heavy) {
        if (fighter.skill_levels[5] >= 6) {
            count = 5;
        }
        if (fighter.skill_levels[5] >= 7) {
            count = 6;
        }
    } else {
        if (fighter.skill_levels[5] >= 3) {
            count = charged ? 6 : 5;
        }
        if (fighter.skill_levels[5] >= 4) {
            count = charged ? 7 : 6;
        }
    }
    for (float i = 0; static_cast<double>(i) < count; ++i) {
        float parameters[] = {
            static_cast<float>(RandomRange(heavy ? 60 : 80) * 0.1f + (heavy ? 9 : 2)),
            static_cast<float>(RandomRange(70) * 0.1f + 21), 0
        };
        fighter.Spawn(816, fighter.position.x + 124 * fighter.direction, fighter.position.y + 100,
                      fighter.direction, 1, parameters, 3);
    }
    fighter.PlayCharacterSound(3);
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void ChargedBarrage(Alice& fighter, bool heavy) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[heavy ? 2 : 1]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 15) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 8) && fighter.charging == 1) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 33,
                                 fighter.position.y + 112, fighter.direction, -1);
            return;
        }
        if (EnteredFrame(fighter, 10)) {
            Barrage(fighter, heavy, false);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        Barrage(fighter, heavy, true);
    }
}

__forceinline void DollCommand(Alice& fighter, bool heavy) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[heavy ? 2 : 1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        float parameters[] = {3, 5, heavy ? 9.0f : 0.0f};
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
        fighter.PlayCharacterSound(40);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
}

__forceinline void FormationDoll(Alice& fighter, float* parameters, float angle, float speed,
                                  float delay) {
    parameters[0] = angle;
    parameters[1] = speed;
    parameters[3] = delay;
    fighter.Spawn(820, fighter.position.x + 0, fighter.position.y + 120, fighter.direction,
                  -1, parameters, 4);
}

__forceinline void BeginFormation(Alice& fighter) {
    fighter.PlayCharacterSound(3);
    fighter.SpendSpirit(200, 120);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
}

__forceinline void Formation(Alice& fighter, bool airborne, bool heavy) {
    if (fighter.sequence == 2 && fighter.sequence_time >= 20) {
        if (airborne) {
            fighter.gravity.y = 0.5f;
        }
        fighter.NextSequence();
        return;
    }
    if (airborne && (fighter.sequence == 3 || fighter.sequence == 7)) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(8);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 3 && !fighter.frame_time) {
        BeginFormation(fighter);
        float parameters[] = {heavy ? 5.0f : 4.0f, heavy ? 17.0f : 15.0f, 0,
                              heavy ? 0.0f : 10.0f};
        fighter.Spawn(820, fighter.position.x + 0, fighter.position.y + 120, fighter.direction,
                      -1, parameters, 4);
        if (heavy) {
            FormationDoll(fighter, parameters, 10, 17, 5);
            FormationDoll(fighter, parameters, 5, 12, 10);
            FormationDoll(fighter, parameters, 10, 12, 15);
        } else {
            FormationDoll(fighter, parameters, -4, 15, 5);
            FormationDoll(fighter, parameters, 8, 14, 15);
            FormationDoll(fighter, parameters, -8, 14, 0);
        }
    }
    if (EnteredSequence(fighter, 4) || (airborne && EnteredSequence(fighter, 8))) {
        fighter.SetAction(airborne ? Character::kFalling : Character::kIdle);
    }
}

__forceinline void PlaceDoll(Alice& fighter, int last) {
    if (fighter.sequence_time % 7 == 0 && fighter.action_data[0] <= last) {
        float parameters[] = {RandomU32() % 110 - 60.0f, RandomU32() % 170 + 10.0f, 0};
        if (RandomRange(100) <= 50) {
            fighter.action_data[1] = 1;
        } else {
            fighter.action_data[1] = -1;
        }
        fighter.Spawn(821, fighter.position.x + fighter.direction * parameters[0],
                      fighter.position.y + parameters[1], fighter.direction,
                      fighter.action_data[1], parameters, 3);
        ++fighter.action_data[0];
    }
}

__forceinline void PlacementCost(Alice& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void AirPlacement(Alice& fighter, bool heavy) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        PlaceDoll(fighter, heavy ? 10 : 6);
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= (heavy ? 50 : 20)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence <= 2) {
        fighter.speed.y -= 0.1f;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        PlacementCost(fighter);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void FanDolls(Alice& fighter, float variant) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 3 && !fighter.frame_time) {
        BeginFormation(fighter);
        float count = 6;
        float spacing = 15;
        if (fighter.skill_levels[10] >= 2) {
            count = 8;
            spacing = 10;
        }
        if (fighter.skill_levels[10] >= 3) {
            count = 10;
            spacing = 9;
        }
        if (fighter.skill_levels[10] >= 4) {
            count = 12;
            spacing = 8;
        }
        float i = 0;
        const double limit = count;
        for (; i < limit; ++i) {
            float parameters[] = {i * spacing - 175, RandomRange(12) + 12.0f, 0,
                                  static_cast<float>(RandomRange(8)), variant};
            fighter.Spawn(822, fighter.position.x, fighter.position.y + 120, fighter.direction,
                          -1, parameters, 5);
        }
    }
}

__forceinline void CommandTimers(Alice& fighter, int first, int second) {
    if (fighter.sequence == 1 && fighter.sequence_time > first) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 2 && fighter.sequence_time > second) {
        fighter.NextSequence();
    }
    AdvanceOrIdle(fighter);
}

__forceinline void GroundCommand(Alice& fighter, bool extended) {
    fighter.CheckLedge();
    if (extended && !fighter.sequence && fighter.sequence_time == 1) {
        fighter.release_doll = false;
    }
    CommandTimers(fighter, 12, extended ? 33 : 18);
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(3);
        fighter.collision = AttackObject::kHitContact;
        PlacementCost(fighter);
    }
}

__forceinline void AirCommand(Alice& fighter, bool extended) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(4);
            return;
        }
    }
    if (extended && !fighter.sequence && fighter.sequence_time == 1) {
        fighter.release_doll = false;
    }
    CommandTimers(fighter, extended ? 24 : 20, extended ? 21 : 10);
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            fighter.release_doll = true;
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.release_doll = false;
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.PlayCharacterSound(3);
            fighter.collision = AttackObject::kHitContact;
            PlacementCost(fighter);
        }
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void StockDoll(Alice& fighter) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 8)) {
        fighter.PlayCharacterSound(3);
        fighter.SpendSpirit(200, 45);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        if (++fighter.doll_counts[Alice::kStored] >= 3) {
            fighter.doll_counts[Alice::kStored] = 3;
        }
        float parameters[] = {0, 0, static_cast<float>(fighter.doll_counts[Alice::kStored])};
        fighter.Spawn(830, fighter.position.x + 0, fighter.position.y + 120, fighter.direction,
                      -1, parameters, 3);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void AimAtDoll(Alice& fighter, bool heavy) {
    fighter.CheckLedge();
    if (fighter.sequence == 2 && fighter.sequence_time >= 18) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(13);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        // Retail requests a four-float copy from a three-float local.
        // Preserve that layout only for the matching build. Object 827
        // consumes angle, speed and sequence, never the spare fourth slot.
#if defined(TH123_MATCH_RETAIL_LAYOUT)
        float parameters[3];
#else
        float parameters[4];
        parameters[3] = 0;
#endif
        if (fighter.doll_counts[Alice::kPlaced] > 0) {
            const int count = fighter.doll_counts[Alice::kPlaced];
            parameters[0] = -Atan2(fighter.doll_y[count - 1] - fighter.position.y - 115,
                                   (fighter.doll_x[count - 1] - fighter.position.x -
                                    fighter.direction * 13) * fighter.direction);
        } else {
            parameters[0] = 0;
        }
        parameters[1] = 30;
        parameters[2] = fighter.skill_levels[11] >= 4 ? (heavy ? 6.0f : 3.0f)
                                                     : (heavy ? 5.0f : 0.0f);
        fighter.Spawn(827, fighter.position.x + fighter.direction * 13, fighter.position.y + 115,
                      fighter.direction, -1, parameters, 4);
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 2;
        fighter.Spawn(827, fighter.position.x + fighter.direction * 13, fighter.position.y + 115,
                      fighter.direction, -1, parameters, 4);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void FinishOrbit(Character& fighter) {
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
    fighter.SetSequence(4);
}

} // namespace alice_update
