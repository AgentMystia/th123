#include "game/story_manager.h"
#include "battle/player_info.h"
#include "core/character_name.h"
#include "input/progress.h"
#include <windows.h>

StoryManager::StoryManager() {}

void StoryManager::Initialize(int character, CInputManagerCluster* input, int difficulty) {
    name = CharacterName(character);
    this->input = input;
    this->difficulty = difficulty;
    sequence = 0;
    std::string path = "data/csv/" + name + "/story.csv";
    story.Load(path.c_str());
    count = static_cast<signed char>(story.ReadInt());
    story.NextRow();
    scenario.Initialize(this->input);
}

void StoryManager::LoadScenario() {
    char path[MAX_PATH];
    wsprintfA(path, "data/scenario/%s/%03d.txt", name.c_str(), sequence);
    scenario.Load(path);
    scenario.Start();
    ++sequence;
}

void StoryManager::LoadEnding() {
    char path[MAX_PATH];
    GetGameProgress()->CompleteStory(FindCharacterId(name), difficulty);
    wsprintfA(path, "data/scenario/%s/ed.txt", name.c_str());
    scenario.Load(path);
    scenario.Start();
}

signed char StoryManager::Update() {
    return scenario.Update();
}

void StoryManager::Draw() {
    scenario.Draw();
}

int StoryManager::NextPhase() {
    int phase = pending.front();
    pending.pop_front();
    return phase;
}

void StoryManager::PrepareOpponent(PlayerInfo* player) {
    // Skip the leading field. The opponent name is in the second column.
    story.ReadInt();
    std::string opponent;
    story.ReadString(opponent);
    player->character = FindCharacterId(opponent);
    int cards = story.ReadInt();
    story.NextRow();
    player->deck.clear();
    pending.clear();
    phases.clear();
    for (int i = 0; i < cards; ++i) {
        int card = 0;
        for (int level = 0; level < 4; ++level) {
            if (level == difficulty) {
                card = story.ReadInt();
            } else {
                story.ReadInt();
            }
        }
        player->deck.push_back(static_cast<short>(card));
        phases.push_back(story.ReadInt());
        story.NextRow();
    }
    // NextPhase consumes pending while phases keeps the complete sequence.
    pending = phases;
}

StoryManager::~StoryManager() {
    scenario.Reset();
}

bool StoryManager::SeekLabel(std::string name) {
    return scenario.SeekLabel(name);
}
