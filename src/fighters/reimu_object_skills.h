#pragma once

#include "fighters/reimu_object_motion.h"

#include <cmath>

namespace reimu_objects {

__forceinline void ExpandSeal(Object& object) {
    StartMotion(object);
    if (object.scale.x < 1) {
        object.scale.x += 0.1f;
        object.scale.y += 0.1f;
    } else {
        object.scale.y = object.scale.x = 1;
        object.NextSequence();
    }
}

// Actions 810 and 812 gain a longer graze window at different skill levels.
__forceinline int GrazeLimit(const Object& object, int skill) {
    int limit = skill == 0 ? 4 : 5;
    if (object.fighter->skill_levels[skill] >= (skill == 0 ? 1 : 2)) {
        limit = 10;
    }
    if (object.fighter->skill_levels[skill] >= 3) {
        limit = 15;
    }
    if (object.fighter->skill_levels[skill] >= 4) {
        limit = 20;
    }
    return limit;
}

__forceinline bool HomingContact(Object& object) {
    StartMotion(object);
    if (object.collision) {
        object.parameters[1] = 2;
        ++object.action_data[2];
        object.CheckGraze(GrazeLimit(object, 0));
        if (object.collision == AttackObject::kGrazed) {
            object.collision_limit = 0;
        }
        if (object.fighter->skill_levels[0] >= 4) {
            object.CheckCancel(2);
        }
        if (object.collision == AttackObject::kClashLost ||
            object.collision == AttackObject::kClashWon) {
            object.collision_limit = 0;
        }
        if (!object.collision_limit) {
            object.SetSequence(3);
            return false;
        }
        if (object.action_data[2] > 5) {
            object.action_data[2] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    return true;
}

__forceinline void SealShadow(Object& object, short id, float kind) {
    float args[] = {object.rotation.z, 0, kind};
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void FanImpact(Object& object) {
    float args[] = {0, 0, 3};
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[2] = 4;
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[2] = 4;
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
}

// Slot zero gives the forward heading. Each new seal adds a separate
// radial velocity in the direction stored in slot three.
__forceinline void SealRing(Object& object, float* args, int count) {
    for (float i = 0; i < count; ++i) {
        args[0] = object.parameters[0];
        args[1] = 0;
        args[2] = 2;
        args[3] = args[0] + i * (360 / count);
        object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
}

__forceinline void SplitSeal(Object& object) {
    float args[4];
    args[0] = object.parameters[0];
    args[1] = 0;
    args[2] = 3;
    object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(20);
    if (object.fighter->skill_levels[8] <= 1) {
        SealRing(object, args, 6);
    } else if (object.fighter->skill_levels[8] <= 3) {
        SealRing(object, args, 8);
    } else {
        SealRing(object, args, 10);
    }
    Retire(object);
}

__forceinline void PlaceBarrier(Object& object, float type) {
    float args[] = {0, 0, type};
    object.fighter->Spawn(815, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline int BarrierDuration(const Object& object) {
    int duration = 90;
    if (object.fighter->skill_levels[1] >= 1) {
        duration = 150;
    }
    if (object.fighter->skill_levels[1] >= 2) {
        duration = 180;
    }
    if (object.fighter->skill_levels[1] >= 3) {
        duration = 210;
    }
    if (object.fighter->skill_levels[1] >= 4) {
        duration = 240;
    }
    return duration;
}

__forceinline void Reveal(Object& object, int step) {
    if (object.channels.alpha <= 255 - step) {
        object.channels.alpha += step;
    } else {
        object.channels.alpha = 255;
    }
}

__forceinline void StartPanel(Object& object) {
    Reveal(object, 20);
    if (object.channels.alpha == 255) {
        object.collision_limit = 1;
        object.action_data[0] = 1;
    }
}

__forceinline void CheckPanel(Object& object) {
    object.CheckGraze(0);
    if (object.collision == AttackObject::kHitContact ||
        object.fighter->action < 525 || object.fighter->action > 529 ||
        object.fighter->sequence >= 3) {
        object.collision_limit = 0;
    }
    object.CheckCancel(0);
}

__forceinline void PanelShadow(Object& object, float angle, float type) {
    float args[] = {angle, 0, type};
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool ClosePanel(Object& object, bool vertical) {
    if (!object.collision_limit && object.action_data[0] > 0) {
        if (object.action_data[0] == 1) {
            object.speed.x = 0;
            ++object.action_data[0];
            PanelShadow(object, vertical ? -object.rotation.z : 0, vertical ? 6 : 2);
        }
        if (!DrainAlpha(object, 40)) {
            return false;
        }
    }
    return true;
}

__forceinline bool HorizontalPanel(Object& object) {
    if (object.SpawnOnHit(0, 1, 5)) {
        Retire(object);
        return false;
    }
    if (!object.action_data[0]) {
        object.speed.x += 2.5f;
        if (object.sequence_time % 3 == 0) {
            PanelShadow(object, 0, 3);
        }
        if (object.speed.x > -1) {
            object.speed.x = -1;
        }
        StartPanel(object);
    }
    if (object.action_data[0] == 1) {
        object.speed.x += 2.5f;
        if (object.speed.x > 1.5f) {
            object.speed.x = 1.5f;
        }
        CheckPanel(object);
    }
    if (!ClosePanel(object, false)) {
        return false;
    }
    object.position.x += object.direction * object.speed.x;
    return true;
}

__forceinline bool VerticalPanel(Object& object) {
    if (object.SpawnOnHit(0, 1, 5)) {
        Retire(object);
        return false;
    }
    if (!object.action_data[0]) {
        if (object.speed.y < 0) {
            object.speed.y += 2.5f;
            if (object.speed.y > -0.5f) {
                object.speed.y = -0.5f;
            }
        }
        if (object.speed.y > 0) {
            object.speed.y -= 2.5f;
            if (object.speed.y < 0.5f) {
                object.speed.y = 0.5f;
            }
        }
        if (object.sequence_time % 3 == 0) {
            PanelShadow(object, -object.rotation.z, 7);
        }
        StartPanel(object);
    }
    if (object.action_data[0] == 1) {
        if (Sin(-object.parameters[0]) < 0) {
            object.speed.y += 2.5f;
            if (object.speed.y > 1.5f) {
                object.speed.y = 1.5f;
            }
        } else {
            object.speed.y -= 2.5f;
            if (object.speed.y < -1.5f) {
                object.speed.y = -1.5f;
            }
        }
        CheckPanel(object);
    }
    if (!ClosePanel(object, true)) {
        return false;
    }
    object.position.y += object.speed.y;
    return true;
}

// The fixed trap waits half a second. Its moving counterpart arms as soon
// as the horizontal speed reaches zero.
__forceinline bool TriggerTrap(Object& object) {
    if (std::fabs(object.opponent->position.x - object.position.x) <= 120 &&
        std::fabs(object.opponent->position.y - object.position.y) <= 10) {
        object.SetSequence(6);
        float pillar[] = {0, 0, 4};
        object.SpawnChild(817, object.position.x, object.position.y, object.direction, 1, pillar, 3);
        for (int i = 0; i < 14; ++i) {
            pillar[0] = static_cast<float>(RandomRange(360));
            pillar[1] = RandomRange(25) + 15.0f;
            pillar[2] = 8;
            object.SpawnChild(817, object.position.x, object.position.y, object.direction,
                              1, pillar, 3);
        }
        return true;
    }
    if (object.sequence_time % 30 == 0 || object.sequence_time % 30 == 2 ||
        object.sequence_time % 30 == 4) {
        float spark[3];
        spark[0] = 45.0f - RandomRange(270);
        spark[1] = static_cast<float>(RandomRange(40));
        spark[2] = 3;
        object.fighter->Spawn(817, object.position.x + 100 - RandomRange(200),
                              object.position.y + 50 - RandomRange(100),
                              object.direction, 1, spark, 3);
    }
    return false;
}

__forceinline bool ExpireTrap(Object& object) {
    if (object.sequence_time >= (object.fighter->skill_levels[9] + 3) * 60 ||
        ((object.fighter->action == 530 || object.fighter->action == 531) &&
         !object.fighter->sequence)) {
        Retire(object);
        return true;
    }
    return false;
}

__forceinline void TrapPillar(Object& object) {
    object.CheckGraze(0);
    RefreshContact(object);
    if (object.collision_limit <= 0 || object.linked_parent->action_data[0] == 1) {
        object.collision_limit = 0;
        object.scale.x *= 0.9f;
        ObjectMotion::Accumulate(object.scale.y, object.action_values[0]);
        object.action_values[0] -= 0.1f;
        if (object.action_values[0] < 0) {
            object.action_values[0] = 0;
        }
        if (object.channels.alpha >= 10) {
            object.channels.alpha -= 10;
        } else {
            object.channels.alpha = 0;
        }
    } else {
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.01f) + 1;
    }
}

__forceinline void FollowFighter(Object& object) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y;
}

__forceinline void BounceNeedle(Object& object, bool reflected) {
    float args[] = {-object.rotation.z, 0, 2};
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.ClearTrail();
    object.NextSequence();
    if (reflected) {
        object.speed.x = -object.speed.x * 0.5f;
    } else {
        object.speed.x *= 0.25f;
    }
    object.speed.y = ObjectSetup::RandomStep(60, 0.1f) + 7;
}

__forceinline void ShatterOrb(Object& object) {
    float args[] = {0, 0, 2, 0};
    object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 3;
    object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 4);
    Retire(object);
}

__forceinline void ReleaseOrb(Object& object) {
    object.fighter->PlayCharacterSound(19);
    object.NextFrame();
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
    object.parameters[1] = 5;
    object.TurnTowardOpponent(0, 360, 100);
    object.parameters[0] += RandomRange(30) - 15.0f;
    object.rotation.z = object.parameters[0];
    float args[] = {object.rotation.z, 0, 1, 0};
    object.SpawnChild(822, object.position.x, object.position.y, object.direction, -1, args, 4);
}

__forceinline void OrbDebris(Object& object) {
    float args[4];
    args[0] = 0;
    args[1] = 0;
    args[2] = RandomRange(100) < 50 ? 5.0f : 6.0f;
    args[3] = 0;
    object.Spawn(822, object.position.x + 100 - RandomRange(200),
                 object.position.y + 100 - RandomRange(200),
                 1 - 2 * (RandomRange(100) > 50), 1, args, 4);
}

__forceinline bool IsKick(const Object& object) {
    return object.fighter->action == 560 || object.fighter->action == 561 ||
           object.fighter->action == 565 || object.fighter->action == 566 ||
           object.fighter->action == 614;
}

} // namespace reimu_objects
