#include "fighters/remilia.h"
#include "fighters/object_motion.h"
#include "core/math.h"
#include "core/random.h"

#include <cmath>

namespace {

typedef RemiliaObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectMotion::Retire;

__forceinline bool FirstTick(const Object& object, short sequence) {
    return object.sequence_time == 0 && object.frame_time == 0 &&
           object.frame == 0 && object.sequence == sequence;
}

__forceinline void Scatter(Object& object, float type) {
    float args[3];
    args[2] = type;
    for (int i = 0; i < 3; ++i) {
        args[0] = object.parameters[0] + 90 - RandomRange(180);
        args[1] = RandomRange(8) + 2.0f;
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool UpdateSeeker(Object& object, bool trail, float turn) {
    if (object.SpawnOnHit(0, 2, 2)) {
        --object.lifetime;
        return false;
    }
    if (trail && FirstTick(object, 0)) {
        object.SetTrail(991, 20, 20, 1, kBlendAdd);
    }
    object.CheckGraze(4);
    object.CheckCancel(1);
    if (object.collision == Object::kClashLost || object.collision == Object::kClashWon ||
        object.collision == Object::kGrazed) {
        object.collision_limit = 0;
    }
    if (object.collision != Object::kNoContact) {
        object.parameters[1] = 2;
        ++object.action_data[0];
        if (object.action_data[0] >= 3 && object.collision_limit > 0) {
            object.collision = Object::kNoContact;
            object.action_data[0] = 0;
        }
    }
    if (object.collision_limit <= 0) {
        float args[] = {0, 0, 1};
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    object.parameters[1] += 0.5f;
    if (object.parameters[1] >= 6) {
        object.TurnTowardOpponent(0, turn, 100);
    }
    if (object.parameters[1] > 12) {
        object.parameters[1] = 12;
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    object.rotation.z = object.parameters[0];
    return true;
}

__forceinline void SpawnSeeker(Object& object) {
    // This effect uses three entries from the five-float spawn buffer.
    float args[5];
    object.fighter->PlayCharacterSound(1);
    args[0] = 0;
    args[1] = 15;
    args[2] = 1;
    object.Spawn(815, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    object.Spawn(815, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.Spawn(815, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void AimLink(Object& object, short id, float step) {
    const float target = -Atan2(object.opponent->position.y + 100 - object.position.y,
        object.direction * (object.opponent->position.x - object.position.x));
    // Wrap whole degrees. The final snap still uses the unrounded target.
    const float difference = target - object.parameters[0];
    float delta = static_cast<float>(static_cast<int>(difference) % 360);
    if (delta > 180) {
        delta -= 360;
    }
    if (delta < -180) {
        delta += 360;
    }
    if (id == 816) {
        step = 20;
        if (object.fighter->skill_levels[5] >= 3) {
            step = 25;
        }
        if (object.fighter->skill_levels[5] >= 4) {
            step = 30;
        }
    }
    if (std::fabs(delta) <= step) {
        object.action_values[2] = target;
    } else if (delta < 0) {
        object.action_values[2] -= step;
    } else if (delta > 0) {
        object.action_values[2] += step;
    }
}

// Each new link starts at the tip of the current one. Its own heading is
// already adjusted, while the attachment point keeps the old heading.
__forceinline void SpawnLink(Object& object, short action, const float* args, int count) {
    object.Spawn(action,
                 object.position.x + object.direction * (Cos(-object.parameters[0]) * 28),
                 object.position.y + Sin(-object.parameters[0]) * 28,
                 object.direction, 1, args, count);
}

__forceinline void EndLink(Object& object, float* args, short action, float sequence, bool sound) {
    args[0] = 0;
    args[1] = 0;
    args[2] = sequence;
    args[3] = 0;
    SpawnLink(object, action, args, 4);
    if (sound) {
        object.fighter->PlayCharacterSound(17);
    }
    --object.lifetime;
}

__forceinline bool ChargeAction(const Object& object) {
    return object.fighter->action == 526 || object.fighter->action == 528;
}

__forceinline bool ChainAction(const Object& object) {
    return object.fighter->action >= 525 && object.fighter->action <= 529;
}

__forceinline void ContinueChain(Object& object, float* args, short id) {
    object.action_values[2] = object.parameters[0];
    AimLink(object, id, 7);
    args[0] = object.action_values[2];
    args[1] = 0;
    args[3] = object.parameters[3] + 1;
    if (object.sequence == 1) {
        args[2] = 2;
        SpawnLink(object, id, args, 4);
    } else {
        args[2] = 1;
        SpawnLink(object, id, args, 4);
    }
    args[2] = 3;
    SpawnLink(object, id, args, 4);
    object.NextFrame();
}

__forceinline void ContinueCharge(Object& object, float* args) {
    object.action_values[2] = object.parameters[0];
    const float step = object.fighter->skill_levels[5] * 1.5f + 1;
    AimLink(object, 0, step);
    if (object.parameters[3] >= 20 || object.collision_limit == 0) {
        if (ChargeAction(object) && object.fighter->sequence == 2) {
            object.fighter->NextSequence();
            object.action_data[0] = 3;
            return;
        }
    }
    args[0] = object.action_values[2];
    args[1] = 0;
    args[3] = object.parameters[3] + 1;
    args[4] = static_cast<float>(object.collision_limit);
    if (object.sequence == 5) {
        args[2] = 6;
        SpawnLink(object, 816, args, 5);
    } else {
        args[2] = 5;
        SpawnLink(object, 816, args, 5);
    }
    args[2] = 3;
    SpawnLink(object, 816, args, 5);
    object.NextFrame();
}

__forceinline void SpawnAfterimage(Object& object, short id, float sequence) {
    float args[] = {object.rotation.z, 0, sequence};
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool UpdateEcho(Object& object, int interval) {
    if (object.SpawnOnHit(0, 3, 5)) {
        --object.lifetime;
        return false;
    }
    object.CheckGraze(0);
    object.CheckCancel(5);
    if (object.collision == Object::kClashLost || object.collision == Object::kClashWon) {
        object.collision_limit = 0;
    }
    if (object.collision != Object::kNoContact) {
        ++object.action_data[0];
        if (object.action_data[0] >= 3 && object.collision_limit > 0) {
            object.collision = Object::kNoContact;
            object.action_data[0] = 0;
        }
    }
    if (object.collision_limit <= 0) {
        object.parameters[1] *= 0.97f;
        object.scale.y *= 0.92f;
        if (object.channels.alpha < 10) {
            --object.lifetime;
            return false;
        }
        object.channels.blue -= 10;
        object.channels.alpha -= 10;
        object.channels.green -= 10;
    } else if (object.sequence_time % interval == 0) {
        SpawnAfterimage(object, 821, 1);
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    object.rotation.z = object.parameters[0];
    return true;
}

__forceinline void UpdateGroundTrail(Object& object, float trail) {
    if (object.collision == Object::kGrazed) {
        ++object.collision_limit;
        object.collision = Object::kNoContact;
    }
    // Even the last tick leaves a mark at the new position.
    if (object.position.y - object.GroundHeight() > 10 ||
        object.position.y - object.GroundHeight() < -10 || object.collision_limit <= 0) {
        --object.lifetime;
    }
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    object.parameters[1] -= 3;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
    }
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y;
    float args[] = {0, 0, trail};
    object.Spawn(826, object.position.x + RandomRange(40) - 20, object.position.y,
                 object.direction, 1, args, 3);
}

__forceinline void EndFlight(Object& object) {
    float args[] = {0, 0, 4};
    object.Spawn(902, object.position.x, object.position.y, object.direction, 1, args, 3);
    --object.lifetime;
}

__forceinline void PlaceOverhead(Object& object) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y + 230;
}

__forceinline bool FadeLink(Object& object) {
    object.scale.y = object.scale.x *= 0.9f;
    if (object.channels.alpha >= 30) {
        object.channels.alpha -= 30;
    } else {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void Expand(Object& object) {
    const float change = object.action_values[0];
    object.scale.y = object.scale.x += change;
}

// The tip loses its collision allowance after four ticks. Both forms fade
// at the same rate from then on.
__forceinline bool ShrinkLink(Object& object, bool tip) {
    object.scale.y = object.scale.x *= 0.9f;
    if (object.sequence_time >= 4) {
        if (tip) {
            object.collision_limit = 0;
        }
        if (object.channels.alpha >= 30) {
            object.channels.alpha -= 30;
        } else {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline void ExpandSpiral(Object& object) {
    object.channels.green -= 10;
    object.channels.alpha -= 10;
    object.channels.blue -= 10;
    Expand(object);
    object.rotation.z -= object.action_values[1];
    object.action_values[1] *= 0.9f;
    object.action_values[0] *= 0.9f;
}

} // namespace

void RemiliaObject::Update() {
    switch (action) {
    case 800:
        if (collision == Object::kClashCanceled || position.x > 1380 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            if (frame_time >= 25 || collision != Object::kNoContact) {
                --lifetime;
                Scatter(*this, 2);
                Scatter(*this, 3);
                return;
            }
        }
        if (sequence == 1) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            direction = linked_parent->direction;
            rotation.z = linked_parent->rotation.z;
            speed.x = linked_parent->speed.x;
            speed.y = linked_parent->speed.y;
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= 0.25f;
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 801:
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 && !UpdateSeeker(*this, false, 0.1f)) {
            return;
        }
        if (sequence == 1) {
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 10) {
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.alpha -= 10;
                channels.blue -= 10;
            }
        }
        if (sequence == 2 && !UpdateSeeker(*this, true, 0.5f)) {
            return;
        }
        if (position.x > 1380 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 810:
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            parameters[1] *= 0.9f;
            SetVelocity(parameters[0], parameters[1]);
            if (sequence_time >= 15) {
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
        }
        AdvanceLifetime(*this);
        return;

    case 811:
        if (fighter->action != 505 && fighter->action != 506) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->sequence == 0) {
                FollowSource(0, 0);
            }
            break;
        case 1:
            if (fighter->sequence == 1) {
                FollowSource(0, 0);
            }
            break;
        case 2:
            if (fighter->sequence == 2 || fighter->sequence == 4) {
                FollowSource(0, 0);
            }
            break;
        }
        if (Advance()) {
            Retire(*this);
        }
        // Advance can enter a new sequence in the same tick.
        if (FirstTick(*this, 1)) {
            Retire(*this);
        }
        if (FirstTick(*this, 2)) {
            Retire(*this);
        }
        return;

    case 815:
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            scale.x = 1 - action_values[0];
            action_values[0] *= 0.85f;
            scale.y = scale.x;
            rotation.z = action_values[2] + action_values[1];
            action_values[1] *= 0.95f;
            action_values[2] += action_values[3];
            if (sequence_time >= parameters[3]) {
                SpawnSeeker(*this);
                Retire(*this);
                return;
            }
            SetVelocity(parameters[0], parameters[1]);
            parameters[1] *= 0.95f;
            speed.x += action_values[4];
            action_values[4] *= 0.95f;
            position.x += direction * speed.x * 0.25f;
            position.y += speed.y;
            break;
        case 1:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            CheckGraze(10);
            CheckCancel(3);
            if (collision != Object::kNoContact) {
                if (collision == Object::kClashLost) {
                    collision_limit = 0;
                }
                parameters[1] = 2;
                ++action_data[0];
                if (action_data[0] >= 3 && collision_limit > 0) {
                    collision = Object::kNoContact;
                    action_data[0] = 0;
                }
            }
            if (collision_limit <= 0) {
                --lifetime;
                return;
            }
            parameters[1] += 0.5f;
            if (parameters[1] >= 6) {
                TurnTowardOpponent(0, 0.5f, 100);
            }
            if (parameters[1] > 12) {
                parameters[1] = 12;
            }
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            Move(*this);
            break;
        case 2:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            Expand(*this);
            action_values[0] *= 0.9f;
            channels.green -= 5;
            channels.alpha -= 5;
            channels.blue -= 5;
            break;
        case 3:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            Expand(*this);
            rotation.z -= action_values[1];
            action_values[1] *= 0.9f;
            action_values[0] *= 0.9f;
            channels.green -= 5;
            channels.alpha -= 5;
            channels.blue -= 5;
            break;
        }
        if (position.x > 1380 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 816: {
        float args[5];
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action < 525 || fighter->action > 529) {
                if (!FadeLink(*this)) {
                    return;
                }
                break;
            }
            if (fighter->sequence >= 3) {
                if (!FadeLink(*this)) {
                    return;
                }
                break;
            }
            FollowSource(20, 100);
            break;
        case 1:
        case 2:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (sequence_time == 1 && ChainAction(*this) &&
                (fighter->sequence == 1 || fighter->sequence == 2)) {
                ContinueChain(*this, args, 816);
            }
            if (sequence_time >= 90) {
                EndLink(*this, args, 816, 4, true);
                return;
            }
            break;
        case 3:
            if (!ShrinkLink(*this, false)) {
                return;
            }
            break;
        case 4:
        case 7:
            if (!ShrinkLink(*this, true)) {
                return;
            }
            break;
        case 5:
        case 6:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            // A hit signals the fighter, which later moves to the endpoint.
            if (action_data[0] == 0) {
                if (collision != Object::kNoContact) {
                    if (collision == Object::kHitContact) {
                        fighter->action_data[0] = 1;
                        action_data[0] = 2;
                        return;
                    }
                }
                if (!ChargeAction(*this)) {
                    EndLink(*this, args, 816, 7, true);
                    return;
                }
                if (fighter->sequence == 3) {
                    action_data[0] = 3;
                    return;
                }
                if (fighter->sequence == 5) {
                    action_data[0] = 2;
                    return;
                }
                if (frame == 0 && sequence_time == 1 && ChainAction(*this) &&
                    (fighter->sequence == 1 || fighter->sequence == 2)) {
                    ContinueCharge(*this, args);
                    return;
                }
            }
            if (action_data[0] == 1) {
                if (action_values[0] >= parameters[3]) {
                    EndLink(*this, args, 816, 7, true);
                    return;
                }
                ++action_values[0];
            }
            if (action_data[0] == 2) {
                if (!ChargeAction(*this)) {
                    EndLink(*this, args, 816, 7, false);
                    return;
                }
                if (fighter->sequence == 5) {
                    if (action_values[0] >= parameters[3]) {
                        fighter->position.x = position.x;
                        fighter->position.y = position.y - 100;
                        if (frame == 0) {
                            fighter->speed.x = Cos(-parameters[0]) * 15;
                            fighter->speed.y = Sin(-parameters[0]) * 15;
                            fighter->gravity.y = 0.5f;
                            fighter->NextSequence();
                        }
                        EndLink(*this, args, 816, 7, false);
                        return;
                    }
                    ++action_values[0];
                }
            }
            if (action_data[0] == 3) {
                if (!ChargeAction(*this)) {
                    EndLink(*this, args, 816, 7, true);
                    return;
                }
                if (action_values[0] >= parameters[3]) {
                    EndLink(*this, args, 816, 7, true);
                    return;
                }
                ++action_values[0];
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    }

    case 817:
        if (collision == Object::kClashCanceled || position.x > 1480 ||
            position.x < -200 || position.y > 1160 || position.y < -400) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            if (collision == Object::kGrazed) {
                ++collision_limit;
                collision = Object::kNoContact;
            }
            if (collision_limit <= 0) {
                if (channels.alpha < 15) {
                    --lifetime;
                    return;
                }
                channels.green -= 15;
                channels.alpha -= 15;
                channels.blue -= 15;
            } else if (sequence_time % 2 == 0) {
                SpawnAfterimage(*this, 817, 2);
            }
            SetVelocity(parameters[0], parameters[1]);
            Move(*this);
        }
        if (sequence == 2) {
            scale.x += 0.05f;
            scale.y *= 0.95f;
            if (channels.alpha < 15) {
                --lifetime;
                return;
            }
            channels.green -= 15;
            channels.alpha -= 15;
            channels.blue -= 15;
        }
        AdvanceLifetime(*this);
        return;

    case 820:
        switch (sequence) {
        case 0:
            if (fighter->action != 540) {
                --lifetime;
                return;
            }
            if (fighter->sequence <= 3) {
                FollowSource(0, 0);
            } else {
                if (channels.alpha <= 20) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 20;
                channels.green -= 20;
                channels.blue -= 20;
            }
            break;
        case 1:
            if (fighter->action != 541) {
                --lifetime;
                return;
            }
            if (fighter->sequence <= 3) {
                FollowSource(0, 0);
            } else {
                if (channels.alpha > 20) {
                    channels.alpha -= 20;
                    channels.green -= 20;
                    channels.blue -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 821:
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 && !UpdateEcho(*this, 10)) {
            return;
        }
        if (sequence == 1) {
            scale.y = scale.x += 0.15f;
            if (sequence_time >= 10) {
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.alpha -= 10;
                channels.blue -= 10;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.8f;
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            channels.green -= 10;
            channels.alpha -= 10;
            channels.blue -= 10;
        }
        if (sequence == 3 && !UpdateEcho(*this, 7)) {
            return;
        }
        if (sequence == 4 && !UpdateEcho(*this, 5)) {
            return;
        }
        if (position.x > 1380 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 825:
        if (sequence == 0) {
            if ((fighter->action != 560 && fighter->action != 561) ||
                fighter->sequence != 4) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
        }
        AdvanceLifetime(*this);
        return;

    case 826:
        if (position.x > 1380 || position.x < -100 ||
            position.y > 1060 || position.y < -100 || collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.2f;
            if (channels.alpha < 15) {
                --lifetime;
                return;
            }
            channels.alpha -= 15;
            channels.green -= 15;
            channels.blue -= 15;
            break;
        case 1:
            SetVelocity(parameters[0], parameters[1]);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0) {
                if (channels.alpha <= 5) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 5;
            }
            break;
        case 2:
            if ((fighter->action != 565 && fighter->action != 566) ||
                fighter->sequence != 3) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x + direction * fighter->speed.x;
            position.y = fighter->position.y + fighter->speed.y;
            break;
        case 3:
            rotation.z += 5;
            scale.y = scale.x += 0.05f;
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            break;
        case 4:
            UpdateGroundTrail(*this, 5);
            break;
        case 5:
            scale.x += 0.05f;
            scale.y *= 0.98f;
            if (sequence_time >= 0) {
                if (channels.alpha <= 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.alpha -= 10;
                channels.blue -= 10;
            }
            break;
        case 6:
            UpdateGroundTrail(*this, 7);
            break;
        case 7:
            scale.x += 0.05f;
            scale.y *= 0.98f;
            if (sequence_time >= 0) {
                if (channels.alpha <= 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.alpha -= 10;
                channels.blue -= 10;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (FirstTick(*this, 5)) {
            --lifetime;
            return;
        }
        if (FirstTick(*this, 7)) {
            --lifetime;
        }
        return;

    case 827:
        if (position.x > 1380 || position.x < -100 ||
            position.y > 1060 || position.y < -100 || collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 5:
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (collision != Object::kNoContact) {
                ++action_data[1];
                if (action_data[1] >= 6) {
                    action_data[1] = 0;
                    collision = Object::kNoContact;
                }
                parameters[1] = 2;
            }
            parameters[1] += 0.75f;
            if (parameters[1] >= 20) {
                parameters[1] = 20;
            }
            SetVelocity(parameters[0], parameters[1]);
            if (collision_limit <= 0) {
                NextSequence();
                return;
            }
            rotation.z += 15;
            break;
        case 1:
            parameters[1] *= 0.9f;
            SetVelocity(parameters[0], parameters[1]);
            rotation.z += 15;
            break;
        case 3:
            if (fighter->action < 570 || fighter->action > 574 ||
                fighter->sequence != 1 || fighter->frame > 10) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x +
                direction * fighter->attack_frame->effect_x;
            position.y = fighter->position.y - fighter->attack_frame->effect_y;
            break;
        case 4:
            scale.y = scale.x += parameters[1];
            parameters[1] -= 0.1f;
            if (parameters[1] < 0.025f) {
                parameters[1] = 0.025f;
            }
            if (channels.alpha < 8) {
                --lifetime;
                return;
            }
            channels.alpha -= 8;
            channels.blue -= 8;
            channels.green -= 8;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (FirstTick(*this, 2)) {
            --lifetime;
            return;
        }
        if (FirstTick(*this, 3)) {
            --lifetime;
        }
        return;

    case 848:
        switch (sequence) {
        case 0:
            FollowSource(0, 0);
            if (fighter->action != 302 && fighter->action != 322) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 1:
        case 2:
            FollowSource(0, 0);
            if (fighter->action != 321) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 3:
            FollowSource(0, 0);
            if (fighter->action != 303) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 4:
            FollowSource(0, 0);
            if (fighter->action != 308 || fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (sequence <= 9 && frame == 0 && frame_time == 0) {
            --lifetime;
        }
        return;

    case 850:
        CheckGraze(0);
        if (collision != Object::kNoContact) {
            ++action_data[0];
            if (action_data[0] >= 6) {
                collision = Object::kNoContact;
                collision_limit = 1;
                action_data[0] = 0;
            }
        }
        if (sequence <= 1) {
            if (fighter->action != 600 ||
                fighter->sequence >= 4) {
                SetSequence(2);
                collision_limit = 0;
                return;
            }
            position.x = fighter->position.x;
        }
        position.y = GroundHeight();
        AdvanceLifetime(*this);
        return;

    case 851:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action != 601) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            break;
        case 2: {
            CheckGraze(0);
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            if (position.x > 1680 || position.x < -400) {
                --lifetime;
                return;
            }
            float args[] = {rotation.z, 5, 3};
            Spawn(851, position.x, position.y, direction, 1, args, 3);
            break;
        }
        case 3:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            channels.green -= 5;
            channels.blue -= 5;
            scale.y *= 0.95f;
            scale.x += 0.01f;
            rotation.z = parameters[0];
            parameters[1] *= 0.95f;
            SetVelocity(parameters[0], parameters[1]);
            break;
        case 4:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.green -= 5;
            channels.alpha -= 5;
            channels.blue -= 5;
            Expand(*this);
            action_values[0] *= 0.9f;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (FirstTick(*this, 2)) {
            --lifetime;
        }
        return;

    case 852:
        switch (sequence) {
        case 0:
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            ExpandSpiral(*this);
            break;
        case 1:
            if (channels.alpha >= 10) {
                ExpandSpiral(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 853:
        CheckGraze(0);
        if (collision != Object::kNoContact) {
            ++action_data[0];
            if (action_data[0] >= 6) {
                collision = Object::kNoContact;
                collision_limit = 1;
                action_data[0] = 0;
            }
        }
        if (sequence <= 1) {
            if (fighter->action != 603 ||
                fighter->sequence >= 3) {
                SetSequence(2);
                collision_limit = 0;
                return;
            }
            position.x = fighter->position.x;
            position.y = GroundHeight();
        }
        if (sequence == 4) {
            scale.y = scale.x = 1 - action_values[0];
            action_values[0] *= 0.85f;
            if (action_data[0] == 0) {
                if (fighter->action == 603 && fighter->sequence < 3) {
                    position.x = fighter->position.x;
                } else {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                if (channels.alpha <= 20) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 20;
            }
            position.y = GroundHeight();
        }
        if (sequence == 5) {
            if (frame == 17) {
                if (channels.alpha <= 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.alpha -= 10;
                channels.blue -= 10;
            }
            scale.y = scale.x += 0.6f;
            position.y = fighter->position.y + 200;
            position.x = fighter->position.x;
        }
        if (sequence == 6) {
            speed.y += 0.25f;
            position.y += speed.y;
            if (position.y >= 1400) {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 854:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action != 604) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            break;
        case 2: {
            CheckGraze(0);
            SetVelocity(parameters[0], parameters[1]);
            if (collision != Object::kNoContact && collision_limit > 0) {
                ++action_data[0];
                if (action_data[0] >= 1) {
                    action_data[0] = 0;
                    collision = Object::kNoContact;
                }
            }
            rotation.z = parameters[0];
            if (position.x > 1680 || position.x < -400) {
                --lifetime;
                return;
            }
            float args[] = {rotation.z, 5, 3};
            Spawn(854, position.x, position.y, direction, 1, args, 3);
            if (sequence_time % 2 == 0 &&
                position.y >= GroundHeight() &&
                position.y - GroundHeight() <= 300) {
                float ground[] = {0, 0, 7};
                Spawn(854, position.x, GroundHeight(), direction, 1,
                      ground, 3);
            }
            break;
        }
        case 3:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            channels.green -= 5;
            channels.blue -= 5;
            scale.y *= 0.95f;
            scale.x += 0.01f;
            rotation.z = parameters[0];
            parameters[1] *= 0.95f;
            SetVelocity(parameters[0], parameters[1]);
            break;
        case 4:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.green -= 5;
            channels.alpha -= 5;
            channels.blue -= 5;
            Expand(*this);
            action_values[0] *= 0.9f;
            break;
        case 5:
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.green -= 5;
            channels.alpha -= 5;
            channels.blue -= 5;
            Expand(*this);
            rotation.z -= action_values[1];
            action_values[1] *= 0.9f;
            action_values[0] *= 0.9f;
            break;
        case 6:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            break;
        case 7:
            if (channels.alpha >= 5) {
                scale.x += action_values[0];
                scale.y *= 0.95f;
                channels.green -= 5;
                channels.alpha -= 5;
                channels.blue -= 5;
                action_values[0] *= 0.9f;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (FirstTick(*this, 2)) {
            --lifetime;
        }
        return;
    // Both spirals use the same fade and spin. Their attached forms follow
    // different source actions and have different vertical offsets.
    case 855:
        switch (sequence) {
        case 0:
            if (channels.alpha >= 10) {
                ExpandSpiral(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            ExpandSpiral(*this);
            break;
        case 2:
            scale.y = scale.x = 1 - action_values[0];
            action_values[0] *= 0.9f;
            if (fighter->action != 605 || fighter->sequence > 2) {
                --lifetime;
                return;
            }
            FollowSource(90, 125);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 856:
        switch (sequence) {
        case 0:
            if (channels.alpha >= 10) {
                ExpandSpiral(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            ExpandSpiral(*this);
            break;
        case 2:
            scale.y = scale.x = 1 - action_values[0];
            action_values[0] *= 0.9f;
            if (fighter->action != 606 || fighter->sequence != 4) {
                --lifetime;
                return;
            }
            FollowSource(90, 25);
            break;
        }
        AdvanceLifetime(*this);
        return;
    // This variant keeps updating on a canceled clash. The skill version
    // (816) and the spell version (900) stop immediately.
    case 857: {
        float args[4];
        switch (sequence) {
        case 0:
            if (fighter->action != 607) {
                if (!FadeLink(*this)) {
                    return;
                }
                break;
            }
            if (fighter->sequence >= 2) {
                if (!FadeLink(*this)) {
                    return;
                }
                break;
            }
            FollowSource(20, 100);
            break;
        case 1:
        case 2:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time == 1 && fighter->action == 607 &&
                fighter->sequence <= 1 && parameters[3] <= 45) {
                ContinueChain(*this, args, 857);
            }
            if (sequence_time >= 30) {
                EndLink(*this, args, 857, 4, true);
                return;
            }
            break;
        case 3:
            if (!ShrinkLink(*this, false)) {
                return;
            }
            break;
        case 4:
            if (!ShrinkLink(*this, true)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    }

    case 858:
        if (sequence == 0) {
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                }
                position.x = fighter->position.x;
                position.y = fighter->position.y;
                if (fighter->effect_timer <= 0) {
                    action_data[0] = 1;
                }
            } else {
                if (channels.alpha < 5) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 5;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 859:
        switch (sequence) {
        case 0:
            if (action_data[0] != 0) {
                --lifetime;
                return;
            }
            if (fighter->action != 609) {
                action_data[0] = 1;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            break;
        case 1:
            if (action_data[0] != 0) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.02f;
            if (fighter->action != 609 ||
                (fighter->sequence == 2 && fighter->frame >= 2)) {
                action_data[0] = 1;
            }
            position.x = fighter->position.x +
                direction * fighter->attack_frame->effect_x;
            position.y = fighter->position.y - fighter->attack_frame->effect_y;
            break;
        case 2:
            scale.y = scale.x += 0.01f;
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            SetVelocity(parameters[0], parameters[1]);
            parameters[1] *= 0.97f;
            speed.y *= 0.15f;
            break;
        case 3:
            if (channels.alpha >= 2) {
                channels.alpha -= 2;
                SetVelocity(parameters[0], parameters[1]);
                parameters[1] *= 0.98f;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        // Check after advancing so frame 2 emits a single burst.
        if (sequence == 0 && frame_time == 0 && frame == 2) {
            for (float i = 0; i < 20; ++i) {
                float args[] = {-static_cast<float>(RandomRange(180)),
                                RandomRange(40) * 0.1f + 18, 3};
                Spawn(859, position.x + direction * 170, position.y,
                      direction, 1, args, 3);
            }
        }
        if (FirstTick(*this, 1)) {
            --lifetime;
        }
        return;

    case 900: {
        float args[4];
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if ((fighter->action != 710 && fighter->action != 711) ||
                (fighter->action == 710 && fighter->sequence >= 2) ||
                (fighter->action == 711 && fighter->sequence >= 3)) {
                if (!FadeLink(*this)) {
                    return;
                }
            } else {
                if (fighter->action == 710) {
                    FollowSource(20, 100);
                }
                if (fighter->action == 711) {
                    FollowSource(0, 200);
                }
            }
            break;
        case 1:
        case 2:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time == 1 &&
                ((fighter->action == 710 && fighter->sequence <= 1) ||
                 (fighter->action == 711 && fighter->sequence <= 2))) {
                ContinueChain(*this, args, 900);
            }
            if (sequence_time >= 45) {
                EndLink(*this, args, 900, 4, true);
                return;
            }
            break;
        case 3:
            if (!ShrinkLink(*this, false)) {
                return;
            }
            break;
        case 4:
            if (!ShrinkLink(*this, true)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    }

    case 901:
        if (position.x > 1380 || position.x < -100 ||
            position.y > 1360 || position.y < -100 ||
            collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            SetVelocity(parameters[0], parameters[1]);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (fighter->action != 720 || fighter->sequence != 3) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x + direction * fighter->speed.x;
            position.y = fighter->position.y + fighter->speed.y;
            break;
        case 3:
        case 10:
            rotation.z += 5;
            scale.y = scale.x += 0.05f;
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            break;
        case 4: {
            CheckGraze(0);
            if (collision != Object::kNoContact && ++action_data[0] >= 5) {
                action_data[0] = 0;
                collision_limit = 1;
                collision = Object::kNoContact;
            }
            if (position.y - GroundHeight() > 10 ||
                position.y - GroundHeight() < -10) {
                --lifetime;
            }
            SetVelocity(parameters[0], parameters[1]);
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            Move(*this);
            float args[] = {0, 0, 5};
            Spawn(901, position.x + RandomRange(40) - 20, position.y,
                  direction, 1, args, 3);
            break;
        }
        case 5:
            scale.x += 0.05f;
            scale.y *= 0.98f;
            if (sequence_time >= 0) {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.blue -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            rotation.z += 3;
            if (fighter->action != 720 || fighter->sequence >= 4) {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                if (channels.alpha < 250) {
                    channels.alpha += 5;
                } else {
                    channels.alpha = 255;
                }
                scale.y = scale.x += 0.05f;
                position.x = fighter->position.x;
            } else {
                if (channels.alpha > 15) {
                    channels.alpha -= 15;
                    channels.green -= 15;
                    channels.blue -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            CheckGraze(10);
            if (sequence_time % 5 == 0) {
                SpawnAfterimage(*this, 901, 8);
            }
            if (collision != Object::kNoContact) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 8:
            if (channels.alpha > 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 9:
            if (fighter->action == 721 && fighter->sequence == 4) {
                position.x = fighter->position.x + direction * fighter->speed.x;
                position.y = fighter->position.y + fighter->speed.y;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (FirstTick(*this, 6)) {
            --lifetime;
        }
        return;

    case 902:
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0 || sequence_time >= 120) {
                EndFlight(*this);
                return;
            }
            if (FirstTick(*this, 0)) {
                SetTrail(991, 20, 10, 1, kBlendAdd);
            }
            CheckGraze(0);
            parameters[1] += 0.25f;
            SetVelocity(parameters[0], parameters[1]);
            break;
        case 1:
            if (fighter->hp <= 0 || sequence_time >= 60) {
                EndFlight(*this);
                return;
            }
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    collision_limit = 1;
                    action_data[0] = 1;
                    SetTrail(991, 20, 10, 1, kBlendAdd);
                }
            }
            CheckGraze(0);
            break;
        case 2:
            scale.y = scale.x = (1 - action_values[0]) * 4;
            action_values[0] *= 0.95f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            SetVelocity(parameters[0], parameters[1]);
            parameters[1] *= 0.95f;
            if (sequence_time >= 15) {
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            scale.y = scale.x *= 0.95f;
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            break;
        case 5:
            CheckGraze(10);
            if (fighter->hp <= 0 || sequence_time >= 240 ||
                collision_limit <= 0) {
                EndFlight(*this);
                return;
            }
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            if (position.x > 1380 || position.x < -100 ||
                position.y < -200 || position.y > 960) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // The overhead effect launches a separate moving object when the
    // fighter signals release. Both use the same action and distinct sequences.
    case 903:
        if (collision == Object::kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (action_data[0] == 0) {
                scale.x += 0.3f;
                if (scale.x >= 10) {
                    scale.x = 10;
                }
                scale.y = (1 - action_values[0]) * 0.8f + 0.2f;
                action_values[0] *= 0.95f;
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                }
                if (fighter->action_data[0] == 2) {
                    action_data[0] = 1;
                    float args[] = {parameters[0], 40, 1};
                    Spawn(903, position.x, position.y, direction,
                          1, args, 3);
                }
                PlaceOverhead(*this);
            }
            if (action_data[0] == 1) {
                if (channels.alpha < 5) {
                    --lifetime;
                    return;
                }
                channels.blue -= 5;
                channels.alpha -= 5;
                channels.green -= 5;
            }
            break;
        case 1:
            if (FirstTick(*this, 1)) {
                SetTrail(991, 60, 10, 1, kBlendAdd);
            }
            if (fighter->hp <= 0) {
                collision_limit = 0;
                if (channels.alpha < 25) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 25;
                channels.blue -= 25;
                channels.green -= 25;
            } else if (sequence_time % 2 == 0) {
                float args[3];
                args[0] = RandomRange(360);
                args[1] = RandomRange(11) + 4.0f;
                args[2] = 2;
                Spawn(903, position.x, position.y, direction, 1,
                      args, 3);
            }
            SetVelocity(parameters[0], parameters[1]);
            if (position.x > 1380 || position.x < -100 ||
                position.y < -200 || position.y > 960) {
                --lifetime;
                return;
            }
            break;
        case 2:
            SetVelocity(parameters[0], parameters[1]);
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.99f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            CheckGraze(2);
            if (fighter->hp <= 0 || sequence_time >= 240 ||
                collision_limit <= 0) {
                SetSequence(4);
                speed.y = speed.x = 0;
            }
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            if (position.x > 1380 || position.x < -100 ||
                position.y < -200 || position.y > 960) {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x *= 0.95f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (action_data[0] == 0) {
                position.x = fighter->position.x +
                    direction * (Cos(-parameters[0]) * parameters[1]);
                position.y = fighter->position.y + 230 +
                    Sin(-parameters[0]) * parameters[1];
                parameters[1] *= 0.9f;
                scale.y = scale.x *= 0.99f;
                if (fighter->action != 741) {
                    action_data[0] = 1;
                }
                if (sequence_time >= 20) {
                    if (channels.alpha < 5) {
                        --lifetime;
                        return;
                    }
                    channels.green -= 5;
                    channels.alpha -= 5;
                    channels.blue -= 5;
                }
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.green -= 5;
                    channels.blue -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            scale.y = scale.x = (1 - action_values[0]) * 4;
            action_values[0] *= 0.95f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            {
                const float amount = 1 - action_values[0];
                scale.x = amount;
                scale.y = amount;
            }
            action_values[0] *= 0.95f;
            if (fighter->action_data[0] != 1 || fighter->action != 741) {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
                PlaceOverhead(*this);
            } else {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;

    case 990:
        position.x = fighter->position.x - direction * 82;
        position.y = fighter->position.y + 132;
        if (fighter->action != 600 || fighter->sequence != 1) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    // The guard changes height with the source. Its flag stays set until
    // the last sequence wraps.
    case 998:
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                FollowSource(55, 55);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                FollowSource(35, 95);
            }
            if (fighter->action == 158) {
                FollowSource(85, 90);
            }
        }
        if (Advance()) {
            Retire(*this);
            fighter->guard_effect_active = 0;
        }
        return;

    default:
        UpdateCommonAction();
        break;
    }
}
