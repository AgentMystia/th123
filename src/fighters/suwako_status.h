#pragma once

#include "battle/environment.h"
#include "core/random.h"
#include "fighters/story_defense.h"
#include "fighters/suwako.h"
#include "sound/track.h"

namespace suwako_update {

__forceinline void RollBonusCondition(Suwako& fighter) {
    if (fighter.skill_levels[11] > 0) {
        fighter.bonus_condition = RandomRange(4) + 1;
    }
}

__forceinline void StoryDefense(Suwako& fighter) {
    if (fighter.cards == 1 && fighter.hp <= 0 && fighter.hand[0].id >= 16 && fighter.hand[0].id <= 19) {
        FadeStageTrack(2000, 0);
    }
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
            story::ApplyArmor(fighter, 0.25f, 2, 3, 5);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            story::ApplyArmor(fighter, 0.25f, 1, 4, 8);
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            story::ApplyArmor(fighter, 0.25f, 1, 3, 4.5f);
            break;
        case 12:
        case 13:
        case 14:
        case 15:
            story::ApplyArmor(fighter, 0.25f, 1, 6, 6);
            break;
        case 16:
        case 17:
        case 18:
        case 19:
            fighter.OverrideCameraY(true, (fighter.opponent->position.y + fighter.position.y) * 0.5f);
            fighter.guard_lock = 2;
            fighter.defense_scale = 0.4f;
            fighter.damage_accumulation_scale = 1;
            fighter.stagger_scale = 0;
            fighter.story_armor_icon = 1;
            break;
        }
    }
    RollBonusCondition(fighter);
    if (fighter.story_armor_state == 1) {
        if (fighter.accumulated_damage >= fighter.max_hp && !fighter.knocked_out) {
            story::StartBreak(fighter);
            if (fighter.cards >= 1) {
                switch (fighter.hand[0].id) {
                case 0:
                case 1:
                case 2:
                case 3:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 8:
                case 9:
                case 10:
                case 11:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 12:
                case 13:
                case 14:
                case 15:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 16:
                case 17:
                case 18:
                case 19:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                }
            }
        }
        if (fighter.hp <= 0) {
            fighter.story_armor_state = 2;
        }
    }
    story::UpdateBreak(fighter);
}

// Unlike the usual guard spark, object 998 receives all three parameters.
__forceinline void GuardEffect(Suwako& fighter) {
    if (fighter.action > Character::kLastHit && fighter.action < 159 && !fighter.guard_effect_active) {
        fighter.guard_effect_active = 1;
        float params[3] = {0, 0, 0};
        if (fighter.action > Character::kLastHit && fighter.action < 154) {
            fighter.Spawn(998, fighter.position.x + 40 * fighter.direction, fighter.position.y + 58,
                          fighter.direction, 1, params, 3);
        }
        if (fighter.action > 153 && fighter.action < 158) {
            fighter.Spawn(998, fighter.position.x + 40 * fighter.direction, fighter.position.y + 148,
                          fighter.direction, 1, params, 3);
        }
        if (fighter.action == Character::kAirGuardAction) {
            fighter.Spawn(998, fighter.position.x + 50 * fighter.direction, fighter.position.y + 121,
                          fighter.direction, 1, params, 3);
        }
    }
}

__forceinline void SpawnStatusEffect(Suwako& fighter, int id, float variant, float height) {
    if (g_BattleFrame % 10 == 0) {
        float params[3] = {0, 0, variant};
        fighter.Spawn(id, fighter.opponent->position.x + 75.0f - static_cast<float>(RandomRange(150)),
                      fighter.opponent->position.y + height + static_cast<float>(RandomRange(100)),
                      1 - 2 * (RandomRange(100) > 50), 1, params, 3);
    }
}

__forceinline void UpdateCurse(Suwako& fighter) {
    if (fighter.curse_time > 0) {
        float level = 0;
        if (fighter.skill_levels[3]) {
            level = fighter.skill_levels[3];
        }
        if (fighter.skill_levels[7]) {
            level = fighter.skill_levels[7];
        }
        switch (fighter.curse_type) {
        case 1:
            fighter.opponent->defense_scale *= level * 0.05f + 1.1f;
            SpawnStatusEffect(fighter, 825, 4, 75);
            break;
        case 2:
            SpawnStatusEffect(fighter, 825, 5, 75);
            fighter.break_wrong_guard = 1;
            break;
        case 3:
            SpawnStatusEffect(fighter, 825, 6, 75);
            fighter.damage_reflection = level * 0.1f + 0.1f;
            break;
        }
        if (--fighter.curse_time <= 0) {
            fighter.curse_type = 0;
            fighter.curse_time = 0;
        }
    } else {
        fighter.curse_type = 0;
    }
}

// Skill 111 grants a timed attack bonus while the opponent performs the
// selected action. The orbiting indicators are created once per activation.
__forceinline void UpdateAttackBonus(Suwako& fighter) {
    if (fighter.skill_levels[11] > 0) {
        fighter.bonus_orbs_fast = false;
        if (!fighter.bonus_orbs_active) {
            for (float i = 0; i < 3; ++i) {
                float params[3] = {i * 120, 100, 5};
                fighter.Spawn(827, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                              fighter.direction, 1, params, 3);
            }
            fighter.bonus_orbs_active = true;
        }

        const int duration = (fighter.skill_levels[11] + 2) * 20;
        switch (fighter.bonus_condition) {
        case 1:
            if (fighter.opponent->action >= 143 && fighter.opponent->action <= 145) {
                fighter.attack_bonus_time = duration;
            }
            break;
        case 2:
            if (fighter.opponent->IsGuarding()) {
                fighter.attack_bonus_time = duration;
            }
            break;
        case 3:
            if (fighter.opponent->action >= 300) {
                fighter.attack_bonus_time = duration;
            }
            break;
        case 4:
            if (fighter.opponent->action >= 200 && fighter.opponent->action <= 226) {
                fighter.attack_bonus_time = duration;
            }
            break;
        }

        if (fighter.attack_bonus_time > 0) {
            if (--fighter.attack_bonus_time < 0) {
                fighter.attack_bonus_time = 0;
            }
            fighter.attack_scale *= fighter.skill_levels[11] * 0.1f + 1.1f;
            SpawnStatusEffect(fighter, 827, 4, 50);
        }
    } else {
        fighter.bonus_condition = 0;
        fighter.attack_bonus_time = 0;
        fighter.bonus_orbs_fast = false;
    }
}

} // namespace suwako_update
