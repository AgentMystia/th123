#include "battle/character.h"
#include "battle/hue.h"
#include "battle/info_manager.h"
#include "core/math.h"
#include "core/random.h"

#include <cmath>

namespace {

__forceinline void SlowPositive(float& speed) {
    if (speed > 0) {
        speed -= 0.5f;
        if (speed < 0) {
            speed = 0;
        }
    }
}

__forceinline void SlowNegative(float& speed) {
    if (speed < 0) {
        speed += 0.5f;
        if (speed > 0) {
            speed = 0;
        }
    }
}

__forceinline void Hover(CharacterEx& player) {
    player.speed.y *= 0.98f;
    player.gravity.y *= 0.9f;
    if (!player.hit_stop && !player.opponent->time_stop) {
        if (player.position.y < -200) {
            player.gravity.y = 0;
            if (player.speed.y < 0) {
                player.speed.y *= 0.9f;
            }
        }
        float dy = (240 - player.position.y) * 0.025f;
        if (dy > 12) {
            dy = 12;
        } else if (dy < -12) {
            dy = -12;
        }
        player.position.y += dy;
        if (player.action <= Character::kFalling ||
            (player.action >= Character::kFirstAttack && player.action <= Character::kLastNormal)) {
            int direction = player.direction * player.input.horizontal;
            if (direction > 0) {
                if (player.speed.x < 8) {
                    player.speed.x += 0.5f;
                }
            } else if (direction < 0) {
                if (player.speed.x > -8) {
                    player.speed.x -= 0.5f;
                }
            } else {
                SlowPositive(player.speed.x);
                SlowNegative(player.speed.x);
            }
            if (player.input.vertical < 0) {
                if (player.speed.y < 12) {
                    player.speed.y += 0.5f;
                }
            } else if (player.input.vertical > 0) {
                if (player.speed.y > -12) {
                    player.speed.y -= 0.5f;
                }
            } else {
                SlowPositive(player.speed.y);
                SlowNegative(player.speed.y);
            }
        }
    }
}

__forceinline void RestartFall(CharacterEx& player) {
    player.rotation.z = 0;
    player.SetAction(Character::kFalling);
    player.speed.y = 0;
    player.speed.x = 0;
    player.story_immunity = 60;
    player.limit = 100;
}

__forceinline void UpdateParticles(CharacterEx& player) {
    if (player.effect_delay <= 0) {
        player.effect_delay = RandomRange(60) + 60;
        float parameters[] = {
            static_cast<float>(RandomRange(360)), RandomRange(60) + 90.0f, 0
        };
        float dy = 25.0f - RandomRange(50);
        int behind = dy >= 0;
        char layer = 1 - 2 * behind;
        player.Spawn(980, RandomRange(100) + player.position.x - 50, dy + player.position.y,
                     player.direction, layer, parameters, 3);
    } else {
        --player.effect_delay;
    }
}

__forceinline void UpdateDistance(CharacterEx& player) {
    if (!player.player_index) {
        player.target_distance = static_cast<short>(480 + Sin(player.distance_phase) * 480);
    } else {
        player.target_distance = player.opponent->target_distance;
    }
    if (player.action <= 499 && (player.action <= 99 || player.action >= 112)) {
        ++player.distance_phase;
        float dx = (std::fabs(player.opponent->position.x - player.position.x) -
                    player.target_distance) * 0.01f;
        if (dx > 3) {
            dx = 3;
        } else if (dx < -3) {
            dx = -3;
        }
        // A cross-up subtracts from the existing recoil. Otherwise replace it.
        if (player.opponent->position.x < player.position.x && player.direction == 1) {
            player.opponent->recoil_x -= dx;
        } else if (player.opponent->position.x > player.position.x && player.direction == -1) {
            player.opponent->recoil_x -= dx;
        } else {
            player.opponent->recoil_x = dx;
        }
    }
}

__forceinline void UpdateHealing(CharacterEx& player) {
    if (player.IsHit()) {
        player.weather_healing = 0;
    } else if (!player.weather_healing && player.opponent->IsHit()) {
        player.weather_healing = 1;
        player.weather_heal_bonus += 3;
        if (player.weather_heal_bonus >= 15) {
            player.weather_heal_bonus = 15;
        }
        player.opponent->weather_heal_bonus = player.weather_heal_bonus;
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.9f);
        float parameters[] = { 0, 0, 0 };
        player.Spawn(1110, player.position.x, 0, player.direction, -1, parameters, 3);
    }
    if (player.weather_healing && g_BattleFrame % 10 == 0 && player.hp > 0) {
        player.hp += player.weather_heal_bonus + 5;
        if (player.hp > Character::kFullHealth) {
            player.hp = Character::kFullHealth;
        }
    }
}

__forceinline void UpdateAltitude(CharacterEx& player) {
    float height = player.position.y - 100;
    if (height < 0) {
        height = 0;
    }
    if (height > 600) {
        height = 600;
    }
    if (height > 0) {
        short damage = static_cast<short>(height * 10 / 600);
        player.card_gauge += static_cast<short>(height * 5 / 600);
        if (player.IsHit()) {
            damage = static_cast<short>(damage * 0.25f);
        }
        if (player.hp > 0) {
            if (player.hp > damage) {
                player.hp -= damage;
            } else {
                player.hp = 1;
            }
        }
        player.attack_scale = height * 0.35f / 600 + 1;
    }
}

__forceinline void UpdateStatus(CharacterEx& player) {
    if (player.timer_524 > 0 && !player.time_stop && !player.hit_stop &&
        player.timer_524 % 15 == 0) {
        float parameters[] = { 0, 0, 0 };
        player.Spawn(1260, player.position.x + 100 - RandomRange(200),
                     player.position.y + 100 + RandomRange(150), 1, 1, parameters, 3);
    }
    if (player.weather_immunity > 0 && !player.time_stop) {
        player.spawn_effect = true;
    } else if (player.effect_time <= 0) {
        player.spawn_effect = false;
    }
    if (player.opponent->action >= 600 && player.opponent->action <= 689) {
        player.guard_escape_locked = true;
    } else {
        player.guard_escape_locked = false;
    }
    if (player.action >= 600 && player.action <= 689) {
        player.card_gain_lock = 120;
    }
    if (player.hp <= 0) {
        player.timer_524 = 0;
        player.weather_immunity = 0;
        player.regen_time = 0;
    }
    if (player.opponent->hp <= 0) {
        player.timer_524 = 0;
        player.weather_immunity = 0;
    }
    if (player.hp <= 0 && player.control_mode == Character::kStoryOpponent &&
        player.action >= Character::kFirstHit && player.action <= Character::kLastHit) {
        player.ShowStoryCard(0);
        player.SetSpellBackground(0, 0);
    }
    if (!player.hit_stop && player.unknown_19c > 0 && player.struck_by_melee) {
        player.recoil_x -= player.unknown_19c;
        player.unknown_19c -= 5;
        if (player.unknown_19c < 0) {
            player.unknown_19c = 0;
        }
    }
    // A hit cancels future ticks. This tick still heals and tests the
    // now-zero timer for both effects before decrementing it.
    if (player.regen_time > 0) {
        if (player.IsHit()) {
            player.regen_time = 0;
        }
        player.hp += 4;
        if (player.hp >= player.max_hp) {
            player.hp = player.max_hp;
        }
        if (player.regen_time % 15 == 0) {
            player.CreateEffect(151, player.position.x, player.position.y, player.direction, 1);
        }
        if (player.regen_time % 10 == 0 && player.position.y <= player.GroundHeight()) {
            player.CreateEffect(150, player.position.x, player.position.y, player.direction, -1);
        }
        --player.regen_time;
    }
    if (player.drain_weather == 1) {
        if (g_WeatherId != Character::kNoWeather) {
            if (g_WeatherTimer >= 3) {
                g_WeatherTimer -= 3;
            } else {
                g_WeatherTimer = 0;
                player.drain_weather = 0;
            }
        } else {
            player.drain_weather = 0;
        }
    }
    if (player.position.y <= player.GroundHeight() &&
        !(player.attack_frame->frame_flags & CharacterFrameData::kAirborne)) {
        player.air_moves = 0;
    }
}

__forceinline void UpdateLimitAndParticles(CharacterEx& player) {
    if (player.limit >= 100 && !player.limit_shown) {
        player.CreateEffect(112, player.position.x, player.position.y + 100, player.direction, -1);
        player.CreateEffect(137, player.position.x, player.position.y + 100, player.direction, -1);
        player.limit_shown = 1;
    }
    if ((player.action < Character::kFirstHit || player.action > Character::kLastHit) &&
        player.limit_delay <= 0 && !player.story_immunity) {
        player.limit_shown = 0;
    }
    if (player.spawn_effect) {
        if (player.effect_time > 0) {
            --player.effect_time;
        } else {
            player.spawn_effect = false;
        }
        // Queue the last particle even on the tick that clears spawn_effect.
        UpdateParticles(player);
    }
}

__forceinline void ResetModifiers(CharacterEx& player) {
    player.skill_index = -1;
    if (player.weather != Character::kSkillChain || player.weather_immunity > 0) {
        player.skill_used[0] = 1;
        player.skill_used[1] = 1;
        player.skill_used[2] = 1;
        player.skill_used[3] = 1;
        player.skill_used[4] = 1;
        player.skill_chain_count = 0;
    }
    if (player.weather != 11) {
        player.hand_reshuffled = 0;
    }
    if (player.weather != 12) {
        player.distance_phase = 0;
        player.target_distance = 480;
    }
    if (player.weather != 14) {
        player.weather_healing = 0;
        player.weather_heal_bonus = 0;
    }
    // Eight inclusive spans cover all 1,280 columns of the height map.
    if (player.weather != 18) {
        player.unknown_4d8 = 0;
        for (int i = 0; i < 8; ++i) {
            player.unknown_4dc[i] = 0;
            player.unknown_4fc[i] = 0;
            player.SetGroundHeight(static_cast<float>(i * 160),
                                   static_cast<float>(i * 160) + 159, 0);
        }
    }
    player.card_gain_scale = 1;
    player.attack_scale = 1;
    player.defense_scale = 1;
    player.counter_damage_scale = 1;
    player.skill_scale = 1;
    player.spell_scale = 1;
    player.horizontal_scale = 1;
    player.stagger_scale = 1;
    player.limit_scale = 1;
    player.break_wrong_guard = 0;
    player.max_skills = false;
    player.counter_on_first_hit = 0;
    player.hide_cards = false;
    player.guard_lock = 0;
    player.can_graze_strikes = 0;
    player.weather_bounce = 0;
    player.life_drain = 0;
    player.card_drain = 0;
    player.damage_reflection = 0;
    player.rate_scale = 0;
    if (player.input.buttons[5] <= 0 || player.input.buttons[5] >= 3) {
        player.card_dash = false;
    }
    if (player.control_mode == Character::kStoryOpponent) {
        switch (g_Difficulty) {
        case 3: player.attack_scale = 1.5f; break;
        case 2: player.attack_scale = 1.2f; break;
        case 1: player.attack_scale = 1; break;
        case 0: player.attack_scale = 0.95f; break;
        }
    }
    if (player.card_gain_lock) {
        player.card_gain_scale = 0;
        --player.card_gain_lock;
    }
}

__forceinline void ApplyWeather(CharacterEx& player) {
    if (!player.weather_immunity) {
        switch (player.weather) {
        case 1:
            player.spell_scale = 1.25f;
            break;
        case 2:
            player.card_gain_scale *= 2;
            break;
        case Character::kSkillChain:
            if (player.action <= 499 || player.action >= 600) {
                player.skill_used[0] = 0;
                player.skill_used[1] = 0;
                player.skill_used[2] = 0;
                player.skill_used[3] = 0;
                player.skill_used[4] = 0;
                player.skill_chain_count = 0;
            }
            break;
        case 4:
            player.skill_scale = 1.25f;
            break;
        case Character::kGrazeStrikes:
            player.can_graze_strikes = 1;
            break;
        case 6:
            player.life_drain = 0.5f;
            break;
        case 7:
            player.card_drain = 0.5f;
            break;
        case 8:
            player.break_wrong_guard = 1;
            break;
        case 9:
            player.max_skills = true;
            break;
        case 16:
            player.counter_on_first_hit = 1;
            break;
        case 11:
            player.hide_cards = true;
            if (!player.hand_reshuffled) {
                player.hand_reshuffled = 1;
                player.ReshuffleHand();
            }
            break;
        case 12:
            UpdateDistance(player);
            break;
        case 13:
            player.stagger_scale = 0;
            player.guard_lock = 1;
            break;
        case 14:
            UpdateHealing(player);
            break;
        case 17:
            UpdateAltitude(player);
            break;
        case 18:
            player.weather_bounce = 1;
            break;
        }
    }
}

__forceinline void ApplyItems(CharacterEx& player) {
    if (player.grayscale_time > 0) {
        --player.grayscale_time;
        player.time_stop = 2;
        if (player.opponent->render_mode != kGrayscale) {
            player.opponent->render_mode = kGrayscale;
        }
        if (player.grayscale_time <= 0) {
            player.grayscale_time = 0;
            player.opponent->render_mode = kNormal;
        }
    }
    if (player.spirit_recovery_time > 0) {
        if (static_cast<int>(player.spirit_recovery_time) % 15 == 0) {
            player.CreateEffect(155, player.position.x, player.position.y, player.direction, 1);
        }
        if (static_cast<int>(player.spirit_recovery_time) % 10 == 0) {
            player.CreateEffect(154, player.position.x, player.GroundHeight(),
                                player.direction, -1);
        }
        player.spirit += 10;
        --player.spirit_recovery_time;
        if (player.spirit > player.max_spirit) {
            player.spirit = player.max_spirit;
        }
    }
    // All four tiers write the same multiplier. SetHorizontalSpeed applies
    // the tier-dependent addition when an action chooses its initial speed.
    if (player.speed_bonus == 1) {
        player.horizontal_scale = 1;
    }
    if (player.speed_bonus == 2) {
        player.horizontal_scale = 1;
    }
    if (player.speed_bonus == 3) {
        player.horizontal_scale = 1;
    }
    if (player.speed_bonus >= 4) {
        player.horizontal_scale = 1;
    }
    if (!player.weather_immunity && player.weather == Character::kExtraAirMove) {
        player.horizontal_scale = 1.4f;
    }
    player.attack_scale *= player.power_level * 0.1f + 1;
    player.defense_scale *= player.power_level * 0.075f + 1;
    if (player.armor_level == 1) {
        player.defense_scale *= 0.97f;
    }
    if (player.armor_level == 2) {
        player.defense_scale *= 0.93f;
    }
    if (player.armor_level == 3) {
        player.defense_scale *= 0.88f;
    }
    if (player.armor_level >= 4) {
        player.defense_scale *= 0.8f;
    }
    if (player.yellow_tint_time > 0) {
        player.stagger_scale *= 0.5f;
        if (player.render_mode == kNormal) {
            player.render_mode = kColor;
        }
        player.mode_color.green = player.mode_color.red =
            static_cast<unsigned char>(64 - Cos(player.yellow_tint_time * 8.0f) * 64);
        player.mode_color.blue = 0;
        if (--player.yellow_tint_time <= 0) {
            player.render_mode = kNormal;
            player.yellow_tint_time = 0;
        }
    }
    player.recoil_x -= player.guard_push;
    player.guard_push -= 1;
    if (player.guard_push < 0) {
        player.guard_push = 0;
    }
    // The item is already active while its activation animation plays.
    if (player.rainbow_time > 0) {
        if (player.strike_immunity < 2) {
            player.strike_immunity = 1;
        }
        if (player.projectile_immunity < 2) {
            player.projectile_immunity = 1;
        }
        player.horizontal_scale *= 1.2f;
        if (player.horizontal_scale >= 2) {
            player.horizontal_scale = 2;
        }
        ++player.spirit_recovery_time;
        if (player.action != 691) {
            --player.rainbow_time;
        }
        if (player.render_mode == kNormal) {
            player.render_mode = kColor;
        }
        ApplyHue(player.mode_color, g_BattleFrame * 6 % 360);
        if (player.rainbow_time <= 0) {
            player.render_mode = kNormal;
            player.rainbow_level = 0;
        }
    }
}

} // namespace

void CharacterEx::UpdateState() {
    UpdateStatus(*this);
    // The player side of story mode gets a separate recovery window.
    if (control_mode == 0 && opponent->control_mode == kStoryOpponent) {
        if (action >= kFirstWakeup && action <= kLastWakeup) {
            story_immunity = 60;
            limit = 100;
        }
        if ((action == 70 && ((sequence == 0 && sequence_time >= 18) || sequence > 0)) ||
            (action >= kRecoverForward && action <= kRecoverBack)) {
            if (sequence == 0) {
                story_immunity = 60;
                limit = 100;
            }
        }
        if (story_immunity > 0) {
            --story_immunity;
            strike_immunity = 2;
            projectile_immunity = 2;
        }
        if (airborne) {
            if (action == kFalling) {
                TurnKeepingSpeed();
            }
            clamp_vertical = false;
            air_moves = 0;
            if (IsHit()) {
                if (position.y < -600 && hp > 0) {
                    RestartFall(*this);
                    return;
                }
                if (hp <= 0) {
                    if (position.y < -600) {
                        position.y = -600;
                    }
                    if (sequence_time >= 300) {
                        RestartFall(*this);
                        knocked_out = 0;
                        round_ready = true;
                        return;
                    }
                }
            } else {
                Hover(*this);
            }
        }
    }

    UpdateLimitAndParticles(*this);
    ResetModifiers(*this);
    ApplyWeather(*this);
    ApplyItems(*this);
}
