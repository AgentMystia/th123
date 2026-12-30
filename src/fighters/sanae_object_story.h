#pragma once

#include "fighters/sanae_object_motion.h"
#include "battle/info_manager.h"

namespace sanae_objects {

__forceinline bool SplitStorySnake(Object& object) {
    object.parameters[1] *= 0.9f;
    if (object.parameters[1] < 2) {
        object.parameters[1] = 2;
    }
    ObjectSetup::StartMotion(object);
    const float heading = static_cast<float>(
        static_cast<int>(-Atan2(object.speed.y, object.direction * object.speed.x)) % 180);
    const float target = -Atan2(object.opponent->position.y + 100 - object.position.y,
                                object.opponent->position.x - object.position.x);
    if (object.sequence_time % 10 == 0) {
        ++object.action_data[0];
    }
    if (object.action_data[0] >= 45) {
        object.action_data[0] = 45;
    }
    if (std::abs(static_cast<int>(target - heading)) > object.action_data[0]) {
        return false;
    }
    float args[] = {object.parameters[0], 5, 1};
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 4;
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    --object.lifetime;
    return true;
}

__forceinline void GroundBurst(Object& object, bool terminal) {
    object.fighter->PlayCharacterSound(terminal ? 38 : 52);
    float args[3];
    for (int i = 0; i < (terminal ? 6 : 3); ++i) {
        args[0] = -45.0f - RandomRange(90);
        args[1] = RandomRange(5) + (terminal ? 15.0f : 10.0f);
        args[2] = 4;
        object.Spawn(910, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    if (!terminal) {
        args[2] = 4;
        object.Spawn(910, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    args[2] = terminal ? 7.0f : 5.0f;
    object.Spawn(910, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    --object.lifetime;
}

__forceinline void ScatterStones(Object& object, bool on_ground) {
    float args[3];
    for (int i = 0; i < 3; ++i) {
        args[0] = -static_cast<float>(RandomRange(on_ground ? 160 : 140)) -
                  (on_ground ? 10.0f : 20.0f);
        args[1] = RandomRange(on_ground ? 4 : 10) + (on_ground ? 3.0f : 10.0f);
        args[2] = 4;
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (on_ground) {
        args[1] = object.scale.x;
        args[2] = 3;
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    --object.lifetime;
}

__forceinline void LaunchStone(Object& object) {
    int hops;
    switch (g_Difficulty) {
    case 3: hops = 5; break;
    case 2: hops = 4; break;
    case 1: hops = 3; break;
    case 0: hops = 2; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default: hops = 2; break;
#endif
    }
    if (object.action_data[1] <= hops) {
        if (RandomRange(100) <= 20) {
            object.direction = -object.direction;
        }
        object.speed.x = RandomRange(20) * 0.1f + 2;
        object.speed.y = RandomRange(4) + 6.0f;
        ++object.action_data[1];
        object.SetSequence(6);
    } else {
        GroundBurst(object, true);
    }
}

__forceinline void StoryDustPosition(Object& object) {
    object.position.x = object.action_values[1] + object.direction *
                        (Cos(-object.parameters[0]) * object.parameters[1]);
    object.position.y = object.action_values[2] +
                        Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline bool StoryDust(Object& object) {
    object.parameters[1] *= 0.95f;
    object.scale.y = object.scale.x *= 0.98f;
    object.rotation.z += object.action_values[0];
    if (object.fighter->IsHit()) {
        object.action_data[0] = 2;
    }
    if (object.action_data[0] == 0) {
        if (object.channels.alpha <= 240) {
            object.channels.alpha += 15;
        } else {
            object.channels.alpha = 255;
            object.action_data[0] = 1;
        }
        StoryDustPosition(object);
    }
    if (object.action_data[0] == 1) {
        ++object.action_data[1];
        StoryDustPosition(object);
        object.action_data[0] = 2;
    }
    if (object.action_data[0] == 2) {
        StoryDustPosition(object);
        return FadeBeforeZero(object, 5);
    }
    return true;
}

__forceinline bool ChargeGlow(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * object.parameters[0];
    object.position.y = object.fighter->position.y + object.parameters[1];
    object.scale.x += 0.001f;
    object.scale.y += 0.001f;
    if (object.channels.blue < 250) {
        object.channels.blue += 5;
    } else {
        object.channels.blue = 255;
        object.channels.green += 4;
    }
    if (object.sequence_time >= 120) {
        object.SetSequence(2);
        float args[] = {0, 0, 3};
        object.SpawnChild(989, object.position.x, object.position.y, object.direction, 1, args, 3);
        object.channels.blue = 255;
        object.channels.green = 255;
        object.channels.red = 255;
        return false;
    }
    return true;
}

__forceinline void PlaceHud(Object& object, int x, int y) {
    if (!object.fighter->player_index) {
        object.position.x = static_cast<float>(x);
        object.position.y = static_cast<float>(y);
        object.direction = 1;
    } else {
        object.position.x = static_cast<float>(640 - x);
        object.position.y = static_cast<float>(y);
        object.direction = -1;
    }
}

__forceinline void HideWhileSliding(Object& object) {
    object.channels.alpha = g_InfoManager->slide_time ? 0 : 255;
}

__forceinline bool AssistBar(Object& object, int index, short ready, bool charging, float& width) {
    if (!charging) {
        object.action_values[1] = 79;
        if (object.fighter->assist_cooldowns[index] > 0) {
            object.SetSequence(ready + 1);
            return false;
        }
    } else {
        const float duration = static_cast<float>(object.fighter->assist_durations[index]);
        width = (duration - object.fighter->assist_cooldowns[index]) / duration * 79;
        if (width > 79) {
            width = 79;
        } else if (width < 0) {
            width = 0;
        }
        object.action_values[1] = width;
        if (object.fighter->assist_cooldowns[index] <= 0) {
            object.SetSequence(ready);
            return false;
        }
    }
    PlaceHud(object, index ? 177 : 82, 422);
    HideWhileSliding(object);
    return true;
}

} // namespace sanae_objects
