#include "battle/character.h"
#include "core/random.h"

namespace {

// The command alphabet begins at '0'. Digits are relative to the current facing.
// L, R, N, and the four buttons use absolute directions or states.
enum Key {
    kLeft = 1, kRight = 2, kUp = 4, kDown = 8,
    kAnyDown = 11, kDirections = 15,
    kA = 16, kB = 32, kC = 64, kD = 128, kButtons = 240
};

const unsigned char kLeftFacing[] = {
    kAnyDown, 10, 8, 9, 2, 0, 1, 6, 4, 5, // 0 through 9
    0, 0, 0, 0, 0, 0, 0,
    kA, kB, kC, kD, 0, 0, 0, 0, 0, 0, 0, kLeft,
    0, 0, 0, 0, 0, kRight, 0, 0, 0, 0, 0, kButtons
};

const unsigned char kRightFacing[] = {
    kAnyDown, 9, 8, 10, 1, 0, 2, 5, 4, 6, // 0 through 9
    0, 0, 0, 0, 0, 0, 0,
    kA, kB, kC, kD, 0, 0, 0, 0, 0, 0, 0, kLeft,
    0, 0, 0, 0, 0, kRight, 0, 0, 0, 0, 0, kButtons
};

typedef std::deque<unsigned short>::iterator InputIterator;

} // namespace

unsigned char Character::MatchCommand(const char* command, char length, char window) {
    InputIterator it = history.end() - window;
    InputIterator end = history.end();
    unsigned char keys[20];
    if (direction > 0) {
        for (int i = 0; i < length; ++i) {
            keys[i] = kRightFacing[command[i] - '0'];
        }
    } else {
        for (int i = 0; i < length; ++i) {
            keys[i] = kLeftFacing[command[i] - '0'];
        }
    }

    // Intervening directions are allowed. A button with a wrong direction
    // restarts the scan, except while matching the any-down key.
    int index = 0;
    for (; it != end; ++it) {
        if (keys[index] == kAnyDown) {
            if ((*it & kDown) && ++index == length) {
                return 1;
            }
        } else if (keys[index] < kA) {
            if ((*it & kDirections) == keys[index]) {
                if (++index == length) {
                    return 1;
                }
                // A final button can coincide with the last direction.
                if (keys[index] >= kA && index + 1 == length) {
                    if (keys[index] != kButtons) {
                        if ((*it & kButtons) == keys[index] && ++index == length) {
                            return 1;
                        }
                    } else if (*it & kButtons) {
                        if (*it & kA) {
                            return 1;
                        }
                        if (*it & kB) {
                            return 2;
                        }
                        if (*it & kC) {
                            return 3;
                        }
                        if (*it & kD) {
                            return 4;
                        }
                    }
                }
            } else if (*it & kButtons) {
                index = 0;
            }
        } else if (keys[index] != kButtons) {
            if ((*it & kButtons) == keys[index] && ++index == length) {
                return 1;
            }
        } else if ((*it & kButtons) && ++index == length) {
            if (*it & kA) {
                return 1;
            }
            if (*it & kB) {
                return 2;
            }
            if (*it & kC) {
                return 3;
            }
            if (*it & kD) {
                return 4;
            }
        }
    }
    return 0;
}

namespace {

template<int N>
__forceinline unsigned char Match(Character& player, const char (&code)[N], char window) {
    typedef char valid_command_length[(N > 1 && N <= 21) ? 1 : -1];
    return player.MatchCommand(code, N - 1, window);
}

template<int N>
__forceinline void CheckSkill(Character& player, const char (&code)[N], char window,
                              unsigned int mask) {
    unsigned char button = Match(player, code, window);
    if (button) {
        player.skill_commands |= mask << (button - 1);
    }
}

} // namespace

void CharacterEx::DecodeCommands() {
    movement_commands = 0;
    skill_commands = 0;
    if (Match(*this, "NRNR", 15)) {
        movement_commands |= kDoubleRight;
    }
    if (Match(*this, "NLNL", 15)) {
        movement_commands |= kDoubleLeft;
    }
    if (Match(*this, "N09", 20)) {
        movement_commands |= kHighJumpForward;
    }
    if (Match(*this, "N07", 20)) {
        movement_commands |= kHighJumpBack;
    }
    if (Match(*this, "N08", 20)) {
        movement_commands |= kHighJump;
    }
    if (Match(*this, "DD", 15)) {
        movement_commands |= kDoubleD;
    }
    // X accepts any basic button. MatchCommand picks A before B, B before C, etc.
    CheckSkill(*this, "421X", 15, 0x00001000);
    CheckSkill(*this, "214X", 15, 0x00000010);
    CheckSkill(*this, "412X", 15, 0x00010000);
    CheckSkill(*this, "623X", 15, 0x00000100);
    CheckSkill(*this, "236X", 15, 0x00000001);
    CheckSkill(*this, "4136X", 20, 0x00100000);
    CheckSkill(*this, "6314X", 20, 0x01000000);
    CheckSkill(*this, "2N2X", 15, 0x10000000);
}

void Character::UpdateInput() {
    if (input_device) {
        ReadInput();
        unsigned short sample = 0;
        sample |= input.horizontal < 0;
        sample |= (input.horizontal > 0) << 1;
        sample |= (input.vertical < 0) << 2;
        sample |= (input.vertical > 0) << 3;
        sample |= (input.buttons[0] == 1) << 4;
        sample |= (input.buttons[1] == 1) << 5;
        sample |= (input.buttons[2] == 1) << 6;
        sample |= (input.buttons[3] == 1) << 7;
        sample |= (input.buttons[4] == 1) << 8;
        sample |= (input.buttons[5] == 1) << 9;

        // Buffer a fresh press together with the stick position on that frame.
        if (input.buttons[0] == 1 || input.buttons[1] == 1 ||
            input.buttons[2] == 1 || input.buttons[3] == 1 ||
            input.buttons[4] == 1 || input.buttons[5] == 1) {
            buffer_time = kBufferTime;
            buffered.horizontal = input.horizontal;
            buffered.vertical = input.vertical;
            buffered.buttons[0] = input.buttons[0] == 1;
            buffered.buttons[1] = input.buttons[1] == 1;
            buffered.buttons[2] = input.buttons[2] == 1;
            buffered.buttons[3] = input.buttons[3] == 1;
            buffered.buttons[4] = input.buttons[4] == 1;
            buffered.buttons[5] = input.buttons[5] == 1;
        } else if ((action < kFirstSkill && !IsGuarding() && !IsHit()) || buffer_time <= 0) {
            ResetInputBuffer();
        }
        if (buffer_time) {
            --buffer_time;
        }
        history.push_back(sample);
        history.pop_front();
        DecodeCommands();
        return;
    }

    switch (control_mode) {
    case kStoryOpponent:
        NoCardInput();
        break;
    case kPractice:
        PracticeInput();
        break;
    default:
        CpuInput();
        break;
    }
    // CPU difficulty affects button actions but leaves the stick and dashes alone.
    bool clear = false;
    switch (g_Difficulty) {
    case 0:
        if (RandomRange(100) < 90) {
            clear = true;
        }
        break;
    case 1:
        if (RandomRange(100) < 50) {
            clear = true;
        }
        break;
    case 2:
        if (RandomRange(100) < 25) {
            clear = true;
        }
        break;
    }
    if (clear) {
        for (int i = 0; i < 6; ++i) {
            input.buttons[i] = released[i] = 0;
        }
        skill_commands = 0;
    }
}
