#include "battle/character.h"

unsigned int AttackObject::FrameFlags(unsigned int mask) {
    return attack_frame->frame_flags & mask;
}

void Character::Stop() {
    speed.x = 0;
    speed.y = 0;
    gravity.x = 0;
    gravity.y = 0;
}

void Character::RestoreHealth() {
    hp = max_hp;
}

bool Character::FaceOpponent() {
    char old = direction;
    if (position.x < opponent->position.x) {
        direction = 1;
        return old != 1;
    }
    if (position.x > opponent->position.x) {
        direction = -1;
        return old != -1;
    }
    return false;
}

bool Character::IsBasicAction() {
    return action < kFirstHit;
}

bool Character::IsHit() {
    return action >= kFirstHit && action < kFirstGuard;
}

bool Character::IsGuarding() {
    return action >= kFirstGuard && action < kGuardEnd;
}

bool Character::IsWakingUp() {
    return action >= kFirstWakeup && action < kFirstAttack;
}

bool Character::IsDown() {
    return action >= kFirstDown && action <= kLastDown;
}

void Character::AddCardGauge(short amount) {
    if (control_mode != kStoryOpponent && cards < max_cards) {
        card_gauge = card_gauge + amount < kCardCost ? card_gauge + amount : kCardCost;
    }
}

// Locked skills have a negative base level and stay inactive even under the bonus.
void Character::UpdateSkills() {
    if (max_skills) {
        for (int i = 0; i < kSkillCount; ++i) {
            if (base_skill_levels[i] < 0) {
                skill_levels[i] = 0;
            } else {
                skill_levels[i] = kMaxSkillLevel;
            }
        }
    } else {
        for (int i = 0; i < kSkillCount; ++i) {
            if (base_skill_levels[i] < 0) {
                skill_levels[i] = 0;
            } else {
                skill_levels[i] = base_skill_levels[i];
            }
        }
    }
}

bool Character::InAirHitstun() {
    return position.y > 0 && recovery_delay == 0 && action >= kFirstHit &&
           action < kFirstGuard;
}
