#include "fighters/character_object.h"

#include "battle/character.h"
#include "battle/info_manager.h"
#include "core/math.h"
#include "core/random.h"

#include <cmath>

bool CharacterObjectExBase::CheckGraze(int limit) {
    if (collision == kGrazed) {
        ++graze_count;
        if (limit > 0 && graze_count >= limit) {
            return true;
        }
        ++collision_limit;
        collision = kNoContact;
    }
    return false;
}

namespace {

typedef CharacterObjectExBase Object;

// Keep the read and write together. The same operation updates the sprite's
// spin and the expanding counter scale.
__forceinline float Accumulate(float& current, const float& change) {
    current += change;
    return current;
}

// The burst and the weight share a spin and speed decay. Their vertical
// displacement is applied at different points in the two update paths.
__forceinline void Drift(Object& object, float& spin, float* parameters) {
    object.scale.y = object.scale.x += 0.005f;
    Accumulate(object.rotation.z, spin);
    spin *= 0.98f;
    parameters[1] *= 0.97f;
    object.SetVelocity(object.parameters[0], object.parameters[1]);
}

__forceinline CharacterEx* Source(Object& object) {
    return static_cast<CharacterEx*>(object.source);
}

__forceinline void Move(Object& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y;
}

__forceinline void AdvanceLifetime(Object& object) {
    if (object.Advance()) {
        --object.lifetime;
    }
}

__forceinline void UpdateGrayscale(Object& object) {
    if (Source(object)->grayscale_time > 0 && object.action_data[0] == 0) {
        if (object.channels.alpha < 220) {
            object.channels.alpha += 25;
        } else {
            object.channels.alpha = 255;
        }
    } else {
        object.action_data[0] = 1;
    }
    if (object.action_data[0] == 1) {
        if (object.channels.alpha > 10) {
            object.channels.alpha -= 10;
        } else {
            --object.lifetime;
        }
    }
}

__forceinline void UpdateShield(Object& object) {
    switch (object.sequence) {
    case 1:
        if (!object.action_data[0]) {
            if (object.collision) {
                object.collision = AttackObject::kNoContact;
                object.collision_limit = 1;
            }
            if (object.sequence_time >= 360) {
                object.action_data[0] = 1;
            }
            object.position.x = object.source->position.x;
            object.position.y = object.source->position.y;
            object.direction = object.source->direction;
        }
        if (object.action_data[0] == 1) {
            object.collision_limit = 0;
            if (object.channels.alpha >= 15) {
                object.channels.alpha -= 15;
            } else {
                --object.lifetime;
                return;
            }
            object.channels.blue -= 15;
            object.channels.green -= 15;
        }
        break;
    }
    object.Advance();
}

__forceinline void UpdateHoming(Object& object) {
    switch (object.sequence) {
    case 1:
        if (!object.action_data[0]) {
            object.TurnTowardOpponent(0, 2, 100);
            object.parameters[1] *= 0.95f;
            if (object.parameters[1] <= 1) {
                object.action_data[0] = 1;
                object.TurnTowardOpponent(0, 180, 100);
            }
        }
        if (object.action_data[0] == 1) {
            object.TurnTowardOpponent(0, 1, 100);
            object.parameters[1] += 0.25f;
        }
        if (object.sequence_time % 3 == 0) {
            float args[] = { 0, RandomRange(30) * 0.1f + 4, 2 };
            object.Spawn(1007, object.position.x + 20 - RandomRange(40),
                         object.position.y + 20 - RandomRange(40), object.direction, 1, args, 3);
        }
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.CheckGraze(5);
        if (object.collision) {
            for (int i = 0; i < 6; ++i) {
                float args[] = {
                    static_cast<float>(RandomRange(360)), RandomRange(7) + 4.0f, 3
                };
                object.Spawn(1007, object.position.x, object.position.y, object.direction,
                             1, args, 3);
            }
            --object.lifetime;
            return;
        }
        break;
    case 2:
        object.speed.y += 0.5f;
        object.scale.y = object.scale.x *= 0.98f;
        if (object.channels.alpha >= 10) {
            object.channels.alpha -= 10;
        } else {
            --object.lifetime;
            return;
        }
        break;
    case 3:
        object.parameters[1] *= 0.97f;
        object.action_values[0] += 0.25f;
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.speed.y += object.action_values[0];
        object.scale.y = object.scale.x *= 0.98f;
        if (object.channels.alpha >= 10) {
            object.channels.alpha -= 10;
        } else {
            --object.lifetime;
            return;
        }
        break;
    }
    if (object.position.x > 1580 || object.position.x < -300 ||
        object.position.y > 1280 || object.position.y < -300) {
        --object.lifetime;
        return;
    }
    Move(object);
    object.Advance();
    if (object.sequence == 1 && object.sequence_time % 4 == 0) {
        object.scale.y = object.scale.x = RandomRange(20) * 0.01f + 0.9f;
    }
}

__forceinline void Trip(Object& object, Character*& player, bool is_source) {
    if (std::fabs(object.position.x - player->position.x) <= 150 &&
        player->position.y <= player->GroundHeight() &&
        (!is_source || player->action <= Character::kLastNormal) &&
        !player->IsHit() && !player->IsWakingUp() && !player->IsGuarding()) {
        if (player->action >= 6 && player->action <= Character::kLastNormal) {
            player->knockback.x = -player->speed.x * 0.75f;
            player->knockback.y = 10;
            player->limit = 100;
            player->SetAction(77);
            player->recovery_delay = 6000;
            object.source->PlayCommonSound(1);
            object.CreateEffect(2, player->position.x, player->position.y, object.direction, 1);
            ++object.action_data[1];
        }
    }
}

__forceinline void UpdateBurst(Object& object) {
    switch (object.sequence) {
    case 1:
        if (!object.action_data[0]) {
            object.action_values[0] += 2;
            if (object.action_values[0] > 90) {
                object.action_values[0] = 90;
                object.collision_limit = 1;
            }
            Trip(object, object.opponent, false);
            Trip(object, object.source, true);
            object.CheckGraze(0);
            if (object.sequence_time >= 600 || object.collision || object.action_data[1] >= 3) {
                object.action_data[0] = 1;
                object.collision_limit = 0;
            }
            if (object.sequence_time % 60 == 0) {
                for (float i = 0; i < 12; ++i) {
                    float args[] = { i * 30 + RandomRange(20), RandomRange(30) * 0.1f + 12, 2 };
                    char layer = 1 - 2 * (Sin(-args[0]) > 0);
                    object.Spawn(1016, object.position.x, object.position.y,
                                 object.direction, layer, args, 3);
                }
            }
            object.scale.y = object.scale.x = Sin(object.action_values[0]);
        } else {
            object.scale.y = object.scale.x *= 0.99f;
            if (object.channels.alpha >= 7) {
                object.channels.alpha -= 7;
            } else {
                --object.lifetime;
                return;
            }
        }
        break;
    case 2:
        if (!object.action_data[0]) {
            if (object.channels.alpha <= 245) {
                object.channels.alpha += 10;
            } else {
                object.channels.alpha = 255;
                object.action_data[0] = 1;
            }
        } else {
            if (object.channels.alpha >= 10) {
                object.channels.alpha -= 10;
            } else {
                --object.lifetime;
                return;
            }
        }
        Drift(object, object.action_values[0], object.parameters);
        object.position.x += object.direction * object.speed.x;
        object.position.y += object.speed.y * 0.2f;
        break;
    case 3:
        object.rotation.z += object.action_values[0];
        object.speed.y -= 0.2f;
        object.speed.x *= 0.99f;
        object.scale.y = object.scale.x *= 0.98f;
        if (object.channels.alpha >= 6) {
            object.channels.alpha -= 6;
        } else {
            --object.lifetime;
            return;
        }
        Move(object);
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void LandWeight(Object& object) {
    object.position.y = object.GroundHeight();
    object.speed.y = 0;
    object.NextSequence();
    float args[] = { 0, 0, 7 };
    object.Spawn(1020, 640, object.position.y, object.direction, 1, args, 3);
    for (float i = 0; i < 18; ++i) {
        args[0] = i * 20 + RandomRange(10);
        args[1] = RandomRange(7) + 15.0f;
        args[2] = 8;
        object.Spawn(1020, object.position.x + object.direction * 200 * Cos(args[0]) *
                         object.direction, object.position.y + Sin(-args[0]) * 40,
                     object.direction, 1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
    object.source->ShakeCamera(20);
    object.source->PlayCommonSound(71);
}

__forceinline void UpdateWeight(Object& object) {
    switch (object.sequence) {
    case 1:
        object.speed.y -= 0.15f;
        if (!object.action_data[0] && object.position.y - object.GroundHeight() < 640) {
            object.source->PlayCommonSound(70);
            object.action_data[0] = 1;
        }
        if (object.position.y + object.speed.y <= object.GroundHeight() &&
            !object.source->airborne) {
            LandWeight(object);
            return;
        }
        if (object.position.y <= -800) {
            --object.lifetime;
            return;
        }
        break;
    case 3:
        if (object.sequence_time >= 60) {
            object.NextSequence();
            return;
        }
        break;
    case 5:
        object.speed.y -= object.gravity.y;
        if (object.speed.y < 0) {
            object.SetMask(1099);
            object.mask->position.x = object.position.x + object.direction * 640;
            object.mask->position.y = 0;
            object.mask->scale.x = 40;
            object.mask->scale.y = 20;
            object.mask->direction = object.direction;
        }
        if (object.position.y <= -600) {
            --object.lifetime;
            return;
        }
        break;
    case 7:
        if (object.sequence_time >= 10) {
            --object.lifetime;
            return;
        }
        break;
    case 8:
        if (!object.action_data[0]) {
            if (object.channels.alpha <= 245) {
                object.channels.alpha += 10;
            } else {
                object.channels.alpha = 255;
                object.action_data[0] = 1;
            }
        } else {
            if (object.channels.alpha >= 6) {
                object.channels.alpha -= 6;
            } else {
                --object.lifetime;
                return;
            }
        }
        Drift(object, object.action_values[0], object.parameters);
        object.speed.y *= 0.2f;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
    if (!object.sequence_time && !object.frame_time && !object.frame && object.sequence == 5) {
        object.speed.y = 10;
        object.gravity.y = 0.5f;
    }
    if (!object.sequence_time && !object.frame_time && !object.frame && object.sequence == 7) {
        --object.lifetime;
    }
}

__forceinline void UpdateHealing(Object& object) {
    switch (object.sequence) {
    case 0:
        if (!object.action_data[0]) {
            if (object.action_values[1] == 0) {
                if (object.channels.alpha <= 235) {
                    object.channels.alpha += 20;
                } else {
                    object.channels.alpha = 255;
                    object.action_values[1] = 1;
                }
            }
            if (object.action_values[1] != 0) {
                object.channels.alpha =
                    192 - static_cast<unsigned char>(Cos(object.action_values[1]) * -63);
                object.action_values[1] += 2;
            }
            if (object.source->weather_healing) {
                object.position.x = object.source->position.x;
                object.position.y = 0;
            } else {
                object.action_data[0] = 1;
            }
            if (object.sequence_time % 20 == 0) {
                float args[] = { 0, 0, 1 };
                object.Spawn(1110, object.position.x + 100 - RandomRange(200),
                             object.position.y + 150 + RandomRange(200),
                             object.direction, 1, args, 3);
            }
        } else {
            object.scale.x *= 0.98f;
            if (object.channels.alpha >= 10) {
                object.channels.alpha -= 10;
            } else {
                --object.lifetime;
                return;
            }
        }
        break;
    case 1:
        object.rotation.z += object.action_values[0];
        object.speed.y -= 0.1f;
        object.scale.y = object.scale.x *= 0.98f;
        if (!object.action_data[0]) {
            if (object.channels.alpha <= 235) {
                object.channels.alpha += 20;
            } else {
                object.channels.alpha = 255;
                object.action_data[0] = 1;
            }
        } else {
            if (object.channels.alpha >= 8) {
                object.channels.alpha -= 8;
            } else {
                --object.lifetime;
                return;
            }
        }
        Move(object);
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void SetWarning(Object& object) {
    if (object.render_mode == kNormal) {
        object.render_mode = kColor;
    }
    object.mode_color.red = static_cast<unsigned char>(128 - Cos(object.action_values[0]) * 127);
    object.mode_color.green = 0;
    object.mode_color.blue = 0;
    object.action_values[0] += 8;
}

__forceinline void ClearWarning(Object& object) {
    if (object.render_mode != kNormal) {
        object.render_mode = kNormal;
    }
    object.action_values[0] = 0;
}

__forceinline void UpdateGaugeWidth(Object& object, float width, float step) {
    if (width > 266) {
        width = 266;
    } else if (width < 0) {
        width = 0;
    }
    object.action_values[1] += (width - object.action_values[1]) * 0.25f;
    if (std::fabs(width - object.action_values[1]) <= 1) {
        object.action_values[1] = width;
    }
    if (object.render_mode == kNormal) {
        object.render_mode = kColor;
    }
    object.action_values[0] += step;
    object.mode_color.blue = object.mode_color.green = object.mode_color.red =
        static_cast<unsigned char>(64 - Cos(object.action_values[0]) * 64);
}

__forceinline void SpawnGauge(Object& object) {
    float args[] = {0, 0, 2};
    object.Spawn(1201, object.position.x, object.position.y, 1, 2, args, 3);
}

__forceinline void UpdateGauge(Object& object) {
    switch (object.sequence) {
    case 0:
        if (object.action_data[0] == 0) {
            if (object.frame != 0) {
                object.SetFrame(0);
            }
            if (((static_cast<float>(object.source->max_hp) - object.source->accumulated_damage) /
                 object.source->max_hp) <= 0.33f) {
                SetWarning(object);
            } else {
                ClearWarning(object);
            }
            if (Source(object)->unknown_882[0] == 2) {
                if (object.frame != 1) {
                    object.SetFrame(1);
                }
                if (object.source->hp <= 0) {
                    SpawnGauge(object);
                    --object.lifetime;
                    return;
                }
                SpawnGauge(object);
                object.action_data[0] = 1;
                object.action_values[0] = 0;
                return;
            }
            object.scale.y = object.scale.x = 1;
        }
        if (object.action_data[0] == 1) {
            if (object.frame != 1) {
                object.SetFrame(1);
            }
            if (Source(object)->unknown_882[0] == 2) {
                if (object.render_mode != kNormal) {
                    object.render_mode = kNormal;
                }
            } else {
                ClearWarning(object);
                object.action_data[0] = 0;
            }
            if (Source(object)->unknown_882[0] == 2 && object.source->hp <= 0) {
                SpawnGauge(object);
                --object.lifetime;
                return;
            }
            object.scale.y = object.scale.x = 1;
        }
        break;
    case 1:
        if (object.action_data[0] == 0) {
            if (Source(object)->unknown_882[0] == 2) {
                if (object.source->hp > 0) {
                    object.action_values[0] = 0;
                    object.action_data[0] = 1;
                } else {
                    --object.lifetime;
                }
                return;
            }
            UpdateGaugeWidth(object, ((static_cast<float>(object.source->max_hp) -
                                       object.source->accumulated_damage) /
                                       object.source->max_hp) * 266, 4);
        }
        if (object.action_data[0] == 1) {
            if (Source(object)->unknown_882[0] == 2) {
                if (object.source->hp <= 0) {
                    --object.lifetime;
                    return;
                }
            } else {
                object.action_data[0] = 0;
                object.action_values[0] = 0;
            }
            float width = (static_cast<float>(Source(object)->unknown_882[2]) -
                           Source(object)->unknown_882[1]) / Source(object)->unknown_882[2] * 266;
            UpdateGaugeWidth(object, width, 32);
        }
        break;
    case 2:
        object.scale.y = object.scale.x += 0.1f;
        break;
    }
    AdvanceLifetime(object);
    if (object.sequence == 1) {
        object.SetRect(0, 0, object.action_values[1], 8);
    }
    if (!object.sequence_time && !object.frame_time && !object.frame && object.sequence == 3) {
        --object.lifetime;
    }
}

__forceinline void CenterOnFighter(Object& object) {
    object.position.x = object.source->position.x;
    if (object.position.x > 1280) {
        object.position.x = 1280;
    }
    if (object.position.x < 0) {
        object.position.x = 0;
    }
    object.position.y = object.source->position.y + 100;
    if (object.position.y < 100) {
        object.position.y = 100;
    }
}

__forceinline void ReturnToFirstRing(Object& object) {
    object.scale.y = object.scale.x = 1;
    object.action_values[0] = 0;
    object.action_values[1] = 0;
    object.channels.alpha = 0;
    object.SetSequence(1);
}

__forceinline void FlattenRing(Object& object) {
    object.rotation.x = 0;
    object.rotation.y = 0;
    object.channels.alpha = 0;
    object.SetSequence(3);
}

__forceinline void ShrinkRing(Object& object) {
    object.scale.x -= 0.05f;
    if (object.scale.x < 1) {
        object.scale.x = 1;
    }
    object.scale.y = object.scale.x;
}

__forceinline bool FadeRing(Object& object) {
    object.rotation.z += 4;
    object.scale.x += 0.1f;
    object.scale.y += 0.1f;
    if (object.channels.alpha >= 15) {
        object.channels.alpha -= 15;
    } else {
        --object.lifetime;
        return true;
    }
    return false;
}

__forceinline void CopyRing(Object& object, bool swap, bool use_charge) {
    object.action_data[0] = object.source_object->action_data[0];
    if (swap) {
        object.rotation.y = object.source_object->rotation.x;
        object.rotation.x = object.source_object->rotation.y;
    } else {
        object.rotation.x = object.source_object->rotation.x;
        object.rotation.y = object.source_object->rotation.y;
    }
    object.position.x = object.source_object->position.x;
    object.position.y = object.source_object->position.y;
    if (use_charge) {
        object.scale.y = object.scale.x = (static_cast<float>(Source(object)->unknown_882[1]) /
                                           Source(object)->unknown_882[2]) + 1;
    } else {
        object.scale.x = object.source_object->scale.x;
        object.scale.y = object.source_object->scale.y;
    }
    object.channels.alpha = object.source_object->channels.alpha;
}

__forceinline void UpdateRing(Object& object) {
    switch (object.sequence) {
    case 1:
        ++object.rotation.z;
        ++object.action_values[0];
        object.rotation.x = Cos(object.action_values[0]) * object.action_values[1];
        object.rotation.y = Sin(object.action_values[0]) * object.action_values[1];
        object.action_values[1] = Cos(object.action_values[0] * 0.5f) * 30;
        if (!object.action_data[0]) {
            CenterOnFighter(object);
            if (Source(object)->unknown_86a >= 3) {
                object.scale.y = object.scale.x -= 0.05f;
                if (object.channels.alpha >= 25) {
                    object.channels.alpha -= 25;
                } else {
                    object.scale.y = object.scale.x = 1.5f;
                    object.channels.alpha = 0;
                    object.SetSequence(3);
                    return;
                }
            }
            if (Source(object)->unknown_86a == 2) {
                FlattenRing(object);
                return;
            }
            if (Source(object)->unknown_86a == 1) {
                object.scale.y = object.scale.x = 1;
                if (object.channels.alpha < 245) {
                    object.channels.alpha += 10;
                } else {
                    object.channels.alpha = 255;
                }
            }
            if (Source(object)->unknown_86a == 0) {
                object.action_data[0] = 1;
            }
        }
        if (object.action_data[0] == 1 && FadeRing(object)) {
            return;
        }
        break;
    case 2:
        object.rotation.z += 2;
        object.rotation.x = 0;
        object.rotation.y = 0;
        if (!object.action_data[0]) {
            object.rotation.x = 0;
            CenterOnFighter(object);
            if (Source(object)->unknown_86a == 1) {
                ShrinkRing(object);
                if (object.channels.alpha >= 25) {
                    object.channels.alpha -= 25;
                } else {
                    ReturnToFirstRing(object);
                    return;
                }
            }
            if (Source(object)->unknown_86a == 2) {
                FlattenRing(object);
                return;
            }
            if (Source(object)->unknown_86a >= 3) {
                ShrinkRing(object);
                if (object.channels.alpha < 205) {
                    object.channels.alpha += 50;
                } else {
                    object.channels.alpha = 255;
                }
            }
            if (Source(object)->unknown_86a == 0) {
                object.action_data[0] = 1;
            }
        }
        if (object.action_data[0] == 1 && FadeRing(object)) {
            return;
        }
        break;
    case 3:
        object.rotation.z += 3;
        object.action_values[0] += 2;
        object.action_values[1] = Cos(object.action_values[0] * 0.5f) * 45;
        if (!object.action_data[0]) {
            CenterOnFighter(object);
            if (Source(object)->unknown_86a == 1) {
                object.scale.y = object.scale.x = 1;
                if (object.channels.alpha >= 25) {
                    object.channels.alpha -= 25;
                } else {
                    ReturnToFirstRing(object);
                    return;
                }
            }
            if (Source(object)->unknown_86a >= 3) {
                if (object.channels.alpha >= 25) {
                    object.channels.alpha -= 25;
                } else {
                    object.scale.y = object.scale.x = 1;
                    object.channels.alpha = 0;
                    object.SetSequence(2);
                    return;
                }
                return;
            }
            if (Source(object)->unknown_86a == 2) {
                object.channels.alpha = 255;
                object.scale.y = object.scale.x =
                    (static_cast<float>(Source(object)->unknown_882[1]) /
                     Source(object)->unknown_882[2]) * 0.5f + 1;
            }
            if (Source(object)->unknown_86a == 0) {
                object.action_data[0] = 1;
            }
        }
        if (object.action_data[0] == 1 && FadeRing(object)) {
            return;
        }
        break;
    case 4:
        ++object.rotation.z;
        ++object.action_values[0];
        if (!object.action_data[0]) {
            if (!object.source_object) {
                --object.lifetime;
                return;
            }
            CopyRing(object, true, false);
            if (object.source_object->sequence == 2) {
                object.SetSequence(5);
            }
            if (object.source_object->sequence == 3) {
                object.SetSequence(6);
            }
        } else if (FadeRing(object)) {
            return;
        }
        break;
    case 5:
        object.rotation.z += 2;
        object.rotation.x = 0;
        object.rotation.y = 0;
        ++object.action_values[0];
        if (!object.action_data[0]) {
            if (!object.source_object) {
                --object.lifetime;
                return;
            }
            CopyRing(object, false, false);
            if (object.source_object->sequence == 1) {
                object.SetSequence(4);
            }
            if (object.source_object->sequence == 3) {
                object.SetSequence(6);
            }
        } else if (FadeRing(object)) {
            return;
        }
        break;
    case 6:
        object.rotation.z += 3;
        ++object.action_values[0];
        if (!object.action_data[0]) {
            if (object.source_object) {
                CopyRing(object, true, true);
                if (object.source_object->sequence == 2) {
                    object.SetSequence(5);
                }
                if (object.source_object->sequence == 1) {
                    object.SetSequence(4);
                }
            } else {
                --object.lifetime;
                return;
            }
        } else if (FadeRing(object)) {
            return;
        }
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void GrowCounter(Object& object, float& delta) {
    object.scale.y = Accumulate(object.scale.x, delta);
    delta *= 0.92f;
}

__forceinline void UpdateCounter(Object& object) {
    switch (object.sequence) {
    case 0:
        if (g_InfoManager->slide_time != 0) {
            --object.lifetime;
            return;
        }
        if (object.action_data[0] == 0) {
            if (Source(object)->unknown_888 <= -1) {
                --object.lifetime;
                return;
            }
            if (Source(object)->unknown_888 <= 9) {
                SetWarning(object);
                if (Source(object)->unknown_888 <= 5) {
                    object.action_values[0] += 8;
                }
            } else {
                ClearWarning(object);
            }
            object.scale.y = object.scale.x = 1;
        }
        break;
    case 1:
        if (g_InfoManager->slide_time != 0) {
            --object.lifetime;
            return;
        }
        if (Source(object)->unknown_888 <= 9) {
            object.SetSequence(2);
        }
        if (Source(object)->unknown_888 <= 9) {
            object.channels.alpha = 0;
        }
        if (Source(object)->unknown_888 >= 0) {
            object.SetFrame(Source(object)->unknown_888 / 10);
        }
        break;
    case 2:
        if (g_InfoManager->slide_time != 0) {
            --object.lifetime;
            return;
        }
        if (Source(object)->unknown_888 <= 9) {
            object.channels.alpha = 0;
        }
        if (Source(object)->unknown_888 >= 0) {
            object.SetFrame(Source(object)->unknown_888 / 10);
        }
        break;
    case 3:
        if (g_InfoManager->slide_time != 0) {
            --object.lifetime;
            return;
        }
        if (Source(object)->unknown_888 <= 9) {
            object.SetSequence(4);
            object.position.x -= 17;
        }
        if (Source(object)->unknown_888 >= 0) {
            object.SetFrame(Source(object)->unknown_888 % 10);
        }
        break;
    case 4:
        if (g_InfoManager->slide_time != 0) {
            --object.lifetime;
            return;
        }
        if (Source(object)->unknown_888 <= -1) {
            --object.lifetime;
            return;
        }
        if (Source(object)->unknown_888 >= 0) {
            object.SetFrame(Source(object)->unknown_888 % 10);
        }
        break;
    case 5:
        if (object.sequence_time >= 120) {
            if (object.channels.alpha >= 5) {
                object.channels.alpha -= 5;
            } else {
                --object.lifetime;
                return;
            }
        }
        AdvanceLifetime(object);
        break;
    case 6:
        const unsigned char alpha = object.channels.alpha;
        GrowCounter(object, object.action_values[0]);

        if (alpha >= 10) {
            object.channels.alpha = alpha - 10;
        } else {
            --object.lifetime;
        }
        break;
    }
}

// Starting the hold and the fade in the same tick is intentional. A hold
// value of zero leaves the overlay at full opacity.
__forceinline void UpdateOverlay(Object& object) {
    if (object.action_data[0] == 0) {
        if (object.channels.alpha <= 255 - static_cast<int>(object.parameters[0])) {
            object.channels.alpha += static_cast<unsigned char>(object.parameters[0]);
        } else {
            object.channels.alpha = 255;
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1 && object.parameters[1] != 0) {
        --object.parameters[1];
        if (object.parameters[1] <= 0) {
            object.action_data[0] = 2;
        }
    }
    if (object.action_data[0] == 2) {
        const unsigned char alpha = object.channels.alpha;
        if (alpha >= static_cast<int>(object.parameters[2])) {
            object.channels.alpha = alpha - static_cast<unsigned char>(object.parameters[2]);
        } else {
            --object.lifetime;
        }
    }
}

} // namespace

void CharacterObjectExBase::UpdateCommonAction() {
    switch (action) {
    case 1002:
        UpdateGrayscale(*this);
        break;
    case 1006:
        UpdateShield(*this);
        break;
    case 1007:
        UpdateHoming(*this);
        break;
    case 1010:
        switch (sequence) {
        case 1:
            scale.y = scale.x += 0.15f;
            break;
        }
        AdvanceLifetime(*this);
        break;
    case 1016:
        UpdateBurst(*this);
        break;
    case 1020:
        UpdateWeight(*this);
        break;
    case 1110:
        UpdateHealing(*this);
        break;
    case 1201:
        UpdateGauge(*this);
        break;
    case 1202:
        UpdateRing(*this);
        break;
    case 1203:
        UpdateCounter(*this);
        break;
    case 1250:
    case 1251:
        UpdateOverlay(*this);
        break;
    case 1260:
        rotation.y += 4;
        scale.y = scale.x += 0.01f;
        if (!action_data[0]) {
            if (channels.alpha <= 245) {
                channels.alpha += 10;
            } else {
                channels.alpha = 255;
                action_data[0] = 1;
            }
        } else if (channels.alpha >= 10) {
            channels.alpha -= 10;
        } else {
            --lifetime;
        }
        break;
    }
}
