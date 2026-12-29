#include "fighters/marisa.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace {

typedef MarisaObject Object;

__forceinline void StartSpark(Object& object, float size, float base, bool change_angle) {
    object.scale.y = object.scale.x = RandomRange(200) * 0.01f + size;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.parameters[1] = RandomRange(15) * 0.1f + base;
    if (change_angle) {
        object.parameters[0] = static_cast<float>(RandomRange(360));
    }
}

__forceinline void StartComet(Object& object) {
    object.action_values[0] = RandomRange(10) - 5.0f;
    StartSpark(object, 1, 15, true);
}

// These effects draw directly from the shared generator.
__forceinline void StartDust(Object& object) {
    object.scale.y = object.scale.x = (RandomU32() % 100) * 0.01f + 1;
    object.rotation.z = static_cast<float>(RandomU32() % 360);
}

__forceinline void StartSpray(Object& object) {
    float args[4];
    for (int i = 0; i < 16; ++i) {
        args[0] = 80.0f - RandomRange(160);
        args[1] = RandomRange(250) * 0.1f + 10;
        args[2] = 3;
        args[3] = static_cast<float>(RandomRange(45));
        object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
    args[0] = 0;
    args[1] = 0;
    args[2] = 4;
    args[3] = 0;
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 4);
    ObjectSetup::StartMotion(object);
    object.rotation.z = object.parameters[0];
}

__forceinline void StartShadow(Object& object) {
    float args[] = {0, 0, 7};
    object.SpawnChild(820, object.position.x, object.position.y, object.direction, -1, args, 3);
    object.shadow_offset = -6;
    object.shadow = true;
}

__forceinline void ReadSpeed(Object& object) {
    object.speed.x = object.parameters[0];
    object.speed.y = object.parameters[1];
}

__forceinline void StartArc(Object& object) {
    if (object.sequence == 0) {
        ReadSpeed(object);
        object.shadow = true;
        object.shadow_offset = -6;
    }
    if (object.sequence == 1) {
        object.collision_limit = 1;
    }
    if (object.sequence == 2) {
        StartDust(object);
    }
}

__forceinline void Expand(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 2) {
        object.scale.y = object.scale.x = 2;
    }
}

__forceinline void SetBeamMask(Object& object, float width, float height) {
    object.SetMask(995);
    object.mask->scale.x = width;
    object.mask->scale.y = height;
    object.mask->position.x = 640;
    object.mask->position.y = 0;
    object.mask->direction = object.direction;
}

__forceinline void StartBeam(Object& object, short action, float first, float second, char limit) {
    object.SetRect(0, 0, 0, 256);
    object.scale.x = 1;
    object.collision_limit = limit;
    float args[] = {0, 0, first};
    object.SpawnChild(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = second;
    object.SpawnChild(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartSkillBeam(Object& object) {
    object.SetRect(0, 0, 0, 256);
    object.scale.x = 1;
    object.scale.y = object.parameters[0];
    object.collision_limit = 10;
    float args[] = {object.parameters[0], 0, 9};
    object.SpawnChild(826, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 11;
    object.SpawnChild(826, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.SetRect(0, 0, 0, 256);
}

__forceinline void SpawnBeams(Object& object) {
    float args[] = {0, 0, 7};
    object.SpawnChild(854, object.position.x + object.direction * 50, object.position.y,
                      object.direction, 1, args, 3);
    args[2] = 9;
    object.SpawnChild(854, object.position.x + object.direction * 50, object.position.y,
                      object.direction, 1, args, 3);
    object.action_values[0] = 10;
    object.action_values[1] = 7.5f;
}

__forceinline void StartFlash(Object& object, float size) {
    object.action_values[1] = RandomRange(9) - 4.0f;
    object.scale.y = object.scale.x = RandomRange(50) * 0.01f + size;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void StartLayers(Object& object) {
    object.action_values[0] = 5;
    object.collision_limit = 6;
    float args[] = {object.parameters[0], 0, 3, 0};
    object.Spawn(861, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 4;
    args[3] = 0;
    object.SpawnChild(861, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void StartRing(Object& object) {
    float args[3];
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(20);
        args[1] = RandomRange(5) + 20.0f;
        args[2] = 4;
        char layer = 1 - 2 * (Sin(-args[0]) > 0);
        object.Spawn(862, object.position.x, object.position.y, object.direction, layer, args, 3);
    }
    // The final sprite retains the angle of the last particle.
    args[1] = 0.75f;
    args[2] = 3;
    object.Spawn(862, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline void StartColumn(Object& object) {
    float args[4];
    args[0] = object.parameters[0];
    args[1] = 0;
    args[2] = 10;
    object.SpawnChild(869, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[1] = 5;
    args[2] = 9;
    args[3] = 0.2f;
    object.SpawnChild(869, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[1] = 15;
    args[3] = 0.4f;
    object.SpawnChild(869, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void StartStorySpark(Object& object, int spread, float scale) {
    object.scale.y = object.scale.x = RandomRange(spread) * 0.01f + scale;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void StartStoryBeam(Object& object) {
    object.SetRect(0, 0, 0, 256);
    object.scale.x = 1;
    object.scale.y = object.parameters[3];
    object.collision_limit = 99;
    float args[] = {object.parameters[0], 0, 9, object.parameters[3]};
    object.SpawnChild(920, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 11;
    object.SpawnChild(920, object.position.x, object.position.y, object.direction, 1, args, 4);
    object.SetRect(0, 0, 0, 256);
}

} // namespace

void MarisaObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        scale.y = scale.x = 2;
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 && parameters[3] != 0) {
            SetTrail(989, 15, 5, 1, kBlendAdd);
        }
        if (sequence > 1 && sequence < 6) {
            scale.y = scale.x = 1;
        }
        if (sequence == 7) {
            StartSpark(*this, 2, 10, false);
        }
        break;
    case 801:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            SetTrail(989, 20, 6, 2, kBlendAdd);
        }
        if (sequence == 1) {
            SetTrail(989, 20, 6, 2, kBlendAdd);
        }
        if (sequence == 2) {
            rotation.z = parameters[0] + RandomRange(80) - 40;
        }
        if (sequence == 3) {
            collision_limit = 3;
        }
        if (sequence == 4) {
            collision_limit = 5;
        }
        if (sequence == 5) {
            StartSpark(*this, 2, 10, true);
        }
        break;
    case 802:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = parameters[1] * 6 + 6;
            speed.y = parameters[1] * 6 + 12.5f;
        }
        if (sequence == 2) {
            StartComet(*this);
        }
        if (sequence == 3) {
            StartComet(*this);
        }
        break;
    case 803:
        collision_limit = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 2) {
            center.x = -40;
        }
        if (sequence == 4) {
            StartBeam(*this, 803, 3, 5, 10);
            SetRect(0, 0, 0, 256);
            action_values[2] = 35;
        }
        break;
    case 804:
        collision_limit = 1;
        break;
    case 809:
        scale.x = parameters[1];
        scale.y = parameters[1];
        channels.alpha = 128;
        ObjectSetup::SelectSequence(*this);
        rotation.z = parameters[0];
        break;
    case 810:
        rotation.z = static_cast<float>(RandomRange(360));
        ObjectSetup::SelectSequence(*this);
        scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        break;
    case 811:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 5;
            collision_limit = 1;
            StartSpray(*this);
        }
        if (sequence == 2) {
            action_values[0] = 1;
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(100) * 0.04f + 1;
            action_values[0] = RandomRange(20) - 10.0f;
            action_values[1] = RandomRange(20) + 5.0f;
        }
        if (sequence == 4) {
            action_values[0] = 1;
        }
        if (sequence == 5) {
            StartDust(*this);
        }
        break;
    case 812:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 2) {
            collision_limit = 4;
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(11) - 5.0f;
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 4 || sequence == 6) {
            collision_limit = 4;
            rotation.z = parameters[0];
        }
        break;
    case 817:
        skill_index = 9;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 1 || sequence == 6) {
            collision_limit = 6;
        }
        if (sequence == 5) {
            StartDust(*this);
        }
        break;
    case 820:
        skill_index = 2;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = parameters[1] * 6 + 3;
            speed.y = parameters[1] * 6 + 6;
            StartShadow(*this);
        }
        if (sequence == 1) {
            speed.y = -25;
            speed.x = 5;
            StartShadow(*this);
        }
        if (sequence == 5) {
            StartDust(*this);
        }
        if (sequence == 11) {
            rotation.x = 80;
            channels.alpha = 0;
        }
        break;
    case 821:
        skill_index = 6;
        collision_limit = 1;
        // This action receives the sequence first. Its two layers pass no speed.
        SetSequence(static_cast<short>(parameters[0]));
        if (sequence <= 2) {
            speed.x = 6;
            speed.y = 4.5f;
            speed.x = parameters[1];
            speed.y = parameters[2];
            shadow = true;
            shadow_offset = -6;
        }
        if (sequence == 5) {
            speed.y = parameters[1];
            float args[] = {7};
            Spawn(821, position.x, position.y, direction, 1, args, 1);
            args[0] = 8;
            Spawn(821, position.x, position.y, direction, -1, args, 1);
        }
        if (sequence == 6) {
            speed.y = 0;
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        StartArc(*this);
        break;
    case 825:
        skill_index = 3;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 3) {
            SetTrail(991 + sequence, 20, 6, 2, kBlendAdd);
        }
        action_data[0] = 0;
        break;
    case 826:
        skill_index = 7;
        collision_limit = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            center.x = -60;
            center.y = 0;
            scale.y = 1.2f;
        }
        if (sequence == 6) {
            center.x = -60;
            center.y = 0;
            scale.y = 1.8f;
        }
        if (sequence == 10) {
            StartSkillBeam(*this);
        }
        if (sequence == 9 || sequence == 11) {
            scale.y = scale.x = parameters[0];
        }
        break;
    case 827:
        action_values[1] = 255;
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        collision = kNoContact;
        if (sequence == 1) {
            scale.y = scale.x = 0;
        }
        if (sequence == 5) {
            scale.y = scale.x = ObjectSetup::RandomStep(150, 0.01f) + 1;
        }
        if (sequence == 7) {
            action_values[0] = 20;
            action_data[1] = (fighter->skill_levels[11] + 1) * 10;
            ObjectSetup::StartMotion(*this);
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
        Expand(*this);
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            skill_index = 5;
            collision_limit = 5;
        }
        break;
    case 850:
        collision_limit = 1;
        scale.x = 3;
        scale.y = 1.5f;
        Expand(*this);
        break;
    case 851:
        scale.x = 10;
        scale.y = 0;
        Expand(*this);
        break;
    case 852:
        scale.x = 4;
        scale.y = 0;
        rotation.z = -30;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.y = scale.x = 3;
        }
        if (sequence == 5) {
            scale.y = scale.x = 1;
            rotation.x = RandomU32() % 20 - 50.0f;
            rotation.y = RandomU32() % 20 + 50.0f;
            rotation.z = static_cast<float>(RandomU32() % 360);
        }
        break;
    case 853:
        scale.x = 4;
        scale.y = 0;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            SetBeamMask(*this, 22, 22);
        }
        if (sequence == 2) {
            scale.y = scale.x = 3;
        }
        if (sequence == 5) {
            scale.y = scale.x = 1;
            rotation.x = direction * parameters[0];
            rotation.y = RandomU32() % 20 + 50.0f;
            rotation.z = static_cast<float>(RandomU32() % 360);
        }
        if (sequence == 10) {
            ignore_time_stop = 1;
            action_values[0] = 1;
            scale.y = scale.x = 0;
            rotation.x = 75;
        }
        if (sequence == 11) {
            ignore_time_stop = 1;
            scale.y = scale.x = parameters[1];
            rotation.x = 75;
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 4) {
            SpawnBeams(*this);
        }
        if (sequence == 5) {
            rotation.x = RandomRange(100) - 50.0f;
            rotation.y = RandomRange(100) - 50.0f;
        }
        if (sequence == 7) {
            StartBeam(*this, 854, 6, 8, 1);
            action_values[2] = 15;
        }
        if (sequence == 9) {
            SetRect(0, 0, 0, 256);
            scale.x = 1;
            scale.y = 0.2f;
            action_values[2] = 15;
        }
        break;
    case 855:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 6) {
            collision = kNoContact;
            collision_limit = 1;
        }
        break;
    case 857:
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 4) {
            collision_limit = 1;
            collision = kNoContact;
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomU32() % 360);
        }
        break;
    case 858:
        if (RandomRange(100) <= 50) {
            action_values[0] = 8;
        } else {
            action_values[0] = -8;
        }
        ObjectSetup::SelectSequence(*this);
        SetFrame(static_cast<short>(parameters[3]));
        if (sequence < 4 && frame == 0) {
            rotation.z = static_cast<float>(RandomRange(360));
            float args[] = {0, 0, 4, static_cast<float>(sequence)};
            collision_limit = 1;
            collision = kNoContact;
            fighter->Spawn(858, position.x, position.y, direction, 1, args, 4);
        }
        if (sequence < 4 && frame == 1) {
            rotation.z = parameters[0];
        }
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            StartDust(*this);
        }
        if (sequence == 5) {
            ObjectSetup::StartMotion(*this);
            rotation.z = parameters[0];
            collision_limit = 1;
            float args[] = {0, 0, 7};
            Spawn(859, position.x, position.y, direction, 1, args, 3);
            scale.y = scale.x = 1.5f;
        }
        if (sequence == 8) {
            StartFlash(*this, 0.75f);
        }
        if (sequence == 9) {
            StartFlash(*this, 0.25f);
        }
        break;
    case 861:
        ObjectSetup::SelectSequence(*this);
        SetFrame(static_cast<short>(parameters[3]));
        if (sequence == 0) {
            StartLayers(*this);
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
            parameters[0] = static_cast<float>(RandomRange(360));
            parameters[1] = static_cast<float>(RandomRange(30) + 10);
            action_values[0] = RandomRange(20) - 10.0f;
            action_values[1] = RandomRange(20) + 5.0f;
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        if (sequence == 4) {
            action_values[0] = 5;
        }
        break;
    case 862:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(20) * 0.1f + 4;
            ReadSpeed(*this);
            shadow = true;
            shadow_offset = -6;
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
            collision_limit = 1;
            StartRing(*this);
        }
        if (sequence == 3) {
            rotation.x = 80;
        }
        if (sequence == 4) {
            StartDust(*this);
            action_values[1] = RandomRange(10) - 5.0f;
        }
        break;
    case 864:
        ObjectSetup::SelectSequence(*this);
        StartArc(*this);
        break;
    case 865:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 8) {
            rotation.z = parameters[0];
            collision_limit = 1;
        }
        if (sequence == 19) {
            scale.x = 2;
            collision_limit = 1;
            if (linked_parent) {
                rotation.z = Sin(-linked_parent->parameters[0] - fighter->unknown_898[0]) * -4;
            }
            scale.y = 0.1f;
        }
        if (sequence == 24) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + scale.x;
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
            StartColumn(*this);
        }
        if (sequence == 12) {
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.5f;
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            collision_limit = 1;
            float args[] = {0, 0, 4};
            Spawn(900, position.x, position.y, direction, 1, args, 3);
            scale.y = scale.x = RandomRange(30) * 0.01f + 0.8f;
            action_values[2] = RandomRange(5) + 2.0f;
        }
        if (sequence == 12) {
            switch (g_Difficulty) {
            case 3:
                action_data[1] = 240;
                break;
            case 2:
                action_data[1] = 180;
                break;
            case 1:
            case 0:
                action_data[1] = 120;
                break;
            }
        }
        if (sequence == 13) {
            collision_limit = 0;
            scale.y = scale.x = 0.1f;
        }
        if (sequence >= 14 && sequence <= 17) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        }
        if (sequence == 18) {
            collision_limit = 1;
        }
        break;
    case 910:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = parameters[0];
            collision_limit = 1;
            SetTrail(993, 40, 60, 1, kBlendAdd);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 1) {
            StartStorySpark(*this, 50, 0.5f);
            action_values[1] = RandomRange(10) - 5.0f;
        }
        if (sequence == 2) {
            StartStorySpark(*this, 75, 1);
            action_values[1] = RandomRange(10) - 5.0f;
        }
        if (sequence >= 5 && sequence <= 7) {
            collision_limit = 1;
        }
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            center.x = -60;
            center.y = 0;
            scale.y = 1.2f;
        }
        if (sequence == 1) {
            StartStorySpark(*this, 75, 0.75f);
        }
        if (sequence == 2) {
            collision_limit = 1;
            StartStorySpark(*this, 75, 0.75f);
        }
        if (sequence == 6) {
            channels.alpha = 0;
        }
        if (sequence == 10) {
            StartStoryBeam(*this);
        }
        if (sequence == 9 || sequence == 11) {
            scale.y = scale.x = parameters[3];
        }
        if (sequence == 12) {
            SetBeamMask(*this, 25, 10);
            rotation.z = parameters[0];
            StartStoryBeam(*this);
        }
        break;
    case 921:
        rotation.z = static_cast<float>(RandomRange(360));
        ObjectSetup::SelectSequence(*this);
        collision_limit = 1;
        ObjectSetup::StartMotion(*this);
        scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 7) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(12) - 6.0f;
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
            action_values[1] = direction * fighter->attack_frame->effect_x + fighter->position.x;
            action_values[2] = fighter->position.y - fighter->attack_frame->effect_y;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 990:
        screen_space = false;
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 4) {
            ReadSpeed(*this);
        }
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
