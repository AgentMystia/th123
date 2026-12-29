#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/alice.h"
#include "fighters/story_defense.h"
#include "input/progress.h"
#include "sound/track.h"

namespace alice_update {

using namespace action_update;

__forceinline void LoneDoll(Alice& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence == 1 && fighter.sequence_time > fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 30;
            break;
        case 2:
            fighter.action_data[0] = 45;
            break;
        case 1:
            fighter.action_data[0] = 60;
            break;
        case 0:
            fighter.action_data[0] = 120;
            break;
        }
        fighter.PlayCharacterSound(2);
        float parameters[] = {-45.0f - RandomRange(90), RandomRange(60) * 0.1f + 7, 0};
        fighter.Spawn(900, fighter.position.x + 0, fighter.position.y + 100, fighter.direction,
                      -1, parameters, 3);
    }
}

// Draw the particle on a ring about the animation's effect point. All
// three draws are also passed on to the object as its launch parameters.
__forceinline void GatherParticle(Alice& fighter) {
    float parameters[] = {static_cast<float>(RandomRange(360)), RandomRange(400) + 200.0f,
                          static_cast<float>(RandomRange(7))};
    fighter.Spawn(970,
                  fighter.position.x + fighter.direction *
                      (Cos(-parameters[0]) * parameters[1] + fighter.attack_frame->effect_x),
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-parameters[0]) * parameters[1],
                  fighter.direction, 1, parameters, 3);
}

// Stop gathering thirty ticks before the launch sequence.
__forceinline bool GatherDolls(Alice& fighter, short start, int timer) {
    if (fighter.sequence == start && fighter.sequence_time % 2 == 0) {
        GatherParticle(fighter);
    }
    if (fighter.sequence == start + 1) {
        if (fighter.sequence_time % 2 == 0 &&
            fighter.sequence_time <= fighter.action_data[timer] - 30) {
            GatherParticle(fighter);
        }
        if (fighter.sequence_time >= fighter.action_data[timer]) {
            fighter.NextSequence();
            return true;
        }
    }
    return false;
}

__forceinline bool GatherOnGround(Alice& fighter, int timer) {
    fighter.CheckLedge();
    if (GatherDolls(fighter, 0, timer)) {
        return true;
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= fighter.action_data[timer]) {
        fighter.NextSequence();
        return true;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        if (timer == 1) {
            fighter.action_data[0] = 0;
            fighter.action_data[1] = 0;
        }
    }
    return false;
}

__forceinline void StoryVolley(Alice& fighter) {
    if (GatherOnGround(fighter, 0)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 120;
            fighter.action_values[0] = 10;
            fighter.action_values[1] = 10;
            break;
        case 2:
            fighter.action_data[0] = 120;
            fighter.action_values[0] = 8;
            fighter.action_values[1] = 8;
            break;
        case 1:
            fighter.action_data[0] = 150;
            fighter.action_values[0] = 6;
            fighter.action_values[1] = 8;
            break;
        case 0:
            fighter.action_data[0] = 180;
            fighter.action_values[0] = 4;
            fighter.action_values[1] = 7;
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 180;
            break;
        case 2:
            fighter.action_data[0] = 180;
            break;
        case 1:
            fighter.action_data[0] = 180;
            break;
        case 0:
            fighter.action_data[0] = 180;
            break;
        }
        fighter.PlayCharacterSound(2);
        for (float i = 0; i < fighter.action_values[0]; ++i) {
            float parameters[] = {-60.0f - RandomRange(120),
                                  RandomRange(static_cast<unsigned int>(
                                      fighter.action_values[1] * 10)) * 0.1f + 7, 0};
            fighter.Spawn(900, fighter.position.x + 0, fighter.position.y + 100, fighter.direction,
                          -1, parameters, 3);
        }
    }
}

__forceinline void StoryShot(Alice& fighter) {
    if (GatherOnGround(fighter, 0)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            break;
        case 2:
            fighter.action_data[0] = 90;
            break;
        case 1:
            fighter.action_data[0] = 120;
            break;
        case 0:
            fighter.action_data[0] = 180;
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 120;
            break;
        case 2:
            fighter.action_data[0] = 120;
            break;
        case 1:
            fighter.action_data[0] = 120;
            break;
        case 0:
            fighter.action_data[0] = 120;
            break;
        }
        fighter.PlayCharacterSound(22);
        float parameters[] = {0, 0, 9};
        fighter.Spawn(910, fighter.position.x + 0, fighter.position.y + 100,
                      fighter.direction, -1, parameters, 3);
    }
}

__forceinline void StoryRing(Alice& fighter, float* parameters, int ring, int spacing,
                               float speed) {
    for (float i = 0; i < fighter.action_values[ring]; ++i) {
        parameters[0] = i * 360 / fighter.action_values[spacing];
        parameters[1] = 0;
        parameters[2] = 0;
        parameters[3] = fighter.action_values[3] * speed;
        fighter.Spawn(920, fighter.position.x + 0, fighter.position.y + 100,
                      ring == 0 ? fighter.direction : -fighter.direction, -1, parameters, 4);
    }
}

__forceinline void LaunchRings(Alice& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 90;
        fighter.action_values[1] = 10;
        fighter.action_values[0] = 12;
        fighter.action_values[2] = 16;
        fighter.action_values[3] = 7;
        break;
    case 2:
        fighter.action_data[0] = 90;
        fighter.action_values[1] = 8;
        fighter.action_values[0] = 10;
        fighter.action_values[2] = 12;
        fighter.action_values[3] = 7;
        break;
    case 1:
        fighter.action_data[0] = 90;
        fighter.action_values[1] = 8;
        fighter.action_values[0] = 10;
        fighter.action_values[2] = 6;
        fighter.action_values[3] = 7;
        break;
    case 0:
        fighter.action_data[0] = 90;
        fighter.action_values[1] = 6;
        fighter.action_values[0] = 8;
        fighter.action_values[2] = 0;
        fighter.action_values[3] = 7;
        break;
    }
    fighter.PlayCharacterSound(22);
    float parameters[4];
    StoryRing(fighter, parameters, 0, 0, 2);
    StoryRing(fighter, parameters, 1, 1, 1);
    // The third ring keeps the angular spacing of the second.
    StoryRing(fighter, parameters, 2, 1, 3);
}

__forceinline void AirRings(Alice& fighter) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (GatherDolls(fighter, 2, 0)) {
        return;
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
    }
    if (fighter.sequence == 5 && fighter.sequence_time >= fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = RandomRange(20) * 0.1f - 10;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, 3)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            break;
        case 2:
            fighter.action_data[0] = 60;
            break;
        case 1:
            fighter.action_data[0] = 60;
            break;
        case 0:
            fighter.action_data[0] = 60;
            break;
        }
    }
    if (EnteredSequence(fighter, 5)) {
        LaunchRings(fighter);
    }
    if (EnteredSequence(fighter, 7)) {
        fighter.SetAction(731);
        fighter.Stop();
    }
}

__forceinline void SwitchSides(Alice& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(730);
        fighter.SetSequence(2);
        return;
    }
    if (fighter.sequence >= 1) {
        fighter.speed.x = (fighter.action_values[1] - fighter.position.x) *
                          fighter.direction * 0.05f;
        fighter.speed.y = (fighter.action_values[0] - fighter.position.y) * 0.05f;
        if (fighter.sequence_time >= 30) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        if (fighter.position.y > fighter.GroundHeight()) {
            fighter.action_data[0] = 0;
            fighter.action_values[0] = RandomRange(250) + 50.0f;
            if (fighter.position.x > 640) {
                fighter.action_values[1] = RandomRange(480) + 100.0f;
            } else {
                fighter.action_values[1] = 1180.0f - RandomRange(480);
            }
        } else {
            fighter.action_data[0] = 0;
            fighter.action_values[0] = RandomRange(100) + 150.0f;
            if (fighter.position.x > 640) {
                fighter.action_values[1] = RandomRange(480) + 100.0f;
            } else {
                fighter.action_values[1] = 1180.0f - RandomRange(480);
            }
        }
        if (fighter.position.x > fighter.action_values[1]) {
            fighter.direction = -1;
        } else {
            fighter.direction = 1;
        }
    }
}

__forceinline void TwinDolls(Alice& fighter) {
    if (GatherOnGround(fighter, 1)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.action_data[1] = 90;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.action_data[1] = 240;
        fighter.PlayCharacterSound(2);
        float parameters[] = {0, 580, 0};
        fighter.Spawn(930, fighter.position.x + 0, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
        parameters[0] = 180;
        fighter.Spawn(930, fighter.position.x + 0, fighter.position.y + 100, -fighter.direction,
                      1, parameters, 3);
    }
}

__forceinline void BeginStoryCard(Alice& fighter, bool restore, bool armor) {
    fighter.story_card_captured = true;
    fighter.ShowStoryCard(-1);
    fighter.SetSpellBackground(2, -1);
    fighter.accumulated_damage = 0;
    if (restore) {
        fighter.RestoreHealth();
    }
    fighter.flag_868 = true;
    fighter.counters[4] = 0;
    fighter.counters[story::kStep] = 1;
    fighter.counters[1] = 0;
    fighter.counters[0] = 0;
    fighter.PlayCommonSound(23);
    if (armor) {
        fighter.story_armor_state = 1;
        fighter.story_armor_icon = 1;
        if (!restore) {
            fighter.story_countdown = 60;
            fighter.story_countdown_start = 60;
        }
        float parameters[] = {0, 0, 0};
        fighter.Spawn(restore ? 1201 : 1203, 180, 130, 1, 2, parameters, 3);
        parameters[2] = 1;
        fighter.Spawn(1202, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, -1, parameters, 3);
        if (!restore) {
            parameters[0] = 0;
            parameters[1] = 0;
            parameters[2] = 5;
            fighter.Spawn(940, fighter.position.x, fighter.position.y,
                          fighter.direction, -1, parameters, 3);
            fighter.PlayCharacterSound(37);
        }
    }
}

__forceinline void FinishStoryCard(Alice& fighter) {
    if (fighter.sequence == 1) {
        if (fighter.sequence_time == 60) {
            float parameters[] = {1, 0, 0};
            fighter.Spawn(1250, 0, 0, 1, 2, parameters, 3);
        }
        if (fighter.sequence_time == 240) {
            GetGameProgress()->CompleteStoryCard(fighter.opponent->character_id,
                                                  fighter.character_id, fighter.hand[0].id,
                                                  fighter.story_time);
            fighter.story_card_captured = false;
            fighter.knocked_out = 3;
            FadeStageTrack(3000, 0);
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(752);
    }
}

__forceinline void StoryEntrance(Alice& fighter, bool opponent) {
    if (fighter.sequence <= 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.PlayCommonSound(30);
            fighter.SetSequence(3);
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
            fighter.position.x = opponent ? 800.0f : 480.0f;
        }
        if (opponent) {
            if (fighter.position.x < 800) {
                fighter.position.x = 800;
            }
        } else if (fighter.position.x > 480) {
            fighter.position.x = 480;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(opponent ? Character::kStoryIdle : Character::kIdle);
    }
}

} // namespace alice_update
