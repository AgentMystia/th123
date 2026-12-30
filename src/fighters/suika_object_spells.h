#pragma once

#include "fighters/suika_object_skills.h"

namespace suika_objects {

__forceinline void HeldParticle(Object& o, short action) {
    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(20) + 80.0f, 1};
    o.SpawnChild(action, o.position.x + o.direction * (Cos(180 - args[0]) * 960),
                 o.position.y + Sin(180 - args[0]) * 960, o.direction,
                 action == 850 ? -1 : 1, args, 3);
}

__forceinline void GatherOrb(Object& o) {
    if (o.fighter->frame == 0) {
        o.position.x = o.fighter->position.x + o.direction * 44;
        o.position.y = o.fighter->position.y + 127;
    }
    if (o.fighter->frame == 1) {
        o.position.x = o.fighter->position.x + o.direction * 47;
        o.position.y = o.fighter->position.y + 99;
    }
    if (o.fighter->frame == 2) {
        o.position.x = o.fighter->position.x + o.direction * 20;
        o.position.y = o.fighter->position.y + 60;
    }
    if (o.fighter->frame == 3) {
        o.position.x = o.fighter->position.x - o.direction * 28;
        o.position.y = o.fighter->position.y + 56;
    }
    if (o.fighter->frame == 4) {
        o.position.x = o.fighter->position.x - o.direction * 54;
        o.position.y = o.fighter->position.y + 100;
    }
    if (o.fighter->frame == 5) {
        o.position.x = o.fighter->position.x - o.direction * 43;
        o.position.y = o.fighter->position.y + 141;
    }
    if (o.fighter->frame == 6) {
        o.position.x = o.fighter->position.x - o.direction * 7;
        o.position.y = o.fighter->position.y + 155;
    }
    if (o.sequence_time % 3 == 0 && o.fighter->action_data[0] <= 50) {
        HeldParticle(o, 850);
    }
}

__forceinline void GatherThrow(Object& o) {
    if (o.fighter->frame == 0) {
        o.position.x = o.fighter->position.x + o.direction * 95;
        o.position.y = o.fighter->position.y + 175;
    }
    if (o.fighter->frame == 1) {
        o.position.x = o.fighter->position.x + o.direction * 110;
        o.position.y = o.fighter->position.y + 75;
    }
    if (o.fighter->frame == 2) {
        o.position.x = o.fighter->position.x + o.direction * 60;
        o.position.y = o.fighter->position.y + 10;
    }
    if (o.fighter->frame == 3) {
        o.position.x = o.fighter->position.x - o.direction * 10;
        o.position.y = o.fighter->position.y - 30;
    }
    if (o.fighter->frame == 4) {
        o.position.x = o.fighter->position.x - o.direction * 115;
        o.position.y = o.fighter->position.y + 80;
    }
    if (o.fighter->frame == 5) {
        o.position.x = o.fighter->position.x - o.direction * 90;
        o.position.y = o.fighter->position.y + 165;
    }
    if (o.fighter->frame == 6) {
        o.position.x = o.fighter->position.x - o.direction * 15;
        o.position.y = o.fighter->position.y + 210;
    }
    if (o.sequence_time % 3 == 0 && o.fighter->action_data[0] <= 100) {
        HeldParticle(o, 853);
    }
}

__forceinline void LiftOrb(Object& o, bool launch) {
    if (o.fighter->frame == 0) {
        o.position.x = o.fighter->position.x + o.direction * 41;
        o.position.y = o.fighter->position.y + 127;
    }
    if (o.fighter->frame == 1) {
        o.position.x = o.fighter->position.x + o.direction * 80;
        o.position.y = o.fighter->position.y + 89;
    }
    if (o.fighter->frame == 2) {
        if (launch) {
            o.ignore_time_stop = 0;
        }
        o.action_data[0] = 1;
        o.fighter->PlayCharacterSound(51);
        if (launch) {
            o.parameters[0] = -Atan2(o.opponent->position.y - o.position.y + 100,
                                     o.direction * (o.opponent->position.x - o.position.x));
            if (o.parameters[0] >= 85) {
                o.parameters[0] = 85;
            }
            if (o.parameters[0] <= -35) {
                o.parameters[0] = -35;
            }
            o.parameters[1] = 50;
            o.SetFrame(1);
        }
    }
}

__forceinline void OrbImpact(Object& o) {
    o.fighter->ShakeCamera(10);
    o.fighter->PlayCharacterSound(52);
}

__forceinline void ProtectOpponent(Object& o) {
    o.opponent->strike_immunity = 2;
    o.opponent->projectile_immunity = 2;
}

__forceinline void GatherParticle(Object& o, double limit) {
    if (Square(o.position.x - o.linked_parent->position.x) +
        Square(o.position.y - o.linked_parent->position.y) <= limit) {
        o.action_values[0] = o.position.x - o.linked_parent->position.x;
        o.action_values[1] = o.position.y - o.linked_parent->position.y;
        o.action_data[0] = 1;
    }
}

__forceinline void ReleaseParticle(Object& o) {
    o.ignore_time_stop = 0;
    if (o.action_data[1] == 0) {
        o.action_data[1] = 1;
        o.speed.x = ObjectSetup::RandomStep(200, 0.1f) - 10;
        o.speed.y = RandomRange(60) * 0.1f + 4;
    }
    o.speed.y -= 0.2f;
}

__forceinline void SpellFlash(Object& o, bool tint) {
    if (o.channels.alpha <= 245) {
        o.channels.alpha += 10;
        if (tint) {
            o.channels.green += 10;
            o.channels.red += 10;
        }
    } else {
        o.channels.alpha = 255;
        if (tint) {
            o.channels.green = 255;
            o.channels.red = 255;
        }
    }
    o.FollowSource(0, 0);
}

__forceinline void FlameWave(Object& o) {
    if (o.collision_limit <= 0) {
        o.collision = Object::kNoContact;
        o.collision_limit = 1;
    }
    float args[] = {0, 0, 4};
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    for (float i = 0; i < 6; i += 1) {
        args[0] = i * 60 - 30 + RandomRange(60);
        args[1] = 30;
        args[2] = 2;
        if (args[0] < 0 || args[0] > 180) {
            o.action_data[0] = -1;
        } else {
            o.action_data[0] = 1;
        }
        o.Spawn(855, o.position.x, o.position.y, o.direction, o.action_data[0], args, 3);
    }
    // The second group keeps the layer of the last radial particle.
    for (float i = 0; i < 6; i += 1) {
        args[0] = RandomRange(60) - 120.0f;
        args[1] = RandomRange(10) + 10.0f;
        args[2] = 1;
        o.Spawn(855, o.position.x - 150 + RandomRange(300), o.position.y,
                o.direction, o.action_data[0], args, 3);
    }
}

__forceinline void FlameTrail(Object& o) {
    float args[] = {0, 0, 6, 0};
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 7;
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 4);
}

__forceinline void FormCloud(Object& o) {
    float args[] = {static_cast<float>(RandomRange(360)), ObjectSetup::RandomStep(60, 0.1f) + 0.5f, 2};
    o.action_values[0] = RandomRange(50) + 25.0f;
    o.Spawn(856, o.position.x + o.direction * (Cos(-args[0]) * o.action_values[0]),
            o.position.y + Sin(-args[0]) * o.action_values[0], o.direction, 1, args, 3);
}

} // namespace suika_objects
