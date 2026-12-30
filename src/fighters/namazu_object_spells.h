#pragma once

#include "fighters/namazu_object_motion.h"

namespace namazu_objects {

__forceinline void FollowDash(float& vx, Object& o) {
    if (o.sequence_time % 2 == 0) {
        float args[] = {0, 0, 11};
        o.Spawn(848, o.position.x + RandomRange(60) - 30,
                o.position.y + RandomRange(60) - 30, o.direction, 1, args, 3);
    }
    o.direction = o.fighter->direction;
    vx -= 2;
    o.speed.y += 0.2f;
    if (vx < 0) {
        vx = 0;
    }
    if (o.speed.y > 0) {
        o.speed.y = 0;
    }
    o.action_values[0] += vx * o.direction;
    o.action_values[1] += o.speed.y;
    o.position.x = o.fighter->position.x + o.action_values[0];
    o.position.y = o.fighter->position.y + o.action_values[1];
    if (o.fighter->action != 305) {
        o.action_data[0] = 1;
    }
}

__forceinline void RollRock(Object& o) {
    o.parameters[0] += o.action_values[0];
    o.action_values[0] *= 0.99f;
    o.parameters[1] *= 0.99f;
}

__forceinline void SpawnPuff(Object& o, short action) {
    float args[3];
    args[0] = 360;
    args[1] = RandomRange(7) + 7.0f;
    args[2] = 2;
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void CloudTrail(Object& o, short action) {
    if (o.sequence_time % 2 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(10));
        args[2] = 1;
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    o.CheckGraze(0);
}

__forceinline void AimCloud(Object& o) {
    o.position.x = o.opponent->position.x;
    o.position.y = o.opponent->position.y + 100;
}

__forceinline void CatchTarget(Object& o) {
    AimCloud(o);
    o.channels.alpha = 0;
    o.layer = -1;
    o.SetSequence(4);
    o.fighter->PlayCharacterSound(53);
}

__forceinline void CloudPulse(Object& o) {
    AimCloud(o);
    o.scale.x = Sin(static_cast<float>(o.sequence_time * 6)) * 0.25f + 1;
    o.scale.y = Sin(static_cast<float>(o.sequence_time * 6 + 45)) * 0.25f + 1;
}

__forceinline void Brighten(Object& o, unsigned char step) {
    if (o.channels.alpha <= 255 - step) {
        o.channels.alpha += step;
    } else {
        o.channels.alpha = 255;
    }
}

// A negative angle keeps a negative remainder. The sprite flips between
// the front and rear layers as it crosses the ends of each half turn.
__forceinline void CloudLayer(Object& o, const float& angle) {
    if (angle >= 0) {
        if (static_cast<int>(angle) % 360 >= 180) {
            o.layer = -1;
        } else if (static_cast<int>(angle) % 360 >= 0) {
            o.layer = 1;
        }
    } else {
        if (static_cast<int>(angle) % 360 < -180) {
            o.layer = 1;
        } else {
            o.layer = -1;
        }
    }
}

__forceinline void DrainTarget(Object& o) {
    if (o.opponent->hp <= 0) {
        o.action_data[0] = 1;
    }
    if (o.opponent->hp >= 7) {
        o.opponent->hp -= 6;
    } else if (o.opponent->hp > 0) {
        o.opponent->hp = 1;
    }
    Brighten(o, 20);
    if (o.opponent->hp <= 1 || o.SpawnOnHit(0, 0, 0) || o.sequence_time >= 300 ||
        (o.fighter->action >= 600 && o.fighter->action <= 689 &&
         o.fighter->sequence == 0 && o.fighter->frame == 0)) {
        o.action_data[0] = 1;
    }
    if (o.sequence_time % 15 == 0) {
        float args[3];
        args[0] = RandomRange(175) + 100.0f;
        args[1] = RandomRange(150) + 50.0f;
        args[2] = 3;
        o.SpawnChild(852, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void GrowEmitter(Object& o) {
    if (o.action_data[0] == 0) {
        o.scale.y = o.scale.x = 1 - o.action_values[0];
        o.action_values[0] *= 0.85f;
        if (o.action_values[0] <= 0.005f) {
            o.action_values[0] = 0;
            o.action_data[0] = 1;
        }
    }
    if (o.action_data[0] == 2) {
        o.scale.y = o.scale.x *= 0.8f;
    }
}

__forceinline void FollowEmitter(Object& o) {
    if ((o.fighter->action == 601 || o.fighter->action == 651) &&
        o.fighter->sequence == 1) {
        o.FollowSource(105, 146);
    } else {
        o.action_data[0] = 2;
    }
    if (o.sequence_time % 5 == 0) {
        float args[3];
        args[0] = 30.0f - RandomRange(60);
        args[1] = ObjectSetup::RandomStep(40, 0.1f) + 2;
        args[2] = 1;
        o.Spawn(851, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void SpawnColumn(Object& o) {
    float args[3];
    args[0] = -60.0f - RandomRange(60);
    args[1] = ObjectSetup::RandomStep(120, 0.1f) + 10;
    args[2] = 1;
    o.Spawn(854, o.position.x + 100 - RandomRange(200), o.position.y, o.direction, 1, args, 3);
    args[0] = static_cast<float>(o.sequence_time * 5 + RandomRange(6));
    args[1] = 25;
    args[2] = 3;
    if (args[0] >= 0 && args[0] <= 180) {
        o.Spawn(854, o.position.x, o.position.y, o.direction, 1, args, 3);
    } else {
        o.Spawn(854, o.position.x, o.position.y, o.direction, -1, args, 3);
    }
}

__forceinline void TrackColumn(Object& o) {
    if (o.position.x > o.opponent->position.x) {
        o.speed.x -= o.direction * 0.1f;
    }
    if (o.position.x < o.opponent->position.x) {
        o.speed.x += o.direction * 0.1f;
    }
    if (o.speed.x > 2) {
        o.speed.x = 2;
    }
    if (o.speed.x < -2) {
        o.speed.x = -2;
    }
}

__forceinline void CloudRing(Object& o) {
    for (float i = 0; i < 8; ++i) {
        float args[] = {i * 45, i * 40 + 40, 3};
        o.SpawnChild(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void CloudDebris(Object& o) {
    float args[3];
    for (int i = 0; i < 6; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 5;
        args[2] = 5;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(125) * 0.1f + 5;
        args[2] = 6;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void BurstCloud(Object& o) {
    o.fighter->PlayCharacterSound(54);
    float args[] = {0, 0, 7};
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 8;
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    for (int i = 0; i < 16; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(25) + 7.0f;
        args[2] = 9;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void ChargeBurst(Object& o) {
    if ((o.fighter->action == 607 || o.fighter->action == 657) && o.fighter->sequence <= 1) {
        if (o.action_data[0] == 0) {
            o.scale.y += 0.1f;
            if (o.scale.y >= 1) {
                o.scale.y = 1;
                if (o.sequence_time >= 20) {
                    o.action_data[0] = 1;
                }
            }
        }
        if (o.action_data[0] == 1) {
            o.scale.x = (1 - o.action_values[0]) * 0.9f + 0.1f;
            o.action_values[0] *= 0.9f;
        }
        o.FollowSource(-20, 0);
    } else {
        o.action_data[0] = 2;
    }
}

} // namespace namazu_objects
