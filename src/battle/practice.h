#pragma once

#include "battle/environment.h"

#include <deque>

struct PracticeSettings : public Environment {
    enum Recovery {
        kForward,
        kBack,
        kRandom,
        kNoRecovery
    };

    enum RecordingMode { kIdle, kRecord, kPlayback };
    enum Stance { kNeutral, kCrouch, kJump, kManual };
    enum Position { kLeftWall = 0, kRightWall = 15, kKeepPosition = 16 };
    enum GuardStyle { kAuto, kOff, kStanding, kCrouching, kAfterHit };

    void Reset();
    void Update();
    void HandleShortcuts();

    unsigned char unknown_00;
    // In practice this reduces the opponent's HP in tenths of 10,000.
    int health;
    int freeze_weather;
    int guard;
    int recording_mode;
    unsigned int recording_frame;
    std::deque<unsigned short> recording;

    // The practice menu navigates by row, but the character AI reads individual settings.
    union {
        int options[8];
        struct {
            int weather;
            int spirit_level;
            int stance;
            int position;
            int guard_style;
            int counter_hit;
            int air_recovery;
            unsigned char unknown_48;
            unsigned char unknown_49;
            unsigned char unknown_4a;
            unsigned char unknown_4b;
        };
    };
};

TH123_SIZE(PracticeSettings, 0x4c);
TH123_OFFSET(PracticeSettings, health, 0x04);
TH123_OFFSET(PracticeSettings, recording, 0x18);
TH123_OFFSET(PracticeSettings, options, 0x2c);
TH123_OFFSET(PracticeSettings, weather, 0x2c);
TH123_OFFSET(PracticeSettings, guard_style, 0x3c);
TH123_OFFSET(PracticeSettings, air_recovery, 0x44);
TH123_OFFSET(PracticeSettings, unknown_48, 0x48);
TH123_OFFSET(PracticeSettings, unknown_4a, 0x4a);

extern PracticeSettings* g_PracticeSettings;
