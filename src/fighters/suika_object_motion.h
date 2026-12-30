#pragma once

#include "fighters/suika.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace suika_objects {

typedef SuikaObject Object;

__forceinline bool Fade(Object& o, unsigned char amount) {
    if (o.channels.alpha <= amount) {
        return false;
    }
    o.channels.alpha -= amount;
    return true;
}

__forceinline bool FadeBlue(Object& o, unsigned char amount) {
    if (!Fade(o, amount)) {
        return false;
    }
    o.channels.red -= amount;
    o.channels.green -= amount;
    return true;
}

__forceinline bool FadeRed(Object& o, unsigned char amount) {
    if (!Fade(o, amount)) {
        return false;
    }
    o.channels.blue -= amount;
    o.channels.green -= amount;
    return true;
}

__forceinline void Bounce(Object& o) {
    o.rotation.z += 5;
    o.speed.y -= 1.5f;
    if (o.position.y + o.speed.y <= o.GroundHeight() && o.speed.y < 0) {
        o.speed.y = -o.speed.y;
        if (o.speed.y > 30) {
            o.speed.y = 30;
        }
    }
    o.CheckCancel(3);
    o.CheckGraze(0);
}

__forceinline void ShotHit(Object& o) {
    float args[] = {0, 0, 1};
    o.Spawn(800, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 2;
    o.Spawn(800, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void ScatterShot(Object& o) {
    o.fighter->PlayCharacterSound(4);
    float args[] = {0, 0, 4};
    o.Spawn(800, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 5;
    for (int i = 0; i < 6; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 5.0f;
        o.Spawn(800, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    args[2] = 6;
    o.Spawn(800, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void SlowTo(Object& o, float rate, float limit) {
    o.parameters[1] -= rate;
    if (o.parameters[1] < limit) {
        o.parameters[1] = limit;
    }
    ObjectSetup::StartMotion(o);
}

__forceinline void RingShot(Object& o) {
    o.fighter->PlayCharacterSound(5);
    float args[3];
    for (int angle = 0; angle < 360; angle += 20) {
        args[0] = static_cast<float>(angle);
        args[1] = 17;
        args[2] = 1;
        o.Spawn(801, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    args[2] = 3;
    o.Spawn(801, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void DriftFlake(Object& o) {
    o.scale.y = o.scale.x += 0.01f;
    o.parameters[1] *= 0.98f;
    ObjectSetup::StartMotion(o);
    o.speed.y *= 0.15f;
    o.rotation.z += o.action_values[0];
    o.action_values[0] *= 0.98f;
}

} // namespace suika_objects
