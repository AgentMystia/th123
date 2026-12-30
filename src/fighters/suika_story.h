#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/suika.h"
#include "fighters/suika_giant.h"
#include "fighters/suika_skills.h"
#include "fighters/story_update.h"

#include <cassert>
#include <math.h>

namespace suika_update {

using namespace action_update;

__forceinline void DashTrail(Suika& fighter, bool backward) {
    if (fighter.sequence_time % 5 == 0) {
        fighter.CreateEffect(124, fighter.position.x + 50 - RandomU32() % 100,
                             fighter.position.y + RandomU32() % 200,
                             backward ? -fighter.direction : fighter.direction, 1);
    }
}

__forceinline void EntryMist(Suika& fighter) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    const float speed = RandomRange(50) * 0.1f;
    args[1] = speed + 6;
    args[2] = 1;
    fighter.Spawn(999, fighter.position.x, fighter.position.y + 100, fighter.direction, 1, args, 3);
}

__forceinline void Descend(Suika& fighter) {
    if (!fighter.sequence) {
        if (fighter.sequence_time % 4 == 0) {
            EntryMist(fighter);
        }
        fighter.speed.y = -fighter.position.y * 0.1f;
        if (fighter.speed.y < -12) {
            fighter.speed.y = -12;
        }
        if (fighter.speed.y > -2) {
            fighter.speed.y = -2;
        }
        // This entrance overwrites the height-based speed unconditionally.
        fighter.speed.y = -4;
        fighter.position.x = fighter.action_values[1] +
            Sin(fighter.sequence_time * 3) * fighter.action_values[0];
        fighter.action_values[0] *= 0.9f;
        if (fighter.position.y <= fighter.GroundHeight()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            fighter.speed.y = 0;
            fighter.position.x = fighter.action_values[1];
            for (float i = 0; i < 8; ++i) {
                float args[3] = { i * 45 - 20 + RandomRange(40), RandomRange(13) + 12.0f, 0 };
                fighter.Spawn(999, fighter.position.x, fighter.position.y + 100,
                              fighter.direction, 1, args, 3);
            }
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && fighter.action_data[2] == 1) {
        fighter.NextSequence();
        return;
    }
    story::AdvanceStory(fighter);
}

__forceinline void StoryGiantWalk(Suika& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.speed.x = 5;
        break;
    case 2:
        fighter.speed.x = 4.5f;
        break;
    case 1:
        fighter.speed.x = 4;
        break;
    case 0:
        fighter.speed.x = 3;
        break;
    }
    if (fighter.WallDirection() == 1 && fighter.direction == -1) {
        fighter.direction = 1;
    }
    if (fighter.WallDirection() == -1 && fighter.direction == 1) {
        fighter.direction = -1;
    }
}

__forceinline void LimitJump(Suika& fighter, float maximum) {
    if (fighter.speed.x >= maximum) {
        fighter.speed.x = maximum;
    }
}

__forceinline void StoryGiantLeap(Suika& fighter) {
    fighter.speed.y = 15;
    fighter.gravity.y = 0.5f;
    fighter.speed.x = (fighter.opponent->position.x - fighter.position.x) * fighter.direction / 60;
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
    switch (g_Difficulty) {
    case 3:
        LimitJump(fighter, 12);
        break;
    case 2:
        LimitJump(fighter, 10);
        break;
    case 1:
        LimitJump(fighter, 8);
        break;
    case 0:
        LimitJump(fighter, 6);
        break;
    }
    GiantBurst(fighter, 0, false, 920);
}

__forceinline void ExtraGiantShots(Suika& fighter, float* args, bool angled,
                                   int count, int width) {
    args[0] = angled ? -65.0f : 0.0f;
    args[1] = 20;
    args[2] = 0;
    args[3] = 180;
    fighter.Spawn(921, fighter.position.x + 420 * fighter.direction, fighter.position.y + 200,
                  fighter.direction, 1, args, 4);
    for (int i = 0; i < count; ++i) {
        if (angled) {
            args[0] = RandomRange(width) - (width == 70 ? 100.0f : 80.0f);
        } else {
            args[0] = (width == 70 ? 35.0f : 15.0f) - RandomRange(width);
        }
        args[1] = RandomRange(60) * 0.1f + 6;
        args[2] = 4;
        args[3] = 0;
        fighter.Spawn(921, fighter.position.x + 420 * fighter.direction,
                      fighter.position.y + 200, fighter.direction, 1, args, 4);
    }
}

__forceinline void StoryGiantShots(Suika& fighter, bool angled) {
    GiantHit(fighter);
    fighter.PlayCharacterSound(57);
    fighter.ShakeCamera(10);
    float args[4];
    if (angled) {
        GiantRing(fighter, args, 240, false);
    } else {
        GiantRing(fighter, args, 420, false, 920);
    }
    switch (g_Difficulty) {
    case 3:
        ExtraGiantShots(fighter, args, angled, 20, 70);
        break;
    case 2:
        ExtraGiantShots(fighter, args, angled, 10, 30);
        break;
    case 1:
        ExtraGiantShots(fighter, args, angled, 0, 0);
        break;
    }
}

__forceinline void ExpelMist(Suika& fighter) {
    for (float i = 0; i < 8; ++i) {
        float args[3] = { i * 45 - 20 + RandomRange(40), RandomRange(13) + 12.0f, 0 };
        fighter.Spawn(999, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline float TargetAngle(Suika& fighter) {
    return -Atan2(fighter.opponent->position.y - fighter.position.y,
                  (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
}

__forceinline void Surround(Suika& fighter) {
    float args[3] = { static_cast<float>(RandomRange(360)),
        static_cast<float>(RandomRange(120)), 1 };
    fighter.Spawn(930, fighter.position.x + Cos(-args[0]) * args[1],
                  fighter.position.y + Sin(-args[0]) * args[1], fighter.direction, 1, args, 3);
}

__forceinline void TrackOpponent(Suika& fighter) {
    if (fighter.collision == AttackObject::kGrazed) {
        fighter.collision_limit = 1;
        fighter.collision = AttackObject::kNoContact;
    }
    if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[2] >= 5) {
        fighter.action_data[2] = 0;
        fighter.collision_limit = 1;
        fighter.collision = AttackObject::kNoContact;
    }
    const float angle = TargetAngle(fighter);
    float delta = angle - fighter.action_values[2];
    if (Cos(delta) <= 0) {
        fighter.action_values[1] -= 0.05f;
        if (fighter.action_values[1] < 0) {
            fighter.action_values[1] = 0;
        }
    } else {
        fighter.action_values[1] += 0.25f;
    }
    // Only the four story difficulties initialize the firing interval.
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (g_Difficulty < 0 || g_Difficulty > 3) {
        return;
    }
#endif
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    int interval;
    float step;
    switch (g_Difficulty) {
    case 3:
        interval = 4;
        step = 1.5f;
        if (fighter.action_values[1] >= 10) {
            fighter.action_values[1] = 10;
        }
        break;
    case 2:
        interval = 5;
        step = 1.25f;
        if (fighter.action_values[1] >= 8) {
            fighter.action_values[1] = 8;
        }
        break;
    case 1:
        interval = 7;
        step = 1;
        if (fighter.action_values[1] >= 7) {
            fighter.action_values[1] = 7;
        }
        break;
    case 0:
        interval = 10;
        step = 0.8f;
        if (fighter.action_values[1] >= 6) {
            fighter.action_values[1] = 6;
        }
        break;
    }
    delta = static_cast<float>(static_cast<int>(delta) % 360);
    if (delta > 180) {
        delta -= 360;
    }
    if (delta < -180) {
        delta += 360;
    }
    if (fabs(delta) <= step) {
        fighter.action_values[2] = angle;
    } else if (delta < 0) {
        fighter.action_values[2] -= step;
    } else if (delta > 0) {
        fighter.action_values[2] += step;
    }
    if (fighter.sequence_time % interval == 0) {
        fighter.PlayCharacterSound(60);
        float args[3] = { static_cast<float>(RandomRange(360)), 0, 4 };
        const float radius = static_cast<float>(RandomRange(120));
        fighter.Spawn(930, fighter.position.x + Cos(-args[0]) * radius,
                      fighter.position.y + Sin(-args[0]) * radius, fighter.direction, 1, args, 3);
    }
}

__forceinline void LimitPull(Suika& fighter, float maximum) {
    if (fighter.action_values[0] >= maximum) {
        fighter.action_values[0] = maximum;
    }
}

__forceinline void SummonFinale(Suika& fighter, float* args, float size) {
    args[0] = 0;
    args[1] = 0;
    args[2] = size;
    fighter.Spawn(940, fighter.position.x - 10 * fighter.direction, fighter.position.y + 250,
                  fighter.direction, 1, args, 3);
    args[2] = 3;
    fighter.Spawn(940, fighter.position.x - 10 * fighter.direction, fighter.position.y + 250,
                  fighter.direction, 1, args, 3);
    args[2] = 18;
    fighter.Spawn(940, fighter.position.x - 10 * fighter.direction, fighter.position.y + 250,
                  fighter.direction, -1, args, 3);
}

__forceinline void StoryWave(Suika& fighter, float (&args)[3], float size, bool both) {
    args[0] = size;
    args[1] = 8;
    args[2] = 9;
    fighter.Spawn(910, fighter.position.x + 100 * fighter.direction, fighter.position.y,
                  fighter.direction, 1, args, 3);
    if (both) {
        fighter.Spawn(910, fighter.position.x + 100 * fighter.direction, fighter.position.y,
                      -fighter.direction, 1, args, 3);
    }
    SkillFlash(fighter, -1);
}

__forceinline bool PullOpponent(Suika& fighter) {
    fighter.ShakeCamera(2);
    fighter.action_values[0] += 0.1f;
    switch (g_Difficulty) {
    case 3:
        LimitPull(fighter, 6);
        break;
    case 2:
        LimitPull(fighter, 5);
        break;
    case 1:
        LimitPull(fighter, 4);
        break;
    case 0:
        LimitPull(fighter, 3);
        break;
    }
    fighter.recoil_x = fighter.action_values[0];
    if (fighter.opponent->position.x > fighter.position.x && fighter.opponent->direction == 1) {
        fighter.recoil_x = -fighter.action_values[0];
    } else if (fighter.opponent->position.x < fighter.position.x &&
               fighter.opponent->direction == -1) {
        fighter.recoil_x = -fighter.action_values[0];
    }
    if (fighter.sequence_time >= 300) {
        fighter.NextSequence();
        return true;
    }
    return false;
}

} // namespace suika_update
