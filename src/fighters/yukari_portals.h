#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/yukari.h"
#include "fighters/yukari_skills.h"

#include <cassert>
#include <math.h>

namespace yukari_update {

using namespace action_update;

__forceinline void ShrinkIntoGap(Yukari& fighter) {
    fighter.center.x = 0;
    fighter.center.y = 100;
    fighter.scale.x *= 0.8f;
}

__forceinline void EnterGap(Yukari& fighter, bool dive) {
    if (EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(15);
        float gap[3];
        gap[0] = 0;
        gap[1] = 0;
        gap[2] = 0;
        fighter.Spawn(825, fighter.position.x, fighter.position.y + 100, fighter.direction, -1, gap,
                      3);
    }
    if (EnteredFrame(fighter, 5)) {
        PayForSkill(fighter);
    }
    if (EnteredFrame(fighter, 7)) {
        if (dive) {
            if (fighter.direction * fighter.input.horizontal > 0) {
                fighter.action_values[1] = 1;
            } else if (fighter.direction * fighter.input.horizontal < 0) {
                fighter.action_values[1] = -1;
            }
            fighter.position.y = fighter.GroundHeight() + 600;
        } else {
            if (fighter.direction * fighter.input.horizontal > 0) {
                fighter.position.x += 450 * fighter.direction;
            }
            if (fighter.direction * fighter.input.horizontal < 0) {
                fighter.position.x -= 300 * fighter.direction;
            }
            if (!fighter.input.horizontal) {
                fighter.position.x += 250 * fighter.direction;
            }
            if (fighter.position.x > 980 && fighter.direction == 1) {
                fighter.position.x = 980;
            }
            if (fighter.position.x < 200 && fighter.direction == -1) {
                fighter.position.x = 200;
            }
            fighter.position.y = fighter.GroundHeight();
        }
    }
}

__forceinline void ExitGap(Yukari& fighter, bool dive) {
    if (EnteredSequence(fighter, 1)) {
        if (!fighter.action_data[0]) {
            fighter.PlayCharacterSound(16);
            float gap[3];
            gap[0] = 0;
            gap[1] = 0;
            gap[2] = dive ? 2.0f : 1.0f;
            if (dive) {
                fighter.Spawn(825, fighter.position.x, fighter.position.y, fighter.direction, -1,
                              gap, 3);
            } else {
                fighter.Spawn(825, fighter.position.x + 70 * fighter.direction,
                              fighter.position.y + 100, fighter.direction, -1, gap, 3);
            }
            fighter.sequence_time = 0;
            fighter.scale.x = 1;
            if (dive) {
                fighter.speed.x = 0;
                fighter.speed.y = -25;
                fighter.speed.x = fighter.action_values[1] * 25;
            } else {
                fighter.speed.x = 20;
            }
            fighter.strike_immunity = 6;
            fighter.projectile_immunity = 6;
        }
        ++fighter.action_data[0];
    }
}

__forceinline void GapRush(Yukari& fighter) {
    if (fighter.sequence > 0) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 3;
    if (fighter.sequence == 0) {
        if (fighter.frame >= 5) {
            ShrinkIntoGap(fighter);
        }
    } else {
        BrakeForward(fighter, 0.3f);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 36) {
        fighter.NextSequence();
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        EnterGap(fighter, false);
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 3) && fighter.action_data[0] == 1) {
        fighter.collision_limit = 1;
        ++fighter.action_data[0];
    }
    ExitGap(fighter, false);
}

__forceinline void GapDive(Yukari& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 3;
    if (fighter.sequence == 0 && fighter.frame >= 5) {
        ShrinkIntoGap(fighter);
    }
    if (fighter.sequence == 1) {
        fighter.center.x = 0;
        fighter.center.y = 100;
        fighter.rotation.z -= 35;
        if (fighter.IsLanding()) {
            fighter.rotation.z = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            fighter.NextSequence();
        }
    }
    if (fighter.sequence == 2 && fighter.speed.x != 0) {
        fighter.speed.x *= 0.8f;
        if (fabs(fighter.speed.x) < 0.01f) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        EnterGap(fighter, true);
    }
    if (fighter.sequence == 1 && fighter.sequence_time == 6) {
        fighter.collision_limit = 1;
        ++fighter.action_data[0];
    }
    ExitGap(fighter, true);
    if (fighter.sequence == 2) {
        if (fighter.skill_levels[3] >= 1 && fighter.frame_time >= 11) {
            fighter.NextFrame();
            return;
        }
        if (fighter.skill_levels[3] >= 2 && fighter.frame_time >= 9) {
            fighter.NextFrame();
            return;
        }
        if (fighter.skill_levels[3] >= 4 && fighter.frame_time >= 7) {
            fighter.NextFrame();
        }
    }
}

__forceinline void RenewSpinContact(Yukari& fighter) {
    if (fighter.collision != AttackObject::kNoContact &&
            ++fighter.action_data[0] >= 6) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
}

__forceinline void PortalRims(Yukari& fighter, float* portal, int object = 826,
                              bool opened = false) {
    if (!opened) {
        portal[0] = 0;
    }
    portal[1] = 0.5f;
    portal[2] = 4;
    fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction, -1, portal, 3);
    portal[2] = 4;
    portal[1] = 0.25f;
    fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction, -1, portal, 3);
}

__forceinline void PortalRise(Yukari& fighter, float* portal) {
    portal[0] = 0;
    portal[1] = 0.5f;
    portal[2] = 0;
    fighter.Spawn(826, fighter.position.x, fighter.position.y + 130, fighter.direction, 1, portal,
                  3);
}

__forceinline void OpenPortal(Yukari& fighter) {
    if (EnteredFrame(fighter, 1)) {
        fighter.center.x = 0;
        fighter.center.y = 135;
        float portal[3];
        portal[0] = 0;
        portal[1] = 0;
        portal[2] = 6;
        fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction, -1, portal,
                      3);
        PortalRims(fighter, portal, 826, true);
        fighter.PlayCharacterSound(1);
        PayForSkill(fighter);
    }
    if (EnteredFrame(fighter, 5)) {
        float portal[3];
        portal[0] = 0;
        portal[1] = 0;
        portal[2] = 5;
        fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction, 1, portal, 3);
        fighter.PlayCharacterSound(5);
    }
}

__forceinline int PortalWait(Yukari& fighter, SkillButton button) {
    int wait = button == kSkillB ? 15 : 20;
    if (fighter.skill_levels[7] >= 2) {
        wait = button == kSkillB ? 12 : 16;
    }
    if (fighter.skill_levels[7] >= 3) {
        wait = button == kSkillB ? 8 : 12;
    }
    if (fighter.skill_levels[7] >= 4) {
        wait = button == kSkillB ? 2 : 5;
    }
    return wait;
}

__forceinline bool MoveUnderground(Yukari& fighter) {
    if (fighter.frame_time < 75) {
        if (fighter.direction * fighter.input.horizontal > 0) {
            fighter.speed.x = 6;
        }
        if (fighter.direction * fighter.input.horizontal < 0) {
            fighter.speed.x = -6;
        }
        if (!fighter.input.horizontal) {
            fighter.speed.x = 0;
        }
        int wait = PortalWait(fighter, kSkillB);
        if (fighter.frame_time >= wait && !fighter.charging) {
            fighter.frame_time = 75;
        }
    }
    if (fighter.frame_time == 75) {
        fighter.speed.x = 0;
    }
    if (fighter.frame_time == 85) {
        float portal[3];
        PortalRims(fighter, portal);
        PortalRise(fighter, portal);
        fighter.PlayCharacterSound(1);
        fighter.NextFrame();
        return true;
    }
    return false;
}

__forceinline void PortalSkill(Yukari& fighter, SkillButton button) {
    fighter.skill_index = 7;
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (fighter.direction * fighter.speed.x > 0 && fighter.position.x > 1240) {
        fighter.position.x = 1240;
    }
    if (fighter.direction * fighter.speed.x < 0 && fighter.position.x < 40) {
        fighter.position.x = 40;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        OpenPortal(fighter);
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 0)) {
            fighter.SetMask(992);
            fighter.mask->position.y = fighter.owner->position.y;
            fighter.mask->scale.y = fighter.mask->scale.x = 2;
            fighter.mask->direction = fighter.direction;
            fighter.clamp_vertical = false;
            fighter.clamp_horizontal = false;
            fighter.position.y -= 250;
        }
        if (button == kSkillC && EnteredFrame(fighter, 1)) {
            fighter.position.x = fighter.opponent->position.x;
            fighter.position.y = fighter.opponent->GroundHeight() - 290;
            float portal[3];
            portal[0] = 0;
            portal[1] = 0;
            portal[2] = 6;
            fighter.Spawn(826, fighter.position.x, fighter.GroundHeight(), fighter.direction, -1,
                          portal, 3);
        }
        fighter.mask->position.x = fighter.position.x;
        if (button == kSkillB) {
            if (fighter.frame == 0 && MoveUnderground(fighter)) {
                return;
            }
            if (fighter.frame == 1) {
                fighter.rotation.z -= 40;
                fighter.position.y += 20;
                if (fighter.position.y > -115) {
                    fighter.position.y = -115;
                }
                RenewSpinContact(fighter);
            }
        } else if (fighter.frame == 1) {
            int wait = PortalWait(fighter, kSkillC);
            if (fighter.frame_time >= wait) {
                fighter.NextSequence();
            }
        }
    }
    if (EnteredSequence(fighter, 2)) {
        if (button == kSkillC) {
            float portal[3];
            PortalRise(fighter, portal);
            fighter.gravity.y = 0.85f;
            fighter.speed.y = 35;
            fighter.speed.x = 0;
        } else {
            fighter.gravity.y = 1.25f;
            fighter.speed.y = 25;
        }
        fighter.collision_limit = 1;
        fighter.collision = AttackObject::kNoContact;
    }
    if (fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (button == kSkillC && fighter.position.y > fighter.GroundHeight()) {
            fighter.clamp_vertical = true;
            fighter.clamp_horizontal = true;
        }
        if (fighter.speed.y < 0) {
            fighter.ClearMask();
            if (button == kSkillC && fighter.frame == 0) {
                fighter.NextFrame();
            }
        }
        SpinSound(fighter);
        if (fighter.collision != AttackObject::kNoContact &&
            ++fighter.action_data[0] >= 6) {
            if (button == kSkillC) {
                fighter.collision_limit = 1;
            }
            fighter.collision = AttackObject::kNoContact;
            fighter.action_data[0] = 0;
        }
        if (fighter.IsLanding()) {
            if (button == kSkillB) {
                fighter.clamp_vertical = true;
                fighter.clamp_horizontal = true;
            }
            fighter.Reset();
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.NextSequence();
        }
    }
}

// Input handling enforces the limit of three saved locations before
// this action starts. Returning consumes the most recent one.
__forceinline void SaveLocation(Yukari& fighter) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(25);
    assert(fighter.skill_111_count >= 0 && fighter.skill_111_count < 3);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (fighter.skill_111_count < 0 || fighter.skill_111_count >= 3) {
        return;
    }
#endif
    fighter.saved_x[fighter.skill_111_count] = fighter.position.x;
    fighter.saved_y[fighter.skill_111_count] = fighter.position.y;
    ++fighter.skill_111_count;
    if (fighter.skill_111_count > 3) {
        fighter.skill_111_count = 3;
    }
    float marker[4];
    marker[0] = 0;
    marker[1] = 0;
    marker[2] = 0;
    marker[3] = static_cast<float>(fighter.skill_111_count);
    fighter.Spawn(827, fighter.position.x, fighter.position.y + 228, fighter.direction, -1, marker,
                  4);
    fighter.PlayCharacterSound(13);
}

__forceinline void ReturnToLocation(Yukari& fighter) {
    fighter.skill_index = 11;
    if (fighter.Advance()) {
        if (fighter.IsGrounded()) {
            fighter.SetAction(Character::kIdle);
        } else {
            fighter.TurnKeepingSpeed();
            fighter.SetAction(Character::kFalling);
            fighter.gravity.y = 0.5f;
        }
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 2)) {
        PayForSkill(fighter);
        fighter.PlayCharacterSound(15);
        float marker[3];
        marker[0] = 0;
        marker[1] = 0;
        marker[2] = 3;
        fighter.Spawn(827, fighter.position.x, fighter.position.y, fighter.direction, -1, marker,
                      3);
    }
    if (EnteredSequence(fighter, 1)) {
        --fighter.skill_111_count;
        if (fighter.skill_111_count < 0) {
            fighter.skill_111_count = 0;
        }
        fighter.position.x = fighter.saved_x[fighter.skill_111_count];
        fighter.position.y = fighter.saved_y[fighter.skill_111_count];
        fighter.PlayCharacterSound(16);
    }
}

__forceinline void SaveAirLocation(Yukari& fighter) {
    fighter.skill_index = 11;
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(1);
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredFrame(fighter, 7)) {
        SaveLocation(fighter);
    }
    if (EnteredFrame(fighter, 12)) {
        fighter.gravity.y = 0.5f;
    }
}

} // namespace yukari_update
