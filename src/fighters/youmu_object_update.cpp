#include "fighters/youmu.h"

#include "core/math.h"
#include "core/random.h"
#include "fighters/object_setup.h"
#include "fighters/youmu_companion.h"
#include "fighters/youmu_object_motion.h"
#include "fighters/youmu_story_objects.h"

namespace {

using namespace youmu_objects;

__forceinline void Rotate(float amount, Vec3& rotation) {
    rotation.z += amount;
}

// A hit switches the sprite to its fading frame. Action 801 can also expire
// at a fixed time supplied by its emitter.
template<bool timed>
__forceinline bool Flight(Object& object) {
    if (object.frame == 0) {
        if (object.SpawnOnHit(0, 0, 3))
            return false;
        object.parameters[1] += 0.5f;
        if (object.collision ||
            (timed && object.sequence_time >= static_cast<int>(object.parameters[3]))) {
            object.NextFrame();
            object.collision_limit = 0;
        }
        if (OutsideStage(object))
            return false;
        MovePolar(object);
    } else {
        object.scale.y = object.scale.x -= 0.01f;
        if (!FadeBlue(object, 15))
            return false;
    }
    return true;
}

// The emitter drops the charging sprite and its expanding flash together.
// The charging sprite releases its shot on frame 18.
__forceinline void UpdateVolley(Object& object, Youmu* player) {
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0) {
        if (player->action > 49 && player->action < 150) {
            Retire(object);
            return;
        }
        MovePolar(object);
        if (object.sequence_time % 2 == 0) {
            object.fighter->PlayCharacterSound(0);
            float args[] = {0, 0, 2, 0, object.parameters[4]};
            object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 5);
            args[2] = 3;
            object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 5);
            ++object.action_data[0];
        }
        if (object.action_data[0] >= object.parameters[3]) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 1 && !Flight<false>(object)) {
        Retire(object);
        return;
    }
    if (object.sequence == 2) {
        object.action_values[0] += 5;
        if (object.action_values[0] > 90)
            object.action_values[0] = 90;
        object.action_values[1] -= 0.005f;
        object.scale.y = object.scale.x = Cos(object.action_values[0]) + object.action_values[1];
        if (object.sequence_time >= 18) {
            if (!FadeBlue(object, 15)) {
                Retire(object);
                return;
            }
        } else if (object.SpawnOnHit(0, 0, 3)) {
            Retire(object);
            return;
        }
        if (object.sequence_time == 18) {
            float args[] = {0, 5, 1, 0, object.parameters[4]};
            object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 5);
        }
    }
    if (object.sequence == 3) {
        object.scale.y = object.scale.x += 0.25f;
        if (!FadeBlue(object, 20)) {
            Retire(object);
            return;
        }
    }
    AdvanceLifetime(object);
}

__forceinline void UpdateTimedShot(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0 && !Flight<true>(object)) {
        Retire(object);
        return;
    }
    if (object.sequence == 1) {
        object.scale.y = object.scale.x *= 0.9f;
        if (object.sequence_time == 0) {
            float args[] = {object.parameters[0], 6, 0, object.parameters[3]};
            object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 4);
        }
        if (object.sequence_time >= 0 && !FadeBlue(object, 15)) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 2) {
        object.scale.y = object.scale.x += 0.25f;
        if (!FadeBlue(object, 40)) {
            Retire(object);
            return;
        }
    }
    AdvanceLifetime(object);
}

__forceinline void FollowStep(Object& object, const AnimationObjectBase& owner) {
    object.position.x = owner.position.x + object.direction * owner.speed.x;
    object.position.y = owner.speed.y + owner.position.y;
}

__forceinline void FollowFighter(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * object.fighter->speed.x;
    object.position.y = object.fighter->position.y + object.fighter->speed.y;
}

__forceinline void UpdateDashAura(Object& object) {
    object.skill_index = 1;
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0) {
        if (object.fighter->action != 520 && object.fighter->action != 521) {
            Retire(object);
            return;
        }
        FollowFighter(object);
    }
    if (object.sequence == 1) {
        if (object.fighter->action != 520 && object.fighter->action != 521) {
            Retire(object);
            return;
        }
        FollowFighter(object);
    }
    AdvanceLifetime(object);
    if (AtStart(object, 1))
        Retire(object);
}

__forceinline void UpdateRisingAura(Object& object) {
    object.skill_index = 2;
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0) {
        if (object.fighter->action != 540 && object.fighter->action != 541) {
            Retire(object);
            return;
        }
        if (object.fighter->sequence == 0)
            FollowFighter(object);
    }
    if (object.sequence == 1) {
        if (object.fighter->action != 540 && object.fighter->action != 541) {
            Retire(object);
            return;
        }
        if (object.fighter->sequence == 1)
            FollowFighter(object);
    }
    if (object.sequence == 0) {
        if (object.fighter->action != 540 && object.fighter->action != 541) {
            Retire(object);
            return;
        }
        if (object.fighter->sequence == 2 || object.fighter->sequence == 7)
            FollowFighter(object);
    }
    AdvanceLifetime(object);
    if (AtStart(object, 1))
        Retire(object);
    if (AtStart(object, 2))
        Retire(object);
}

__forceinline void UpdateScatter(Object& object) {
    switch (object.sequence) {
    case 0:
        if (object.channels.alpha < 8) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 8;
        object.scale.y = object.scale.x *= 0.99f;
        object.speed.y -= 0.15f;
        break;
    case 1:
        if (object.channels.alpha < 20) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 20;
        object.rotation.z += 15;
        object.scale.y = object.scale.x += 0.05f;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
}

__forceinline bool ArcFinished(Object& object) {
    if (!object.collision_limit || object.action_data[0] <= 0)
        return true;
    return (object.fighter->action == 500 || object.fighter->action == 501) &&
           object.fighter->frame == 0;
}

// A lost clash disarms the arc. Other contacts clear after six ticks.
__forceinline void DecayArc(Object& object) {
    --object.action_data[0];
    if (object.collision) {
        if (object.collision == AttackObject::kClashLost)
            object.collision_limit = 0;
        if (++object.action_data[1] >= 6) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
}

__forceinline void SpawnArcShot(Object& object, const float (&args)[3]) {
    object.Spawn(810, object.position.x + RandomRange(100) - 50,
                 object.position.y + 75 - RandomRange(150), object.direction, 1, args, 3);
}

// Each reflection can release another volley. Higher skill levels raise the cap.
template<bool paired>
__forceinline bool ArcVolley(Object& object) {
    int limit = 3;
    if (object.fighter->skill_levels[0] >= 1)
        limit = 4;
    if (object.fighter->skill_levels[0] >= 2)
        limit = 6;
    if (object.fighter->skill_levels[0] >= 3)
        limit = 8;
    if (object.fighter->skill_levels[0] >= 4)
        limit = 10;
    if (object.action_data[2] <= limit && object.action_data[2] < object.reflections) {
        object.fighter->PlayCharacterSound(0);
        float args[] = {RandomRange(30) - 15.0f, RandomRange(5) + 7.5f, 4};
        SpawnArcShot(object, args);
        if (paired) {
            args[0] = RandomRange(30) - 15.0f;
            args[1] = RandomRange(5) + 7.5f;
            SpawnArcShot(object, args);
        }
        ++object.action_data[2];
    }
    if (object.SpawnOnHit(0, 0, 0))
        return false;
    object.rotation.z += 30;
    return true;
}

__forceinline void UpdateArc(Object& object) {
    object.skill_index = 0;
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    const short alternate = 1;
    if (object.sequence == 0 || object.sequence == alternate) {
        object.CheckGraze(0);
        if (object.frame == 5) {
            --object.action_data[0];
            if (ArcFinished(object)) {
                object.NextFrame();
                return;
            }
        }
        if (!ArcVolley<false>(object)) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 2 || object.sequence == 3) {
        object.CheckGraze(0);
        if (object.frame == 5) {
            DecayArc(object);
            if (!ArcFinished(object)) {
                if (object.sequence_time >= 15) {
                    object.NextFrame();
                    return;
                }
            } else {
                object.SetFrame(7);
                return;
            }
        }
        if (object.frame == 6) {
            DecayArc(object);
            if (ArcFinished(object)) {
                object.NextFrame();
                return;
            }
        }
        if (!ArcVolley<true>(object)) {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 4) {
        if (object.SpawnOnHit(0, 0, 3)) {
            Retire(object);
            return;
        }
        if (object.collision || object.sequence_time >= 60) {
            object.SetSequence(6);
            object.speed.y = object.speed.x = 0;
            object.collision_limit = 0;
        }
        if (OutsideStage(object)) {
            Retire(object);
            return;
        }
        MovePolar(object);
    }
    if (object.sequence == 5) {
        object.scale.y = object.scale.x += 0.15f;
        if (object.channels.alpha >= 10) {
            object.channels.alpha -= 10;
            object.channels.green -= 10;
            object.channels.red -= 10;
        } else {
            Retire(object);
            return;
        }
    }
    if (object.sequence == 6) {
        object.scale.y = object.scale.x -= 0.01f;
        if (object.channels.alpha >= 15) {
            object.channels.alpha -= 15;
            object.channels.green -= 15;
            object.channels.red -= 15;
        } else {
            Retire(object);
            return;
        }
    }
    object.speed.x *= 0.95f;
    if (object.speed.x < 0.1f)
        object.speed.x = 0.1f;
    object.position.x += object.direction * object.speed.x;
    AdvanceLifetime(object);
    if (AtStart(object, alternate)) {
        Retire(object);
        return;
    }
    if (AtStart(object, 2)) {
        Retire(object);
        return;
    }
    if (AtStart(object, 3)) {
        Retire(object);
        return;
    }
    if (AtStart(object, 4)) {
        Retire(object);
        return;
    }
}

__forceinline void Brake(Object& object) {
    object.speed.x -= 0.2f;
    if (object.speed.x < 0)
        object.speed.x = 0;
}

// The two waves use distinct ending sequences. Only the first checks for
// a lost clash again on the same frame.
template<int finish>
__forceinline bool TravelWave(Object& object) {
    object.scale.y = object.scale.x = 1 + Sin(object.sequence_time * 10.0f) * 0.05f;
    if (object.SpawnOnHit(0, 3, 5)) {
        Retire(object);
        return false;
    }
    if (object.CheckGraze(10) || object.sequence_time >= static_cast<int>(object.parameters[3]) ||
        object.collision_limit <= 0) {
        object.collision_limit = 0;
        object.SetSequence(finish);
        return false;
    }
    if (object.sequence_time % 8 == 0 && object.position.y <= 100)
        object.CreateEffect(129, object.position.x, object.GroundHeight() - 20, object.direction, -1);
    if (object.collision && object.collision_limit > 0) {
        if (object.collision == AttackObject::kClashLost)
            object.collision_limit = 0;
        if (++object.action_data[0] >= 7) {
            object.action_data[0] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    if (object.speed.x < 5)
        object.speed.x = 5;
    if (finish == 2 && object.collision_limit <= 0) {
        object.SetSequence(finish);
        return false;
    }
    return true;
}

__forceinline void UpdateWave(Object& object) {
    object.skill_index = 4;
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence <= 1 && !TravelWave<2>(object))
        return;
    if (object.sequence == 2)
        Brake(object);
    if (object.sequence <= 4 && object.sequence >= 3 && !TravelWave<5>(object))
        return;
    if (object.sequence == 5)
        Brake(object);
    if (object.position.x > 1500 || object.position.x < -300) {
        Retire(object);
        return;
    }
    Move(object);
    AdvanceLifetime(object);
    if (AtStart(object, 3))
        Retire(object);
}

__forceinline bool DashEnded(Object& object) {
    return (object.fighter->action != 545 && object.fighter->action != 546) ||
           (object.fighter->sequence == 0 && object.fighter->frame == 0);
}

__forceinline bool UpdateDashTrail(Object& object) {
    switch (object.sequence) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (RandomRange(100) <= 45) {
            float args[] = {RandomRange(60) - 170.0f, RandomRange(8) + 4.0f, 4};
            object.Spawn(817, object.position.x + 170 * object.direction,
                         object.position.y + 30, object.direction, 1, args, 3);
        }
        if (!object.action_data[0]) {
            if (DashEnded(object)) {
                Retire(object);
                return false;
            }
            if (object.fighter->frame >= 7 || object.fighter->sequence >= 1) {
                object.action_data[0] = 1;
                object.speed.x = object.fighter->speed.x;
            }
            object.position.x = object.fighter->position.x;
            object.position.y = object.fighter->position.y;
        } else {
            if (DashEnded(object)) {
                Retire(object);
                return false;
            }
            if (object.speed.x < 0)
                object.speed.x = 0;
            object.speed.x *= 0.98f;
            object.position.x += object.direction * object.speed.x;
            if (!Fade(object, 10))
                return false;
            object.scale.y *= 0.92f;
            object.scale.x += 0.05f;
        }
        break;
    case 4:
        object.speed.y -= 0.2f;
        object.speed.x *= 0.98f;
        DampenSpin(object.action_values[0], object, 0.95f);
        object.scale.y = object.scale.x *= 0.98f;
        if (!Fade(object, 5))
            return false;
        Move(object);
        break;
    }
    return true;
}

__forceinline void UpdateShockwave(Object& object) {
    switch (object.sequence) {
    case 0:
        object.CheckGraze(0);
        object.SetExtraBox(static_cast<int>(-80 * object.scale.x), static_cast<int>(80 * object.scale.y),
                           static_cast<int>(80 * object.scale.x), static_cast<int>(-80 * object.scale.y),
                           0, 0, 0);
        if (!Fade(object, 8))
            return;
        if (object.channels.alpha <= 64)
            object.collision_limit = 0;
        object.scale.x += object.parameters[1];
        object.parameters[1] -= 0.15f;
        if (object.parameters[1] < 0.02f)
            object.parameters[1] = 0.02f;
        object.scale.y = object.scale.x;
        break;
    case 1:
        if (object.channels.alpha < 10) {
            Retire(object);
            return;
        }
        object.channels.alpha -= 10;
        DampenSpin(object.action_values[0], object, 0.98f);
        object.scale.x += 0.1f;
        object.scale.y *= 0.85f;
        break;
    case 2:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.parameters[1] *= 0.9f;
        object.scale.y = object.scale.x *= 0.98f;
        if (!Fade(object, 10))
            return;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
}

__forceinline void UpdateDisc(Object& object) {
    object.skill_index = 8;
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    switch (object.sequence) {
    case 0:
    case 1:
        if (!object.action_data[0]) {
            object.rotation.z += 3;
            if (object.SpawnOnHit(0, 1, 3)) {
                Retire(object);
                return;
            }
            if (object.sequence_time % 3 == 0 && object.sequence == 1) {
                float args[] = {object.rotation.x, object.rotation.y, 2};
                object.Spawn(820, object.position.x, object.position.y, object.direction, 1, args, 3);
            }
            object.CheckGraze(2);
            if (object.collision) {
                if (object.collision == AttackObject::kClashLost)
                    object.collision_limit = 0;
                if (++object.action_data[1] >= 4) {
                    object.collision = AttackObject::kNoContact;
                    object.action_data[1] = 0;
                }
            }
            if (!object.collision_limit || object.sequence_time >= 39) {
                object.action_data[0] = 1;
                object.collision_limit = 0;
            }
            object.parameters[1] -= 1;
            if (object.parameters[1] < -20)
                object.parameters[1] = -20;
            object.SetVelocity(object.parameters[0], object.parameters[1]);
        } else {
            object.speed.y = object.speed.x = 0;
            object.scale.y = object.scale.x += 0.1f;
            if (!Fade(object, 20))
                return;
        }
        break;
    case 2:
        object.scale.y = object.scale.x += 0.05f;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
    if (AtStart(object, 1)) {
        Retire(object);
        return;
    }
    if (AtStart(object, 2)) {
        Retire(object);
        return;
    }
}

__forceinline void UpdateBlade(Object& object, Youmu* player) {
    if (object.collision == AttackObject::kClashCanceled ||
        (player->action != 565 && player->action != 566)) {
        Retire(object);
        return;
    }
    object.FollowSource(150, 115);
    AdvanceLifetime(object);
    if (!object.frame_time && object.frame == 3)
        object.scale.x = 6;
}

__forceinline void UpdateVerticalTrail(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        DampenSpin(object.action_values[0], object, 0.98f);
        object.scale.y = object.scale.x += 0.005f;
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.speed.y *= 0.15f;
        object.parameters[1] *= 0.98f;
        if (!Fade(object, 6))
            return;
        break;
    case 1:
    case 2:
        if ((player->action != 550 && player->action != 551) ||
            (player->sequence != 4 && player->sequence != 5 &&
             player->sequence != 9 && player->sequence != 10)) {
            Retire(object);
            return;
        }
        object.position.x = player->position.x;
        object.position.y = player->position.y + player->speed.y * !player->hit_stop;
        object.direction = player->direction;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
}

__forceinline bool UpdateWaveringFlight(Object& object) {
    if (object.SpawnOnHit(0, 1, 5))
        return false;
    object.CheckGraze(4);
    if (object.position.x > 1480 || object.position.x < -200 ||
        object.position.y > 1300 || object.position.y < -200)
        return false;
    if (object.sequence_time % 3 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(60) * 0.1f + 5, 3};
        SpawnAtCenter(object, 823, args);
    }
    if (object.collision_limit <= 0) {
        float args[] = {0, 0, 4};
        SpawnAtCenter(object, 823, args);
        for (int i = 0; i < 6; ++i) {
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(60) * 0.1f + 3;
            args[2] = 1;
            SpawnAtCenter(object, 823, args);
        }
        return false;
    }
    object.scale.y = object.scale.x = Cos(object.sequence_time * 6.0f) * 0.2f + 0.8f;
    object.action_values[2] += 0.3f;
    if (object.action_values[2] >= 30)
        object.action_values[2] = 30;
    object.action_values[1] = Sin(object.sequence_time * 12.0f) * object.action_values[2];
    object.SetVelocity(object.parameters[0] + object.action_values[1], object.parameters[1]);
    object.rotation.z = object.parameters[0] + object.action_values[1];
    Move(object);
    return true;
}

__forceinline void UpdateWaveringShot(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    switch (object.sequence) {
    case 0:
    case 5:
        if (!UpdateWaveringFlight(object)) {
            Retire(object);
            return;
        }
        break;
    case 1:
        object.action_values[0] *= 0.9f;
        if (object.action_values[0] <= 0.02f)
            object.action_values[0] = 0.02f;
        object.scale.y = object.scale.x += object.action_values[0];
        if (object.sequence_time >= 2 && !FadeBlue(object, 15)) {
            Retire(object);
            return;
        }
        break;
    case 2:
        object.scale.x += 0.01f;
        object.scale.y *= 0.95f;
        if (!Fade(object, 20))
            return;
        break;
    case 3:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.parameters[1] *= 0.9f;
        if (!Fade(object, 10))
            return;
        Move(object);
        break;
    case 4:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.parameters[1] *= 0.9f;
        if (!Fade(object, 10))
            return;
        Move(object);
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void FadeToRed(Object& object, unsigned char step) {
    object.channels.alpha -= step;
    object.channels.green -= step;
    object.channels.blue -= step;
}

__forceinline void SpinFlash(Object& object) {
    Rotate(object.action_values[0], object.rotation);
    object.action_values[0] *= 0.98f;
    if (object.action_values[0] <= 0.1f)
        object.action_values[0] = 0.1f;
    object.scale.y = object.scale.x += object.action_values[1];
    object.action_values[1] *= 0.9f;
}

__forceinline void UpdateFlash(Object& object) {
    switch (object.sequence) {
    case 0:
        object.scale.y = object.scale.x += 0.4f;
        if (object.sequence_time >= 5) {
            if (object.channels.alpha > 25) {
                FadeToRed(object, 25);
            } else {
                Retire(object);
                return;
            }
        }
        break;
    case 1:
        SpinFlash(object);
        if (object.channels.alpha > 5) {
            object.channels.alpha -= 5;
            break;
        }
        Retire(object);
        return;
    }
    AdvanceLifetime(object);
}

__forceinline void UpdateSlash(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 1) {
        object.SetVelocity(object.parameters[0], 100);
        object.scale.x += 0.2f;
        object.scale.y -= 0.1f;
        if (object.scale.y <= 0) {
            Retire(object);
            return;
        }
        Move(object);
    }
    if (object.sequence == 3) {
        object.scale.x += 0.1f;
        object.scale.y *= 0.98f;
        if (object.sequence_time >= 5 && !Fade(object, 10))
            return;
    }
    AdvanceLifetime(object);
    if (AtStart(object, 1))
        Retire(object);
    if (AtStart(object, 2))
        Retire(object);
    if (AtStart(object, 3))
        Retire(object);
}

__forceinline void UpdateLongFlash(Object& object) {
    switch (object.sequence) {
    case 0:
        object.scale.y = object.scale.x += 0.4f;
        if (object.sequence_time >= 15) {
            if (object.channels.alpha > 20) {
                FadeToRed(object, 20);
            } else {
                Retire(object);
                return;
            }
        }
        break;
    case 1:
        SpinFlash(object);
        if (object.channels.alpha > 5) {
            object.channels.alpha -= 5;
            break;
        }
        Retire(object);
        return;
    case 2:
        object.SetVelocity(object.parameters[0], 6);
        object.scale.x += 0.05f;
        object.scale.y *= 0.99f;
        if (object.sequence_time >= 10) {
            if (object.channels.alpha > 5)
                object.channels.alpha -= 5;
            else {
                Retire(object);
                return;
            }
        }
        Move(object);
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void UpdateBurst(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        object.scale.y = object.scale.x += 0.2f;
        if (object.frame >= 1) {
            if (!Fade(object, 15))
                return;
        }
        break;
    case 1:
        object.speed.y -= 0.2f;
        object.speed.x *= 0.98f;
        DampenSpin(object.action_values[0], object, 0.95f);
        object.scale.y = object.scale.x += 0.001f;
        if (!Fade(object, 5))
            return;
        Move(object);
        break;
    case 2:
        ObjectMotion::Accumulate(object.scale.y, object.action_values[0]);
        object.action_values[0] *= 0.95f;
        object.scale.x *= 0.9f;
        if (object.sequence_time >= 5 && !Fade(object, 15))
            return;
        break;
    case 4:
        object.CheckGraze(0);
        object.scale.y = object.scale.x += 0.2f;
        if (!Fade(object, 10))
            return;
        break;
    case 5:
        if (player->hp <= 0) {
            Retire(object);
            return;
        }
        if (object.sequence_time >= object.parameters[1]) {
            float args[] = {0, 0, 4};
            SpawnAtCenter(object, 856, args);
            args[2] = 0;
            object.Spawn(856, object.position.x + 100 - RandomRange(200),
                         object.position.y + RandomRange(400), object.direction, 1, args, 3);
            Retire(object);
            return;
        }
        break;
    }
    AdvanceLifetime(object);
    if (!object.sequence && !object.frame_time && object.frame == 1) {
        for (int i = 0; i < 6; ++i) {
            float args[] = {static_cast<float>(RandomRange(360)),
                            static_cast<float>(RandomRange(50) * 0.1f) + 5, 1};
            SpawnAtCenter(object, 856, args);
        }
    }
}

__forceinline void UpdateStream(Object& object) {
    switch (object.sequence) {
    case 0:
    case 1:
    case 2:
        if (object.action_data[0] % 20 == 0 && object.sequence < 2) {
            float args[] = {0, 0, 3};
            object.Spawn(857, object.position.x + object.direction * 110,
                         object.position.y, object.direction, 1, args, 3);
        }
        ++object.action_data[0];
        object.CheckGraze(0);
        object.CheckCancel(0);
        if (object.collision && ++object.action_data[1] >= 5) {
            object.action_data[1] = 0;
            object.collision_limit = 1;
            object.collision = AttackObject::kNoContact;
        }
        if (object.sequence <= 1) {
            float args[] = {RandomRange(40) - 100.0f, RandomRange(25) + 5.0f, 4};
            object.Spawn(857, object.position.x + (RandomRange(150) + 25.0f) * object.direction,
                         object.position.y + 50, object.direction, 1, args, 3);
            if (object.fighter->action == 607 && object.fighter->frame < 10) {
                object.FollowSource(50, 0);
            } else {
                object.collision_limit = 0;
                object.SetSequence(2);
            }
        }
        break;
    case 3:
        object.scale.y = object.scale.x += 0.2f;
        if (!Fade(object, 15))
            return;
        break;
    case 4:
        object.speed.y -= 0.4f;
        object.speed.x *= 0.99f;
        Rotate(object.action_values[0], object.rotation);
        object.action_values[0] *= 0.98f;
        if (object.sequence_time >= 60 && !Fade(object, 10))
            return;
        Move(object);
        break;
    }
    AdvanceLifetime(object);
    if (AtStart(object, 3))
        Retire(object);
}

// The orbit uses a compressed vertical radius. In front of the fighter the
// sprite is reversed and drawn one layer later.
__forceinline void OrbitPosition(Object& object) {
    object.position.x = object.fighter->position.x +
        Cos(-object.parameters[0]) * object.parameters[1] * object.fighter->direction;
    object.position.y = object.fighter->position.y +
        Sin(-object.parameters[0]) * (object.parameters[1] * 0.15f);
}

__forceinline void AdvanceOrbit(float& delta, float& angle) {
    angle += delta;
    delta *= 0.8f;
}

// Keep both increments as references. Passing them by value changes the
// order of the x87 loads in the falling fragment.
__forceinline void Tilt(Vec3& rotation, const float& pitch, const float& yaw) {
    rotation.x += pitch;
    rotation.y += yaw;
}

__forceinline void WidenOrbit(Object& object) {
    OrbitPosition(object);
    if (Sin(-object.parameters[0]) > 0) {
        object.direction = object.fighter->direction;
        object.layer = -1;
    } else {
        object.direction = -object.fighter->direction;
        object.layer = 1;
    }
    object.parameters[1] = static_cast<float>(Sin(object.action_values[0]) * 300);
    object.action_values[0] += 1.5f;
    if (object.action_values[0] > 90)
        object.action_values[0] = 90;
}

// Once the radius crosses zero, the target is hit once. Subsequent updates
// keep moving the object across the center without repeating the impact.
__forceinline void OrbitImpact(Object& object, Youmu* player) {
    object.layer = -object.layer;
    object.action_data[4] = 1;
    if (object.parameters[3] == 0) {
        object.fighter->PlayCharacterSound(57);
        object.fighter->PlayCommonSound(7);
    }
    object.CreateEffect(7, object.position.x, object.position.y, object.direction, 1);
    if (player->weather == Character::kShortenOnCardUse && !object.fighter->weather_immunity)
        object.ApplyDamage(1875, 900, 1, true);
    else
        object.ApplyDamage(1500, 900, 1, true);
    object.opponent->hit_stop = 60;
    object.opponent->knockback.x = 0;
    object.opponent->knockback.y = 0;
    object.opponent->SetAction(72);

    float args[] = {object.parameters[0], 0.5f, 6};
    object.Spawn(858, object.position.x, object.position.y + 50,
                 object.fighter->direction, object.layer, args, 3);
    args[1] = 0.75f;
    args[2] = 7;
    object.Spawn(858, object.position.x, object.position.y + 50,
                 object.fighter->direction, object.layer, args, 3);
    for (int i = 0; i < 6; ++i) {
        args[0] = -static_cast<float>(RandomRange(120)) - 30;
        args[1] = RandomRange(17) + 3.0f;
        args[2] = 5;
        object.Spawn(858, object.position.x, object.position.y + 50,
                     object.direction, object.layer, args, 3);
    }
}

__forceinline void Fall(Object& object) {
    object.parameters[1] *= 0.97f;
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    object.action_values[3] -= 0.1f;
    object.speed.y += object.action_values[3];
    if (object.speed.y < -3)
        object.speed.y = -3;
    Move(object);
}

__forceinline void ExpandRing(Object& object, float loss) {
    object.scale.y = object.scale.x += object.parameters[1];
    object.parameters[1] -= loss;
    if (object.parameters[1] < 0)
        object.parameters[1] = 0;
}

__forceinline void UpdateOrbit(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        if (player->action != 608) {
            Retire(object);
            return;
        }
        if (player->action_data[1] == 1) {
            object.NextSequence();
            return;
        }
        if (RandomRange(6) == 0) {
            float args[] = {static_cast<float>(RandomRange(360)), RandomRange(30) * 0.1f, 10};
            object.Spawn(858, object.position.x + 75 - RandomRange(150),
                         object.position.y + 50 + RandomRange(100),
                         object.direction, object.layer, args, 3);
        }
        object.parameters[0] += object.action_values[1];
        WidenOrbit(object);
        break;
    case 1:
    case 2:
        if (player->action != 608) {
            Retire(object);
            return;
        }
        if (player->action_data[1] == 2) {
            if (Cos(-object.parameters[0]) > 0)
                object.direction = -object.fighter->direction;
            else
                object.direction = object.fighter->direction;
            object.SetSequence(3);
            return;
        }
        AdvanceOrbit(object.action_values[1], object.parameters[0]);
        WidenOrbit(object);
        break;
    case 3:
        if (player->action != 608) {
            Retire(object);
            return;
        }
        object.parameters[1] -= object.action_values[2];
        if (object.parameters[1] < 0) {
            object.action_values[2] *= 0.9f;
            if (!object.action_data[4])
                OrbitImpact(object, player);
        }
        OrbitPosition(object);
        if (Sin(-object.parameters[0]) > 0) {
            if (object.parameters[1] > 0)
                object.layer = -1;
            else
                object.layer = 1;
        } else {
            if (object.parameters[1] > 0)
                object.layer = 1;
            else
                object.layer = -1;
        }
        break;
    case 4:
        if (!Fade(object, 10))
            return;
        break;
    case 5:
        Rotate(object.action_values[0], object.rotation);
        Tilt(object.rotation, object.action_values[1], object.action_values[2]);
        object.action_values[0] *= 0.95f;
        object.action_values[1] *= 0.95f;
        object.action_values[2] *= 0.95f;
        if (!Fade(object, 5))
            return;
        Fall(object);
        break;
    case 6:
        if (!object.action_data[0]) {
            ExpandRing(object, 0.05f);
            if (player->action != 608) {
                Retire(object);
                return;
            }
            if (player->sequence == 4)
                object.action_data[0] = 1;
        } else {
            object.scale.x += 0.1f;
            object.scale.y += 0.1f;
            if (!Fade(object, 10))
                return;
        }
        break;
    case 7:
        ExpandRing(object, 0.025f);
        if (!Fade(object, 10))
            return;
        break;
    case 8:
        object.scale.y *= 0.97f;
        object.scale.x += object.parameters[1];
        object.parameters[1] *= 0.95f;
        if (!Fade(object, 8))
            return;
        break;
    case 9:
        object.scale.y = object.scale.x += object.parameters[1];
        object.parameters[1] *= 0.95f;
        if (object.parameters[1] < 0.02f)
            object.parameters[1] = 0.02f;
        if (!Fade(object, 5))
            return;
        break;
    case 10:
        object.scale.y = object.scale.x *= 0.995f;
        if (!Fade(object, 5))
            return;
        Fall(object);
        break;
    }
    AdvanceLifetime(object);
    if (AtStart(object, 3))
        Retire(object);
}

__forceinline void UpdateRisingTrail(Object& object) {
    object.skill_index = 1;
    if (object.collision == AttackObject::kClashCanceled) {
        Retire(object);
        return;
    }
    if (object.sequence == 0 && object.fighter->action != 520 && object.fighter->action != 521) {
        Retire(object);
        return;
    }
    if (object.sequence == 1 && object.fighter->action != 612) {
        Retire(object);
        return;
    }
    if (object.sequence == 2) {
        object.scale.y = object.scale.x += 0.02f;
        object.rotation.z = object.action_values[0] *= 0.99f;
        object.parameters[1] *= 0.98f;
        object.action_values[1] += 0.05f;
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.speed.y *= 0.15f;
        object.speed.y += object.action_values[1];
        if (!Fade(object, 5))
            return;
        Move(object);
    }
    AdvanceLifetime(object);
    if (AtStart(object, 1))
        Retire(object);
    if (AtStart(object, 2))
        Retire(object);
}

__forceinline void UpdateAttackAura(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        if (player->action != 302) {
            Retire(object);
            return;
        }
        object.FollowSource(0, 0);
        break;
    case 1:
        if (player->action == 304)
            object.FollowSource(0, 0);
        else {
            Retire(object);
            return;
        }
        break;
    }
    if (!object.fighter->hit_stop && object.Advance()) {
        Retire(object);
        return;
    }
    if (!object.frame_time && !object.frame)
        Retire(object);
}

} // namespace

void YoumuObject::Update() {
    using namespace youmu_objects;
    Youmu* player = fighter;
    switch (action) {
    case 800:
        UpdateVolley(*this, player);
        return;
    case 801:
        UpdateTimedShot(*this);
        return;
    case 810:
        UpdateArc(*this);
        return;
    case 811:
        UpdateDashAura(*this);
        return;
    case 812:
        UpdateRisingAura(*this);
        return;
    case 813:
        UpdateScatter(*this);
        return;
    case 815:
        UpdateWave(*this);
        return;
    case 817:
        if (!UpdateDashTrail(*this))
            return;
        break;
    case 818:
        UpdateShockwave(*this);
        return;
    case 820:
        UpdateDisc(*this);
        return;
    case 821:
        UpdateBlade(*this, player);
        return;
    case 822:
        UpdateVerticalTrail(*this, player);
        return;
    case 823:
        UpdateWaveringShot(*this);
        return;
    case 850:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (Advance())
            Retire(*this);
        if (AtStart(*this, 1))
            Retire(*this);
        return;
    case 851:
        if (collision == kClashCanceled || player->action != 601) {
            Retire(*this);
            return;
        }
        FollowStep(*this, *player);
        if (player->hit_stop)
            return;
        AdvanceLifetime(*this);
        return;
    case 852:
        UpdateFlash(*this);
        return;
    case 853:
        UpdateSlash(*this);
        return;
    case 854:
        if (collision == kClashCanceled || player->action != 604) {
            Retire(*this);
            return;
        }
        FollowStep(*this, *player);
        if (player->hit_stop)
            return;
        break;
    case 855:
        UpdateLongFlash(*this);
        return;
    case 856:
        UpdateBurst(*this, player);
        return;
    case 857:
        UpdateStream(*this);
        return;
    case 858:
        UpdateOrbit(*this, player);
        return;
    case 862:
        UpdateRisingTrail(*this);
        return;
    case 899:
        UpdateCompanion(*this, player);
        return;
    case 848:
        UpdateAttackAura(*this, player);
        return;
    case 900:
        UpdateStoryBeam(*this, player);
        return;
    case 901:
        StoryBurst(*this, player);
        return;
    case 902:
        StoryColumn(*this, player);
        return;
    case 930: {
        const SplitStep next = StorySplit(*this, player);
        if (next == kSplitDone)
            return;
        if (next == kSplitFadeLine && !Fade(*this, 15))
            return;
        break;
    }
    case 980:
        UpdateParticles();
        if (Advance())
            Retire(*this);
        return;
    case 999:
        UpdateEntrance(*this, player);
        return;
    default:
        UpdateCommonAction();
        return;
    }
    AdvanceLifetime(*this);
}
