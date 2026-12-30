#pragma once

#include "fighters/patchouli_object_skills.h"
#include <cmath>

namespace patchouli_objects {

__forceinline void AimFire(Object& object) {
    object.NextSequence();
    float target = object.opponent->position.x - Tan(-20) * object.opponent->position.y * -object.direction;
    object.parameters[0] = -Atan2(-object.position.y, (target - object.position.x) * object.direction);
    if (object.parameters[0] >= 60) {
        object.parameters[0] = 60;
    }
    if (object.parameters[0] <= 10) {
        object.parameters[0] = 10;
    }
}

__forceinline void FireShower(Object& object) {
    float args[] = {0, 0, 6};
    object.Spawn(850, object.position.x + 40 - RandomRange(80), object.position.y + 40 - RandomRange(80),
                 object.direction, 1, args, 3);
}

__forceinline void FireExplosion(Object& object) {
    object.fighter->PlayCharacterSound(51);
    object.ShakeCamera(10);
    float args[] = {15, 0, 2};
    object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0;
    args[1] = 0;
    args[2] = 3;
    object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (int i = 0; i < 16; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(25) + 5.0f;
        args[2] = 4;
        object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    for (int angle = 0; angle < 360; angle += 45) {
        args[0] = static_cast<float>(angle + RandomRange(40));
        args[1] = 22;
        args[2] = 5;
        object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void SpellImpact(Object& object) {
    object.speed.y = object.speed.x = 0;
    object.SetFrame(1);
    object.scale.y = object.scale.x = 2;
    float args[3];
    args[2] = 3;
    for (int i = 0; i < 2; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomStep(20, 0.1f) + 4;
        object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool Orbit(Object& object, int ring) {
    if (!object.action_data[0]) {
        object.scale.x += 0.1f;
        if (object.scale.x >= 1) {
            object.scale.x = 1;
        }
        object.scale.y = object.scale.x;
        if (object.fighter->action == 602 && object.fighter->sequence == 1) {
            if (ring == 0) {
                object.position.x = object.fighter->position.x;
                object.position.y = object.fighter->position.y + 100;
            } else if (ring == 1) {
                object.position.x = object.fighter->position.x +
                    Cos(object.sequence_time * 6.0f - object.parameters[0]) * 150 * object.direction;
                object.position.y = object.fighter->position.y + 100 +
                    Sin(object.sequence_time * 6.0f - object.parameters[0]) * 150;
            } else {
                object.position.x = object.fighter->position.x +
                    Cos(-object.parameters[0] - object.sequence_time * 9.0f) * object.parameters[1] * object.direction;
                object.position.y = object.fighter->position.y + 100 +
                    Sin(-object.parameters[0] - object.sequence_time * 9.0f) * object.parameters[1];
            }
        } else {
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1) {
        object.scale.y = object.scale.x -= 0.1f;
        if (object.scale.x <= 0) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline void ChargeSun(Object& object) {
    object.position.x = object.fighter->position.x + object.fighter->direction * 20;
    if (object.sequence_time % 5 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), 12, 5};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 3 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(200) + 60.0f, 6};
        object.SpawnChild(853, object.position.x + Cos(-args[0]) * args[1] * object.direction,
                          object.position.y + Sin(-args[0]) * args[1], object.direction, 1, args, 3);
    }
    object.position.y += 0.5f;
}

__forceinline void SunRays(Object& object) {
    object.fighter->PlayCharacterSound(54);
    object.NextSequence();
    object.collision_limit = 99;
    object.collision = AttackObject::kNoContact;
    float args[3];
    for (float i = 0; i < 3; ++i) {
        args[0] = i * 120 + RandomRange(40);
        args[1] = 0;
        args[2] = 4;
        object.SpawnChild(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    for (float i = 0; i < 4; ++i) {
        args[0] = i * 90 + RandomRange(45) + 160;
        args[1] = 1;
        args[2] = 4;
        object.SpawnChild(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void Sun(Object& object) {
    object.scale.y = object.scale.x = (1 - object.action_values[0]) * 25 + 1;
    object.action_values[0] *= 0.95f;
    object.SetExtraBox(static_cast<int>(-70 * object.scale.x), static_cast<int>(70 * object.scale.x),
                       static_cast<int>(70 * object.scale.x), static_cast<int>(-70 * object.scale.x),
                       0, 0, 0);
    object.CheckGraze(0);
    if (object.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(40) + 20.0f, 2};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(15) + 10.0f, 7};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 15 == 0) {
        float args[] = {0, 0, 3};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.collision) {
        Cooldown(object, 1, 3);
    }
    if (object.channels.alpha >= 196) {
        object.channels.alpha -= 8;
        object.channels.green -= 8;
        object.channels.blue -= 8;
    } else {
        object.channels.alpha = 196;
        object.channels.green = 196;
        object.channels.blue = 196;
    }
    if (object.fighter->action == 603 && object.fighter->sequence == 1) {
        object.position.x = object.fighter->position.x + object.fighter->direction * 20;
    } else {
        object.action_data[0] = 1;
    }
}

__forceinline void SunRay(Object& object) {
    object.scale.y = (1 - object.action_values[1]) * object.action_values[0];
    object.action_values[1] *= 0.9f;
    if (object.linked_parent) {
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y;
        if (object.linked_parent->action_data[0] == 1) {
            object.action_data[0] = 1;
        }
    } else {
        object.action_data[0] = 1;
    }
}

__forceinline void SunSpark(Object& object) {
    object.position.x = object.linked_parent->position.x +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.linked_parent->position.y +
                        Sin(-object.parameters[0]) * object.parameters[1];
    object.parameters[1] *= 0.95f;
    if (!object.action_data[0]) {
        if (object.channels.alpha <= 235) {
            object.channels.alpha += 20;
            object.channels.green += 20;
            object.channels.blue += 20;
        } else {
            object.channels.alpha = 255;
            object.channels.green = 255;
            object.channels.blue = 255;
        }
        if (object.sequence_time >= 30) {
            object.action_data[0] = 1;
        }
    }
}

__forceinline void WaterRing(Object& object) {
    object.scale.y = object.scale.x = (1 - object.action_values[0]) * 2;
    object.action_values[0] *= 0.97f;
    if (object.action_values[0] <= 0.01f) {
        object.action_values[0] = 0;
    }
    object.FollowSource(0, 0);
    if (object.fighter->sequence == 1 || object.fighter->sequence == 2) {
        if (object.sequence_time % 10 == 0) {
            float args[3];
            args[2] = 4;
            if (object.action_data[1] % 2 == 0) {
                args[0] = 0;
                args[1] = 150;
                object.SpawnChild(854, object.position.x, object.position.y, 1, 1, args, 3);
            } else {
                args[0] = 0;
                args[1] = 250;
                object.SpawnChild(854, object.position.x, object.position.y, -1, 1, args, 3);
            }
            object.fighter->PlayCharacterSound(56);
            ++object.action_data[1];
        }
        if (object.sequence_time % 20 == 0) {
            float args[] = {static_cast<float>(RandomRange(360)), 0, 3};
            if (object.action_data[2] % 2 == 0) {
                object.SpawnChild(854, object.position.x, object.position.y, object.direction, 1, args, 3);
            } else {
                object.SpawnChild(854, object.position.x, object.position.y, -object.direction, 1, args, 3);
            }
            ++object.action_data[2];
        }
    }
}

__forceinline void WaterJet(Object& object) {
    object.scale.y += 2;
    if (object.scale.y >= 40) {
        object.scale.y = 40;
    }
    object.scale.x += 0.05f;
    if (object.scale.x >= 0.75f) {
        object.scale.x = 0.75f;
    }
    object.SetExtraBox(static_cast<int>(-30 * object.scale.x), static_cast<int>(-32 * object.scale.y),
                       static_cast<int>(30 * object.scale.x), 0, 0, 0, 0);
    object.parameters[0] += 3;
    object.position.x = object.linked_parent->position.x +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.linked_parent->position.y +
                        Sin(-object.parameters[0]) * object.parameters[1] * 0.2f;
    object.layer = static_cast<int>(object.parameters[0]) % 360 > 180 ? -1 : 1;
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (object.collision && ++object.action_data[0] >= 6) {
        object.action_data[0] = 0;
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline void WaterDrop(Object& object) {
    if (object.sequence_time % 2 == 0 && object.position.y <= 960) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomStep(60, 0.1f) + 2, 7};
        object.Spawn(854, object.position.x, object.position.y, object.direction, object.layer, args, 3);
    }
}

__forceinline void WaterRipple(Object& object) {
    object.FollowSource(0, 0);
    object.scale.y = object.scale.x += object.parameters[1];
    object.parameters[1] *= 0.96f;
    if (object.parameters[1] <= 0.05f) {
        object.parameters[1] = 0.05f;
    }
    object.rotation.z += 2;
    if (object.sequence_time % 8 == 0) {
        float args[] = {object.rotation.z, static_cast<float>(object.channels.alpha), 9, object.scale.x};
        object.Spawn(854, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
}

__forceinline void ElementOrbit(Object& object, float radius, float decay) {
    if (Sin(-object.parameters[0]) >= 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
    object.parameters[1] = radius - object.action_values[2] * radius;
    object.action_values[2] *= decay;
    object.position.x = object.fighter->position.x +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.fighter->position.y + 100 +
                        Sin(-object.parameters[0]) * object.parameters[1] * 0.2f;
}

__forceinline bool ElementSkill(const Object& object) {
    return (object.sequence == 0 && object.fighter->action >= 500 && object.fighter->action <= 519) ||
           (object.sequence == 1 && object.fighter->action >= 520 && object.fighter->action <= 539) ||
           (object.sequence == 2 && object.fighter->action >= 540 && object.fighter->action <= 559) ||
           (object.sequence == 3 && object.fighter->action >= 560 && object.fighter->action <= 579) ||
           (object.sequence == 4 && object.fighter->action >= 580 && object.fighter->action <= 599);
}

__forceinline void ElementParticles(Object& object, float* args, int count, float offset) {
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(15) + 10.0f;
        args[2] = object.sequence + offset;
        object.Spawn(855, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ReleaseElement(Object& object) {
    float args[3];
    ElementParticles(object, args, 8, 5);
    // The radial volley overwrites these three slots before the final spawn.
    // Consequently the last projectile appears twice.
    args[0] = 0;
    args[1] = 0.25f;
    args[2] = object.sequence + 10.0f;
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45;
        args[1] = 35;
        args[2] = object.sequence + 15.0f;
        object.Spawn(855, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.Spawn(855, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(60);
    object.channels.alpha = 0;
    object.action_data[1] = 0;
    object.action_data[0] = 2;
}

__forceinline void ElementFlash(Object& object, float speed, bool projectile) {
    float args[3];
    ElementParticles(object, args, projectile ? 4 : 8, projectile ? -10.0f : 5.0f);
    args[0] = 0;
    args[1] = speed;
    args[2] = object.sequence + (projectile ? -5.0f : 10.0f);
    object.Spawn(855, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void ElementTrail(Object& object) {
    object.parameters[1] = 0;
    object.action_data[0] = 1;
    object.TurnTowardOpponent(0, 360, 100);
    if (object.sequence == 15) {
        object.SetTrail(994, 10, 15, 1, kBlendAdd);
    }
    if (object.sequence == 16) {
        object.SetTrail(991, 10, 15, 1, kBlendAdd);
    }
    if (object.sequence == 17) {
        object.SetTrail(993, 10, 15, 1, kBlendAdd);
    }
    if (object.sequence == 18) {
        object.SetTrail(992, 10, 15, 1, kBlendAdd);
    }
    if (object.sequence == 19) {
        object.SetTrail(995, 10, 15, 1, kBlendAdd);
    }
    object.collision_limit = 1;
}

__forceinline void ShieldParticle(Object& object, float* args, short action) {
    object.Spawn(action, object.position.x + Cos(-args[0]) * 60 * object.direction,
                 object.position.y + Sin(-args[0]) * 60, object.direction, 1, args, 3);
}

__forceinline void ShieldRing(Object& object) {
    float args[3];
    for (float i = 0; i < 12; ++i) {
        args[0] = i * 30 + RandomRange(20);
        args[1] = RandomRange(5) + 3.0f;
        args[2] = 2;
        ShieldParticle(object, args, 856);
    }
}

__forceinline void ShieldPulse(Object& object) {
    object.scale.x = Sin(object.sequence_time * 12.0f) * object.action_values[0] + 1;
    object.scale.y = Sin(object.sequence_time * 12.0f + 90) * object.action_values[0] + 1;
    object.scale.x += Sin(object.sequence_time * 3.0f) * 0.1f;
    object.scale.y += Sin(object.sequence_time * 3.0f + 90) * 0.1f;
    if (object.action_values[0] > 0) {
        object.action_values[0] -= 0.025f;
        if (object.action_values[0] < 0) {
            object.action_values[0] = 0;
        }
    }
    if (object.action_data[1] != object.hp) {
        object.action_data[1] = object.hp;
        object.action_values[0] = 0.3f;
    }
}

__forceinline void ShieldBurst(Object& object, float* args, int count) {
    object.action_data[0] = 1;
    for (float i = 0; i < count; ++i) {
        args[0] = i * 90 + RandomRange(60);
        args[1] = RandomRange(5) + 3.0f;
        args[2] = 4;
        ShieldParticle(object, args, 910);
    }
}

__forceinline void ShieldShots(Object& object, float* args, int count, unsigned int range, float speed) {
    for (float i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(range) + speed;
        args[2] = 5;
        ShieldParticle(object, args, 910);
    }
}

__forceinline void ShieldShot(Object& object) {
    object.CheckGraze(0);
    object.CheckCancel(3);
    if (object.scale.x < 1) {
        object.scale.x += 0.5f;
        if (object.scale.x > 1) {
            object.scale.x = 1;
            object.collision_limit = 1;
        }
        object.scale.y = object.scale.x;
    }
    if (object.fighter->hp <= 0 || object.collision) {
        float args[3];
        ShieldBurst(object, args, 4);
    }
    if (object.position.x < 0 || object.position.x > kStageWidth ||
        object.position.y < 0 || object.position.y > 900) {
        float args[3];
        ShieldBurst(object, args, 4);
        switch (g_Difficulty) {
        case 3:
            ShieldShots(object, args, 4, 10, 5);
            break;
        case 2:
            ShieldShots(object, args, 2, 5, 4);
            break;
        }
    }
}

__forceinline void Spiral(Object& object) {
    object.position.x = object.action_values[0] +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.action_values[1] +
                        Sin(-object.parameters[0]) * (object.parameters[1] * 0.15f);
    object.scale.y = object.scale.x = 2 - Cos(static_cast<float>(object.sequence_time * 6));
    object.parameters[0] -= 3;
    object.parameters[1] += object.action_values[2] + 1.7f;
    object.action_values[1] += 2;
    object.action_values[2] *= 0.95f;
}

__forceinline void SpiralVolley(Object& object) {
    int tick = object.sequence_time % 60;
    if (tick == 30 || tick == 33 || tick == 36 || tick == 39 || tick == 42 || tick == 45) {
        float args[3];
        args[0] = 90;
        args[1] = 7 - (object.sequence_time % 60 - 30.0f) * 0.2f;
        args[2] = 4.0f + (object.sequence == 1);
        object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 12.0f + (object.sequence == 1);
        object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
        object.fighter->PlayCharacterSound(0);
    }
    if (object.sequence_time % 60 == 30 || object.sequence_time % 60 == 0) {
        float args[] = {0, 0, 2.0f + (object.sequence == 1)};
        object.SpawnChild(857, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void SpiralBurst(Object& object, bool main) {
    short variant = main ? 1 : 5;
    float args[] = {0, 0, (main ? 8.0f : 6.0f) + (object.sequence == variant)};
    object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (int i = 0; i < (main ? 12 : 4); ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomStep(main ? 50 : 40, 0.1f) + (main ? 5 : 3);
        args[2] = 10.0f + (object.sequence == variant);
        object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void RestoreHealth(Object& object) {
    if (std::fabs(object.fighter->position.x - object.position.x) <= 100) {
        object.fighter->spirit += 10;
        if (object.fighter->hp > 0) {
            object.fighter->hp += 3;
            if (object.fighter->hp > object.fighter->max_hp) {
                object.fighter->hp = object.fighter->max_hp;
            }
            object.fighter->card_gauge += 3;
        }
    }
    if (object.position.x > object.fighter->position.x) {
        object.position.x -= 2;
        if (object.position.x < object.fighter->position.x) {
            object.position.x = object.fighter->position.x;
        }
    }
    if (object.position.x < object.fighter->position.x) {
        object.position.x += 2;
        if (object.position.x > object.fighter->position.x) {
            object.position.x = object.fighter->position.x;
        }
    }
}

__forceinline void SpellDust(Object& object) {
    if (object.sequence_time % 4 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(30) * 0.1f, 4};
        object.Spawn(861, object.position.x + 20 - RandomRange(40), object.position.y + 20 - RandomRange(40),
                     object.direction, 1, args, 3);
    }
}

__forceinline void NextColumn(Object& object) {
    object.fighter->ShakeCamera(5);
    object.fighter->PlayCharacterSound(17);
    float args[] = {-90, 100, 0, object.parameters[3] + 1};
    object.Spawn(862, object.position.x + object.direction * 150, object.GroundHeight() - 512,
                 object.direction, -1, args, 4);
}

__forceinline void ColumnDust(Object& object) {
    if (object.sequence_time % 5 == 0) {
        float args[3];
        args[1] = 3;
        args[2] = 1;
        args[0] = static_cast<float>(RandomRange(360));
        object.Spawn(831, object.position.x + 75 - RandomRange(150), object.GroundHeight(),
                     object.direction, 1, args, 3);
    }
}

__forceinline void SpellChain(Object& object) {
    object.fighter->PlayCharacterSound(65);
    float args[] = {object.parameters[0] - 10, object.parameters[1] + 1, 0, object.parameters[3]};
    object.Spawn(863, object.position.x +
                     (Cos(-args[0]) * 60 + Cos(-object.parameters[3]) * 5) * object.direction,
                 object.position.y + Sin(-args[0]) * 60 + Sin(-object.parameters[3]) * 5,
                 object.direction, 1, args, 4);
}

__forceinline void ChainImpact(Object& object) {
    float args[3];
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(15) + 5.0f;
        args[2] = 2;
        object.Spawn(863, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ChainOrbit(Object& object) {
    object.scale.y = object.scale.x += 0.005f;
    object.parameters[1] += object.action_values[0];
    object.action_values[0] -= 0.85f;
    if (object.action_values[0] <= 1) {
        object.action_values[0] = 1;
    }
    if (object.sequence_time % 4 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(25) * 0.1f + 2, 2};
        object.Spawn(863, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 4 == 0) {
        object.fighter->PlayCharacterSound(65);
        float args[] = {object.parameters[0] + 90, 10, 1};
        object.Spawn(863, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.parameters[0] += object.action_values[1];
    object.action_values[1] += 0.5f;
    if (object.action_values[1] >= 7) {
        object.action_values[1] = 7;
    }
    object.position.x = object.linked_parent->position.x +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.linked_parent->position.y +
                        Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void ChainTrail(Object& object) {
    if (!object.action_data[0]) {
        object.action_data[0] = 1;
        object.parameters[0] += 90;
        object.parameters[1] = 20;
    } else {
        StartMotion(object);
        object.parameters[0] -= 2;
        // A detached trail takes this step in addition to the common movement.
        Move(object);
        object.SetTrailAlpha(static_cast<unsigned char>(object.action_data[2]));
        object.action_data[2] -= 12;
        if (object.action_data[2] <= 0) {
            object.action_data[2] = 0;
        }
    }
}

} // namespace patchouli_objects
