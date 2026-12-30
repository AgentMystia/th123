#pragma once

#include "fighters/suika_object_skills.h"

namespace suika_objects {

__forceinline void FireTrail(Object& o, int radius, float size) {
    if (o.sequence_time % 3 == 0) {
        float args[] = {0, 0, 5, size};
        o.Spawn(815, o.position.x + RandomRange(radius * 2) - radius,
                o.position.y + RandomRange(radius * 2) - radius, o.direction, 1, args, 4);
    }
}

__forceinline void FireBurst(Object& o, float size, int count, float step, int range) {
    o.fighter->ShakeCamera(4);
    o.fighter->PlayCharacterSound(12);
    float args[] = {0, 0, 3, size};
    o.Spawn(815, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 4;
    for (float i = 0; i < count; i += 1) {
        args[0] = i * step - 20 + RandomRange(40);
        args[1] = RandomRange(range) + 10.0f;
        o.Spawn(815, o.position.x, o.position.y, o.direction, 1, args, 4);
    }
}

__forceinline bool FireActive(const Object& o) {
    return (o.fighter->action == 505 || o.fighter->action == 506 ||
            o.fighter->action == 507 || o.fighter->action == 508) && o.fighter->sequence < 3;
}

__forceinline void ChargeFire(Object& o, float radius, int interval, float speed, bool scattered) {
    o.position.x = o.fighter->position.x - o.fighter->direction * 10;
    o.position.y = o.fighter->position.y + 250;
    if (o.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(200) + radius, 10};
        if (scattered) {
            o.SpawnChild(815, o.position.x + 200 - RandomRange(400), o.position.y + 200 - RandomRange(400),
                         o.direction, 1, args, 3);
        } else {
            o.SpawnChild(815, o.position.x, o.position.y, o.direction, 1, args, 3);
        }
    }
    if (o.sequence_time % interval == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), speed, 11};
        o.SpawnChild(815, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void BoostFire(Object& o) {
    float args[] = {0, 0, 12};
    o.Spawn(815, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 13;
    o.Spawn(815, o.position.x, o.position.y, o.direction, 1, args, 3);
    o.NextSequence();
}

__forceinline void ReleaseFire(Object& o, int stage) {
    float args[3];
    if (o.parameters[3] == 0) {
        args[1] = 30;
        if (stage > 0) {
            if (o.fighter->skill_levels[4] >= 2) {
                args[1] = stage == 1 ? 20.0f : 15.0f;
            }
            if (o.fighter->skill_levels[4] >= 3) {
                args[1] = stage == 1 ? 15.0f : 13.0f;
            }
            if (o.fighter->skill_levels[4] >= 4) {
                args[1] = stage == 1 ? 12.5f : 12.0f;
            }
        }
    } else {
        args[1] = 30;
        if (stage > 0) {
            if (o.fighter->skill_levels[4] >= 2) {
                args[1] = stage == 1 ? 32.0f : 35.0f;
            }
            if (o.fighter->skill_levels[4] >= 3) {
                args[1] = stage == 1 ? 35.0f : 37.5f;
            }
            if (o.fighter->skill_levels[4] >= 4) {
                args[1] = stage == 1 ? 37.5f : 40.0f;
            }
        }
    }
    args[2] = static_cast<float>(stage);
    args[0] = -Atan2(o.opponent->position.y + 100 - o.position.y,
                     o.direction * (o.opponent->position.x - o.position.x));
    if (args[0] < 0) {
        args[0] = 0;
    }
    if (args[0] > 60) {
        args[0] = 60;
    }
    o.Spawn(815, o.position.x, o.position.y, o.direction, 1, args, 3);
    o.fighter->PlayCharacterSound(17);
}

__forceinline void OrbitFire(Object& o) {
    o.parameters[1] *= 0.9f;
    o.position.x = Cos(o.parameters[0]) * o.parameters[1] + o.linked_parent->position.x;
    o.position.y = Sin(o.parameters[0]) * o.parameters[1] + o.linked_parent->position.y;
}

__forceinline void ScatterFire(Object& o) {
    ObjectSetup::StartMotion(o);
    o.action_values[0] += o.direction * o.speed.x;
    o.action_values[1] += o.speed.y;
    o.position.x = o.linked_parent->position.x + o.action_values[0];
    o.position.y = o.linked_parent->position.y + o.action_values[1];
    o.speed.x = 0;
    o.speed.y = 0;
    o.scale.x += 0.1f;
}

__forceinline bool BurnOut(Object& o, unsigned char step, unsigned char fade, bool clear) {
    if (o.channels.green >= step) {
        o.channels.green -= step;
        o.channels.blue -= step;
    } else {
        if (clear) {
            o.channels.green = 0;
            o.channels.blue = 0;
        }
        if (o.channels.alpha < fade) {
            return false;
        }
        o.channels.alpha -= fade;
    }
    return true;
}

__forceinline bool SpinFragment(Object& o, float rate) {
    o.parameters[1] *= rate;
    o.action_values[0] *= 0.995f;
    o.rotation.z += o.action_values[0];
    o.scale.y = o.scale.x += 0.01f;
    return FadeRed(o, 10);
}

__forceinline bool UpdateSparks(Object& o) {
    if (o.sequence == 0) {
        if (o.SpawnOnHit(1, 3, 5)) {
            return false;
        }
        if (o.sequence_time % 5 == 0) {
            Sparks(o, 1);
        }
        if (o.sequence_time >= o.parameters[3]) {
            return false;
        }
    }
    if (o.sequence == 1) {
        o.scale.y = o.scale.x -= 0.05f;
        if (!FadeRed(o, 20)) {
            return false;
        }
    }
    if (o.sequence == 2) {
        o.scale.y = o.scale.x += 0.4f;
        if (!FadeRed(o, 15)) {
            return false;
        }
    }
    if (o.sequence == 3) {
        if (!SpinFragment(o, 0.95f)) {
            return false;
        }
        ObjectSetup::StartMotion(o);
    }
    if (o.sequence == 4) {
        if (o.SpawnOnHit(1, 3, 5)) {
            return false;
        }
        if (o.sequence_time % 5 == 0) {
            Sparks(o, 5);
        }
        if (o.sequence_time >= o.parameters[3]) {
            return false;
        }
    }
    if (o.sequence == 5) {
        o.scale.y = o.scale.x -= 0.05f;
        if (!FadeRed(o, 20)) {
            return false;
        }
    }
    return true;
}

} // namespace suika_objects
