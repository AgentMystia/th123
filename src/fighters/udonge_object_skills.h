#pragma once

#include "fighters/udonge_object_motion.h"

namespace udonge_objects {

__forceinline void Exhaust(Object& object, short id, float sequence, bool angled = false) {
    if (object.sequence_time % (id == 900 ? 4 : 2) == 0) {
        float args[3];
        if (angled) {
            args[0] = object.rotation.z + 180 + RandomRange(14) - 7;
        } else {
            args[0] = object.parameters[0] + 180 + RandomRange(14) - 7;
        }
        args[1] = 10;
        args[2] = sequence;
        object.Spawn(id, object.position.x - object.direction * 35 * Cos(-object.parameters[0]),
                     object.position.y - 35 * Sin(-object.parameters[0]), object.direction,
                     1, args, 3);
    }
}

__forceinline void SeekerBurst(Object& object) {
    object.fighter->PlayCharacterSound(6);
    float args[] = {0, 0, 1};
    if (object.fighter->skill_levels[0] >= 3) {
        args[2] = 8;
    }
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        const float increment = RandomRange(50) * 0.1f;
        args[1] = increment + 15;
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    args[2] = 6;
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 7;
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool TailGlow(Object& object, bool moving, unsigned char fade = 10, float decay = 0.5f) {
    if (moving) {
        Slow(object, decay, 1);
        Move(object);
        // Retail grows the horizontal scale, then immediately restores it
        // from the vertical scale.
        object.scale.x += 0.05f;
        object.scale.x = object.scale.y;
    } else {
        object.rotation.z += 10;
        object.scale.y = object.scale.x += 0.25f;
    }
    if (object.channels.alpha > fade) {
        object.channels.alpha -= fade;
        object.channels.blue -= fade;
        object.channels.green -= fade;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool BlastSpark(Object& object, float decay, int delay) {
    Slow(object, decay, 0.5f);
    if (object.sequence_time >= delay) {
        object.scale.y = object.scale.x *= 0.95f;
        if (!Fade(object, 10)) {
            return false;
        }
    }
    Move(object);
    return true;
}

__forceinline void SplitCluster(Object& object) {
    float args[4];
    args[0] = 0;
    args[1] = 0;
    args[2] = 2;
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 6;
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 7;
    RandomRange(360);
    for (float i = 0; i < 8; ++i) {
        args[0] = object.parameters[0] + i * 45;
        args[1] = object.fighter->skill_levels[4] * 2.5f + 15;
        args[3] = 15;
        object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
}

__forceinline void ClusterBurst(Object& object) {
    object.fighter->PlayCharacterSound(16);
    float args[] = {0, 0, 6};
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0;
    args[1] = 0;
    if (object.fighter->skill_levels[4] <= 1) {
        args[2] = 8;
    } else if (object.fighter->skill_levels[4] <= 3) {
        args[2] = 10;
    } else {
        args[2] = 11;
    }
    object.Spawn(811, object.position.x, object.position.y, object.direction, -1, args, 3);
    args[2] = 9;
    for (int i = 0; i < 4; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 10.0f;
        object.Spawn(811, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline void MineBurst(Object& object, float sequence, bool scatter) {
    float args[] = {0, 0, sequence};
    object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 6;
    object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (sequence == 2) {
        args[2] = 1;
    }
    if (scatter) {
        const float count = object.fighter->skill_levels[8] * 2.0f + 4;
        float i = 0;
        const double limit = count;
        for (; i < limit; ++i) {
            args[0] = static_cast<float>(RandomRange(40));
            args[0] += i * 360 / count;
            args[1] = RandomRange(20) * 0.1f + 6;
            object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
}

__forceinline void RestoreGraze(Object& object) {
    if (object.collision == AttackObject::kGrazed) {
        object.collision = AttackObject::kNoContact;
        ++object.collision_limit;
    }
}

__forceinline bool Mine(Object& object) {
    if (object.SpawnOnHit(0, 3, 8)) {
        --object.lifetime;
        return false;
    }
    if (!object.sequence_time || object.sequence_time == 5 || object.sequence_time == 10) {
        float args[] = {object.parameters[0], 0, 4};
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    Exhaust(object, 812, 7, true);
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
    object.parameters[1] *= 0.94f;
    if (object.parameters[1] <= 0.5f) {
        object.parameters[1] = 0.5f;
    }
    ObjectSetup::StartMotion(object);
    if (object.parameters[3] == 1 && !object.fighter->input.buttons[1]) {
        object.parameters[3] = 0;
    }
    if (object.parameters[3] == 2 && !object.fighter->input.buttons[2]) {
        object.parameters[3] = 0;
    }
    object.action_data[4] = 0;
    if (object.fighter->action >= 500 && object.fighter->action <= 699) {
        if (object.fighter->action != 510 && object.fighter->action != 511) {
            object.action_data[4] = 1;
        } else if (!object.fighter->sequence && !object.fighter->frame) {
            object.action_data[4] = 1;
        }
    }
    if (object.action_data[4] == 1) {
        object.fighter->PlayCharacterSound(2);
        MineBurst(object, 2, false);
        --object.lifetime;
        return false;
    }
    if ((object.sequence_time >= 45 || object.collision) && !object.parameters[3]) {
        object.fighter->PlayCharacterSound(2);
        MineBurst(object, 2, true);
        --object.lifetime;
        return false;
    }
    if (object.sequence_time >= (object.fighter->skill_levels[8] + 6) * 30) {
        MineBurst(object, 2, false);
        --object.lifetime;
        return false;
    }
    Move(object);
    RestoreGraze(object);
    return true;
}

__forceinline void MinePulse(Object& object) {
    const float increment = object.sequence_time % 2 * 0.1f;
    object.scale.y = object.scale.x = increment + 1;
    RestoreGraze(object);
    if (object.collision && object.collision_limit > 0 && ++object.action_data[0] > 5) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline void Aim(Object& object, int x, int y) {
    object.position.x = object.fighter->position.x + object.direction * x;
    object.position.y = object.fighter->position.y + y;
}

__forceinline void Spread(Object& object) {
    for (int i = 0; i < 40; ++i) {
        object.CreateEffect(201, object.position.x + object.direction * i * 30 + RandomRange(15),
                            object.position.y, object.direction, 1);
    }
}

__forceinline bool GroundCone(const Object& object) {
    return object.fighter->action == 525 || object.fighter->action == 526;
}

__forceinline bool AirCone(const Object& object) {
    return object.fighter->action == 527 || object.fighter->action == 528;
}

__forceinline bool Cone(Object& object) {
    if (object.collision) {
        object.collision = AttackObject::kNoContact;
        object.collision_limit = 1;
    }
    if (GroundCone(object) && object.fighter->sequence <= 1) {
        Aim(object, 50, 110);
    } else if (AirCone(object) && object.fighter->sequence <= 1) {
        Aim(object, 50, 140);
    } else {
        object.NextFrame();
        return false;
    }
    if (object.parameters[1] == 0) {
        object.rotation.z = object.fighter->cone_angle;
    } else {
        object.rotation.z = -object.fighter->cone_angle;
    }
    if (GroundCone(object)) {
        Aim(object, 50, 110);
    }
    if (AirCone(object)) {
        Aim(object, 50, 140);
    }
    object.scale.y = Sin(static_cast<float>(object.sequence_time * 10)) * 0.5f + 0.6f;
    return true;
}

__forceinline bool FadeRed(Object& object, unsigned char amount) {
    if (!Fade(object, amount)) {
        return false;
    }
    object.channels.green -= amount;
    object.channels.blue -= amount;
    return true;
}

__forceinline bool Prism(Object& object, short sequence) {
    object.rotation.z += 6;
    if (!object.frame) {
        if (object.SpawnOnHit(0, sequence == 3 ? 0 : 3, sequence == 3 ? 0 : 8)) {
            --object.lifetime;
            return false;
        }
        object.SetExtraBox(sequence == 1 ? static_cast<int>(-20 * object.scale.x) : -20,
                           static_cast<int>(50 * object.scale.x),
                           sequence == 1 ? static_cast<int>(20 * object.scale.x) : 20,
                           static_cast<int>(-50 * object.scale.x),
                           static_cast<short>(object.parameters[0]), 0, 0);
        object.scale.y = object.scale.x += sequence == 1 ? 0.05f : 0.03f;
        if (sequence != 3 && object.sequence_time % (sequence ? 5 : 10) == 0) {
            float args[] = {object.parameters[0], 1, 2, object.scale.x};
            if (object.fighter->skill_levels[9] >= 4) {
                args[2] = 3;
            }
            object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 4);
        }
        object.CheckGraze(0);
        if (sequence == 0) {
            object.CheckCancel(3);
            if (object.collision) {
                object.NextFrame();
            }
        } else if (sequence == 1) {
            if (object.collision) {
                if (object.collision_limit <= 0) {
                    object.NextFrame();
                } else if (++object.action_data[0] > 6) {
                    object.action_data[0] = 0;
                    object.collision = AttackObject::kNoContact;
                }
            }
        } else if (object.collision || object.sequence_time >= 30) {
            object.NextFrame();
            object.collision_limit = 0;
        }
    }
    if (object.frame == 1) {
        if (sequence == 3) {
            object.scale.y = object.scale.x += 0.03f;
        }
        object.parameters[1] -= 0.5f;
        if (object.parameters[1] < 0.5f) {
            object.parameters[1] = 0.5f;
        }
        if (!FadeRed(object, 10)) {
            return false;
        }
    }
    const float border = sequence == 1 ? 300.0f : 100.0f;
    if (object.position.x > kStageWidth + border || object.position.x < -border ||
        object.position.y > 1060 || object.position.y < (sequence == 3 ? -100.0f : -600.0f)) {
        --object.lifetime;
        return false;
    }
    ObjectSetup::StartMotion(object);
    return true;
}

__forceinline bool PulseRing(Object& object) {
    object.scale.y = object.scale.x += 0.02f;
    object.channels.alpha = static_cast<unsigned char>(
        Sin(static_cast<float>(object.sequence_time * 6)) * 255);
    if (object.sequence_time * 6 >= 180) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool IllusionField(Object& object, short id) {
    if (!object.sequence) {
        object.action_values[0] += 5;
        if (object.action_values[0] > 90) {
            object.action_values[0] = 90;
        }
        object.scale.y = object.scale.x = object.parameters[0] * Sin(object.action_values[0]);
        if (object.action_values[0] >= 90) {
            object.NextSequence();
            return false;
        }
    }
    if (object.sequence == 1) {
        if (id != 861 && Square(object.position.x - object.opponent->position.x) +
            Square(object.position.y - (object.opponent->position.y + 100)) <
            Square(object.scale.x * 100)) {
            if (id == 820) {
                object.fighter->fade_time = 3;
            } else {
                object.fighter->image_time = 3;
            }
        }
        if (object.sequence_time % 15 == 0) {
            float args[] = {object.parameters[0], 0, 3};
            object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        if (object.channels.alpha >= 10) {
            object.channels.alpha -= 10;
        } else {
            object.channels.alpha = 0;
        }
        if (id == 861 ? object.fighter->fade_spell_time <= 0 :
            object.sequence_time >= object.parameters[1]) {
            object.NextSequence();
            return false;
        }
        if (id == 911 && g_Difficulty) {
            object.SetVelocity(object.action_values[1], 3);
            Move(object);
        }
    }
    if (object.sequence == 2 && !Fade(object, 10)) {
        return false;
    }
    if (object.sequence == 3 && !PulseRing(object)) {
        return false;
    }
    return true;
}

__forceinline bool Clone(Object& object, bool falling, bool homing) {
    if (!object.fighter->sequence && !object.fighter->frame &&
        (object.fighter->action == 560 || object.fighter->action == 561)) {
        object.action_data[0] = 1;
    }
    if (!object.action_data[0]) {
        if (object.SpawnOnHit(0, 3, 5)) {
            --object.lifetime;
            return false;
        }
        if (homing) {
            if (object.sequence == (falling ? 7 : 5) &&
                (object.action_data[4] == 3 ||
                 (object.action_data[4] >= 4 && object.action_data[1] >= 1))) {
                object.action_data[0] = 1;
            }
        } else if (object.sequence == (falling ? 3 : 1) &&
                   object.frame >= (falling ? 20 : 18)) {
            if (object.channels.alpha >= 10) {
                object.channels.alpha -= 10;
            } else {
                --object.lifetime;
                return false;
            }
        }
        if (falling) {
            object.speed.y -= object.gravity.y;
        }
        Move(object);
    } else {
        if (object.channels.alpha >= 10) {
            object.channels.alpha -= 10;
        } else {
            --object.lifetime;
            return false;
        }
        if (!homing) {
            return false;
        }
    }
    return true;
}

__forceinline bool CloneMissile(Object& object) {
    if (Entered(object, 0)) {
        object.SetTrail(991, 15, 10, 1, kBlendAdd);
    }
    if (object.SpawnOnHit(0, 3, 5)) {
        --object.lifetime;
        return false;
    }
    object.parameters[1] += 0.25f;
    object.TurnTowardOpponent(0, 0.2f, 100);
    object.rotation.z = object.parameters[0];
    ObjectSetup::StartMotion(object);
    if (object.sequence_time % 4 == 0) {
        float ring[] = {object.rotation.z, 0, 3};
        MissilePiece(object, ring);
    }
    Move(object);
    object.CheckGraze(0);
    if (object.collision || object.sequence_time >= 180) {
        object.fighter->PlayCharacterSound(4);
        float args[] = {0, 0, 10};
        object.Spawn(825, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 5;
        MissilePiece(object, args);
        MissilePiece(object, args);
        args[2] = 6;
        MissilePiece(object, args);
        MissilePiece(object, args);
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void FireClone(Object& object, bool falling) {
    object.action_values[2] = falling ? 30.0f : 0.0f;
    float args[3];
    args[0] = object.action_values[2] += RandomRange(9) - 4.0f;
    args[1] = 25;
    args[2] = 8;
    object.Spawn(825, object.position.x + object.direction * 56,
                 object.position.y + (falling ? 100 : 106), object.direction, 1, args, 3);
    args[2] = 1;
    object.Spawn(800, object.position.x + object.direction * 56,
                 object.position.y + (falling ? 100 : 106), object.direction, 1, args, 3);
}

__forceinline bool EndBurst(Object& object, short last) {
    if (object.action_data[4] == 0 && !object.frame_time && object.frame == last - 9) {
        object.SetFrame(last);
        return true;
    }
    if (object.action_data[4] == 1 && !object.frame_time && object.frame == last - 6) {
        object.SetFrame(last);
        return true;
    }
    if (object.action_data[4] <= 3 && !object.frame_time && object.frame == last - 3) {
        object.SetFrame(last);
        return true;
    }
    return false;
}

__forceinline void AimClone(Object& object, int x, int y, float low, float high) {
    object.action_values[2] =
        -Atan2(object.opponent->position.y - object.position.y,
               object.direction * (object.opponent->position.x - object.position.x));
    if (object.action_values[2] < low) {
        object.action_values[2] = low;
    }
    if (object.action_values[2] > high) {
        object.action_values[2] = high;
    }
    float args[] = {object.action_values[2], 5, 9};
    object.Spawn(825, object.position.x + object.direction * x,
                 object.position.y + y, object.direction, 1, args, 3);
    args[2] = 4;
    object.Spawn(801, object.position.x + object.direction * x,
                 object.position.y + y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(3);
}

} // namespace udonge_objects
