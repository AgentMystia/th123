#include "fighters/aya.h"
#include "fighters/object_motion.h"
#include "battle/environment.h"

#include "core/math.h"
#include "core/random.h"

namespace {

typedef AyaObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectMotion::Retire;

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

__forceinline void FinishAt(Object& object, short sequence) {
    AdvanceLifetime(object);
    if (Entered(object, sequence)) {
        Retire(object);
    }
}

__forceinline bool Outside(const Object& object) {
    return object.position.x > 1380 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -160;
}

__forceinline void SlowDown(Object& object) {
    object.parameters[1] -= 1;
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
}

__forceinline bool Fade(Object& object, int amount) {
    if (object.channels.alpha < amount) {
        Retire(object);
        return true;
    }
    object.channels.alpha -= amount;
    return false;
}

__forceinline void FadeTurningGust(Object& object) {
    if (object.sequence == 1) {
        object.scale.x += 0.1f;
        object.scale.y += 0.1f;
        if (Fade(object, 5)) {
            return;
        }
    }
    if (object.sequence == 2) {
        if (object.channels.alpha >= 20) {
            object.channels.alpha -= 20;
        } else {
            Retire(object);
            return;
        }
    }
    FinishAt(object, 2);
}

__forceinline void TurningGust(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0) {
        if (object.SpawnOnHit(0, 3, 7)) {
            Retire(object);
            return;
        }
        if (!(object.sequence_time % 2)) {
            float args[3] = {object.parameters[0], 0, 2};
            object.Spawn(801, object.position.x, object.position.y,
                         object.direction, 1, args, 3);
        }
        object.CheckGraze(5);
        if (object.collision) {
            object.NextSequence();
            return;
        }
        object.parameters[0] += object.parameters[1];
        object.SetVelocity(object.parameters[0], 40);
        object.rotation.z = object.parameters[0];
        Move(object);
    }
    FadeTurningGust(object);
}

__forceinline void SlowingGust(Object& object) {
    if (object.collision == Object::kClashCanceled ||
        (object.sequence == 0 && object.SpawnOnHit(0, 3, 10))) {
        Retire(object);
        return;
    }
    if (object.sequence == 0) {
        object.CheckGraze(10);
        if (object.collision) {
            object.NextSequence();
            return;
        }
        if (Outside(object)) {
            Retire(object);
            return;
        }
        if (object.sequence_time > 40) {
            object.NextSequence();
            return;
        }
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    SlowDown(object);
    Move(object);
    AdvanceLifetime(object);
}

__forceinline void StartGroundGust(Object& object, bool split) {
    object.SetSequence(2);
    object.position.y = object.GroundHeight();
    object.parameters[0] = 0;
    object.parameters[1] = 15;
    object.rotation.z = object.parameters[0];
    float args[3];
    if (split) {
        args[0] = 0;
        args[1] = 15;
        args[2] = 2;
        object.Spawn(810, object.position.x, object.position.y, -object.direction, 1, args, 3);
    }
    args[0] = object.parameters[0];
    args[1] = 0;
    args[2] = 3;
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
}

// Return true when its timer runs out or the skill ends on landing.
// Terrain and contact transitions are immediate, before the movement step.
__forceinline bool GroundGust(Object& object) {
    if (object.collision == Object::kClashCanceled ||
        (object.sequence < 3 && object.SpawnOnHit(0, 5, 10))) {
        Retire(object);
        return false;
    }
    if (object.sequence == 0 || object.sequence == 2 ||
        object.sequence == 4 || object.sequence == 5) {
        if ((object.sequence == 0 || object.sequence == 2) &&
            object.fighter->skill_levels[0] >= 1) {
            object.CheckGraze(5);
        }
        if (object.sequence == 4) {
            object.CheckGraze(10);
        }
        if (object.sequence == 5) {
            object.CheckGraze(12);
        }
        if (object.collision) {
            object.SetSequence(3);
            return false;
        }
        if (Outside(object)) {
            Retire(object);
            return false;
        }
        if (object.frame_time > 60) {
            return true;
        }
        if (object.sequence == 2) {
            int limit = object.fighter->skill_levels[0] * 15;
            if (!object.OnGround() || object.position.y < object.GroundHeight()) {
                object.SetSequence(3);
                return false;
            }
            if (object.sequence_time >= limit) {
                return true;
            }
        }
    }
    if (object.sequence == 1) {
        object.CheckGraze(10);
        if (object.collision) {
            object.SetSequence(3);
            return false;
        }
        if (object.IsLanding()) {
            if (object.fighter->skill_levels[0] == 0) {
                return true;
            }
            if (object.fighter->skill_levels[0] == 4) {
                StartGroundGust(object, true);
                return false;
            }
            StartGroundGust(object, false);
            return false;
        }
        if (object.position.x > 1380 || object.position.x < -100 || object.position.y > 1000) {
            Retire(object);
            return false;
        }
        if (object.frame_time > 60 || object.collision) {
            object.SetSequence(2);
        }
    }
    if (object.sequence == 3) {
        object.scale.y = object.scale.x += 0.05f;
        SlowDown(object);
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    Move(object);
    FinishAt(object, 4);
    return false;
}

__forceinline void Spiral(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    if (!object.sequence) {
        if (object.SpawnOnHit(0, 0, 7)) {
            Retire(object);
            return;
        }
        if (!(object.sequence_time % 3)) {
            float args[3] = {object.parameters[0], 0, 2};
            object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        object.CheckGraze(5);
        float limit = 60;
        if (object.fighter->skill_levels[4] >= 4) {
            limit = 90;
        }
        if (object.collision || object.sequence_time >= limit ||
            (object.fighter->action >= 505 && object.fighter->action <= 509 &&
             !object.fighter->sequence && !object.fighter->frame)) {
            object.NextSequence();
            return;
        }
        object.parameters[1] -= 1;
        if (object.parameters[1] < 2) {
            object.parameters[1] = 2;
        }
        if (object.parameters[1] > 2) {
            object.parameters[0] -= 1;
        }
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.rotation.z = object.parameters[0];
        Move(object);
    }
    FadeTurningGust(object);
}

__forceinline void FollowFighter(Object& object, float height) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y + height;
}

__forceinline void FollowSkill(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.fighter->action < 520 || object.fighter->action > 524) {
        if (object.sequence <= 1) {
            object.SetSequence(2);
            return;
        }
    } else if (object.fighter->sequence > 1 && object.sequence <= 1) {
        object.SetSequence(2);
        return;
    }
    if (object.sequence < 2) {
        // Each start pose performs a separate attachment check.
        if (object.fighter->action == 520) {
            FollowFighter(object, 90);
        }
        if (object.fighter->action == 521) {
            FollowFighter(object, 90);
        }
        if (object.fighter->action == 522) {
            FollowFighter(object, 90);
        }
        if (object.fighter->action == 523) {
            FollowFighter(object, 90);
        }
    }
    AdvanceLifetime(object);
}

__forceinline void FollowRise(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.fighter->action < 525 || object.fighter->action > 529) {
        if (object.sequence < 2) {
            object.SetSequence(2);
            return;
        }
    } else if (object.sequence < 2) {
        if (object.fighter->action == 529) {
            if (object.fighter->sequence >= 16 || !object.fighter->sequence) {
                object.SetSequence(2);
                return;
            }
        } else if (object.fighter->sequence >= 3) {
            object.SetSequence(2);
            return;
        }
    }
    if (object.sequence < 2) {
        if (object.fighter->action >= 525 && object.fighter->action <= 528) {
            FollowFighter(object, 90);
        }
        if (object.fighter->action == 529) {
            object.position.x = object.fighter->position.x;
            object.position.y = object.parameters[1] + object.fighter->position.y;
        }
    }
    AdvanceLifetime(object);
}

__forceinline void RepeatingGust(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    switch (object.sequence) {
    case 0:
    case 3:
        if (object.SpawnOnHit(0, 4, 3)) {
            Retire(object);
            return;
        }
        if (!(object.sequence_time % 2)) {
            float args[3] = {object.parameters[0], 0, 2};
            object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        object.CheckGraze(10);
        object.CheckCancel(3);
        if (object.collision) {
            if (!object.sequence && object.fighter->skill_levels[9] >= 4) {
                object.collision_limit = 2;
                object.SetSequence(3);
                object.parameters[1] *= 0.5f;
                return;
            }
            if (object.collision_limit > 0 && ++object.action_data[0] >= 3) {
                object.action_data[0] = 0;
                object.collision = Object::kNoContact;
            }
        }
        if (object.sequence_time >= 10) {
            object.collision_limit = 0;
        }
        if (object.collision_limit == 0) {
            object.parameters[1] *= 0.85f;
            if (object.channels.alpha < 10) {
                Retire(object);
                return;
            }
            object.channels.alpha -= 10;
        }
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
        break;
    case 1:
        object.scale.y = object.scale.x += 0.1f;
        object.rotation.z += 10;
        if (object.channels.alpha < 15) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 15;
        break;
    case 2:
        object.rotation.z += object.action_values[0];
        object.action_values[0] *= 0.95f;
        object.scale.y = object.scale.x += 0.1f;
        if (object.channels.alpha < 20) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 20;
        break;
    }
    FinishAt(object, 2);
}

__forceinline bool FadeToZero(Object& object, int amount) {
    if (object.channels.alpha <= amount) {
        Retire(object);
        return true;
    }
    object.channels.alpha -= amount;
    return false;
}

__forceinline bool FollowWind(Object& object, short action, short source, float growth) {
    if (!object.sequence) {
        object.rotation.z += 10;
        object.position.x = object.fighter->position.x;
        object.position.y = object.fighter->position.y;
        if (!(object.sequence_time % 5)) {
            float args[3] = {0, 0, (RandomU32() % 2) + 2.0f};
            object.Spawn(action, object.position.x, object.position.y, object.direction,
                         1, args, 3);
        }
        if (object.fighter->action != source || object.fighter->sequence > 1) {
            object.NextSequence();
        }
    }
    if (object.sequence == 1) {
        object.rotation.z += 10;
        object.scale.y = object.scale.x += growth;
        if (FadeToZero(object, 15)) {
            return false;
        }
    }
    if (object.sequence == 2 || object.sequence == 3) {
        object.rotation.z += 30;
        object.scale.x += object.action_values[0];
        object.action_values[0] -= 0.05f;
        if (object.action_values[0] < 0.01f) {
            object.action_values[0] = 0.01f;
        }
        object.scale.y = object.scale.x;
        if (FadeToZero(object, 15)) {
            return false;
        }
    }
    return true;
}

__forceinline void SlowWind(Object& object) {
    object.scale.y = object.scale.x += 0.05f;
    object.parameters[1] -= 3;
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    Move(object);
}

__forceinline void ExpandingWind(Object& object) {
    if (object.collision == Object::kClashCanceled ||
        ((object.sequence == 0 || object.sequence == 4) && object.SpawnOnHit(0, 5, 10))) {
        Retire(object);
        return;
    }
    if (!FollowWind(object, 820, 540, 0.2f)) {
        return;
    }
    if (object.sequence == 4 || object.sequence == 6) {
        object.CheckGraze(20);
        int limit = 0;
        if (object.fighter->skill_levels[2] >= 1) {
            limit = 15;
        }
        if (object.fighter->skill_levels[2] >= 2) {
            limit = 18;
        }
        if (object.fighter->skill_levels[2] >= 3) {
            limit = 20;
        }
        if (object.fighter->skill_levels[2] >= 4) {
            limit = 30;
        }
        if (object.sequence_time > limit || object.collision ||
            object.position.y <= object.GroundHeight()) {
            object.SetSequence(5);
            return;
        }
        if (object.position.x > 1380 || object.position.x < -100 || object.position.y > 1000) {
            Retire(object);
            return;
        }
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
    }
    if (object.sequence == 5) {
        SlowWind(object);
    }
    FinishAt(object, 6);
}

__forceinline void RollingWind(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0 || object.sequence == 7) {
        object.action_data[0] += 6;
        if (object.action_data[0] >= 90) {
            object.action_data[0] = 90;
        }
        object.action_values[0] += 0.05f;
        object.scale.y = object.scale.x = Sin(object.action_data[0]) + 1 + object.action_values[0];
    }
    if (object.sequence == 1) {
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.parameters[1] -= 0.5f;
        if (object.parameters[1] < 0.5f) {
            object.parameters[1] = 0.5f;
        }
        object.position.x += object.direction * object.speed.x;
        object.position.y += object.speed.y * 0.25f;
        object.rotation.z += object.action_values[1];
        object.scale.y = object.scale.x += 0.02f;
        if (object.sequence_time >= 0 && FadeToZero(object, 5)) {
            return;
        }
    }
    if (object.sequence == 2) {
        if (object.fighter->action != 545 || object.fighter->sequence == 2) {
            Retire(object);
            return;
        }
        object.position.x = object.fighter->position.x + object.direction * 20;
        object.position.y = object.fighter->position.y;
    }
    if (object.sequence == 3) {
        object.speed.x -= 0.5f;
        if (object.speed.x < 10) {
            object.speed.x = 10;
        }
        if (object.collision == Object::kClashCanceled || object.position.x > 1480 ||
            object.position.x < -200 || object.SpawnOnHit(0, 2, 5)) {
            Retire(object);
            return;
        }
        object.CheckGraze(20);
        if (object.collision || object.sequence_time >= 90 || !object.OnGround() ||
            object.position.y < object.GroundHeight()) {
            object.collision_limit = 0;
            object.NextSequence();
            return;
        }
        Move(object);
    }
    if (object.sequence == 4) {
        Move(object);
    }
    if (object.sequence == 5) {
        object.scale.y = object.scale.x += 0.2f;
        object.rotation.z += 15;
        if (FadeToZero(object, 20)) {
            return;
        }
    }
    if (object.sequence == 6) {
        object.scale.y = object.scale.x += 0.15f;
        object.rotation.z += 25;
        if (FadeToZero(object, 10)) {
            return;
        }
    }
    AdvanceLifetime(object);
    if (!object.sequence_time && !object.frame_time && !object.frame && object.sequence == 1) {
        Retire(object);
    }
    if (!object.sequence_time && !object.frame_time && !object.frame && object.sequence == 5) {
        Retire(object);
    }
}

__forceinline void DriftingWind(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    switch (object.sequence) {
    case 0:
        if (object.SpawnOnHit(0, 4, 3)) {
            Retire(object);
            return;
        }
        if (!(object.sequence_time % 2)) {
            float args[3] = {object.parameters[0], 0, 2};
            object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        object.CheckGraze(0);
        if (!object.collision_limit) {
            object.parameters[1] *= 0.85f;
            if (object.channels.alpha < 10) {
                Retire(object);
                return;
            }
            object.channels.alpha -= 10;
        }
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
        if (object.position.x > 1480 || object.position.x < -200 ||
            object.position.y > 1480 || object.position.y < -400) {
            Retire(object);
            return;
        }
        break;
    case 1:
        object.scale.y = object.scale.x += 0.1f;
        object.rotation.z += 10;
        if (object.channels.alpha < 15) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 15;
        break;
    case 2:
        object.rotation.z += object.action_values[0];
        object.action_values[0] *= 0.95f;
        object.scale.y = object.scale.x += 0.1f;
        if (object.channels.alpha < 20) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 20;
        break;
    }
    FinishAt(object, 2);
}

__forceinline void ApproachTarget(Object& object, bool land_on_impact) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    switch (object.sequence) {
    case 0:
        object.speed.x = (object.parameters[0] - object.position.x) / 1280 * 40 * object.direction;
        object.speed.y = (object.parameters[1] - object.position.y) / 1280 * 40;
        if (object.hp < 0) {
            object.SetSequence(2);
            object.speed.y = object.speed.x = 0;
            return;
        }
        if (object.sequence_time >= 120) {
            object.NextSequence();
            object.speed.x = 30;
            object.speed.y = -30;
            return;
        }
        break;
    case 1:
        if (object.hp < 0 ||
            (land_on_impact ? object.position.y <= object.GroundHeight()
                            : object.sequence_time >= 15) ||
            object.collision_limit <= 0) {
            object.SetSequence(2);
            object.speed.x *= 0.1f;
            object.speed.y *= 0.1f;
            return;
        }
        break;
    case 2:
        object.speed.y += 0.5f;
        object.speed.x += 0.25f;
        if (object.position.x > 1380 || object.position.x < -100 ||
            object.position.y > 1000 || object.position.y < -200) {
            Retire(object);
            return;
        }
        break;
    }
    Move(object);
    AdvanceLifetime(object);
}

__forceinline bool FollowWindActor(Object& object, bool spell) {
    if (!object.collision_limit ||
        (object.fighter->position.y <= object.GroundHeight() && object.parameters[0] == 1) ||
        (object.fighter->position.y > object.GroundHeight() && object.parameters[0] == 0)) {
        Retire(object);
        return false;
    }
    FollowFighter(object, 100);
    float args[3] = {RandomRange(100) - 50.0f, RandomRange(100) - 50.0f, 1};
    if (!(object.sequence_time % (spell ? 15 : 20))) {
        object.Spawn(861, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (!spell && object.CheckGraze(5)) {
        Retire(object);
        return false;
    }
    if (object.collision && ++object.action_data[0] >= 6) {
        object.action_data[0] = 0;
        object.collision = Object::kNoContact;
    }
    return true;
}

__forceinline void FinishWindAura(Object& object) {
    if (object.sequence == 1) {
        FollowFighter(object, 100);
        object.channels.alpha -= 10;
        object.scale.y = object.scale.x += object.action_values[0];
        object.rotation.z += 20;
        object.action_values[0] -= 0.03f;
        if (object.action_values[0] < 0.01f) {
            object.action_values[0] = 0.01f;
        }
    }
    AdvanceLifetime(object);
}

__forceinline void SpellWindAura(Object& object) {
    if (object.sequence == 0) {
        if (object.fighter->action >= 50 && object.fighter->action <= 149) {
            Retire(object);
            return;
        }
        if (!FollowWindActor(object, true)) {
            return;
        }
    }
    FinishWindAura(object);
}

__forceinline void DriftFeather(Object& object, float speed_factor, float growth) {
    object.parameters[1] *= speed_factor;
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    object.speed.y *= 0.15f;
    object.scale.y = object.scale.x += growth;
}

__forceinline void FeatherFall(Object& object) {
    switch (object.sequence) {
    case 0:
        object.scale.y = object.scale.x += 0.2f;
        break;
    case 1:
        if (object.SpawnOnHit(0, 0, 5)) {
            Retire(object);
            return;
        }
        if (object.position.y >= 720) {
            Retire(object);
            ++object.fighter->stored_feathers;
            if (object.fighter->stored_feathers >= 20) {
                object.fighter->stored_feathers = 20;
            }
        }
        break;
    case 2:
        DriftFeather(object, 0.95f, 0.02f);
        if (object.channels.alpha >= 12) {
            object.channels.alpha -= 12;
        } else {
            Retire(object);
            return;
        }
        break;
    case 3:
        if (!object.action_data[0]) {
            object.speed.y -= 0.75f;
            if (object.SpawnOnHit(0, 0, 5)) {
                Retire(object);
                return;
            }
            if (object.collision_limit <= 0 || object.position.y <= object.GroundHeight()) {
                object.action_data[0] = 1;
                object.speed.y = RandomRange(4) + 5.0f;
                object.speed.x = RandomRange(7) - 3.0f;
                object.collision_limit = 0;
                object.rotation.z = static_cast<float>(RandomRange(360));
                if (object.position.y <= object.GroundHeight()) {
                    for (int i = 0; i < 2; ++i) {
                        float args[3] = {static_cast<float>(RandomRange(360)),
                                         RandomRange(20) * 0.1f + 3, 4};
                        char layer = 1 - 2 * (Sin(-args[0]) > 0);
                        object.Spawn(827, object.position.x, object.position.y,
                                     object.direction, layer, args, 3);
                    }
                }
            }
        } else {
            object.speed.y -= 0.5f;
            if (object.channels.alpha < 10) {
                Retire(object);
                return;
            }
            object.channels.alpha -= 10;
        }
        break;
    case 4:
        DriftFeather(object, 0.995f, 0.005f);
        if (object.channels.alpha >= 12) {
            object.channels.alpha -= 12;
            break;
        }
        Retire(object);
        return;
    case 5:
        if (object.fighter->IsHit()) {
            Retire(object);
            object.fighter->stored_feathers = 0;
            return;
        }
        if (!(object.sequence_time % 3)) {
            if (object.fighter->stored_feathers > 0) {
                float args[3] = {0, 0, 3};
                if (!(object.action_data[0] % 6)) {
                    object.Spawn(827, object.position.x, RandomRange(25) + 700.0f,
                                 object.direction, 1, args, 3);
                } else {
                    object.Spawn(827, object.position.x + 100 - RandomRange(200),
                                 RandomRange(25) + 700.0f, object.direction, 1, args, 3);
                }
                --object.fighter->stored_feathers;
                ++object.action_data[0];
            } else {
                Retire(object);
                return;
            }
        }
        break;
    }
    Move(object);
    FinishAt(object, 1);
}

__forceinline void ScatterWind(Object& object, bool wide) {
    if (object.sequence_time % 10 == 0) {
        if (wide) {
            object.CreateEffect(129, object.position.x - object.direction * 100,
                                object.position.y, object.direction, 1);
        } else {
            object.CreateEffect(129, object.position.x, object.position.y, object.direction, 1);
        }
    }
    if (object.sequence_time % 10 == 5) {
        if (wide) {
            object.CreateEffect(129, object.position.x + object.direction * 100,
                                object.position.y, -object.direction, 1);
        } else {
            object.CreateEffect(129, object.position.x, object.position.y, -object.direction, 1);
        }
    }
}

__forceinline void ClearHit(Object& object) {
    object.collision_limit = 1;
    object.collision = Object::kNoContact;
}

__forceinline void SweepingWind(Object& object) {
    if (object.sequence < 2) {
        object.speed.x -= 0.4f;
        if (object.speed.x < 1) {
            object.speed.x = 1;
        }
        ScatterWind(object, false);
    } else {
        object.speed.x -= 0.2f;
        if (object.speed.x < 0) {
            object.speed.x = 0;
        }
    }
    object.position.x += object.direction * object.speed.x;
    if (object.sequence == 1) {
        object.CheckGraze(0);
        if (object.collision && ++object.action_data[0] >= 6) {
            ClearHit(object);
            object.action_data[0] = 0;
        }
        if (object.sequence_time > 90) {
            object.NextSequence();
            return;
        }
    }
    if (object.Advance()) {
        Retire(object);
    }
}

__forceinline void WindShield(Object& object) {
    if (object.sequence < 2) {
        object.position.x = object.fighter->position.x;
        object.position.y = object.fighter->position.y;
        ScatterWind(object, true);
    }
    if (object.sequence == 1) {
        object.CheckGraze(0);
        if (object.sequence_time % 5 == 0) {
            ClearHit(object);
        }
        if (object.fighter->action != 601 || object.fighter->sequence > 1) {
            object.NextSequence();
            return;
        }
    }
    if (object.Advance()) {
        Retire(object);
    }
}

// Send a streak across the stage from the windward edge.
__forceinline void SpawnStreak(Object& object, int arc, float speed, float sequence) {
    float args[3] = {arc - static_cast<float>(RandomRange(arc * 2)), RandomRange(10) + speed,
                     sequence};
    if (object.direction == 1) {
        object.Spawn(852, -100, static_cast<float>(RandomRange(640)), 1, 1, args, 3);
    } else {
        object.Spawn(852, 1380, static_cast<float>(RandomRange(640)), object.direction,
                     1, args, 3);
    }
}

__forceinline void SpawnWindWall(Object& object) {
    float args[3] = {0, 0, 1};
    // The source subtracts in unsigned arithmetic, then converts to float.
    if (object.direction == 1) {
        object.Spawn(852, -400.0f - RandomRange(128),
                     static_cast<float>(RandomRange(640) - 180), 1, 1, args, 3);
    } else {
        object.Spawn(852, 1680.0f + RandomRange(128),
                     static_cast<float>(RandomRange(640) - 180), object.direction, 1, args, 3);
    }
}

__forceinline bool ApplyWind(Object& object) {
    if (object.fighter->crosswind_time >= 14) {
        object.action_values[1] += 0.5f;
        if (object.action_values[1] > 7) {
            object.action_values[1] = 7;
        }
    } else {
        object.action_values[1] -= 0.5f;
        if (object.action_values[1] < 0) {
            object.action_values[1] = 0;
        }
    }
    if (object.fighter->crosswind_time <= 0 || object.opponent->hp <= 0 ||
        object.fighter->hp <= 0) {
        Retire(object);
        return false;
    }
    if (object.direction == -1) {
        object.fighter->recoil_x = -object.action_values[1] * object.fighter->opponent->direction;
    } else {
        object.fighter->recoil_x = object.action_values[1] * object.fighter->opponent->direction;
    }
    return true;
}

__forceinline void Crosswind(Object& object) {
    if (!object.sequence) {
        if (object.sequence_time % 9 == 0) {
            SpawnStreak(object, 20, 50, 2);
        }
        if (object.sequence_time % 25 == 0) {
            SpawnStreak(object, 15, 35, 3);
        }
        if (object.sequence_time % 15 == 0) {
            SpawnWindWall(object);
        }
        if (!ApplyWind(object)) {
            return;
        }
    }
    if (object.sequence == 1) {
        object.SetVelocity(-10, 100);
        object.rotation.z = -10;
        if ((object.direction == 1 && object.position.x > 1880) ||
            (object.direction == -1 && object.position.x < -600)) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 2) {
        object.rotation.z = static_cast<double>(object.action_values[0]) + object.rotation.z;
        if (object.sequence_time == 120) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 3) {
        object.rotation.z = static_cast<double>(object.action_values[0]) + object.rotation.z;
        if (object.sequence_time == 120) {
            Retire(object);
            return;
        }
    }
    Move(object);
    AdvanceLifetime(object);
}

__forceinline void SpawnVortex(Object& object, float angle, float speed, float sequence, float y) {
    float args[3] = {angle, speed, sequence};
    object.Spawn(853, object.position.x, y, object.direction, 1, args, 3);
}

__forceinline bool FallingVortex(Object& object, bool can_cancel) {
    if (can_cancel) {
        object.CheckGraze(20);
        object.CheckCancel(3);
    } else {
        object.CheckGraze(5);
    }
    if (object.collision || object.position.y <= object.GroundHeight()) {
        object.SetSequence(can_cancel ? 5 : 7);
        return false;
    }
    if (object.position.x > 1380 || object.position.x < -100 || object.position.y > 1000 ||
        (!can_cancel && object.position.y <= object.GroundHeight())) {
        Retire(object);
        return false;
    }
    Move(object);
    return true;
}

__forceinline void GroundVortex(Object& object) {
    if (object.sequence_time % 26 == 0) {
        SpawnVortex(object, 0, RandomRange(25) * 0.02f + 0.2f, 13, object.position.y);
    }
    if (object.sequence_time % 10 == 0) {
        float args[3] = {RandomRange(50) - 25.0f, RandomRange(25) * 0.01f + 0.1f, 14};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.CheckGraze(0);
    if (object.collision && ++object.action_data[0] >= 6) {
        object.action_data[0] = 0;
        object.collision = Object::kNoContact;
        object.collision_limit = 1;
    }
}

__forceinline void ExpandVortexRing(float* params, Vec2& scale) {
    scale.y = scale.x += params[1];
    params[1] *= 0.92f;
}

__forceinline void Vortex(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    if (!FollowWind(object, 853, 603, 0.3f)) {
        return;
    }
    if (object.sequence == 4 && !FallingVortex(object, true)) {
        return;
    }
    if (object.sequence == 5) {
        SlowWind(object);
    }
    if (object.sequence == 6 && !FallingVortex(object, false)) {
        return;
    }
    if (object.sequence == 7) {
        SlowWind(object);
    }
    if (object.sequence == 8) {
        object.scale.x += 0.2f;
        object.scale.y += 0.1f;
    }
    if (object.sequence == 9) {
        object.scale.y = object.scale.x += 0.05f;
        if (object.sequence_time == 2) {
            if (object.position.y >= 75) {
                float angle = RandomRange(20) - 10.0f;
                SpawnVortex(object, angle, 75, 9, object.position.y - 75);
            } else {
                SpawnVortex(object, 0, 0, 12, 0);
            }
        }
        object.CheckGraze(0);
        if (object.sequence_time >= 10) {
            object.NextSequence();
            return;
        }
    }
    if (object.sequence == 10) {
        object.scale.y = object.scale.x += 0.05f;
    }
    if (object.sequence == 12) {
        GroundVortex(object);
        if (object.sequence_time >= 70) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 13 || object.sequence == 14) {
        ExpandVortexRing(object.parameters, object.scale);
    }
    AdvanceLifetime(object);
    if (Entered(object, 6) || Entered(object, 7) || Entered(object, 8) || Entered(object, 9) ||
        Entered(object, 11) || Entered(object, 12) || Entered(object, 13) || Entered(object, 14)) {
        Retire(object);
    }
}

__forceinline void WindRush(Object& object) {
    if (object.sequence == 1) {
        if (object.sequence_time % 5 == 0) {
            object.CreateEffect(127, object.position.x, 0, object.direction, -1);
        }
        object.CheckGraze(0);
        if (object.collision) {
            ++object.action_data[0];
            object.speed.x = 0;
            if (object.action_data[0] > 3) {
                object.speed.x = 30;
                object.collision = Object::kNoContact;
                object.action_data[0] = 0;
            }
        }
        if (object.collision_limit <= 0) {
            object.NextSequence();
            return;
        }
    }
    if (object.sequence == 2) {
        object.collision_limit = 0;
        object.scale.y *= 0.9f;
        object.scale.x += 0.2f;
    }
    if (object.position.x < -300 || object.position.x >= 1680) {
        Retire(object);
        return;
    }
    object.position.x += object.direction * object.speed.x;
    AdvanceLifetime(object);
}

__forceinline void SpawnFeather(Object& object, unsigned int chance) {
    if (RandomRange(100) <= chance) {
        float args[3] = {static_cast<float>(RandomRange(360)), static_cast<float>(RandomRange(6)),
                         RandomRange(2) + 1.0f};
        object.Spawn(857, object.position.x + 100.0f - RandomRange(200),
                     object.position.y + RandomRange(100), object.direction, 1, args, 3);
    }
}

__forceinline void WindTrail(Object& object) {
    switch (object.sequence) {
    case 0:
        object.speed.x = 60;
        object.speed.y = 16;
        Move(object);
        if (object.position.x > 1380 || object.position.x < -100) {
            Retire(object);
            return;
        }
        break;
    case 1:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.rotation.z = object.parameters[0];
        Move(object);
        if (object.position.x > 3480 || object.position.x < -2200) {
            Retire(object);
            return;
        }
        if (object.position.x > 0 && object.position.x < 1280) {
            object.TurnTowardOpponent(0, 1, 100);
            SpawnFeather(object, 80);
        }
        break;
    case 2: case 3:
        object.scale.x += 0.075f;
        object.scale.y *= 0.97f;
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
        if (object.position.x > 2080 || object.position.x < -800) {
            if (Fade(object, 10)) {
                return;
            }
            object.channels.green -= 10;
            object.channels.blue -= 10;
        }
        break;
    case 4:
        if (object.sequence_time >= 5) {
            Retire(object);
            return;
        }
        break;
    case 5:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.parameters[1] *= 0.9f;
        object.scale.x -= 0.005f;
        if (Fade(object, 5)) {
            return;
        }
        Move(object);
        break;
    case 6:
        object.scale.x += 0.2f;
        object.scale.y += 0.3f;
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void FeatherTrail(Object& object) {
    switch (object.sequence) {
    case 0:
        object.position.x = object.fighter->position.x;
        object.position.y = object.fighter->position.y;
        if (object.fighter->speed_boost_time <= 0) {
            Retire(object);
            return;
        }
        SpawnFeather(object, 10);
        break;
    case 1: case 2:
        object.rotation.z += object.action_values[0];
        if (object.action_data[0] == 0) {
            if (object.channels.alpha <= 235) {
                object.channels.alpha += 20;
            } else {
                object.channels.alpha = 255;
                object.action_data[0] = 1;
            }
        } else if (Fade(object, 5)) {
            return;
        }
        object.speed.y -= 0.1f;
        object.speed.x *= 0.99f;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
}

__forceinline void SpellAura(Object& object) {
    if (object.fighter->action != 612 && object.fighter->action != 662) {
        if (object.sequence <= 1) {
            object.SetSequence(2);
            return;
        }
    } else if (object.fighter->sequence > 1 && object.sequence <= 1) {
        object.SetSequence(2);
        return;
    }
    if (object.sequence < 2) {
        if (object.fighter->action == 612) {
            FollowFighter(object, 90);
        }
        if (object.fighter->action == 662) {
            FollowFighter(object, 90);
        }
    }
    FinishAt(object, 3);
}

__forceinline void SpawnFan(Object& object, float start, float count, float* args) {
    for (float i = 0; i < count; ++i) {
        args[0] = i * 20 + start;
        args[1] = 6;
        args[2] = 3;
        object.Spawn(900, object.position.x, object.position.y + 100, object.direction, 1, args, 3);
    }
}

__forceinline void CrossStage(Object& object) {
    if (!object.fighter->hit_stop) {
        object.position.x += object.direction * object.parameters[1];
    }
    object.fighter->position.x = object.position.x;
    object.fighter->position.y = object.position.y;
    if (object.position.x > 0 && object.position.x < 1280 && object.fighter->sequence == 2) {
        object.fighter->SetSequence(1);
    }
    if (((object.position.x >= 1280 && object.direction == 1) ||
         (object.position.x <= 0 && object.direction == -1)) &&
        !object.action_data[0]) {
        float args[3];
        switch (g_Difficulty) {
        case 3: SpawnFan(object, 120, 6, args); break;
        case 2: SpawnFan(object, 140, 5, args); break;
        case 1: SpawnFan(object, 150, 4, args); break;
        case 0: SpawnFan(object, 170, 2, args); break;
        }
        if (object.fighter->sequence == 1) {
            object.fighter->NextSequence();
        }
        object.action_data[0] = 1;
    }
}

__forceinline bool FinishCrossing(Object& object) {
    if (!(object.position.x >= 2000 || object.position.x <= -720)) {
        return false;
    }
    if (object.fighter->action_data[0] == 0) {
        object.fighter->action_data[0] = 1;
        if (g_Difficulty == 0 || g_Difficulty == 1) {
            object.fighter->action_data[0] = 3;
        }
    }
    if (object.fighter->action_data[0] == 2) {
        object.fighter->action_data[0] = 3;
    }
    Retire(object);
    return true;
}

__forceinline void StoryDash(Object& object) {
    switch (object.sequence) {
    case 0:
        if (object.fighter->action != 710 ||
            (object.fighter->sequence != 1 && object.fighter->sequence != 2)) {
            Retire(object);
            return;
        }
        CrossStage(object);
        if (FinishCrossing(object)) {
            return;
        }
        break;
    case 1: case 2:
        if (!object.linked_parent) {
            Retire(object);
            return;
        }
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y + 100;
        break;
    case 3:
        object.CheckCancel(2);
        object.CheckGraze(5);
        if (object.collision || object.fighter->hp <= 0) {
            object.NextSequence();
            return;
        }
        if (Outside(object)) {
            Retire(object);
            return;
        }
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
        break;
    case 4:
        object.scale.y = object.scale.x += 0.05f;
        SlowDown(object);
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
        break;
    case 5:
        object.fighter->position.x = object.position.x;
        object.fighter->position.y = object.position.y;
        object.position.x += object.direction * object.speed.x;
        object.position.y -= object.speed.y;
        object.speed.x -= 0.75f;
        if (object.speed.x < 10) {
            object.speed.x = 10;
        }
        if (object.sequence_time >= 20) {
            object.fighter->action_data[0] = 1;
            Retire(object);
            return;
        }
        break;
    }
    FinishAt(object, 5);
}

__forceinline bool StoryGust(Object& object, bool curved) {
    if (object.sequence_time % 10 == 0) {
        float args[3] = {object.parameters[0], 0, 1};
        object.Spawn(901, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (curved) {
        object.parameters[0] = object.action_values[0] + object.action_values[1] - 90;
        object.action_values[1] -= 2;
        if (object.action_values[1] < 0) {
            object.action_values[1] = 0;
        }
    }
    object.CheckGraze(curved ? 5 : 20);
    object.CheckCancel(5);
    if (object.collision || object.fighter->hp <= 0) {
        object.NextSequence();
        return false;
    }
    object.parameters[1] -= 0.5f;
    if (object.parameters[1] < 5) {
        object.parameters[1] = 5;
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    object.rotation.z = object.parameters[0];
    Move(object);
    if ((!curved || (object.action_values[1] == 0 && ++object.action_data[0] >= 300)) &&
        Outside(object)) {
        Retire(object);
        return false;
    }
    return true;
}

__forceinline void StoryGustAndTrail(Object& object) {
    if (object.collision == Object::kClashCanceled) {
        Retire(object);
        return;
    }
    switch (object.sequence) {
    case 0:
        if (!StoryGust(object, true)) {
            return;
        }
        break;
    case 1:
        if (Fade(object, 20)) {
            return;
        }
        break;
    case 2:
        object.scale.x += 0.1f;
        object.scale.y += 0.1f;
        if (Fade(object, 5)) {
            return;
        }
        break;
    case 3:
        if (!StoryGust(object, false)) {
            return;
        }
        break;
    }
    FinishAt(object, 3);
}

__forceinline void SpawnRollingWind(Object& object) {
    object.action_values[0] -= 16;
    if (object.action_values[0] <= -180) {
        object.action_values[0] += 360;
    }
    float args[3] = {object.action_values[0], 15, 1};
    if (args[0] >= 0 && args[0] <= 180) {
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    } else {
        object.Spawn(821, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline void EndStoryWind(Object& object, int duration) {
    if (object.sequence_time > duration || object.fighter->hp <= 0) {
        object.collision_limit = 0;
        object.NextSequence();
    }
}

__forceinline void StoryWind(Object& object) {
    if (object.sequence < 2) {
        object.speed.x -= 0.4f;
        if (object.speed.x < 3) {
            object.speed.x = 3;
        }
        if (object.direction == 1 && object.position.x >= 1240) {
            object.direction = -1;
        }
        if (object.direction == -1 && object.position.x <= 40) {
            object.direction = 1;
        }
        if (object.sequence_time % 3 == 0) {
            SpawnRollingWind(object);
        }
    } else {
        object.speed.x -= 0.2f;
        if (object.speed.x < 0) {
            object.speed.x = 0;
        }
    }
    if (object.sequence == 1) {
        object.CheckGraze(0);
        if (object.collision && ++object.action_data[0] >= 6) {
            ClearHit(object);
            object.action_data[0] = 0;
        }
        switch (g_Difficulty) {
        case 3: EndStoryWind(object, 600); break;
        case 2: EndStoryWind(object, 500); break;
        case 1: EndStoryWind(object, 320); break;
        case 0: EndStoryWind(object, 180); break;
        }
    }
    object.position.x += object.direction * object.speed.x;
    AdvanceLifetime(object);
}

__forceinline bool StoryStreak(Object& object, float growth, float shrink) {
    if (object.fighter->hp <= 0) {
        Retire(object);
        return false;
    }
    object.CheckGraze(0);
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    Move(object);
    if (growth == 0) {
        if (object.sequence_time >= 180) {
            Retire(object);
            return false;
        }
    } else {
        object.scale.x += growth;
        object.scale.y *= shrink;
        if (!object.action_data[0]) {
            if (object.sequence_time >= 180) {
                object.action_data[0] = 1;
            }
        } else {
            object.scale.y *= 0.95f;
            if (object.channels.alpha >= 20) {
                object.channels.alpha -= 20;
                object.channels.green -= 20;
                object.channels.blue -= 20;
            } else {
                Retire(object);
                return false;
            }
        }
    }
    return true;
}

__forceinline bool StoryAura(Object& object, bool clockwise) {
    if (object.fighter->action != 740 ||
        (object.fighter->sequence != 1 && object.fighter->sequence != 2)) {
        Retire(object);
        return false;
    }
    FollowFighter(object, 100);
    if (clockwise) {
        object.rotation.z += 1;
    } else {
        object.rotation.z -= 1;
    }
    if (object.channels.alpha <= 245) {
        object.channels.alpha += 10;
    } else {
        object.channels.alpha = 255;
    }
    return true;
}

__forceinline bool FadingStreak(Object& object) {
    object.scale.y = object.scale.x *= 0.92f;
    if (object.channels.alpha < 20 || object.sequence_time < 5) {
        return false;
    }
    object.channels.alpha -= 20;
    object.channels.green -= 20;
    object.channels.blue -= 20;
    return true;
}

__forceinline void StoryStorm(Object& object) {
    switch (object.sequence) {
    case 0:
        object.position.x += object.direction * 40;
        object.position.y += 8;
        if (object.position.x > 1380 || object.position.x < -100) {
            Retire(object);
            return;
        }
        break;
    case 1:
        if (!StoryStreak(object, 0, 0)) {
            return;
        }
        break;
    case 2:
        if (!StoryStreak(object, 0.025f, 0.95f)) {
            return;
        }
        break;
    case 3:
        if (!StoryStreak(object, 0.05f, 0.98f)) {
            return;
        }
        break;
    case 4:
        if (!StoryAura(object, true)) {
            return;
        }
        break;
    case 5:
        if (!StoryAura(object, false)) {
            return;
        }
        break;
    case 6:
        if (!StoryStreak(object, 0, 0)) {
            return;
        }
        break;
    case 7:
        if (object.collision) {
            object.NextSequence();
            return;
        }
        object.speed.y -= 0.2f;
        if (object.speed.y < object.action_values[0]) {
            object.speed.y = object.action_values[0];
        }
        Move(object);
        if (Outside(object)) {
            Retire(object);
            return;
        }
        break;
    case 8:
        if (!FadingStreak(object)) {
            Retire(object);
            return;
        }
        break;
    case 9:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        Move(object);
        if (object.sequence_time % 3 == 0) {
            float args[3] = {-70.0f - RandomRange(40), RandomRange(60) * 0.1f + 4, 7};
            object.Spawn(903, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        if (Outside(object) || object.sequence_time >= 60) {
            Retire(object);
            return;
        }
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void GuardWind(Object& object) {
    object.rotation.z += 15;
    if (object.sequence == 0) {
        if (object.fighter->action > 153 && object.fighter->action < 158) {
            object.position.x = object.fighter->position.x + object.direction * 57;
            object.position.y = object.fighter->position.y + 60;
        }
        if (object.fighter->action > 149 && object.fighter->action < 154) {
            object.position.x = object.fighter->position.x + object.direction * 57;
            object.position.y = object.fighter->position.y + 94;
        }
        if (object.fighter->action == 158) {
            object.position.x = object.fighter->position.x + object.direction * 57;
            object.position.y = object.fighter->position.y + 100;
        }
        if (object.fighter->action < 150 || object.fighter->action > 158) {
            object.NextSequence();
            object.fighter->guard_effect_active = 0;
        }
    }
    if (object.sequence == 1 && Fade(object, 10)) {
        return;
    }
    AdvanceLifetime(object);
}

__forceinline void DashTrail(Object& object) {
    if (!object.sequence && (object.position.x > 1480 || object.position.x < -200)) {
        Retire(object);
        return;
    }
    Move(object);
    AdvanceLifetime(object);
}

} // namespace

void AyaObject::Update() {
    switch (action) {
    case 800: {
        if (collision == Object::kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 0, 5)) {
                Retire(*this);
                return;
            }
            CheckCancel(1);
            if (collision || sequence_time >= 60) {
                NextSequence();
                break;
            }
            if (position.x > 1380 || position.x < -100 ||
                position.y > 1000 || position.y < -160) {
                Retire(*this);
                break;
            }
        }
        if (sequence == 1) {
            scale.y = scale.x += 0.05f;
            SlowDown(*this);
        }
        SetVelocity(parameters[0], parameters[1]);
        Move(*this);
        AdvanceLifetime(*this);
        break;
    }
    case 801: TurningGust(*this); break;
    case 804: SlowingGust(*this); break;
    case 807: {
        if (collision == Object::kClashCanceled ||
            (sequence == 0 && SpawnOnHit(0, 0, 10))) {
            Retire(*this);
            return;
        }
        if (sequence == 0) {
            CheckGraze(5);
            if (collision) {
                SetSequence(2);
                return;
            }
            if (!(sequence_time % 5)) {
                float args[3] = {0, 0, 1};
                fighter->Spawn(807, position.x, position.y,
                                      direction, 1, args, 3);
            }
        }
        if (sequence == 1) {
            if (channels.alpha <= 15) {
                Retire(*this);
                return;
            }
            channels.alpha -= 15;
            rotation.z += 10;
            scale.x += 0.05f;
            scale.y += 0.05f;
        }
        if (sequence == 0) {
            speed.x -= 0.6f;
            rotation.z += 40;
        }
        if (sequence == 2) {
            speed.x *= 0.9f;
        }
        Move(*this);
        FinishAt(*this, 2);
        return;
    }
    case 810:
        if (GroundGust(*this)) {
            SetSequence(3);
        }
        break;
    case 811: Spiral(*this); break;
    case 812: {
        if (collision == Object::kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0: {
            if (SpawnOnHit(0, 1, 2)) {
                NextSequence();
                return;
            }
            if (sequence_time == 4 && collision != Object::kClashLost &&
                collision != Object::kClashWon && parameters[3] > 0) {
                float args[4] = {RandomRange(20) - 100.0f, RandomRange(20) + 75.0f, 0,
                                 parameters[3] - 1};
                Spawn(812, position.x + args[1] * Cos(-args[0]) * direction,
                             position.y + args[1] * Sin(-args[0]), direction, 1, args, 4);
            }
            CheckGraze(3);
            int duration = 25;
            if (fighter->skill_levels[8] >= 3) {
                duration = 30;
            }
            if (fighter->skill_levels[8] >= 4) {
                duration = 35;
            }
            if (sequence_time >= duration) {
                NextSequence();
                return;
            }
            position.x += direction * 3;
            break;
        }
        case 2:
            parameters[1] *= 0.97f;
            SetVelocity(parameters[0], parameters[1]);
            speed.y *= 0.15f;
            if (channels.alpha < 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            break;
        }
        Move(*this);
        FinishAt(*this, 2);
        return;
    }
    case 815: FollowSkill(*this); break;
    case 816: FollowRise(*this); break;
    case 817: RepeatingGust(*this); break;
    case 820: ExpandingWind(*this); break;
    case 821: RollingWind(*this); break;
    case 822: DriftingWind(*this); break;
    case 825: ApproachTarget(*this, false); break;
    case 826: {
        if (sequence == 0) {
            if ((fighter->action != 565 && fighter->action != 567)) {
                if (fighter->action >= 50 && fighter->action <= 149) {
                    Retire(*this);
                    return;
                }
                if (fighter->action >= 500 && fighter->action <= 700) {
                    Retire(*this);
                    return;
                }
            } else if (!fighter->frame && !fighter->sequence) {
                Retire(*this);
                return;
            }
            if (!FollowWindActor(*this, false)) {
                return;
            }
        }
        FinishWindAura(*this);
        break;
    }
    case 827: FeatherFall(*this); break;
    case 850: SweepingWind(*this); break;
    case 851: WindShield(*this); break;
    case 852: Crosswind(*this); break;
    case 853: Vortex(*this); break;
    case 854:
        if (!sequence) {
            if (!(sequence_time % 2)) {
                float args[3] = {parameters[0], 0, 2};
                Spawn(854, position.x, position.y, direction, 1, args, 3);
            }
            if (collision == Object::kGrazed) {
                ++collision_limit;
                collision = Object::kNoContact;
            }
            if (collision) {
                NextSequence();
            }
            parameters[0] += parameters[1];
            SetVelocity(parameters[0], 40);
            rotation.z = parameters[0];
            Move(*this);
        }
        if (sequence == 1) {
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (Fade(*this, 5)) {
                return;
            }
        }
        if (sequence == 2 && Fade(*this, 20)) {
            return;
        }
        FinishAt(*this, 2);
        return;
    case 855: WindRush(*this); break;
    case 856: WindTrail(*this); break;
    case 857: FeatherTrail(*this); break;
    case 858: ApproachTarget(*this, true); break;
    case 861: SpellWindAura(*this); break;
    case 862: SpellAura(*this); break;
    case 900: StoryDash(*this); break;
    case 901: StoryGustAndTrail(*this); break;
    case 902: StoryWind(*this); break;
    case 903: StoryStorm(*this); break;
    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        break;
    case 990:
        scale.y = scale.x += 0.3f;
        AdvanceLifetime(*this);
        break;
    case 998: GuardWind(*this); break;
    case 997: DashTrail(*this); break;
    default:
        UpdateCommonAction();
        break;
    }
}
