#include "fighters/meirin.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef MeirinObject Object;

__forceinline void StartSpark(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    ObjectSetup::StartMotion(object);
    object.scale.y = object.scale.x = RandomRange(20) * 0.1f + 1;
    object.action_values[0] = 10.0f - RandomRange(20);
}

__forceinline void StartArc(Object& object, bool moving, bool solid) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence >= 0 && object.sequence <= 6) {
        if (solid) {
            object.collision_limit = 1;
        }
        object.rotation.z = object.parameters[0];
        if (moving) {
            ObjectSetup::StartMotion(object);
            object.scale.y = object.scale.x = RandomRange(40) * 0.01f + 0.8f;
        }
    }
    if (object.sequence >= 7 && object.sequence <= 13) {
        StartSpark(object);
    }
}

__forceinline void StartSwirl(Object& object) {
    if (object.sequence > 0 && object.sequence < 8) {
        object.action_values[0] = 6.0f - RandomRange(12);
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = RandomRange(100) * 0.01f + 0.75f;
    }
    if (object.sequence == 8) {
        object.rotation.y = 70;
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void StartTint(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 1) {
        object.scale.y = object.scale.x = 0.25f;
    }
    if (object.sequence == 2) {
        object.SetHue(static_cast<int>(object.parameters[3]));
        object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
    }
}

__forceinline void StartOverlay(Object& object) {
    if (object.sequence == 0) {
        object.channels.alpha = 0;
        object.channels.blue = 0;
        object.channels.green = 0;
    }
    if (object.sequence == 1) {
        object.scale.x = 2;
        object.scale.y = 0.2f;
        object.action_values[0] = 0.25f;
    }
    if (object.sequence == 2) {
        object.channels.alpha = 0;
        object.channels.blue = 0;
        object.channels.green = 0;
    }
}

__forceinline void SpawnRing(Object& object, float speed) {
    for (float i = 0; i < 7; ++i) {
        float args[] = {static_cast<float>(i * 360.0 / 7), speed, 6};
        object.Spawn(820, object.position.x, object.position.y, object.direction,
                     1 - Sin(-args[0]) * 2 >= 0, args, 3);
    }
    object.collision_limit = 1;
    object.action_values[0] = 0.3f;
}

__forceinline void StartBurst(Object& object, short action, bool blue) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.scale.y = object.scale.x = 0.05f;
        if (blue) {
            object.collision_limit = 5;
        }
        object.ignore_time_stop = 1;
        float args[] = {0, 0, 2};
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 3;
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 2) {
        object.channels.alpha = 0;
        if (blue) {
            object.channels.green = 0;
            object.channels.red = 0;
        }
        object.scale.y = object.scale.x = 4;
        object.ignore_time_stop = 1;
    }
    if (object.sequence == 3) {
        object.channels.alpha = 0;
        if (blue) {
            object.channels.green = 0;
            object.channels.red = 0;
        }
        object.scale.y = object.scale.x = 3;
        object.ignore_time_stop = 1;
    }
    if (object.sequence == 4) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.rotation.y = 75.0f - RandomRange(150);
        object.rotation.x = 75.0f - RandomRange(150);
    }
}

__forceinline void TransformMotion(Object& object, float angle) {
    object.SetHue(0);
    object.TransformPolar(object.parameters[0], object.parameters[1], angle, 1, 0.25f);
    object.parameters[0] = object.transformed_angle;
    object.parameters[1] = object.transformed_length;
}

__forceinline void StartTilt(Object& object, bool wide) {
    object.rotation.z = object.parameters[0];
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 1) {
        object.action_values[0] = 0.3f;
    }
    if (object.sequence == 2) {
        object.action_values[0] = 0.45f;
    }
    if (object.sequence == 4) {
        if (wide) {
            object.scale.y = object.scale.x = 2;
        }
        TransformMotion(object, -45);
    }
}

__forceinline void StartHue(Object& object) {
    if (object.sequence == 14) {
        object.rotation.z = object.parameters[0];
        object.rotation.x = RandomRange(90) - 45.0f;
        object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
        object.SetHue(static_cast<int>(object.parameters[3]) * 45);
    }
}

__forceinline void StartFan(Object& object, bool spin) {
    object.action_values[0] = 20;
    if (spin) {
        object.action_values[1] = 0.5f;
    }
    object.scale.y = object.scale.x = 0.25f;
    object.rotation.x = 84;
}

__forceinline void SpawnFan(Object& object) {
    for (int i = 0; i < 26; ++i) {
        float args[] = {-30.0f - RandomRange(120), RandomRange(20) + 10.0f, RandomRange(7) + 3.0f};
        object.Spawn(858, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartAtFrame(Object& object, bool tint) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(12) - 6.0f;
    object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
    if (tint) {
        object.SetHue(RandomRange(360));
    }
    object.action_values[1] = object.direction * object.fighter->attack_frame->effect_x +
                              object.fighter->position.x;
    object.action_values[2] = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

} // namespace

void MeirinObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.y = scale.x = parameters[1];
            action_values[0] = scale.x * 0.5f;
        }
        break;
    case 801:
        StartArc(*this, false, true);
        break;
    case 802:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 3) {
            action_values[0] = 0.5f;
        }
        break;
    case 805:
        collision_limit = 3;
        ObjectSetup::SelectSequence(*this);
        break;
    case 806:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
            float args[] = {0, 0, 2, 0};
            SpawnChild(806, position.x, position.y, direction, 1, args, 4);
            SetTrail(993, 40, 20, 2, kBlendAdd);
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = static_cast<float>(RandomRange(360));
            rotation.x = static_cast<float>(RandomRange(360));
        }
        break;
    case 809:
        scale.x = parameters[1];
        scale.y = parameters[1];
        channels.alpha = 128;
        ObjectSetup::SelectSequence(*this);
        rotation.z = parameters[0];
        break;
    case 810:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.1f;
        }
        StartSwirl(*this);
        break;
    case 811:
        skill_index = 4;
        StartArc(*this, false, true);
        if (sequence == 14) {
            action_values[0] = 0.4f;
        }
        break;
    case 812:
        skill_index = 8;
        StartTint(*this);
        break;
    case 815:
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 5) {
            rotation.z = -45;
            action_values[1] = 35;
        }
        if (sequence == 1) {
            rotation.x = 45;
            rotation.y = static_cast<float>(direction * -45);
            action_values[0] = 0.5f;
        }
        if (sequence == 2) {
            rotation.x = 45;
            rotation.y = static_cast<float>(direction * -45);
            action_values[0] = 1;
        }
        if (sequence == 3) {
            rotation.x = 45;
            rotation.y = static_cast<float>(direction * -45);
            action_values[0] = 0.5f;
        }
        break;
    case 816:
        skill_index = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[0] = 0.8f;
        }
        if (sequence == 2) {
            action_values[0] = 1;
        }
        if (sequence == 3) {
            action_values[0] = RandomRange(13) - 6.0f;
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
        }
        break;
    case 817:
        skill_index = 9;
        ObjectSetup::SelectSequence(*this);
        StartOverlay(*this);
        break;
    case 820:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            action_values[0] = 0.3f;
            collision_limit = 1;
        }
        if (sequence == 2 || sequence == 3) {
            action_values[0] = 0.3f;
            collision_limit = 1;
        }
        if (sequence == 4) {
            SpawnRing(*this, 15);
        }
        if (sequence == 5) {
            SpawnRing(*this, 22.5f);
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence >= 2) {
            collision_limit = 1;
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 1) {
            position.y -= 20;
            rotation.z = -45;
            scale.x = RandomRange(7) * 0.1f + 0.5f;
            scale.y = RandomRange(7) * 0.1f + 0.5f;
            SetMask(995);
            mask->scale.y = mask->scale.x = 10;
            mask->position.x = position.x;
            mask->position.y = GroundHeight();
            mask->direction = direction;
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1 || sequence == 2) {
            collision_limit = 1;
        }
        break;
    case 826:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            scale.y = scale.x = 0;
        }
        if (sequence == 2) {
            SetHue(static_cast<int>(parameters[0]));
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 3) {
            collision_limit = 3;
            if (parameters[3] >= 2) {
                collision_limit = 4;
            }
            if (parameters[3] >= 5) {
                ++collision_limit;
            }
            if (parameters[3] >= 10) {
                ++collision_limit;
            }
            float args[] = {0, 0, 4};
            SpawnChild(826, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 5) {
            SetHue(static_cast<int>(parameters[0]));
        }
        if (sequence == 6) {
            collision_limit = 1;
        }
        if (sequence == 7) {
            channels.alpha = 0;
            scale.y = scale.x = RandomRange(6) * 0.1f + 0.75f;
            action_values[0] = RandomRange(29) * 0.1f - 1.4f;
            action_values[1] = RandomRange(29) * 0.1f - 1.4f;
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = 15.0f - RandomRange(30);
            rotation.x = 15.0f - RandomRange(30);
            rotation.y += 40;
            rotation.x -= direction * 25;
        }
        break;
    case 827:
        skill_index = 11;
        StartArc(*this, true, true);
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
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[1] = RandomRange(9) - 4.0f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.8f;
        }
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[1] = RandomRange(11) - 5.0f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 1;
        }
        if (sequence >= 2 && sequence <= 8) {
            ObjectSetup::StartMotion(*this);
            StartSpark(*this);
        }
        break;
    case 852:
        StartBurst(*this, 852, true);
        break;
    case 853:
        StartBurst(*this, 853, false);
        if (sequence == 5) {
            scale.y = scale.x = 1.75f;
            channels.alpha = 0;
            action_values[0] = RandomRange(5) - 2.0f;
            action_values[1] = RandomRange(5) - 2.0f;
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = 20.0f - RandomRange(40);
            rotation.x = 20.0f - RandomRange(40);
        }
        break;
    case 854:
        StartTilt(*this, false);
        break;
    case 855:
        StartTilt(*this, true);
        break;
    case 856:
        StartArc(*this, false, false);
        StartHue(*this);
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            StartFan(*this, false);
        }
        if (sequence == 4) {
            StartFan(*this, false);
            SpawnFan(*this);
        }
        if (sequence == 5) {
            scale.y = scale.x = 2;
            TransformMotion(*this, -25);
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            scale.y = scale.x = 0.05f;
            position.x = Cos(-parameters[0]) * parameters[1] * direction + action_values[0];
            // Both axes use the saved X coordinate in this sequence.
            position.y = Sin(-parameters[0]) * parameters[1] + action_values[0];
        }
        if (sequence == 2) {
            StartFan(*this, true);
            SpawnFan(*this);
        }
        if (sequence >= 3 && sequence <= 9) {
            StartSpark(*this);
        }
        StartHue(*this);
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            SetHue(static_cast<int>(parameters[3]));
            scale.y = scale.x = RandomRange(50) * 0.01f + 1.75f;
        }
        if (sequence == 4) {
            scale.y = scale.x = 2;
            TransformMotion(*this, 90);
        }
        if (sequence == 6) {
            channels.alpha = 0;
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 7) {
            scale.y = scale.x = RandomRange(30) * 0.1f + 0.5f;
            SetHue(0);
        }
        break;
    case 861:
        ObjectSetup::SelectSequence(*this);
        ignore_time_stop = 1;
        StartOverlay(*this);
        break;
    case 900:
        StartTint(*this);
        if (sequence >= 5 && sequence <= 11) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        break;
    case 901:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.1f;
            if (parameters[3] > 1) {
                AttachCollision(fighter);
            }
        }
        StartSwirl(*this);
        if (sequence == 10) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
            SetHue(static_cast<int>(parameters[3]));
        }
        break;
    case 902:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            collision_limit = 1;
            action_values[0] = 0.3f;
        }
        if (sequence == 2) {
            SpawnRing(*this, 22.5f);
        }
        break;
    case 910:
        StartArc(*this, true, true);
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartAtFrame(*this, true);
        }
        if (sequence == 1) {
            StartAtFrame(*this, false);
        }
        break;
    case 989:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[] = {0, 0, 1};
            SpawnChild(989, position.x, position.y, direction, 1, args, 3);
            channels.red = 0;
            channels.green = 0;
            channels.blue = 0;
        }
        if (sequence == 1) {
            channels.alpha = 0;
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
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        break;
    default:
        InitializeCommonAction();
    }
}
