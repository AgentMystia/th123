#pragma once

#include "fighters/butterfly_object_motion.h"

#include <cmath>

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace butterfly_objects {

// The line uses last tick's dimensions for its collision box. Its endpoint
// follows the rock, while the other end stays at the spawn position.
template <class Object>
__forceinline void UpdateLink(Object& o) {
    o.CheckGraze(20);
    FollowRock(o);
    o.scale.x = sqrtf(Square(o.position.x - o.action_values[0]) +
                      Square(o.position.y - o.action_values[1])) / 32;
    o.rotation.z = -Atan2(o.position.y - o.action_values[1],
                          o.direction * (o.position.x - o.action_values[0]));
    o.scale.y = 1;
    if (o.collision_limit <= 0) {
        o.linked_parent->action_data[0] = 1;
    }
}

template <class Object>
__forceinline void BurstMine(Object& o, int max_level) {
    float args[3];
    args[0] = 0;
    args[1] = 0;
    if (o.fighter->skill_levels[8] >= max_level) {
        args[2] = 5;
    } else if (o.fighter->skill_levels[8] >= max_level - 1) {
        args[2] = 4;
    } else {
        args[2] = 1;
    }
    o.Spawn(812, o.position.x, o.position.y, o.direction, 1, args, 3);
    for (int i = 0; i < 2; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 5;
        args[2] = 2;
        o.Spawn(812, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    for (int i = 0; i < 2; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(150) * 0.1f + 5;
        args[2] = 3;
        o.Spawn(812, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

template <class Object>
__forceinline bool BeamActive(const Object& o) {
    return o.fighter->action == 520 || o.fighter->action == 521 ||
           o.fighter->action == 522 || o.fighter->action == 523;
}

template <class Object>
__forceinline void BeamOrigin(Object& o) {
    o.position.x = o.fighter->position.x + o.direction * 95;
    o.position.y = o.fighter->position.y + 145;
}

__forceinline void SlowBurstRock(CharacterObjectExBase& o) {
    o.parameters[1] -= 0.02f;
    if (o.parameters[1] < 2) {
        o.parameters[1] = 2;
    }
    ObjectSetup::StartMotion(o);
    o.rotation.z = o.parameters[0];
}

__forceinline void GrowBurst(CharacterObjectExBase& o) {
    if (o.action_data[0] == 0) {
        if (o.scale.x >= 6) {
            o.scale.x += 0.02f;
        } else {
            o.scale.x += 0.25f;
        }
    } else {
        o.scale.x *= 0.92f;
    }
    o.scale.y = o.scale.x;
    o.CheckGraze(0);
    if (o.CheckCancel(1)) {
        o.action_data[0] = 1;
        o.collision_limit = 0;
    }
}

__forceinline void SpawnWave(CharacterObjectExBase& o, float* args, float speed, float phase) {
    if (phase == 0) {
        args[0] = Sin(o.sequence_time * 27.0f) * 45 + 180;
    } else {
        args[0] = Sin(o.sequence_time * 27.0f + phase) * 45 + 180;
    }
    args[1] = speed;
    args[2] = 16;
    o.Spawn(816, o.position.x + o.direction * (o.scale.x * 100), o.position.y,
            o.direction, 1, args, 3);
}

template <class Object>
__forceinline void BurstWaves(Object& o) {
    float args[3];
    if (o.sequence_time % 2 == 0) {
        args[0] = 0;
        args[1] = o.scale.x;
        args[2] = 15;
        o.Spawn(816, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    if (o.fighter->skill_levels[5] <= 2) {
        if (o.sequence_time % 3 == 0) {
            SpawnWave(o, args, 4, 0);
            SpawnWave(o, args, 4, 180);
        }
    } else if (o.fighter->skill_levels[5] <= 3) {
        if (o.sequence_time % 2 == 0) {
            SpawnWave(o, args, 7, 0);
            SpawnWave(o, args, 7, 180);
        }
    } else {
        SpawnWave(o, args, 10, 0);
        SpawnWave(o, args, 10, 180);
    }
}

__forceinline void InterruptOrbit(CharacterObjectExBase& o) {
    for (int i = 0; i < 4; ++i) {
        o.CreateEffect(201, o.position.x, o.position.y, o.direction, 1);
    }
}

template <class Object>
__forceinline void SteerOrb(Object& o) {
    if (o.fighter->direction * o.fighter->input.horizontal > 0) {
        o.speed.x += 0.25f;
        if (o.speed.x > 10) {
            o.speed.x = 10;
        }
    }
    if (o.fighter->direction * o.fighter->input.horizontal < 0) {
        o.speed.x -= 0.25f;
        if (o.speed.x < -10) {
            o.speed.x = -10;
        }
    }
    if (o.fighter->input.vertical > 0) {
        o.speed.y -= 0.25f;
        if (o.speed.y < -10) {
            o.speed.y = -10;
        }
    }
    if (o.fighter->input.vertical < 0) {
        o.speed.y += 0.25f;
        if (o.speed.y > 10) {
            o.speed.y = 10;
        }
    }
    if (o.fighter->input.horizontal == 0) {
        if (o.speed.x > 0) {
            o.speed.x -= 0.25f;
            if (o.speed.x < 0) {
                o.speed.x = 0;
            }
        }
        if (o.speed.x < 0) {
            o.speed.x += 0.25f;
            if (o.speed.x > 0) {
                o.speed.x = 0;
            }
        }
    }
    if (o.fighter->input.vertical == 0) {
        if (o.speed.y > 0) {
            o.speed.y -= 0.25f;
            if (o.speed.y < 0) {
                o.speed.y = 0;
            }
        }
        if (o.speed.y < 0) {
            o.speed.y += 0.25f;
            if (o.speed.y > 0) {
                o.speed.y = 0;
            }
        }
    }
}

template <class Object>
__forceinline void OrbChildren(Object& o) {
    if (o.sequence_time % 4 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(125) + 50.0f;
        args[2] = 3;
        o.SpawnChild(821, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    if (o.sequence_time % 6 == 0 && o.action_values[0] < 5) {
        float args[] = {o.parameters[0] + 144 - o.action_values[0] * 72, 6, 1};
        o.SpawnChild(821, o.fighter->position.x + o.fighter->direction * 55,
                     o.fighter->position.y + 180, o.direction, 1, args, 3);
        o.action_values[0] += 1;
    }
}

// Keep this exit separate from the interruption path so VC8 can share
// the original alpha cutoff with the other beam states.
__forceinline bool BeamFade(CharacterObjectExBase& o) {
    o.action_data[0] = 1;
    if (o.action_data[1] < 10) {
        o.scale.y = o.scale.x *= 0.9f;
        ++o.action_data[1];
    } else {
        o.scale.y = o.scale.x += 0.01f;
        if (o.channels.alpha > 15) {
            o.channels.alpha -= 15;
            o.channels.blue -= 15;
            o.channels.green -= 15;
        } else {
            return false;
        }
    }
    return true;
}

template <class Object>
__forceinline void UpdateFan(Object& o) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    switch (o.sequence) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (o.SpawnOnHit(0, 1, 4)) {
            --o.lifetime;
            return;
        }
        if (o.action_data[0] == 0) {
            if (o.position.y <= o.GroundHeight()) {
                o.action_data[0] = 1;
                o.parameters[1] = 0;
            }
            if (o.sequence_time % 5 == 0) {
                Scatter(o, 811, 1, 4);
            }
            if (OutsideStage(o)) {
                o.action_data[0] = 1;
                o.parameters[1] = 0;
            }
            ObjectSetup::StartMotion(o);
        } else {
            if (o.action_data[1] == 0) {
                o.action_data[1] = 1;
#ifndef TH123_MATCH_RETAIL_LAYOUT
                if (!o.linked_parent) {
                    --o.lifetime;
                    return;
                }
#endif
                ++o.linked_parent->action_data[1];
                Scatter(o, 811, 8, 4);
            }
            o.speed.y = o.speed.x = 0;
            o.scale.y = o.scale.x *= 0.95f;
            if (o.scale.x <= 0.3f && !Fade(o, 12)) {
                --o.lifetime;
                return;
            }
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        SpinDust(o);
        if (!ShrinkDust(o)) {
            --o.lifetime;
            return;
        }
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        o.SetExtraBox(static_cast<int>(-32 * o.scale.x), 10, 0, -10,
                    static_cast<short>(o.rotation.z), 0, 0);
        if (!o.linked_parent) {
            --o.lifetime;
            return;
        }
        UpdateLink(o);
        if (o.linked_parent->action_data[0] == 1) {
            o.collision_limit = 0;
            if (!Fade(o, 10)) {
                --o.lifetime;
                return;
            }
        }
        break;
    case 12:
        if (Interrupted(o)) {
            for (int i = 0; i < 4; ++i) {
                o.CreateEffect(201, o.position.x, o.position.y, o.direction, 1);
            }
            --o.lifetime;
            return;
        }
        if (o.sequence_time % 3 == 0) {
            SpawnMote(o, 811, 13, 50);
        }
        if (o.position.x >= g_Camera.right || o.position.x <= g_Camera.left ||
            o.position.y >= g_Camera.top) {
            --o.lifetime;
            o.fighter->PlayCharacterSound(15);
            float args[] = {o.parameters[0], 0, 14};
            o.Spawn(811, o.position.x, o.position.y, o.direction, 1, args, 3);
            return;
        }
        ObjectSetup::StartMotion(o);
        break;
    case 13:
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        RisingMote(o);
        break;
    case 14:
        if (o.action_data[0] == 0 &&
            ((o.fighter->action >= 50 && o.fighter->action <= 149) ||
             o.action_data[1] >= o.action_data[4])) {
            o.action_data[0] = 1;
        }
        if (o.action_data[0] >= 1) {
            ++o.action_data[0];
            o.scale.y = o.scale.x *= 0.98f;
            if (o.action_data[0] >= 15 && !Fade(o, 10)) {
                --o.lifetime;
                return;
            }
        }
        break;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

__forceinline void ExpandBurst(CharacterObjectExBase& o, float*& burst_params) {
    burst_params = o.parameters;
    o.scale.y = o.scale.x += burst_params[1];
    burst_params[1] *= 0.85f;
    if (burst_params[1] <= 0.05f) {
        burst_params[1] = 0.05f;
    }
}

} // namespace butterfly_objects
