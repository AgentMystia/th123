#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/story_update.h"
#include "fighters/suwako.h"

namespace suwako_update {

using namespace action_update;

// The story attacks draw the same two kinds of particles into the frame anchor.
__forceinline void GatherParticles(Suwako& fighter) {
    float params[3];
    params[0] = RandomRange(360);
    params[1] = RandomRange(400);
    params[1] += 200;
    params[2] = RandomRange(2);
    fighter.Spawn(970,
                  fighter.position.x +
                      fighter.direction * (Cos(-params[0]) * params[1] + fighter.attack_frame->effect_x),
                  fighter.position.y - fighter.attack_frame->effect_y + Sin(-params[0]) * params[1],
                  fighter.direction, 1, params, 3);
}

__forceinline bool ChargeStoryAttack(Suwako& fighter) {
    if (fighter.sequence_time % 2 == 0 && fighter.sequence_time <= fighter.action_data[0] - 30) {
        GatherParticles(fighter);
    }
    if (fighter.sequence_time >= fighter.action_data[0]) {
        fighter.NextSequence();
        return true;
    }
    return false;
}

__forceinline void SetColumnPattern(Suwako& fighter, int delay, int count, float speed) {
    fighter.action_data[0] = delay;
    fighter.action_data[1] = count;
    fighter.action_data[2] = 60;
    fighter.action_data[3] = 60;
    fighter.action_values[0] = speed;
}

__forceinline void StoryColumns(Suwako& fighter, bool final_pair) {
    fighter.CheckLedge();
    if (fighter.sequence == 1 && ChargeStoryAttack(fighter)) {
        return;
    }
    if (fighter.sequence == 3) {
        if (final_pair) {
            if (fighter.sequence_time >= fighter.action_data[2]) {
                fighter.NextSequence();
                return;
            }
        } else if (fighter.action_data[1] > 0) {
            if (fighter.sequence_time >= fighter.action_data[2]) {
                --fighter.action_data[1];
                fighter.NextSequence();
                return;
            }
        } else if (fighter.sequence_time >= fighter.action_data[3]) {
            fighter.SetAction(711);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        if (final_pair) {
            switch (g_Difficulty) {
            case 3:
                fighter.action_data[0] = 120;
                fighter.action_data[2] = 180;
                fighter.action_data[3] = 180;
                fighter.action_values[0] = 11;
                fighter.action_values[1] = 10;
                break;
            case 2:
                fighter.action_data[0] = 120;
                fighter.action_data[2] = 180;
                fighter.action_data[3] = 180;
                fighter.action_values[0] = 11;
                fighter.action_values[1] = 10;
                break;
            case 1:
                fighter.action_data[0] = 120;
                fighter.action_data[2] = 180;
                fighter.action_data[3] = 180;
                fighter.action_values[0] = 10;
                fighter.action_values[1] = 10;
                break;
            case 0:
                fighter.action_data[0] = 120;
                fighter.action_data[2] = 180;
                fighter.action_data[3] = 180;
                fighter.action_values[0] = 10;
                fighter.action_values[1] = 10;
                break;
            }
        } else {
            switch (g_Difficulty) {
            case 3:
                SetColumnPattern(fighter, 90, 5, 9);
                break;
            case 2:
                SetColumnPattern(fighter, 90, 4, 9);
                break;
            case 1:
                SetColumnPattern(fighter, 90, 3, 8);
                break;
            case 0:
                SetColumnPattern(fighter, 120, 2, 8);
                break;
            }
        }
    }
    if (EnteredSequence(fighter, 3)) {
        float params[4];
        params[0] = 0;
        if (final_pair) {
            params[1] = 640;
            params[2] = fighter.action_values[0];
            params[3] = fighter.action_values[1];
            fighter.ShakeCamera(8);
            fighter.Spawn(900, 0, 0, fighter.direction, 1, params, 4);
            fighter.Spawn(900, 1280, 0, -fighter.direction, 1, params, 4);
        } else {
            params[1] = RandomRange(180);
            params[1] += 320;
            params[2] = fighter.action_values[0];
            params[3] = 40;
            fighter.ShakeCamera(8);
            char& facing = fighter.direction;
            fighter.Spawn(900, fighter.opponent->position.x - facing * params[1], -300, facing, 1, params,
                          4);
            fighter.Spawn(900, fighter.opponent->position.x + facing * params[1], -300, -facing, 1,
                          params, 4);
        }
        fighter.PlayCharacterSound(105);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetSequence(2);
    }
}

__forceinline void Bounce(Suwako& fighter) {
    fighter.speed.y += fighter.action_values[3];
    fighter.speed.x += fighter.action_values[2];
    if (fighter.speed.y > 10) {
        fighter.speed.y = 10;
    }
    if (fighter.speed.x > 10) {
        fighter.speed.x = 10;
    }
    if (fighter.speed.x < -10) {
        fighter.speed.x = -10;
    }
    if (fighter.position.y > 480 && fighter.speed.y > 0) {
        fighter.speed.y = -fighter.speed.y;
    }
    if (fighter.IsLanding()) {
        fighter.speed.y *= -0.5f;
    }
    if (fighter.WallDirection() * fighter.direction > 0 && fighter.speed.x < 0) {
        fighter.speed.x = -fighter.speed.x;
        fighter.action_values[2] = -fighter.action_values[2];
    }
    if (fighter.WallDirection() * fighter.direction < 0 && fighter.speed.x > 0) {
        fighter.speed.x = -fighter.speed.x;
        fighter.action_values[2] = -fighter.action_values[2];
    }
}

__forceinline void SetBurstPattern(Suwako& fighter, float count, float strength) {
    fighter.action_data[0] = 180;
    fighter.action_values[0] = count;
    fighter.action_values[1] = strength;
}

__forceinline void PickStoryTarget(Suwako& fighter) {
    fighter.action_values[0] = RandomRange(100) + 150.0f;
    fighter.action_values[1] = RandomRange(1080) + 100.0f;
    if (fighter.position.x > fighter.action_values[1]) {
        fighter.direction = -1;
    } else {
        fighter.direction = 1;
    }
}

__forceinline void SetStoryVolley(Suwako& fighter, int delay, int count) {
    fighter.action_data[0] = delay;
    fighter.action_data[1] = count;
}

__forceinline void StoryOrbit(Suwako& fighter, bool high) {
    if (EnteredSequence(fighter, 0)) {
        PickStoryTarget(fighter);
    }
    if (fighter.sequence == 6) {
        fighter.CheckLedge();
    } else if (fighter.sequence == 4 || fighter.sequence == 5) {
        if (ShotLanding(fighter, 6)) {
            return;
        }
    }
    if (fighter.sequence <= 1) {
        fighter.speed.x = fighter.direction * (fighter.action_values[1] - fighter.position.x) * 0.05f;
        fighter.speed.y = (fighter.action_values[0] - fighter.position.y) * 0.05f;
        if (fighter.sequence == 1) {
            if (fighter.sequence_time % 2 == 0 && fighter.sequence_time <= fighter.action_data[0] - 30) {
                GatherParticles(fighter);
            }
            if (fighter.sequence_time % 10 == 0 && fighter.action_data[1] > 0) {
                float params[3];
                params[0] = RandomRange(360);
                params[1] = RandomRange(150);
                params[1] += 100;
                params[2] = high ? 7.0f : 6.0f;
                fighter.Spawn(920, fighter.position.x + Cos(-params[0]) * params[1] * fighter.direction,
                              fighter.position.y + (high ? 300 : 100) +
                                  Sin(-params[0]) * params[1] * 0.2f,
                              fighter.direction, 1 - 2 * (Sin(params[0]) > 0), params, 3);
                --fighter.action_data[1];
            }
            if (fighter.sequence_time >= fighter.action_data[0] && fighter.opponent->hp > 0) {
                fighter.TurnKeepingSpeed();
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            SetStoryVolley(fighter, high ? 90 : 120, high ? 6 : 10);
            break;
        case 2:
            SetStoryVolley(fighter, high ? 90 : 120, high ? 4 : 8);
            break;
        case 1:
            SetStoryVolley(fighter, high ? 90 : 120, high ? 3 : 5);
            break;
        case 0:
            SetStoryVolley(fighter, high ? 90 : 120, high ? 2 : 3);
            break;
        }
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(high ? 730 : 731);
        fighter.SetSequence(0);
        PickStoryTarget(fighter);
    }
}

__forceinline void GroundBurst(Suwako& fighter, float* params) {
    fighter.Spawn(930, fighter.position.x, fighter.GroundHeight(), fighter.direction, -1, params, 3);
}

__forceinline void ScatterDebris(Suwako& fighter, float* params) {
    fighter.Spawn(930, fighter.position.x + 10 - RandomRange(20),
                  fighter.position.y + 10 - RandomRange(20), fighter.direction, 1, params, 3);
}

__forceinline void JumpDebris(Suwako& fighter, float* params) {
    params[2] = 3;
    GroundBurst(fighter, params);
    params[2] = 4;
    GroundBurst(fighter, params);
}

__forceinline void SmallDebris(Suwako& fighter, float* params) {
    for (int i = 0; i < 4; ++i) {
        params[0] = RandomRange(180);
        params[0] = -params[0];
        params[1] = RandomRange(3);
        params[1] += 5;
        params[2] = 2;
        ScatterDebris(fighter, params);
    }
}

__forceinline void StoryImpact(Suwako& fighter) {
    fighter.PlayCharacterSound(150);
    fighter.ShakeCamera(5);
    float params[3] = {0, 0, 0};
    GroundBurst(fighter, params);
    JumpDebris(fighter, params);
    SmallDebris(fighter, params);
    for (int i = 0; i < fighter.action_data[1]; ++i) {
        params[0] = -static_cast<float>(RandomRange(60)) - 60;
        params[1] = RandomRange(7);
        params[1] += 10;
        params[2] = 1;
        ScatterDebris(fighter, params);
    }
    if (g_Difficulty == 2 || g_Difficulty == 3) {
        params[0] = RandomRange(11);
        params[0] = -85 - params[0];
        params[1] = RandomRange(3);
        params[1] += 14;
        if (g_Difficulty == 3) {
            params[1] = RandomRange(8);
            params[1] += 20;
        }
        params[2] = 5;
        ScatterDebris(fighter, params);
    }
}

__forceinline void StoryJumpCount(Suwako& fighter) {
    switch (g_Difficulty) {
    case 3:
        SetStoryVolley(fighter, 40, 8);
        fighter.action_data[2] = 4;
        break;
    case 2:
        SetStoryVolley(fighter, 50, 6);
        fighter.action_data[2] = 3;
        break;
    case 1:
        SetStoryVolley(fighter, 60, 4);
        fighter.action_data[2] = 2;
        break;
    case 0:
        SetStoryVolley(fighter, 75, 0);
        fighter.action_data[2] = 1;
        break;
    }
}

__forceinline void StoryJumps(Suwako& fighter, bool repeat) {
    if ((repeat ? fighter.sequence == 0 : fighter.sequence <= 1) || fighter.sequence == 6) {
        fighter.CheckLedge();
    } else if (fighter.sequence == static_cast<short>(repeat ? 1 : 2) ||
               fighter.sequence == static_cast<short>(repeat ? 2 : 3)) {
        if (ShotLanding(fighter, repeat ? 3 : 4)) {
            StoryImpact(fighter);
            return;
        }
    }
    if (!repeat && fighter.sequence == 1) {
        if (fighter.sequence_time % 2 == 0 && fighter.sequence_time <= fighter.action_data[0] - 30) {
            GatherParticles(fighter);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.speed.x = 10;
            fighter.speed.y = 7.5f;
            fighter.gravity.y = 0.75f;
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == static_cast<short>(repeat ? 4 : 5)) {
        fighter.speed.x -= 0.25f;
        if (fighter.direction * fighter.speed.x > 0 && fighter.position.x > (repeat ? 1100 : 1200)) {
            fighter.direction = -fighter.direction;
        }
        if (fighter.direction * fighter.speed.x < 0 && fighter.position.x < (repeat ? 180 : 80)) {
            fighter.direction = -fighter.direction;
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.speed.x = 0;
            if (repeat) {
                if (fighter.action_data[2] <= 0 || fighter.opponent->hp <= 0) {
                    fighter.SetAction(742);
                    return;
                }
                --fighter.action_data[2];
                fighter.SetSequence(0);
            } else {
                fighter.SetAction(741);
                StoryJumpCount(fighter);
            }
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        if (repeat) {
            fighter.PlayCharacterSound(40);
            fighter.speed.x = RandomRange(75) * 0.1f + 10;
            fighter.speed.y = 7.5f;
            fighter.gravity.y = 0.75f;
            float params[3];
            params[0] = 0;
            params[1] = 0;
            JumpDebris(fighter, params);
        }
        switch (g_Difficulty) {
        case 3:
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            SetStoryVolley(fighter, repeat ? 40 : 60, 8);
            break;
        case 2:
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            SetStoryVolley(fighter, repeat ? 50 : 60, 6);
            break;
        case 1:
            SetStoryVolley(fighter, 60, 4);
            break;
        case 0:
            SetStoryVolley(fighter, repeat ? 75 : 60, 3);
            break;
        }
    }
    if (repeat) {
        if (EnteredSequence(fighter, 4)) {
            fighter.speed.x = RandomRange(100) * 0.1f + 10;
        }
    } else if (EnteredSequence(fighter, 5)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 30;
            break;
        case 2:
            fighter.action_data[0] = 30;
            break;
        case 1:
            fighter.action_data[0] = 30;
            break;
        case 0:
            fighter.action_data[0] = 30;
            break;
        }
    }
}

} // namespace suwako_update
