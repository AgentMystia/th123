#pragma once

#include "battle/screen_fade.h"
#include "core/sound.h"
#include "fighters/suwako_story.h"
#include "sound/track.h"

namespace suwako_update {

__forceinline void SetFinalPattern(Suwako& fighter, int delay, int interval, float spread) {
    fighter.action_data[1] = delay;
    fighter.action_data[2] = interval;
    if (spread) {
        fighter.action_values[0] = spread;
    }
}

__forceinline void FinalDifficulty(Suwako& fighter, bool shooting) {
    switch (g_Difficulty) {
    case 3:
        SetFinalPattern(fighter, 120, 3, shooting ? 520.0f : 0);
        break;
    case 2:
        SetFinalPattern(fighter, 150, 5, shooting ? 360.0f : 0);
        break;
    case 1:
        SetFinalPattern(fighter, 180, 10, shooting ? 180.0f : 0);
        break;
    case 0:
        SetFinalPattern(fighter, 210, 15, shooting ? 135.0f : 0);
        break;
    }
}

__forceinline void Story750(Suwako& fighter) {
    fighter.airborne = true;
    if (!fighter.sequence && !fighter.action_data[0]) {
        if (fighter.sequence_time == 30) {
            FadeIn(static_cast<unsigned long>(-1), 120);
        }
        if (fighter.sequence_time == 150) {
            PlayStageTrack("data/bgm/st36.ogg");
            fighter.knocked_out = 0;
            fighter.round_ready = true;
            fighter.story_card_captured = true;
            fighter.ShowStoryCard(-1);
            fighter.SetSpellBackground(0, -1);
            fighter.accumulated_damage = 0;
            fighter.RestoreHealth();
            fighter.flag_868 = true;
            fighter.counters[4] = 0;
            fighter.counters[story::kStep] = 1;
            fighter.counters[1] = 0;
            fighter.counters[story::kTimer] = 0;
            fighter.counters[0] = 0;
            fighter.PlayCommonSound(23);
            fighter.story_countdown = 60;
            fighter.story_countdown_start = 60;
            float params[3] = {0, 0, 0};
            fighter.Spawn(1203, 180, 130, 1, 3, params, 3);
            FinalDifficulty(fighter, false);
        }
        if (fighter.sequence_time == 210) {
            fighter.SetAction(759);
            float params[3] = {0, 0, 0};
            fighter.Spawn(949, fighter.position.x, fighter.position.y, fighter.direction, 1, params, 3);
        }
    }
    AdvanceOrIdle(fighter);
}

__forceinline void EndCountdown(Suwako& fighter) {
    float params[3] = {0, 0, 5};
    fighter.Spawn(1203, 320, 240, 1, 2, params, 3);
}

__forceinline void FinalShot(Suwako& fighter, float* params) {
    fighter.Spawn(940, fighter.position.x + Cos(-params[0]) * 100 * fighter.direction,
                  fighter.position.y + 100 + Sin(-params[0]) * 100, fighter.direction, 1, params, 4);
}

__forceinline void Story758(Suwako& fighter) {
    fighter.story_card_captured = false;
    if (fighter.sequence == 1) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y += 0.1f;
        if (fighter.sequence_time == 60) {
            float params[3] = {1, 0, 0};
            fighter.Spawn(1250, 0, 0, 1, 2, params, 3);
        }
        if (fighter.sequence_time == 60) {
            fighter.knocked_out = 3;
            FadeStageTrack(3000, 0);
        }
    }
    AdvanceOrIdle(fighter);
}

__forceinline void Story759(Suwako& fighter) {
    if (fighter.story_countdown <= 0) {
        EndCountdown(fighter);
        fighter.SetAction(758);
        return;
    }
    if (fighter.sequence == 1) {
        if (!fighter.sequence_time) {
            fighter.TurnKeepingSpeed();
            if (fighter.position.x <= 640) {
                fighter.action_values[0] = 640.0f + RandomRange(320);
                fighter.action_values[1] = 200.0f + RandomRange(200);
            } else {
                fighter.action_values[0] = 640.0f - RandomRange(320);
                fighter.action_values[1] = 200.0f + RandomRange(200);
            }
        }
        if (fighter.sequence_time >= fighter.action_data[1] && fighter.opponent->hp > 0) {
            fighter.SetAction(751);
            return;
        }
        fighter.speed.x = (fighter.action_values[0] - fighter.position.x) * 0.04f * fighter.direction;
        fighter.speed.y = (fighter.action_values[1] - fighter.position.y) * 0.04f;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.TurnKeepingSpeed();
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[1] = 90;
            break;
        case 2:
            fighter.action_data[1] = 90;
            break;
        case 1:
            fighter.action_data[1] = 90;
            break;
        case 0:
            fighter.action_data[1] = 90;
            break;
        }
    }
}

__forceinline void Story770(Suwako& fighter) {
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.story_card_captured = true;
        fighter.ShowStoryCard(-1);
        fighter.SetSpellBackground(0, -1);
        fighter.accumulated_damage = 0;
        fighter.RestoreHealth();
        fighter.flag_868 = true;
        fighter.counters[4] = 0;
        fighter.counters[story::kStep] = 1;
        fighter.counters[1] = 0;
        fighter.counters[story::kTimer] = 0;
        fighter.counters[0] = 0;
        fighter.PlayCommonSound(23);
        fighter.story_armor_state = 1;
        fighter.story_armor_icon = 1;
        float params[3] = {0, 0, 0};
        fighter.Spawn(1201, 180, 130, 1, 2, params, 3);
        params[2] = 1;
        fighter.Spawn(1202, fighter.position.x, fighter.position.y + 100, fighter.direction, -1, params,
                      3);
    }
}

__forceinline bool ReadyForTransition(Suwako& fighter) {
    return fighter.sequence_time >= 60 && (fighter.opponent->action == Character::kIdle ||
                                           fighter.opponent->action == Character::kStoryIdle);
}

__forceinline void Story771(Suwako& fighter) {
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.action_values[0] += 0.1f;
        if (fighter.sequence_time % 5 == 0) {
            fighter.ShakeCamera(fighter.action_values[0]);
        }
    }
    if (!fighter.sequence && ReadyForTransition(fighter)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 0) && !fighter.sequence_time) {
            float params[3] = {0, 0, 3};
            fighter.Spawn(970, 0, fighter.position.y - 200, 1, 1, params, 3);
        }
        if (fighter.sequence_time % 2 == 0 && fighter.sequence_time <= 60) {
            GatherParticles(fighter);
        }
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.ShakeCamera(20);
        FadeOut(static_cast<unsigned long>(-1), 15);
    }
    if (fighter.sequence != 4) {
        return;
    }
    if (fighter.sequence_time == 20) {
        fighter.opponent->SetAction(Character::kIdle);
        fighter.opponent->Stop();
        fighter.opponent->position.y = fighter.opponent->GroundHeight();
        fighter.opponent->position.x = 480;
        fighter.position.x = 800;
        fighter.direction = -1;
        fighter.position.y = fighter.GroundHeight();
        float params[3] = {0, 0, 4};
        fighter.Spawn(970, 0, 960, 1, -2, params, 3);
        params[2] = 2;
        fighter.Spawn(970, 640, 0, 1, -1, params, 3);
    }
    if (fighter.sequence_time == 60) {
        FadeIn(static_cast<unsigned long>(-1), 120);
    }
    if (fighter.sequence_time == 180) {
        fighter.NextSequence();
        fighter.knocked_out = 0;
        fighter.round_ready = true;
    }
}

__forceinline void StartFinale(Suwako& fighter, bool turn_opponent) {
    fighter.SetAction(750);
    fighter.action_data[0] = 0;
    fighter.position.y = 240;
    fighter.position.x = 800;
    fighter.direction = -1;
    fighter.opponent->SetAction(Character::kFalling);
    fighter.opponent->position.y = 240;
    fighter.opponent->position.x = 480;
    if (turn_opponent) {
        fighter.opponent->direction = 1;
    }
    fighter.opponent->Stop();
    if (!turn_opponent) {
        fighter.opponent->airborne = true;
    }
    float params[3] = {0, 0, 7};
    fighter.Spawn(970, 0, 0, 1, -2, params, 3);
    params[2] = 5;
    fighter.Spawn(970, 0, 0, 1, -2, params, 3);
}

__forceinline void Story772(Suwako& fighter) {
    AdvanceOrIdle(fighter);
    if (fighter.sequence) {
        return;
    }
    if (ReadyForTransition(fighter) && !fighter.action_data[0]) {
        fighter.action_data[0] = 1;
    }
    if (fighter.action_data[0] <= 0) {
        return;
    }
    ++fighter.action_data[0];
    if (fighter.action_data[0] == 60) {
        float params[3] = {0, 0, 3};
        fighter.Spawn(970, 0, 0, 1, -2, params, 3);
    }
    if (fighter.action_data[0] == 180) {
        FadeOut(static_cast<unsigned long>(-1), 50);
    }
    if (fighter.action_data[0] == 240) {
        fighter.opponent->airborne = true;
        fighter.airborne = true;
    }
    if (fighter.action_data[0] == 270) {
        StartFinale(fighter, true);
    }
}

__forceinline void Story773(Suwako& fighter) {
    if (fighter.Advance()) {
        StartFinale(fighter, false);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        FadeOut(static_cast<unsigned long>(-1), 15);
    }
}

__forceinline void StoryBrake(Suwako& fighter) {
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 0.75f);
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x += 0.75f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
}

__forceinline void Story788(Suwako& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (fighter.sequence == 6 && !fighter.frame_time) {
        if (fighter.frame == 5) {
            fighter.PlayCharacterSound(11);
            float params[3] = {0, 0, 7};
            ShotAtAnchor(fighter, 989, params, 3);
        }
        if (EnteredFrame(fighter, 12)) {
            fighter.ShakeCamera(10);
            float params[3] = {0, 0, 0};
            if (fighter.skill_levels[2] >= 1) {
                params[2] = 5;
            }
            fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, -1, params, 3);
            fighter.PlayCharacterSound(41);
        }
    }
}

__forceinline void Story795(Suwako& fighter) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= 0.3f;
        if (fighter.IsLanding()) {
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void EndStoryJump(Suwako& fighter, bool right) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.75;
        if (fighter.speed.x <= 0) {
            fighter.speed.x = 0;
            if (++fighter.action_data[0] >= 2) {
                fighter.NextSequence();
                fighter.speed.x = -5.0f;
                fighter.speed.y = 5.0f;
            }
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= 0.25;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            fighter.PlayCommonSound(30);
            fighter.position.x = right ? 800.0f : 480.0f;
            return;
        }
    }
    if (right) {
        story::AdvanceStory(fighter);
    } else {
        AdvanceOrIdle(fighter);
    }
}

} // namespace suwako_update
