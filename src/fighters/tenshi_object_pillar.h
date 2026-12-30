#pragma once

#include "fighters/tenshi_object_skills.h"
#include <cmath>

namespace tenshi_objects {

__forceinline void ScatterPillar(Object& o, float* args) {
    for (int i = 0; i < 8; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(10) + 5.0f;
        args[2] = RandomRange(2) + 7.0f;
        o.Spawn(817, o.position.x + 10 - RandomRange(20), o.position.y + 10 - RandomRange(20),
                o.direction, 1, args, 3);
    }
}

__forceinline void ShatterPillar(Object& o) {
    float args[3];
    ScatterPillar(o, args);
}

__forceinline bool NewPillar(const Object& o) {
    return ((o.fighter->action == 530 && o.parameters[3] == 0) ||
            (o.fighter->action == 531 && o.parameters[3] == 1)) &&
           o.fighter->sequence == 0 && o.fighter->frame == 0;
}

__forceinline void ThrowPillar(Object& o) {
    if (o.fighter->action == 530) {
        o.parameters[0] = 70;
    } else {
        o.parameters[0] = 45;
    }
    o.parameters[1] = 40;
    o.SetSequence(4);
    o.collision_limit = 1;
    o.rotation.z = o.parameters[0];
    ObjectSetup::StartMotion(o);
    o.fighter->PlayCharacterSound(0);
}

__forceinline void FollowHand(Object& o) {
    o.speed.x = (o.fighter->position.x + o.fighter->direction * o.fighter->attack_frame->effect_x -
                 o.position.x) * 0.3f * o.direction;
    o.speed.y = (o.fighter->position.y - o.fighter->attack_frame->effect_y -
                 o.position.y) * 0.3f;
    o.mask->position.x = o.position.x;
}

__forceinline void PillarRing(Object& o, float* args) {
    for (float i = 0; i < 8; i += 1) {
        args[0] = i * 45 + RandomRange(20);
        args[1] = RandomRange(20) * 0.1f + 12.5f;
        args[2] = 10;
        o.Spawn(817, o.position.x, o.position.y, o.direction,
                1 - (Sin(-args[0]) > 0) * 2, args, 3);
    }
}

__forceinline void LandPillar(Object& o) {
    o.position.y = o.GroundHeight();
    o.speed.y = 0;
    o.speed.x = 0;
    o.NextSequence();
    float args[] = {0, 0, 6};
    o.SpawnChild(817, o.position.x, o.position.y, o.direction, 1, args, 3);
    o.fighter->PlayCharacterSound(11);
    o.fighter->ShakeCamera(5);
    PillarRing(o, args);
}

__forceinline void PillarPulse(Object& o, bool last) {
    o.fighter->PlayCharacterSound(11);
    o.fighter->ShakeCamera(3);
    float args[3];
    PillarRing(o, args);
    if (last) {
        args[2] = 12;
        o.Spawn(817, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline bool PillarStruck(const Object& o) {
    return o.fighter->attack_frame->unknown_a0[1] == 1 &&
           std::fabs(o.fighter->position.x + o.fighter->direction * o.fighter->attack_frame->effect_x -
                     o.position.x) <= 75 &&
           std::fabs(o.fighter->position.y - o.fighter->attack_frame->effect_y - o.position.y) <= 100;
}

__forceinline void BreakPillar(Object& o, int quakes) {
    o.fighter->PlayCharacterSound(23);
    float args[3];
    ScatterPillar(o, args);
    o.CreateEffect(3, o.position.x, o.position.y + 25, o.direction, 1);
    if (quakes > 0) {
        // The stronger stages retain the last fragment's angle.
        if (quakes == 1) {
            args[0] = 0;
        }
        args[1] = static_cast<float>(quakes);
        args[2] = 9;
        o.Spawn(817, o.opponent->position.x, o.opponent->GroundHeight(), o.direction, 1, args, 3);
        if (quakes == 4) {
            o.fighter->ShakeCamera(3);
        }
    }
}

__forceinline void GrowTo(Object& o, float rate, float limit) {
    o.scale.x += rate;
    if (o.scale.x > limit) {
        o.scale.x = limit;
    }
    o.scale.y = o.scale.x;
}

__forceinline void PillarAura(Object& o) {
    o.position.x = o.linked_parent->position.x;
    o.position.y = o.linked_parent->position.y;
    if (o.linked_parent->action_data[0] == 1) {
        if (o.channels.alpha <= 245) {
            o.channels.alpha += 10;
        } else {
            o.channels.alpha = 255;
        }
    }
    if (o.linked_parent->action_data[0] == 2) {
        o.channels.alpha = 255;
        GrowTo(o, 0.1f, 1.5f);
    }
    if (o.linked_parent->action_data[0] == 3) {
        o.channels.alpha = 255;
        GrowTo(o, 0.1f, 2);
    }
}

__forceinline void PillarQuake(Object& o) {
    o.parameters[1] -= 1;
    float args[] = {0, 0, 11};
    o.Spawn(817, o.opponent->position.x, o.opponent->GroundHeight(), o.direction, 1, args, 3);
    for (float i = 0; i < 22; i += 1) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = 20;
        args[2] = 5;
        o.Spawn(811, i * 60 + RandomRange(40), 20.0f - RandomRange(40), o.direction, 1, args, 3);
    }
    QuakeDebris(o, args, 14, 90, 60, 10, 5, 2);
    QuakeDebris(o, args, 10, 120, 100, 8, 4, 3);
    QuakeDebris(o, args, 8, 160, 120, 6, 3, 4);
    o.fighter->PlayCharacterSound(18);
    o.ShakeCamera(10);
}

} // namespace tenshi_objects
