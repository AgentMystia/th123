#pragma once

#include "fighters/action_update.h"
#include "fighters/story_input.h"

namespace story {

__forceinline void AdvanceStory(CharacterEx& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void StartCard(CharacterEx& fighter) {
    fighter.story_card_captured = true;
    fighter.ShowStoryCard(-1);
    fighter.SetSpellBackground(2, -1);
    fighter.RestoreHealth();
    fighter.counters[4] = 0;
    fighter.counters[kStep] = 1;
    fighter.counters[1] = 0;
    fighter.counters[kTimer] = 0;
    fighter.counters[0] = 0;
    fighter.PlayCommonSound(23);
}

__forceinline void ShowCard(CharacterEx& fighter, short frame = 7) {
    AdvanceStory(fighter);
    if (!fighter.sequence && action_update::EnteredFrame(fighter, frame)) {
        StartCard(fighter);
    }
}

__forceinline void Fall(CharacterEx& fighter, bool sound_first) {
    if (!fighter.sequence) {
        fighter.speed.y -= 0.3f;
        if (fighter.IsLanding()) {
            if (sound_first) {
                fighter.PlayCommonSound(30);
            }
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            if (!sound_first) {
                fighter.PlayCommonSound(30);
            }
            return;
        }
    }
    AdvanceStory(fighter);
}

} // namespace story
