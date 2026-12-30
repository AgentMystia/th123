#pragma once

#include "battle/attack_object.h"

// Initialize members individually so that ordinary builds and test fixtures
// preserve the lifetime of the vectors and the dynamic type of each frame.
FrameData::FrameData()
    : origin_x(0), origin_y(0), duration(0), texture(0), x(0), y(0), width(0), height(0),
      type(kDoubleSize), style(0) {}

CharacterFrameData::CharacterFrameData()
    : damage(0), rate(0), chip_damage(0), spirit_damage(0), recovery_delay(0), stagger_damage(0),
      limit(0), attacker_hit_stop(0), defender_hit_stop(0), attacker_block_stop(0),
      defender_block_stop(0), hit_card_gain(0), block_card_gain(0), air_hit_action(0),
      ground_hit_action(0), knockback_x(0), knockback_y(0), hit_sound(0), hit_effect(0),
      hit_level(0), combo_flags(0), frame_flags(0), attack_flags(0), pushbox(0), anchor_x(0),
      anchor_y(0), secondary_effect_x(0), secondary_effect_y(0),
      effect_x(0), effect_y(0) {
    unknown_a0[0] = unknown_a0[1] = unknown_a0[2] = 0;
}
