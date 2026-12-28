#pragma once

enum MatchMode {
    kStoryMode = 0,
    kArcadeMode = 1,
    kVersusCpuMode = 2,
    kVersusPlayerMode = 3,
    kHostMode = 4,
    kClientMode = 5,
    kSpectatorMode = 6,
    kScenarioMode = 7,
    kPracticeMode = 8
};

void BeginMatch(int mode, int replay_mode);

// Use the selected character and deck from the first player's profile.
// Both known callers pass zero. The body does not read this argument.
void PrepareStoryMatch(int = 0);

// Both known callers pass zero, as for story setup.
void PrepareVersusMatch(int = 0);
