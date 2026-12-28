#include "battle/character.h"
#include "battle/practice.h"

#include <cstdlib>

namespace {

__forceinline void RecordRelease(unsigned int current, unsigned int previous, unsigned int& out) {
    if (!current && previous) {
        out = previous;
    } else {
        out = 0;
    }
}

} // namespace

void Character::ReadInput() {
    if (!input_device) {
        return;
    }
    CInputManagerEx* manager = input_device->manager;
    manager->Update();

    unsigned int a = input.buttons[0];
    unsigned int b = input.buttons[1];
    unsigned int c = input.buttons[2];
    unsigned int d = input.buttons[3];
    unsigned int ab = input.buttons[4];
    unsigned int bc = input.buttons[5];
    input.horizontal = manager->held.horizontal;
    input.vertical = manager->held.vertical;
    input.buttons[0] = manager->held.buttons[0];
    input.buttons[1] = manager->held.buttons[1];
    input.buttons[2] = manager->held.buttons[2];
    input.buttons[3] = manager->held.buttons[3];

    // A pair takes the shorter hold if the starts differ by at most a tick.
    // A dedicated binding can extend it. Outside the pairing window the prior
    // count survives until replaced by the next successful comparison.
    if (!input_device->control_option) {
        if (std::abs(static_cast<int>(input.buttons[0] - input.buttons[1])) < 2) {
            input.buttons[4] = input.buttons[0] < input.buttons[1] ?
                               input.buttons[0] : input.buttons[1];
        }
        if (std::abs(static_cast<int>(input.buttons[1] - input.buttons[2])) < 2) {
            input.buttons[5] = input.buttons[1] < input.buttons[2] ?
                               input.buttons[1] : input.buttons[2];
        }
        input.buttons[4] = input.buttons[4] > manager->held.buttons[4] ?
                           input.buttons[4] : manager->held.buttons[4];
        input.buttons[5] = input.buttons[5] > manager->held.buttons[5] ?
                           input.buttons[5] : manager->held.buttons[5];
    } else {
        input.buttons[4] = manager->held.buttons[4];
        input.buttons[5] = manager->held.buttons[5];
    }

    RecordRelease(input.buttons[0], a, released[0]);
    RecordRelease(input.buttons[1], b, released[1]);
    RecordRelease(input.buttons[2], c, released[2]);
    RecordRelease(input.buttons[3], d, released[3]);
    RecordRelease(input.buttons[4], ab, released[4]);
    RecordRelease(input.buttons[5], bc, released[5]);
}

void Character::ResetInputBuffer() {
    buffered.horizontal = 0;
    buffered.vertical = 0;
    for (int i = 0; i < 6; ++i) {
        buffered.buttons[i] = 0;
    }
    buffer_time = 0;
}

void Character::PracticeInput() {
    switch (g_PracticeSettings->stance) {
    case PracticeSettings::kNeutral:
        input.vertical = 0;
        break;
    case PracticeSettings::kCrouch:
        input.vertical = 1;
        break;
    case PracticeSettings::kJump:
        input.vertical = -1;
        break;
    case PracticeSettings::kManual:
        return;
    }

    // The two extreme settings walk all the way to the wall. The interior
    // positions allow eight pixels of error on either side.
    int slot = g_PracticeSettings->position;
    if (slot == PracticeSettings::kKeepPosition) {
        input.horizontal = 0;
    } else if (slot == PracticeSettings::kLeftWall) {
        if (WallDirection() > 0) {
            input.horizontal = 0;
        } else {
            input.horizontal = -1;
        }
    } else if (slot == PracticeSettings::kRightWall) {
        if (WallDirection() < 0) {
            input.horizontal = 0;
        } else {
            input.horizontal = 1;
        }
    } else {
        float target = static_cast<float>((kStageWidth - 2 * kWallMargin) * slot /
                                          PracticeSettings::kRightWall + kWallMargin);
        if (position.x + 8 < target) {
            input.horizontal = 1;
        } else if (position.x - 8 > target) {
            input.horizontal = -1;
        } else {
            input.horizontal = 0;
        }
    }
    if (input.horizontal && input.vertical > 0) {
        input.vertical = 0;
    }
}

void Character::ResetInputHistory() {
    // Unlike the per-frame samples, this one stores only the four basic buttons.
    unsigned char sample = 0;
    sample |= input.horizontal < 0;
    sample |= (input.horizontal > 0) << 1;
    sample |= (input.vertical < 0) << 2;
    sample |= (input.vertical > 0) << 3;
    sample |= (input.buttons[0] > 0) << 4;
    sample |= (input.buttons[1] > 0) << 5;
    sample |= (input.buttons[2] > 0) << 6;
    sample |= (input.buttons[3] > 0) << 7;
    history.assign(kHistorySize, sample);
}
