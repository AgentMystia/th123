#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/udonge.h"
#include "fighters/udonge_attacks.h"

namespace udonge_update {

using namespace action_update;

// Every member of this group resets the hit state at the point of release.
// The downward air version instead spends half the recovery time.
__forceinline void ReleaseSkill(Udonge& fighter) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void AimSkill(Udonge& fighter, float low, float high) {
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < low) {
        fighter.action_values[2] = low;
    }
    if (fighter.action_values[2] > high) {
        fighter.action_values[2] = high;
    }
}

__forceinline void DirectionalSkill(Udonge& fighter, int object, bool upward) {
    if (upward) {
        AimSkill(fighter, -50, -30);
    } else {
        AimSkill(fighter, -10, 10);
    }
    const int x = upward ? 68 : 72;
    const int y = upward ? 127 : 95;
    float args[3] = { fighter.action_values[2], object == 810 ? 1.0f : 20.0f, 0 };
    fighter.Spawn(object, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, args, 3);
    args[2] = object == 810 ? 5 : 4;
    // Action 506 prepares a second pose like 505 but sends only the first.
    if (object != 811 || !upward) {
        fighter.Spawn(object, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    }
    fighter.PlayCharacterSound(object == 810 ? 5 : 15);
}

__forceinline void FixedAngleSkill(Udonge& fighter, bool strong) {
    float args[4] = { strong ? -30.0f : -40.0f, strong ? 50.0f : 30.0f, 0, 0 };
    if (fighter.charging) {
        args[3] = strong ? 2 : 1;
    }
    fighter.Spawn(812, fighter.position.x + 68 * fighter.direction,
                  fighter.position.y + 127, fighter.direction, 1, args, 4);
    args[2] = 5;
    fighter.Spawn(812, fighter.position.x + 68 * fighter.direction,
                  fighter.position.y + 127, fighter.direction, 1, args, 4);
    fighter.PlayCharacterSound(5);
}

__forceinline void GroundSkill(Udonge& fighter, int object, bool strong) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[strong ? 2 : 1]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        ReleaseSkill(fighter);
        if (object == 812) {
            FixedAngleSkill(fighter, strong);
        } else {
            DirectionalSkill(fighter, object, strong);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(5);
    }
}

__forceinline void ReleaseAirSkill(Udonge& fighter, bool downward) {
    if (EnteredFrame(fighter, 4)) {
        if (downward) {
            fighter.SpendSpirit(200, 60);
            AimSkill(fighter, 20, 50);
        } else {
            ReleaseSkill(fighter);
            AimSkill(fighter, -10, 10);
        }
        const int x = downward ? 64 : 62;
        const int y = downward ? 105 : 127;
        float args[3] = { fighter.action_values[2], 20, 0 };
        fighter.Spawn(811, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(811, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(15);
        fighter.speed.x = -6;
        fighter.speed.y = 5;
        fighter.gravity.y = 0.6f;
        fighter.GainCardGauge(50);
    }
    if (EnteredFrame(fighter, 13)) {
        fighter.gravity.y = 0.5f;
    }
}

// The visual origin is above the fighter, but the opening angle is measured
// between the fighters' positions. A target exactly on a boundary is outside.
__forceinline bool InsideCone(Udonge& fighter) {
    if (fighter.direction == 1 && fighter.opponent->position.x > fighter.position.x &&
        fighter.opponent->position.y < Tan(fighter.cone_angle) *
            (fighter.opponent->position.x - fighter.position.x) + fighter.position.y &&
        fighter.opponent->position.y > Tan(-fighter.cone_angle) *
            (fighter.opponent->position.x - fighter.position.x) + fighter.position.y) {
        return true;
    }
    return fighter.direction == -1 && fighter.opponent->position.x < fighter.position.x &&
        fighter.opponent->position.y < Tan(fighter.cone_angle) *
            (fighter.position.x - fighter.opponent->position.x) + fighter.position.y &&
        fighter.opponent->position.y > Tan(-fighter.cone_angle) *
            (fighter.position.x - fighter.opponent->position.x) + fighter.position.y;
}

__forceinline void ConeBurst(Udonge& fighter) {
    float args[3] = { static_cast<float>(RandomRange(360)), 0, 3 };
    fighter.Spawn(816, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                  fighter.direction, 1, args, 3);
    fighter.PlayCharacterSound(14);
    if (InsideCone(fighter)) {
        args[2] = 1;
        fighter.Spawn(816, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline bool Widen(float& angle, const float& rate) {
    if (rate > 0) {
        angle += rate;
        return true;
    }
    return false;
}

__forceinline void OpenCone(Udonge& fighter, float minimum) {
    if (Widen(fighter.cone_angle, fighter.action_values[0])) {
        fighter.action_values[0] -= 0.2f;
        if (fighter.action_values[0] < minimum) {
            fighter.action_values[0] = minimum;
        }
    }
}

__forceinline void CheckConeTrigger(Udonge& fighter, bool strong) {
    if (!fighter.input.buttons[strong ? 2 : 1]) {
        fighter.charging = false;
    }
    OpenCone(fighter, strong ? 0.25f : 0.125f);
}

__forceinline void ConeEdges(Udonge& fighter, int y, bool pulse, short object = 816) {
    float args[3] = { 0, pulse ? 1.0f : 0.0f, pulse ? 4.0f : 0.0f };
    fighter.Spawn(object, fighter.position.x + 50 * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, args, 3);
    args[1] = pulse ? -1 : 1;
    args[2] = pulse ? 4 : 0;
    fighter.Spawn(object, fighter.position.x + 50 * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, args, 3);
}

__forceinline void PulseCone(Udonge& fighter, int y, bool strong) {
    const int interval = ((strong ? 13 : 8) - fighter.skill_levels[5]) * 5;
    if (fighter.sequence_time % interval == 0) {
        ConeEdges(fighter, y, true);
    }
}

__forceinline void ConeFocus(Udonge& fighter) {
    if (fighter.action_data[0] == 1) {
        if (fighter.action_data[1] % 60 == 0) {
            fighter.PlayCharacterSound(13);
        }
        ++fighter.action_data[1];
    }
    if (EnteredSequence(fighter, 2)) {
        ConeBurst(fighter);
    }
}

__forceinline void StartCone(Udonge& fighter, int y, bool strong) {
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.collision = AttackObject::kHitContact;
    ConeEdges(fighter, y, false);
    fighter.cone_angle = 0;
    fighter.action_values[0] = strong ? 1.4f : 0.8f;
}

__forceinline void ArcShot(Udonge& fighter, int x, int y, float angle, bool charged) {
    float args[3] = { angle, 10, charged ? 1.0f : 0.0f };
    fighter.Spawn(817, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, args, 3);
    ReleaseSkill(fighter);
    fighter.PlayCharacterSound(12);
}

__forceinline void GroundArc(Udonge& fighter, bool upward) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[upward ? 2 : 1]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    const float angle = upward ? -30.0f : 0.0f;
    const int x = upward ? 25 : 60;
    const int y = upward ? 145 : 100;
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, upward ? 3 : 4) && fighter.charging == 1) {
            if (upward) {
                ChargedFlash(fighter, 32, 57);
            } else {
                fighter.NextSequence();
                fighter.CreateEffect(62, fighter.position.x - 45 * fighter.direction,
                                     fighter.position.y + 132, fighter.direction, 1);
            }
        }
        if (EnteredFrame(fighter, upward ? 5 : 6)) {
            ArcShot(fighter, x, y, angle, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, upward ? 2 : 3)) {
        ArcShot(fighter, x, y, angle, true);
    }
}

__forceinline void ReleaseAirArc(Udonge& fighter, bool downward) {
    const float angle = downward ? 30.0f : 0.0f;
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5) && fighter.charging == 1) {
            ChargedFlash(fighter, 0, 145);
        }
        if (EnteredFrame(fighter, 6)) {
            ArcShot(fighter, 50, 140, angle, false);
        }
        if (EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 2)) {
            ArcShot(fighter, 25, 145, angle, true);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void PulseField(Udonge& fighter, bool alternate, bool on_target) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[alternate && on_target ? 2 : 1]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(alternate && !on_target ? 17 : 8);
        ReleaseSkill(fighter);
        float args[3];
        if (alternate) {
            args[0] = on_target ? fighter.skill_levels[6] * 0.25f + 1.5f
                                : fighter.skill_levels[6] * 0.3f + 2.2f;
            args[1] = on_target ? 90 : 180;
        } else {
            args[0] = on_target ? 1.5f : 2.5f;
            args[1] = fighter.skill_levels[2] * (on_target ? 20.0f : 45.0f) +
                      (on_target ? 60.0f : 120.0f);
        }
        args[2] = 0;
        if (on_target) {
            fighter.Spawn(alternate ? 821 : 820, fighter.opponent->position.x,
                          fighter.opponent->position.y + 120, fighter.direction, 1, args, 3);
        } else {
            fighter.Spawn(alternate ? 821 : 820, fighter.position.x - 8 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, args, 3);
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 12) {
        fighter.NextSequence();
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.PlayCharacterSound(8);
        fighter.collision = AttackObject::kHitContact;
    }
    if (fighter.sequence == 6 && fighter.sequence_time >= 20) {
        fighter.NextSequence();
    }
}

__forceinline void FadingImage(Udonge& fighter, bool jump) {
    if (!jump) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (jump) {
        if (!fighter.sequence) {
            fighter.CheckLedge();
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kLand);
            return;
        }
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (fighter.channels.alpha <= 245) {
            fighter.channels.alpha += 10;
        } else {
            fighter.channels.alpha = 255;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        if (jump) {
            fighter.action_values[0] = fighter.position.x;
            fighter.action_values[1] = fighter.position.y;
            fighter.channels.alpha = 0;
        }
        fighter.PlayCharacterSound(9);
        fighter.collision = AttackObject::kHitContact;
        if (jump) {
            fighter.speed.x = -4;
            fighter.speed.y = 13.5f;
            fighter.gravity.y = 0.45f;
        } else {
            fighter.channels.alpha = 0;
        }
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        float args[3] = { 0, 0, jump ? 0.0f : 2.0f };
        fighter.Spawn(825, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
}

// Slowing starts on the turn frame. Only the final one-unit steps count
// toward the timer. The spread retracts at 20, while the dash has no return phase.
__forceinline void ExpandImages(Udonge& fighter, bool dash) {
    if (!fighter.action_data[0]) {
        fighter.action_values[0] += fighter.action_values[1];
        const float maximum = dash ? 150.0f : 200.0f;
        if (fighter.action_values[0] >= maximum) {
            fighter.action_values[0] = maximum;
            fighter.action_data[0] = 1;
        }
    }
    if (fighter.action_data[0] >= 1 && (dash || fighter.action_data[0] < 20)) {
        fighter.action_values[0] += fighter.action_values[1];
        fighter.action_values[1] -= 8;
        if (fighter.action_values[1] < 1) {
            fighter.action_values[1] = 1;
            ++fighter.action_data[0];
        }
    }
}

__forceinline void StartSpread(Udonge& fighter, bool rising) {
    fighter.action_data[0] = 0;
    fighter.action_values[0] = 0;
    fighter.action_values[1] = 40;
    fighter.PlayCharacterSound(19);
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.collision = AttackObject::kHitContact;
    float args[4];
    if (fighter.skill_levels[7] >= 4) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 1;
        args[3] = 3;
        fighter.Spawn(826, fighter.position.x, fighter.position.y, 1, 1, args, 4);
    } else {
        args[0] = rising ? 45.0f : 0.0f;
        args[1] = 0;
        args[2] = 1;
        args[3] = rising ? 2.0f : 1.0f;
        fighter.Spawn(826, fighter.position.x, fighter.position.y, 1, 1, args, 4);
    }
    args[2] = 5;
    fighter.Spawn(826, fighter.position.x, fighter.position.y + 100, fighter.direction, 1, args, 3);
}

__forceinline void FinishImageDash(Udonge& fighter) {
    fighter.NextSequence();
    fighter.speed.x = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.5f;
    fighter.action_values[2] = Atan2(fighter.action_data[2], fighter.action_data[1]);
    fighter.position.x +=
        Cos(fighter.action_values[2]) * fighter.action_values[0] * fighter.direction;
    fighter.position.y += Sin(fighter.action_values[2]) * fighter.action_values[0] * 0.5f;
    if (fighter.opponent->WallDirection() == 1) {
        if (fighter.WallDirection() == 1) {
            fighter.position.x = 41;
        }
    } else if (fighter.opponent->WallDirection() == -1 && fighter.WallDirection() == -1) {
        fighter.position.x = 1239;
    }
}

__forceinline void StartImageDash(Udonge& fighter, bool backward) {
    fighter.action_data[0] = 0;
    fighter.action_values[0] = 0;
    fighter.action_values[1] = 40;
    fighter.action_data[1] = 0;
    fighter.action_data[2] = 0;
    fighter.PlayCharacterSound(19);
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.collision = AttackObject::kHitContact;
    if (fighter.direction * fighter.input.horizontal > 0) {
        fighter.action_data[1] = 1;
    }
    if (fighter.direction * fighter.input.horizontal < 0) {
        fighter.action_data[1] = -1;
    }
    if (fighter.input.vertical > 0) {
        fighter.action_data[2] = -1;
    }
    if (fighter.input.vertical < 0) {
        fighter.action_data[2] = 1;
    }
    float args[3];
#ifndef TH123_MATCH_RETAIL_LAYOUT
    // Object 826 uses the angle even for pose 5. The retail call leaves both
    // leading slots unwritten. Give it a defined angle in normal builds.
    args[0] = 0;
    args[1] = 0;
#endif
    args[2] = 5;
    fighter.Spawn(826, fighter.position.x, fighter.position.y + 100, fighter.direction, 1, args, 3);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45;
        args[1] = 0;
        args[2] = backward ? 2 : 1;
        fighter.Spawn(827, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
}

} // namespace udonge_update
