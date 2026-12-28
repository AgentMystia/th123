#include "game/character_manager.h"

#include "battle/character.h"

// Each phase runs on the entire roster before the next phase starts.
void CharacterManager::Update() {
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->UpdateState();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->objects->BeginFrame();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->Update();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->UpdateActions();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->objects->Update();
    }
}

void CharacterManager::AdvanceFrame() {
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->Move();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->BeginFrame();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->UpdateTimers();
    }
}
