#include "battle/character.h"
#include "battle/player_info.h"
#include "sound/manager.h"

#include <cstring>

BattleDeck::~BattleDeck() {
    ReleaseCards();
}

Character::Character(PlayerInfo* setup) {
    owner = controller = this;
    patterns = new std::map<int, CharacterPatternData*>(g_CommonCharacterPatterns);
    textures = new std::vector<TextureHandle>(g_CommonCharacterTextures);
    sounds = new ResourceHandle[kSoundCount];
    input_device = 0;
    character_id = setup->character;
    palette = setup->palette;
    player_index = setup->player_index;
    deck.SetDeck(&setup->deck);
    input_device = setup->controller;
    if (!input_device) {
        control_mode = setup->control_mode;
    } else {
        control_mode = 0;
    }
}

Character::~Character() {
    // The prefix belongs to the common character resources.
    for (unsigned int i = g_CommonCharacterTextures.size(); i < textures->size(); ++i) {
        g_TextureManager.Release(textures->at(i));
    }
    textures->clear();
    for (unsigned int i = 0; i < auxiliary_textures.size(); ++i) {
        g_TextureManager.Release(auxiliary_textures.at(i));
    }
    auxiliary_textures.clear();
    g_TextureManager.Release(portrait_texture);
    for (unsigned int i = 0; i < kSoundCount; ++i) {
        g_SoundManager.Release(sounds[i]);
    }
    delete[] sounds;
    delete objects;
    delete textures;
    delete patterns;
}

void CharacterEx::ResetRound() {
    Character::ResetRound();

    action_data[4] = action_data[3] = action_data[2] = action_data[1] = action_data[0] = 0;
    action_values[4] = action_values[3] = action_values[2] =
        action_values[1] = action_values[0] = 0;
    charging = 0;
    distance_phase = 0;
    counter_tint_angle = 0;
    counters[1] = 0;
    counters[2] = 0;
    counters[0] = 0;
    counters[3] = 0;
    counters[4] = 0;
    counters[5] = 0;
    unknown_824[0] = 0;
    unknown_824[1] = 0;
    unknown_824[2] = 0;
    unknown_82c[0] = 0;
    unknown_82c[1] = 0;
    aim_angle = 0;
    center_x = 0;
    center_y = 0;
    timer_524 = 0;
    weather_immunity = 0;
    horizontal_scale = 1;

    guard_effect_active = 0;
    limit_shown = 0;
    unknown_7f6 = 0;
    skill_used[4] = skill_used[3] = skill_used[2] = skill_used[1] = skill_used[0] = 0;
    skill_chain_count = 0;
    spawn_effect = false;
    guard_escape_locked = false;
    card_gain_lock = 0;
    break_duration = break_time = story_armor_state = 0;
    airborne = false;
    return_to_idle = 0;
    drain_weather = 0;
    effect_delay = 0;
    effect_time = 0;
    // The base locks every slot. Unlock the four starting skills at level zero.
    base_skill_levels[3] = base_skill_levels[2] = base_skill_levels[1] = base_skill_levels[0] = 0;
    speed_bonus = 0;
    guard_push_used = false;
    guard_push = 0;
    card_dash = false;
    power_level = 0;
    armor_level = 0;
    spirit_recovery_time = 0;
    rainbow_time = rainbow_level = yellow_tint_time = grayscale_time = 0;
    story_jump_gravity = story_jump_speed.y = story_jump_speed.x =
        story_walk_speed[1] = story_walk_speed[0] = 0;
    flag_868 = false;
    story_armor_icon = 0;
    story_countdown = 0;
    story_countdown_start = 0;
    skip_wakeup = false;
    std::memset(unknown_86c, 0, sizeof(unknown_86c));
    unknown_87c = 0;
}
