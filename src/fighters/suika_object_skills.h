#pragma once

#include "fighters/suika_object_motion.h"

namespace suika_objects {

__forceinline void Sparks(Object& o, float first) {
    float args[] = {0, 0, first, 0};
    o.Spawn(810, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 2;
    o.Spawn(810, o.position.x, o.position.y, o.direction, 1, args, 4);
}

__forceinline void RestoreHits(Object& o) {
    if (o.collision == Object::kGrazed) {
        o.collision = Object::kNoContact;
        ++o.collision_limit;
    }
    if (o.collision == Object::kClashLost && o.action_data[0] < 5) {
        ++o.action_data[0];
        o.collision = Object::kNoContact;
        ++o.collision_limit;
    }
}

__forceinline void ChainFlame(Object& o, float sequence) {
    RestoreHits(o);
    if (o.sequence_time == 6 && o.fighter->skill_levels[1] >= 4) {
        float args[] = {0, 0, sequence};
        o.Spawn(811, o.position.x + o.direction * 100, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline bool Beginning(const Object& o, short next) {
    return o.sequence_time == 0 && o.frame_time == 0 && o.frame == 0 && o.sequence == next;
}

__forceinline void KnockBack(Object& o) {
    o.SetSequence(4);
    o.speed.x = -4;
    o.speed.y = 10;
    o.gravity.y = 0.3f;
    o.collision_limit = 0;
}

__forceinline bool NewVortex(const Object& o) {
    return (o.fighter->action == 560 || o.fighter->action == 561) &&
           o.fighter->sequence == 0 && o.fighter->frame == 0;
}

__forceinline void StartVortex(Object& o, bool timed) {
    o.speed.x -= 0.1f;
    if (o.speed.x < 3) {
        o.speed.x = 3;
    }
    o.rotation.z += 40;
    o.speed.y -= 0.3f;
    if (o.sequence_time >= 40) {
        o.speed.x = 0;
        o.speed.y = 0;
        if (timed) {
            o.action_data[1] = (o.fighter->skill_levels[3] + 3) * 20;
        }
        o.NextSequence();
        o.fighter->PlayCharacterSound(15);
        o.scale.x = 0;
        o.scale.y = 0;
    }
}

__forceinline void VortexHits(Object& o) {
    if (o.collision == Object::kGrazed) {
        ++o.action_data[0];
        if (o.action_data[0] > 4) {
            o.collision = Object::kNoContact;
            ++o.collision_limit;
            o.action_data[0] = 0;
        } else if (o.collision_limit > 0) {
            o.collision = Object::kNoContact;
        }
    }
    if (o.collision == Object::kClashLost) {
        o.collision = Object::kNoContact;
    }
    if (o.collision != Object::kNoContact && o.collision_limit > 0) {
        ++o.action_data[0];
        if (o.action_data[0] >= 10) {
            o.collision = Object::kNoContact;
            o.action_data[0] = 0;
        }
    }
}

__forceinline void PullVortex(Object& o, bool check_hits, short action) {
    if (o.scale.x < 1) {
        o.scale.y = o.scale.x += 0.1f;
    }
    if (check_hits) {
        VortexHits(o);
    }
    if (o.sequence_time % 10 == 0) {
        float args[] = {0, 0, 2};
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    o.action_values[0] += 0.25f;
    if (o.action_values[0] > 7) {
        o.action_values[0] = 7;
    }
    if (o.position.x > o.opponent->position.x) {
        o.fighter->recoil_x += o.opponent->direction * o.action_values[0];
    } else {
        o.fighter->recoil_x -= o.opponent->direction * o.action_values[0];
    }
}

__forceinline bool FadeAlpha(Object& o, unsigned char step) {
    if (o.channels.alpha >= step) {
        o.channels.alpha -= step;
        return true;
    }
    return false;
}

__forceinline bool DriftPhase(Object& o) {
    if (o.collision == Object::kNoContact) {
        if (o.sequence_time % 10 == 0) {
            float args[] = {0, 0, 1};
            o.Spawn(816, o.position.x + (RandomRange(50) - 25.0f),
                    o.position.y + (RandomRange(50) - 25.0f), o.direction, -1, args, 3);
        }
        if (o.sequence_time < 45) {
            return true;
        }
    }
    o.action_data[0] = 1;
    o.scale.x = 3;
    o.scale.y = 3;
    return false;
}

__forceinline void OrbitRing(Object& o) {
    o.position.x = Cos(o.parameters[0]) * o.fighter->action_values[0] + o.fighter->position.x;
    o.position.y = Sin(o.parameters[0]) * o.fighter->action_values[0] + o.fighter->position.y + 100;
    if (o.sequence_time % 8 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(5) + 5.0f, 1};
        o.Spawn(817, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void DriftRing(Object& o, bool rising, bool slow) {
    o.rotation.z += o.action_values[0];
    if (rising) {
        o.action_values[1] += 0.1f;
    }
    o.action_values[0] *= 0.95f;
    o.scale.y = o.scale.x += 0.005f;
    if (slow) {
        o.parameters[1] -= 0.25f;
    }
    if (o.parameters[1] < 0) {
        o.parameters[1] = 0;
    }
    ObjectSetup::StartMotion(o);
    if (rising) {
        o.speed.y += o.action_values[1];
    }
}

__forceinline bool NewMist(const Object& o) {
    return (o.fighter->action == 565 || o.fighter->action == 566) &&
           o.fighter->sequence == 0 && o.fighter->frame == 0;
}

__forceinline void LaunchMist(Object& o) {
    o.speed.x -= 0.1f;
    if (o.speed.x < 3) {
        o.speed.x = 3;
    }
    o.rotation.z += 40;
    o.speed.y -= 0.3f;
    if (o.sequence_time >= 40) {
        o.speed.x = 0;
        o.speed.y = 0;
        o.SetSequence(1);
        o.action_data[1] = (o.fighter->skill_levels[7] + 6) * 10;
        if (o.parameters[3] != 0) {
            o.action_data[1] += 45;
        }
        o.fighter->PlayCharacterSound(25);
        o.scale.x = 0;
        o.scale.y = 0;
    }
}

__forceinline void MistShot(Object& o) {
    float args[] = {static_cast<float>(RandomRange(360)), o.fighter->skill_levels[7] * 1.5f + 13, 7};
    o.Spawn(818, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void MistCloud(Object& o) {
    if (o.scale.x < 1) {
        o.scale.y = o.scale.x += 0.1f;
    }
    if (o.sequence_time % 10 == 0) {
        float args[] = {0, 0, 2};
        o.Spawn(818, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    if (o.fighter->skill_levels[7] <= 2) {
        if (o.sequence_time % 5 == 0) {
            MistShot(o);
        }
    } else if (o.fighter->skill_levels[7] <= 3) {
        if (o.sequence_time % 4 == 0) {
            MistShot(o);
        }
    } else if (o.sequence_time % 3 == 0) {
        MistShot(o);
    }
}

__forceinline void ScatterMist(Object& o, float* args, int radius) {
    o.action_values[0] = static_cast<float>(RandomRange(radius));
    o.Spawn(822, o.position.x + Cos(-args[0]) * o.action_values[0],
            o.position.y + Sin(-args[0]) * o.action_values[0], o.direction, 1, args, 3);
}

__forceinline void MistHit(Object& o) {
    float args[3];
    args[2] = 1;
    for (int i = 0; i < 12; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(70) * 0.1f + 3;
        ScatterMist(o, args, 60);
    }
}

__forceinline void SeekMist(Object& o) {
    if (o.sequence_time % 4 == 0) {
        float args[3];
        args[2] = 1;
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = 0;
        ScatterMist(o, args, 80);
    }
    o.TurnTowardOpponent(0, o.action_values[1], 100);
    o.parameters[1] += 0.5f;
    o.rotation.z = o.parameters[0];
    ObjectSetup::StartMotion(o);
}

__forceinline void DrawMist(Object& o) {
    o.position.x = o.fighter->position.x;
    o.position.y = o.fighter->position.y + 100;
    if (o.scale.x < 1) {
        o.scale.y = o.scale.x += 0.1f;
        if (o.scale.x >= 1) {
            o.scale.x = 1;
            o.scale.y = 1;
        }
    }
    if (o.sequence_time % 10 == 0) {
        float args[] = {0, 0, 1};
        o.Spawn(823, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    o.action_values[0] += 0.5f;
    if (o.action_values[0] > o.parameters[1]) {
        o.action_values[0] = o.parameters[1];
    }
    if (o.position.x > o.opponent->position.x) {
        o.fighter->recoil_x += o.opponent->direction * o.action_values[0];
    } else {
        o.fighter->recoil_x -= o.opponent->direction * o.action_values[0];
    }
}

__forceinline void OrbitMist(Object& o) {
    o.scale.y = o.scale.x *= 0.99f;
    o.position.x = o.fighter->position.x + o.direction * (Cos(-o.parameters[0]) * (o.parameters[1] + 50));
    o.position.y = o.fighter->position.y + Sin(-o.parameters[0]) * (o.parameters[1] + 50) * 0.2f;
}

__forceinline bool FadeTrail(Object& o, unsigned char amount) {
    if (!FadeAlpha(o, amount)) {
        return false;
    }
    o.channels.green -= amount;
    o.channels.blue -= amount;
    return true;
}

} // namespace suika_objects
