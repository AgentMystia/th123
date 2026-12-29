#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/udonge.h"

namespace udonge_update {

using namespace action_update;

__forceinline void StrikeEffect(Udonge& fighter, short effect, float pose) {
    float args[3] = { 0, 0, pose };
    fighter.Spawn(effect, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void HideForRush(Udonge& fighter) {
    fighter.opacity = 0;
    fighter.channels.alpha = 0;
}

__forceinline void ForwardStrike(Udonge& fighter) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = false;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 17.5f;
    }
    if (!fighter.sequence) {
        if (fighter.speed.x > 0) {
            fighter.speed.x -= 0.75f;
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        if (fighter.charging == 1) {
            fighter.SetSequence(3);
            fighter.CreateEffect(62, fighter.position.x - 86 * fighter.direction,
                                 fighter.position.y + 108, fighter.direction, 1);
            fighter.collision_limit = 1;
            return;
        }
        fighter.PlayCommonSound(29);
        StrikeEffect(fighter, 848, 4);
        HideForRush(fighter);
        fighter.speed.x = -250;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.speed.x = 17.5f;
        fighter.PlayCommonSound(29);
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.05f;
        if (fighter.opacity <= 250) {
            fighter.opacity += 5;
        } else {
            fighter.opacity = 255;
        }
        if (fighter.sequence_time >= 18 || fighter.collision) {
            fighter.opacity = 255;
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 1);
    }
    if (fighter.sequence == 4) {
        fighter.speed.x -= 0.1f;
        if (fighter.sequence_time >= 24 || fighter.collision) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 5) {
        BrakeForward(fighter, 1);
    }
}

__forceinline void ChargedSweep(Udonge& fighter) {
    if (fighter.sequence != 5) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(6);
            return;
        }
    }
    if (fighter.CheckAttackTransition(true)) {
        return;
    }
    if (EnteredSequence(fighter, 0)) {
        fighter.preserve_speed = false;
        fighter.collision_limit = 1;
        fighter.collision = AttackObject::kNoContact;
        fighter.Stop();
        fighter.charging = true;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.speed.x = fighter.action_values[0];
        fighter.collision_limit = 1;
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = false;
    }
    if (!fighter.sequence || fighter.sequence == 2 || fighter.sequence == 4) {
        if (fighter.speed.x > 0) {
            BrakeForward(fighter, 1);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        fighter.speed.x = 12.5f;
        fighter.PlayCommonSound(28);
    }
    if (fighter.sequence == 1) {
        if (fighter.charging && fighter.sequence_time >= 9) {
            if (!fighter.collision) {
                fighter.action_data[0] = 1;
            }
            float args[3] = { 0, fighter.speed.x, 10 };
            fighter.Spawn(848, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 3);
            HideForRush(fighter);
            fighter.collision_limit = 0;
            fighter.collision = AttackObject::kNoContact;
            fighter.action_values[0] = fighter.speed.x;
            fighter.speed.x = -280;
            fighter.SetSequence(3);
            fighter.CreateEffect(62, fighter.position.x - 15 * fighter.direction,
                                 fighter.position.y + 60, fighter.direction, 1);
            return;
        }
        if (fighter.sequence_time > 16) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 36) {
        fighter.NextSequence();
        if (fighter.action_data[0]) {
            fighter.SetFrame(2);
        }
        return;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 5 && EnteredFrame(fighter, 10)) {
        fighter.PlayCommonSound(29);
    }
    if (EnteredSequence(fighter, 6)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void KickAway(Udonge& fighter) {
    fighter.PlayCharacterSound(1);
    fighter.speed.x = -7;
    fighter.speed.y = 6;
    fighter.gravity.y = 0.5f;
}

__forceinline void AirStrike(Udonge& fighter) {
    if (EnteredSequence(fighter, 0)) {
        fighter.speed.x = 0;
        fighter.speed.y = 0;
        fighter.gravity.y = 0.5f;
        fighter.action_data[0] = 0;
        fighter.collision_limit = 99;
        fighter.collision = AttackObject::kNoContact;
    }
    UpdateRushContact(fighter, 15);
    if (fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kFalling);
            return;
        }
    }
    AdvanceOrFall(fighter);
}

__forceinline void ResetContact(Udonge& fighter) {
    if (!fighter.preserve_speed) {
        fighter.Stop();
    }
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
}

// A shot uses a shared bearing. The image objects on either side repeat its
// second pose, even when the first pose was replaced by the image variant.
__forceinline void ImagePair(Udonge& fighter, int x, int y, float* args, bool rear) {
    args[0] = fighter.action_values[2];
    args[1] = 25;
    args[2] = 4;
    if (rear) {
        fighter.Spawn(800, fighter.position.x + (x - fighter.image_spacing) * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
        args[2] = 1;
        fighter.Spawn(800, fighter.position.x + (x - fighter.image_spacing) * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(800, fighter.position.x + (x + fighter.image_spacing) * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
        args[2] = 1;
        fighter.Spawn(800, fighter.position.x + (x + fighter.image_spacing) * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    }
}

__forceinline void FirePair(Udonge& fighter, int x, int y, int image_y, int angle, bool low) {
    if (low) {
        fighter.action_values[2] = RandomRange(9) - 4.0f;
    } else {
        fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
            (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
        if (fighter.action_values[2] < angle - 20) {
            fighter.action_values[2] = static_cast<float>(angle - 20);
        }
        if (fighter.action_values[2] > angle + 20) {
            fighter.action_values[2] = static_cast<float>(angle + 20);
        }
        fighter.action_values[2] += RandomRange(9) - 4.0f;
    }
    float args[] = { fighter.action_values[2], 25, 0 };
    fighter.Spawn(800, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, args, 3);
    args[2] = 1;
    fighter.Spawn(800, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, args, 3);
    if (fighter.image_count >= 1) {
        ImagePair(fighter, x, image_y, args, false);
    }
    if (fighter.image_count == 2) {
        ImagePair(fighter, x, image_y, args, true);
    }
    fighter.GainCardGauge(10);
}

__forceinline void BeginShot(Udonge& fighter) {
    fighter.SpendSpirit(200, 45);
    fighter.collision = AttackObject::kHitContact;
}

__forceinline bool ShotFrame(Udonge& fighter, int start) {
    return !fighter.frame_time && (fighter.frame == start || fighter.frame == start + 3 ||
                                  fighter.frame == start + 6);
}

__forceinline bool ChargedShotFrame(Udonge& fighter) {
    return !fighter.frame_time && (fighter.frame == 1 || fighter.frame == 4 ||
           fighter.frame == 7 || fighter.frame == 10 || fighter.frame == 13);
}

__forceinline void ChargedFlash(Udonge& fighter, int x, int y) {
    fighter.NextSequence();
    fighter.CreateEffect(62, fighter.position.x + fighter.direction * x,
                         fighter.position.y + y, fighter.direction, 1);
}

__forceinline void GroundPairs(Udonge& fighter, int x, int y, int flash_x, int flash_y,
                               int angle, bool low = false) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (fighter.Advance()) {
        fighter.SetAction(low ? Character::kCrouching : Character::kIdle);
        if (!low) {
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(low ? Character::kCrouching : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3) && fighter.charging) {
            ChargedFlash(fighter, flash_x, flash_y);
            return;
        }
        if (ShotFrame(fighter, 3)) {
            if (fighter.frame == 3) {
                BeginShot(fighter);
            }
            FirePair(fighter, x, y, y, angle, low);
        }
    }
    if (fighter.sequence == 1 && ChargedShotFrame(fighter)) {
        if (fighter.frame == 1) {
            BeginShot(fighter);
        }
        FirePair(fighter, x, y, y, angle, low);
    }
}

__forceinline void EmitAirPairs(Udonge& fighter, bool downward) {
    if (!fighter.sequence) {
        const short start = downward ? 4 : 3;
        if (EnteredFrame(fighter, start) && fighter.charging) {
            ChargedFlash(fighter, downward ? 56 : 66, downward ? 100 : 129);
            return;
        }
        if (!fighter.frame_time &&
            (downward ? (fighter.frame == 4 || fighter.frame == 7 || fighter.frame == 10)
                      : (fighter.frame == 3 || fighter.frame == 6 || fighter.frame == 9))) {
            if (fighter.frame == start) {
                BeginShot(fighter);
            }
            FirePair(fighter, downward ? 56 : 67, downward ? 100 : 130,
                     downward ? 100 : 140, downward ? 40 : 0, false);
        }
        if (EnteredFrame(fighter, 12)) {
            fighter.gravity.y = 0.6f;
        }
    }
    if (fighter.sequence == 1) {
        if (ChargedShotFrame(fighter)) {
            if (fighter.frame == 1) {
                BeginShot(fighter);
            }
            FirePair(fighter, downward ? 56 : 67, downward ? 100 : 130,
                     downward ? 100 : 130, downward ? 40 : 0, false);
        }
        if (EnteredFrame(fighter, 15)) {
            fighter.gravity.y = 0.6f;
        }
    }
}

__forceinline void GroundImageRush(Udonge& fighter) {
    fighter.CheckLedge();
    if (EnteredSequence(fighter, 0)) {
        fighter.preserve_speed = false;
        fighter.collision_limit = 1;
        fighter.speed.x = 12;
        fighter.collision = AttackObject::kNoContact;
        fighter.Stop();
        fighter.charging = true;
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = false;
    }
    if (fighter.sequence == 2 && fighter.speed.x > 0) {
        BrakeForward(fighter, 1);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 1)) {
        fighter.speed.x = 12;
        StrikeEffect(fighter, 848, 3);
        fighter.channels.alpha = 0;
        fighter.opacity = 0;
    }
    if (fighter.sequence == 1) {
        if (!fighter.sequence_time) {
            fighter.PlayCommonSound(29);
        }
        if (fighter.sequence_time > 12) {
            fighter.NextSequence();
        }
    }
}

// Projectiles fired by the images use separate poses. All three origins share
// the same aim, but the side fans of the standing shot cover a wider arc.
enum Origin { kCenter, kForwardImage, kRearImage };

__forceinline void LaunchBolt(Udonge& fighter, int x, int y, Origin origin, float* args) {
    if (origin == kCenter) {
        fighter.Spawn(801, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    } else if (origin == kForwardImage) {
        fighter.Spawn(801, fighter.position.x + (x + fighter.image_spacing) * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(801, fighter.position.x + (x - fighter.image_spacing) * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    }
}

__forceinline void SingleBolt(Udonge& fighter, int x, int y, Origin origin, float* args) {
    args[0] = fighter.action_data[2];
    args[1] = 5;
    args[2] = origin == kCenter ? 0 : 8;
    LaunchBolt(fighter, x, y, origin, args);
    args[2] = 4;
    LaunchBolt(fighter, x, y, origin, args);
}

__forceinline void BoltFan(Udonge& fighter, int x, int y, Origin origin, float* args,
                           bool wide, bool downward) {
    if (!wide || origin == kCenter) {
        args[1] = 5;
    }
    args[2] = origin == kCenter ? 7 : downward ? 8 : 9;
    for (float i = 0; i < 5; ++i) {
        args[0] = fighter.action_data[2] + (wide && origin != kCenter ? 50.0f : 40.0f) -
                  i * (wide && origin != kCenter ? 25 : 20);
        LaunchBolt(fighter, x, y, origin, args);
    }
    args[2] = 4;
    LaunchBolt(fighter, x, y, origin, args);
}

__forceinline void ShootBolts(Udonge& fighter, int x, int y, int low, int high,
                              bool charged, bool airborne) {
    fighter.SpendSpirit(200, 60);
    fighter.action_data[2] = -static_cast<short>(Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
    if (fighter.action_data[2] < low) {
        fighter.action_data[2] = static_cast<short>(low);
    }
    if (fighter.action_data[2] > high) {
        fighter.action_data[2] = static_cast<short>(high);
    }
    float args[3];
    if (charged) {
        const bool wide = !airborne && low == -10;
        const bool downward = low == 20;
        BoltFan(fighter, x, y, kCenter, args, wide, downward);
        if (fighter.image_count >= 1) {
            BoltFan(fighter, x, y, kForwardImage, args, wide, downward);
        }
        if (fighter.image_count == 2) {
            BoltFan(fighter, x, y, kRearImage, args, wide, downward);
        }
    } else {
        SingleBolt(fighter, x, y, kCenter, args);
        if (fighter.image_count >= 1) {
            SingleBolt(fighter, x, y, kForwardImage, args);
        }
        if (fighter.image_count == 2) {
            SingleBolt(fighter, x, y, kRearImage, args);
        }
    }
    if (airborne) {
        fighter.PlayCharacterSound(3);
        fighter.speed.x = -6;
        fighter.speed.y = 5;
        fighter.gravity.y = 0.6f;
        fighter.GainCardGauge(50);
    } else {
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(3);
    }
}

__forceinline void LowWave(Udonge& fighter) {
    if (!fighter.sequence && fighter.frame == 3 && !fighter.frame_time) {
        fighter.PlayCharacterSound(7);
        fighter.collision = AttackObject::kHitContact;
        float args[3] = { 0, 0, 0 };
        fighter.Spawn(802, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        if (fighter.image_count >= 1) {
            args[0] = fighter.image_spacing;
            args[2] = 4;
            fighter.Spawn(802, fighter.position.x + fighter.direction * fighter.image_spacing,
                          fighter.position.y, fighter.direction, 1, args, 3);
        }
        if (fighter.image_count == 2) {
            args[0] = -fighter.image_spacing;
            args[2] = 4;
            fighter.Spawn(802, fighter.position.x - fighter.direction * fighter.image_spacing,
                          fighter.position.y, fighter.direction, 1, args, 3);
        }
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
}

__forceinline void EmitAirBolts(Udonge& fighter, bool downward) {
    const int x = downward ? 64 : 62;
    const int y = downward ? 105 : 127;
    const int low = downward ? 20 : -10;
    const int high = downward ? 50 : 10;
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3) && fighter.charging == 1) {
            if (downward) {
                fighter.NextSequence();
            }
            fighter.CreateEffect(62, fighter.position.x - 47 * fighter.direction,
                                 fighter.position.y + 142, fighter.direction, 1);
            if (!downward) {
                fighter.NextSequence();
            }
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            ShootBolts(fighter, x, y, low, high, false, true);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        ShootBolts(fighter, x, y, low, high, true, true);
    }
}

__forceinline void LeapingRush(Udonge& fighter) {
    if ((fighter.sequence > 0 && fighter.sequence < 5) ||
        (!fighter.sequence && fighter.frame > 0)) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(5);
            return;
        }
        if (fighter.collision && fighter.sequence <= 1) {
            fighter.Stop();
            fighter.SetSequence(4);
            return;
        }
    }
    if (!fighter.sequence && !fighter.frame) {
        BrakeForward(fighter, 0.5f);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 24) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 4) {
        fighter.speed.x += 0.2f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetSequence(3);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            fighter.speed.x = 12;
            fighter.speed.y = 6;
            fighter.gravity.y = 0.35f;
            float args[3] = { 0, fighter.speed.x, 9 };
            fighter.Spawn(848, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 3);
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.PlayCommonSound(29);
        }
        if (fighter.frame >= 1 && fighter.frame <= 3) {
            fighter.opacity = 0;
        }
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 3)) {
        fighter.gravity.y = 0.5f;
        fighter.speed.x = -10;
        fighter.speed.y = 7;
    }
}

} // namespace udonge_update
