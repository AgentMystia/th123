#pragma once

#include "fighters/utsuho.h"

namespace utsuho {

__forceinline void SpawnColumn(Utsuho& fighter, float* parameters, float x) {
    parameters[2] = 5;
    fighter.Spawn(970, x, 242, 1, 1, parameters, 4);
    parameters[2] = 4;
    fighter.Spawn(970, x, 240, 1, 1, parameters, 4);
}

__forceinline void SpawnWarning(Utsuho& fighter, float* parameters, float duration) {
    parameters[0] = 0;
    parameters[1] = 1;
    parameters[2] = 3;
    parameters[3] = duration;
    fighter.Spawn(970, 0, 64, 1, 1, parameters, 4);
    parameters[2] = 2;
    fighter.Spawn(970, 0, 64, 1, 1, parameters, 4);
    parameters[2] = 3;
    fighter.Spawn(970, 0, 416, 1, 1, parameters, 4);
    parameters[2] = 2;
    fighter.Spawn(970, 0, 416, 1, 1, parameters, 4);

    // Column pairs share the fourth slot with the rows.
    parameters[0] = 240;
    parameters[1] = 1;
    SpawnColumn(fighter, parameters, 320);
    SpawnColumn(fighter, parameters, 0);
    SpawnColumn(fighter, parameters, 640);
    SpawnColumn(fighter, parameters, 960);

    parameters[3] = 120;
    parameters[2] = 6;
    fighter.Spawn(970, 960, 240, 1, 1, parameters, 4);
}

__forceinline void OpenStoryCard(Utsuho& fighter, char background) {
    fighter.story_card_captured = true;
    fighter.ShowStoryCard(-1);
    fighter.SetSpellBackground(background, -1);
    fighter.accumulated_damage = 0;
    fighter.RestoreHealth();
    fighter.flag_868 = true;
    fighter.counters[4] = 0;
    fighter.counters[3] = 1;
    fighter.counters[1] = 0;
    fighter.counters[2] = 0;
    fighter.counters[0] = 0;
    fighter.PlayCommonSound(23);
    fighter.story_armor_state = 1;
    fighter.story_armor_icon = 1;

    float parameters[4];
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 0;
    fighter.Spawn(1201, 180, 130, 1, 2, parameters, 3);
    parameters[2] = 1;
    fighter.Spawn(1202, fighter.position.x, fighter.position.y + 100, fighter.direction, -1, parameters, 3);

    SpawnWarning(fighter, parameters, 90);
}

} // namespace utsuho

namespace utsuho_update {

__forceinline void SpawnAtAnchor(Utsuho& fighter, short action, float* args, int count = 3) {
    fighter.Spawn(action, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                  args, count);
}

} // namespace utsuho_update
