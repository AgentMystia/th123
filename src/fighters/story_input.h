#pragma once

#include "battle/character.h"
#include "core/random.h"

namespace story {

// These two counters carry the same meaning across the story patterns.
// The final short is reused as a cycle counter or a random roll.
enum { kTimer = 2, kStep = 3 };

__forceinline void BeginDecision(CharacterEx& fighter) {
    --fighter.counters[kTimer];
    fighter.movement_commands = 0;
    fighter.skill_commands = 0;
}

__forceinline void ClearInput(CharacterEx& fighter, bool clear_stick) {
    if (clear_stick) {
        fighter.input.horizontal = 0;
        fighter.input.vertical = 0;
    }
    // Each button has a separate hold count. The original clears them in order.
    fighter.input.buttons[0] = 0;
    fighter.input.buttons[1] = 0;
    fighter.input.buttons[2] = 0;
    fighter.input.buttons[3] = 0;
    fighter.input.buttons[4] = 0;
    fighter.input.buttons[5] = 0;
}

__forceinline void ResetDecision(CharacterEx& fighter) {
    fighter.counters[4] = 0;
    fighter.counters[kStep] = 0;
    fighter.counters[1] = 0;
    fighter.counters[kTimer] = 0;
    fighter.counters[0] = 0;
}

__forceinline void ResetAttack(CharacterEx& fighter) {
    if (fighter.action <= Character::kLastWakeup) {
        fighter.counters[4] = 0;
        fighter.counters[0] = 0;
    }
}

__forceinline void PrepareStoryInput(CharacterEx& fighter, bool clear_on_ko = false) {
    BeginDecision(fighter);
    ClearInput(fighter, true);
    if (fighter.action > Character::kFirstHit - 1 && fighter.action < Character::kFirstGuard) {
        ResetDecision(fighter);
        if (clear_on_ko && fighter.hp <= 0) {
            fighter.flag_868 = false;
        }
    }
    ResetAttack(fighter);
}

__forceinline bool CanStart(const CharacterEx& fighter) {
    return fighter.action == Character::kStoryIdle || fighter.action == Character::kIdle;
}

__forceinline void UseCpu(CharacterEx& fighter) {
    if (fighter.action == Character::kStoryIdle) {
        fighter.SetAction(Character::kIdle);
    }
    fighter.CpuInput();
}

// The attack phases test normal idle first, then check the opponent's HP.
__forceinline bool CanAttack(const CharacterEx& fighter) {
    return (fighter.action == Character::kIdle || fighter.action == Character::kStoryIdle) &&
           fighter.opponent->hp > 0;
}

__forceinline void JumpTowardCenter(CharacterEx& fighter, unsigned int range) {
    fighter.TurnKeepingSpeed();
    // Once past center, bias the jump back toward the other half.
    if (fighter.direction == 1) {
        if (fighter.position.x > 640) {
            fighter.story_jump_speed.x = 2.0f - RandomRange(range);
        } else {
            fighter.story_jump_speed.x = RandomRange(range) - 2.0f;
        }
    } else {
        if (fighter.position.x < 640) {
            fighter.story_jump_speed.x = 2.0f - RandomRange(range);
        } else {
            fighter.story_jump_speed.x = RandomRange(range) - 2.0f;
        }
    }
    fighter.story_jump_speed.y = RandomRange(6) + 10.0f;
    fighter.story_jump_gravity = RandomRange(15) * 0.01f + 0.35f;
    if (fighter.story_jump_speed.x >= 5) {
        fighter.SetAction(702);
    } else if (fighter.story_jump_speed.x <= -5) {
        fighter.SetAction(703);
    } else {
        fighter.SetAction(701);
    }
}

__forceinline void JumpFromIdle(CharacterEx& self, bool backward = false) {
    self.TurnKeepingSpeed();
    if (backward) {
        self.story_jump_speed.x = -static_cast<float>(RandomRange(20));
    } else {
        self.story_jump_speed.x = RandomRange(20);
    }
    self.story_jump_speed.y = RandomRange(4) + 10.0f;
    self.story_jump_gravity = 0.5f;
    self.SetAction(701);
    self.counters[kStep] = 2;
}

} // namespace story
