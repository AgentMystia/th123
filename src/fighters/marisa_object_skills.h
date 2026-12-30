#pragma once

#include "fighters/marisa_object_motion.h"
#include <cmath>

namespace marisa_objects {

__forceinline void FinishAt(Object& object, short sequence) {
    AdvanceLifetime(object);
    if (Entered(object, sequence)) {
        --object.lifetime;
    }
}

__forceinline void Drift(Object& object, float ratio) {
    object.parameters[1] *= ratio;
    StartMotion(object);
    Move(object);
}

__forceinline bool DimBlue(Object& object, unsigned char amount) {
    if (!Dim(object, amount)) {
        return false;
    }
    object.channels.red -= amount;
    object.channels.green -= amount;
    return true;
}

__forceinline bool FadeBlue(Object& object, unsigned char amount) {
    if (!DimBlue(object, amount)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void Cool(Object& object) {
    if (object.channels.green >= 20) {
        object.channels.green -= 20;
        object.channels.red -= 20;
    }
}

__forceinline bool ScatterDust(Object& object) {
    StartMotion(object);
    Slow(object, 0.5f, 0.5f);
    object.position.x += object.direction * object.speed.x * Cos(-object.parameters[0]);
    object.position.y += object.speed.y * 0.25f * Sin(-object.parameters[0]);
    Grow(object, 0.01f);
    if (!DimAlpha(object, 10)) {
        return false;
    }
    Cool(object);
    return true;
}

__forceinline bool FlaskDust(Object& object) {
    StartMotion(object);
    Slow(object, 0.5f, 0.5f);
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
    Grow(object, 0.01f);
    if (object.channels.alpha < 10) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= 10;
    Cool(object);
    return true;
}

__forceinline void SpreadDust(Object& object, float* args, bool moving) {
    for (int i = 0; i < 6; ++i) {
        args[0] = (RandomU32() % 360) - 180.0f;
        args[1] = (RandomU32() % 50) * 0.1f + 15;
        args[2] = 5;
        if (args[0] < 0) {
            object.action_data[0] = 1;
        } else {
            object.action_data[0] = -1;
        }
        if (moving) {
            object.fighter->Spawn(811, object.position.x + object.direction * object.sequence_time * 20,
                                  object.position.y, object.direction, object.action_data[0], args, 3);
        } else {
            object.fighter->Spawn(820, object.position.x, object.position.y,
                                  object.direction, object.action_data[0], args, 3);
        }
    }
}

__forceinline bool IsBroomSpin(Object& object) {
    return object.fighter->action == 510 || object.fighter->action == 511 ||
           object.fighter->action == 512 || object.fighter->action == 513;
}

__forceinline void BroomContact(Object& object) {
    object.CheckGraze(0);
    if (object.collision) {
        object.fighter->collision = object.collision;
        if (++object.action_data[0] >= 10) {
            object.collision = AttackObject::kNoContact;
            object.action_data[0] = 0;
        }
    }
}

__forceinline bool BroomTip(Object& object, bool active) {
    if (!IsBroomSpin(object)) {
        return false;
    }
    object.position.x = object.fighter->position.x +
                        object.direction * 58 * Cos(-object.fighter->rotation.z - 30);
    object.position.y = object.fighter->position.y + 100 + Sin(-object.fighter->rotation.z - 30) * 58;
    object.rotation.z = object.fighter->rotation.z;
    if (active) {
        if (object.sequence_time % 8 == 0) {
            float args[] = {object.rotation.z + RandomU32() % 20 - 10,
                            static_cast<float>(RandomRange(150) * 0.1f) + 20, 3};
            object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        BroomContact(object);
    }
    if (object.fighter->sequence != 1) {
        return false;
    }
    return true;
}

__forceinline void SpreadTrail(Object& object, short action) {
    float args[] = {RandomRange(30) - 15.0f + object.parameters[0] + 180, RandomRange(15) + 15.0f, 5};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void Scatter(Object& object) {
    object.fighter->PlayCharacterSound(31);
    float args[] = {0, 0, object.fighter->skill_levels[9] >= 3 ? 6.0f : 1.0f};
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
    SpreadDust(object, args, false);
}

__forceinline bool ScatterField(Object& object) {
    if (!object.action_data[1]) {
        object.channels.red = object.channels.green =
            160 - static_cast<char>(Cos(object.sequence_time * 12.0f) * -35);
        if (object.SpawnOnHit(1, 4, 5)) {
            object.action_data[1] = 1;
        }
        if (object.fighter->action >= 530 && object.fighter->action <= 534 &&
            object.fighter->sequence == 0) {
            object.action_data[1] = 1;
        }
        if (object.collision_limit <= 0 ||
            object.sequence_time > (3 + (object.fighter->skill_levels[9] >= 4)) * 20) {
            object.action_data[1] = 1;
            object.channels.red = object.channels.green = 255;
        } else {
            object.CheckGraze(0);
            if (object.collision) {
                if (object.collision == AttackObject::kClashLost) {
                    object.collision_limit = 0;
                }
                if (++object.action_data[0] >= 5) {
                    object.action_data[0] = 0;
                    object.collision = AttackObject::kNoContact;
                }
            }
        }
    } else {
        object.collision_limit = 0;
        object.scale.y = object.scale.x += 0.02f;
        if (object.channels.alpha <= 10) {
            --object.lifetime;
            return false;
        }
        object.channels.alpha -= 10;
        Cool(object);
    }
    return true;
}

__forceinline void Shatter(Object& object, int count) {
    for (int i = 0; i < count; ++i) {
        object.CreateEffect(201, object.position.x, object.position.y, object.direction, 1);
    }
}

__forceinline void BottleTrail(Object& object) {
    float args[] = {static_cast<float>(RandomU32() % 360), 5, static_cast<float>(RandomU32() % 4)};
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void BottleSmoke(Object& object) {
    object.CreateEffect(127, object.position.x, object.position.y, object.direction, -1);
    object.CreateEffect(127, object.position.x, object.position.y, -object.direction, -1);
}

__forceinline void BottleRing(Object& object, float* args, bool moving) {
    for (float i = 0; i < 12; ++i) {
        args[0] = i * 30 + RandomRange(30);
        args[1] = static_cast<float>(RandomRange(50) * 0.1f) + 15;
        args[2] = 5;
        char layer = 1 - 2 * (Sin(-args[0]) > 0);
        if (moving) {
            object.fighter->Spawn(820, object.position.x + object.direction * object.sequence_time * 20,
                                  object.position.y, object.direction, layer, args, 3);
        } else {
            object.Spawn(820, object.position.x, object.position.y, object.direction, layer, args, 3);
        }
    }
}

__forceinline void BottleImpact(Object& object) {
    object.speed.x = 0;
    object.speed.y = 0;
    float args[] = {0, 0, 4};
    BottleSmoke(object);
    args[2] = 8;
    if (object.fighter->skill_levels[2] >= 1) {
        args[2] = 9;
    }
    if (object.fighter->skill_levels[2] >= 3) {
        args[2] = 10;
    }
    object.fighter->Spawn(820, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 6;
    object.fighter->Spawn(820, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(8);
    BottleRing(object, args, false);
}

// The two blasts are mirrored. Both particle rings use the forward offset.
__forceinline void BottleBurst(Object& object, float* args, int distance, bool left) {
    args[0] = 0;
    args[1] = 0;
    args[2] = 4;
    if (distance) {
        object.fighter->Spawn(820, object.position.x + (left ? -distance : distance),
                              object.position.y, object.direction, 1, args, 3);
    } else if (left) {
        object.fighter->Spawn(820, object.position.x - object.direction * object.sequence_time * 20,
                              object.position.y, object.direction, 1, args, 3);
    } else {
        object.fighter->Spawn(820, object.position.x + object.direction * object.sequence_time * 20,
                              object.position.y, object.direction, 1, args, 3);
    }
    args[2] = 6;
    if (distance) {
        object.fighter->Spawn(820, object.position.x + (left ? -distance : distance),
                              object.position.y, object.direction, 1, args, 3);
    } else if (left) {
        object.fighter->Spawn(820, object.position.x - object.direction * object.sequence_time * 20,
                              object.position.y, object.direction, 1, args, 3);
    } else {
        object.fighter->Spawn(820, object.position.x + object.direction * object.sequence_time * 20,
                              object.position.y, object.direction, 1, args, 3);
    }
    object.fighter->PlayCharacterSound(!distance && left ? 1 : 8);
    BottleRing(object, args, true);
}

__forceinline void BurstPair(Object& object, int distance) {
    float args[3];
    BottleBurst(object, args, distance, distance != 0);
    BottleBurst(object, args, distance, distance == 0);
}

__forceinline bool BottleBlast(Object& object) {
    if (object.frame >= 2) {
        Shrink(object, 0.9f);
        if (object.channels.alpha < 10) {
            return false;
        }
        if (object.frame_time > 10) {
            object.channels.alpha -= 10;
            Cool(object);
        }
    } else {
        if (object.collision == AttackObject::kGrazed) {
            object.collision = AttackObject::kNoContact;
            ++object.collision_limit;
        }
        if (object.collision && ++object.action_data[2] > 10) {
            object.action_data[2] = 0;
            object.collision = AttackObject::kNoContact;
        }
        Flicker(object, 1);
    }
    return true;
}

__forceinline bool BottleDust(Object& object) {
    StartMotion(object);
    object.parameters[1] *= 0.95f;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
    }
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
    Grow(object, 0.01f);
    if (!DimAlpha(object, 4)) {
        return false;
    }
    if (object.channels.green >= 4) {
        object.channels.green -= 4;
        object.channels.red -= 4;
    }
    return true;
}

__forceinline bool DimBottleFlash(Object& object) {
    Grow(object, 0.4f);
    if (!DimAlpha(object, 30)) {
        return false;
    }
    object.channels.red -= 30;
    object.channels.green -= 30;
    return true;
}

__forceinline bool BottleFlash(Object& object) {
    if (!DimBottleFlash(object)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool BottleAura(Object& object) {
    object.rotation.z += 2;
    if (!object.action_data[0]) {
        if (object.channels.alpha <= 235) {
            object.channels.alpha += 20;
        } else {
            object.channels.alpha = 255;
        }
        if (object.fighter->action == 542 || object.fighter->action == 543) {
            if (object.fighter->sequence <= 1 ||
                (object.fighter->sequence == 2 && object.fighter->frame <= 3)) {
                object.position.x = object.fighter->position.x;
                object.position.y = object.fighter->position.y;
            } else {
                object.action_data[0] = 1;
            }
        } else {
            object.action_data[0] = 1;
        }
    } else if (!DimAlpha(object, 15)) {
        return false;
    }
    return true;
}

__forceinline bool Erupt(Object& object) {
    int last = 2;
    if (object.fighter->skill_levels[6] >= 2) {
        last = 3;
    }
    if (object.fighter->skill_levels[6] >= 4) {
        ++last;
    }
    if (object.sequence_time % 6 == 0 && object.action_data[0] <= last) {
        object.fighter->PlayCharacterSound(27);
        float args[] = {5, 9};
        if (object.fighter->skill_levels[6] >= 2) {
            args[1] = 11;
        }
        if (object.fighter->skill_levels[6] >= 3) {
            args[1] = 13;
        }
        if (object.fighter->skill_levels[6] >= 4) {
            args[1] = 18;
        }
        object.Spawn(821, object.position.x + object.direction * object.sequence_time * 20,
                     object.position.y, object.direction, 1, args, 2);
        ++object.action_data[0];
    }
    if (object.action_data[0] > last) {
        return false;
    }
    return true;
}

__forceinline bool RisingFlame(Object& object) {
    object.speed.y -= 0.15f;
    if (object.frame == 1) {
        object.speed.y *= 0.95f;
    }
    if (object.speed.y <= 0.5f) {
        object.speed.y = 0.5f;
    }
    object.scale.y = object.scale.x = 0.9f - object.sequence_time % 3 * 0.1f;
    object.CheckGraze(0);
    if (object.sequence_time >= 15) {
        object.speed.y -= 0.2f;
        if (object.speed.y <= 0.5f) {
            object.speed.y = 0.5f;
        }
        object.collision_limit = 0;
        if (!DimBlue(object, 10)) {
            return false;
        }
    }
    if (object.sequence_time % 3 == 0 && object.sequence_time < 20) {
        float args[] = {6};
        object.Spawn(821, object.position.x + RandomRange(60) - 30, object.position.y + RandomRange(60) - 30,
                     object.direction, 1, args, 1);
    }
    object.position.y += object.speed.y;
    return true;
}

// A matching anchor on Marisa's current frame can bat the flask away.
__forceinline void StrikeFlask(Object& object, short strength, int horizontal, int vertical) {
    Marisa* fighter = object.fighter;
    if (fighter->attack_frame->unknown_a0[0] == strength &&
        std::fabs(fighter->position.x + fighter->direction * fighter->attack_frame->anchor_x -
                  object.position.x) <= 100 &&
        std::fabs(fighter->position.y - fighter->attack_frame->anchor_y - object.position.y) <= 100) {
        object.action_data[4] = 20;
        object.speed.x = static_cast<float>(object.fighter->direction * object.direction * horizontal);
        object.speed.y = static_cast<float>(vertical);
        object.fighter->PlayCommonSound(strength);
        object.CreateEffect(strength, object.position.x, object.position.y, object.direction, 1);
    }
}

__forceinline void CheckFlask(Object& object) {
    if (!object.action_data[4]) {
        StrikeFlask(object, 1, 3, 6);
        StrikeFlask(object, 2, 5, 9);
        StrikeFlask(object, 3, 8, 12);
    } else if (--object.action_data[4] < 0) {
        object.action_data[4] = 0;
    }
}

__forceinline void ReflectFlask(Object& object) {
    object.fighter->PlayCharacterSound(37);
    object.speed.x *= -0.8f;
}

__forceinline void BounceFlask(Object& object, bool spell) {
    if (object.position.y > object.GroundHeight()) {
        object.speed.y -= 0.35f;
    } else {
        if (object.speed.x > 0) {
            object.speed.x -= 0.1f;
            if (object.speed.x < 0) {
                object.speed.x = 0;
            }
        }
        if (object.speed.x < 0) {
            object.speed.x += 0.1f;
            if (object.speed.x > 0) {
                object.speed.x = 0;
            }
        }
    }
    if (object.speed.y < 0 && object.position.y < object.GroundHeight()) {
        if (object.speed.y > -2) {
            object.fighter->PlayCharacterSound(37);
            object.speed.y = 0;
        } else {
            object.fighter->PlayCharacterSound(37);
            object.speed.x *= 0.85f;
            object.speed.y *= -0.8f;
        }
    }
    if (object.direction > 0) {
        if (object.position.x > kStageWidth && object.speed.x > 0) {
            ReflectFlask(object);
        }
        if (object.position.x < 0 && object.speed.x < 0) {
            ReflectFlask(object);
        }
    }
    if (object.direction < 0) {
        if (object.position.x > kStageWidth && object.speed.x < 0) {
            ReflectFlask(object);
        }
        if (object.position.x < 0 && object.speed.x > 0) {
            ReflectFlask(object);
        }
    }
    if (object.sequence_time >= 120) {
        if (object.render_mode == kNormal) {
            object.render_mode = kColor;
        }
        object.mode_color.red = static_cast<unsigned char>((object.sequence_time - 120) * 4);
        if (spell && object.sequence_time >= 184) {
            object.mode_color.red = 255;
        }
        object.mode_color.blue = object.mode_color.red;
        object.mode_color.green = object.mode_color.red;
    }
}

__forceinline void FlaskBurst(Object& object) {
    object.speed.x = 0;
    object.speed.y = 0;
    float args[] = {0, 0, 4};
    BottleSmoke(object);
    args[2] = 1;
    object.fighter->Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.fighter->Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(8);
    args[2] = 2;
    for (int i = 0; i < 6; ++i) {
        args[0] = (RandomU32() % 360) - 180.0f;
        args[1] = (RandomU32() % 50) * 0.1f + 25;
        if (args[0] < 0) {
            object.action_data[0] = 1;
        } else {
            object.action_data[0] = -1;
        }
        object.fighter->Spawn(822, object.position.x, object.position.y, object.direction,
                              object.action_data[0], args, 3);
    }
}

template<short first, bool beam>
__forceinline bool StreamCharge(Object& object, const short& action) {
    const int offset = beam ? 50 : 0;
    const short end = beam ? 3 : 4;
    Marisa* fighter = object.fighter;
    if (action == first || action == first + 1) {
        if (fighter->sequence >= end) {
            return false;
        }
        if (fighter->sequence == 1) {
            object.position.x = fighter->position.x - object.direction * 24;
            object.position.y = fighter->position.y + 95;
        }
        if (fighter->sequence == 2) {
            if (fighter->frame == 0) {
                object.position.x = fighter->position.x - object.direction * 12;
                object.position.y = fighter->position.y + 80;
            }
            if (fighter->frame == 1) {
                FollowFighter(object, 18, 80);
            }
            if (fighter->frame == 2) {
                FollowFighter(object, offset + 36, 85);
            }
            if (fighter->frame >= 3) {
                FollowFighter(object, offset + 38, 85);
            }
        }
        if (fighter->sequence == 3) {
            FollowFighter(object, offset + 38, 85);
        }
    }
    if (fighter->action == first + 2 || fighter->action == first + 3) {
        if (fighter->sequence >= end) {
            return false;
        }
        if (fighter->sequence == 1) {
            object.position.x = fighter->position.x - object.direction * 23;
            object.position.y = fighter->position.y + 107;
        }
        if (fighter->sequence == 2) {
            if (fighter->frame == 0) {
                object.position.x = fighter->position.x - object.direction * 21;
                object.position.y = fighter->position.y + 96;
            }
            if (fighter->frame == 1) {
                FollowFighter(object, 15, 95);
            }
            if (fighter->frame == 2) {
                FollowFighter(object, offset + 45, 105);
            }
            if (fighter->frame >= 3) {
                FollowFighter(object, offset + 47, 103);
            }
        }
        if (fighter->sequence == 3) {
            FollowFighter(object, offset + 47, 103);
        }
    }
    object.scale.y = object.scale.x = object.sequence_time % 2 * 0.2f + 0.9f;
    return true;
}

__forceinline bool FanStar(Object& object, bool outer) {
    if (!object.sequence_time) {
        object.SetTrail(989, 5, 30, 1, kBlendAdd);
    }
    object.speed.x = object.parameters[0] -= 1.5f;
    object.speed.y = Cos(object.action_values[0]) * object.parameters[1];
    object.action_values[0] += 10;
    if (object.action_values[0] > 180) {
        object.speed.x = 0;
        object.speed.y = 0;
        object.channels.alpha = 0;
        if (object.action_values[1] >= 20) {
            object.SetTrailAlpha(static_cast<unsigned char>(object.action_values[1]));
            object.action_values[1] -= 20;
        } else {
            --object.lifetime;
            return false;
        }
    } else if (outer) {
        if (object.fighter->action > 49 && object.fighter->action < 150) {
            Shatter(object, 4);
            --object.lifetime;
            return false;
        }
    } else if (object.SpawnOnHit(0, 0, 4)) {
        --object.lifetime;
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool FanField(Object& object) {
    if (object.scale.x < 1) {
        object.scale.x += 0.2f;
        if (object.scale.x >= 1) {
            object.scale.x = 1;
            object.collision_limit = 4;
        }
        object.scale.y = object.scale.x;
    } else {
        object.CheckGraze(0);
        if (object.collision) {
            if (object.collision == AttackObject::kClashLost) {
                object.collision_limit = 0;
            }
            if (object.action_data[0] < 3) {
                ++object.action_data[0];
            } else {
                object.action_data[0] = 0;
                object.collision = AttackObject::kNoContact;
            }
        }
        if (object.sequence_time >= 45 || object.collision_limit <= 0) {
            object.collision_limit = 0;
            if (!DrainAlpha(object, 10)) {
                return false;
            }
        } else {
            float args[] = {static_cast<float>(RandomRange(360)),
                            static_cast<float>(RandomRange(250) * 0.01f) + 10, 5};
            object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    return true;
}

__forceinline void FanBurst(Object& object) {
    object.fighter->PlayCharacterSound(35);
    float args[] = {0, 0, 1};
    object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.Spawn(827, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45;
        args[1] = 8;
        args[2] = 7;
        object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool FanRay(Object& object) {
    if (!object.action_data[0]) {
        if (object.SpawnOnHit(0, 0, 4)) {
            --object.lifetime;
            return false;
        }
        object.parameters[1] *= 0.98f;
        object.CheckGraze(5);
        if (object.sequence_time <= 10) {
            if (object.sequence_time == 10) {
                object.collision_limit = 1;
            }
        } else {
            if (object.collision_limit <= 0 || object.sequence_time >= object.action_data[1]) {
                object.collision_limit = 0;
                object.action_data[0] = 1;
                return false;
            }
        }
    } else {
        object.parameters[1] *= 0.92f;
        object.scale.y = object.scale.x *= 0.95f;
        if (!DrainAlpha(object, 10)) {
            return false;
        }
        object.channels.blue -= 10;
        object.channels.red -= 10;
    }
    StartMotion(object);
    Move(object);
    return true;
}

__forceinline void MoveSpark(Object& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
}

} // namespace marisa_objects
