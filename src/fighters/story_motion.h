#pragma once

#include "fighters/action_update.h"
#include "fighters/story_input.h"

namespace story {

__forceinline void Dash(CharacterEx& fighter, bool check_ledge = true) {
    if (check_ledge) {
        fighter.CheckLedge();
    }
    if (fighter.speed.x > 12) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 12) {
            fighter.speed.x = 12;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (fighter.sequence == 0 && action_update::EnteredFrame(fighter, 3)) {
        fighter.speed.x = 15;
        action_update::DashBurst(fighter, 80, 80);
    }
    if (fighter.sequence == 1) {
        action_update::DashDust(fighter, false);
        if (fighter.sequence_time > 30) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        action_update::BrakeForward(fighter, 0.5f);
    }
}

__forceinline void Backstep(CharacterEx& fighter, bool anticipate_landing,
                            bool check_ledge = true) {
    if (check_ledge && (!fighter.sequence || fighter.sequence == 2)) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 2) {
        fighter.speed.x += 2;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.IsGrounded()) {
        action_update::DashDust(fighter, true);
        fighter.speed.y -= 0.5f;
        // Marisa looks one tick ahead. Sanae waits for the normal landing test.
        const bool landed = anticipate_landing
            ? fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0
            : fighter.IsLanding();
        if (landed) {
            fighter.speed.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(2);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (action_update::EnteredSequence(fighter, 1)) {
        fighter.speed.x = -14;
        fighter.speed.y = 4;
        action_update::BackDashBurst(fighter, 80);
    }
}

__forceinline void BeginArmoredCard(CharacterEx& fighter, int background) {
    fighter.story_card_captured = true;
    fighter.ShowStoryCard(-1);
    fighter.SetSpellBackground(background, -1);
    fighter.accumulated_damage = 0;
    fighter.RestoreHealth();
    fighter.flag_868 = true;
    fighter.counters[4] = 0;
    fighter.counters[kStep] = 1;
    fighter.counters[1] = 0;
    fighter.counters[kTimer] = 0;
    fighter.counters[0] = 0;
    fighter.PlayCommonSound(23);
    fighter.story_armor_state = 1;
    fighter.story_armor_icon = 1;
    float parameters[] = {0, 0, 0};
    fighter.Spawn(1201, 180, 130, 1, 2, parameters, 3);
    parameters[2] = 1;
    fighter.Spawn(1202, fighter.position.x, fighter.position.y + 100,
                  fighter.direction, -1, parameters, 3);
}

__forceinline bool LandedDuringEntrance(CharacterEx& fighter) {
    if (fighter.sequence) {
        return false;
    }
    fighter.speed.y -= 0.3f;
    return fighter.IsLanding();
}

} // namespace story
