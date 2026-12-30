#pragma once

#include "fighters/komachi_object_motion.h"

namespace komachi_objects {

__forceinline void SplitGhost(Object& object, unsigned int spread, float sequence, float* args) {
    for (float i = 0; i < 4; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(spread) + 6.0f;
        args[2] = sequence;
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool StoryGhost(Object& object) {
    if (object.fighter->hp <= 0) {
        float args[3];
        SplitGhost(object, 10, 1, args);
        --object.lifetime;
        return false;
    }
    if (object.channels.alpha < 245) {
        object.channels.alpha += 10;
    } else {
        object.channels.alpha = 255;
    }
    object.speed.y = Sin(object.sequence_time * 4.0f) * object.action_values[0];
    object.scale.y = object.scale.x = Sin(object.sequence_time * 6.0f) * 0.2f + 1;
    Move(object);
    if (object.fighter->action == 711 && object.fighter->action_data[0] == 1) {
        object.action_data[0] = 1;
    }
    if (object.action_data[0] == 1 && ++object.action_data[1] >= object.parameters[1] * 2) {
        object.collision_limit = 1;
        object.SetSequence(2);
        object.channels.alpha = 255;
        float args[] = {0, 0, 3};
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        if (g_Difficulty == 3) {
            SplitGhost(object, 16, 4, args);
        }
        object.speed.y = object.speed.x = 0;
        object.scale.y = object.scale.x = 1;
        return false;
    }
    return true;
}

__forceinline bool GhostSpark(Object& object) {
    object.parameters[1] -= 0.5f;
    if (object.parameters[1] <= 0.2f) {
        object.parameters[1] = 0.2f;
    }
    ObjectSetup::StartMotion(object);
    if (!Fade(object, 10)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool Chase(Object& object) {
    object.action_values[0] *= 0.7f;
    if (object.action_values[0] <= 0.25f) {
        object.action_values[0] = 0.25f;
    }
    object.TurnTowardOpponent(0, 0.5f, 100);
    object.SetVelocity(object.parameters[0], object.parameters[1] * object.action_values[0]);
    object.CheckGraze(2);
    if (object.collision_limit <= 0 || object.fighter->hp <= 0 || object.sequence_time >= 180) {
        object.action_data[0] = 1;
    }
    if (object.action_data[0] == 1) {
        object.collision_limit = 0;
        if (!Fade(object, 10)) {
            return false;
        }
    }
    Move(object);
    if (object.position.x > kStageWidth + 100 || object.position.x < -100 ||
        object.position.y > 1060 || object.position.y < -200) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool StoryBarrier(Object& object, bool overlay) {
    BarrierSlide(object, 2, overlay);
    if (object.fighter->action != 720) {
        object.action_data[0] = 1;
    }
    if (object.action_data[0] == 1) {
        return EndBarrier(object);
    }
    if (!overlay && std::fabs(object.position.x - object.opponent->position.x) <= object.scale.x * 100) {
        object.opponent->movement_scale.x = 0.1f;
    }
    return true;
}

__forceinline bool StoryDrop(Object& object) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(50) * 0.01f + 5;
    args[2] = 6;
    object.Spawn(901, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (object.IsLanding()) {
        DropImpact(object, true);
        --object.lifetime;
        return false;
    }
    object.position.y += object.speed.y;
    return true;
}

__forceinline void StoryShards(Object& object) {
    for (float i = 0; i < 4; ++i) {
        float args[3];
        args[0] = RandomRange(40) + i * 90;
        args[1] = RandomRange(150) * 0.01f + 15;
        args[2] = 1;
        object.Spawn(902, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

} // namespace komachi_objects
