#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/remilia.h"
#include "fighters/story_motion.h"

namespace remilia_update {

using namespace action_update;

__forceinline void AdvanceStory(Remilia& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void StoryLanding(Remilia& fighter) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x <= 0) {
            fighter.speed.x = 0;
            if (++fighter.action_data[0] >= 2) {
                fighter.NextSequence();
                fighter.speed.x = -5;
                fighter.speed.y = 5;
            }
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= 0.25f;
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            return;
        }
    }
    AdvanceStory(fighter);
}

__forceinline void StoryFamiliar(Remilia& fighter, float* parameters) {
    fighter.Spawn(900, fighter.position.x + fighter.direction * 20, fighter.position.y + 100,
                  fighter.direction, 1, parameters, 4);
}

__forceinline void LimitAim(Remilia& fighter) {
    if (fighter.action_values[2] >= 90) {
        fighter.action_values[2] = 90;
    }
    if (fighter.action_values[2] <= -90) {
        fighter.action_values[2] = -90;
    }
}

__forceinline void MarkDive(Remilia& fighter, int mark, int snap) {
    if (fighter.sequence_time == mark) {
        fighter.action_values[0] = fighter.position.x = fighter.opponent->position.x;
        float marker[3] = {0, 0, 6};
        fighter.Spawn(901, fighter.position.x, 0, fighter.direction, -1, marker, 3);
    }
    if (fighter.sequence_time >= snap) {
        fighter.position.x = fighter.action_values[0];
    }
}

__forceinline void StoryFan(Remilia& fighter, float* wave, float start, int step, int count) {
    for (float i = 0; i < count; ++i) {
        wave[0] = start - i * step;
        wave[1] = 10;
        wave[2] = 7;
        fighter.Spawn(901, fighter.position.x, fighter.position.y, fighter.direction, 1, wave, 3);
    }
}

__forceinline void ImpactFan(Remilia& fighter, float* wave, bool wall) {
    switch (g_Difficulty) {
    case 3:
        StoryFan(fighter, wave, wall ? -120.0f : -30.0f, 20, 7);
        break;
    case 2:
        StoryFan(fighter, wave, wall ? -120.0f : -30.0f, 30, 5);
        break;
    case 1:
        StoryFan(fighter, wave, wall ? -135.0f : -45.0f, 45, 3);
        break;
    }
}

__forceinline void StoryImpact(Remilia& fighter) {
    fighter.NextSequence();
    fighter.ShakeCamera(8);
    fighter.PlayCharacterSound(57);
    fighter.position.y = fighter.GroundHeight();
    fighter.speed.x = -15;
    fighter.speed.y = 15;
    fighter.gravity.y = 0.4f;
    float wave[] = {0, 0, 0};
    fighter.Spawn(901, fighter.position.x, fighter.position.y, fighter.direction, -1, wave, 3);
    wave[1] = 25;
    wave[2] = 1;
    for (float i = 0; i < 8; ++i) {
        wave[0] = i * 45 + 30 + RandomRange(30);
        if (wave[0] >= 0 && wave[0] <= 180) {
            fighter.Spawn(901, fighter.position.x, fighter.position.y, fighter.direction,
                          1, wave, 3);
        } else {
            fighter.Spawn(901, fighter.position.x, fighter.position.y, fighter.direction,
                          -1, wave, 3);
        }
    }
    wave[0] = 0;
    wave[1] = 35;
    wave[2] = 4;
    fighter.Spawn(901, fighter.position.x + fighter.direction * 50, fighter.position.y,
                  fighter.direction, 1, wave, 3);
    fighter.Spawn(901, fighter.position.x + fighter.direction * 50, fighter.position.y,
                  -fighter.direction, 1, wave, 3);
    ImpactFan(fighter, wave, false);
}

__forceinline bool BackAtWall(Remilia& fighter) {
    return (fighter.WallDirection() == 1 && fighter.direction == 1) ||
           (fighter.WallDirection() == -1 && fighter.direction == -1);
}

__forceinline void MistTrail(Remilia& fighter, int interval, int range) {
    if (fighter.sequence_time % interval == 0) {
        fighter.PlayCharacterSound(58);
        float particle[] = {static_cast<float>(RandomRange(360)),
                            RandomRange(range) * 0.1f + 4, 0};
        fighter.Spawn(902, fighter.position.x + fighter.direction * 30, fighter.position.y + 90,
                      fighter.direction, 1, particle, 3);
    }
}

__forceinline void MistConvergence(Remilia& fighter, float* particle, int count) {
    for (float i = 0; i < count; ++i) {
        particle[0] = static_cast<float>(RandomRange(360));
        particle[1] = RandomRange(12) + 18.0f;
        particle[2] = 1;
        fighter.Spawn(902,
                      fighter.position.x + fighter.direction *
                          (Cos(180 - particle[0]) * (particle[1] * 60)),
                      fighter.position.y + 100 + Sin(180 - particle[0]) * (particle[1] * 60),
                      fighter.direction, 1, particle, 3);
    }
}

__forceinline void SummonMist(Remilia& fighter) {
    fighter.position.x = fighter.opponent->position.x;
    fighter.position.y = fighter.opponent->position.y;
    fighter.PlayCharacterSound(59);
    float particle[3];
    switch (g_Difficulty) {
    case 3:
        MistConvergence(fighter, particle, 20);
        break;
    case 2:
        MistConvergence(fighter, particle, 15);
        break;
    case 1:
        MistConvergence(fighter, particle, 10);
        break;
    case 0:
        MistConvergence(fighter, particle, 10);
        break;
    }
}

__forceinline void MistBurst(Remilia& fighter, float* particle) {
    fighter.Spawn(902, fighter.position.x, fighter.position.y + 100, fighter.direction, 1,
                  particle, 3);
}

__forceinline void MistCloud(Remilia& fighter, float* particle, int count, int min_speed) {
    for (float i = 0; i < count; ++i) {
        particle[0] = static_cast<float>(RandomRange(360));
        particle[1] = RandomRange(10) + static_cast<float>(min_speed);
        particle[2] = 5;
        MistBurst(fighter, particle);
    }
}

__forceinline void DisperseMist(Remilia& fighter) {
    fighter.PlayCharacterSound(60);
    float particle[3];
    switch (g_Difficulty) {
    case 3:
        MistCloud(fighter, particle, 25, 1);
        break;
    case 2:
        MistCloud(fighter, particle, 18, 2);
        break;
    case 1:
        MistCloud(fighter, particle, 12, 2);
        break;
    }
    particle[0] = 0;
    particle[1] = 0;
    particle[2] = 2;
    MistBurst(fighter, particle);
    MistBurst(fighter, particle);
    MistBurst(fighter, particle);
    particle[2] = 4;
    MistBurst(fighter, particle);
    particle[2] = 3;
    for (float i = 0; i < 8; ++i) {
        particle[0] = static_cast<float>(RandomRange(360));
        particle[1] = RandomRange(22) + 8.0f;
        MistBurst(fighter, particle);
    }
    fighter.SetSequence(4);
}

__forceinline bool FadeMist(Remilia& fighter) {
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (fighter.sequence_time <= 60) {
            switch (g_Difficulty) {
            case 3:
                MistTrail(fighter, 3, 100);
                break;
            case 2:
                MistTrail(fighter, 4, 80);
                break;
            case 1:
                MistTrail(fighter, 6, 60);
                // Normal also emits the Easy trail every ten ticks.
            case 0:
                MistTrail(fighter, 10, 40);
                break;
            }
        }
        if (fighter.sequence_time >= 50) {
            if (fighter.channels.alpha < 10) {
                return true;
            }
            fighter.channels.alpha -= 10;
        }
    }
    return false;
}

__forceinline void UpdateMist(Remilia& fighter, float x, float y) {
    if (fighter.sequence == 3) {
        if (fighter.sequence_time == 45) {
            SummonMist(fighter);
        }
        if (fighter.sequence_time == 85) {
            DisperseMist(fighter);
            return;
        }
    }
    if (fighter.Advance()) {
        if (fighter.IsLanding()) {
            fighter.SetAction(Character::kStoryIdle);
        } else {
            fighter.SetAction(704);
            fighter.gravity.y = 0.3f;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = x;
        fighter.speed.y = y;
    }
}

__forceinline void ResetCapture(Remilia& fighter) {
    fighter.SetSpellBackground(2, -1);
    fighter.RestoreHealth();
    fighter.counters[4] = 0;
    fighter.counters[story::kStep] = 1;
    fighter.counters[1] = 0;
    fighter.counters[story::kTimer] = 0;
    fighter.counters[0] = 0;
    fighter.PlayCommonSound(23);
}

__forceinline void WaitForStorm(Remilia& fighter) {
    if (fighter.action_data[1] >= 60) {
        fighter.action_data[1] = 0;
        fighter.action_data[0] = 1;
    } else {
        ++fighter.action_data[1];
    }
}

__forceinline void StormCenter(Remilia& fighter, float* particle) {
    fighter.Spawn(903, fighter.position.x, fighter.position.y + 230, fighter.direction, 1,
                  particle, 3);
}

__forceinline void StormRing(Remilia& fighter, float* particle, int count, int step) {
    if (!fighter.action_data[1]) {
        const float angle = static_cast<float>(RandomRange(360));
        for (float i = 0; i < count; ++i) {
            particle[0] = angle + i * step;
            particle[1] = 0;
            particle[2] = 0;
            StormCenter(fighter, particle);
        }
    }
    if (fighter.action_data[1] >= 90) {
        fighter.action_data[1] = 0;
        fighter.action_data[0] = 2;
    } else {
        ++fighter.action_data[1];
    }
}

__forceinline void GatherStorm(Remilia& fighter) {
    float particle[3];
    if (!fighter.action_data[1]) {
        fighter.PlayCharacterSound(61);
        particle[0] = 0;
        particle[1] = 0;
        particle[2] = 7;
        StormCenter(fighter, particle);
    }
    if (fighter.sequence_time % 6 == 0) {
        particle[0] = static_cast<float>(RandomRange(360));
        particle[1] = RandomRange(600) + 100.0f;
        particle[2] = 5;
        fighter.Spawn(903,
                      fighter.position.x + fighter.direction * (Cos(-particle[0]) * particle[1]),
                      fighter.position.y + 230 + Sin(-particle[0]) * particle[1],
                      fighter.direction, 1, particle, 3);
    }
    switch (g_Difficulty) {
    case 3:
        StormRing(fighter, particle, 12, 30);
        break;
    case 2:
        StormRing(fighter, particle, 10, 36);
        break;
    case 1:
        StormRing(fighter, particle, 8, 45);
        break;
    case 0:
        StormRing(fighter, particle, 6, 60);
        break;
    }
}

__forceinline void StormRain(Remilia& fighter, float* particle, int count, int base) {
    for (float i = 0; i < count; ++i) {
        particle[0] = static_cast<float>(RandomRange(360));
        particle[1] = RandomRange(40) * 0.1f + base;
        particle[2] = 3;
        StormCenter(fighter, particle);
    }
}

__forceinline void BreakStorm(Remilia& fighter) {
    if (!fighter.action_data[1]) {
        fighter.ShakeCamera(10);
        fighter.PlayCharacterSound(62);
        float flash[] = {0, 0, 6};
        StormCenter(fighter, flash);
        StormCenter(fighter, flash);
        StormCenter(fighter, flash);
        float particle[3];
        switch (g_Difficulty) {
        case 3:
            StormRain(fighter, particle, 30, 2);
            break;
        case 2:
            StormRain(fighter, particle, 20, 3);
            break;
        case 1:
            StormRain(fighter, particle, 12, 3);
            break;
        case 0:
            StormRain(fighter, particle, 8, 3);
            break;
        }
    }
    if (fighter.action_data[1] >= 30) {
        fighter.action_data[1] = 0;
        fighter.action_data[0] = 0;
    } else {
        ++fighter.action_data[1];
    }
}

} // namespace remilia_update
