#pragma once

#include "fighters/meirin_object_skills.h"

namespace meirin_objects {

__forceinline void StorySpark(Object& o) {
    float args[] = {0, 0, 10, o.sequence_time * 10.0f};
    o.Spawn(901, o.position.x + RandomRange(100) - 50, o.position.y + RandomRange(100) - 50,
            o.direction, -1, args, 4);
}

__forceinline void FollowPoint(Object& o) {
    o.position.x = Cos(-o.parameters[0]) * o.parameters[1] * o.direction + o.action_values[1];
    o.position.y = Sin(-o.parameters[0]) * o.parameters[1] + o.action_values[2];
}

} // namespace meirin_objects
