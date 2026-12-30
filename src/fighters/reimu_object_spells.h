#pragma once

#include "fighters/reimu_object_motion.h"

namespace reimu_objects {

// The four streaks reuse the sequence of the initial flash. Each streak
// chooses its own magnitude when it initializes.
__forceinline void OrbImpact(Object& object, bool delayed, bool shake = true) {
    if (shake) {
        object.ShakeCamera(2);
    }
    object.frame_time = 0;
    object.frame = 2;
    object.rotation.z = object.rotation.y = object.rotation.x = 0;
    object.scale.y = object.scale.x = 4;
    float args[3];
    args[0] = 0;
    args[1] = 0;
    args[2] = delayed ? object.sequence - 3.0f : static_cast<float>(object.sequence);
    object.Spawn(890, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (int i = 0; i < 4; ++i) {
        args[0] = static_cast<float>(RandomU32() % 360);
        object.Spawn(891, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool ShrinkOrb(Object& object) {
    object.speed.x = 0;
    object.speed.y = 0;
    object.action_data[1] = 0;
    object.scale.x -= 0.2f;
    object.scale.y -= 0.2f;
    object.channels.alpha -= 10;
    if (object.scale.x < 0) {
        Retire(object);
        return false;
    }
    return true;
}

__forceinline void GrowOrb(Object& object, bool delayed) {
    object.scale.x += 0.1f;
    object.scale.y += 0.1f;
    if (object.scale.x > 1) {
        object.scale.y = object.scale.x = 1;
        object.SetTrail(static_cast<short>((delayed ? 996 : 993) - object.sequence),
                        40, delayed ? 15 : 5, 1, kBlendAdd);
    }
}

__forceinline void OrbSpeed(Object& object) {
    object.SetVelocity(object.parameters[0], object.action_data[1] * 0.01f);
}

__forceinline void IncreaseTurn(Object& object, float maximum) {
    object.action_values[0] += 0.05f;
    if (object.action_values[0] >= maximum) {
        object.action_values[0] = maximum;
    }
}

__forceinline void Pulse(Object& object, float step) {
    object.scale.x += Cos(object.sequence_time * 3.0f) * step;
    object.scale.y += Cos(object.sequence_time * 3.0f) * step;
}

__forceinline void ShieldFlash(Object& object, short id) {
    float args[] = {2};
    object.fighter->Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 1);
}

__forceinline bool Shield(Object& object, short id, short parent, int delay) {
    if (object.fighter->action == parent) {
        object.position.x = object.fighter->position.x;
        object.position.y = object.fighter->position.y;
    }
    if (object.collision && ++object.action_data[0] > 2) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
    if (object.sequence == 1) {
        if (id == 856) {
            if (object.sequence_time == delay ||
                (object.fighter->action != parent && object.sequence_time <= delay - 1)) {
                object.sequence_time = delay + 1;
                ShieldFlash(object, id);
            }
        } else if (object.sequence_time == delay) {
            ShieldFlash(object, id);
        }
        if (object.sequence_time > delay) {
            object.collision_limit = 0;
            object.action_data[2] += 4;
            if (object.action_data[2] > 90) {
                Retire(object);
                return false;
            }
            object.scale.x *= 0.75f;
        }
    }
    return true;
}

__forceinline void ResetAfterHit(Object& object) {
    if (object.collision && ++object.action_data[0] >= 8) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool FadeBlue(Object& object, int amount) {
    if (!Fade(object, amount)) {
        return false;
    }
    object.channels.green -= amount;
    object.channels.red -= amount;
    return true;
}

__forceinline bool DimBlue(Object& object, int amount) {
    if (object.channels.alpha < amount) {
        Retire(object);
        return false;
    }
    object.channels.alpha -= amount;
    object.channels.red -= amount;
    object.channels.green -= amount;
    return true;
}

__forceinline bool OutsideSpell(const Object& object) {
    return object.position.x > kStageWidth + 200 || object.position.x < -200 ||
           object.position.y > 1280 || object.position.y < -320;
}

// An expanding corner and its linked band share the same three phases.
// The child uses action_values[0] as the projected width, while its parent
// accumulates the distance travelled there.
__forceinline bool BandCorner(Object& object) {
    if (object.action_data[0] == 2) {
        object.scale.y = object.scale.x *= 0.92f;
        if (!DrainAlpha(object, 5)) {
            return false;
        }
    }
    StartMotion(object);
    object.action_values[0] += object.parameters[1];
    return true;
}

__forceinline bool Band(Object& object, bool story) {
    object.action_values[1] -= 6;
    if (object.linked_parent) {
        object.action_values[0] = Sin(45) * object.linked_parent->action_values[0] * 2;
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y;
        if (object.linked_parent->action_data[0] == 2 && object.action_data[0] <= 1) {
            object.action_data[0] = 2;
        }
    } else {
        object.action_data[0] = 2;
        object.collision_limit = 0;
    }
    if (!object.action_data[0] && object.linked_parent &&
        object.linked_parent->action_data[0] == 1) {
        object.action_data[0] = 1;
        object.collision_limit = 1;
    }
    if (object.action_data[0] == 1) {
        object.scale.y += 0.1f;
        if (object.scale.y > (story ? 2 : 1)) {
            object.scale.y = story ? 2.0f : 1.0f;
        }
        object.SetExtraBox(0, static_cast<int>(-20 * object.scale.y),
                           static_cast<int>(object.action_values[0]),
                           static_cast<int>(20 * object.scale.y),
                           static_cast<short>(object.parameters[0]), 0, 0);
        object.CheckGraze(0);
        if (story) {
            object.CheckCancel(0);
            if (object.collision && ++object.action_data[1] >= 20) {
                object.action_data[1] = 0;
                object.collision_limit = 1;
                object.collision = AttackObject::kNoContact;
            }
        }
    }
    if (object.action_data[0] >= 2) {
        object.collision_limit = 0;
        object.scale.y *= 0.95f;
        ++object.action_data[0];
        if (object.action_data[0] >= 12 && !DrainAlpha(object, 15)) {
            return false;
        }
    }
    return true;
}

__forceinline void AdvanceBand(Object& object) {
    Move(object);
    AdvanceLifetime(object);
    if (object.sequence == 3) {
        object.SetRect(object.action_values[1], 0, object.action_values[0], 128);
    }
}

__forceinline void GroundBurst(Object& object) {
    float args[3];
    args[2] = 2;
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45;
        args[1] = 30;
        object.Spawn(866, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
}

__forceinline void Descent(Object& object) {
    if (object.fighter->action != 616) {
        object.action_data[0] = 1;
        object.collision_limit = 0;
    } else if (object.fighter->sequence <= 2) {
        object.position.x = object.fighter->position.x;
    } else if (object.fighter->sequence >= 3 && object.fighter->sequence <= 5) {
        if (object.fighter->sequence == 3 && object.fighter->frame == 1 &&
            !object.fighter->frame_time) {
            object.scale.x = 1.05f;
            object.scale.y = 0.95f;
        }
        if (object.scale.x > 1) {
            object.scale.x -= 0.005f;
        }
        if (object.scale.y < 1) {
            object.scale.y += 0.005f;
        }
        if (object.fighter->sequence == 5) {
            if (object.action_data[2] % 30 == 0) {
                GroundBurst(object);
            }
            object.collision_limit = 99;
            object.rotation.z += 2;
        }
        object.position.x = object.fighter->position.x;
        object.position.y = object.fighter->position.y - 150;
        ++object.action_data[2];
    } else {
        object.action_data[0] = 1;
        object.collision_limit = 0;
    }
}

__forceinline void FantasyOrbit(Object& object) {
    object.rotation.z = Sin(object.sequence_time * 4.0f) * object.action_values[1];
    object.position.x = object.fighter->position.x + Cos(-object.parameters[0]) * object.parameters[1];
    object.position.y = object.fighter->position.y + 100 +
                        Sin(-object.parameters[0]) * object.parameters[1] * object.action_values[0];
}

__forceinline void FantasyBurst(Object& object) {
    float spark[] = {0, 0, 2};
    object.Spawn(869, object.position.x, object.position.y, object.direction, 1, spark, 3);
    Retire(object);
}

__forceinline void LightOrb(Object& object) {
    object.action_data[0] = 1;
    float args[] = {0, 0, 1};
    object.SpawnChild(869, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    object.Spawn(869, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(23);
}

// The seven markers form an ellipse while counting hits. During 669 they
// accelerate around Reimu and open the orbit into a circle.
__forceinline bool FantasyMarker(Object& object) {
    if (object.fighter->action == 669) {
        object.action_values[3] -= 0.5f;
        if (object.action_values[3] <= -15) {
            object.action_values[3] = -15;
        }
        object.parameters[0] = object.action_values[3] + object.parameters[0];
        object.action_values[0] += 0.05f;
        if (object.action_values[0] >= 1) {
            object.action_values[0] = 1;
        }
        FantasyOrbit(object);
        if (object.fighter->sequence >= 2) {
            FantasyBurst(object);
            return false;
        }
    } else {
        object.action_values[3] = Sin(static_cast<float>(object.sequence_time)) * 10;
        object.parameters[0] += object.action_values[3];
        FantasyOrbit(object);
        if (Sin(object.parameters[0]) < 0) {
            object.layer = -1;
        } else {
            object.layer = 1;
        }
        ObjectMotion::Accumulate(object.parameters[1], object.action_values[2]);
        object.action_values[2] -= 0.4f;
        if (object.action_values[2] < 0) {
            object.action_values[2] = 0;
        }
    }
    if (!object.action_data[0] && object.fighter->fantasy_hits > object.parameters[3]) {
        LightOrb(object);
    }
    if (object.fighter->fantasy_time <= 0 && object.fighter->action != 669) {
        FantasyBurst(object);
        return false;
    }
    return true;
}

__forceinline unsigned char MarkerIntensity(const Object& object) {
    return static_cast<unsigned char>(127 + Sin(object.linked_parent->sequence_time * 3.0f) * 127);
}

// These orbs first brake to a stop. Their second frame begins pursuit
// with a larger turn limit and accelerates in hundredths of a pixel.
__forceinline bool Pursue(Object& object) {
    if (object.frame == 0) {
        object.TurnTowardOpponent(0, 2, 100);
        object.action_data[1] -= 50;
        if (object.action_data[1] < 0) {
            object.action_data[1] = 0;
            object.frame = 1;
            object.frame_time = 0;
            object.scale.y = object.scale.x = 1.5f;
            return false;
        }
        object.scale.x += 0.1f;
        object.scale.y += 0.1f;
        if (object.scale.x > 1.5f) {
            object.scale.y = object.scale.x = 1.5f;
        }
        OrbSpeed(object);
    }
    if (object.frame == 1) {
        object.TurnTowardOpponent(0, 4.5f, 100);
        object.action_data[1] += 75;
        OrbSpeed(object);
    }
    if (object.frame == 2 && !ShrinkOrb(object)) {
        return false;
    }
    OrbSpeed(object);
    Move(object);
    object.rotation.z += 10;
    return true;
}

} // namespace reimu_objects
