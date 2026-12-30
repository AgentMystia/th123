#pragma once

#include "fighters/komachi_object_motion.h"

namespace komachi_objects {

__forceinline void ExtendWave(Object& object) {
    float args[] = {0, 0, 0};
    object.Spawn(857, object.position.x + object.direction * 150, object.position.y,
                 object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(20);
    for (int i = 0; i < 360; i += 30) {
        args[0] = i + 30.0f + RandomRange(30);
        args[1] = 10;
        args[2] = 2;
        if (args[0] >= 0 && args[0] <= 180) {
            object.Spawn(817, object.position.x + object.direction * 180,
                         object.position.y, object.direction, 1, args, 3);
        } else {
            object.Spawn(817, object.position.x + object.direction * 180,
                         object.position.y, object.direction, -1, args, 3);
        }
    }
}

__forceinline void CoinBurst(Object& object, float* args, bool reverse) {
    for (int i = 0; i < 6; ++i) {
        args[0] = RandomRange(90) - 45.0f;
        args[1] = RandomRange(15) + 5.0f;
        args[2] = 3;
        object.Spawn(851, object.position.x, object.position.y,
                     reverse ? -object.direction : object.direction, 1, args, 3);
    }
}

__forceinline bool RaiseCoin(Object& object) {
    object.scale.x += 0.005f;
    if (object.scale.x > 1) {
        object.scale.x = 1;
    }
    object.scale.y = object.scale.x;
    if (object.channels.alpha <= 250) {
        object.channels.alpha += 5;
    } else {
        object.channels.alpha = 255;
    }
    object.position.x = object.opponent->position.x;
    object.position.y = object.opponent->position.y + 100 + object.action_values[0];
    object.action_values[0] += 1;
    if (object.fighter->sequence == 1 && object.fighter->frame == 14) {
        object.SetSequence(0);
        object.scale.y = object.scale.x = 6;
        float args[] = {0, 0.6f, 2};
        object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
        CoinBurst(object, args, false);
        CoinBurst(object, args, true);
        return false;
    }
    return true;
}

__forceinline bool FallingSpirit(Object& object) {
    object.scale.y = object.scale.x += object.action_values[0];
    object.speed.y -= 0.3f;
    object.action_values[0] -= 0.3f;
    if (object.action_values[0] < 0.05f) {
        object.action_values[0] = 0.05f;
    }
    return object.sequence_time < 30 || Fade(object, 15);
}

// The two sets of wisps orbit opposing centers. Both use the caster's
// elevation until the ring closes and each wisp flies to the other end.
__forceinline void Orbit(Object& object, bool returning, bool close) {
    if (close) {
        object.parameters[1] -= 10;
        if (object.parameters[1] < 0) {
            object.parameters[1] = 0;
        }
    } else if (returning) {
        object.parameters[0] -= 2;
    } else {
        object.parameters[0] += 2;
    }
    if (returning) {
        object.position.x = object.opponent->position.x +
                            object.direction * (Cos(-object.parameters[0]) * object.parameters[1]);
    } else {
        object.position.x = object.fighter->position.x +
                            object.direction * (Cos(-object.parameters[0]) * object.parameters[1]);
    }
    object.position.y = (object.fighter->position.y + Sin(-object.parameters[0]) * object.parameters[1]) *
                            0.2f + 100 + object.action_values[0];
    if ((returning || !close) && Sin(object.parameters[0]) >= 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
}

__forceinline bool Exchange(Object& object, bool returning) {
    if (object.fighter->action != 604) {
        --object.lifetime;
        return false;
    }
    if (!object.action_data[0]) {
        Orbit(object, returning, false);
        object.parameters[1] += object.action_values[1];
        object.action_values[1] *= 0.95f;
        object.action_values[0] += object.speed.y;
        if (object.position.y >= 150) {
            object.speed.y -= 0.5f;
            if (object.speed.y < 0) {
                object.speed.x = 0;
                object.action_data[0] = 1;
            }
        }
    }
    if (object.action_data[0] == 1) {
        Orbit(object, returning, false);
        if (++object.action_data[1] >= 45) {
            object.action_data[0] = 2;
            object.action_data[1] = 0;
        }
    }
    if (object.action_data[0] == 2) {
        Orbit(object, returning, true);
        if (!object.parameters[1]) {
            object.action_data[0] = 3;
        }
    }
    if (object.action_data[0] == 3) {
        const float dy = (returning ? object.fighter->position.y : object.opponent->position.y) +
                         100 - object.position.y;
        const float dx = (returning ? object.fighter->position.x : object.opponent->position.x) -
                         object.position.x;
        object.parameters[0] = -Atan2(dy, dx * object.direction);
        object.SetVelocity(object.parameters[0], 20);
        if (Square(dy) + Square(dx) <= 100) {
            object.position.x = returning ? object.fighter->position.x : object.opponent->position.x;
            object.position.y = (returning ? object.fighter->position.y : object.opponent->position.y) + 100;
            if (!returning && !object.fighter->action_data[0]) {
                object.fighter->action_data[0] = 1;
            }
            --object.lifetime;
            return false;
        }
        Move(object);
    }
    return true;
}

__forceinline void DropTrail(Object& object) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(50) * 0.01f + 5;
    args[2] = 1;
    object.Spawn(856, object.position.x + 30 - RandomRange(60),
                 object.position.y + 30 - RandomRange(60), object.direction, 1, args, 3);
    if (object.sequence_time % 2 == 0) {
        float halo[] = {object.parameters[0], 0, 4};
        object.Spawn(856, object.position.x, object.position.y, object.direction, 1, halo, 3);
    }
}

__forceinline void DropImpact(Object& object, bool story) {
    if (!story) {
        object.fighter->ShakeCamera(5);
    }
    object.fighter->PlayCharacterSound(54);
    float args[3];
    for (float i = 0; i < 8; ++i) {
        args[0] = -static_cast<float>(RandomRange(160)) - 10;
        args[1] = RandomRange(200) * 0.01f + 20;
        args[2] = story ? 7.0f : 1.0f;
        object.Spawn(story ? 901 : 856, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    args[0] = 0;
    args[1] = 0;
    args[2] = story ? 8.0f : 2.0f;
    object.Spawn(story ? 901 : 856, object.position.x, object.position.y, object.direction, -1, args, 3);
    if (story) {
        args[2] = 9;
        object.Spawn(901, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline bool DropSpark(Object& object, float decay) {
    object.parameters[1] *= decay;
    ObjectSetup::StartMotion(object);
    if (object.sequence_time >= object.action_data[0]) {
        object.scale.y = object.scale.x *= 0.98f;
        if (!Fade(object, 5)) {
            return false;
        }
    }
    Move(object);
    return true;
}

__forceinline bool DropSpin(Object& object) {
    object.parameters[1] *= 0.95f;
    ObjectSetup::StartMotion(object);
    object.rotation.z += object.action_values[1];
    object.action_values[1] *= 0.95f;
    object.scale.y = object.scale.x += 0.005f;
    if (!Fade(object, 5)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool BarrierStart(Object& object, bool story) {
    object.scale.y = object.scale.x *= 0.9f;
    if (object.sequence_time >= 15) {
        if (object.sequence_time == 15) {
            float args[] = {0, 0, 1};
            object.Spawn(story ? 901 : 861, object.position.x, object.position.y,
                         object.direction, 1, args, 3);
        }
        return Fade(object, 10);
    }
    return true;
}

__forceinline void BarrierSlide(Object& object, float width, bool overlay) {
    object.action_values[0] += overlay ? 8 : 2;
    object.action_values[0] += (width - object.scale.x) * (overlay ? 30 : 10);
    object.SetUV(0, object.action_values[0]);
}

} // namespace komachi_objects
