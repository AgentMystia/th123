#pragma once

#include "fighters/namazu_object_motion.h"

#include <cmath>

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace namazu_objects {

// The line uses last tick's dimensions for its collision box. Its endpoint
// follows the rock, while the other end stays at the spawn position.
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

__forceinline void BurstMine(Object& o) {
    float args[3];
    args[0] = 0;
    args[1] = 0;
    if (o.fighter->skill_levels[8] >= 4) {
        args[2] = 5;
    } else if (o.fighter->skill_levels[8] >= 3) {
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

__forceinline bool BeamActive(const Object& o) {
    return o.fighter->action == 520 || o.fighter->action == 521 ||
           o.fighter->action == 522 || o.fighter->action == 523;
}

__forceinline void BeamOrigin(Object& o) {
    o.position.x = o.fighter->position.x + o.direction * 95;
    o.position.y = o.fighter->position.y + 145;
}

__forceinline void SweepBeam(Object& o) {
    o.action_values[0] += 3;
    if (o.action_values[0] > 90) {
        o.action_values[0] = 90;
    }
    o.rotation.z = Sin(o.action_values[0]) * o.parameters[0];
    if (o.frame >= 1) {
        o.action_values[1] += 9;
        if (o.action_values[1] > 90) {
            o.action_values[1] = 90;
        }
        o.scale.y = Sin(o.action_values[1]) * 2;
        if (o.collision == Object::kGrazed) {
            ++o.collision_limit;
            o.collision = Object::kNoContact;
        }
        if (o.collision != Object::kNoContact) {
            ++o.action_data[0];
            if (o.action_data[0] >= 10) {
                o.action_data[0] = 0;
                o.collision = Object::kNoContact;
            }
        }
    }
}

__forceinline void SlowBurstRock(Object& o) {
    o.parameters[1] -= 0.02f;
    if (o.parameters[1] < 2) {
        o.parameters[1] = 2;
    }
    ObjectSetup::StartMotion(o);
    o.rotation.z = o.parameters[0];
}

__forceinline void GrowBurst(Object& o) {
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

__forceinline void SpawnWave(Object& o, float* args, float speed, float phase) {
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

__forceinline void InterruptOrbit(Object& o) {
    for (int i = 0; i < 4; ++i) {
        o.CreateEffect(201, o.position.x, o.position.y, o.direction, 1);
    }
}

__forceinline void Orbit(Object& o, bool contracting) {
    ++o.action_data[4];
    if (contracting) {
        o.parameters[1] = Cos(o.sequence_time * 9) * 150 + 150;
    }
    o.position.x = Cos(o.parameters[0] + o.action_data[4] * 4) * o.parameters[1] * o.direction +
                   o.action_values[0];
    o.position.y = Sin(o.parameters[0] + o.action_data[4] * 4) * o.parameters[1] +
                   o.action_values[1];
}

__forceinline void OrbitTrail(Object& o) {
    if (o.sequence_time % 3 == 0) {
        SpawnMote(o, 820, 3, 50);
    }
    o.CheckGraze(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[0];
        if (o.action_data[0] >= 20) {
            o.action_data[0] = 0;
            o.collision = Object::kNoContact;
        }
    }
}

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

__forceinline void SeekOrb(Object& o) {
    if (o.direction * (o.position.x - o.linked_parent->position.x) < 0) {
        o.speed.x += 0.2f;
        if (o.speed.x > 6) {
            o.speed.x = 6;
        }
    }
    if (o.direction * (o.position.x - o.linked_parent->position.x) > 0) {
        o.speed.x -= 0.2f;
        if (o.speed.x < -6) {
            o.speed.x = -6;
        }
    }
    if (o.position.y - o.linked_parent->position.y > 0) {
        o.speed.y -= 0.2f;
        if (o.speed.y < -6) {
            o.speed.y = -6;
        }
    }
    if (o.position.y - o.linked_parent->position.y < 0) {
        o.speed.y += 0.2f;
        if (o.speed.y > 6) {
            o.speed.y = 6;
        }
    }
}

// Keep this exit separate from the interruption path so VC8 can share
// the original alpha cutoff with the other beam states.
__forceinline bool BeamFade(Object& o) {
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

} // namespace namazu_objects
