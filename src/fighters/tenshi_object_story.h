#pragma once

#include "fighters/tenshi_object_spells.h"

namespace tenshi_objects {

__forceinline void LaunchOrb(Object& o) {
    if (o.channels.alpha > 215) {
        o.channels.alpha = 255;
    } else {
        o.channels.alpha += 40;
    }
    if (o.scale.x < 1) {
        o.scale.x += 0.1f;
        if (o.scale.x > 1) {
            o.scale.x = 1;
        }
    }
    if (o.scale.y > 1) {
        o.scale.y -= 0.2f;
        if (o.scale.y < 1) {
            o.scale.y = 1;
        }
    }
    if (o.sequence_time >= 20) {
        o.scale.x = 1;
        o.scale.y = 1;
        o.sequence_time = 0;
        o.speed.y = 0;
        o.speed.x = RandomRange(25) + 15.0f;
        o.fighter->PlayCharacterSound(11);
        o.collision_limit = 1;
        o.collision = Object::kNoContact;
        o.action_data[0] = 1;
    }
}

__forceinline void FloatOrb(Object& o) {
    if (o.speed.x > 0 && (o.position.x > 1220 || o.position.x < 60)) {
        o.speed.y = o.speed.x;
        o.speed.x = 0;
    }
    o.speed.x -= 0.4f;
    if (o.speed.x < 0) {
        o.speed.x = 0;
    }
    o.speed.y -= 0.4f;
    if (o.speed.y < 0) {
        o.speed.y = 0;
    }
    o.CheckGraze(0);
    o.CheckCancel(0);
    if (o.speed.x < 3 && o.speed.y < 3) {
        o.collision_limit = 0;
    } else {
        if (o.sequence_time % 3 == 0) {
            float args[3];
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(40) * 0.1f + 2;
            args[2] = 3;
            o.Spawn(900, o.position.x + 20 - RandomRange(40), o.position.y + 20 - RandomRange(40),
                    o.direction, -1, args, 3);
        }
    }
    if (o.speed.x <= 0 && o.speed.y <= 0) {
        ++o.action_data[1];
        if (o.action_data[1] >= 45) {
            o.action_data[0] = 2;
            o.action_data[1] = 0;
        }
    }
    ObjectMotion::Move(o);
}

__forceinline void ReleaseOrb(Object& o) {
    int interval;
    int duration;
    int limit;
    float count;
    switch (g_Difficulty) {
    case 3:
        interval = 60;
        count = 16;
        duration = 300;
        limit = 5;
        break;
    case 2:
        interval = 60;
        count = 12;
        duration = 240;
        limit = 4;
        break;
    case 1:
        duration = 180;
        interval = 60;
        count = 10;
        limit = 2;
        break;
    case 0:
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        // The retail Easy path evaluates the remainder before testing the difficulty.
        interval = 60;
        count = 0;
        limit = 0;
#endif
        duration = 60;
        break;
    }
    if (o.sequence_time % interval == 0 && g_Difficulty != 0 && o.action_data[2] < limit) {
        float args[3];
        for (float i = 0; i < count; i += 1) {
            args[0] = i * 360 / count;
            args[1] = 4;
            args[2] = 1;
            o.Spawn(900, o.position.x, o.position.y, o.direction, 1, args, 3);
        }
        args[0] = 0;
        args[1] = 0;
        args[2] = 2;
        o.Spawn(900, o.position.x, o.position.y, o.direction, 1, args, 3);
        o.fighter->PlayCharacterSound(1);
        ++o.action_data[2];
    }
    if (o.sequence_time >= duration) {
        o.action_data[0] = 3;
    }
}

__forceinline void TrackSword(Object& o) {
    o.fighter->unknown_8b0[o.action_data[0]] = o.position.x;
    o.fighter->unknown_8e0[o.action_data[0]] = o.position.y;
}

// Keep the fighter link live across the two Square calls for each sword.
__forceinline bool SwordNearby(const Vec2& point, Tenshi* const& fighter) {
    for (int i = 0; i < 12; ++i) {
        if (Square(point.x - fighter->unknown_8b0[i]) +
            Square(point.y - fighter->unknown_8e0[i]) <= 10000) {
            return true;
        }
    }
    return false;
}

__forceinline void SwordBurst(Object& o) {
    float args[] = {0, 0, 5};
    o.Spawn(920, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 7;
    o.Spawn(920, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 6;
    for (int i = 0; i < 2; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 5.0f;
        o.Spawn(920, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline bool SwordActive(const Object& o) {
    return o.fighter->hp > 0 && o.fighter->action == 731 && o.fighter->sequence < 2;
}

__forceinline void SwordCircle(Object& o) {
    int interval;
    switch (g_Difficulty) {
    case 3:
        interval = 1;
        break;
    case 2:
        interval = 2;
        break;
    case 1:
        interval = 4;
        break;
    case 0:
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
#endif
        interval = 10;
        break;
    }
    if (o.sequence_time % interval == 0) {
        o.fighter->PlayCharacterSound(1);
        float args[] = {static_cast<float>(RandomRange(360)), 5, 4};
        o.Spawn(920, o.position.x + o.direction * (Cos(-args[0]) * 50),
                o.position.y + Sin(-args[0]) * 50, o.direction, 1, args, 3);
        o.action_values[2] += 4;
    }
}

__forceinline void LandSword(Object& o) {
    o.fighter->PlayCharacterSound(2);
    o.position.y = o.GroundHeight();
    o.action_data[0] = 2;
    o.speed.x = 0;
    o.speed.y = 0;
    float args[] = {o.fighter->unknown_910, RandomRange(70) + 10.0f, 1};
    o.Spawn(920, o.position.x, o.position.y, o.direction, 1, args, 3);
    if (o.fighter->unknown_910 <= 10) {
        o.fighter->unknown_910 += 1;
    } else {
        o.fighter->unknown_910 = 0;
    }
}

} // namespace tenshi_objects
