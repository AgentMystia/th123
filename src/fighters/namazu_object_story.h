#pragma once

#include "fighters/namazu_object_motion.h"

namespace namazu_objects {

__forceinline bool Entered(const Object& o, short sequence) {
    return o.sequence_time == 0 && o.frame_time == 0 && o.frame == 0 && o.sequence == sequence;
}

__forceinline void AdvanceStory(Object& o, short end) {
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
    if (Entered(o, 2)) {
        --o.lifetime;
    }
    if (Entered(o, end)) {
        --o.lifetime;
    }
}

__forceinline void BounceShard(Object& o, float gravity) {
    o.rotation.z += o.action_values[0];
    o.speed.y -= gravity;
    if (o.speed.y < 0 && o.position.y <= o.GroundHeight()) {
        o.speed.y *= -0.75f;
    }
}

__forceinline void ScatterQuake(Object& o) {
    for (int i = 0; i < 4; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(60) * 0.1f + 2;
        args[2] = 3;
        o.Spawn(910, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void Ricochet(Object& o, float& vx) {
    if (vx * o.direction > 0 && o.position.x > 1280) {
        vx = -vx;
    }
    if (vx * o.direction < 0 && o.position.x < 0) {
        vx = -vx;
    }
    if (o.speed.y < 0 && o.position.y < 0) {
        o.speed.y = -o.speed.y;
    }
    if (o.speed.y > 0 && o.position.y > 860) {
        o.speed.y = -o.speed.y;
    }
}

__forceinline void ExpandRing(Object& o) {
    o.scale.y = o.scale.x += o.parameters[1];
    DecayRing(o.parameters, 0.96f);
}

__forceinline void SpawnRing(Object& o) {
    float args[] = {static_cast<float>(RandomRange(360)), 0.2f, 2};
    o.Spawn(930, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void LaunchRock(Object& o) {
    float args[] = {o.parameters[0], 5, 0, o.parameters[3]};
    o.Spawn(930, o.position.x, o.position.y, o.direction, 1, args, 4);
    o.fighter->PlayCharacterSound(4);
}

// The three falling variants share the same mask behaviour and differ in
// acceleration, rebound speed and gravity during the fade.
__forceinline void RainShard(Object& o, float gravity, int spread, float bounce, float fall) {
    switch (o.sequence) {
    case 0:
        Widen(o);
        o.scale.y *= 0.98f;
        if (!Fade(o, 5)) {
            --o.lifetime;
            return;
        }
        break;
    case 1:
        o.scale.y = o.scale.x += o.parameters[1];
        if (o.sequence_time >= 2) {
            o.collision_limit = 0;
        }
        if (!Fade(o, 3)) {
            --o.lifetime;
            return;
        }
        break;
    case 2:
    case 3:
        if (!Fade(o, 6)) {
            --o.lifetime;
            return;
        }
        BounceShard(o, spread ? 0.25f : 0.1f);
        break;
    case 4:
    case 5:
        if (!spread) {
            o.speed.y += 0.25f;
            o.rotation.z += o.action_values[0];
            break;
        }
        if (o.fighter->IsHit()) {
            o.action_data[0] = 2;
            o.collision_limit = 0;
        }
        if (o.action_data[0] == 0 && o.position.y > 1280) {
            // The first roll is discarded but still advances the random stream.
            RandomRange(50);
            o.speed.y = 0;
            o.mask->position.x = o.position.x = static_cast<float>(RandomRange(1280));
            o.action_data[0] = 1;
        }
        if (o.action_data[0] == 1) {
            o.speed.y -= gravity;
            o.CheckGraze(0);
            if (o.position.y <= 0) {
                o.collision_limit = 0;
                o.speed.y = RandomRange(spread) * 0.1f + bounce;
                o.speed.x = RandomRange(7) - 3.0f;
                o.action_data[0] = 2;
            }
            if (o.collision_limit == 0) {
                o.action_data[0] = 2;
            }
        }
        if (o.action_data[0] == 2) {
            o.collision_limit = 0;
            o.mask->position.x = o.position.x;
            o.speed.y -= fall;
            if (!Fade(o, 13)) {
                --o.lifetime;
                return;
            }
        }
        o.rotation.z += o.action_values[0];
        break;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

// Only the last ten ticks create the common countdown display.
__forceinline void Countdown(Object& o) {
    if (o.fighter->hp > 0) {
        --o.fighter->story_countdown_start;
    }
    if (o.fighter->story_countdown_start <= 0) {
        --o.fighter->story_countdown;
        o.fighter->story_countdown_start = 60;
        if (o.fighter->story_countdown >= 0 && o.fighter->story_countdown <= 9) {
            o.fighter->PlayCommonSound(74);
            float args[] = {0, 0, 6};
            o.Spawn(1203, 320, 130, 1, 3, args, 3);
        }
    }
}

__forceinline void ShardPosition(Object& o) {
    o.position.x = o.action_values[1] + Cos(-o.parameters[0]) * o.parameters[1] * o.direction;
    o.position.y = o.action_values[2] + Sin(-o.parameters[0]) * o.parameters[1];
}

__forceinline void GuardPosition(Object& o, float y) {
    o.position.x = o.fighter->position.x + o.direction * 57;
    o.position.y = o.fighter->position.y + y;
}

} // namespace namazu_objects
