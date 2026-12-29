#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/suika.h"

namespace suika_update {

using namespace action_update;

__forceinline void HoldStrike(Suika& fighter) {
    if (!fighter.input.buttons[0]) {
        fighter.charging = false;
    }
}

__forceinline void ChargeFlash(Suika& fighter, int distance, int height) {
    fighter.NextSequence();
    fighter.CreateEffect(62, fighter.position.x - distance * fighter.direction,
                         fighter.position.y + height, fighter.direction, 1);
}

__forceinline void Swing(Suika& fighter, int id) {
    fighter.PlayCommonSound(id);
    fighter.preserve_speed = false;
}

__forceinline void StrikeBurst(Suika& fighter, float sequence) {
    fighter.PlayCharacterSound(0);
    float args[3] = { 0, 0, sequence };
    fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void ImpactPair(Suika& fighter, int x, int y, float pose, float angle) {
    fighter.PlayCharacterSound(1);
    fighter.ShakeCamera(5);
    float args[3] = { 0, 0, pose };
    fighter.Spawn(848, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, args, 3);
    args[0] = angle;
    args[2] = 2;
    fighter.Spawn(848, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, args, 3);
}

__forceinline void EndRush(AnimationObject& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void SpendShot(Suika& fighter) {
    fighter.SpendSpirit(200, 45);
    fighter.GainCardGauge(30);
}

__forceinline void MarkShot(Suika& fighter, int sound) {
    fighter.collision = AttackObject::kHitContact;
    fighter.PlayCharacterSound(sound);
}

// The first ground shot spends spirit after the object is created. Its
// charged follow-up and both airborne shots spend it before creating objects.
__forceinline void Toss(Suika& fighter, int x) {
    float args[3] = { 15, 10, 0 };
    fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + 100,
                  fighter.direction, 1, args, 3);
}

__forceinline void TimedToss(Suika& fighter, bool air) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            ChargeFlash(fighter, air ? 35 : 40, air ? 80 : 70);
            return;
        }
        if (EnteredFrame(fighter, 6)) {
            if (air) {
                SpendShot(fighter);
            }
            Toss(fighter, air ? 50 : 85);
            if (!air) {
                SpendShot(fighter);
            }
            MarkShot(fighter, 2);
        }
        if (air && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time &&
            (fighter.frame == 3 || fighter.frame == 8 || fighter.frame == 13)) {
            if (fighter.frame == 3) {
                SpendShot(fighter);
            }
            Toss(fighter, air ? 50 : 85);
            MarkShot(fighter, 2);
        }
        if (air && EnteredFrame(fighter, 16)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void AimToss(Suika& fighter, int x, float low, float high, bool fan) {
    SpendShot(fighter);
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < low) {
        fighter.action_values[2] = low;
    }
    if (fighter.action_values[2] > high) {
        fighter.action_values[2] = high;
    }
    float args[3] = { fighter.action_values[2], 30, 3 };
    fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + 100,
                  fighter.direction, 1, args, 3);
    if (fan) {
        args[0] = fighter.action_values[2] + 10;
        fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = fighter.action_values[2] - 10;
        fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
    MarkShot(fighter, 3);
}

__forceinline void SelectLayer(Suika& fighter, float angle) {
    if (angle < 0 || angle > 180) {
        fighter.action_data[0] = -1;
    } else {
        fighter.action_data[0] = 1;
    }
}

__forceinline void Scatter(Suika& fighter, float (&args)[3], bool reuse,
                           short id = 811, int x = 40) {
    for (float i = 0; i < 6; ++i) {
        args[0] = i * 60 - 20 + RandomRange(40);
        args[1] = RandomRange(8) + 30.0f;
        if (reuse) {
            args[2] = 1;
        }
        SelectLayer(fighter, args[0]);
        fighter.Spawn(id, fighter.position.x + x * fighter.direction, fighter.position.y,
                      fighter.direction, fighter.action_data[0], args, 3);
    }
}

__forceinline void CrouchingBurst(Suika& fighter) {
    float args[3] = { 0, 0, 7 };
    fighter.Spawn(800, fighter.position.x + 210 * fighter.direction, fighter.position.y,
                  fighter.direction, 1, args, 3);
    Scatter(fighter, args, true);
}

__forceinline void GroundImpact(Suika& fighter, float shake) {
    fighter.CreateEffect(58, fighter.position.x + 198 * fighter.direction,
                         0, fighter.direction, -2);
    fighter.ShakeCamera(shake);
}

// The airborne variants of both shot types watch B, including actions 414 through 416.
__forceinline void FireHeavyShot(Suika& fighter, int x, int y, float angle, float speed) {
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
    float args[3] = { angle, speed, 0 };
    fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, args, 3);
    MarkShot(fighter, 2);
}

__forceinline void Rebound(Suika& fighter) {
    if (!fighter.sequence || fighter.sequence == 5) {
        fighter.CheckLedge();
        if (!fighter.sequence) {
            BrakeForward(fighter, 0.5f);
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time % 15 == 0) {
        fighter.PlayCommonSound(28);
    }
    if (fighter.sequence < 5) {
        fighter.speed.y -= fighter.gravity.y;
        if ((fighter.sequence == 1 || fighter.sequence == 2) &&
            fighter.collision != AttackObject::kNoContact &&
            fighter.collision != AttackObject::kParried) {
            fighter.SetSequence(3);
            fighter.speed.x = -3;
            fighter.speed.y = 13;
            fighter.gravity.y = 0.75f;
            fighter.collision = AttackObject::kHitContact;
            return;
        }
        if (fighter.IsLanding()) {
            fighter.gravity.y = fighter.speed.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 5) {
        if (fighter.speed.x > 0) {
            BrakeForward(fighter, 1);
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x += 1;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 12;
        fighter.speed.y = 9;
        fighter.gravity.y = 0.5f;
    }
}

} // namespace suika_update
