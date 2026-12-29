#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/aya.h"

namespace aya_update {

using namespace action_update;

// The vertical ground shot keeps its original integer bearing for a single
// gust. Charged shots and the other directions use the floating-point aim.
enum WindPath { kStraight, kRising, kDescending, kCurved };

__forceinline void ClampWind(Aya& fighter, WindPath path, bool charged) {
    fighter.action_data[2] = -static_cast<short>(Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
    short low = path == kRising ? -60 : path == kDescending ? 20 : -10;
    short high = path == kRising ? -30 : path == kDescending ? 40 : 10;
    if (path == kRising && charged) {
        if (fighter.action_data[2] > high) {
            fighter.action_data[2] = high;
        }
        if (fighter.action_data[2] < low) {
            fighter.action_data[2] = low;
        }
    } else {
        if (fighter.action_data[2] < low) {
            fighter.action_data[2] = low;
        }
        if (fighter.action_data[2] > high) {
            fighter.action_data[2] = high;
        }
    }
    if (path == kStraight) {
        fighter.TrackOpponent(20, -20);
    } else if (path == kDescending) {
        fighter.TrackOpponent(60, 20);
    } else if (path == kRising && charged) {
        fighter.TrackOpponent(-30, -70);
    }
}

__forceinline void WindVolley(Aya& fighter, WindPath path, bool air, bool charged) {
    bool early_gain = !air && path == kStraight;
    if (early_gain) {
        fighter.GainCardGauge(charged ? 30 : 10);
    }
    ClampWind(fighter, path, charged);
    fighter.SpendSpirit(200, 45);
    fighter.collision = AttackObject::kHitContact;
    if (!early_gain) {
        fighter.GainCardGauge(charged ? 30 : 10);
    }
    int offset = air ? 70 : 83;
    float args[3];
    args[0] = path == kRising && !charged ?
              static_cast<float>(fighter.action_data[2]) : fighter.aim_angle;
    args[1] = 20;
    args[2] = 0;
    fighter.Spawn(800, fighter.position.x + offset * fighter.direction,
                  fighter.position.y + 126, fighter.direction, 1, args, 3);
    if (charged) {
        args[0] = fighter.aim_angle + 15;
        args[1] = 20;
        args[2] = 0;
        fighter.Spawn(800, fighter.position.x + offset * fighter.direction,
                      fighter.position.y + 126, fighter.direction, 1, args, 3);
        args[0] = fighter.aim_angle - 15;
        args[1] = 20;
        args[2] = 0;
        fighter.Spawn(800, fighter.position.x + offset * fighter.direction,
                      fighter.position.y + 126, fighter.direction, 1, args, 3);
    }
    fighter.PlayCharacterSound(0);
}

__forceinline void AdvanceWindShot(Aya& fighter, WindPath path, bool air) {
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || (air && EnteredSequence(fighter, 2))) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 3) && fighter.charging == 1) {
            fighter.NextSequence();
            if (air) {
                fighter.CreateEffect(62, fighter.position.x - 14 * fighter.direction,
                                     fighter.position.y + 226, fighter.direction, 1);
            } else {
                fighter.CreateEffect(62, fighter.position.x + 0, fighter.position.y + 216,
                                     fighter.direction, 1);
            }
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            WindVolley(fighter, path, air, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        WindVolley(fighter, path, air, true);
    }
}

__forceinline void WindShot(Aya& fighter, WindPath path, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2 && !fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (air) {
        if ((fighter.sequence == 0 && fighter.frame > 6) ||
            (fighter.sequence == 1 && fighter.frame > 4)) {
            fighter.speed.y -= fighter.gravity.y;
        }
        if (fighter.IsLanding() && fighter.sequence < 2) {
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceWindShot(fighter, path, air);
}

__forceinline bool StartCurve(Aya& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2) {
        if (air && ((fighter.sequence == 0 && fighter.frame > 8) ||
                    (fighter.sequence == 1 && fighter.frame > 5))) {
            fighter.speed.y -= fighter.gravity.y;
        }
        if (!fighter.input.buttons[2]) {
            fighter.charging = false;
        }
        if (air && fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return false;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || (air && EnteredSequence(fighter, 2))) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return false;
    }
    return true;
}

__forceinline void ChargeCurve(Aya& fighter) {
    fighter.SpendSpirit(200, 60);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
}

__forceinline void StraightGust(Aya& fighter) {
    ChargeCurve(fighter);
    fighter.PlayCharacterSound(3);
    float args[3] = {0, 25, 0};
    fighter.Spawn(804, fighter.position.x + 110 * fighter.direction,
                  fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void TurnGust(Aya& fighter, bool air, bool reverse) {
    if (!StartCurve(fighter, air)) {
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, air ? 4 : 2) && fighter.charging == 1) {
            fighter.NextSequence();
            if (air) {
                fighter.CreateEffect(62, fighter.position.x + 7 * fighter.direction,
                                     fighter.position.y + 187, fighter.direction, 1);
            } else {
                fighter.CreateEffect(62, fighter.position.x + 12 * fighter.direction,
                                     fighter.position.y + 172, fighter.direction, 1);
            }
        }
        if (EnteredFrame(fighter, air ? 6 : 4)) {
            ChargeCurve(fighter);
            fighter.PlayCharacterSound(2);
            float angle = air ? 50.0f : 40.0f;
            float args[3] = {reverse ? angle : -angle, reverse ? -4.0f : 4.0f, 0};
            float height = reverse ? 50.0f : (air ? 156.0f : 100.0f);
            fighter.Spawn(801, fighter.position.x + 110 * fighter.direction,
                          fighter.position.y + height, fighter.direction, 1, args, 3);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 3)) {
        ChargeCurve(fighter);
        ClampWind(fighter, kCurved, true);
        fighter.PlayCharacterSound(2);
        float args[3] = {50, -4, 0};
        fighter.Spawn(801, fighter.position.x + 116 * fighter.direction,
                      fighter.position.y + 105, fighter.direction, 1, args, 3);
        args[0] = -50;
        args[1] = 4;
        args[2] = 0;
        fighter.Spawn(801, fighter.position.x + 116 * fighter.direction,
                      fighter.position.y + 105, fighter.direction, 1, args, 3);
    }
}

} // namespace aya_update
