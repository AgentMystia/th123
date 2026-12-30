#pragma once

#include "fighters/butterfly_object_skills.h"

namespace butterfly_objects {

__forceinline void RollRock(CharacterObjectExBase& o) {
    o.parameters[0] += o.action_values[0];
    o.action_values[0] *= 0.99f;
    o.parameters[1] *= 0.99f;
}

__forceinline void SpawnPuff(CharacterObjectExBase& o, short action) {
    float args[3];
    args[0] = 360;
    args[1] = RandomRange(7) + 7.0f;
    args[2] = 2;
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void CloudTrail(CharacterObjectExBase& o, short action) {
    if (o.sequence_time % 2 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(10));
        args[2] = 1;
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    o.CheckGraze(0);
}

__forceinline void AimCloud(CharacterObjectExBase& o) {
    o.position.x = o.opponent->position.x;
    o.position.y = o.opponent->position.y + 100;
}

template <class Object>
__forceinline void CatchTarget(Object& o) {
    AimCloud(o);
    o.channels.alpha = 0;
    o.layer = -1;
    o.SetSequence(4);
    o.fighter->PlayCharacterSound(53);
}

__forceinline void CloudPulse(CharacterObjectExBase& o) {
    AimCloud(o);
    o.scale.x = Sin(static_cast<float>(o.sequence_time * 6)) * 0.25f + 1;
    o.scale.y = Sin(static_cast<float>(o.sequence_time * 6 + 45)) * 0.25f + 1;
}

__forceinline void Brighten(CharacterObjectExBase& o, unsigned char step) {
    if (o.channels.alpha <= 255 - step) {
        o.channels.alpha += step;
    } else {
        o.channels.alpha = 255;
    }
}

// A negative angle keeps a negative remainder. The sprite flips between
// the front and rear layers as it crosses the ends of each half turn.
__forceinline void CloudLayer(CharacterObjectExBase& o, const float& angle) {
    if (angle >= 0) {
        if (static_cast<int>(angle) % 360 >= 180) {
            o.layer = -1;
        } else if (static_cast<int>(angle) % 360 >= 0) {
            o.layer = 1;
        }
    } else {
        if (static_cast<int>(angle) % 360 < -180) {
            o.layer = 1;
        } else {
            o.layer = -1;
        }
    }
}

template <class Object>
__forceinline void DrainTarget(Object& o, int drain, int duration) {
    if (o.opponent->hp <= 0) {
        o.action_data[0] = 1;
    }
    if (o.opponent->hp >= drain + 1) {
        o.opponent->hp -= drain;
    } else if (o.opponent->hp > 0) {
        o.opponent->hp = 1;
    }
    Brighten(o, 20);
    if (o.opponent->hp <= 1 || o.SpawnOnHit(0, 0, 0) || o.sequence_time >= duration ||
        (o.fighter->action >= 600 && o.fighter->action <= 689 &&
         o.fighter->sequence == 0 && o.fighter->frame == 0)) {
        o.action_data[0] = 1;
    }
    if (o.sequence_time % 15 == 0) {
        float args[3];
        args[0] = RandomRange(175) + 100.0f;
        args[1] = RandomRange(150) + 50.0f;
        args[2] = 3;
        o.SpawnChild(852, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void GrowEmitter(CharacterObjectExBase& o) {
    if (o.action_data[0] == 0) {
        o.scale.y = o.scale.x = 1 - o.action_values[0];
        o.action_values[0] *= 0.85f;
        if (o.action_values[0] <= 0.005f) {
            o.action_values[0] = 0;
            o.action_data[0] = 1;
        }
    }
    if (o.action_data[0] == 2) {
        o.scale.y = o.scale.x *= 0.8f;
    }
}

__forceinline void TrackColumn(CharacterObjectExBase& o) {
    if (o.position.x > o.opponent->position.x) {
        o.speed.x -= o.direction * 0.1f;
    }
    if (o.position.x < o.opponent->position.x) {
        o.speed.x += o.direction * 0.1f;
    }
    if (o.speed.x > 2) {
        o.speed.x = 2;
    }
    if (o.speed.x < -2) {
        o.speed.x = -2;
    }
}

__forceinline void CloudRing(CharacterObjectExBase& o) {
    for (float i = 0; i < 8; ++i) {
        float args[] = {i * 45, i * 40 + 40, 3};
        o.SpawnChild(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void CloudDebris(CharacterObjectExBase& o) {
    float args[3];
    for (int i = 0; i < 6; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 5;
        args[2] = 5;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(125) * 0.1f + 5;
        args[2] = 6;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

template <class Object>
__forceinline void BurstCloud(Object& o) {
    o.fighter->PlayCharacterSound(54);
    float args[] = {0, 0, 7};
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 8;
    o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    for (int i = 0; i < 16; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(25) + 7.0f;
        args[2] = 9;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

template <class Object>
__forceinline void ChargeBurst(Object& o) {
    if ((o.fighter->action == 607 || o.fighter->action == 657) && o.fighter->sequence <= 1) {
        if (o.action_data[0] == 0) {
            o.scale.y += 0.1f;
            if (o.scale.y >= 1) {
                o.scale.y = 1;
                if (o.sequence_time >= 20) {
                    o.action_data[0] = 1;
                }
            }
        }
        if (o.action_data[0] == 1) {
            o.scale.x = (1 - o.action_values[0]) * 0.9f + 0.1f;
            o.action_values[0] *= 0.9f;
        }
        o.FollowSource(-20, 0);
    } else {
        o.action_data[0] = 2;
    }
}

template <class Object>
__forceinline void UpdateRoll(Object& o) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    switch (o.sequence) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (o.sequence_time >= 90) {
            --o.lifetime;
            Scatter(o, 850, 3, 4);
            return;
        }
        RollRock(o);
        ObjectSetup::StartMotion(o);
        o.rotation.z = o.parameters[0];
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        SpinDust(o);
        if (!ShrinkDust(o)) {
            --o.lifetime;
            return;
        }
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        o.speed.y = o.speed.x = 0;
        if (!o.linked_parent) {
            --o.lifetime;
            return;
        }
        RockOverlay(o);
        break;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

template <class Object>
__forceinline void FollowEmitter(Object& o, bool limit_time) {
    if ((o.fighter->action == 601 || o.fighter->action == 651) &&
        o.fighter->sequence == 1 && (!limit_time || o.fighter->sequence_time <= 48)) {
        o.FollowSource(105, 146);
    } else {
        o.action_data[0] = 2;
    }
    if (o.sequence_time % 5 == 0) {
        float args[3];
        args[0] = 30.0f - RandomRange(60);
        args[1] = ObjectSetup::RandomStep(40, 0.1f) + 2;
        args[2] = 1;
        o.Spawn(851, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

template <class Object>
__forceinline void UpdateEmitter(Object& o, bool limit_time) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    switch (o.sequence) {
    case 1:
        if (o.position.x > 1480 || o.position.x < -200) {
            --o.lifetime;
            return;
        }
        if (o.collision_limit > 0) {
            o.speed.x += 0.05f;
            o.speed.y = Sin(-o.parameters[0]) * 5 +
                      Sin(static_cast<float>(o.sequence_time * 3)) * o.action_values[1];
        }
        o.CheckGraze(10);
        if (o.collision_limit <= 0) {
            SpawnPuff(o, 851);
            --o.lifetime;
            return;
        }
        break;
    case 2:
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        DriftPuff(o);
        break;
    case 4:
        GrowEmitter(o);
        if (o.action_data[0] <= 1) {
            FollowEmitter(o, limit_time);
        }
        break;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

template <class Object>
__forceinline void UpdateDrain(Object& o, int damage, int duration) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    switch (o.sequence) {
    case 0:
        if (o.position.x > 1480 || o.position.x < -200) {
            --o.lifetime;
            return;
        }
        CloudTrail(o, 852);
        if (o.collision == Object::kHitContact || o.collision == Object::kArmoredHit) {
            CatchTarget(o);
            return;
        }
        if (o.collision_limit <= 0) {
            SpawnPuff(o, 852);
            --o.lifetime;
            return;
        }
        ObjectSetup::StartMotion(o);
        break;
    case 1:
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        ObjectSetup::StartMotion(o);
        o.action_values[0] += 0.2f;
        o.speed.y += o.action_values[1];
        break;
    case 2:
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        ObjectSetup::StartMotion(o);
        Drift(o, o.action_values[0]);
        break;
    case 3:
        o.action_values[0] += o.action_values[1];
        if (o.linked_parent) {
            o.position.x = o.opponent->position.x + Cos(-o.action_values[0]) * o.parameters[0] * o.direction;
            o.position.y = o.opponent->position.y + Sin(-o.action_values[0]) * o.parameters[0] * 0.2f +
                         o.parameters[1];
            CloudLayer(o, o.action_values[0]);
            if (o.sequence_time >= o.action_data[0] || o.linked_parent->action_data[0] == 1) {
                if (!Fade(o, 5)) {
                    --o.lifetime;
                    return;
                }
            } else {
                Brighten(o, 10);
            }
        } else if (!Fade(o, 5)) {
            --o.lifetime;
            return;
        }
        break;
    case 4:
        CloudPulse(o);
        if (o.action_data[0] == 0) {
            DrainTarget(o, damage, duration);
        }
        if (o.action_data[0] == 1) {
            // Both actors overwrite the new width with the unchanged height.
            o.scale.x *= 0.98f;
            o.scale.x = o.scale.y;
            if (!Fade(o, 5)) {
                --o.lifetime;
                return;
            }
        }
        break;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

template <class Object>
__forceinline void UpdateCloudRock(Object& o) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    switch (o.sequence) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (o.sequence_time >= 90) {
            o.parameters[1] += 0.3f;
            if (o.collision_limit <= 0) {
                --o.lifetime;
                Scatter(o, 853, 3, 4);
                return;
            }
            if (OutsideStage(o)) {
                --o.lifetime;
                return;
            }
        } else {
            RollRock(o);
        }
        ObjectSetup::StartMotion(o);
        o.rotation.z = o.parameters[0];
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        SpinDust(o);
        if (!ShrinkDust(o)) {
            --o.lifetime;
            return;
        }
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        o.speed.y = o.speed.x = 0;
        if (!o.linked_parent) {
            --o.lifetime;
            return;
        }
        RockOverlay(o);
        break;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

template <class Object>
__forceinline void UpdateSpellRock(Object& o) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    if (o.sequence <= 3) {
        if (o.fighter->hp <= 0) {
            --o.lifetime;
            Scatter(o, 856, 3, 4);
            return;
        }
        if (o.collision != Object::kNoContact || o.sequence_time >= 180) {
            --o.lifetime;
            Scatter(o, 856, 3, 4);
            return;
        }
        o.parameters[1] += 0.2f;
        ObjectSetup::StartMotion(o);
        o.rotation.z = o.parameters[0];
    }
    if (o.sequence >= 4 && o.sequence <= 7) {
        SpinDust(o);
        if (!ShrinkDust(o)) {
            --o.lifetime;
            return;
        }
    }
    if (o.sequence >= 8 && o.sequence <= 11) {
        o.speed.y = o.speed.x = 0;
        if (!o.linked_parent) {
            --o.lifetime;
            return;
        }
        RockOverlay(o);
    }
    if (o.sequence == 12) {
        if (o.fighter->hp <= 0) {
            --o.lifetime;
            return;
        }
        if (o.sequence_time % 3 == 0) {
            SpawnMote(o, 856, 13, 50);
        }
        if (o.position.x >= g_Camera.right || o.position.x <= g_Camera.left ||
            o.position.y >= g_Camera.top) {
            --o.lifetime;
            SplitRock(o, 856);
            return;
        }
        ObjectSetup::StartMotion(o);
    }
    if (o.sequence == 13) {
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        RisingMote(o);
    }
    if (OutsideStage(o)) {
        --o.lifetime;
        return;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

template <class Object>
__forceinline void UpdateSpellBurst(Object& o, float*& burst_params) {
    if (o.collision == Object::kClashCanceled) {
        --o.lifetime;
        return;
    }
    switch (o.sequence) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (o.fighter->hp <= 0) {
            --o.lifetime;
            return;
        }
        if (o.collision != Object::kNoContact || o.sequence_time >= 180) {
            --o.lifetime;
            Scatter(o, 857, 3, 4);
            return;
        }
        SlowBurstRock(o);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        SpinDust(o);
        if (!ShrinkDust(o)) {
            --o.lifetime;
            return;
        }
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        o.speed.y = o.speed.x = 0;
        if (!o.linked_parent) {
            --o.lifetime;
            return;
        }
        RockOverlay(o);
        break;
    case 12:
        if (o.action_data[0] == 0) {
            if (o.fighter->hp <= 0) {
                o.collision_limit = 0;
                o.action_data[0] = 1;
            }
            o.scale.x += 0.5f;
            if (o.scale.x >= 10) {
                o.scale.x = 10;
            }
            o.scale.y = o.scale.x;
            o.CheckGraze(0);
            o.CheckCancel(3);
            o.SetExtraBox(0, static_cast<int>(o.scale.y * 5), static_cast<int>(o.scale.x * 100),
                        static_cast<int>(o.scale.y * -5), static_cast<short>(o.rotation.z), 0, 0);
        }
        if (o.action_data[0] == 1) {
            o.scale.x *= 0.98f;
            o.scale.y *= 0.85f;
            if (!Fade(o, 10)) {
                --o.lifetime;
                return;
            }
        }
        break;
    case 13:
        o.scale.y = o.scale.x *= 0.98f;
        if (o.scale.x <= 0.55f && !Fade(o, 10)) {
            --o.lifetime;
            return;
        }
        break;
    case 14:
        ChargeBurst(o);
        if (o.action_data[0] == 2) {
            o.scale.x *= 0.9f;
            if (!Fade(o, 10)) {
                --o.lifetime;
                return;
            }
        }
        break;
    case 15:
        ExpandBurst(o, burst_params);
        if (o.sequence_time >= 10 && !Fade(o, 10)) {
            --o.lifetime;
            return;
        }
        break;
    }
    if (o.position.x > 1880 || o.position.x < -600 || o.position.y > 1060 || o.position.y < -100) {
        --o.lifetime;
        return;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

template <class Object>
__forceinline void UpdateCloud(Object& o) {
    if (o.sequence == 1) {
        if (o.action_data[0] == 0) {
            if (o.channels.alpha <= 250) {
                o.channels.alpha += 5;
            } else {
                o.channels.alpha = 255;
                o.collision_limit = 1;
                o.action_data[0] = 1;
            }
        } else {
            o.CheckGraze(0);
            if (o.sequence_time % 3 == 0) {
                SpawnMote(o, 858, 3, 50);
            }
            if (o.collision != Object::kNoContact) {
                ++o.action_data[1];
                if (o.action_data[1] >= 10) {
                    o.action_data[1] = 0;
                    o.collision = Object::kNoContact;
                    o.collision_limit = 1;
                }
            }
        }
        o.parameters[1] -= 2;
        if (o.fighter->hp <= 0 || o.opponent->hp <= 0) {
            o.NextSequence();
            return;
        }
        ++o.action_data[4];
        o.position.x = Cos(o.parameters[0] + o.action_data[4] * 6) * o.parameters[1] * o.direction +
                     o.action_values[0];
        o.position.y = Sin(o.parameters[0] + o.action_data[4] * 6) * o.parameters[1] + o.action_values[1];
        if (o.parameters[1] <= 100) {
            o.NextSequence();
            return;
        }
    }
    if (o.sequence == 2) {
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        o.scale.y = o.scale.x *= 0.94f;
    }
    if (o.sequence == 3) {
        if (!Fade(o, 13)) {
            --o.lifetime;
            return;
        }
        o.scale.y = o.scale.x *= 0.94f;
        o.speed.y += 0.1f;
    }
    ObjectMotion::Move(o);
    ObjectMotion::AdvanceLifetime(o);
}

} // namespace butterfly_objects
