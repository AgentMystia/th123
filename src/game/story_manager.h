#pragma once

#include "game/scenario.h"
#include "io/csv.h"

#include <list>
#include <string>

struct PlayerInfo;

class StoryManager {
public:
    StoryManager();
    ~StoryManager();
    bool SeekLabel(std::string name);
    void Initialize(int character, CInputManager* input, int difficulty);
    void PrepareOpponent(PlayerInfo* player);
    // Requires at least one unconsumed phase from PrepareOpponent.
    int NextPhase();

    void LoadScenario();
    void RestartScenario() {
        pending = phases;
        scenario.ResetState();
    }
    void LoadEnding();
    signed char Update();
    void Draw();

    std::string name;
    std::string unknown_1c;
    Csv story;
    CScenarioData scenario;
    CInputManager* input;
    int difficulty;
    signed char sequence;
    signed char count;
    std::list<int> phases;
    std::list<int> pending;
};

TH123_SIZE(StoryManager, 0x904);
TH123_OFFSET(StoryManager, story, 0x38);
TH123_OFFSET(StoryManager, scenario, 0x68);
TH123_OFFSET(StoryManager, input, 0x8e0);
TH123_OFFSET(StoryManager, difficulty, 0x8e4);
TH123_OFFSET(StoryManager, sequence, 0x8e8);
TH123_OFFSET(StoryManager, phases, 0x8ec);
TH123_OFFSET(StoryManager, pending, 0x8f8);

extern StoryManager* g_StoryManager;
