#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/youmu.h"

// Skill sequences for actions 500-573.
namespace youmu_update {

using namespace action_update;

__forceinline void PayForSkill(Youmu& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void Reflector(Youmu& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 3)) {
        float parameters[] = {0, 0, 0};
        if (fighter.skill_levels[0] >= 1) {
            parameters[2] = 1;
        }
        if (fighter.skill_levels[0] >= 3) {
            parameters[2] = 2;
        }
        if (fighter.skill_levels[0] >= 4) {
            parameters[2] = 3;
        }
        fighter.Spawn(810, fighter.position.x + 30 * fighter.direction, fighter.position.y + 150,
                      fighter.direction, 1, parameters, 3);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(3);
        SkillFlash(fighter, -1);
        PayForSkill(fighter);
    }
}

__forceinline void Wave(Youmu& fighter, float speed, bool airborne) {
    fighter.skill_index = 4;
    AdvanceOrIdle(fighter);
    if (airborne && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!airborne || fighter.sequence == 0) {
        if (EnteredFrame(fighter, airborne ? 7 : 6)) {
            float parameters[] = {speed, 0, 0, airborne ? 15.0f : 120.0f};
            if (fighter.skill_levels[4] >= 2) {
                parameters[2] = 3;
            }
            fighter.Spawn(815, fighter.position.x + 80 * fighter.direction, fighter.position.y - 25,
                          fighter.direction, 1, parameters, 4);
            fighter.collision = AttackObject::kHitContact;
            fighter.PlayCharacterSound(7);
            if (!airborne) {
                SkillFlash(fighter, 1);
            }
            PayForSkill(fighter);
        }
        if (airborne && EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void SpreadShot(Youmu& fighter, float first, float step, float count) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    if (fighter.sequence == 0 && EnteredFrame(fighter, 6)) {
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(8);
        for (float i = 0; i < count; ++i) {
            float parameters[] = {first - step * i, 20, 0};
            if (fighter.skill_levels[8] >= 3) {
                parameters[2] = 1;
            }
            fighter.Spawn(820,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, parameters, 3);
        }
    }
    AdvanceOrIdle(fighter);
}

__forceinline void RisingArc(Youmu& fighter, float pattern) {
    float parameters[] = {0, 0, pattern};
    fighter.Spawn(811, fighter.position.x, fighter.position.y, fighter.direction, 1,
                  parameters, 3);
}

__forceinline void PrepareRise(Youmu& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 1;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
}

__forceinline bool LandRise(Youmu& fighter) {
    BrakeForward(fighter, 0.4f);
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetSequence(3);
        return true;
    }
    return false;
}

// Both versions grab at the same point, then release on opposite sides.
// On a knockout the reaction reads the knockback fields during SetAction.
__forceinline void ReleaseOpponent(Youmu& fighter, bool behind) {
    if (fighter.opponent->hp <= 0) {
        if (behind) {
            fighter.opponent->position.x = fighter.position.x - 25 * fighter.direction;
        } else {
            fighter.opponent->position.x = fighter.position.x + 45 * fighter.direction;
        }
        fighter.opponent->knockback.x = -10;
        fighter.opponent->knockback.y = 7.5f;
        fighter.opponent->SetAction(71);
        fighter.opponent->direction = behind ? fighter.direction : -fighter.direction;
    } else {
        fighter.opponent->SetAction(53);
        if (behind) {
            fighter.opponent->position.x = fighter.position.x - 25 * fighter.direction;
        } else {
            fighter.opponent->position.x = fighter.position.x + 45 * fighter.direction;
        }
    }
}

__forceinline void ThrowOpponent(Youmu& fighter, bool behind) {
    if (fighter.sequence == 0 ||
        (!behind && (fighter.sequence == 2 || fighter.sequence == 3 || fighter.sequence == 4)) ||
        (fighter.sequence == 1 && fighter.frame >= 6)) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 5;
    if (!fighter.input.buttons[behind ? 2 : 1]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0 || fighter.sequence == 2 ||
        fighter.sequence == 3 || fighter.sequence == 4) {
        if (EnteredFrame(fighter, 2)) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(25);
            if (!fighter.opponent->IsGrounded()) {
                fighter.collision_limit = 0;
            }
        }
        if (fighter.collision == AttackObject::kHitContact ||
            fighter.collision == AttackObject::kArmoredHit) {
            fighter.NextSequence();
            fighter.opponent->SetAction(100);
            fighter.opponent->Stop();
            fighter.opponent->direction = -fighter.direction;
            fighter.opponent->position.x = fighter.position.x + 95 * fighter.direction;
            fighter.opponent->position.y = fighter.position.y;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 1)) {
            fighter.opponent->SetAction(102);
            fighter.opponent->position.x = fighter.position.x + 55 * fighter.direction;
        }
        if (EnteredFrame(fighter, 2)) {
            fighter.opponent->position.x = fighter.position.x + 25 * fighter.direction;
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.opponent->position.x = fighter.position.x + 20 * fighter.direction;
        }
        if (EnteredFrame(fighter, 4)) {
            if (behind) {
                fighter.opponent->position.x = fighter.position.x - 5 * fighter.direction;
                fighter.opponent->direction = fighter.direction;
            } else {
                fighter.opponent->SetAction(100);
                fighter.opponent->position.x = fighter.position.x + 25 * fighter.direction;
            }
        }
        if (EnteredFrame(fighter, 5)) {
            ReleaseOpponent(fighter, behind);
        }
        if (EnteredFrame(fighter, 7)) {
            if (behind) {
                fighter.TurnKeepingSpeed();
            }
            if (fighter.charging) {
                if (!behind) {
                    fighter.TurnKeepingSpeed();
                }
                fighter.SetAction(529);
            }
        }
    }
}

// Higher skill levels shorten the wait for the next input. The first
// adjustment can change the frame used by the second check.
__forceinline void ShortenRecovery(Youmu& fighter, short start, int skip_two, int skip_one) {
    if (EnteredFrame(fighter, start) && fighter.skill_levels[2] >= skip_two) {
        fighter.SetFrame(start + 2);
    }
    if (EnteredFrame(fighter, start + 1) && fighter.skill_levels[2] >= skip_one) {
        fighter.NextFrame();
    }
}

__forceinline void SpawnChainArc(Youmu& fighter, float stage) {
    float parameters[] = {0, 0, stage};
    fighter.Spawn(812, fighter.position.x, fighter.position.y, fighter.direction, 1,
                  parameters, 3);
}

__forceinline void BrakeChain(Youmu& fighter, short start, float step) {
    if (fighter.frame >= start) {
        fighter.speed.x -= step;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
}

__forceinline void FinishChain(Youmu& fighter, float speed) {
    fighter.speed.x = speed;
    SkillFlash(fighter, -1);
    fighter.GainCardGauge(25);
    fighter.PlayCharacterSound(5);
}

__forceinline bool AirChain(Youmu& fighter, short start, float x, float y, float gravity) {
    if (start == 2 ? fighter.sequence < 4 :
        (fighter.sequence == 6 || fighter.sequence == 7)) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.IsLanding()) {
        fighter.SetSequence(start + 2);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    if (fighter.sequence == start) {
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = x;
            fighter.speed.y = y;
            fighter.gravity.y = gravity;
            SkillFlash(fighter, -1);
        }
        if (EnteredFrame(fighter, 7)) {
            fighter.PlayCharacterSound(6);
            fighter.GainCardGauge(25);
            SpawnChainArc(fighter, 2);
        }
    }
    return false;
}

__forceinline void SlashChain(Youmu& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 1 ||
        (fighter.sequence == 2 && fighter.frame <= 2) || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    if (EnteredSequence(fighter, 10)) {
        fighter.speed.x = -30;
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        ShortenRecovery(fighter, 8, 3, 1);
    }
    if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame) {
        if (fighter.sequence == 1) {
            fighter.SetAction(Character::kIdle);
            return;
        }
    } else if (fighter.sequence == 1) {
        ShortenRecovery(fighter, 7, 3, 1);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 4) {
        ShortenRecovery(fighter, 1, 3, 1);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 8) {
        ShortenRecovery(fighter, 2, 4, 3);
    }
    if (EnteredSequence(fighter, 9)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 10)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 11)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 12)) {
        fighter.SetAction(Character::kIdle);
        return;
    }

    if (fighter.sequence == 0) {
        BrakeChain(fighter, 6, 0.5f);
        if (EnteredFrame(fighter, 4)) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(25);
            SpawnChainArc(fighter, 0);
            fighter.speed.x = 12.5f;
            if (fighter.action == 541) {
                fighter.speed.x = 17.5f;
            }
            fighter.CreateEffect(128, fighter.position.x + 100 * fighter.direction,
                                 fighter.position.y, fighter.direction, -1);
            fighter.PlayCharacterSound(5);
        }
    }
    if (fighter.sequence == 1) {
        BrakeChain(fighter, 3, 1);
        if (EnteredFrame(fighter, 3)) {
            SpawnChainArc(fighter, 1);
            FinishChain(fighter, 12.5f);
        }
    }
    if ((fighter.sequence == 2 || fighter.sequence == 3 || fighter.sequence == 4) &&
        AirChain(fighter, 2, 12.5f, 10, 0.75f)) {
        return;
    }
    if ((fighter.sequence == 6 || fighter.sequence == 7 || fighter.sequence == 8) &&
        AirChain(fighter, 6, 5, 21, 1.5f)) {
        return;
    }
    if (fighter.sequence == 10) {
        if (fighter.frame >= 4) {
            BrakeForward(fighter, 1.5f);
        } else {
            fighter.speed.x += 3;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        }
        if (EnteredFrame(fighter, 4)) {
            FinishChain(fighter, 27.5f);
        }
    }
    if (fighter.sequence == 11) {
        BrakeChain(fighter, 3, 1);
        if (EnteredFrame(fighter, 3)) {
            FinishChain(fighter, 17.5f);
        }
    }
    if (fighter.sequence == 12) {
        BrakeChain(fighter, 3, 1);
        if (EnteredFrame(fighter, 3)) {
            FinishChain(fighter, 12.5f);
        }
    }
}

__forceinline void LungingSlash(Youmu& fighter, float speed, float brake) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (fighter.frame > 7) {
            BrakeForward(fighter, brake);
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
        if (EnteredFrame(fighter, 5)) {
            PayForSkill(fighter);
            fighter.speed.x = speed;
            SkillFlash(fighter, -1);
            fighter.PlayCharacterSound(9);
            float parameters[] = {0, 0, 0, 1};
            fighter.Spawn(817, fighter.position.x, fighter.position.y, fighter.direction, 1,
                          parameters, 4);
        }
        if (EnteredFrame(fighter, 7)) {
            fighter.speed.x *= brake;
        }
        if (fighter.collision != AttackObject::kNoContact) {
            fighter.NextSequence();
            return;
        }
    } else {
        if (EnteredFrame(fighter, 1)) {
            fighter.speed.x *= brake;
        }
        if (fighter.frame > 1) {
            BrakeForward(fighter, 0.5f);
        }
    }
}

// The ten landing fragments go in front of or behind the sprite according
// to their vertical travel. Each fragment consumes two random values.
__forceinline void ScatterFragments(Youmu& fighter) {
    for (float i = 0; i < 10; ++i) {
        float parameters[] = {RandomRange(20) + i * 36, RandomRange(20) * 0.1f + 10, 0};
        char layer = 1 - 2 * (Sin(-parameters[0]) > 0);
        fighter.Spawn(822, fighter.position.x, fighter.position.y, fighter.direction,
                      layer, parameters, 3);
    }
}

__forceinline void SpawnDiveArc(Youmu& fighter, bool airborne) {
    if (!airborne && fighter.skill_levels[10] >= 3) {
        fighter.NextSequence();
        float parameters[] = {0, 0, 2};
        fighter.Spawn(822, fighter.position.x, fighter.position.y, fighter.direction,
                      1, parameters, 3);
    } else {
        float parameters[] = {0, 0, 1};
        fighter.Spawn(822, fighter.position.x, fighter.position.y, fighter.direction,
                      1, parameters, 3);
    }
}

__forceinline void Dive(Youmu& fighter, bool airborne, bool strong) {
    if ((!airborne && fighter.sequence == 0) || fighter.sequence == (airborne ? 5 : 6)) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 10;
    if (!fighter.input.buttons[strong ? 2 : 1]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= (strong ? 12 : 6)) {
        fighter.NextSequence();
        fighter.speed.x *= 0.25f;
        fighter.speed.y *= 0.25f;
    }
    if (fighter.sequence == 2) {
        fighter.speed.x *= 0.95f;
        fighter.speed.y *= 0.95f;
    }
    if (fighter.sequence == 3 || fighter.sequence == 4 ||
        (airborne && (fighter.sequence == 7 || fighter.sequence == 8)) ||
        (!airborne && (fighter.sequence == 5 || fighter.sequence == 9 || fighter.sequence == 10))) {
        fighter.speed.y -= 0.5f;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(airborne ? 5 : 6);
            ScatterFragments(fighter);
            return;
        }
    }

    AdvanceOrIdle(fighter);
    if (strong && EnteredSequence(fighter, 4)) {
        SpawnDiveArc(fighter, airborne);
    }
    if (EnteredSequence(fighter, airborne ? 6 : 7)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (strong && EnteredSequence(fighter, airborne ? 8 : 9)) {
        SpawnDiveArc(fighter, airborne);
    }
    if (EnteredSequence(fighter, 1)) {
        PayForSkill(fighter);
        fighter.PlayCharacterSound(5);
        if (!airborne) {
            fighter.CreateEffect(128, fighter.position.x + 100 * fighter.direction,
                                 fighter.position.y, fighter.direction, -1);
        }
        fighter.speed.x = 25;
        fighter.speed.y = 25;
    }
    if (EnteredSequence(fighter, 3)) {
        if (fighter.charging) {
            fighter.CreateEffect(62,
                fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
            fighter.SetSequence(airborne ? 6 : 7);
            fighter.speed.x = 0;
            fighter.speed.y = 0;
        } else {
            fighter.speed.x = 0;
            fighter.speed.y = strong ? -40.0f : -30.0f;
            fighter.PlayCharacterSound(9);
        }
    }
    if (!strong && EnteredSequence(fighter, 4)) {
        SpawnDiveArc(fighter, airborne);
    }
    if (EnteredSequence(fighter, airborne ? 7 : 8)) {
        fighter.speed.x = 0;
        fighter.speed.y = (airborne && strong) ? -30.0f : -40.0f;
        fighter.PlayCharacterSound(9);
    }
    if (!strong && EnteredSequence(fighter, airborne ? 8 : 9)) {
        SpawnDiveArc(fighter, airborne);
    }
}

__forceinline void IssueSkill(Youmu& fighter, short command) {
    fighter.companion_busy = true;
    fighter.companion_command = command;
    fighter.SpendSpirit(200, 120);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
}

__forceinline void GroundCompanionSkill(Youmu& fighter, short command, bool early) {
    fighter.CheckLedge();
    if (fighter.sequence == (early ? 1 : 2) && fighter.sequence_time >= (early ? 15 : 24)) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (early) {
        if (fighter.sequence == 0 && EnteredFrame(fighter, 5)) {
            IssueSkill(fighter, command);
        }
    } else if (EnteredSequence(fighter, 1)) {
        IssueSkill(fighter, command);
    }
}

__forceinline void AirCompanionSkill(Youmu& fighter, short command) {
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
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        IssueSkill(fighter, command);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.gravity.y = 0.5f;
    }
}

} // namespace youmu_update
