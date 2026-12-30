#pragma once

#include "fighters/alice_object_skills.h"

namespace alice_objects {

__forceinline void FaceStoryTarget(Object& object) {
    if (object.opponent->position.x > object.position.x) {
        object.direction = 1;
    } else {
        object.direction = -1;
    }
}

__forceinline void FireStoryShot(Object& object) {
    Aim(object);
    if (object.action_values[2] > 90) {
        object.action_values[2] = 90;
    }
    if (object.action_values[2] < -90) {
        object.action_values[2] = -90;
    }
    float args[3] = {RandomRange(20) + object.action_values[2] - 10, 15, object.action_values[1]};
    object.Spawn(901, object.position.x + object.direction * 20, object.position.y + 5,
                 object.direction, 1, args, 3);
    args[2] = object.action_data[0] % 7 + 7.0f;
    object.Spawn(901, object.position.x + object.direction * 20, object.position.y + 5,
                 object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(0);
    ++object.action_data[3];
}

__forceinline bool StoryVolley(Object& object) {
    int count;
    int repeats;
    int interval;
    bool charge;
    switch (g_Difficulty) {
    case 3:
        count = 6;
        repeats = 2;
        interval = 80;
        charge = true;
        break;
    case 2:
        count = 5;
        repeats = 2;
        interval = 100;
        charge = true;
        break;
    case 1:
        count = 4;
        repeats = 1;
        interval = 120;
        charge = false;
        break;
    case 0:
        count = 4;
        repeats = 0;
        interval = 150;
        charge = false;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return false;
#endif
    }
    if (object.sequence_time % 4 == 0 && count > object.action_data[3]) {
        FireStoryShot(object);
    }
    if (object.sequence_time >= interval) {
        if (repeats > object.action_data[4]) {
            object.SetSequence(2);
            object.action_data[3] = 0;
            ++object.action_data[4];
            FaceStoryTarget(object);
        } else if (charge) {
            FaceStoryTarget(object);
            object.SetSequence(4);
            object.TurnTowardOpponent(0, 180, 100);
            object.rotation.z = object.parameters[0];
        } else {
            object.SetSequence(5);
        }
        return true;
    }
    return false;
}

__forceinline void OrbitLeader(Object& object) {
    object.position.x = object.linked_parent->position.x + Cos(-object.parameters[0]) * object.parameters[1];
    object.position.y = object.linked_parent->position.y + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void LoseWaveDoll(Object& object) {
    object.SetSequence(5);
    --object.fighter->wave_doll_count;
}

// The transitions intentionally run through the next state on the same tick.
__forceinline void LeadWave(Object& object) {
    if (!object.action_data[0] && ++object.action_data[1] >= 90) {
        object.action_data[0] = 1;
        object.action_data[1] = 30;
    }
    if (object.action_data[0] == 1 && --object.action_data[1] <= 0) {
        object.action_data[0] = 2;
        FaceStoryTarget(object);
        object.TurnTowardOpponent(0, 180, 100);
        object.fighter->PlayCharacterSound(7);
        switch (g_Difficulty) {
        case 3:
            object.parameters[1] = 40;
            object.action_data[1] = 30;
            break;
        case 2:
            object.parameters[1] = 30;
            object.action_data[1] = 30;
            break;
        case 1:
            object.parameters[1] = 20;
            object.action_data[1] = 30;
            break;
        case 0:
            object.parameters[1] = 20;
            object.action_data[1] = 30;
            break;
        }
    }
    if (object.action_data[0] == 2) {
        if (--object.action_data[1] <= 0) {
            object.action_data[0] = 3;
            switch (g_Difficulty) {
            case 3: object.action_data[1] = 120; break;
            case 2: object.action_data[1] = 150; break;
            case 1: object.action_data[1] = 180; break;
            case 0: object.action_data[1] = 210; break;
            }
            object.speed.x = 0;
            object.speed.y = 0;
        }
        if (object.parameters[1] >= 10) {
            object.parameters[1] -= 1.5f;
        } else {
            object.parameters[1] -= 0.5f;
            if (object.parameters[1] < 0) {
                object.parameters[1] = 0;
            }
        }
        StartMotion(object);
    }
    if (object.action_data[0] == 3 && --object.action_data[1] <= 0) {
        object.action_data[0] = 1;
        switch (g_Difficulty) {
        case 3: object.action_data[1] = 30; break;
        case 2: object.action_data[1] = 45; break;
        case 0:
        case 1: object.action_data[1] = 60; break;
        }
        object.speed.x = 0;
        object.speed.y = 0;
    }
    Move(object);
}

__forceinline void OrbitCenter(Object& object) {
    object.position.x = object.action_values[1] +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.action_values[2] + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void Spiral(Object& object) {
    object.parameters[0] += 0.25f;
    object.parameters[1] += object.parameters[3];
    object.parameters[3] *= 0.97f;
    OrbitCenter(object);
}

__forceinline void SlowFragment(Object& object) {
    object.parameters[1] *= 0.92f;
    if (object.parameters[1] < 0.05f) {
        object.parameters[1] = 0.05f;
    }
}

__forceinline bool FadeFragment(Object& object) {
    if (!Fade(object, 7)) {
        return false;
    }
    object.channels.green -= 7;
    object.channels.blue -= 7;
    return true;
}

__forceinline void GuardOffset(Object& object, int height) {
    object.position.x = object.fighter->position.x + object.direction * 60;
    object.position.y = object.fighter->position.y + height;
}

__forceinline void AttachStoryBeam(Object& object) {
    object.direction = object.linked_parent->direction;
    object.position.x = object.linked_parent->position.x + object.direction * object.linked_parent->attack_frame->effect_x;
    object.position.y = object.linked_parent->position.y - object.linked_parent->attack_frame->effect_y;
}

__forceinline bool OrbitShard(Object& object) {
    object.parameters[1] *= 0.95f;
    object.scale.y = object.scale.x *= 0.98f;
    object.rotation.z += object.action_values[0];
    if (object.fighter->IsHit()) {
        object.action_data[0] = 2;
    }
    if (!object.action_data[0]) {
        if (object.channels.alpha <= 240) {
            object.channels.alpha += 15;
        } else {
            object.channels.alpha = 255;
            object.action_data[0] = 1;
        }
        OrbitCenter(object);
    }
    if (object.action_data[0] == 1) {
        ++object.action_data[1];
        OrbitCenter(object);
        object.action_data[0] = 2;
    }
    if (object.action_data[0] == 2) {
        object.position.x = object.action_values[1] +
                            object.direction * (Cos(-object.parameters[0]) * object.parameters[1]);
        object.position.y = object.action_values[2] + Sin(-object.parameters[0]) * object.parameters[1];
        if (object.channels.alpha <= 5) {
            return false;
        }
        object.channels.alpha -= 5;
    }
    return true;
}

__forceinline void ScatterOrbit(Object& object) {
    float args[3];
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45;
        args[1] = 8;
        args[2] = 16;
        object.Spawn(930, object.position.x + Cos(-args[0]) * 100 * object.direction,
                     object.position.y + Sin(-args[0]) * 100, object.direction, 1, args, 3);
    }
    for (float i = 0; i < 4; ++i) {
        args[0] = i * 90;
        args[1] = 4;
        args[2] = 16;
        object.Spawn(930, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ApproachOrbit(Object& object, bool waiting) {
    object.action_values[0] += (640 - object.action_values[0]) * 0.02f;
    if (waiting) {
        object.action_values[1] += (300 - object.action_values[1]) * 0.02f;
    } else {
        // The firing phases use the updated horizontal offset on both axes.
        object.action_values[1] += (640 - object.action_values[0]) * 0.02f;
    }
    object.parameters[0] += waiting ? 1.0f : 0.5f;
    if (object.parameters[0] > 360) {
        object.parameters[0] -= 360;
    }
    float x = object.action_values[0] + Cos(-object.parameters[0]) * object.parameters[1];
    float y = object.action_values[1] + Sin(-object.parameters[0]) * (object.parameters[1] * 0.3f);
    if (waiting) {
        if (Sin(-object.parameters[0]) > 0) {
            object.direction = 1;
        } else {
            object.direction = -1;
        }
    }
    object.speed.x = (x - object.position.x) * 0.01f;
    object.speed.y = (y - object.position.y) * 0.01f;
    if (Sin(-object.parameters[0]) > 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
}

__forceinline void GatherShards(Object& object) {
    if (object.sequence_time % 2 == 0 && object.sequence_time <= 45) {
        float args[3];
        args[0] = RandomRange(360);
        args[1] = RandomRange(400) + 200.0f;
        args[2] = RandomRange(7);
        object.SpawnChild(933, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartStoryBeam(Object& object) {
    float args[3] = {0, 0, 1};
    if (g_Difficulty == 2) {
        args[2] = 2;
    } else if (g_Difficulty == 3) {
        args[2] = 3;
    }
    object.SpawnChild(931, object.position.x + object.direction * object.attack_frame->effect_x,
                      object.position.y - object.attack_frame->effect_y, object.direction, 1, args, 3);
    object.NextSequence();
    object.action_data[0] = 0;
}

__forceinline void StartStoryRush(Object& object) {
    object.NextSequence();
    object.action_data[0] = 0;
    switch (g_Difficulty) {
    case 3:
        object.action_data[1] = 15;
        object.action_data[2] = 6;
        break;    case 2:
        object.action_data[1] = 15;
        object.action_data[2] = 5;
        break;
    case 1:
        object.action_data[1] = 20;
        object.action_data[2] = 4;
        break;
    case 0:
        object.action_data[1] = 30;
        object.action_data[2] = 3;
        break;

    }
}

__forceinline void ScatterGiant(Object& object, int count, float step, float base) {
    for (float i = 0; i < count; ++i) {
        float args[3];
        args[0] = RandomRange(10) + i * step;
        args[1] = RandomRange(25) * 0.1f + base;
        args[2] = 0;
        object.Spawn(941, object.position.x + object.direction * (Cos(-args[0]) * (args[1] * 10)),
                     object.position.y + Sin(-args[0]) * (args[1] * 3), object.direction,
                     1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
}

__forceinline void CountdownBurst(Object& object, bool final_wave) {
    switch (g_Difficulty) {
    case 3: object.action_data[1] = final_wave ? 40 : 20; break;
    case 2: object.action_data[1] = final_wave ? 20 : 10; break;
    case 1: object.action_data[1] = final_wave ? 10 : 5; break;
    case 0: object.action_data[1] = 0; break;
    }
    if (static_cast<unsigned short>(object.action_data[1]) == 0) {
        return;
    }
    for (int i = 0; i < object.action_data[1]; ++i) {
        float args[3];
        args[0] = RandomRange(360);
        args[1] = RandomRange(20) * 0.1f + 3;
        args[2] = 5;
        object.Spawn(941, object.position.x, object.position.y + 255, object.direction, 1, args, 3);
    }
}

__forceinline void WarningLines(Object& object) {
    float args[3];
    if (!object.action_data[4]) {
        args[0] = RandomRange(45);
        object.action_data[4] = 1;
    } else {
        args[0] = RandomRange(45) + 40.0f;
        object.action_data[4] = 0;
    }
    args[1] = 1;
    args[2] = 1;
    object.SpawnChild(941, object.opponent->position.x, object.opponent->position.y + 100,
                      object.direction, 1, args, 3);
    args[2] = 1;
    object.SpawnChild(941, object.opponent->position.x, object.opponent->position.y + 100,
                      -object.direction, 1, args, 3);
}

} // namespace alice_objects
