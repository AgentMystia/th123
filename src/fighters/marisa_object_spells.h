#pragma once

#include "fighters/marisa_object_skills.h"

namespace marisa_objects {

__forceinline void RefreshBeam(Object& object) {
    if (object.sequence_time % 3 == 0) {
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline void HoldBeam(Object& object, int action, int height, int timeout) {
    FollowFighter(object, 25, height);
    if (object.fighter->action != action || object.fighter->sequence != 1) {
        object.NextSequence();
    }
    if (action == 601 ? object.sequence_time >= timeout : object.sequence_time > timeout) {
        object.NextSequence();
    }
}

__forceinline bool ReleaseBeam(Object& object, float ratio) {
    object.scale.y *= ratio;
    object.scale.x += 0.2f;
    if (object.sequence_time == 40) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool FadeBeam(Object& object) {
    object.scale.y -= 0.01f;
    object.scale.x -= 0.01f;
    return Fade(object, 10);
}

__forceinline void SwingBeam(Object& object) {
    object.rotation.z += object.parameters[1];
    object.parameters[1] *= 0.9f;
    if (object.parameters[1] > -0.3f && object.parameters[1] < 0) {
        object.parameters[1] = -0.3f;
    }
    if (object.parameters[1] < 0.3f && object.parameters[1] > 0) {
        object.parameters[1] = 0.3f;
    }
}

__forceinline void ChargeBeam(Object& object) {
    object.CheckGraze(0);
    if (object.scale.y < 1.5f) {
        object.scale.y += 0.25f;
    } else {
        RefreshBeam(object);
    }
}

__forceinline void AimBeam(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * (object.fighter->speed.x + 30);
    object.position.y = object.fighter->position.y + 54 + object.fighter->speed.y;
}

__forceinline void FollowBeam(Object& object, int timeout) {
    AimBeam(object);
    if (object.fighter->action != 603 ||
        (object.fighter->sequence != 3 && object.fighter->sequence != 2)) {
        object.NextSequence();
    }
    if (object.sequence_time > timeout) {
        object.NextSequence();
    }
    object.rotation.z = object.fighter->action_values[0];
}

__forceinline bool OrbitSource(Object& object) {
    if (!object.action_data[0]) {
        if (object.sequence_time % 30 == 0) {
            float args[] = {0, 0, 5};
            object.SpawnChild(854, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        object.parameters[0] += object.action_values[1];
        object.action_values[1] -= 0.1f;
        if (object.action_values[1] < 3) {
            object.action_values[1] = 3;
        }
        object.parameters[1] += object.action_values[0];
        object.action_values[0] -= 0.5f;
        if (object.action_values[0] <= 0.25f) {
            object.action_values[0] = 0.25f;
        }
        if (object.fighter->action == 604) {
            object.position.x = object.fighter->position.x + object.fighter->direction *
                (object.fighter->attack_frame->effect_x +
                 object.parameters[1] * 0.5f * Cos(-object.parameters[0]));
            object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y +
                                Sin(-object.parameters[0]) * object.parameters[1];
            if (object.fighter->sequence == 4) {
                object.action_data[0] = 1;
            }
        } else {
            object.action_data[0] = 1;
        }
        if (Cos(-object.parameters[0]) > 0) {
            object.layer = -1;
        } else {
            object.layer = 1;
        }
    } else {
        object.speed.y -= 0.15f;
        if (!DrainAlpha(object, 6)) {
            return false;
        }
        object.position.y += object.speed.y;
    }
    return true;
}

// The thin overlay follows the same beam but has no collision box.
__forceinline bool OrbitBeam(Object& object, bool overlay) {
    object.action_values[0] -= 20;
    object.action_values[1] += object.action_values[2];
    if (!object.action_data[0]) {
        if (!object.linked_parent) {
            --object.lifetime;
            return false;
        }
        object.layer = object.linked_parent->layer;
        object.rotation.z = object.parameters[0] =
            Sin(object.linked_parent->parameters[0]) * object.fighter->action_values[0];
        object.position.x = object.linked_parent->position.x +
                            Cos(-object.parameters[0]) * 50 * object.direction;
        object.position.y = object.linked_parent->position.y + Sin(-object.parameters[0]) * 50;
        object.scale.y = (overlay ? 0.25f : 1.0f) -
                         Cos(-object.linked_parent->parameters[0]) * (overlay ? 0.1f : 0.25f);
        if (object.linked_parent->action_data[0] == 1) {
            object.action_data[0] = 1;
        }
        object.action_values[2] += 3;
        if (!overlay) {
            BeamBox(object, 0, object.parameters[0]);
            object.CheckGraze(0);
            if (object.collision && ++object.action_data[1] >= 19) {
                object.collision_limit = 1;
                object.collision = AttackObject::kNoContact;
                object.action_data[1] = 0;
            }
        }
        if (!object.linked_parent) {
            --object.lifetime;
            return false;
        }
        if (object.linked_parent->action_data[0] == 1) {
            object.action_data[0] = 1;
        }
    } else {
        object.action_values[2] *= 0.8f;
        object.collision_limit = 0;
        object.scale.y *= 0.85f;
        if (object.scale.y <= 0.01f) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline bool OrbitStar(Object& object) {
    if (object.frame == 0) {
        object.action_values[0] += object.parameters[1];
        Slow(object, 0.5f, 0.3f);
        if (object.sequence_time >= object.parameters[3]) {
            object.NextFrame();
            float args[] = {0, 0, 6, 0};
            object.fighter->PlayCharacterSound(25);
            object.SpawnChild(856, object.position.x, object.position.y, object.fighter->direction, 1, args, 4);
        }
    }
    if (object.frame == 1) {
        object.scale.y = object.scale.x = object.frame_time % 3 * 0.1f + 1;
        if (object.frame_time % 5 == 0) {
            float args[] = {0, 0, 8, 0};
            object.SpawnChild(856, object.position.x, object.position.y, object.fighter->direction, 1, args, 4);
        }
        if (object.frame_time == 60) {
            object.NextFrame();
        }
    }
    if (object.frame == 2) {
        object.scale.y = object.scale.x *= 0.85f;
        if (object.scale.y <= 0.05f) {
            --object.lifetime;
            return false;
        }
    }
    object.position.x = object.fighter->position.x +
        Cos(object.parameters[0] + object.sequence_time * 3) * object.action_values[0] * object.direction;
    object.position.y = object.fighter->position.y + 100 +
        Sin(object.parameters[0] + object.sequence_time * 3) * object.action_values[0];
    return true;
}

__forceinline bool Sweep(Object& object) {
    object.speed.x = 80;
    object.speed.y = 0;
    if (object.position.y <= 150) {
        object.fighter->CreateEffect(127, object.position.x, 0, object.direction, 1);
    }
    if (object.sequence_time % 2 == 0) {
        float args[] = {(RandomU32() % 80) - 40.0f, (RandomU32() % 15) + 10.0f, 5};
        object.fighter->Spawn(857, object.position.x - object.direction * 83, object.position.y + 77,
                              -object.direction, 1, args, 3);
    }
    if (object.direction > 0 && object.fighter->position.x < object.position.x &&
        object.fighter->sequence == 2 && object.fighter->action == 607) {
        object.fighter->speed.x = 80;
    }
    if (object.direction < 0 && object.fighter->position.x > object.position.x &&
        object.fighter->sequence == 2 && object.fighter->action == 607) {
        object.fighter->speed.x = 80;
    }
    if (object.position.x > 2000 || object.position.x < -720) {
        --object.lifetime;
        object.fighter->action_data[0] = 1;
        return false;
    }
    return true;
}

__forceinline void HomingCopy(Object& object) {
    float args[] = {object.rotation.z, 0, static_cast<float>(object.sequence), 1};
    object.fighter->Spawn(858, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void MeteorTrail(Object& object) {
    if (object.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(10) + 10.0f, 9};
        object.Spawn(859, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void RefreshMeteor(Object& object) {
    if (object.collision && ++object.action_data[1] >= 2) {
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
        object.action_data[1] = 0;
    }
}

__forceinline void MeteorImpact(Object& object, short action) {
    float args[3];
    args[0] = 0;
    args[1] = 0;
    if (action == 864) {
        args[2] = 4;
    }
    BottleSmoke(object);
    args[2] = 1;
    object.fighter->Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.fighter->Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->ShakeCamera(20);
    object.fighter->PlayCharacterSound(40);
    args[2] = 2;
    for (float i = 0; i < 20; ++i) {
        args[0] = i * 18 + RandomU32() % 30;
        args[1] = (RandomU32() % 100) * 0.1f + 15;
        char layer = 1 - 2 * (Sin(-args[0]) > 0);
        object.Spawn(action, object.position.x, object.position.y, object.direction, layer, args, 3);
    }
}

__forceinline bool MeteorDust(Object& object) {
    StartMotion(object);
    Slow(object, 0.5f, 0.5f);
    MoveSpark(object);
    Grow(object, 0.01f);
    return DrainAlpha(object, 3);
}

__forceinline bool MeteorShock(Object& object) {
    Grow(object, 0.5f);
    if (!DrainAlpha(object, 15)) {
        return false;
    }
    object.channels.red -= 15;
    object.channels.green -= 15;
    return true;
}

__forceinline void Damp(Object& object, float ratio, float minimum) {
    object.parameters[1] *= ratio;
    if (object.parameters[1] < minimum) {
        object.parameters[1] = minimum;
    }
}

__forceinline bool MeteorFlash(Object& object, bool flat) {
    StartMotion(object);
    Damp(object, 0.95f, 1);
    if (flat) {
        object.speed.y *= 0.2f;
    }
    object.rotation.z += object.action_values[1];
    Grow(object, 0.01f);
    if (!DrainAlpha(object, 8)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline void AdvanceImpact(Object& object, short action) {
    if (object.Advance() || Entered(object, 2) || Entered(object, 5)) {
        --object.lifetime;
        return;
    }
    if (object.sequence == 1 && !object.frame_time && object.frame == 13) {
        float args[] = {0, 0, 4};
        object.Spawn(action, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline bool ShootingStar(Object& object) {
    if (object.position.x > kStageWidth + 100 || object.position.x < -100 ||
        object.position.y > 1060 || object.position.y < -100) {
        --object.lifetime;
        return false;
    }
    if (object.sequence_time % 10 == 0) {
        float args[] = {object.parameters[0], 0, 1, 0};
        object.SpawnChild(861, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
    object.CheckGraze(0);
    if (object.collision && object.collision_limit <= 0) {
        --object.lifetime;
        object.fighter->PlayCharacterSound(21);
        for (int i = 0; i < 12; ++i) {
            float args[] = {0, 0, 2, 0};
            object.Spawn(861, object.position.x, object.position.y, object.direction, 1, args, 4);
        }
        return false;
    }
    if (object.collision) {
        if (object.collision == AttackObject::kClashLost) {
            object.collision_limit = 0;
        }
        object.collision = AttackObject::kNoContact;
    }
    Move(object);
    return true;
}

__forceinline bool FadeRing(Object& object) {
    if (!DrainAlpha(object, 15)) {
        return false;
    }
    object.channels.green -= 15;
    object.channels.red -= 15;
    return true;
}

__forceinline bool OrbitEnded(const Object& object) {
    return object.fighter->hp <= 0 || object.opponent->hp <= 0 || object.fighter->orbit_time <= 0;
}

__forceinline void FireOrbitStar(Object& object) {
    object.fighter->orbit_mode = 1;
    object.fighter->PlayCharacterSound(0);
    float args[3];
    args[0] = -Atan2(object.opponent->position.y - object.fighter->position.y,
                     object.fighter->direction * (object.opponent->position.x - object.fighter->position.x));
    if (args[0] > 30) {
        args[0] = 30;
    }
    if (args[0] < -30) {
        args[0] = -30;
    }
    args[1] = 15;
    args[2] = 8;
    object.Spawn(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
    args[2] = 9;
    object.Spawn(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
    args[2] = 10;
    object.Spawn(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
}

__forceinline void OrbitLaser(Object& object) {
    object.action_data[0] = 1;
    if (object.sequence == 0) {
        object.fighter->PlayCharacterSound(4);
    }
    float args[] = {0, 0, 19};
    object.SpawnChild(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
    args[2] = 21;
    object.SpawnChild(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
}

__forceinline void OrbitTrail(Object& object) {
    float args[] = {0, 0, 23};
    object.Spawn(865, object.position.x, object.position.y, object.direction, -1, args, 3);
    if (RandomRange(100) >= 90) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 24;
        object.Spawn(865, object.position.x + RandomRange(50) - 25, object.position.y + RandomRange(50) - 25,
                     object.direction, 1, args, 3);
    }
    if (!object.action_data[1]) {
        object.collision = AttackObject::kNoContact;
        object.collision_limit = 1;
        object.action_data[1] = 1;
    }
    if (object.collision && ++object.action_data[2] >= 11) {
        object.action_data[2] = 0;
        object.collision = AttackObject::kNoContact;
        object.collision_limit = 1;
    }
}

__forceinline void OrbitPosition(Object& object) {
    if (object.fighter->orbit_mode == 50) {
        object.parameters[1] += 0.25f;
        if (object.parameters[1] > 180) {
            object.parameters[1] = 180;
        }
        object.position.x = object.fighter->orbit_center.x +
            Cos(-object.parameters[0] - object.fighter->orbit_angle) * object.parameters[1] * object.direction;
        object.position.y = object.fighter->orbit_center.y +
            Sin(-object.parameters[0] - object.fighter->orbit_angle) * object.parameters[1];
    } else {
        if (object.parameters[1] <= 120) {
            object.parameters[1] += 5;
            if (object.parameters[1] > 120) {
                object.parameters[1] = 120;
            }
        } else {
            object.parameters[1] -= 0.5f;
            if (object.parameters[1] < 120) {
                object.parameters[1] = 120;
            }
        }
        object.position.x = object.fighter->position.x +
            Cos(-object.parameters[0] - object.fighter->orbit_angle) * object.parameters[1] * object.direction;
        object.position.y = object.fighter->position.y + 100 +
            Sin(-object.parameters[0] - object.fighter->orbit_angle) * object.parameters[1];
    }
}

__forceinline bool Satellite(Object& object) {
    if (!object.fighter->orbit_mode) {
        object.action_data[0] = 0;
        object.action_data[1] = 0;
        object.action_data[2] = 0;
        object.collision_limit = 0;
        object.collision = AttackObject::kNoContact;
    }
    if (!OrbitEnded(object)) {
        if (object.fighter->orbit_mode == object.sequence + 2) {
            FireOrbitStar(object);
        }
        if (object.fighter->orbit_mode == 8 && !object.action_data[0]) {
            OrbitLaser(object);
        }
        if (object.fighter->orbit_mode == 50) {
            OrbitTrail(object);
        }
        OrbitPosition(object);
        return true;
    }
    float args[] = {0, 0, 6};
    object.Spawn(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
    args[2] = 7;
    object.Spawn(865, object.position.x, object.position.y, object.fighter->direction, 1, args, 3);
    --object.lifetime;
    return false;
}

__forceinline bool OutsideHigh(const Object& object) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 1060 || object.position.y < -100;
}

__forceinline bool OrbitShot(Object& object) {
    object.CheckGraze(5);
    if (object.SpawnOnHit(0, 0, 3)) {
        --object.lifetime;
        return false;
    }
    if (object.collision_limit <= 0) {
        float args[] = {0, 0, 9};
        object.Spawn(865, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 10;
        object.Spawn(865, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    object.parameters[1] += 0.1f;
    StartMotion(object);
    Move(object);
    if (OutsideHigh(object)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void RefreshLaser(Object& object) {
    if (object.collision && ++object.action_data[1] >= 5) {
        object.action_data[1] = 0;
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool SatelliteBeam(Object& object) {
    if (object.fighter->orbit_mode == 50) {
        object.action_data[0] = 1;
    }
    if (object.linked_parent) {
        object.position.x = object.linked_parent->position.x + object.direction * 50;
        object.position.y = object.linked_parent->position.y;
        object.rotation.z = Sin(-object.linked_parent->parameters[0] - object.fighter->orbit_angle) * -4;
    } else {
        object.action_data[0] = 1;
        object.collision_limit = 0;
    }
    if (!object.action_data[0]) {
        if (object.fighter->orbit_attack_time <= 0) {
            object.action_data[0] = 1;
            object.collision_limit = 0;
            return false;
        }
        object.scale.y += 0.1f;
        if (object.scale.y > 1) {
            object.scale.y = 1;
        }
        object.CheckGraze(0);
        RefreshLaser(object);
    } else {
        object.collision_limit = 0;
        object.scale.y *= 0.9f;
        if (!FadeBlue(object, 10)) {
            return false;
        }
    }
    return true;
}

__forceinline bool SatelliteGlow(Object& object) {
    if (object.linked_parent) {
        FollowParent(object);
    } else {
        object.action_data[0] = 1;
    }
    if (!object.action_data[0]) {
        object.scale.y = object.scale.x = Sin(object.sequence_time * 3.0f) * 0.2f + 1;
        if (object.channels.alpha <= 245) {
            object.channels.alpha += 10;
        } else {
            object.channels.alpha = 255;
        }
        if (object.fighter->orbit_attack_time <= 0) {
            object.action_data[0] = 1;
            object.collision_limit = 0;
            return false;
        }
    } else {
        object.scale.y *= 0.98f;
        if (!FadeBlue(object, 10)) {
            return false;
        }
    }
    return true;
}

__forceinline bool OrbitCenter(Object& object) {
    object.fighter->orbit_locked = true;
    if (!OrbitEnded(object)) {
        if (!object.action_data[0]) {
            object.parameters[1] -= 0.15f;
            if (object.parameters[1] <= 0) {
                object.parameters[1] = 0;
                if (++object.action_data[1] >= 45) {
                    object.action_data[0] = 1;
                }
            }
        } else {
            object.parameters[1] += 0.2f;
            object.parameters[0] = -Atan2(object.fighter->position.y + 100 - object.position.y,
                                          object.direction * (object.fighter->position.x - object.position.x));
            if ((object.fighter->position.y + 100 - object.position.y) *
                    (object.fighter->position.y + 100 - object.position.y) +
                (object.fighter->position.x - object.position.x) *
                    (object.fighter->position.x - object.position.x)
                <= object.parameters[1] * object.parameters[1]) {
                object.fighter->orbit_locked = false;
                object.fighter->orbit_mode = 0;
                --object.lifetime;
                return false;
            }
        }
        StartMotion(object);
        Move(object);
        object.fighter->orbit_center.x = object.position.x;
        object.fighter->orbit_center.y = object.position.y;
        return true;
    }
    object.fighter->orbit_locked = false;
    --object.lifetime;
    return false;
}

__forceinline bool DimColumn(Object& object) {
    if (object.action_data[0] == 2) {
        object.collision_limit = 0;
        object.scale.y *= 0.99f;
        object.scale.x += 0.2f;
        if (!Fade(object, 5)) {
            return false;
        }
    }
    return true;
}

__forceinline bool Column(Object& object) {
    if (object.linked_parent) {
        FollowParent(object);
    } else {
        object.action_data[0] = 2;
    }
    if (!object.action_data[0]) {
        if (object.fighter->action != 619) {
            object.action_data[0] = 2;
            return false;
        }
        if (object.fighter->sequence >= 5) {
            object.action_data[0] = 2;
            return false;
        }
        object.CheckGraze(0);
        object.CheckCancel(0);
        RefreshLaser(object);
    }
    return DimColumn(object);
}

__forceinline bool ColumnCharge(Object& object) {
    if (object.linked_parent) {
        FollowParent(object);
    }
    if (!object.action_data[0]) {
        if (object.fighter->action != 619) {
            object.action_data[0] = 2;
            return false;
        }
        if (object.scale.y < 0.1f) {
            object.scale.y += 0.005f;
        } else {
            object.scale.y = 0.1f;
            object.collision_limit = 1;
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1) {
        if (object.fighter->action != 619) {
            object.action_data[0] = 2;
            return false;
        }
        if (object.fighter->sequence == 4) {
            float args[3];
            args[0] = object.rotation.z;
            object.SetSequence(5);
            args[1] = 0;
            args[2] = 6;
            object.scale.x = 4;
            object.scale.y = 2;
            object.action_data[0] = 0;
            object.action_data[1] = 0;
            object.Spawn(869, object.position.x, object.position.y, object.direction, 1, args, 3);
            object.fighter->PlayCharacterSound(11);
            object.collision_limit = 1;
            object.collision = AttackObject::kNoContact;
            return false;
        }
        object.CheckGraze(0);
        object.CheckCancel(0);
        RefreshLaser(object);
    }
    return DimColumn(object);
}

__forceinline void ColumnSpark(Object& object, int spread, float minimum) {
    if (object.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(spread) * 0.1f + minimum, 12};
        object.Spawn(869, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool FollowColumn(Object& object) {
    if (object.fighter->action == 619) {
        FollowFighter(object, 100, 105);
        if (object.fighter->action == 619 && object.fighter->sequence == 4) {
            object.SetSequence(7);
            return false;
        }
    }
    if (object.fighter->action != 619) {
        object.action_data[0] = 1;
        return false;
    }
    return true;
}

__forceinline void ExpandColumn(Object& object, float speed, float growth) {
    object.action_values[0] += object.parameters[1];
    object.parameters[1] *= speed;
    object.scale.y = object.scale.x += object.parameters[3];
    object.parameters[3] *= growth;
}

__forceinline bool ColumnRing(Object& object) {
    if (!object.action_data[0]) {
        ExpandColumn(object, 0.95f, 0.8f);
        if (object.fighter->action == 619 && object.fighter->sequence == 4) {
            object.parameters[3] = 0.75f;
            object.parameters[1] = 7;
            object.action_data[0] = 1;
        }
        if (object.fighter->action != 619) {
            object.action_data[0] = 2;
            return false;
        }
    }
    if (object.action_data[0] == 1) {
        ExpandColumn(object, 0.9f, 0.95f);
        if (!Fade(object, 5)) {
            return false;
        }
    }
    if (!object.linked_parent) {
        object.action_data[0] = 2;
        return false;
    }
    object.position.x = object.linked_parent->position.x +
                        Cos(-object.parameters[0]) * object.action_values[0] * object.direction;
    object.position.y = object.linked_parent->position.y + Sin(-object.parameters[0]) * object.action_values[0];
    return object.action_data[0] != 2 || Fade(object, 10);
}

} // namespace marisa_objects
