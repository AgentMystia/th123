#include "battle/story_phase.h"

#include <cstring>

void Character::ResetRound() {
    if (input_device) {
        input_device->manager->Clear();
    }
    objects->ClearObjects();
    unknown_1ac = 0;
    input.horizontal = 0;
    input.vertical = 0;
    input.buttons[2] = input.buttons[1] = input.buttons[0] = 0;
    input.buttons[5] = input.buttons[4] = input.buttons[3] = 0;
    released[2] = released[1] = released[0] = 0;
    released[5] = released[4] = released[3] = 0;
    ResetInputBuffer();
    ResetInputHistory();

    position.x = 480.0 + (player_index == 1) * 320.0;
    direction = 1 - 2 * (player_index == 1);
    position.y = 0;
    speed.x = 0;
    speed.y = 0;
    push_x = 0;
    unknown_748 = 0;
    recoil_x = 0;
    knockback.x = 0;
    knockback.y = 0;
    gravity.x = 0;
    gravity.y = 0;
    Reset();

    hit_stop = 0;
    pending_time_stop = 0;
    time_stop = 0;
    strike_immunity = 0;
    throw_immunity = 0;
    projectile_immunity = 0;
    graze_time = 0;
    timer_524 = 0;
    weather_immunity = 0;
    weather = g_WeatherId;
    unknown_19c = 0;

    guard_lock = 0;
    recovery_delay = 0;
    stagger = 0;
    limit = 0;
    story_immunity = 0;
    forced_counters = 0;
    unknown_49d = 0;
    graze_count = 0;
    limit_delay = 0;
    struck_by_melee = 0;
    preserve_speed = 0;
    air_moves = 0;
    air_dashes = 0;
    regen_time = 0;

    hand_reshuffled = 0;
    weather_healing = 0;
    weather_heal_bonus = 0;
    target_distance = 0;
    unknown_4d6 = 0;
    unknown_4d8 = 0;
    for (int i = 0; i < 8; ++i) {
        unknown_4dc[i] = 0;
        unknown_4fc[i] = 0;
    }

    card_gauge = 0;
    recharge_delay = 0;
    rebuild_progress = 0;
    background_time = 0;
    combo_hits = 0;
    combo_damage = 0;
    combo_flags = 0;
    spirit_bonus = 0;

    combo_rate = 1;
    attack_scale = 1;
    defense_scale = 1;
    stagger_scale = 1;
    spell_scale = 1;
    skill_scale = 1;
    card_gain_scale = 1;
    limit_scale = 1;
    damage_reflection = card_drain = life_drain = 0;
    rate_scale = 0;

    can_graze_strikes = 0;
    break_wrong_guard = 0;
    max_skills = false;
    counter_on_first_hit = 0;
    hide_cards = false;
    clamp_horizontal = true;
    clamp_vertical = true;
    damage_accumulation_scale = 1;
    movement_scale.x = 1;
    movement_scale.y = 1;

    max_hp = kFullHealth;
    previous_hp = hp = max_hp;
    spirit = max_spirit = kFullSpirit;
    combo_limit = 0;
    std::memset(base_skill_levels, -1, sizeof(base_skill_levels));
    std::memset(skill_levels, 0, sizeof(skill_levels));
    collision_limit = 0;
    collision = kNoContact;
    SetAction(kIdle);

    knockout_snapshot = 0;
    knocked_out = 0;
    hold_down = false;
    round_ready = false;
    round_score = 0;
    ignore_guard_direction = false;
    movement_commands = 0;
    skill_commands = 0;
    shadow = true;
    unknown_728 = 0;
    trail_time = 0;
    unknown_6e8 = 0;
    unknown_6e4 = 0;
    unknown_6f4 = 0;
    story_card_captured = false;
    story_time = -1;

    if (control_mode == kStoryOpponent) {
        // Draw every phase in order. The initial phase supplies the HP and
        // may override the timer. previous_hp still holds the normal value.
        deck.Reset(false);
        max_cards = static_cast<char>(deck.pile.size());
        cards = 0;
        hand.clear();
        for (int i = 0; i < max_cards; ++i) {
            DrawCard();
        }
        max_hp = CurrentPhase(*this).cost;
        hp = max_hp;
        background_index = 0;
        if (hand[0].id < kFirstSpellCard) {
            story_duration = CurrentPhase(*this).story_duration;
        } else {
            story_duration = -1;
        }
        SetAction(kStoryIdle);
    } else {
        deck.Reset(true);
        max_cards = kHandSize;
        cards = 0;
        hand.clear();
        background_index = 0;
        story_time = -1;
        story_duration = -1;
    }
}
