#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "fighters/sanae.h"

namespace sanae_objects {

typedef SanaeObject Object;
using ObjectMotion::Move;
using ObjectMotion::AdvanceLifetime;

__forceinline bool Fade(Object& object, unsigned char amount) {
    if (object.channels.alpha >= amount) {
        object.channels.alpha -= amount;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool Outside(const Object& object) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -100;
}

__forceinline void Wind(Object& object, bool above_ground = false) {
    if (object.fighter->wind_speed != 0) {
        if (Sin(object.fighter->wind_angle) * object.fighter->wind_speed < 0 ||
            Sin(object.fighter->wind_angle) * object.fighter->wind_speed > 0) {
            object.position.y += Sin(object.fighter->wind_angle) * object.fighter->wind_speed;
            if (above_ground && object.position.y < object.GroundHeight()) {
                object.position.y = object.GroundHeight();
            }
        }
        object.position.x += object.fighter->wind_direction *
                             (Cos(object.fighter->wind_angle) * object.fighter->wind_speed);
    }
}

__forceinline void Burst(Object& object, short id) {
    object.SetSequence(3);
    float args[] = {object.rotation.z, 0, 3, object.scale.x};
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void Follow(Object& object) {
    object.direction = object.linked_parent->direction;
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    object.rotation.z = object.linked_parent->rotation.z;
}

// The comet's impact and fragments belong to Sanae, even after reflection.
__forceinline void ScatterComet(Object& object) {
    --object.lifetime;
    float args[] = {0, 0, 1};
    object.fighter->PlayCharacterSound(3);
    object.fighter->Spawn(802, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomU32() % 360);
        args[2] = 2;
        object.fighter->Spawn(802, object.position.x, object.position.y,
                              object.direction, 1, args, 3);
    }
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomU32() % 360);
        args[2] = 3;
        object.fighter->Spawn(802, object.position.x, object.position.y,
                              object.direction, 1, args, 3);
    }
    args[2] = 4;
    object.fighter->Spawn(802, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void RecoverGraze(Object& object) {
    if (object.collision == AttackObject::kGrazed) {
        object.collision = AttackObject::kNoContact;
        ++object.collision_limit;
    }
}

__forceinline bool FadeBeforeZero(Object& object, unsigned char amount) {
    if (object.channels.alpha > amount) {
        object.channels.alpha -= amount;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline void LayerPulse(Object& object, short id) {
    float args[] = {object.parameters[0], object.rotation.z, 3, object.scale.x};
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void ParentLayer(Object& object) {
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    object.direction = object.linked_parent->direction;
    object.rotation.z = object.linked_parent->rotation.z;
    object.channels.alpha = object.linked_parent->channels.alpha;
    object.scale.y = object.scale.x = object.linked_parent->scale.x;
}

__forceinline bool LayerFlash(Object& object) {
    object.scale.x += 0.2f;
    object.scale.y += 0.2f;
    return FadeBeforeZero(object, 20);
}

__forceinline void PulseBox(Object& object, float height) {
    object.SetExtraBox(static_cast<int>(-35 * object.scale.x),
                       static_cast<int>(height * object.scale.y),
                       static_cast<int>(35 * object.scale.x),
                       static_cast<int>(-height * object.scale.y), 0, 0, 0);
}

__forceinline bool ReleasePulse(Object& object, bool orbit) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.92f;
    if (!object.action_data[0]) {
        if (object.SpawnOnHit(0, 3, 5)) {
            --object.lifetime;
            return false;
        }
        if (object.sequence_time % 6 == 0) {
            LayerPulse(object, 805);
        }
        if (object.sequence_time == 30) {
            if (orbit) {
                float args[] = {object.parameters[0], object.rotation.z, 6, 0};
                object.Spawn(805, object.position.x, object.position.y,
                             object.direction, 1, args, 4);
            } else {
                float args[] = {object.parameters[0], object.rotation.z, 4};
                object.Spawn(805, object.position.x, object.position.y,
                             object.direction, 1, args, 3);
            }
            object.fighter->PlayCharacterSound(3);
            object.action_data[0] = 1;
        }
    } else {
        object.collision_limit = 0;
        if (!Fade(object, 3)) {
            return false;
        }
    }
    Move(object);
    return true;
}

__forceinline void CheckPulse(Object& object) {
    object.CheckGraze(0);
    if (object.collision) {
        if (object.collision == AttackObject::kClashLost) {
            object.collision_limit = 0;
        }
        object.collision = AttackObject::kNoContact;
    }
    if (object.collision_limit <= 0) {
        object.action_data[0] = 1;
    }
}

__forceinline void MoveOrbit(Object& object) {
    object.action_values[0] += object.direction * object.speed.x;
    object.action_values[1] += object.speed.y;
    object.action_values[2] += object.action_values[3];
    object.action_values[3] *= 0.98f;
    object.position.x = object.action_values[0] + object.direction *
        (Cos(-object.parameters[3]) * (Cos(60) * object.action_values[2]));
    object.position.y = object.action_values[1] +
                        Sin(-object.parameters[3]) * object.action_values[2];
}

__forceinline bool ExpandPulse(Object& object, bool orbit) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] += 1.5f;
    object.scale.y = object.scale.x += 0.02f;
    if (!object.action_data[0]) {
        PulseBox(object, 80);
        if (orbit ? object.SpawnOnHit(0, 1, 2) : object.SpawnOnHit(0, 3, 5)) {
            --object.lifetime;
            return false;
        }
        object.rotation.z += 6;
        if (orbit) {
            object.parameters[3] += 6;
        }
        if (object.sequence_time % (orbit ? 6 : 2) == 0) {
            LayerPulse(object, 805);
        }
        if (orbit) {
            if (!object.linked_parent) {
                CheckPulse(object);
            } else {
                object.action_data[0] = object.linked_parent->action_data[0];
            }
        } else {
            CheckPulse(object);
        }
    } else {
        object.parameters[1] *= 0.5f;
        if (!FadeBeforeZero(object, 10)) {
            return false;
        }
    }
    if (orbit) {
        MoveOrbit(object);
    } else {
        Move(object);
    }
    return true;
}

__forceinline void Anchor(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.fighter->direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void MirrorAnchor(Object& object) {
    object.direction = object.fighter->direction;
    object.position.x = object.fighter->position.x +
                        object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void FireFan(Object& object, bool wide) {
    float args[3];
    args[1] = 10;
    args[2] = 4;
    if (wide) {
        for (float i = 0; i < 7; ++i) {
            args[0] = i * 20 + 30;
            object.Spawn(806, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    } else if (object.fighter->action_data[0]) {
        for (float i = 0; i < 7; ++i) {
            args[0] = i * 20 + 30;
            object.Spawn(806, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    } else {
        for (float i = 0; i < 5; ++i) {
            args[0] = i * 20 + 50;
            object.Spawn(806, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    args[2] = 2;
    args[0] = object.rotation.z;
    object.Spawn(806, object.position.x, object.position.y, object.direction, 1, args, 3);
    --object.lifetime;
}

__forceinline bool Fan(Object& object) {
    if (!object.action_data[0]) {
        if (object.fighter->action == 412 || object.fighter->action == 416) {
            if (object.fighter->action == 416 && object.fighter->sequence == 3) {
                object.action_data[0] = 1;
                return false;
            }
            Anchor(object);
            if ((object.fighter->action == 412 || object.fighter->action == 416) &&
                object.fighter->assist_active[1]) {
                FireFan(object, false);
                return false;
            }
        } else {
            object.action_data[0] = 1;
        }
        if (object.SpawnOnHit(0, 3, 5)) {
            --object.lifetime;
            return false;
        }
        if (object.sequence_time % 6 == 0) {
            LayerPulse(object, 806);
        }
    } else if (!Fade(object, 10)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline void RefreshAssist(Object& object, int slot) {
    object.fighter->assist_durations[slot] = 180;
    object.fighter->assist_cooldowns[slot] = object.fighter->assist_durations[slot] + 30;
}

__forceinline bool FlyingPillar(Object& object) {
    if (object.fighter->IsHit() && object.frame <= 1) {
        object.SetFrame(2);
        object.collision_limit = 0;
        return false;
    }
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    switch (object.frame) {
    case 0:
        if (object.linked_parent->sequence == 4 && object.linked_parent->frame == 2) {
            object.collision_limit = 1;
            object.NextFrame();
            object.speed.x = 35;
            return false;
        }
        break;
    case 1:
        object.speed.x -= 1.5f;
        if (object.speed.x < 0) {
            object.speed.x = 0;
            object.collision_limit = 0;
            object.NextFrame();
            return false;
        }
        break;
    case 2:
        if (object.sequence_time >= 25) {
            object.speed.x -= 0.1f;
        }
        if (object.sequence_time >= 60) {
            --object.lifetime;
            return false;
        }
        break;
    }
    Move(object);
    return true;
}

__forceinline bool PillarOrbit(Object& object) {
    if (object.linked_parent) {
        if (object.linked_parent->frame == 0) {
            object.parameters[0] += 1;
        }
        if (object.linked_parent->frame == 1) {
            object.parameters[0] += 8;
        }
        if (object.linked_parent->frame == 2) {
            object.parameters[0] -= 1;
        }
        object.layer = 1 - 2 * (Cos(-object.parameters[0]) >= 0);
        if (object.channels.alpha <= 225) {
            object.channels.alpha += 30;
        } else {
            object.channels.alpha = 255;
        }
        object.position.x = object.linked_parent->position.x + object.direction *
            (Cos(-object.parameters[0]) * object.parameters[1]) * 0.2f;
        object.position.y = object.linked_parent->position.y +
                            Sin(-object.parameters[0]) * object.parameters[1];
        return object.linked_parent->frame != 2 || Fade(object, 15);
    }
    object.SetSequence(2);
    object.parameters[1] = RandomRange(60) * 0.1f - 3;
    return false;
}

__forceinline void Materialize(Object& object) {
    if (object.scale.y > 1) {
        object.scale.y -= 0.2f;
        if (object.scale.y < 1) {
            object.scale.y = 1;
        }
    }
    if (object.scale.x < 1) {
        object.scale.x += 0.1f;
        if (object.scale.x > 1) {
            object.scale.x = 1;
        }
    }
    if (object.channels.alpha <= 235) {
        object.channels.alpha += 20;
    } else {
        object.channels.alpha = 255;
    }
}

__forceinline void HoldPillar(Object& object) {
    object.scale.x = 1;
    object.scale.y = 1;
    object.channels.alpha = 255;
}

__forceinline void Disperse(Object& object) {
    object.center.x = static_cast<float>(object.attack_frame->effect_x);
    object.center.y = static_cast<float>(-object.attack_frame->effect_y);
    object.scale.x *= 0.9f;
    object.scale.y += object.action_values[0];
    object.action_values[0] += 0.05f;
}

__forceinline bool EnteredFrame(const Object& object, short sequence, short frame) {
    return object.sequence == sequence && !object.frame_time && object.frame == frame;
}

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

__forceinline void GroundSpray(Object& object) {
    for (float i = 0; i < 10; ++i) {
        float args[3];
        args[0] = i * 36 + RandomRange(15);
        args[1] = RandomRange(30) * 0.1f + 20;
        args[2] = 2;
        object.Spawn(848, object.position.x, object.GroundHeight(), object.direction,
                     1 - 2 * (Sin(-args[0]) >= 0), args, 3);
    }
}

__forceinline void PinMask(Object& object) {
    object.mask->position.y = object.GroundHeight();
    object.mask->position.x = object.position.x;
}

__forceinline void Stop(Object& object, short sequence) {
    object.SetSequence(sequence);
    object.speed.y = 0;
    object.speed.x = 0;
}

__forceinline void ParentAnchor(Object& object) {
    object.direction = object.linked_parent->direction;
    object.position.x = object.linked_parent->position.x +
                        object.direction * object.linked_parent->attack_frame->effect_x;
    object.position.y = object.linked_parent->position.y -
                        object.linked_parent->attack_frame->effect_y;
}

__forceinline void Rehit(Object& object, int ticks) {
    object.CheckGraze(0);
    if (object.collision && object.collision_limit >= 1) {
        if (++object.action_data[1] >= ticks) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
}

__forceinline void Bounce(Object& object) {
    object.speed.y -= 0.5f;
    if (object.speed.y < 0 && object.position.y <= object.GroundHeight()) {
        object.speed.y = -object.speed.y;
    }
}

__forceinline void SplashLayer(Object& object, short id) {
    float args[] = {0, 0, 3};
    object.SpawnChild(id, object.position.x + object.direction * object.attack_frame->effect_x,
                      object.position.y - object.attack_frame->effect_y,
                      object.direction, -1, args, 3);
}

__forceinline void FollowOffset(Object& object, int x, int y) {
    object.position.x = object.fighter->position.x + object.direction * x;
    object.position.y = object.fighter->position.y + y;
}

} // namespace sanae_objects
