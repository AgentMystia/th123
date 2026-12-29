#include "fighters/story_input.h"

#include "battle/environment.h"
#include "core/random.h"
#include "fighters/alice.h"
#include "fighters/patchouli.h"
#include "fighters/suwako.h"

#include <cassert>

using story::kStep;
using story::kTimer;

namespace {

__forceinline void StartAttack(Suwako& actor, short action) {
    if (actor.flag_868 && actor.IsHit()) {
        actor.counters[kStep] = 1;
        actor.counters[kTimer] = 180;
    }
    if (!actor.counters[kStep] && !actor.flag_868 && story::CanStart(actor)) {
        actor.counters[kTimer] = 600;
        actor.SetAction(770);
        actor.counters[kStep] = 1;
    } else if (actor.counters[kStep] == 1 && actor.opponent->hp > 0 &&
               story::CanStart(actor)) {
        actor.TurnKeepingSpeed();
        actor.SetAction(action);
        // Only the third group advances beyond step 1 after the opening.
        if (action == 730) {
            actor.counters[kTimer] = 60;
            actor.counters[kStep] = 2;
        } else {
            actor.counters[kStep] = 1;
            actor.counters[kTimer] = 60;
        }
    }
}

__forceinline void SpawnBelowOpponent(CharacterEx& actor) {
    float parameters[3] = {0, 0, 3};
    actor.Spawn(941, actor.opponent->position.x, -200, actor.direction, 1, parameters, 3);
    short& timer = actor.counters[kTimer];
    switch (g_Difficulty) {
    case 3:
        timer = 180;
        break;
    case 2:
        timer = 270;
        break;
    case 1:
        timer = 360;
        break;
    case 0:
        timer = 600;
        break;
    }
    // Use the decimal factors and truncate the frame count after scaling.
    if (static_cast<float>(actor.hp) / actor.max_hp <= 0.25f) {
        timer = static_cast<short>(timer * 0.33f);
    } else if (static_cast<float>(actor.hp) / actor.max_hp <= 0.5f) {
        timer = static_cast<short>(timer * 0.66f);
    }
}

} // namespace

void Suwako::StoryInput() {
    story::PrepareStoryInput(*this, true);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 600;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[5] = 0;
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 2;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            story::JumpTowardCenter(*this, 16);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (story::CanStart(*this)) {
                TurnKeepingSpeed();
                SetAction(710);
                counters[kStep] = 1;
            }
        }
        break;
    case 4: case 5: case 6: case 7:
        StartAttack(*this, 720);
        break;
    case 8: case 9: case 10: case 11:
        StartAttack(*this, 730);
        break;
    case 12: case 13: case 14: case 15:
        StartAttack(*this, 740);
        break;
    case 16: case 17: case 18: case 19:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            SetAction(773);
            counters[kStep] = 1;
            break;
        }
        if ((action == 751 || action == 759) && opponent->hp > 0 &&
            static_cast<float>(hp) / max_hp <= 0.75f && counters[kTimer] <= 0 &&
            owner->hp > 0 && story_countdown > 0) {
            SpawnBelowOpponent(*this);
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(759);
        }
        break;
    }
}

namespace {

__forceinline void SetJump(CharacterEx& actor, bool forward, unsigned int range,
                             float horizontal, float height, float gravity) {
    if (forward) {
        actor.story_jump_speed.x = RandomRange(range) + horizontal;
    } else {
        actor.story_jump_speed.x = -horizontal - RandomRange(range);
    }
    actor.story_jump_speed.y = RandomRange(50) * 0.1f + height;
    actor.story_jump_gravity = gravity;
}

__forceinline void Jump(CharacterEx& actor, unsigned int range, float horizontal,
                        float height, float gravity, bool repeat) {
    if (actor.position.x < 640) {
        if (actor.direction == 1) {
            SetJump(actor, true, range, horizontal, height, gravity);
        } else {
            SetJump(actor, false, range, horizontal, height, gravity);
        }
    } else {
        if (actor.direction == -1) {
            SetJump(actor, true, range, horizontal, height, gravity);
        } else {
            SetJump(actor, false, range, horizontal, height, gravity);
        }
    }
    if (repeat) {
        actor.counters[kStep] = 1;
    }
    actor.SetAction(701);
}

__forceinline void AdvanceCycle(CharacterEx& actor) {
    // Slot 1 keeps the phase between pulses. Slot 0 is visible to the
    // action for 60 ticks at the beginning of each new phase.
    --actor.counters[5];
    --actor.counters[4];
    if (actor.counters[5] <= 0) {
        if (!actor.action_data[1]) {
            actor.action_data[0] = 1;
            actor.action_data[1] = 1;
        } else if (actor.action_data[1] == 1) {
            actor.action_data[0] = 2;
            actor.action_data[1] = 2;
        } else if (actor.action_data[1] == 2) {
            actor.action_data[0] = 1;
            actor.action_data[1] = 1;
        }
        actor.counters[4] = 60;
        switch (g_Difficulty) {
        case 3:
            actor.counters[5] = 300;
            break;
        case 2:
            actor.counters[5] = 340;
            break;
        case 1:
            actor.counters[5] = 380;
            break;
        case 0:
            actor.counters[5] = 420;
            break;
        }
    }
    if (actor.counters[4] <= 0) {
        actor.action_data[0] = 0;
    }
}

} // namespace

void Patchouli::StoryInput() {
    story::PrepareStoryInput(*this, true);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            counters[kTimer] = 300;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this)) {
            counters[kStep] = 2;
            SetAction(710);
            break;
        }
        if (counters[kStep] == 2 && story::CanAttack(*this)) {
            TurnKeepingSpeed();
            Jump(*this, 6, 6, 7, 0.3f, true);
        }
        break;
    case 4: case 5: case 6: case 7:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 300;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanAttack(*this)) {
            counters[kStep] = 1;
            SetAction(720);
        }
        break;
    case 8: case 9: case 10: case 11:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 0;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(730);
            counters[kStep] = 1;
            counters[kTimer] = 60;
        }
        break;
    case 12: case 13: case 14: case 15:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 60;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            action_data[0] = 0;
            action_data[1] = 0;
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            break;
        }
        if (counters[kStep] == 1 && (action == kIdle || action == kStoryIdle)) {
            counters[kStep] = 2;
            SetAction(740);
            break;
        }
        AdvanceCycle(*this);
        if (counters[kStep] == 2 && story::CanAttack(*this) && counters[kTimer] <= 0) {
            TurnKeepingSpeed();
            counters[kTimer] = static_cast<short>(RandomRange(120) + 60);
            Jump(*this, 3, 6, 10, 0.3f, false);
        }
        break;
    case 16: case 17: case 18: case 19:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            SetAction(773);
            counters[kStep] = 1;
            break;
        }
        if ((action == 751 || action == 759) && opponent->hp > 0 &&
            static_cast<float>(hp) / max_hp <= 0.75f && counters[kTimer] <= 0) {
            SpawnBelowOpponent(*this);
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(759);
        }
        break;
    }
}

void Alice::StoryInput() {
    story::PrepareStoryInput(*this, true);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            counters[kTimer] = 300;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this)) {
            if (counters[kTimer] <= 0) {
                counters[kTimer] = static_cast<short>(RandomRange(180) + 600);
                counters[kStep] = 2;
                SetAction(711);
            } else {
                counters[kStep] = 2;
                SetAction(710);
            }
            break;
        }
        if (counters[kStep] == 2 && story::CanAttack(*this)) {
            TurnKeepingSpeed();
            Jump(*this, 8, 8, 7, 0.5f, true);
        }
        break;
    case 4: case 5: case 6: case 7:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            counters[kTimer] = 0;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 60;
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this) && counters[kTimer] <= 0) {
            assert(g_Difficulty >= 0 && g_Difficulty <= 3);
            short limit;
            switch (g_Difficulty) {
            case 3:
                limit = 36;
                break;
            case 2:
                limit = 26;
                break;
            case 1:
                limit = 19;
                break;
            case 0:
                limit = 8;
                break;
            }
            if (wave_doll_count < limit) {
                counters[kStep] = 2;
                SetAction(720);
            } else {
                counters[kTimer] = static_cast<short>(RandomRange(120) + 60);
                counters[kStep] = 2;
            }
            break;
        }
        if (counters[kStep] == 2 && story::CanAttack(*this)) {
            TurnKeepingSpeed();
            Jump(*this, 4, 4, 8, 0.3f, true);
        }
        break;
    case 8: case 9: case 10: case 11:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 0;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(730);
            counters[kStep] = 1;
            counters[kTimer] = 60;
        }
        break;
    case 12: case 13: case 14: case 15:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 60;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(771);
            action_data[0] = 0;
            action_data[1] = 0;
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            break;
        }
        if (counters[kStep] == 1 && (action == kIdle || action == kStoryIdle)) {
            counters[kStep] = 2;
            SetAction(740);
            break;
        }
        AdvanceCycle(*this);
        if (counters[kStep] == 2 && story::CanAttack(*this) && counters[kTimer] <= 0) {
            TurnKeepingSpeed();
            counters[kTimer] = static_cast<short>(RandomRange(120) + 60);
            Jump(*this, 3, 6, 10, 0.3f, false);
        }
        break;
    case 16: case 17: case 18: case 19:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 0;
            SetAction(750);
            counters[kStep] = 1;
        }
        break;
    }
}
