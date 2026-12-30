#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/aya.h"

#include <cassert>
#include <math.h>

namespace aya_update {

using namespace action_update;

__forceinline void PayForSkill(Aya& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

// Skill 104 fans out from a point ahead of the fighter. The two variants
// reverse the angular step in the air only.
__forceinline bool StartSpiral(Aya& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 4;
    if (air && !fighter.sequence) {
        if (fighter.frame >= 8) {
            fighter.speed.y -= fighter.gravity.y;
        }
        if (fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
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

__forceinline void EmitSpiral(Aya& fighter, bool air, bool alternate) {
    fighter.PlayCharacterSound(14);
    fighter.SpendSpirit(200, 120);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
    int count;
    if (fighter.skill_levels[4] >= 4) {
        count = 4;
    }
    if (fighter.skill_levels[4] <= 3) {
        count = 3;
    }
    if (fighter.skill_levels[4] <= 1) {
        count = 2;
    }
    for (int i = 0; i < count; ++i) {
        const float angle = air && alternate ? 30.0f + 20 * i :
                            (alternate ? i * -20 - 30.0f : i * -20 + 20.0f);
        float args[] = {angle, 25, 0};
        fighter.Spawn(811,
            fighter.position.x + (Cos(-args[0]) * 100 + (air ? 47 : 100)) *
                fighter.direction,
            fighter.position.y + (air ? 121 : 100) + Sin(-args[0]) * 100,
            fighter.direction, 1, args, 3);
    }
}

__forceinline void SpiralWind(Aya& fighter, bool air, bool alternate) {
    if (StartSpiral(fighter, air) && !fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            EmitSpiral(fighter, air, alternate);
        }
        if (air && EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void ScatterRing(Aya& fighter, float* args, int offset) {
    for (float i = 0; i < 10; ++i) {
        args[0] = i * 36 + 30 + RandomRange(10);
        args[1] = 15;
        args[2] = 2;
        if (offset) {
            fighter.Spawn(812, fighter.position.x + offset * fighter.direction,
                          fighter.position.y, fighter.direction, 1 - 2 * (Sin(-args[0]) > 0),
                          args, 3);
        } else {
            fighter.Spawn(812, fighter.position.x, fighter.position.y, fighter.direction,
                          1 - 2 * (Sin(-args[0]) > 0), args, 3);
        }
    }
}

__forceinline void WindColumn(Aya& fighter, bool distant) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 5)) {
        fighter.PlayCharacterSound(16);
        fighter.collision = AttackObject::kHitContact;
        PayForSkill(fighter);
        float args[4] = {0, 0, 0, fighter.skill_levels[8] + (distant ? 5.0f : 3.0f)};
        fighter.Spawn(812, fighter.position.x + (distant ? 650 : 275) * fighter.direction,
                      fighter.position.y, fighter.direction, 1, args, 4);
        ScatterRing(fighter, args, distant ? 650 : 375);
        if (distant) {
            ScatterRing(fighter, args, 0);
        }
    }
}

// A blocked or armored charge bounces Aya back into sequence 2.
__forceinline void WindRush(Aya& fighter, bool air, bool alternate) {
    if ((!air && !fighter.sequence) || (air || alternate ? fighter.sequence == 6 :
        fighter.sequence == 4 || fighter.sequence == 5)) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 1;
    if (fighter.sequence == 1 && (fighter.collision == AttackObject::kBlocked ||
                                 fighter.collision == AttackObject::kArmoredHit)) {
        fighter.NextSequence();
        fighter.speed.x = -8;
        fighter.speed.y = 12.5f;
        return;
    }
    if ((air && alternate && fighter.sequence == 1) ||
        fighter.sequence == 2 || fighter.sequence == 3 ||
        ((air || alternate) && (fighter.sequence == 4 || fighter.sequence == 5))) {
        if ((!air && !alternate) || fighter.sequence == 2 || fighter.sequence == 3) {
            fighter.speed.x += 0.15f;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        }
        if (!air || !alternate || fighter.sequence > 1) {
            fighter.speed.y -= 0.5f;
        }
        if (fighter.IsLanding()) {
            if (air && alternate) {
                fighter.speed.y = 0;
                if (fighter.sequence > 1) {
                    fighter.Stop();
                }
                fighter.SetSequence(6);
            } else {
                fighter.SetSequence(air || alternate ? 6 : 5);
                fighter.Stop();
            }
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if ((!air && !alternate && fighter.sequence == 4) ||
        (air && alternate && fighter.sequence == 6)) {
        BrakeForward(fighter, 1.5f);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4) && fighter.skill_levels[1] >= 1) {
        fighter.NextFrame();
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        const float angle = alternate ? (air ? 45.0f : -45.0f) : 0.0f;
        float args[] = {angle};
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 45,
                      fighter.direction, 1, args, 1);
        if (!air) {
            SkillFlash(fighter, -1);
        }
        fighter.SetVelocity(angle, 25);
        PayForSkill(fighter);
        fighter.PlayCharacterSound(5);
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 20) {
        if (air && !alternate) {
            fighter.collision = AttackObject::kHitContact;
        }
        fighter.SetSequence(4);
        if (air && !alternate) {
            fighter.speed.x *= 0.5f;
        } else if (alternate) {
            fighter.gravity.y = 0.6f;
            fighter.speed.y *= 0.5f;
            fighter.speed.x *= 0.25f;
        }
    }
    if (!air && !alternate && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
    }
}

// Skill 105 carries the next heading in slot 0 and the number of extra
// direction changes in slot 4. Action 529 deliberately preserves both.
__forceinline bool AttackHeld(const Aya& fighter) {
    return fighter.input.buttons[0] > 0 || fighter.input.buttons[1] > 0 ||
           fighter.input.buttons[2] > 0;
}

__forceinline void ReadHeading(Aya& fighter, bool can_descend, bool straight) {
    if (fighter.input.vertical < 0) {
        fighter.action_data[0] = straight ? 2 : 1;
    }
    if (fighter.input.vertical > 0) {
        fighter.action_data[0] = can_descend ? (straight ? -2 : -1) : 0;
    }
    if (fighter.input.vertical == 0) {
        fighter.action_data[0] = 0;
    }
}

__forceinline void Redirect(Aya& fighter, bool can_descend, bool repeat) {
    if (fighter.direction * fighter.input.horizontal > 0) {
        ReadHeading(fighter, can_descend, false);
    }
    if (!fighter.input.horizontal) {
        ReadHeading(fighter, can_descend, true);
    }
    if (fighter.direction * fighter.input.horizontal < 0) {
        fighter.direction = -fighter.direction;
        ReadHeading(fighter, can_descend, false);
    }
    if (repeat) {
        ++fighter.action_data[4];
    }
    fighter.SetAction(529);
}

__forceinline void AdvanceChain(Aya& fighter, bool air, bool alternate) {
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        if (air || alternate) {
            fighter.speed.y -= 0.5f;
            if (fighter.IsLanding()) {
                fighter.SetSequence(5);
                fighter.position.y = fighter.GroundHeight();
                fighter.Stop();
                return;
            }
        } else {
            BrakeForward(fighter, 0.35f);
        }
    }
    if (air && alternate && fighter.sequence == 5 && fighter.speed.x > 0) {
        BrakeForward(fighter, 0.75f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        const float angle = alternate ? (air ? 45.0f : -45.0f) : 0.0f;
        float args[3] = {angle, 0, 0};
        fighter.Spawn(816, fighter.position.x, fighter.position.y + 45,
                      fighter.direction, 1, args, 3);
        SkillFlash(fighter, -1);
        fighter.SetVelocity(angle, 15);
        PayForSkill(fighter);
        fighter.PlayCharacterSound(5);
    }
}

// The three airborne or rising variants can redirect downwards. Action
// 525 has a separate horizontal opening before the shared AdvanceChain.
__forceinline void StartChain(Aya& fighter, bool air, bool alternate) {
    if ((!air && !fighter.sequence) || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 5;
    if (fighter.sequence == 1) {
        if (fighter.collision && fighter.collision != AttackObject::kParried) {
            fighter.NextSequence();
            return;
        }
        if (air && alternate && fighter.IsLanding()) {
            fighter.speed.y = 0;
            fighter.SetSequence(5);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
        if (fighter.sequence_time >= 30) {
            fighter.SetSequence(3);
            fighter.speed.x *= 0.5f;
            fighter.speed.y *= 0.5f;
            return;
        }
        if (fighter.sequence_time >= 20 && AttackHeld(fighter)) {
            Redirect(fighter, true, false);
            return;
        }
    }
    if (fighter.sequence == 2) {
        if (air && alternate && fighter.IsLanding()) {
            fighter.speed.y = 0;
            fighter.SetSequence(5);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
        if (fighter.sequence_time >= 20) {
            fighter.NextSequence();
            fighter.speed.x *= 0.5f;
            fighter.speed.y *= 0.5f;
            return;
        }
        if (fighter.sequence_time >= 0 && AttackHeld(fighter)) {
            Redirect(fighter, true, false);
            return;
        }
    }
    AdvanceChain(fighter, air, alternate);
}

__forceinline bool CanRedirect(const Aya& fighter) {
    return (fighter.action_data[4] == 0 && fighter.skill_levels[5] >= 2) ||
           (fighter.action_data[4] == 1 && fighter.skill_levels[5] >= 4);
}

__forceinline void ChangeHeading(Aya& fighter, float* args, short sequence,
                                 float angle, float height) {
    args[0] = angle;
    args[1] = height;
    args[2] = 0;
    fighter.SetSequence(sequence);
    fighter.SetVelocity(angle, 15);
}

__forceinline void ContinueChain(Aya& fighter) {
    if (fighter.sequence == 16 || fighter.sequence == 19) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 5;
    if (fighter.sequence == 2 || fighter.sequence == 5 || fighter.sequence == 8 ||
        fighter.sequence == 11 || fighter.sequence == 14) {
        if (fighter.sequence_time >= 20) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 10 && CanRedirect(fighter) && AttackHeld(fighter)) {
            Redirect(fighter, true, true);
            return;
        }
    }
    if (fighter.sequence == 3 || fighter.sequence == 6 || fighter.sequence == 9 ||
        fighter.sequence == 12 || fighter.sequence == 15) {
        if (fighter.sequence_time >= 5) {
            if (fighter.IsGrounded()) {
                fighter.SetSequence(16);
            } else {
                fighter.SetSequence(17);
            }
            fighter.speed.x *= 0.5f;
            if (fighter.speed.y > 0) {
                fighter.speed.y *= 0.25f;
            }
            return;
        }
        if (CanRedirect(fighter) && AttackHeld(fighter)) {
            Redirect(fighter, true, true);
            return;
        }
    }
    if (fighter.sequence <= 15 && fighter.IsLanding()) {
        fighter.SetSequence(19);
        fighter.position.y = fighter.GroundHeight();
        fighter.speed.y = 0;
        return;
    }
    if (fighter.sequence == 16) {
        BrakeForward(fighter, 0.5f);
    }
    if (fighter.sequence == 17 || fighter.sequence == 18) {
        fighter.gravity.y = 0.5f;
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(19);
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 19) {
        BrakeForward(fighter, 1);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        // Only Redirect enters this action. Its directional input covers
        // all five headings and InitializeAction preserves the selected one.
        assert(fighter.action_data[0] >= -2 && fighter.action_data[0] <= 2);
        float args[3];
        if (fighter.action_data[0] == 0) {
            ChangeHeading(fighter, args, 1, 0, 80);
        }
        if (fighter.action_data[0] == 1) {
            ChangeHeading(fighter, args, 4, -45, 100);
        }
        if (fighter.action_data[0] == 2) {
            ChangeHeading(fighter, args, 10, -90, 120);
        }
        if (fighter.action_data[0] == -1) {
            ChangeHeading(fighter, args, 7, 45, 100);
        }
        if (fighter.action_data[0] == -2) {
            ChangeHeading(fighter, args, 13, 90, 100);
        }
        // This call uses slot 2 as the Y offset. The height in slot 1 travels
        // with the object for its own update.
        fighter.Spawn(816, fighter.position.x, fighter.position.y + args[2],
                      fighter.direction, 1, args, 3);
        if (fighter.IsGrounded()) {
            SkillFlash(fighter, -1);
        }
        fighter.PlayCharacterSound(5);
    }
    if (EnteredSequence(fighter, 17)) {
        fighter.SetAction(Character::kIdle);
        fighter.Stop();
    }
}

// The gust is sent backwards after Aya passes the target.
__forceinline void ReverseGust(Aya& fighter, bool air, bool alternate) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 9;
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.x -= 3;
        if (fighter.speed.x < 3) {
            fighter.speed.x = 3;
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(4);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        if (alternate) {
            fighter.speed.y *= 0.75f;
        }
        fighter.gravity.y = 0.5f;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3) && fighter.skill_levels[9] >= 2) {
            fighter.NextFrame();
            return;
        }
        if (EnteredFrame(fighter, air ? 6 : 5)) {
            fighter.speed.x = alternate ? 40.0f : 25.0f;
            fighter.speed.y = alternate ? 13.0f : 8.0f;
            SkillFlash(fighter, -1);
        }
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 5)) {
        float args[3] = {alternate ? 45.0f : 15.0f, 30, 0};
        fighter.Spawn(817, fighter.position.x - 130 * fighter.direction,
                      fighter.position.y + 50, -fighter.direction, 1, args, 3);
        PayForSkill(fighter);
        fighter.PlayCharacterSound(19);
    }
}

__forceinline void LaunchFromColumn(Aya& fighter, int forward) {
    if (forward > 0) {
        fighter.SetSequence(2);
        fighter.PlayCharacterSound(7);
    } else {
        fighter.PlayCharacterSound(7);
        fighter.SetSequence(forward < 0 ? 4 : 3);
    }
    fighter.speed.x = forward > 0 ? 12.0f : (forward < 0 ? -12.0f : 0.0f);
    fighter.speed.y = forward ? 12.0f : 16.0f;
    fighter.gravity.y = 0.75f;
    float args[3] = {forward > 0 ? 135.0f : (forward < 0 ? 45.0f : 90.0f), 20, 4};
    fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    args[2] = 5;
    fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    if (fighter.skill_levels[2] >= 4) {
        args[2] = 6;
        args[0] = forward > 0 ? 150.0f : (forward < 0 ? 30.0f : 105.0f);
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        args[0] = forward > 0 ? 120.0f : (forward < 0 ? 60.0f : 75.0f);
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
}

__forceinline void Updraft(Aya& fighter) {
    fighter.skill_index = 2;
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        float args[3] = {0, 0, 0};
        fighter.PlayCharacterSound(6);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time > 60) {
            fighter.SetSequence(5);
            fighter.gravity.y = 0.5f;
            return;
        }
        if (fighter.sequence_time >= 0 && fighter.input.vertical < 0) {
            if (fighter.input.horizontal * fighter.direction > 0) {
                LaunchFromColumn(fighter, 1);
                return;
            }
            if (fighter.input.horizontal * fighter.direction < 0) {
                LaunchFromColumn(fighter, -1);
                return;
            }
            LaunchFromColumn(fighter, 0);
            return;
        }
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
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void GroundWaves(Aya& fighter, float* args) {
    fighter.Spawn(821, fighter.position.x, 0, fighter.direction, 1, args, 3);
    fighter.Spawn(821, fighter.position.x, 0, -fighter.direction, 1, args, 3);
}

__forceinline void PlaceBurst(Aya& fighter, float* args) {
    if (args[0] >= 0 && args[0] <= 180) {
        fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, 1,
                      args, 3);
    } else {
        fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, -1,
                      args, 3);
    }
}

__forceinline void LandingBurst(Aya& fighter, float* args, int interval,
                                float start = 30, int end = 360) {
    for (int angle = 0; angle < end; angle += interval) {
        args[0] = angle + start;
        args[1] = 15;
        args[2] = 1;
        PlaceBurst(fighter, args);
    }
}

__forceinline void Dive(Aya& fighter, bool alternate) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 6;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.PlayCharacterSound(23);
        fighter.ShakeCamera(5);
        float args[3] = {0, 0, alternate ? 5.0f : 0.0f};
        if (alternate) {
            fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, -1,
                          args, 3);
            args[2] = 6;
            fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, -1,
                          args, 3);
        } else {
            if (fighter.skill_levels[6] >= 2) {
                args[2] = 7;
            }
            fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, 1,
                          args, 3);
        }
        LandingBurst(fighter, args, 60);
        if (alternate) {
            args[0] = 0;
            args[1] = 17.5f;
            args[2] = 3;
            GroundWaves(fighter, args);
            if (fighter.skill_levels[6] >= 4) {
                args[1] = 30;
                GroundWaves(fighter, args);
            }
        }
        fighter.SetSequence(2);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        if (alternate) {
            fighter.collision = AttackObject::kHitContact;
        }
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        PayForSkill(fighter);
        fighter.PlayCharacterSound(15);
        fighter.SetVelocity(70, 25);
        float args[3] = {70, 0, 2};
        fighter.Spawn(821, fighter.position.x + 20 * fighter.direction, fighter.position.y,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline void Rebound(Aya& fighter) {
    fighter.speed.x = -6;
    fighter.speed.y = 6;
    fighter.gravity.y = 0.4f;
}

__forceinline bool StartVault(Aya& fighter, bool air, bool alternate) {
    fighter.skill_index = 10;
    if ((!air && !fighter.sequence) || fighter.sequence == 7) {
        fighter.CheckLedge();
    }
    if (fighter.sequence <= 2 && fighter.collision) {
        fighter.NextSequence();
        fighter.Stop();
        return false;
    }
    if (fighter.sequence > 0 && fighter.sequence < 7) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.IsLanding() && fighter.sequence < 7) {
        fighter.SetSequence(7);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return false;
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (fabs(fighter.position.x - fighter.opponent->position.x) <= (alternate ? 300 : 100)) {
            fighter.action_data[0] = 1;
        }
        if (fighter.action_data[0] == 1) {
            fighter.speed.x *= 0.92f;
        }
        if (fighter.direction * fighter.input.horizontal > 0) {
            fighter.speed.x += 0.25f + fighter.skill_levels[10] * 0.1f;
        }
        if (fighter.direction * fighter.input.horizontal < 0) {
            fighter.speed.x -= 0.25f + fighter.skill_levels[10] * 0.1f;
        }
        const float maximum = air || alternate ? 25.0f : 10.0f;
        if (fighter.speed.x > maximum) {
            fighter.speed.x = maximum;
        }
        if (fighter.speed.x < -12) {
            fighter.speed.x = -12;
        }
    }
    return true;
}

__forceinline void FinishVault(Aya& fighter, bool air, bool alternate) {
    if (fighter.sequence == 5 || fighter.sequence == 6) {
        if (fighter.direction * fighter.input.horizontal > 0) {
            fighter.speed.x += 0.25f;
        }
        if (fighter.direction * fighter.input.horizontal < 0) {
            fighter.speed.x -= 0.25f;
        }
        if (fighter.speed.x > 10) {
            fighter.speed.x = 10;
        }
        if (fighter.speed.x < -6) {
            fighter.speed.x = -6;
        }
        if (fighter.skill_levels[10] >= 1 &&
            (fighter.sequence == 6 || (fighter.sequence == 5 && fighter.frame >= 2))) {
            if (fighter.input.buttons[2] > 0 && fighter.skill_levels[10] >= 3) {
                fighter.SetAction(554, 6);
                return;
            }
            if (fighter.input.buttons[1] > 0 && fighter.skill_levels[10] >= 2) {
                fighter.SetAction(554);
                return;
            }
            if (fighter.input.buttons[0] > 0) {
                fighter.SetAction(554, 3);
                return;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        PayForSkill(fighter);
        fighter.PlayCharacterSound(15);
        fighter.speed.x = alternate ? 25.0f : 10.0f;
        fighter.speed.y = air ? 12.5f : 25.0f;
        fighter.gravity.y = air ? 0.75f : (alternate ? 1.0f : 1.25f);
        fighter.Spawn(990, fighter.position.x, fighter.position.y, fighter.direction, 1, 0, 0);
        if (!air) {
            fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction,
                                 fighter.position.y, fighter.direction, -1);
        }
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.speed.x = -6;
        fighter.speed.y = 6;
        fighter.gravity.y = 0.4f;
    }
}

__forceinline void Vault(Aya& fighter, bool air, bool alternate) {
    if (!StartVault(fighter, air, alternate)) {
        return;
    }
    if (fighter.sequence == 4 && fighter.collision == AttackObject::kBlocked &&
        fighter.sequence_time >= 7) {
        fighter.NextSequence();
        Rebound(fighter);
        return;
    }
    FinishVault(fighter, air, alternate);
}

__forceinline void VaultFollowUp(Aya& fighter) {
    if (fighter.sequence == 2 || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (EnteredSequence(fighter, 0)) {
        fighter.Stop();
        fighter.preserve_speed = false;
        fighter.action_data[0] = 0;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.preserve_speed = false;
        fighter.action_data[0] = 0;
    }
    if (EnteredSequence(fighter, 6)) {
        fighter.speed.x *= 0.25f;
        fighter.speed.y *= 0.25f;
        fighter.gravity.y = 0;
    }
    fighter.skill_index = 10;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.ShakeCamera(5);
        float args[3];
        LandingBurst(fighter, args, 60);
        fighter.SetSequence(2);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(5);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence == 6) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(5);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetSequence(4);
        return;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 6)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(15);
        fighter.SetVelocity(70, 25);
        fighter.GainCardGauge(25);
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(15);
        fighter.GainCardGauge(25);
    }
    if (fighter.sequence == 6 && EnteredFrame(fighter, 3)) {
        fighter.action_values[2] = -Atan2(
            fighter.opponent->position.y - fighter.position.y,
            (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
        if (fighter.action_values[2] > 75) {
            fighter.action_values[2] = 75;
        }
        if (fighter.action_values[2] < -30) {
            fighter.action_values[2] = -30;
        }
        float args[3] = {fighter.action_values[2], 15, 0};
        fighter.Spawn(822, fighter.position.x + 47 * fighter.direction,
                      fighter.position.y + 106, fighter.direction, 1, args, 3);
        fighter.SetVelocity(0, 25);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(25);
        fighter.PlayCharacterSound(19);
        fighter.collision = AttackObject::kHitContact;
        fighter.speed.y = 7.5f;
        fighter.speed.x = -7.5f;
        fighter.gravity.y = 0.5f;
    }
}

__forceinline bool LandFlock(Aya& fighter, bool feathers) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
        return false;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (!fighter.IsLanding()) {
        return false;
    }
    if (feathers) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetSequence(1);
    } else {
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.NextSequence();
    }
    return true;
}

// The flock approaches from off screen. Its vertical target is obtained
// from two successive 175-pixel offsets, before the argument is rounded.
__forceinline void CallFlock(Aya& fighter, bool air, bool aimed) {
    if (air) {
        if (LandFlock(fighter, false)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 3;
    if (fighter.action_data[0] == 1) {
        int last = 5;
        if (fighter.skill_levels[3] == 2) {
            last = 7;
        }
        if (fighter.skill_levels[3] == 3) {
            last = 9;
        }
        if (fighter.skill_levels[3] == 4) {
            last = 11;
        }
        if (!(fighter.action_data[1] % 4) && fighter.action_data[1] * 0.25f <= last) {
            float args[3];
            if (aimed) {
                args[0] = fighter.opponent->position.x + (RandomRange(400) - 400.0f) *
                          fighter.direction;
                args[1] = fighter.opponent->position.y + 175.0f + 175.0f;
            } else {
                args[0] = fighter.position.x + RandomRange(400) - 200.0f;
                args[1] = fighter.position.y + 175.0f + 175.0f;
            }
            args[2] = 0;
            fighter.Spawn(825, 1380.0f - (fighter.direction == 1) * 1480,
                          fighter.position.y + 300 + RandomRange(300),
                          fighter.direction, 1, args, 3);
        }
        ++fighter.action_data[1];
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            fighter.PlayCharacterSound(17);
            fighter.action_data[0] = 1;
            fighter.collision = AttackObject::kHitContact;
            PayForSkill(fighter);
        }
        if (air && !fighter.frame_time && fighter.frame == 14) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void ReleaseFlurry(Aya& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    if (fighter.Advance()) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        if (air) {
            fighter.gravity.y = 0.6f;
        }
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float args[3] = {fighter.position.y <= fighter.GroundHeight() ? 0.0f : 1.0f, 0, 0};
        fighter.Spawn(826, fighter.position.x + 0, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(13);
        PayForSkill(fighter);
    }
}

__forceinline void StoreFeathers(Aya& fighter) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        float args[3] = {0, 0, 0};
        fighter.Spawn(827, fighter.position.x + 0, fighter.position.y, fighter.direction, 1,
                      args, 3);
        const int count = fighter.skill_levels[11] + 3;
        for (int i = 0; i < count; ++i) {
            args[0] = -85.0f - RandomRange(10);
            args[1] = 35.0f + RandomRange(10);
            args[2] = 1;
            // VC8 evaluates the vertical scatter before the horizontal scatter.
            fighter.Spawn(827, fighter.position.x + 100 - RandomRange(200),
                          fighter.position.y - RandomRange(20), fighter.direction, 1, args, 3);
        }
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(7);
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
    }
}

__forceinline void ReleaseFeathers(Aya& fighter, bool air) {
    if (air) {
        if (LandFlock(fighter, true)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            float args[3] = {0, 0, 5};
            fighter.Spawn(827, fighter.opponent->position.x, 0, fighter.direction, 1, args, 3);
            for (float i = 0; i < 10; ++i) {
                args[0] = i * 36 + RandomRange(10);
                args[1] = 35.0f + RandomRange(10);
                args[2] = 2;
                fighter.Spawn(827, fighter.position.x, fighter.position.y, fighter.direction, 1,
                              args, 3);
            }
            fighter.collision = AttackObject::kHitContact;
            if (fighter.stored_feathers) {
                fighter.PlayCharacterSound(25);
            }
            PayForSkill(fighter);
        }
        if (air && EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace aya_update
