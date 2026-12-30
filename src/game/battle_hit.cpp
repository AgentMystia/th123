#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "battle/practice.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"

namespace {

typedef CharacterFrameData Frame;

__forceinline int LaunchAction(Frame* frame) {
    if (frame->air_hit_action == 70)
        return 71;
    return frame->air_hit_action;
}

} // namespace

void CBattleManagerBase::ApplyHit(AttackObject* attacker, Character* target) {
    Frame* frame = attacker->snapshot.frame;
    bool counter = false;
    if (!target->IsHit() && !target->limit_delay)
        ResetCombo(attacker->controller, target);
    if (target->stagger_scale != 0) {
        if (attacker->snapshot.frame->attack_flags & Frame::kIgnoreArmor) {
            target->stagger += static_cast<short>(frame->stagger_damage * target->stagger_scale);
        } else if (!(target->attack_frame->frame_flags & Frame::kFullArmor)) {
            if (target->attack_frame->frame_flags & Frame::kHalfArmor)
                target->stagger +=
                    static_cast<short>(frame->stagger_damage * target->stagger_scale * 0.5);
            else
                target->stagger +=
                    static_cast<short>(frame->stagger_damage * target->stagger_scale);
        }
    }

    // Armor can absorb the reaction without absorbing the damage.
    int action = -1;
    char level = frame->hit_level;
    if (target->stagger >= 100) {
        attacker->collision = AttackObject::kHitContact;
        target->stagger = 0;
        target->limit += static_cast<short>(frame->limit * attacker->controller->limit_scale);
        target->limit_delay = 0;
        attacker->controller->combo_limit = target->limit;
        target->Reset();

        bool vulnerable = (target->attack_frame->frame_flags & Frame::kCounterVulnerable) ||
                          (target->counter_on_first_hit && !attacker->controller->combo_hits);
        if (GameMode() == kPracticeMode && !g_PracticeSettings->counter_hit &&
            !attacker->controller->combo_hits)
            vulnerable = true;
        if (attacker->forced_counters > 0 && !attacker->controller->combo_hits) {
            counter = true;
            ++level;
            if (level > 3)
                level = 3;
            --attacker->forced_counters;
        } else if ((attacker->snapshot.frame->attack_flags & Frame::kCanCounter) && vulnerable) {
            counter = true;
            ++level;
            if (level > 3)
                level = 3;
        }

        if (target->hp > 0 && target->limit < 100) {
            if (static_cast<bool>(target->OnGround() & !target->airborne) &&
                !(target->attack_frame->frame_flags & Frame::kAirborne)) {
                if (frame->ground_hit_action) {
                    if (counter) {
                        if (frame->ground_hit_action == 71)
                            action = 74;
                        else if (frame->ground_hit_action == 73)
                            action = 88;
                        else
                            action = frame->ground_hit_action;
                        // This exit lets VC8 share the two counter reactions.
                        goto reactionChosen;
                    }
                    action = frame->ground_hit_action;
                } else if (target->attack_frame->frame_flags & Frame::kStanding) {
                    if (attacker->snapshot.frame->attack_flags & Frame::kHighReaction)
                        action = static_cast<unsigned short>(56 + level);
                    else
                        action = static_cast<unsigned short>(50 + level);
                } else if (target->attack_frame->frame_flags & Frame::kCrouching) {
                    action = static_cast<unsigned short>(62 + level);
                }
            } else if (frame->air_hit_action) {
                if (counter) {
                    if (frame->air_hit_action == 71)
                        action = 74;
                    else if (frame->air_hit_action == 73)
                        action = 88;
                    else
                        action = frame->air_hit_action;
                } else {
                    action = frame->air_hit_action;
                }
            } else {
                action = 70;
            }
        } else {
            action = LaunchAction(frame);
        }
    } else {
        attacker->collision = AttackObject::kArmoredHit;
        target->limit += static_cast<short>(frame->limit * attacker->controller->limit_scale);
        target->unknown_19c = 15;
        attacker->controller->combo_limit = target->limit;
        target->limit_delay = 20;
    }

reactionChosen:
    // At level two the game spawns one extra effect after the loop.
    if (!target->IsHit()) {
        for (int i = 0; i <= level && i < 3; ++i)
            CreateContactEffect(201, target->direction);
        if (level >= 2)
            CreateContactEffect(201, target->direction);
    }
    attacker->collision_limit = attacker->snapshot.collision_limit - 1;
    attacker->hit_stop = frame->attacker_hit_stop;
    target->hit_stop = frame->defender_hit_stop;

    short damage;
    if (counter) {
        attacker->controller->combo_flags |= 0x20;
        target->knockback.x = frame->knockback_x * 1.5;
        target->knockback.y = frame->knockback_y * 1.5;
        if (g_WeatherId == 16) {
            g_WeatherTimer = g_WeatherTimer * 3 / 4;
            target->recovery_delay =
                static_cast<short>(frame->recovery_delay * 2 * attacker->controller->combo_rate);
        } else {
            target->recovery_delay =
                static_cast<short>(frame->recovery_delay * 3 / 2 *
                                   attacker->controller->combo_rate);
        }
        damage = attacker->Damage() * 4 / 3;
        damage = static_cast<short>(damage * attacker->counter_damage_scale);
        CreateContactEffect(54, attacker->direction);
    } else {
        target->knockback.x = frame->knockback_x;
        target->knockback.y = frame->knockback_y;
        target->recovery_delay =
            static_cast<short>(frame->recovery_delay * attacker->controller->combo_rate);
        damage = attacker->Damage();
    }

    short gain = static_cast<short>(frame->hit_card_gain * attacker->controller->card_gain_scale);
    attacker->controller->AddCardGauge(gain);
    if (attacker->controller->card_drain > 0)
        card_delta[target->player_index] -=
            static_cast<short>(attacker->controller->card_drain * gain);
    else
        target->AddCardGauge(damage / 20);

    ++attacker->controller->combo_hits;
    attacker->controller->combo_rate *=
        ((1000.0 - frame->rate) * attacker->controller->rate_scale + frame->rate) / 1000.0;
    attacker->controller->combo_flags |= frame->combo_flags;
    attacker->controller->combo_damage += damage;
    const float& drain = attacker->controller->life_drain;
    if (drain > 0) {
        hp_delta[attacker->controller->player_index] += static_cast<short>(damage * drain);
    }
    if (target->controller->damage_reflection > 0) {
        float amount = damage;
        hp_delta[attacker->controller->player_index] -=
            static_cast<short>(amount * target->controller->damage_reflection);
    }
    target->accumulated_damage += static_cast<int>(damage * target->damage_accumulation_scale);
    if (!target->knockout_snapshot) {
        target->hp -= damage;
        if (target->hp <= 0) {
            target->hp = 0;
            KnockOut(target);
            action = LaunchAction(frame);
        }
    }
    if (attacker->collision != AttackObject::kArmoredHit || target->hp <= 0)
        target->FaceOpponent();
    if (static_cast<short>(action) >= 0)
        target->SetAction(action);
    CreateContactEffect(frame->hit_effect, attacker->direction);
    ResetOverlap();
    PlaySystemSound(frame->hit_sound);
}
