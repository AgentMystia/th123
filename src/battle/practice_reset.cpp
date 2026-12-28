#include "battle/practice.h"

void PracticeSettings::Reset() {
    unknown_48 = 0;
    unknown_4a = 0;
    unknown_00 = 1;
    health = 0;
    freeze_weather = 0;
    guard = 0;
    weather = 0;
    spirit_level = 5;
    stance = kNeutral;
    position = kKeepPosition;
    guard_style = kOff;
    counter_hit = 1;
    air_recovery = kNoRecovery;
    // Rewind the recording without discarding the saved inputs.
    recording_mode = kIdle;
    recording_frame = 0;
}
