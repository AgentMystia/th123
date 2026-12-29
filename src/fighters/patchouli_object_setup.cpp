#include "fighters/patchouli.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

#include <math.h>

namespace {

typedef PatchouliObject Object;

__forceinline void RandomSpin(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(10) - 5.0f;
}

__forceinline void RandomTilt(Object& object) {
    object.rotation.x = RandomRange(80) + 50.0f;
    object.rotation.y = RandomRange(80) - 40.0f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void MovingSpark(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    ObjectSetup::StartMotion(object);
    object.action_values[0] = RandomRange(10) - 5.0f;
}

__forceinline void MovingParticle(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(75) * 0.01f + 1;
    ObjectSetup::StartMotion(object);
}

__forceinline void RememberOffset(Object& object) {
    object.action_values[0] = object.position.x - object.fighter->position.x;
    object.action_values[1] = object.position.y - object.fighter->position.y;
}

__forceinline void PositionMask(Object& object) {
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.GroundHeight();
    object.mask->direction = object.direction;
}

__forceinline void WideMask(Object& object) {
    object.SetMask(990);
    object.mask->scale.x = 3;
    object.mask->scale.y = 2;
    PositionMask(object);
}

__forceinline void MirrorObject(Object& object, float sequence) {
    object.collision_limit = 1;
    object.rotation.z = object.parameters[0];
    if (object.parameters[3] != 0) {
        float args[4] = {object.parameters[0] + 180, 0, sequence, 0};
        Patchouli* fighter = object.fighter;
        object.SpawnChild(822,
                          fighter->position.x + object.direction * fighter->attack_frame->effect_x,
                          fighter->position.y + fighter->attack_frame->effect_y,
                          object.direction, 1, args, 4);
    }
    if (object.linked_parent) {
        object.AttachCollision(object.linked_parent);
    }
}

__forceinline void StartColumn(Object& object, float height, float width, float scale_y) {
    object.collision_limit = 1;
    object.SetMask(990);
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y + height;
    object.mask->scale.x = width;
    object.mask->scale.y = scale_y;
    object.mask->direction = object.direction;
    object.speed.y = 80;
    // Subtract in unsigned arithmetic before converting the jitter to float.
    float args[3];
    args[1] = 15;
    args[2] = 1;
    for (float i = 0; i < 6; ++i) {
        args[0] = i * 60 + (RandomRange(40) - 20);
        object.Spawn(831, object.position.x, object.position.y + height,
                     object.direction, 1, args, 3);
    }
}

__forceinline void MirrorColumn(Object& object, float height) {
    if (object.direction == 1) {
        float args[3];
        args[0] = -95;
        args[1] = 100;
        if (object.fighter->skill_levels[9] >= 4) {
            args[2] = 3;
            object.SpawnChild(831, object.fighter->position.x + 110,
                              object.fighter->position.y - height, -1, 1, args, 3);
        } else {
            args[2] = 0;
            object.SpawnChild(831, object.fighter->position.x + 100,
                              object.fighter->position.y - 320, -1, 1, args, 3);
        }
    }
}

__forceinline void ColumnParticle(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(60, 0.01f) + 0.7f;
    object.action_values[0] = RandomRange(10) - 5.0f;
}

__forceinline void SpellParticle(Object& object) {
    ObjectSetup::StartMotion(object);
    RandomSpin(object);
    object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.75f;
}

} // namespace

void PatchouliObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
        }
        if (sequence == 2) {
            collision_limit = 3;
        }
        break;
    case 801:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            action_values[0] = 0.7f;
        }
        if (sequence == 6) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 8) {
            action_values[0] = 0.5f;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
        }
        if (sequence == 9) {
            collision_limit = 6;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 10) {
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
            action_values[0] = RandomRange(10) - 5.0f;
        }
        if (sequence == 11) {
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
        }
        if (sequence == 12) {
            gravity.y = 1;
            collision_limit = 3;
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        break;
    case 810:
        collision_limit = 1;
        rotation.z = parameters[0];
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 6) {
            float args[3] = {parameters[0], 0, 4};
            Spawn(810, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 0 || sequence == 1 || sequence == 6) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(70) * 0.01f + 0.8f;
            action_values[0] = 3.0f - RandomRange(6);
        }
        break;
    case 811:
        collision_limit = 1;
        rotation.z = parameters[0];
        skill_index = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            MovingSpark(*this);
        }
        if (sequence == 1) {
            MovingSpark(*this);
        }
        break;
    case 812:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 2) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            RandomSpin(*this);
        }
        break;
    case 815:
        action_values[0] = 0.5f;
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
            scale.x = scale.y = parameters[0];
            SetMask(990);
            PositionMask(*this);
            collision_limit = 3;
            collision = kNoContact;
            speed.y = parameters[1];
        }
        if (sequence == 2) {
            scale.x = scale.y = parameters[1];
        }
        if (sequence == 3) {
            channels.alpha = 0;
            rotation.z = parameters[0];
            rotation.x = 85;
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 1;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 816:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3) {
            scale.y = scale.x = 0.1f;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            action_values[0] = speed.x;
            action_values[1] = speed.y;
            speed.y = speed.x = 0;
        }
        if (sequence == 2) {
            MovingParticle(*this);
        }
        if (sequence == 5 || sequence == 6) {
            scale.y = scale.x = RandomRange(30) * 0.01f + 0.9f;
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        break;
    case 817:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.1f;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            action_values[2] = RandomRange(50) * 0.01f + 1;
        }
        if (sequence == 2) {
            MovingParticle(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = 0.5f;
            collision_limit = 1;
            channels.alpha = 0;
            speed.y = 8;
            speed.x = 4;
        }
        break;
    case 820:
        action_values[0] = RandomRange(10) + 5.0f;
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            RandomTilt(*this);
        }
        if (sequence == 2) {
            collision_limit = 1;
        }
        break;
    case 821:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            channels.alpha = 0;
            scale.y = scale.x = 3;
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
        }
        if (sequence == 3) {
            collision_limit = 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
        }
        if (sequence == 7) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 1;
        }
        if (sequence == 8) {
            collision_limit = 1;
        }
        if (sequence == 9) {
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = RandomRange(150) - 75.0f;
            rotation.x = RandomRange(150) - 75.0f;
        }
        if (sequence == 10) {
            rotation.x = 80;
            channels.alpha = 0;
        }
        break;
    case 822:
        skill_index = 12;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
        }
        if (sequence == 3) {
            MirrorObject(*this, 3);
        }
        if (sequence == 4) {
            MirrorObject(*this, 4);
        }
        break;
    case 825:
        rotation.z = parameters[0];
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = 0;
            RememberOffset(*this);
            float args[3] = {parameters[0], 40, 2};
            Spawn(825, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            scale.y = 0;
            RememberOffset(*this);
            collision_limit = 1;
        }
        break;
    case 826:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 3;
            if (fighter->skill_levels[8] >= 2) {
                collision_limit = 4;
            }
            if (fighter->skill_levels[8] >= 4) {
                collision_limit = 5;
            }
            float args[3] = {rotation.z, 0, 1};
            SpawnChild(826, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
        }
        break;
    case 827:
        rotation.z = parameters[0];
        skill_index = 13;
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            speed.y = 5;
            collision_limit = 1;
            action_values[1] = RandomRange(180) + 360.0f;
            float args[3] = {rotation.z, 0, 4};
            SpawnChild(827, position.x, position.y, direction, 1, args, 3);
            WideMask(*this);
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
        }
        if (sequence == 6) {
            rotation.z = parameters[0];
            float args[3] = {parameters[0], 0.2f, 7};
            Spawn(827, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 7) {
            rotation.z = parameters[0];
        }
        if (sequence == 8) {
            rotation.z = parameters[0];
            WideMask(*this);
        }
        break;
    case 830:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            SetMask(990);
            PositionMask(*this);
            speed.y = 60;
            collision_limit = 1;
            float args[4];
            args[1] = 15;
            args[2] = 3;
            args[3] = 0;
            for (float i = 0; i < 6; ++i) {
                args[0] = i * 60 + (RandomRange(40) - 20);
                Spawn(830, position.x, position.y, direction, 1, args, 4);
            }
        }
        if (sequence == 2) {
            action_values[0] = RandomRange(10) - 5.0f;
            collision_limit = 1;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(25) * 0.01f + 1;
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = ObjectSetup::RandomStep(60, 0.01f) + 0.7f;
        }
        if (sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        if (sequence == 5) {
            action_values[0] = RandomRange(14) - 7.0f;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
        }
        break;
    case 831:
        skill_index = 9;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            if (linked_parent) {
                AttachCollision(linked_parent);
            }
            StartColumn(*this, 320, 2, 2);
            MirrorColumn(*this, 420);
        }
        if (sequence == 1) {
            ColumnParticle(*this);
        }
        if (sequence == 2) {
            ColumnParticle(*this);
        }
        if (sequence == 3) {
            if (linked_parent) {
                AttachCollision(linked_parent);
            }
            StartColumn(*this, 380, 3, 3);
            MirrorColumn(*this, 380);
        }
        break;
    case 832:
        skill_index = 14;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            SetMask(990);
            mask->scale.y = mask->scale.x = 10;
            mask->position.x = position.x;
            mask->position.y = position.y + 150;
            mask->direction = direction;
            parameters[0] = fabsf(parameters[0]);
            parameters[0] *= -1;
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            scale.x = ObjectSetup::RandomStep(30, 0.01f) + 0.7f;
            scale.y = ObjectSetup::RandomStep(10, 0.01f) + 0.9f;
        }
        break;
    case 848:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 5) {
            scale.y = scale.x = 0.2f;
            RememberOffset(*this);
            collision_limit = 4;
        }
        if (sequence == 7 && parameters[1] == 1) {
            scale.y = scale.x = 1.5f;
        }
        if (sequence == 8) {
            scale.y = scale.x = 0.2f;
            action_data[1] = 0;
            RememberOffset(*this);
            collision_limit = 0;
        }
        if (sequence == 9) {
            action_data[0] = 1;
        }
        if (sequence == 10) {
            action_data[0] = 1;
            float args[3] = {0, 0, 11};
            Spawn(848, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 11) {
            action_data[0] = 1;
            rotation.y = 70;
        }
        if (sequence == 12) {
            collision_limit = 0;
            action_data[0] = 1;
        }
        if (sequence == 13) {
            action_data[0] = 1;
            action_values[0] = RandomRange(10) + 5.0f;
            RandomTilt(*this);
        }
        break;
    case 850:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
            scale.y = scale.x = 0;
            collision_limit = 1;
        }
        if (sequence == 2) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 3) {
            action_values[0] = 0.5f;
        }
        if (sequence == 4) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.25f;
            action_data[0] = static_cast<short>(RandomRange(40));
        }
        if (sequence == 5) {
            ObjectSetup::StartMotion(*this);
            action_values[0] = RandomRange(10) - 5.0f;
        }
        if (sequence == 6) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 851:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 3) {
            action_values[0] = 0.5f;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
        }
        break;
    case 852:
        scale.y = scale.x = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(75, 0.01f) + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(10) + 10.0f;
        }
        break;
    case 853:
        rotation.z = parameters[0];
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 1;
        }
        if (sequence == 4) {
            scale.y = 0;
            if (parameters[1] == 0) {
                action_values[2] = 2;
                action_values[0] = ObjectSetup::RandomStep(5, 0.1f) + 0.5f;
                action_values[1] = 1;
            }
            if (parameters[1] == 1) {
                action_values[2] = -4;
                action_values[0] = ObjectSetup::RandomStep(2, 0.1f) + 0.2f;
                action_values[1] = 1;
            }
        }
        if (sequence == 6) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        if (sequence == 7) {
            scale.y = scale.x = ObjectSetup::RandomStep(125, 0.01f) + 0.75f;
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 1;
            scale.y = scale.x = 0;
            ignore_time_stop = 1;
            float args[3] = {0, 0, 1};
            SpawnChild(854, position.x, position.y, direction, -1, args, 3);
            args[2] = 2;
            SpawnChild(854, position.x, position.y, direction, -1, args, 3);
            rotation.x = 75;
        }
        if (sequence == 1) {
            action_values[0] = 1;
            channels.alpha = 0;
            ignore_time_stop = 1;
            scale.y = scale.x = 0;
            rotation.x = 75;
        }
        if (sequence == 2) {
            ignore_time_stop = 1;
            action_values[0] = 1;
            scale.y = scale.x = 0;
            rotation.x = 75;
        }
        if (sequence == 3) {
            channels.alpha = 0;
            action_values[0] = 1;
            channels.green = 0;
            channels.red = 0;
            scale.y = scale.x = ObjectSetup::RandomStep(20, 0.1f) + 1;
            action_values[0] = RandomRange(4) + 2.0f;
            if (RandomRange(100) <= 50) {
                action_values[0] *= -1;
            }
            rotation.x = 75;
        }
        if (sequence == 4) {
            if (linked_parent) {
                position.x = linked_parent->position.x +
                    Cos(-parameters[0]) * parameters[1] * direction;
                position.y = linked_parent->position.y + Sin(-parameters[0]) * parameters[1] * 0.2f;
            }
            scale.x = scale.y = 0.01f;
            collision_limit = 99;
            float args[3] = {0, 0, 5};
            SpawnChild(854, position.x, position.y, direction, layer, args, 3);
            args[2] = 6;
            SpawnChild(854, position.x, position.y, direction, layer, args, 3);
        }
        if (sequence == 5 || sequence == 6) {
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 7) {
            scale.y = scale.x = ObjectSetup::RandomStep(125, 0.01f) + 0.75f;
        }
        if (sequence == 8) {
            rotation.x = 75;
            collision_limit = 1;
        }
        if (sequence == 9) {
            channels.alpha = static_cast<unsigned char>(parameters[1]);
            channels.red = static_cast<unsigned char>(parameters[1]);
            channels.green = static_cast<unsigned char>(parameters[1]);
            channels.blue = static_cast<unsigned char>(parameters[1]);
            scale.y = scale.x = parameters[3];
            rotation.x = 75;
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 4) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            action_values[2] = 1;
        }
        if (sequence >= 5 && sequence <= 9) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence >= 15 && sequence <= 19) {
            collision_limit = 0;
        }
        if (sequence >= 20 && sequence <= 24) {
            action_values[0] = 0.6f;
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 2 || sequence == 4) {
            MovingParticle(*this);
        }
        if (sequence == 3) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 5) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            scale.y = scale.x = RandomRange(20) * 0.01f + 0.9f;
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            action_values[2] = 8;
            SetTrail(992 + (sequence == 1), 20, 20, 1, kBlendAdd);
        }
        if (sequence == 2 || sequence == 3) {
            action_values[0] = 1;
        }
        if (sequence == 4 || sequence == 5) {
            collision_limit = 1;
        }
        if (sequence == 6 || sequence == 7) {
            scale.y = scale.x = ObjectSetup::RandomStep(5, 0.1f) + 1;
        }
        if (sequence == 8 || sequence == 9) {
            action_values[0] = 1;
        }
        if (sequence == 10 || sequence == 11) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        break;
    case 860:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 1;
            channels.alpha = 0;
        }
        break;
    case 861:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            ObjectSetup::StartMotion(*this);
            rotation.z = parameters[0];
        }
        if (sequence == 2 || sequence == 3) {
            scale.y = scale.x = RandomRange(20) * 0.01f + 0.9f;
            rotation.z = parameters[0];
            collision_limit = 1;
            for (int i = 0; i < 3; ++i) {
                float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(10) + 6.0f,
                                 sequence + 2.0f};
                Spawn(861, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 4 || sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
            action_data[0] = static_cast<short>(5 - RandomRange(10));
        }
        break;
    case 862:
        // Sequence 3 is supplied only by a parent through SpawnChild.
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartColumn(*this, 512, 4, 10);
        }
        if (sequence == 1) {
            ColumnParticle(*this);
        }
        if (sequence == 2) {
            ColumnParticle(*this);
        }
        if (sequence == 3) {
            AttachCollision(linked_parent);
            StartColumn(*this, 480, 3, 3);
        }
        break;
    case 863:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 0.075f;
            collision_limit = 1;
            scale.y = scale.x = 0.1f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 1) {
            scale.x = 2;
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(20) * 0.1f + 1;
        }
        if (sequence == 3) {
            ignore_time_stop = 1;
        }
        if (sequence == 4) {
            action_values[0] = 17.5f;
            action_data[2] = 255;
            SetTrail(992, 30, 60, 2, kBlendAdd);
        }
        if (sequence == 5) {
            for (float i = 0; i < 5; ++i) {
                float args[3] = {i * 72, 0, 4};
                SpawnChild(863, position.x, position.y, direction, 1, args, 3);
            }
        }
        break;
    case 890:
        ignore_time_stop = 1;
        break;
    case 900:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            switch (g_Difficulty) {
            case 3:
                action_data[1] = static_cast<short>(RandomRange(5) + 20);
                break;
            case 2:
                action_data[1] = static_cast<short>(RandomRange(10) + 30);
                break;
            case 1:
                action_data[1] = static_cast<short>(RandomRange(20) + 40);
                break;
            case 0:
                action_data[1] = static_cast<short>(RandomRange(30) + 60);
                break;
            }
        }
        if (sequence == 1) {
            SpellParticle(*this);
        }
        if (sequence == 2) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.75f;
        }
        if (sequence == 3) {
            switch (g_Difficulty) {
            case 3:
                action_values[0] = 12;
                break;
            case 2:
                action_values[0] = 10;
                break;
            case 1:
                action_values[0] = 9;
                break;
            case 0:
                action_values[0] = 8;
                break;
            }
            for (float i = 0; i < parameters[3]; ++i) {
                float args[3] = {i * 360 / parameters[3], 0, 0};
                SpawnChild(900, position.x, position.y, direction, 1, args, 3);
            }
        }
        break;
    case 910:
        // Sequence 3 positions the sprite before it sets the next angle.
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        if (sequence == 2) {
            SpellParticle(*this);
        }
        if (sequence == 3) {
            position.x = fighter->position.x + Cos(-action_values[0]) * parameters[1] * direction;
            position.y = fighter->position.y + 100 + Sin(-action_values[0]) * parameters[1];
            action_values[0] = parameters[3] + parameters[0];
            scale.y = scale.x = 0.1f;
        }
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.y = 90;
        }
        if (sequence == 7 || sequence == 8) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(6) * 0.1f + 0.75f;
        }
        if (sequence == 9 || sequence == 10) {
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(6) * 0.1f + 0.75f;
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
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    default:
        InitializeCommonAction();
    }
}
