#pragma once

#include "fighters/utsuho_object_motion.h"

#include <cmath>

namespace utsuho_objects {

// The collision extent uses the whole-number part of each scale before
// multiplying by the base half-size.
__forceinline void ScaledBox(Object& object, int width, int height) {
    object.SetExtraBox(-width * static_cast<int>(object.scale.x),
                       height * static_cast<int>(object.scale.y),
                       width * static_cast<int>(object.scale.x),
                       -height * static_cast<int>(object.scale.y), 0, 0, 0);
}

__forceinline void GrowSpark(Object& object) {
    object.scale.y += 0.2f;
    object.scale.x += 0.2f;
    object.rotation.z += 3;
}

__forceinline void DriftEmber(Object& object, float& angle, const float& spin,
                              float acceleration, float limit) {
    object.scale.y += 0.05f;
    object.scale.x += 0.05f;
    angle += spin;
    object.speed.x += acceleration;
    if (object.speed.x > limit) {
        object.speed.x = limit;
    }
    object.position.x += object.direction * object.speed.x;
}

__forceinline void FinishExplosion(Object& object, short id) {
    AdvanceLifetime(object);
    if (Entered(object, 3)) {
        ScaledBox(object, 130, 130);
        if (id == 850) {
            object.scale.y = object.scale.x = RandomRange(75) * 0.01f + 1;
        } else {
            object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.5f;
            object.speed.x = 10;
        }
        object.fighter->PlayCharacterSound(100);
        float args[] = {0, 0, 4};
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (Entered(object, 5)) {
        --object.lifetime;
        return;
    }
    if (Entered(object, 6)) {
        --object.lifetime;
    }
}

__forceinline bool OutsideExplosion(const Object& object) {
    return object.position.x > kStageWidth + 600 || object.position.x < -600 ||
           object.position.y < -600;
}

__forceinline void CoreParticles(Object& object) {
    // Subtraction takes place in the unsigned random range before scaling.
    if (object.sequence_time % 2 == 0) {
        float args[] = {0, 0, 5};
        object.Spawn(850, object.position.x + (RandomRange(200) - 100) * object.scale.x,
                     object.position.y + (RandomRange(200) - 100) * object.scale.y,
                     object.direction, 1, args, 3);
    }
    if (object.sequence_time % 3 == 0) {
        float args[] = {0, 0, 4};
        object.Spawn(802, object.position.x + (RandomRange(300) - 150) * object.scale.x,
                     object.position.y + (RandomRange(300) - 150) * object.scale.y,
                     object.direction, 1, args, 3);
    }
    if (object.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), object.parameters[0], 3};
        object.Spawn(802, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void CenterRay(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * 25;
    object.position.y = object.fighter->position.y + 150;
}

__forceinline void LaunchCluster(Object& object) {
    object.action_data[0] = 1;
    float angle = -Atan2(object.opponent->position.y + 100 - object.position.y,
                         object.direction * (object.opponent->position.x - object.position.x));
    if (angle < -20) {
        angle = -20;
    } else if (angle > 20) {
        angle = 20;
    }
    object.parameters[0] = angle;
    object.parameters[1] = 30;
    object.ignore_time_stop = 0;
}

__forceinline void ClusterColors(Object& object, float phase) {
    object.channels.green = static_cast<unsigned char>(
        127 + Sin(phase + object.sequence_time * 2.0f) * 127);
    object.channels.blue = static_cast<unsigned char>(
        127 + Sin(phase + object.sequence_time * 2.0f) * 127);
}

__forceinline void OrbitCluster(Object& object) {
    object.ignore_time_stop = object.linked_parent->ignore_time_stop;
    if (!object.collision && object.linked_parent->action_data[2] > 0) {
        object.collision = AttackObject::kHitContact;
    }
    if (object.collision) {
        if (!object.linked_parent->action_data[2]) {
            object.collision = AttackObject::kNoContact;
        }
        object.linked_parent->collision = object.collision;
    }
    const float angle = object.linked_parent->action_values[0] + object.parameters[0];
    object.action_values[0] = angle;
    ObjectMotion::Accumulate(object.parameters[1], object.action_values[1]);
    object.action_values[1] -= 0.3f;
    if (object.action_values[1] < 0) {
        object.action_values[1] = 0;
    }
    object.action_values[2] = Sin(object.sequence_time * 6.0f) * 0.15f + 1;
    object.position.x = object.linked_parent->position.x +
        object.direction * (Cos(-angle) * (object.parameters[1] * object.action_values[2]));
    object.position.y = object.linked_parent->position.y +
        object.direction * (Sin(-angle) * (object.parameters[1] * object.action_values[2]));
    ClusterColors(object, angle);
    object.scale.y = object.scale.x = Sin(angle * 2) * 0.1f + 1;
    if (object.linked_parent->action_data[0] == 1 && !object.action_data[1]) {
        object.collision_limit = 99;
        object.action_data[1] = 1;
    }
}

__forceinline void Spiral(Object& object, bool reverse) {
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (object.collision && ++object.action_data[3] >= 15) {
        object.action_data[3] = 0;
        object.collision = AttackObject::kNoContact;
        if (!reverse) {
            object.collision_limit = 1;
        }
    }
    if (object.action_values[2] < 1) {
        object.action_values[2] += 0.1f;
        if (object.action_values[2] > 1) {
            object.action_values[2] = 1;
            object.collision_limit = 99;
        }
    }
    object.scale.y = object.scale.x =
        (Sin(object.sequence_time * 4.0f) * 0.1f + 1) * object.action_values[2];
    if (reverse) {
        object.parameters[0] -= object.action_values[0];
    } else {
        ObjectMotion::Accumulate(object.parameters[0], object.action_values[0]);
    }
    object.action_values[0] += 0.05f;
    if (object.action_values[0] >= (reverse ? 8 : 10)) {
        object.action_values[0] = reverse ? 8.0f : 10.0f;
    }
    object.action_data[0] += 2;
    if (object.action_data[0] > 90) {
        object.action_data[0] = 90;
    }
    object.action_values[1] =
        Sin(static_cast<float>(object.action_data[0])) * (reverse ? 450 : 270);
    ObjectMotion::Accumulate(object.action_values[3], object.action_values[4]);
    object.action_values[4] += 0.05f;
    object.position.x = object.fighter->position.x +
        object.direction * (Cos(-object.parameters[0]) * object.action_values[1]);
    object.position.y = object.fighter->position.y + 100 -
        Sin(-object.parameters[0]) * object.action_values[1] * 0.15f + object.action_values[3];
    if (Sin(object.parameters[0]) > 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
    if (object.fighter->action != 604 || object.fighter->sequence > 2) {
        object.action_data[1] = 1;
    }
    if (object.sequence_time % 20 == 0) {
        float args[] = {0, 0, 1};
        object.SpawnChild(854, object.position.x, object.position.y, object.direction,
                          object.layer, args, 3);
    }
}

__forceinline bool SpiralCenter(Object& object, bool growing, float decay, int amount) {
    if (object.fighter->action != 604) {
        --object.lifetime;
        return false;
    }
    if (object.fighter->sequence > 2) {
        object.action_data[1] = 1;
    }
    if (!object.action_data[1]) {
        if (growing && object.scale.x < 1) {
            object.scale.y = object.scale.x += 0.025f;
        }
        object.position.x = object.fighter->position.x +
                            object.direction * object.fighter->attack_frame->effect_x;
        object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
        return true;
    }
    object.scale.y = object.scale.x *= decay;
    return FadeToRed(object, amount);
}

__forceinline void TurnSun(const float& spin, float& angle) {
    angle += spin;
}

__forceinline void ReleaseSun(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y -
                        object.fighter->attack_frame->effect_y + object.action_values[0];
    object.scale.x += object.parameters[1];
    object.parameters[1] -= 0.065f;
    if (object.parameters[1] <= 0.015f) {
        object.parameters[1] = 0.015f;
    }
    object.scale.y = object.scale.x;
    object.action_values[0] += 2;
    if (object.fighter->sequence == 3 && object.fighter->frame >= 2) {
        object.action_data[0] = 1;
        object.TurnTowardOpponent(0, 180, 100);
        if (object.parameters[0] <= 30) {
            object.parameters[0] = 30;
        }
        if (object.parameters[0] >= 75) {
            object.parameters[0] = 75;
        }
        object.parameters[1] = 3.5f;
        float args[] = {0, 1, 5};
        object.SpawnChild(855, object.position.x, 0, object.direction, -1, args, 3);
        object.fighter->PlayCharacterSound(106);
    }
}

__forceinline bool ChargeSun(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.direction * (object.fighter->attack_frame->effect_x +
                                            object.action_values[0]);
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
    object.action_values[1] *= 0.9f;
    object.scale.x += 0.05f;
    if (object.scale.x > object.action_data[1] + 1.0f) {
        object.scale.x = object.action_data[1] + 1.0f;
    }
    object.scale.y = object.scale.x;
    object.action_values[0] += 1;
    object.action_values[0] += object.action_values[1];
    object.fighter->recoil_x = object.scale.x * 1.5f;
    if ((object.opponent->position.x > object.position.x && object.opponent->direction == 1) ||
        (object.opponent->position.x < object.position.x && object.opponent->direction == -1)) {
        object.fighter->recoil_x = -object.scale.x * 1.5f;
    }
    if (object.fighter->sequence == 4) {
        object.action_data[0] = 2;
    }
    ++object.action_data[2];
    if (object.action_data[2] >= 60) {
        if (object.action_data[1] < 4) {
            if (object.fighter->cards > 0) {
                object.fighter->UseCard(0, 1, 0);
                object.fighter->PlayCharacterSound(108);
                object.CreateEffect(115, object.position.x, object.position.y, object.direction, 1);
                ++object.action_data[1];
                object.action_data[2] = 0;
            } else if (object.action_data[2] >= (object.action_data[1] + 6) * 10) {
                object.action_data[0] = 2;
                object.fighter->SetSequence(4);
                return false;
            }
        } else if (object.action_data[2] >= (object.action_data[1] + 6) * 10) {
            object.action_data[0] = 2;
            object.fighter->SetSequence(4);
            return false;
        }
    }
    return true;
}

__forceinline bool FadeSun(Object& object, int amount) {
    if (!Fade(object, amount)) {
        return false;
    }
    object.channels.green -= amount;
    object.channels.red -= amount;
    return true;
}

__forceinline bool Extinguish(Object& object) {
    object.speed.x *= 0.95f;
    object.speed.y *= 0.95f;
    object.action_values[1] *= 0.95f;
    object.collision_limit = 0;
    object.scale.y = object.scale.x *= 0.98f;
    return FadeSun(object, 6);
}

__forceinline void SunBox(Object& object, float extent) {
    object.SetExtraBox(static_cast<int>(-extent * object.scale.x),
                       static_cast<int>(extent * object.scale.y),
                       static_cast<int>(extent * object.scale.x),
                       static_cast<int>(-extent * object.scale.y), 0, 0, 0);
}

__forceinline void SunFlare(Object& object, short id) {
    object.CheckGraze(0);
    if (id == 862 || id == 864) {
        object.CheckCancel(0);
    }
    short& delay = object.action_data[id == 856 ? 3 : 1];
    const int interval = id == 855 ? 3 : id == 862 ? 15 : 5;
    if (object.collision && ++delay >= interval) {
        delay = 0;
        object.collision = AttackObject::kNoContact;
    }
    if (id == 862) {
        SunBox(object, 200);
    } else if (id != 864 && object.scale.x > (id == 855 ? 0.5f : 0.2f)) {
        SunBox(object, 65);
    }
    if (object.sequence_time % 2 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        if (id != 856) {
            args[1] = RandomRange(5) * object.scale.x + 5;
            args[2] = 2;
            object.SpawnChild(id, object.position.x, object.position.y,
                              object.direction, 1, args, 3);
        } else {
            args[1] = object.scale.x * 65 + RandomRange(15) * object.scale.x;
            args[2] = 2;
            object.SpawnChild(id, object.position.x + object.direction * (Cos(-args[0]) * args[1]),
                              object.position.y + Sin(-args[0]) * args[1],
                              object.direction, 1, args, 3);
        }
    }
    if (id != 864 && object.sequence_time % 15 == 0) {
        float args[] = {0, id != 856 ? object.scale.x : object.scale.x * 2, 3};
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline bool SunHalo(Object& object, bool masked = false) {
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    if (masked) {
        object.mask->position.x = object.position.x;
    }
    FollowParent(object);
    object.scale.x = object.linked_parent->scale.x;
    object.scale.y = object.linked_parent->scale.y;
    return object.linked_parent->action_data[0] != 2 || FadeSun(object, 12);
}

__forceinline bool SunSpark(Object& object, bool outward, bool masked = false) {
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    if (masked) {
        object.mask->position.x = object.position.x;
    }
    if (outward) {
        object.position.x = object.linked_parent->position.x + object.direction *
                            (Cos(-object.parameters[0]) * object.action_values[0]);
        object.position.y = object.linked_parent->position.y +
                            Sin(-object.parameters[0]) * object.action_values[0];
        object.action_values[0] += object.parameters[1];
    } else {
        object.position.x = object.linked_parent->position.x + object.direction *
                            (Cos(-object.parameters[0]) * object.parameters[1]);
        object.position.y = object.linked_parent->position.y +
                            Sin(-object.parameters[0]) * object.parameters[1];
    }
    object.parameters[1] *= 0.96f;
    object.scale.y = object.scale.x *= 0.98f;
    return FadeSun(object, 10);
}

__forceinline bool SunGather(Object& object, bool charged, bool air = true) {
    if (charged ? object.fighter->action != 606 :
                  object.fighter->action != 605 && (!air || object.fighter->action != 655)) {
        --object.lifetime;
        return false;
    }
    object.scale.y = object.scale.x *= charged ? 1.02f : 0.95f;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.speed.x = (object.fighter->position.x +
                      object.direction * object.fighter->attack_frame->effect_x -
                      object.position.x) * 0.2f * object.direction;
    object.speed.y = (object.fighter->position.y - object.fighter->attack_frame->effect_y -
                      object.position.y) * 0.2f;
    if (object.fighter->sequence >= (charged ? 3 : 2)) {
        --object.lifetime;
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool SunShadow(Object& object, bool charged) {
    if (!object.action_data[0]) {
        if (object.linked_parent) {
            object.position.x = object.linked_parent->position.x;
            object.position.y = 0;
            if (charged) {
                object.scale.x = object.fighter->scale.x;
                object.scale.y = object.fighter->scale.y;
                if (object.scale.x <= 1) {
                    object.channels.alpha = 0;
                    object.scale.y = object.scale.x = 0;
                } else if (object.scale.x >= 3) {
                    object.channels.alpha = 255;
                    object.channels.green = 255;
                    object.channels.blue = 255;
                } else {
                    object.channels.alpha = static_cast<unsigned char>(
                        static_cast<int>((object.scale.x - 1) * -0.5f * 255));
                    object.channels.green = object.channels.alpha;
                    object.channels.blue = object.channels.alpha;
                }
            } else if (object.linked_parent->position.y >= 555) {
                object.channels.alpha = 0;
                object.scale.y = object.scale.x = 0;
            } else if (object.linked_parent->position.y <= 300) {
                object.channels.alpha = 255;
                object.channels.green = 255;
                object.channels.blue = 255;
                object.scale.x = object.scale.y = 4;
            } else {
                object.channels.alpha = 555 - static_cast<int>(object.linked_parent->position.y);
                object.channels.green = 555 - static_cast<int>(object.linked_parent->position.y);
                object.channels.blue = 555 - static_cast<int>(object.linked_parent->position.y);
                object.scale.y = object.scale.x =
                    (255 - object.linked_parent->position.y + 300) / 255 * 4;
            }
            if (object.scale.x > object.linked_parent->scale.x) {
                object.scale.x = object.linked_parent->scale.x;
                object.scale.y = object.linked_parent->scale.y;
            }
        } else {
            object.action_data[0] = 1;
        }
    } else {
        if (!Fade(object, 15)) {
            return false;
        }
        object.channels.green -= 15;
        object.channels.blue -= 15;
    }
    return true;
}

__forceinline void PillarFlare(Object& object) {
    float args[] = {0, 0, 3};
    object.SpawnChild(857, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 6;
    object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->ShakeCamera(5);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(25);
        args[1] = 25.5f;
        args[2] = 7;
        if (Sin(-args[0]) >= 0) {
            object.Spawn(857, object.position.x, object.position.y, object.direction, -1, args, 3);
        } else {
            object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
}

__forceinline void HoldOrb(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void PulseOrb(Object& object) {
    if (object.sequence_time % 2 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(240));
        args[0] -= 120;
        args[1] = static_cast<float>(RandomRange(10));
        args[1] += 15;
        args[2] = 2;
        object.Spawn(858, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 10 == 0) {
        float args[] = {0, 0, 1};
        object.Spawn(858, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.scale.y = object.scale.x = RandomRange(20) * 0.01f + 0.9f;
    HoldOrb(object);
    object.CheckGraze(0);
    if (object.collision == AttackObject::kClashLost ||
        object.collision == AttackObject::kClashWon) {
        object.collision = AttackObject::kNoContact;
        ++object.collision_limit;
    }
    if (object.collision && ++object.action_data[1] > 6) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
    if (++object.action_data[2] >= 40) {
        object.action_data[0] = 2;
    }
}

__forceinline bool IsRushSpell(const Object& object, short sequence) {
    return (object.fighter->action == 610 || object.fighter->action == 660) &&
           object.fighter->sequence == sequence;
}

__forceinline void RushGlow(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    const float x = object.fighter->position.x + object.direction * 50;
    const float y = object.fighter->position.y + 115;
    object.direction = object.fighter->direction;
    object.position.y = y;
    object.position.x = x;
}

__forceinline void RushTrail(Object& object, short id = 860) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = static_cast<float>(RandomRange(5));
    args[1] += 3;
    args[2] = 2;
    object.Spawn(id, object.position.x + RandomRange(100) - 50,
                 object.position.y + RandomRange(200) - 100, object.direction, 1, args, 3);
    if (!object.fighter->hit_stop && object.sequence_time % 5 == 0) {
        args[2] = 1;
        object.Spawn(id, object.position.x + object.direction * 165, object.position.y + 115,
                     object.direction, 1, args, 3);
    }
}

__forceinline void CoronaPosition(Object& object, int height = 150) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y + height;
}

__forceinline bool CoronaActive(const Object& object) {
    return object.fighter->action == 211 || object.fighter->action == 212 ||
           object.fighter->action == 200 || object.fighter->action == 202 ||
           object.fighter->action == 214 || object.fighter->action == 217;
}

__forceinline bool CoronaExpired(const Object& object) {
    return object.fighter->hp <= 0 || object.opponent->hp <= 0 ||
           object.collision_limit <= 0 || object.action_data[2] >= 600;
}

__forceinline void CoronaRay(Object& object, short id = 861) {
    if (object.sequence_time % 5 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), 0, 5};
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline void CoronaParticles(Object& object, short id) {
    CoronaRay(object, id);
    if (id == 866 && object.sequence_time % 6 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(5));
        args[1] += 5;
        args[2] = 10;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
    if (object.sequence_time % 4 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(10));
        args[1] += 10;
        args[2] = 4;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline void CoronaBurst(Object& object) {
    CoronaParticles(object, 861);
    if (object.sequence_time % 18 == 0) {
        float args[] = {0, 0.4f, 7};
        object.Spawn(861, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.CheckGraze(0);
    object.CheckCancel(0);
    CoronaPosition(object);
    ++object.action_data[2];
    if (object.collision && ++object.action_data[1] >= 10) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline void CoronaSpark(Object& object) {
    if (object.linked_parent) {
        object.action_values[1] = object.linked_parent->position.x;
        object.action_values[2] = object.linked_parent->position.y;
    }
    object.action_values[0] += 10;
    object.scale.x += 0.05f;
    object.position.x = object.action_values[1] + object.direction *
                        (Cos(-object.parameters[0]) * object.action_values[0]);
    object.position.y = object.action_values[2] +
                        Sin(-object.parameters[0]) * object.action_values[0];
}

__forceinline void Brighten(Object& object) {
    if (object.channels.alpha <= 245) {
        object.channels.alpha += 10;
        object.channels.blue += 10;
        object.channels.green += 10;
    } else {
        object.channels.alpha = 255;
        object.channels.blue = 255;
        object.channels.green = 255;
    }
}

__forceinline bool CoronaFlicker(Object& object) {
    if (object.sequence_time % 4 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
    if (object.action_data[0]) {
        return FadeToRed(object, 10);
    }
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    FollowParent(object);
    if (object.linked_parent->sequence == 1) {
        Brighten(object);
    } else if (object.channels.alpha < 10) {
        object.channels.alpha = 0;
        object.channels.blue = 0;
        object.channels.green = 0;
    } else {
        ReduceChannels(object, 10);
    }
    return true;
}

__forceinline void PullToSun(Object& object) {
    object.action_values[2] = std::fabs(object.position.x - object.opponent->position.x) / 50;
    if (object.action_values[2] >= 7) {
        object.action_values[2] = 7;
    }
    if (object.action_values[2] <= -7) {
        object.action_values[2] = -7;
    }
    object.fighter->recoil_x = object.action_values[2];
    if ((object.opponent->position.x > object.position.x && object.opponent->direction == 1) ||
        (object.opponent->position.x < object.position.x && object.opponent->direction == -1)) {
        object.fighter->recoil_x = -object.action_values[2];
    }
}

__forceinline void SunVolley(Object& object) {
    if (object.sequence_time % 60 == 0 && object.action_data[1] < 4) {
        float args[3];
        args[1] = 6;
        args[2] = 8;
        for (float i = 0; i < 30; ++i) {
            args[0] = i * 12;
            object.Spawn(862, object.position.x + object.direction * (Cos(-args[0]) * 100),
                         object.position.y + Sin(-args[0]) * 100, object.direction, 1, args, 3);
        }
        ++object.action_data[1];
    }
    PullToSun(object);
}

__forceinline void SunEruption(Object& object) {
    float args[] = {-90, 45, 0};
    object.Spawn(862, object.position.x, object.position.y - 300, object.direction, 1, args, 3);
    args[2] = 6;
    object.Spawn(862, object.position.x, object.position.y, object.direction, -1, args, 3);
    for (float i = 0; i < 10; ++i) {
        args[0] = i * 36;
        args[1] = 25;
        args[2] = 7;
        object.Spawn(862, object.position.x, object.position.y, object.direction,
                     1 - 2 * (Sin(args[0]) > 0), args, 3);
    }
}

__forceinline bool FadeFlare(Object& object, int amount) {
    if (!Fade(object, amount)) {
        return false;
    }
    object.channels.green -= amount;
    object.channels.blue -= amount;
    return true;
}

__forceinline bool SunWave(Object& object) {
    object.scale.x += object.action_values[0];
    object.action_values[0] *= 0.98f;
    if (object.action_values[0] < 0.01f) {
        object.action_values[0] = 0.01f;
    }
    object.scale.y = object.scale.x;
    return FadeToRed(object, 4);
}

__forceinline bool SunFragment(Object& object) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= 0.98f;
    object.scale.y = object.scale.x += 0.01f;
    if (!FadeToRed(object, 6)) {
        return false;
    }
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.98f;
    object.action_values[1] += 0.5f;
    object.speed.y += object.action_values[1];
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.2f;
    return true;
}

__forceinline bool HoldPlasma(Object& object) {
    if (object.fighter->action >= 600 && object.fighter->action <= 689 &&
        (object.fighter->action != 613 || object.fighter->sequence == 0)) {
        object.action_data[0] = 2;
        return false;
    }
    if (object.sequence_time % 60 == 0) {
        object.fighter->PlayCharacterSound(115);
    }
    object.direction = object.fighter->direction;
    const float facing = object.direction;
    object.position.x = object.fighter->position.x + facing * object.action_values[0];
    object.position.y = object.fighter->position.y + 135;
    object.action_values[0] += object.parameters[1];
    object.parameters[1] -= 0.5f;
    if (object.parameters[1] < 0) {
        object.parameters[1] = 0;
    }
    if (object.sequence_time % 20 == 0) {
        float args[] = {0, 0.2f, 3};
        object.Spawn(863, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.CheckGraze(0);
    if (object.collision && ++object.action_data[1] >= 7) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
    if (object.collision_limit <= 0 || object.sequence_time >= 180) {
        object.action_data[0] = 2;
        return false;
    }
    return true;
}

__forceinline bool CoronaLayer(Object& object, bool fast = false) {
    CoronaPosition(object, fast ? 125 : 150);
    if (object.scale.x < 2) {
        object.scale.y = object.scale.x += 0.02f;
    }
    object.rotation.z -= fast ? 20 : 10;
    object.rotation.x += fast ? 2 : 1;
    object.rotation.x += fast ? 2.5f : 1.25f;
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    if (object.linked_parent->action_data[0] && !FadeToRed(object, 10)) {
        return false;
    }
    return true;
}

__forceinline bool CoronaDebris(Object& object) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.97f;
    if (object.sequence_time >= 15) {
        object.scale.y = object.scale.x *= 0.98f;
        if (!FadeToRed(object, 10)) {
            return false;
        }
    }
    Move(object);
    return true;
}

__forceinline bool CanDetonate(const Object& object) {
    return object.fighter->action <= 10 ||
           (object.fighter->action >= 200 && object.fighter->action <= 599 &&
            object.fighter->action != 510 && object.fighter->action != 511);
}

__forceinline bool SupernovaShadow(Object& object) {
    if (!object.action_data[0]) {
        Brighten(object);
        if (object.linked_parent) {
            object.position.x = object.linked_parent->position.x;
            object.position.y = object.GroundHeight();
            if (object.linked_parent->action_data[0] != 2) {
                return true;
            }
        }
        object.action_data[0] = 1;
    } else {
        if (object.channels.alpha < 15) {
            --object.lifetime;
            return false;
        }
        object.scale.y = object.scale.x *= 0.98f;
        object.channels.alpha -= 15;
        object.channels.green -= 15;
        object.channels.blue -= 15;
    }
    return true;
}

__forceinline void CoronaVolley(Object& object) {
    float args[4];
    args[0] = 0;
    args[1] = 0;
    args[2] = 9;
    object.Spawn(866, object.position.x, object.position.y, object.direction, 1, args, 3);
    const float start = static_cast<float>(RandomRange(360));
    args[2] = 8;
    args[3] = static_cast<float>(RandomRange(360));
    for (float i = 0; i < 14; ++i) {
        args[0] = i * 20 + start;
        args[1] = i * 2 + 10;
        object.Spawn(866, object.position.x, object.position.y, object.direction,
                     1 + 2 * (Sin(args[0]) >= 0), args, 4);
    }
}

} // namespace utsuho_objects
