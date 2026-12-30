#pragma once

#include "fighters/suwako_object_skills.h"

namespace suwako_objects {

__forceinline void FountainPulse(Object& object) {
    object.fighter->ShakeCamera(4);
    float args[3] = {0, 0.1f, 4};
    object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(30);
        args[1] = 20.0f - RandomRange(5);
        args[2] = 4;
        object.Spawn(820, object.position.x, object.position.y, object.direction, 1 - 2 * (Sin(-args[0]) > 0),
                     args, 3);
    }
}

__forceinline void SprayWave(Object& object) {
    float args[3];
    args[0] = -10.0f - RandomRange(160);
    args[1] = RandomRange(6) + 12.0f;
    args[2] = 1;
    object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = -10.0f - RandomRange(160);
    args[1] = RandomRange(6) + 12.0f;
    object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void CrushSpray(Object& object) {
    float args[3];
    if (object.sequence_time % 3 == 0) {
        for (int i = 0; i < 2; ++i) {
            args[0] = -60.0f - RandomRange(60);
            args[1] = RandomRange(10) + 15.0f;
            args[2] = 5.0f + (RandomRange(10) >= 4);
            object.Spawn(852, object.position.x - object.direction * static_cast<float>(RandomRange(200)),
                         object.position.y, object.direction, 1, args, 3);
        }
    }
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = static_cast<float>(RandomRange(6));
    args[2] = 7;
    object.Spawn(852, object.position.x - object.direction * static_cast<float>(RandomRange(200)),
                 object.position.y, object.direction, 1 - 2 * (Sin(-args[0]) >= 0), args, 3);
}

__forceinline bool FadeCrush(Object& object) {
    if (!Fade(object, 10)) {
        return false;
    }
    object.speed.y -= 0.25f;
    object.position.y += object.speed.y;
    return true;
}

__forceinline bool FallingRain(Object& object, float& growth, bool heavy) {
    object.rotation.z += object.action_values[2];
    if (!object.action_data[0]) {
        object.action_values[1] += heavy ? 0.075f : 0.15f;
        if (object.action_values[1] > 1) {
            object.action_values[1] = 1;
            object.collision_limit = 1;
            object.action_data[0] = 1;
        }
        object.scale.y = object.scale.x = growth * object.action_values[1];
    } else if (object.collision_limit <= 0) {
        SplitRain(object, false, 853, heavy);
        return false;
    }
    if (heavy) {
        object.speed.y -= 0.2f;
        if (object.speed.y <= -4) {
            object.speed.y = -4;
        }
    } else {
        object.speed.y -= 0.125f;
        if (object.speed.y <= -object.action_values[3]) {
            object.speed.y = -object.action_values[3];
        }
    }
    if (object.position.y <= object.GroundHeight()) {
        SplitRain(object, true, 853, heavy);
        return false;
    }
    if (object.position.x > 1380 || object.position.x < -100 || object.position.y < -200) {
        return false;
    }
    return true;
}

__forceinline void DropStone(Object& object) {
    object.SetSequence(3);
    object.speed.x *= -0.5f;
    object.speed.y = 7.5f;
}

__forceinline void SplitColumn(Object& object) {
    float args[3];
    for (float i = 0; i < 6; ++i) {
        args[0] = -static_cast<float>(RandomRange(60)) - 60;
        args[1] = RandomRange(10) + 20.0f;
        args[2] = i + 2;
        object.Spawn(856, object.position.x - 150 + RandomRange(300), object.position.y - RandomRange(200),
                     object.direction, 1, args, 3);
    }
    args[2] = 10;
    object.Spawn(856, object.position.x - object.direction * 31, object.position.y - 97, object.direction, 1,
                 args, 3);
}

__forceinline void ColumnPulse(Object& object) {
    float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(23) + 2.0f, 8};
    object.Spawn(856, object.position.x + object.direction * 150, object.position.y, object.direction,
                 1 - static_cast<int>(Sin(-args[0]) * 2), args, 3);
    if (object.sequence_time % 5 == 0) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 1;
        object.Spawn(856, object.position.x, object.position.y - 630, object.direction, 1, args, 3);
        object.ShakeCamera(4);
    }
}

__forceinline void Brighten(Object& object) {
    if (object.channels.alpha <= 245) {
        object.channels.alpha += 10;
    } else {
        object.channels.alpha = 255;
    }
}

__forceinline bool FadeToRed(Object& object, int step) {
    if (!Fade(object, step)) {
        return false;
    }
    object.channels.blue -= step;
    object.channels.green -= step;
    return true;
}

__forceinline void GatherFlame(Object& object) {
    float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(8) + 2.0f, 3};
    object.Spawn(859, object.position.x + RandomRange(60) - 30, object.position.y + RandomRange(60) - 30,
                 object.direction, -1, args, 3);
}

__forceinline void ScatterFlame(Object& object) {
    float args[3];
    for (int i = 0; i < 12; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(15) + 18.0f;
        args[2] = 3;
        object.Spawn(859, object.position.x, object.position.y + 100, object.direction, 1, args, 3);
    }
    args[2] = 7;
    object.Spawn(859, object.position.x, object.position.y + 100, object.direction, 1, args, 3);
}

__forceinline void ExpandFlame(Object& object, float* const& values, double minimum) {
    float& width = object.scale.x;
    width += values[1];
    values[1] -= 0.05f;
    if (values[1] <= minimum) {
        values[1] = static_cast<float>(minimum);
    }
    object.scale.y = width;
}

__forceinline void WaveImpact(Object& object) {
    object.SetSequence(2);
    object.speed.x = 0;
    object.speed.y = 0;
    object.position.y = 0;
    object.CreateEffect(127, object.position.x, 0, object.direction, -1);
    object.CreateEffect(127, object.position.x, object.position.y, -object.direction, -1);
    float args[4] = {0, 0, 4, 0};
    object.Spawn(863, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(8);
}

__forceinline void GroundWaves(Object& object) {
    if (object.position.x + object.direction * object.sequence_time * 20 >= -100 &&
        object.position.x + object.direction * object.sequence_time * 20 <= 1380) {
        float args[4] = {0, 0, 3, 0};
        object.Spawn(863, object.position.x + object.direction * object.sequence_time * 20, object.position.y,
                     object.direction, 1, args, 4);
    }
    if (object.position.x - object.direction * object.sequence_time * 20 >= -100 &&
        object.position.x - object.direction * object.sequence_time * 20 <= 1380) {
        float args[4] = {0, 0, 3, 0};
        object.Spawn(863, object.position.x - object.direction * object.sequence_time * 20, object.position.y,
                     object.direction, 1, args, 4);
    }
}

__forceinline void BeamContact(Object& object) {
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (object.collision != AttackObject::kNoContact && ++object.action_data[1] >= 5) {
        object.action_data[1] = 0;
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool FadeBeam(Object& object) {
    object.collision_limit = 0;
    object.scale.y *= 0.99f;
    object.scale.x += 0.2f;
    if (object.channels.alpha <= 5) {
        return false;
    }
    object.channels.alpha -= 5;
    return true;
}

__forceinline void BeamSpark(Object& object, short action, int range, float speed) {
    float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(range) * 0.1f + speed, 12};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void OpenBeam(Object& object) {
    float args[3];
    args[0] = object.rotation.z;
    object.SetSequence(5);
    args[2] = 6;
    object.scale.x = 4;
    object.scale.y = 2;
    object.action_data[0] = 0;
    object.action_data[1] = 0;
    args[1] = 0;
    object.Spawn(869, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(11);
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
}

}  // namespace suwako_objects
