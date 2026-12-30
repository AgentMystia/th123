#pragma once

#include "fighters/namazu_object_motion.h"
#include "fighters/butterfly_object_skills.h"

namespace namazu_objects {

__forceinline void SweepBeam(Object& o) {
    o.action_values[0] += 3;
    if (o.action_values[0] > 90) {
        o.action_values[0] = 90;
    }
    o.rotation.z = Sin(o.action_values[0]) * o.parameters[0];
    if (o.frame >= 1) {
        o.action_values[1] += 9;
        if (o.action_values[1] > 90) {
            o.action_values[1] = 90;
        }
        o.scale.y = Sin(o.action_values[1]) * 2;
        if (o.collision == Object::kGrazed) {
            ++o.collision_limit;
            o.collision = Object::kNoContact;
        }
        if (o.collision != Object::kNoContact) {
            ++o.action_data[0];
            if (o.action_data[0] >= 10) {
                o.action_data[0] = 0;
                o.collision = Object::kNoContact;
            }
        }
    }
}

__forceinline void Orbit(Object& o, bool contracting) {
    ++o.action_data[4];
    if (contracting) {
        o.parameters[1] = Cos(o.sequence_time * 9) * 150 + 150;
    }
    o.position.x = Cos(o.parameters[0] + o.action_data[4] * 4) * o.parameters[1] * o.direction +
                   o.action_values[0];
    o.position.y = Sin(o.parameters[0] + o.action_data[4] * 4) * o.parameters[1] +
                   o.action_values[1];
}

__forceinline void OrbitTrail(Object& o) {
    if (o.sequence_time % 3 == 0) {
        SpawnMote(o, 820, 3, 50);
    }
    o.CheckGraze(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[0];
        if (o.action_data[0] >= 20) {
            o.action_data[0] = 0;
            o.collision = Object::kNoContact;
        }
    }
}

__forceinline void SeekOrb(Object& o) {
    if (o.direction * (o.position.x - o.linked_parent->position.x) < 0) {
        o.speed.x += 0.2f;
        if (o.speed.x > 6) {
            o.speed.x = 6;
        }
    }
    if (o.direction * (o.position.x - o.linked_parent->position.x) > 0) {
        o.speed.x -= 0.2f;
        if (o.speed.x < -6) {
            o.speed.x = -6;
        }
    }
    if (o.position.y - o.linked_parent->position.y > 0) {
        o.speed.y -= 0.2f;
        if (o.speed.y < -6) {
            o.speed.y = -6;
        }
    }
    if (o.position.y - o.linked_parent->position.y < 0) {
        o.speed.y += 0.2f;
        if (o.speed.y > 6) {
            o.speed.y = 6;
        }
    }
}

} // namespace namazu_objects
