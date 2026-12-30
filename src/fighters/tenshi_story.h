#pragma once

#include "background/manager.h"
#include "battle/environment.h"
#include "battle/screen_fade.h"
#include "core/math.h"
#include "core/random.h"
#include "core/sound.h"
#include "fighters/story_update.h"
#include "fighters/tenshi.h"
#include "fighters/tenshi_spells.h"

#include <cstdlib>

namespace tenshi_update {

using namespace action_update;

__forceinline void StoryPillarWave(Tenshi& fighter) {
    if (fighter.sequence == 1 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
        return;
    }
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
        float args[3] = {0, 0, 0};
        fighter.Spawn(900, fighter.position.x + 80 * fighter.direction,
                      fighter.position.y + 115, fighter.direction, 1, args, 3);
    }
}

__forceinline void StoryGroundSlam(Tenshi& fighter) {
    switch (fighter.sequence) {
    case 1:
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence_time >= 30 &&
            Square(fighter.position.x - fighter.opponent->position.x) <= 400) {
            fighter.Stop();
            fighter.NextSequence();
        }
        break;
    case 3:
        fighter.speed.y = -40;
        if (fighter.IsLanding()) {
            fighter.action_data[1] = 1;
            fighter.action_data[2] = static_cast<short>(fighter.position.x / 160);
            if (!fighter.unknown_918) {
                fighter.unknown_918 = true;
                float args[3] = {0, 0, 0};
                for (float i = 0; i < 8; ++i) {
                    args[2] = i;
                    fighter.Spawn(961, i * 160 + 80, 0, 1, -1, args, 3);
                }
            }
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.ShakeCamera(5);
            SpawnRockBurst(fighter, fighter.position.x, fighter.position.y, 8, 45, 20, 1);
            fighter.NextSequence();
        }
        break;
    case 4:
        fighter.position.y = fighter.GroundHeight();
        break;
    }
    if (fighter.action_data[1] >= 1) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        int range;
        int span;
#else
        int range = 0;
        int span = -1;
#endif
        switch (g_Difficulty) {
        case 3:
            range = 500;
            span = 7;
            break;
        case 2:
            range = 375;
            span = 7;
            break;
        case 1:
            range = 250;
            span = 6;
            break;
        case 0:
            range = 150;
            span = 2;
            break;
        }
        if (fighter.action_data[1] % 10 == 1 && fighter.action_data[3] <= span) {
            fighter.PlayCharacterSound(10);
            fighter.ShakeCamera(4);
            if (fighter.action_data[3] == 0) {
                fighter.unknown_890[fighter.action_data[2]] = 0;
            } else {
                const short& step = fighter.action_data[3];
                if (fighter.action_data[2] + fighter.action_data[3] <= 7) {
                    fighter.unknown_890[fighter.action_data[2] + step] =
                        static_cast<float>(RandomRange(range));
                }
                if (fighter.action_data[2] - step >= 0) {
                    fighter.unknown_890[fighter.action_data[2] - step] =
                        static_cast<float>(RandomRange(range));
                }
            }
            ++fighter.action_data[3];
        }
        ++fighter.action_data[1];
    }
    if (fighter.Advance()) {
        fighter.TurnKeepingSpeed();
        if (RandomRange(100) <= 50 && fighter.opponent->hp > 0) {
            fighter.SetAction(720);
            return;
        }
        fighter.SetAction(701);
        fighter.story_jump_speed.x = -5.0f - RandomRange(15);
        fighter.story_jump_speed.y = 10;
        fighter.story_jump_gravity = 0.6f;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.TurnKeepingSpeed();
        fighter.speed.x = fighter.story_jump_speed.x;
        fighter.speed.y = fighter.story_jump_speed.y;
        fighter.gravity.y = fighter.story_jump_gravity;
        fighter.sequence_time = 0;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.Stop();
    }
}

__forceinline void StorySwordSweep(Tenshi& fighter) {
    if (fighter.sequence == 1) {
        if (fighter.action_data[0] % 5 == 0 && fighter.action_values[0] <= 5) {
            float args[3] = {fighter.action_values[0], 0, 0};
            fighter.Spawn(920,
                          fighter.position.x +
                              (RandomRange(100) + 200.0f + 200 * fighter.action_values[0]) *
                                  fighter.direction,
                          -100, fighter.direction, 1, args, 3);
            args[0] = fighter.action_values[0] + 6;
            args[1] = 0;
            args[2] = 0;
            fighter.Spawn(920,
                          fighter.position.x -
                              (RandomRange(100) + 200.0f + 200 * fighter.action_values[0]) *
                                  fighter.direction,
                          -100, fighter.direction, 1, args, 3);
            fighter.action_values[0] += 1;
        }
        if (fighter.action_data[0] >= 120) {
            fighter.NextSequence();
            return;
        }
        ++fighter.action_data[0];
    }
    if (fighter.Advance()) {
        fighter.SetAction(731);
    }
}

__forceinline void StorySwordJump(Tenshi& fighter) {
    fighter.CheckLedge();
    if (fighter.Advance()) {
        fighter.TurnKeepingSpeed();
        fighter.SetAction(701);
        if (fighter.direction == 1) {
            if (fighter.position.x >= 480) {
                fighter.story_jump_speed.x = -5.0f - RandomRange(15);
            } else {
                fighter.story_jump_speed.x = RandomRange(10) + 10.0f;
            }
        } else {
            if (fighter.position.x <= 800) {
                fighter.story_jump_speed.x = -5.0f - RandomRange(15);
            } else {
                fighter.story_jump_speed.x = RandomRange(10) + 10.0f;
            }
        }
        fighter.story_jump_speed.y = 15;
        fighter.story_jump_gravity = 0.6f;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float args[3] = {-10, 20, 8};
        fighter.Spawn(920, fighter.position.x + 70 * fighter.direction,
                      fighter.position.y + 115, fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 180) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
    }
}

__forceinline void StoryPillarRaise(Tenshi& fighter) {
    fighter.position.y = fighter.GroundHeight();
    if (fighter.Advance()) {
        if (g_Difficulty) {
            fighter.SetAction(741);
        } else {
            fighter.SetAction(700);
        }
    }
    if (!fighter.sequence && EnteredFrame(fighter, 10)) {
        fighter.PlayCharacterSound(10);
        if (!fighter.unknown_918) {
            fighter.unknown_918 = true;
            float args[3] = {0, 0, 0};
            for (float i = 0; i < 8; ++i) {
                args[2] = i;
                fighter.Spawn(960, i * 160 + 80, 0, 1, -1, args, 3);
            }
        }
        int base_col = static_cast<int>(fighter.position.x / 160);
#ifdef TH123_MATCH_RETAIL_LAYOUT
        int base;
#else
        int base = 350;
#endif
        switch (g_Difficulty) {
        case 3:
            base = 350;
            break;
        case 2:
            base = 350;
            break;
        case 1:
            base = 350;
            break;
        case 0:
            base = 250;
            break;
        }
        for (int i = 0; i < 8; ++i) {
            fighter.unknown_890[i] = static_cast<float>(RandomRange(150));
            fighter.action_values[0] = static_cast<float>(base - abs(base_col - i) * 125);
            fighter.unknown_890[i] += fighter.action_values[0];
            if (fighter.unknown_890[i] < 0) {
                fighter.unknown_890[i] = 0;
            }
        }
        if (g_StageId == 5 && fighter.cards == 2) {
            fighter.action_values[1] = 15;
        }
    }
    if (g_StageId == 5 && fighter.cards == 2) {
        float step = fighter.action_values[1];
        fighter.unknown_914 = step + fighter.unknown_914;
        fighter.action_values[1] -= 1;
        if (fighter.action_values[1] < 0) {
            fighter.action_values[1] = 0;
        }
        if (fighter.unknown_914 >= 800) {
            fighter.unknown_914 = 800;
        }
        fighter.SetBackgroundOffset(0, fighter.unknown_914);
    }
}

__forceinline void StoryPillarVolley(Tenshi& fighter) {
    fighter.position.y = fighter.GroundHeight();
    if (fighter.sequence == 1) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        float speed;
        int interval;
        int limit;
#else
        float speed = 0;
        int interval = 0;
        int limit = 0;
#endif
        switch (g_Difficulty) {
        case 3:
            speed = 4.5f;
            interval = 4;
            limit = 120;
            break;
        case 2:
            speed = 4;
            interval = 5;
            limit = 90;
            break;
        case 1:
            speed = 3;
            interval = 7;
            limit = 60;
            break;
        case 0:
            speed = 2;
            interval = 15;
            limit = 60;
            break;
        }
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (interval > 0)
#endif
        if (fighter.sequence_time % interval == 0) {
            fighter.PlayCharacterSound(1);
            fighter.action_values[0] += 20;
            float args[3] = {fighter.action_values[0], RandomRange(4) + speed, 0};
            fighter.Spawn(930, fighter.position.x + 40 * fighter.direction,
                          fighter.position.y + 290, fighter.direction, 1, args, 3);
            args[0] = fighter.action_values[0] + 180;
            args[1] = RandomRange(4) + speed;
            fighter.Spawn(930, fighter.position.x + 40 * fighter.direction,
                          fighter.position.y + 290, fighter.direction, 1, args, 3);
        }
        if (fighter.sequence_time >= limit) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 30) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(700);
        fighter.TurnKeepingSpeed();
    }
    if (EnteredSequence(fighter, 1) && !fighter.action_data[0]) {
        fighter.action_data[0] = 1;
        fighter.sequence_time = 0;
    }
}

__forceinline void StoryFinalReveal(Tenshi& fighter) {
    if (fighter.action_data[4] == 5 && fighter.sequence_time % 5 == 0) {
        fighter.ShakeCamera(5);
    }
    if (!fighter.sequence) {
        if (EnteredSequence(fighter, 0)) {
            for (int i = 0; i < 8; ++i) {
                fighter.unknown_890[i] = 200;
                fighter.opponent->position.y = 200;
                fighter.opponent->speed.y = 0;
                fighter.opponent->SetAction(Character::kIdle);
                fighter.unknown_914 = 200;
            }
        }
        fighter.position.y = fighter.GroundHeight() + 200;
        fighter.position.x = 800;
        ++fighter.action_data[0];
        if (fighter.action_data[0] >= 120) {
            fighter.unknown_890[0] -= 1;
            fighter.unknown_890[1] -= 1;
            fighter.unknown_890[2] -= 1;
            fighter.unknown_890[3] -= 1;
            fighter.unknown_890[4] -= 1;
            fighter.unknown_890[5] -= 1;
            fighter.unknown_890[6] -= 1;
            fighter.unknown_890[7] -= 1;
            fighter.unknown_914 = fighter.unknown_890[0];
            if (fighter.unknown_914 < 0) {
                fighter.unknown_914 = 0;
            }
            fighter.SetBackgroundOffset(0, -fighter.unknown_914);
            if (fighter.unknown_890[0] <= 0) {
                fighter.unknown_890[0] = 0;
                fighter.unknown_890[1] = 0;
                fighter.unknown_890[2] = 0;
                fighter.unknown_890[3] = 0;
                fighter.unknown_890[4] = 0;
                fighter.unknown_890[5] = 0;
                fighter.unknown_890[6] = 0;
                fighter.unknown_890[7] = 0;
                fighter.NextSequence();
                fighter.unknown_914 = 0;
                fighter.SetBackgroundOffset(0, -0.0f);
                fighter.action_data[0] = 0;
                return;
            }
        }
        if (fighter.action_data[0] == 120) {
            FadeIn(static_cast<unsigned long>(-1), 90);
            PlayStageTrack("data/bgm/st06.ogg");
            g_InfoManager->ShowTrackLabel(480);
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.action_values[4] > 0) {
            fighter.action_values[4] -= 1;
        }
        if (!fighter.sequence_time) {
            fighter.ShowStoryCard(-1);
            fighter.story_card_captured = true;
            fighter.ActivateWeather(20, true);
            fighter.RestoreHealth();
            fighter.counters[story::kStep] = 1;
            fighter.counters[4] = 0;
            fighter.counters[5] = 0;
            fighter.knocked_out = 0;
            fighter.round_ready = true;
            fighter.counters[1] = 0;
            fighter.counters[story::kTimer] = 120;
            fighter.counters[0] = 0;
            fighter.PlayCommonSound(23);
            fighter.action_data[3] = 1;
        }
        fighter.position.y = fighter.GroundHeight() + 200;
        fighter.position.x = 800;
    }
    if (fighter.sequence == 2) {
        fighter.counters[story::kTimer] = 240;
        fighter.counters[story::kStep] = 0;
        fighter.action_data[4] = 0;
        fighter.position.y = fighter.GroundHeight() + 200;
        fighter.position.x = 800;
        if (fighter.channels.alpha <= 252) {
            fighter.channels.alpha += 3;
        } else {
            fighter.channels.alpha = 255;
            fighter.SetSequence(1);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void StoryCardStart(Tenshi& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 7)) {
        fighter.story_card_captured = true;
        fighter.ShowStoryCard(-1);
        if (g_StageId == 5) {
            fighter.SetWeather(19);
        } else {
            fighter.SetSpellBackground(2, -1);
        }
        fighter.RestoreHealth();
        fighter.counters[4] = 0;
        fighter.counters[story::kStep] = 1;
        fighter.counters[1] = 0;
        fighter.counters[story::kTimer] = 0;
        fighter.counters[0] = 0;
        fighter.PlayCommonSound(23);
    }
}

__forceinline void StoryCardFadeOut(Tenshi& fighter) {
    if (fighter.sequence == 1) {
        if (fighter.channels.alpha >= 3) {
            fighter.channels.alpha -= 3;
        } else {
            fighter.channels.alpha = 0;
            fighter.SetAction(750);
            fighter.SetSequence(2);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.story_card_captured = true;
        fighter.ShowStoryCard(-1);
        if (g_StageId == 5) {
            fighter.SetWeather(19);
        }
        fighter.RestoreHealth();
        fighter.counters[4] = 0;
        fighter.counters[story::kStep] = 1;
        fighter.counters[1] = 0;
        fighter.counters[story::kTimer] = 0;
        fighter.counters[0] = 0;
        fighter.PlayCommonSound(23);
    }
}

__forceinline void StoryDropImpact(Tenshi& fighter) {
    if (!fighter.sequence) {
        fighter.speed.y = -5;
        if (fighter.IsLanding()) {
            fighter.ShakeCamera(5);
            float args[3] = {0, 20, 1};
            fighter.PlayCharacterSound(2);
            for (float i = 0; i < 8; ++i) {
                args[0] = i * 45 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    fighter.Spawn(848, fighter.position.x, fighter.position.y,
                                  fighter.direction, 1, args, 3);
                } else {
                    fighter.Spawn(848, fighter.position.x, fighter.position.y,
                                  fighter.direction, -1, args, 3);
                }
            }
            fighter.NextSequence();
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        } else if (EnteredFrame(fighter, 5)) {
            fighter.PlayCharacterSound(50);
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 20) {
        fighter.NextSequence();
        return;
    }
    story::AdvanceStory(fighter);
}

__forceinline void StoryDropBounce(Tenshi& fighter, short next_action, float landing_x) {
    if (!fighter.sequence) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.ShakeCamera(5);
            SpawnRockBurst(fighter, fighter.position.x, fighter.position.y, 8, 45, 20, 1);
            fighter.PlayCharacterSound(2);
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            fighter.PlayCommonSound(30);
            if (landing_x >= 0) {
                fighter.position.x = landing_x;
            }
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(next_action);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.speed.y = 6;
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void StoryShockwavePose(Tenshi& fighter, short frame, unsigned int sound,
                                      bool hold) {
    if (hold && fighter.sequence == 1 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, frame)) {
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, -fighter.direction, -1);
        fighter.ShakeCamera(10);
        fighter.PlayCharacterSound(sound);
    }
}

__forceinline void StoryCameraPan(Tenshi& fighter) {
    fighter.OverrideCameraX(true, 640);
    fighter.OverrideCameraY(true, static_cast<float>(fighter.action_data[0]));
    fighter.action_data[0] += 4;
    if (fighter.action_data[0] >= 480) {
        fighter.action_data[0] = 480;
        fighter.unknown_86c[0] = 1;
    }
}

} // namespace tenshi_update
