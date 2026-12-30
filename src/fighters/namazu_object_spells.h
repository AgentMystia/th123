#pragma once

#include "fighters/namazu_object_motion.h"
#include "fighters/butterfly_object_spells.h"

namespace namazu_objects {

__forceinline void FollowDash(float& vx, Object& o) {
    if (o.sequence_time % 2 == 0) {
        float args[] = {0, 0, 11};
        o.Spawn(848, o.position.x + RandomRange(60) - 30,
                o.position.y + RandomRange(60) - 30, o.direction, 1, args, 3);
    }
    o.direction = o.fighter->direction;
    vx -= 2;
    o.speed.y += 0.2f;
    if (vx < 0) {
        vx = 0;
    }
    if (o.speed.y > 0) {
        o.speed.y = 0;
    }
    o.action_values[0] += vx * o.direction;
    o.action_values[1] += o.speed.y;
    o.position.x = o.fighter->position.x + o.action_values[0];
    o.position.y = o.fighter->position.y + o.action_values[1];
    if (o.fighter->action != 305) {
        o.action_data[0] = 1;
    }
}

__forceinline void SpawnColumn(Object& o) {
    float args[3];
    args[0] = -60.0f - RandomRange(60);
    args[1] = ObjectSetup::RandomStep(120, 0.1f) + 10;
    args[2] = 1;
    o.Spawn(854, o.position.x + 100 - RandomRange(200), o.position.y, o.direction, 1, args, 3);
    args[0] = static_cast<float>(o.sequence_time * 5 + RandomRange(6));
    args[1] = 25;
    args[2] = 3;
    if (args[0] >= 0 && args[0] <= 180) {
        o.Spawn(854, o.position.x, o.position.y, o.direction, 1, args, 3);
    } else {
        o.Spawn(854, o.position.x, o.position.y, o.direction, -1, args, 3);
    }
}

} // namespace namazu_objects
