#include "fighters/suwako.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

#include <math.h>

namespace {

typedef SuwakoObject Object;

__forceinline void StartDroplet(Object& object) {
    ObjectSetup::StartMotion(object);
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(4) * 0.1f + 0.8f;
}

__forceinline void AlignAngle(Object& object) {
    if (object.sequence == 1) {
        object.rotation.z = object.parameters[0];
    }
    if (object.sequence == 2) {
        object.rotation.z = object.parameters[0];
    }
}

__forceinline void SpawnSpray(Object& object, float count, float step, float offset) {
    for (float i = 0; i < count; ++i) {
        float args[3] = {(offset == 0 ? i * step : i * step - offset) + RandomRange(10),
                         RandomRange(20) + 10.0f, 2};
        object.Spawn(989, object.position.x + object.direction * 100, object.position.y,
                     object.direction, 1 - 2 * (Sin(args[0]) > 0), args, 3);
    }
}

__forceinline void SpawnSplashes(Object& object, float count, float angle, float offset) {
    for (float i = 0; i < count; ++i) {
        float args[3] = {angle - RandomRange(60), RandomRange(10) + 5.0f,
                         3.0f + (RandomRange(10) > 5)};
        object.Spawn(989, object.position.x + object.direction * (RandomRange(200) + offset),
                     object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartOrbit(Object& object) {
    object.action_values[0] = 30.0f - RandomRange(60);
    object.action_values[1] = RandomRange(5) - 2.0f;
    object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.8f;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.position.x = object.fighter->position.x +
        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.fighter->position.y + 100 +
        Sin(-object.parameters[0]) * (object.parameters[1] * 0.2f) + object.action_values[0];
}

__forceinline void MovingSpark(Object& object) {
    ObjectSetup::StartMotion(object);
    object.action_values[0] = 5.0f - RandomRange(10);
    object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.8f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void StartBubble(Object& object) {
    ObjectSetup::StartMotion(object);
    object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.75f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void StartShot(Object& object) {
    if (object.sequence == 0) {
        object.rotation.z = object.parameters[0];
        object.collision_limit = 1;
        object.scale.y = object.scale.x = 0.5f;
        ObjectSetup::StartMotion(object);
    }
    if (object.sequence == 1) {
        StartBubble(object);
    }
}

__forceinline void CenterMask(Object& object, float size) {
    object.SetMask(995);
    object.mask->scale.y = object.mask->scale.x = size;
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y;
    object.mask->direction = object.direction;
}

__forceinline void FloorMask(Object& object, float width, float height) {
    object.SetMask(995);
    object.mask->scale.x = width;
    object.mask->scale.y = height;
    object.mask->position.x = object.position.x;
    object.mask->position.y = 0;
    object.mask->direction = object.direction;
}

__forceinline void StartMaskedMotion(Object& object) {
    object.SetMask(995);
    object.mask->scale.y = object.mask->scale.x = 10;
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y + 150;
    object.mask->direction = object.direction;
    object.parameters[0] = fabsf(object.parameters[0]);
    object.parameters[0] *= -1;
    object.rotation.z = object.parameters[0];
    ObjectSetup::StartMotion(object);
}

__forceinline void RandomizeWidth(Object& object, float minimum) {
    // Both draws advance the generator. Only the second width survives.
    object.scale.x = ObjectSetup::RandomStep(30, 0.01f) + minimum;
    object.scale.x = ObjectSetup::RandomStep(30, 0.01f) + minimum;
}

__forceinline void RandomSpin(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(9) - 4.0f;
}

__forceinline void RandomSprite(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.75f;
    object.action_values[0] = RandomRange(9) - 4.0f;
}

__forceinline void StartWave(Object& object) {
    if (object.sequence == 0) {
        object.speed.y = 25;
        object.collision_limit = 1;
        FloorMask(object, 100, 10);
    }
    if (object.sequence == 2) {
        object.collision_limit = 1;
        object.action_values[0] = 0.5f;
    }
    if (object.sequence == 3) {
        object.action_values[0] = 0.7f;
    }
    if (object.sequence == 4) {
        StartMaskedMotion(object);
        RandomizeWidth(object, 0.75f);
    }
    if (object.sequence == 7) {
        RandomSpin(object);
    }
}

__forceinline void ScaleFromSpeed(Object& object) {
    object.scale.y = object.scale.x = object.parameters[1];
    object.action_values[0] = 0.025f;
}

__forceinline void SetTilt(Object& object) {
    object.rotation.x = static_cast<float>(object.direction * 65);
    object.rotation.y = -25;
}

__forceinline void SpawnLights(Object& object, short action, float size, bool pair) {
    object.scale.y = object.scale.x = size;
    ObjectSetup::StartMotion(object);
    float args[4] = {static_cast<float>(RandomRange(360)), 0, 1, object.parameters[3]};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 4);
    if (pair) {
        args[2] = 2;
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 4);
        object.sequence_time = static_cast<int>(object.parameters[3]);
    }
}

__forceinline void ApplyLightColor(Object& object) {
    if (object.sequence == 1) {
        object.SetHue(static_cast<int>(object.parameters[3]));
    }
    if (object.sequence == 3) {
        object.SetHue(static_cast<int>(object.parameters[3]));
    }
}

__forceinline void SpawnSide(Object& object, char side, bool rising, float count, float* args) {
    for (float i = 0; i < count; ++i) {
        args[0] = rising ? -40.0f - RandomRange(30) : RandomRange(30) + 40.0f;
        args[1] = RandomRange(6) + 35.0f;
        args[2] = 1;
        if (side == 1) {
            object.Spawn(820, object.position.x + Cos(-args[0]) * 100,
                         object.position.y + Sin(-args[0]) * 20 - 150,
                         side, 1 - 2 * (Sin(-args[0]) >= 0), args, 3);
        } else {
            object.Spawn(820, object.position.x - Cos(-args[0]) * 100,
                         object.position.y + Sin(-args[0]) * 20 - 150,
                         side, 1 - 2 * (Sin(-args[0]) >= 0), args, 3);
        }
    }
}

__forceinline void StartFountain(Object& object) {
    object.action_values[0] = 0.5f;
    object.collision_limit = 1;
    if (object.sequence == 5) {
        object.action_values[0] = 1;
    }
    float args[3];
    for (float i = 0; i < 10; ++i) {
        args[0] = i * 36 + RandomRange(20);
        args[1] = RandomRange(5) + 15.0f;
        args[2] = 4;
        object.Spawn(820, object.position.x, object.position.y, object.direction,
                     1 - 2 * (Sin(args[0]) >= 0), args, 3);
    }
    for (int i = 0; i < 12; ++i) {
        args[0] = -60.0f - RandomRange(60);
        args[1] = RandomRange(10) + 10.0f;
        args[2] = 2.0f + (RandomRange(10) >= 4);
        object.Spawn(820, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    SpawnSide(object, 1, true, 2, args);
    SpawnSide(object, 1, false, 1, args);
    SpawnSide(object, -1, true, 2, args);
    SpawnSide(object, -1, false, 1, args);
}

__forceinline void StartShadow(Object& object, bool share) {
    object.shadow = true;
    object.shadow_offset = object.position.y - 6;
    if (share) {
        object.AttachCollision(object.fighter);
    }
    object.collision_limit = 1;
    object.action_data[0] = 0;
}

__forceinline void SpawnShadows(Object& object) {
    object.shadow = true;
    object.shadow_offset = -object.position.y;
    object.collision_limit = 1;
    object.action_data[0] = 0;
    if (object.parameters[3] != 0) {
        // Only sequence 8 receives these private shadow parameters. The pool
        // copies their object representation and no code reads the first slot.
        float args[4];
        args[1] = 15;
        args[2] = 8;
        args[3] = 0;
        object.SpawnChild(989, object.position.x - object.direction * 150, object.position.y,
                          object.direction, -2, args, 4);
        object.SpawnChild(989, object.position.x + object.direction * 90, object.position.y - 15,
                          object.direction, 1, args, 4);
        object.SpawnChild(989, object.position.x - object.direction * 240, object.position.y - 15,
                          object.direction, 1, args, 4);
    } else if (object.linked_parent) {
        object.AttachCollision(object.linked_parent);
    }
}

__forceinline void RisingLight(Object& object) {
    ObjectSetup::StartMotion(object);
    object.rotation.z = object.parameters[0];
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(25, 0.01f) + 1;
    object.action_values[0] = 0.2f;
}

__forceinline void FadeIn(Object& object) {
    object.action_values[0] = RandomRange(50) * 0.01f + 0.75f;
    object.channels.alpha = 0;
    object.scale.y = object.scale.x;
}

} // namespace

void SuwakoObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            action_values[1] = static_cast<float>(RandomRange(360));
            SetTrail(991, 20, 10, 1, kBlendAdd);
        }
        if (sequence == 1) {
            StartDroplet(*this);
        }
        break;
    case 801:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 4;
            action_data[1] = static_cast<short>(parameters[3]) * 4 + 6;
            action_data[2] = (static_cast<short>(parameters[3]) + 1) * 4;
            ObjectSetup::StartMotion(*this);
        }
        AlignAngle(*this);
        break;
    case 805:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
            SpawnSpray(*this, 7, 20, 70);
            SpawnSplashes(*this, 8, -30, 100);
        }
        if (sequence == 2 || sequence == 3) {
            collision_limit = 1;
        }
        break;
    case 806:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            channels.alpha = 0;
            StartOrbit(*this);
        }
        if (sequence == 2 || sequence == 3) {
            MovingSpark(*this);
        }
        break;
    case 807:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.25f;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = parameters[3];
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 3) {
            action_values[0] = 0.25f;
        }
        break;
    case 808:
        ObjectSetup::SelectSequence(*this);
        StartShot(*this);
        break;
    case 809:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 8;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            CenterMask(*this, 10);
            SpawnSpray(*this, 9, 40, 0);
            SpawnSplashes(*this, 10, -36, 20);
        }
        if (sequence == 1 || sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            collision_limit = 1;
            action_values[0] = 8;
            ObjectSetup::StartMotion(*this);
            CenterMask(*this, 10);
        }
        if (sequence == 5 || sequence == 6) {
            MovingSpark(*this);
        }
        if (sequence == 7 || sequence == 8) {
            SetVelocity(-70.0f - RandomRange(40), RandomRange(3) + 1.0f);
            action_values[0] = 2.0f - RandomRange(5);
            rotation.z = parameters[0];
        }
        break;
    case 810:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = parameters[1] * 0.1f;
            float args[3] = {0, parameters[1], 1};
            SpawnChild(810, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            collision_limit = 8;
            scale.x = parameters[1] * 0.1f;
            scale.y = 1;
        }
        if (sequence == 2) {
            StartBubble(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = parameters[1] * 0.1f;
            float args[3] = {0, parameters[1], 4};
            SpawnChild(810, position.x, position.y, direction, 1, args, 3);
            args[2] = 5;
            SpawnChild(810, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 4) {
            scale.x = 0.1f;
            collision_limit = 8;
            scale.y = 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = 0.1f;
        }
        break;
    case 811:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            for (int i = 0; i < 6; ++i) {
                float args[3] = {-45.0f - RandomRange(90), RandomRange(30) * 0.1f + 5, 2};
                Spawn(811, position.x, position.y, direction, 1, args, 3);
            }
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        if (sequence == 2) {
            StartBubble(*this);
        }
        if (sequence == 3 || sequence == 5 || sequence == 6) {
            collision_limit = 1;
            action_values[0] = 0.025f;
        }
        if (sequence == 4) {
            action_values[0] = 0.5f;
        }
        if (sequence == 7 || sequence == 8 || sequence == 9) {
            collision_limit = 1;
        }
        break;
    case 812:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4 || sequence >= 5) {
            collision_limit = 1;
            action_values[0] = RandomRange(75) * 0.01f + 1;
            action_values[1] = 0;
            scale.y = scale.x = 0;
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        if (sequence == 1) {
            StartDroplet(*this);
        }
        if (sequence == 3) {
            ScaleFromSpeed(*this);
        }
        break;
    case 815:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3 || sequence == 6 || sequence == 9) {
            AttachCollision(fighter);
            action_values[0] = 0.1f;
            collision_limit = 4;
            action_values[1] = 0.5f;
        }
        if (sequence == 12) {
            action_values[0] = 0.5f;
        }
        break;
    case 816:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachCollision(fighter);
            SetTilt(*this);
        }
        break;
    case 817:
        skill_index = 9;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 0;
            SpawnLights(*this, 817, 0.2f, false);
        }
        ApplyLightColor(*this);
        if (sequence == 4) {
            scale.y = scale.x = 0.1f;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            sequence_time = static_cast<int>(parameters[3]);
        }
        if (sequence == 5) {
            SetHue(static_cast<int>(parameters[3]));
            rotation.z = parameters[0];
            scale.y = scale.x = parameters[1];
        }
        break;
    case 820:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 5 || sequence == 6) {
            StartFountain(*this);
        }
        if (sequence == 1) {
            StartMaskedMotion(*this);
            RandomizeWidth(*this, 0.35f);
            if (fighter->skill_levels[2] >= 1) {
                RandomizeWidth(*this, 0.75f);
            }
        }
        if (sequence == 4) {
            RandomSpin(*this);
        }
        if (sequence == 2 || sequence == 3) {
            RandomSprite(*this);
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            channels.alpha = 0;
            StartOrbit(*this);
        }
        if (sequence == 2 || sequence == 3) {
            MovingSpark(*this);
        }
        if (sequence == 4 || sequence == 5) {
            StartOrbit(*this);
        }
        if (sequence == 6) {
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.8f;
            action_values[0] = RandomRange(9) - 4.0f;
        }
        if (sequence == 7 || sequence == 8) {
            MovingSpark(*this);
            collision_limit = 1;
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 6 || sequence == 7) {
            action_values[0] = RandomRange(7) - 3.0f;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            scale.x = RandomRange(30) * 0.01f + 1.2f;
            scale.y = scale.x *= parameters[3];
        }
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence >= 1 && sequence <= 3) {
            RandomSpin(*this);
            scale.x = RandomRange(5) * 0.1f + 0.5f;
            scale.y = RandomRange(5) * 0.1f + 0.5f;
        }
        if (sequence >= 4 && sequence <= 7) {
            scale.x = RandomRange(10) * 0.1f + 0.5f;
            scale.y = RandomRange(10) * 0.1f + 1;
        }
        break;
    case 826:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_data[1] = static_cast<short>(RandomRange(3) + 1);
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
            action_values[0] = RandomRange(9) - 4.0f;
        }
        if (sequence == 2) {
            scale.x = parameters[1] * 1.5f;
            scale.y = 1.5f;
        }
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 5) {
            scale.y = scale.x = 0;
            position.x = opponent->position.x + Cos(-parameters[0]) * parameters[1] * direction;
            position.y = opponent->position.y + 100 + Sin(-parameters[0]) * parameters[1] * 0.25f;
            if (Sin(-parameters[0]) > 0) {
                layer = -1;
            } else {
                layer = 1;
            }
        }
        if (sequence == 4) {
            scale.x = RandomRange(75) * 0.01f + 0.75f;
            scale.y = RandomRange(75) * 0.01f + 0.75f;
        }
        break;
    case 848:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            rotation.z = parameters[0];
            if (RandomRange(100) <= 49) {
                action_values[1] = 1;
            } else {
                action_values[1] = -1;
            }
        }
        break;
    case 849:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.y = scale.x = 2;
        }
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            skill_index = 5;
            collision_limit = 5;
        }
        break;
    case 850:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            action_values[0] = 0.1f;
            action_values[1] = 0.5f;
        }
        if (sequence == 3) {
            action_values[0] = 0.5f;
        }
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        StartShot(*this);
        break;
    case 852:
        ObjectSetup::SelectSequence(*this);
        StartWave(*this);
        if (sequence == 5 || sequence == 6) {
            ObjectSetup::StartMotion(*this);
            RandomSprite(*this);
        }
        break;
    case 853:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            collision_limit = 0;
            action_values[0] = RandomRange(75) * 0.01f + 1;
            action_values[1] = 0;
            action_values[2] = RandomRange(20) * 0.1f - 1;
            action_values[3] = RandomRange(4) + 2.0f;
            scale.y = scale.x = 0;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 1 || sequence == 5) {
            StartDroplet(*this);
        }
        if (sequence == 3 || sequence == 6) {
            ScaleFromSpeed(*this);
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 4;
            ObjectSetup::StartMotion(*this);
        }
        AlignAngle(*this);
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            AttachCollision(linked_parent);
            speed.x = 33;
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
        }
        if (sequence == 3 || sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
            speed.x = 25;
            scale.y = scale.x = RandomRange(125) * 0.01f + 1;
            FloorMask(*this, 10, 10);
        }
        if (sequence == 5) {
            collision_limit = 99;
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            collision_limit = 1;
            FloorMask(*this, 20, 20);
        }
        if (sequence >= 2 && sequence <= 7) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.75f;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 8) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.75f;
        }
        if (sequence == 9) {
            float args[3] = {0, 0, 0};
            Spawn(856, position.x, position.y - 630, direction, 1, args, 3);
        }
        if (sequence == 10) {
            collision_limit = 1;
        }
        break;
    case 857:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            SpawnLights(*this, 857, 0.2f, true);
        }
        ApplyLightColor(*this);
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[3] = 0.16f;
            collision_limit = 1;
            collision = kNoContact;
            channels.alpha = 0;
            float args[3] = {0, 0, 4};
            SpawnChild(858, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 6) {
            channels.alpha = 0;
        }
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            action_data[1] = 1;
            render_mode = kColor;
            mode_color.red = 255;
            mode_color.green = 0;
            mode_color.blue = 0;
            float args[3] = {0, 0, 4};
            SpawnChild(859, position.x, position.y, direction, -1, args, 3);
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(125) * 0.01f + 0.75f;
        }
        if (sequence == 5) {
            parameters[1] = 0.25f;
        }
        if (sequence == 6) {
            ignore_time_stop = 1;
            scale.y = scale.x = 0.5f;
        }
        break;
    case 860:
        ObjectSetup::SelectSequence(*this);
        SetFrame(static_cast<short>(parameters[3]));
        if (sequence == 0) {
            action_values[0] = 5;
            collision_limit = 6;
            float args[4] = {0, 0, 3, 0};
            Spawn(860, position.x, position.y, direction, 1, args, 4);
            args[2] = 4;
            args[3] = 0;
            SpawnChild(860, position.x, position.y, direction, 1, args, 4);
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
            parameters[0] = static_cast<float>(RandomRange(360));
            parameters[1] = static_cast<float>(RandomRange(30) + 10);
            action_values[0] = RandomRange(20) - 10.0f;
            action_values[1] = RandomRange(20) + 5.0f;
        }
        if (sequence == 4) {
            action_values[0] = 5;
        }
        break;
    case 861:
        ObjectSetup::SelectSequence(*this);
        SetFrame(static_cast<short>(parameters[3]));
        if (sequence < 4 && frame == 0) {
            rotation.z = static_cast<float>(RandomRange(360));
            collision_limit = 1;
            collision = kNoContact;
            action_data[0] = 0;
        }
        if (sequence < 4 && frame == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
        }
        if (sequence == 5) {
            action_values[0] = 0.75f;
        }
        break;
    case 862:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            scale.y = scale.x = 0.5f;
            speed.y = 5;
        }
        if (sequence == 1) {
            speed.y = 3;
        }
        break;
    case 863:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.y = 10;
            speed.x = (fighter->opponent->position.x - position.x) / 50 * direction;
        }
        if (sequence == 1) {
            speed.y = -25;
            speed.x = 5;
        }
        if (sequence == 3) {
            collision = kNoContact;
            action_values[0] = 1;
            collision_limit = 1;
            for (int i = 0; i < 3; ++i) {
                float args[4] = {-static_cast<float>(RandomU32() % 180),
                                 (RandomU32() % 50) * 0.1f + 15, 5,
                                 static_cast<float>(RandomRange(15))};
                if (args[0] < 0) {
                    action_data[0] = 1;
                } else {
                    action_data[0] = -1;
                }
                Spawn(863, position.x + direction * sequence_time * 20, position.y,
                      direction, static_cast<char>(action_data[0]), args, 4);
            }
        }
        if (sequence == 4) {
            action_values[0] = 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = (RandomU32() % 100) * 0.01f + 1;
            rotation.z = static_cast<float>(RandomU32() % 360);
        }
        break;
    case 869:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 3 || sequence == 5) {
            scale.x = 10;
        }
        if (sequence == 2) {
            scale.x = 10;
        }
        if (sequence == 4) {
            scale.x = 6;
        }
        if (sequence == 6) {
            scale.x = 4;
        }
        if (sequence == 10) {
            scale.x = 10;
            scale.y = 0;
        }
        if (sequence == 11) {
            float args[4];
            args[0] = parameters[0];
            args[1] = 0;
            args[2] = 10;
            SpawnChild(869, position.x, position.y, direction, 1, args, 3);
            args[1] = 5;
            args[2] = 9;
            args[3] = 0.2f;
            SpawnChild(869, position.x, position.y, direction, 1, args, 4);
            args[1] = 15;
            args[3] = 0.4f;
            SpawnChild(869, position.x, position.y, direction, 1, args, 4);
        }
        if (sequence == 12) {
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.5f;
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        StartWave(*this);
        if (sequence == 5 || sequence == 6) {
            RandomSprite(*this);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 8 || sequence == 9) {
            action_values[0] = opponent->position.x;
            FloorMask(*this, 100, 10);
        }
        if (sequence == 10 || sequence == 11) {
            action_values[0] = 640;
            FloorMask(*this, 100, 10);
            collision_limit = 1;
            switch (g_Difficulty) {
            case 3:
                action_data[2] = 12;
                break;
            case 2:
                action_data[2] = 6;
                break;
            case 1:
                action_data[2] = 3;
                break;
            case 0:
                action_data[2] = 0;
                break;
            }
        }
        if (sequence == 12 || sequence == 13) {
            RandomSprite(*this);
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 910:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            switch (g_Difficulty) {
            case 3:
                collision_limit = 20;
                break;
            case 2:
                collision_limit = 10;
                break;
            case 1:
                collision_limit = 5;
                break;
            case 0:
                collision_limit = 0;
                break;
            }
            SetTilt(*this);
        }
        break;
    case 911:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 6;
            ObjectSetup::StartMotion(*this);
        }
        AlignAngle(*this);
        break;
    case 920:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.1f;
            float args[3] = {0, 0, 1};
            SpawnChild(920, position.x, position.y, direction, 1, args, 3);
            speed.y = parameters[1];
        }
        if (sequence == 1) {
            scale.x = 0.1f;
            collision_limit = 8;
            scale.y = 1;
        }
        if (sequence == 2) {
            StartBubble(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = 0.1f;
            float args[3] = {0, 0, 4};
            SpawnChild(920, position.x, position.y, direction, 1, args, 3);
            args[2] = 5;
            SpawnChild(920, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 4) {
            scale.x = 0.1f;
            collision_limit = 8;
            scale.y = 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 6) {
            FadeIn(*this);
        }
        if (sequence == 7) {
            FadeIn(*this);
        }
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
        }
        if (sequence == 1) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            RisingLight(*this);
        }
        if (sequence == 3) {
            action_values[0] = 0.2f;
            action_values[1] = 0.4f;
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
            scale.y = scale.x = ObjectSetup::RandomStep(25, 0.01f) + 1;
            action_values[0] = RandomRange(10) - 5.0f;
        }
        if (sequence == 5) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 7) {
            RisingLight(*this);
        }
        if (sequence == 6) {
            action_values[0] = 0.2f;
            action_values[1] = 0.4f;
        }
        break;
    case 940:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            SpawnLights(*this, 940, 0.1f, true);
        }
        ApplyLightColor(*this);
        if (sequence == 4) {
            scale.y = scale.x = 0.1f;
            ObjectSetup::StartMotion(*this);
            // This sequence consumes a random angle but does not spawn a light.
            RandomRange(360);
            sequence_time = static_cast<int>(parameters[3]);
        }
        if (sequence == 5) {
            SpawnLights(*this, 940, 0.1f, true);
        }
        break;
    case 941:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            scale.x = RandomRange(125) * 0.01f + 0.75f;
            scale.y = RandomRange(125) * 0.01f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(3) - 5.0f;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            collision_limit = 1;
            scale.y = 10;
        }
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(12) - 6.0f;
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
            action_values[1] = fighter->position.x + direction * fighter->attack_frame->effect_x;
            action_values[2] = fighter->position.y - fighter->attack_frame->effect_y;
        }
        if (sequence == 3) {
            channels.alpha = 0;
        }
        if (sequence == 4) {
            screen_space = false;
        }
        if (sequence == 5) {
            screen_space = true;
        }
        if (sequence >= 7) {
            screen_space = true;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 989:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 15) {
            CenterMask(*this, 20);
            SpawnSpray(*this, 7, 20, 70);
            SpawnSplashes(*this, 8, -30, 20);
        }
        if (sequence == 2) {
            RandomSpin(*this);
        }
        if (sequence == 3 || sequence == 4) {
            RandomSprite(*this);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 5) {
            StartShadow(*this, true);
        }
        if (sequence == 6) {
            StartShadow(*this, true);
        }
        if (sequence == 7) {
            action_values[0] = 0.5f;
        }
        if (sequence == 8) {
            SpawnShadows(*this);
        }
        if (sequence == 9) {
            action_data[0] = 0;
            CenterMask(*this, 10);
            collision_limit = 1;
            SpawnSpray(*this, 3, 30, 30);
            SpawnSplashes(*this, 5, -30, 20);
        }
        if (sequence == 10) {
            StartShadow(*this, false);
        }
        if (sequence == 11) {
            StartShadow(*this, false);
        }
        if (sequence == 12) {
            collision_limit = 1;
            SpawnSpray(*this, 7, 20, 70);
            SpawnSplashes(*this, 8, -30, 100);
        }
        if (sequence == 14) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(20));
        }
        if (sequence == 17) {
            unsigned int index = RandomRange(5);
            SetFrame(static_cast<short>(index));
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.75f;
            action_values[0] = RandomRange(10) - 5.0f;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 18) {
            speed.y = 8;
        }
        if (sequence == 20) {
            action_values[0] = 0.025f;
            for (int i = 0; i < 10; ++i) {
                float args[3] = {-static_cast<float>(RandomRange(180)), RandomRange(20) + 10.0f, 2};
                Spawn(811, position.x, position.y, direction, 1, args, 3);
            }
        }
        break;
    case 990:
        ObjectSetup::SelectSequence(*this);
        shadow_offset = -6;
        if (sequence == 1) {
            channels.alpha = 0;
        }
        if (sequence == 4) {
            channels.alpha = 0;
            float args[3] = {0, 0, 1};
            SpawnChild(990, position.x, position.y, direction, -1, args, 3);
        }
        if (sequence == 8) {
            float args[3] = {0, 0, 7};
            SpawnChild(990, position.x, position.y, direction, -1, args, 3);
        }
        break;
    case 998:
        rotation.z = 0;
        rotation.x = direction * -40.0f;
        rotation.y = 60;
        ObjectSetup::SelectSequence(*this);
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 4) {
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        break;
    default:
        InitializeCommonAction();
    }
}
