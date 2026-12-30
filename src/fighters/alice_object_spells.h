#pragma once

#include "fighters/alice_object_skills.h"

namespace alice_objects {

__forceinline void SpellImpact(Object& object, short action, int sound) {
    object.render_mode = kGrayscale;
    object.ShakeCamera(10);
    object.NextSequence();
    float args[3] = {0, 0, 2};
    object.position.y = object.GroundHeight();
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(sound);
}

__forceinline bool SpellDebris(Object& object) {
    object.rotation.z += 15;
    if (object.channels.alpha <= 10) {
        return false;
    }
    object.channels.alpha -= 10;
    object.speed.y -= 0.5f;
    Move(object);
    return true;
}

__forceinline bool SpellRing(Object& object, float growth) {
    object.scale.y = object.scale.x += growth;
    if (object.sequence_time > 0) {
        if (object.channels.blue <= 25) {
            object.channels.green -= 25;
            object.channels.blue -= 25;
        } else {
            if (object.channels.alpha <= 25) {
                return false;
            }
            object.channels.green = 0;
            object.channels.blue = 0;
            object.channels.alpha -= 25;
        }
    }
    return true;
}

__forceinline bool SpellFlash(Object& object, float growth) {
    object.scale.y = object.scale.x += growth;
    if (object.sequence_time >= 0) {
        if (object.channels.blue >= 25) {
            object.channels.green -= 25;
            object.channels.blue -= 25;
        } else {
            object.channels.green = 0;
            object.channels.blue = 0;
        }
        if (!Fade(object, 25)) {
            return false;
        }
    }
    return true;
}

__forceinline bool SpellSpark(Object& object, bool slow_fade) {
    object.scale.y = object.scale.x += 0.01f;
    StartMotion(object);
    object.parameters[1] -= 1.5f;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
        if (slow_fade && !Fade(object, 5)) {
            return false;
        }
    }
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.2f;
    return slow_fade || Fade(object, 5);
}

__forceinline void RotateAnchor(Object& object, int step) {
    object.action_data[4] += 3;
    object.action_data[3] += object.direction * step;
    if (object.action_data[4] >= 90) {
        object.action_data[4] = 90;
    }
}

__forceinline void MoveAnchor(Object& object) {
    float& speed = object.action_values[2];
    const int facing = object.direction;
    object.action_values[0] += facing * speed;
    speed -= 1.5f;
    if (speed < 1) {
        speed = 1;
    }
    RotateAnchor(object, 4);
    if (object.sequence == 1) {
        object.action_values[3] += 3;
    }
    object.position.x = object.action_values[0] + Sin(static_cast<float>(object.action_data[4])) * object.action_values[3] *
                        Cos(object.action_data[3] + object.parameters[3]);
    object.position.y = object.action_values[1] + Sin(static_cast<float>(object.action_data[4])) * object.action_values[3] *
                        Sin(object.action_data[3] + object.parameters[3]);
}

__forceinline void OrbitAnchor(Object& object, int step, float radius) {
    object.action_values[2] -= 2;
    if (object.action_values[2] < 2) {
        object.action_values[2] = 2;
    }
    RotateAnchor(object, step);
    object.position.x = object.action_values[0] + Sin(static_cast<float>(object.action_data[4])) * radius *
                        Cos(object.action_data[3] + object.parameters[3]);
    object.position.y = object.action_values[1] + Sin(static_cast<float>(object.action_data[4])) * radius *
                        Sin(object.action_data[3] + object.parameters[3]);
}

__forceinline void OpenAnchor(Object& object) {
    object.NextSequence();
    object.layer = 1;
    object.collision_limit = 1;
}

__forceinline bool AnchorRing(Object& object) {
    if (!object.linked_parent) {
        return false;
    }
    if (object.linked_parent->sequence == 1) {
        if (object.channels.alpha <= 225) {
            object.channels.alpha += 30;
        } else {
            object.channels.alpha = 255;
        }
        FollowParent(object);
    } else {
        if (object.channels.alpha < 30) {
            return false;
        }
        object.scale.y = object.scale.x += 0.15f;
        object.channels.alpha -= 30;
    }
    object.rotation.z += 25;
    return true;
}

__forceinline bool EndSpellBeam(const Object& object) {
    return (object.fighter->action != 602 && object.fighter->action != 652) ||
           ((object.fighter->action == 602 || object.fighter->action == 652) && object.fighter->sequence == 3);
}

__forceinline bool SpellEmitter(Object& object, bool orbit) {
    if (!object.action_data[0]) {
        if (object.sequence_time < (orbit ? 90 : 60)) {
            FollowEmitter(object);
        } else {
            object.action_data[0] = 1;
        }
        if (Hit(object)) {
            return false;
        }
        // 855 checks its own sequence here. 852 checks the player's.
        if (orbit) {
            if (object.fighter->action != 605 || object.sequence == 3) {
                object.action_data[0] = 1;
            }
        } else if (EndSpellBeam(object)) {
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1) {
        object.scale.y = object.scale.x *= 0.85f;
        if (object.scale.x < 0.02f) {
            return false;
        }
    }
    return true;
}

__forceinline void LaunchSpoke(Object& object, float angle) {
    object.fighter->PlayCharacterSound(30);
    float args[3] = {object.action_values[0] - angle, 0, 2};
    object.SpawnChild(857, object.position.x + object.direction * 40, object.position.y + 5,
                      object.direction, -1, args, 3);
}

__forceinline void StopSpokes(Object& object) {
    object.SetSequence(8);
    object.action_values[0] = 0;
}

__forceinline void ReportContact(Object& object, bool cancel) {
    if (object.collision == Object::kGrazed && object.linked_parent) {
        ++object.linked_parent->action_data[0];
    }
    object.CheckGraze(0);
    if (cancel) {
        object.CheckCancel(0);
    }
    if (object.collision != Object::kNoContact && ++object.action_data[1] >= 5) {
        object.collision = Object::kNoContact;
        object.collision_limit = 1;
        object.action_data[1] = 0;
        if (object.linked_parent) {
            object.linked_parent->action_data[0] += 5;
        }
    }
}

__forceinline bool FadeSpoke(Object& object) {
    if (!Fade(object, 8)) {
        return false;
    }
    object.channels.blue -= 8;
    object.channels.green -= 8;
    return true;
}

__forceinline bool UpdateSpoke(Object& object) {
    if (!object.linked_parent) {
        return false;
    }
    object.rotation.z = object.parameters[0] + object.linked_parent->action_values[1];
    if (!object.action_data[0]) {
        object.position.x = object.linked_parent->position.x + object.direction * 40;
        object.position.y = object.linked_parent->position.y + 5;
        if (object.linked_parent->sequence != 1) {
            object.action_data[0] = 2;
        }
        if (!object.action_data[0]) {
            object.scale.y += 0.05f;
            if (object.scale.y >= 1) {
                object.scale.y = 1;
                object.collision_limit = 1;
                object.action_data[0] = 1;
            }
            if (!object.linked_parent || object.linked_parent->sequence != 1) {
                object.action_data[0] = 2;
            }
        }
    }
    if (object.action_data[0] == 1) {
        ReportContact(object, false);
        if (!object.linked_parent || object.linked_parent->sequence != 1) {
            object.action_data[0] = 2;
        }
    }
    if (object.action_data[0] == 2) {
        object.collision_limit = 0;
        object.scale.y *= 0.85f;
        if (!FadeSpoke(object)) {
            return false;
        }
    }
    return true;
}

__forceinline bool UpdateHub(Object& object) {
    if (!object.action_data[0]) {
        object.scale.y = object.scale.x = (1 - object.action_values[0]) * 0.75f + 0.25f;
        object.action_values[0] *= 0.95f;
        if (object.action_values[0] <= 0.75f) {
            if (object.collision == Object::kNoContact) {
                object.collision_limit = 1;
            }
            ReportContact(object, true);
        }
        if (object.sequence_time % 15 == 0) {
            AttachLight(object, 857, 4);
        }
        if (object.linked_parent) {
            object.position.x = object.linked_parent->position.x + object.direction * 40;
            object.position.y = object.linked_parent->position.y + 5;
            object.scale.y = object.scale.x = object.sequence_time % 2 * 0.1f + 1;
            if (object.linked_parent->sequence == 5 || object.linked_parent->sequence == 6 ||
                object.linked_parent->sequence == 8) {
                object.action_data[0] = 1;
            }
        } else {
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1) {
        object.scale.y = object.scale.x *= 0.97f;
        if (!FadeSpoke(object)) {
            return false;
        }
    }
    return true;
}

__forceinline bool HoldingThread(const Object& object) {
    return (object.fighter->action == 609 || object.fighter->action == 659) &&
           object.fighter->sequence == 1;
}

__forceinline void RearmThread(Object& object) {
    if (object.collision != AttackObject::kNoContact && ++object.action_data[0] > 4) {
        object.action_data[0] = 0;
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool FadeThread(Object& object, float factor) {
    object.scale.y = object.scale.x *= factor;
    if (!Fade(object, 6)) {
        return false;
    }
    object.channels.blue -= 6;
    object.channels.green -= 6;
    return true;
}

__forceinline void BurstSpellRunner(Object& object, bool grounded, bool offset) {
    object.ShakeCamera(10);
    if (offset) {
        object.SetSequence(6);
        object.render_mode = kGrayscale;
    } else {
        object.render_mode = kGrayscale;
        object.SetSequence(6);
    }
    object.shadow = false;
    DollBurst(object, 861);
    object.fighter->PlayCharacterSound(6);
    if (grounded) {
        object.position.y = offset ? object.GroundHeight() + object.action_values[2] : object.GroundHeight();
    }
    object.speed.y = 12;
    object.speed.x = -10;
}

} // namespace alice_objects
