#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/iku.h"

namespace iku_update {

using namespace action_update;

enum ShotHeight { kGroundShot, kAirShot };
enum BoltPattern { kSingleBolt, kSpreadBolts };
enum SoundTiming { kSoundBeforeCost, kSoundAfterCost };

__forceinline void SleeveTrail(Iku& fighter, float pose, int x = 0, int y = 0) {
    float trail[3];
    trail[0] = 0;
    trail[1] = 0;
    trail[2] = pose;
    fighter.Spawn(899, x ? fighter.position.x + x * fighter.direction : fighter.position.x,
                  y ? fighter.position.y + y : fighter.position.y, fighter.direction, 1, trail, 3);
}

// The upper and lower halves of the ring draw on opposite sides of the sleeve.
__forceinline void DrawSparks(Iku& fighter, float* spark, int offset, float speed, int step = 60) {
    for (int angle = 0; angle < 360; angle += step) {
        spark[0] = angle + 30.0f + RandomRange(30);
        spark[1] = speed;
        spark[2] = 2;
        if (spark[0] >= 0 && spark[0] <= 180) {
            fighter.Spawn(815,
                offset ? fighter.position.x + offset * fighter.direction : fighter.position.x,
                fighter.position.y, fighter.direction, 1, spark, 3);
        } else {
            fighter.Spawn(815,
                offset ? fighter.position.x + offset * fighter.direction : fighter.position.x,
                fighter.position.y, fighter.direction, -1, spark, 3);
        }
    }
}

__forceinline void SleeveBurst(Iku& fighter, int offset, float pose) {
    float spark[3];
    DrawSparks(fighter, spark, offset, 25);
    spark[0] = 0;
    spark[1] = 0;
    spark[2] = pose;
    fighter.Spawn(899, fighter.position.x, fighter.position.y, fighter.direction, 1, spark, 3);
}

__forceinline void BrakeSleeve(Iku& fighter) {
    if (fighter.speed.x > 0) {
        fighter.speed.x -= 0.6f;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
}

__forceinline void ChargeFlash(Iku& fighter, int height) {
    fighter.NextSequence();
    fighter.CreateEffect(62, fighter.position.x + 11 * fighter.direction,
                         fighter.position.y + height, fighter.direction, 1);
}

// Ground and air shots share their charge animation. A landing can
// replace the current sequence before Advance reaches the release frame.
__forceinline bool AdvanceBolt(Iku& fighter, ShotHeight stance) {
    if (stance == kGroundShot || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (stance == kAirShot && fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return false;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 1) || (stance == kAirShot && EnteredSequence(fighter, 2))) {
        fighter.SetAction(stance == kAirShot ? Character::kFalling : Character::kIdle);
        return false;
    }
    return true;
}

__forceinline void FireFan(Iku& fighter, bool charged, SoundTiming sound,
                           int x, int y, float first, int step, int arc) {
    if (sound == kSoundBeforeCost) {
        fighter.PlayCharacterSound(0);
    }
    fighter.SpendSpirit(200, 45);
    fighter.GainCardGauge(charged ? 50 : 30);
    fighter.collision = AttackObject::kHitContact;
    if (sound == kSoundAfterCost) {
        fighter.PlayCharacterSound(0);
    }
    float shot[3];
    shot[1] = 8;
    shot[2] = 0;
    for (int angle = 0; angle < arc; angle += step) {
        shot[0] = first - angle;
        fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                      fighter.direction, 1, shot, 3);
    }
}

__forceinline void StartBolt(Iku& fighter, bool contact_first, int sound = 1) {
    if (contact_first) {
        fighter.collision = AttackObject::kHitContact;
    }
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
    if (!contact_first) {
        fighter.collision = AttackObject::kHitContact;
    }
    fighter.PlayCharacterSound(sound);
}

__forceinline void Bolt(Iku& fighter, float* shot, float angle) {
    shot[0] = angle;
    fighter.Spawn(801, fighter.position.x + 70 * fighter.direction, fighter.position.y + 140,
                  fighter.direction, 1, shot, 3);
}

__forceinline void BoltVolley(Iku& fighter, ShotHeight stance, bool charged, BoltPattern pattern) {
    StartBolt(fighter, !charged && (stance == kGroundShot || pattern == kSpreadBolts));
    float shot[3];
    if (pattern == kSpreadBolts) {
        shot[0] = charged ? 15 : 10;
        shot[1] = 35;
        shot[2] = 3;
        if (charged) {
            fighter.Spawn(801, fighter.position.x + 70 * fighter.direction,
                          fighter.position.y + 140, fighter.direction, 1, shot, 3);
            Bolt(fighter, shot, 0);
            Bolt(fighter, shot, -15);
            Bolt(fighter, shot, 35);
            Bolt(fighter, shot, -35);
        } else {
            fighter.Spawn(801, fighter.position.x + 70 * fighter.direction,
                          fighter.position.y + 140, fighter.direction, 1, shot, 3);
            Bolt(fighter, shot, -10);
            Bolt(fighter, shot, 20);
            Bolt(fighter, shot, -20);
        }
    } else {
        shot[0] = 0;
        shot[1] = charged ? 22.5f : 15;
        shot[2] = 0;
        fighter.Spawn(801, fighter.position.x + 130 * fighter.direction,
                      fighter.position.y + (stance == kAirShot ? 145 : 140), fighter.direction,
                      1, shot, 3);
    }
}

__forceinline void BoltShot(Iku& fighter, ShotHeight stance, BoltPattern pattern) {
    if (!AdvanceBolt(fighter, stance)) {
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 5) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x,
                                 fighter.position.y + (stance == kAirShot ? 155 : 160),
                                 fighter.direction, 1);
            fighter.NextSequence();
        }
        if (EnteredFrame(fighter, 6)) {
            BoltVolley(fighter, stance, false, pattern);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 2)) {
            BoltVolley(fighter, stance, true, pattern);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 5)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void RisingBolt(Iku& fighter, float* shot, float angle, int x, int y) {
    shot[0] = angle;
    shot[1] = 15;
    shot[2] = 5;
    fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, shot, 3);
}

__forceinline void AirFan(Iku& fighter, SoundTiming sound) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame && fighter.sequence == 1) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame && fighter.sequence == 2) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 4 && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x - 30 * fighter.direction,
                                 fighter.position.y + 135, fighter.direction, 1);
            fighter.NextSequence();
        }
        if (!fighter.frame_time && fighter.frame == 7) {
            FireFan(fighter, false, sound, 52, 150, 40, 20, 100);
        }
        if (!fighter.frame_time && fighter.frame == 14) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && fighter.frame == 4) {
            FireFan(fighter, true, sound, 52, 150, 60, 15, 135);
        }
        if (!fighter.frame_time && fighter.frame == 11) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void StandingFan(Iku& fighter, SoundTiming sound) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x - 30 * fighter.direction,
                                 fighter.position.y + 112, fighter.direction, 1);
            fighter.NextSequence();
        }
        if (EnteredFrame(fighter, 7)) {
            FireFan(fighter, false, sound, 60, 132, 40, 20, 100);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 4)) {
        FireFan(fighter, true, kSoundAfterCost, 60, 132, 60, 15, 135);
    }
}

} // namespace iku_update
