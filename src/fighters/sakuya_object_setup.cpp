#include "fighters/sakuya.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef SakuyaObject Object;

__forceinline void SelectPositive(Object& object) {
    if (object.parameters[2] > 0) {
        ObjectSetup::SelectSequence(object);
    }
}

__forceinline void StartAngle(Object& object) {
    object.collision_limit = 1;
    object.rotation.z = object.parameters[0];
    SelectPositive(object);
}

__forceinline void AttachLayer(Object& object, short action, float angle, float sequence) {
    float args[3];
    args[0] = angle;
    args[1] = 0;
    args[2] = sequence;
    object.SpawnChild(action, object.position.x, object.position.y, object.direction, -1,
                      args, 3);
}

__forceinline void StartMoving(Object& object, short action, float sequence) {
    ObjectSetup::StartMotion(object);
    AttachLayer(object, action, object.parameters[0], sequence);
}

__forceinline void StartAimed(Object& object, short action) {
    ObjectSetup::StartMotion(object);
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
    AttachLayer(object, action, object.rotation.z, 3);
}

__forceinline void StartRing(Object& object, float (&args)[4]) {
    if (object.parameters[0] == 0) {
        float count = object.fighter->skill_levels[4] + 8.0f;
        if (object.direction == 1) {
            for (float i = 0; i < count - 1; ++i) {
                args[0] = static_cast<float>((i + 1) * (360.0 / count));
                args[1] = object.parameters[1];
                args[2] = 0;
                args[3] = object.parameters[3];
                object.SpawnChild(815, object.position.x, object.position.y,
                                  object.direction, 1, args, 4);
            }
            for (float i = 0; i < count; ++i) {
                args[0] = static_cast<float>(i * (360.0 / count));
                args[1] = object.parameters[1];
                args[2] = 0;
                args[3] = object.parameters[3];
                object.SpawnChild(815, object.position.x, object.position.y,
                                  -object.direction, 1, args, 4);
            }
        }
    }
    if (object.linked_parent) {
        object.AttachCollision(object.linked_parent);
    }
}

__forceinline void StartTrail(Object& object) {
    ObjectSetup::StartMotion(object);
    object.SetTrail(994, 6, 10, 2, kBlendAdd);
    AttachLayer(object, 821, object.parameters[0], 2);
}

__forceinline void RandomTilt(Object& object) {
    double offset = (RandomRange(100) < 50) * 180;
    object.rotation.x = RandomRange(50) + 30.0f + offset;
    object.rotation.z = static_cast<float>(RandomRange(60));
    object.rotation.y = RandomRange(90) - 25.0f;
}

__forceinline void StartHalo(Object& object, short action, float (&args)[4]) {
    object.scale.y = object.scale.x = 0;
    object.channels.alpha = 128;
    args[0] = object.parameters[0];
    args[1] = 0;
    args[2] = 1;
    object.SpawnChild(action, object.position.x, object.position.y, 1, -1, args, 3);
    args[2] = 2;
    object.SpawnChild(action, object.position.x, object.position.y, 1, -1, args, 3);
    args[2] = 3;
    object.SpawnChild(action, object.position.x, object.position.y, 1, -1, args, 3);
    ObjectSetup::StartMotion(object);
}

__forceinline void SetFade(Object& object) {
    if (object.sequence == 4) {
        object.action_values[0] = 0.75f;
    }
    if (object.sequence == 5) {
        object.action_values[0] = 0.75f;
    }
    if (object.sequence == 6) {
        object.action_values[0] = 0.9f;
    }
}

__forceinline void StartHaloLayers(Object& object, short action, float (&args)[4]) {
    SelectPositive(object);
    if (object.sequence == 0) {
        StartHalo(object, action, args);
    }
    if (object.sequence == 1) {
        object.scale.y = object.scale.x = 0;
    }
    if (object.sequence == 2) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = 0;
    }
    if (object.sequence == 3) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = 0;
    }
    SetFade(object);
}

__forceinline void StartWideTrail(Object& object, char limit) {
    object.collision_limit = limit;
    object.SetTrail(990, 15, 20, 1, kBlendAdd);
    float args[] = {object.parameters[0], 0, 1};
    object.SpawnChild(860, object.position.x, object.position.y, object.direction, -1, args, 3);
    args[2] = 5;
    object.SpawnChild(860, object.position.x, object.position.y, object.direction, -1, args, 3);
    args[2] = 6;
    object.SpawnChild(860, object.position.x, object.position.y, object.direction, -1, args, 3);
    ObjectSetup::StartMotion(object);
    object.rotation.z = object.parameters[0];
}

__forceinline void StartFlare(Object& object) {
    object.scale.y = object.scale.x = 0;
    float args[3] = {0, 0, 2};
    object.SpawnChild(862, object.position.x, object.position.y, 1, 1, args, 3);
    args[2] = 3;
    object.SpawnChild(862, object.position.x, object.position.y, 1, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = 15;
    args[2] = 4;
    object.Spawn(862, object.position.x, object.position.y, 1, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = 15;
    args[2] = 5;
    object.Spawn(862, object.position.x, object.position.y, 1, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = -15;
    args[2] = 6;
    object.Spawn(862, object.position.x, object.position.y, 1, 1, args, 3);
}

__forceinline void StartStoryLayer(Object& object, short action) {
    object.rotation.z = object.parameters[0];
    SelectPositive(object);
    if (object.sequence <= 1) {
        object.action_values[1] = 10;
        object.action_values[0] = RandomRange(10) + 20.0f;
        if (RandomRange(100) < 50) {
            object.action_values[0] *= -1;
        }
        object.collision_limit = 1;
        object.ignore_time_stop = 1;
        StartMoving(object, action, 3);
    }
    if (object.sequence == 2) {
        object.collision_limit = 1;
        StartMoving(object, action, 3);
    }
    if (object.sequence == 3) {
        object.ignore_time_stop = 1;
        object.rotation.z = object.parameters[0];
    }
}

} // namespace

void SakuyaObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    // Actions that pass up to four arguments reuse the frame-local buffer.
    float full[4];
    switch (action) {
    case 800:
        StartAngle(*this);
        if (sequence <= 2) {
            StartMoving(*this, 800, 3);
        }
        if (sequence >= 4 && sequence <= 6) {
            StartMoving(*this, 800, 7);
        }
        break;
    case 801:
        StartAngle(*this);
        if (sequence <= 2) {
            StartMoving(*this, 801, 3);
        }
        break;
    case 802:
        StartAngle(*this);
        if (sequence <= 2) {
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 803:
        collision_limit = 1;
        rotation.z = parameters[0];
        action_values[1] = 255;
        SelectPositive(*this);
        if (sequence == 0 || sequence == 3) {
            ObjectSetup::StartMotion(*this);
            AttachLayer(*this, 803, rotation.z, 2);
        }
        break;
    case 804:
        StartAngle(*this);
        break;
    case 805:
        StartAngle(*this);
        break;
    case 810:
        rotation.x = 0;
        skill_index = 0;
        rotation.y = 0;
        ignore_time_stop = 1;
        SelectPositive(*this);
        break;
    case 811:
        skill_index = 1;
        collision_limit = 3;
        SelectPositive(*this);
        if (sequence == 0) {
            StartAimed(*this, 811);
        }
        break;
    case 812:
        skill_index = 2;
        StartAngle(*this);
        if (sequence == 0) {
            AttachLayer(*this, 812, parameters[0], 1);
        }
        break;
    case 813:
        action_values[0] = 1;
        skill_index = 3;
        ignore_time_stop = 1;
        SelectPositive(*this);
        if (sequence <= 5) {
            rotation.z = RandomRange(90) - 45.0f;
            action_data[0] = static_cast<short>(RandomRange(11));
            action_data[1] = static_cast<short>(RandomRange(11));
            action_data[2] = static_cast<short>(RandomRange(11));
            action_data[3] = static_cast<short>(RandomRange(5));
            action_data[4] = static_cast<short>(RandomRange(5));
            speed.x = RandomRange(9) - 4.0f;
            speed.y = -static_cast<float>(RandomRange(10)) * 0.1f;
        }
        if (sequence == 6 || sequence == 7 || sequence == 9 || sequence == 10) {
            speed.y = parameters[1];
            speed.x = parameters[0];
        }
        break;
    case 815:
        skill_index = 4;
        rotation.x = 0;
        rotation.y = 0;
        action_data[0] = static_cast<short>(position.x);
        action_data[1] = static_cast<short>(position.y);
        collision_limit = 4;
        if (fighter->skill_levels[4] >= 2) {
            collision_limit = 5;
        }
        if (fighter->skill_levels[4] >= 4) {
            collision_limit = 6;
        }
        collision = kNoContact;
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            StartRing(*this, full);
        }
        if (sequence == 2) {
            action_values[0] = 0.5f;
        }
        if (sequence == 3) {
            action_values[0] = 0.5f;
        }
        if (sequence == 4) {
            action_values[0] = 0.6f;
        }
        if (sequence == 5) {
            rotation.z = parameters[0];
        }
        break;
    case 816:
        action_values[1] = 255;
        skill_index = 5;
        SelectPositive(*this);
        if (sequence == 0) {
            if (fighter->skill_levels[5] == 4) {
                collision_limit = 6;
                if (parameters[3] == 1) {
                    collision_limit = 7;
                }
            } else {
                collision_limit = 5;
                if (parameters[3] == 1) {
                    collision_limit = 6;
                }
            }
            StartAimed(*this, 816);
        }
        if (sequence == 4) {
            if (fighter->skill_levels[5] == 4) {
                collision_limit = 5;
                if (parameters[3] == 1) {
                    collision_limit = 7;
                }
            } else if (fighter->skill_levels[5] == 3) {
                collision_limit = 4;
                if (parameters[3] == 1) {
                    collision_limit = 6;
                }
            } else {
                collision_limit = 3;
                if (parameters[3] == 1) {
                    collision_limit = 5;
                }
            }
            StartAimed(*this, 816);
        }
        if (sequence == 8) {
            rotation.z = parameters[0];
        }
        break;
    case 817:
        skill_index = 6;
        StartAngle(*this);
        if (sequence <= 2) {
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 818:
        skill_index = 7;
        collision_limit = 1;
        rotation.z = parameters[0];
        collision = kNoContact;
        SelectPositive(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            ignore_time_stop = 1;
            scale.y = scale.x = 1.5f;
        }
        break;
    case 820: {
        float args[3];
        skill_index = 8;
        collision_limit = 1;
        SelectPositive(*this);
        if (sequence == 0) {
            action_values[0] = 7;
            ignore_time_stop = 1;
            position.x = Cos(-parameters[0]) * parameters[1] * direction +
                         fighter->owner->position.x;
            position.y = fighter->owner->position.y - Sin(-parameters[0]) * parameters[1] + 100.0;
            args[0] = rotation.z;
            args[1] = 0;
            args[2] = 4;
            SpawnChild(820, position.x, position.y, direction, -1, args, 3);
        }
        if (sequence == 1) {
            StartTrail(*this);
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            fighter->PlayCharacterSound(11);
        }
        if (sequence == 4) {
            ignore_time_stop = 1;
        }
        break;
    }
    case 821:
        skill_index = 9;
        StartAngle(*this);
        if (sequence == 0) {
            StartMoving(*this, 821, 3);
        }
        if (sequence == 1) {
            StartTrail(*this);
        }
        break;
    case 822:
        skill_index = 10;
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            AttachLayer(*this, 822, parameters[0], 4);
        }
        if (sequence == 2) {
            channels.alpha = 128;
            AttachLayer(*this, 822, parameters[0], 3);
            render_mode = kGrayscale;
        }
        if (sequence == 3) {
            channels.alpha = 0;
        }
        break;
    case 823:
        skill_index = 11;
        rotation.z = parameters[0];
        ignore_time_stop = 1;
        SelectPositive(*this);
        if (sequence == 0) {
            collision_limit = 1;
            render_mode = kGrayscale;
        }
        if (sequence == 6) {
            collision_limit = 1;
            render_mode = kGrayscale;
        }
        break;
    case 849:
        ignore_time_stop = 1;
        SelectPositive(*this);
        break;
    case 850:
        StartAngle(*this);
        break;
    case 851:
        ignore_time_stop = 1;
        channels.alpha = 0;
        SelectPositive(*this);
        break;
    case 852:
        scale.y = scale.x = RandomRange(7) * 0.1f + 1;
        RandomTilt(*this);
        SelectPositive(*this);
        if (sequence == 0) {
            speed.x = static_cast<float>(RandomRange(12));
        }
        if (sequence == 1) {
            collision_limit = 1;
            SetVelocity(RandomRange(90) - 45.0f, 20);
        }
        break;
    case 853:
        StartAngle(*this);
        if (sequence == 1) {
            full[0] = parameters[0];
            full[1] = 0;
            full[2] = 4;
            full[3] = 0;
            SpawnChild(853, position.x, position.y, direction, -1, full, 4);
            full[2] = 5;
            SpawnChild(853, position.x, position.y, direction, -1, full, 4);
        }
        break;
    case 854:
        ignore_time_stop = 1;
        channels.alpha = 0;
        SelectPositive(*this);
        break;
    case 855:
        SelectPositive(*this);
        if (sequence == 0) {
            speed.x = static_cast<float>(RandomRange(12));
            scale.y = scale.x = RandomRange(9) * 0.1f + 1.7f;
            RandomTilt(*this);
        }
        if (sequence == 1) {
            scale.y = 2;
            parameters[1] = 60;
            parameters[0] = RandomRange(40) - 20.0f;
            rotation.z = parameters[0];
        }
        if (sequence == 2) {
            collision_limit = 1;
            SetVelocity(RandomRange(80) - 40.0f, 60);
        }
        break;
    case 856:
        collision_limit = 1;
        SelectPositive(*this);
        if (sequence == 0) {
            StartAimed(*this, 856);
        }
        break;
    case 857:
        StartAngle(*this);
        if (sequence == 0 || sequence == 1) {
            ObjectSetup::StartMotion(*this);
            if (sequence == 0) {
                AttachLayer(*this, 857, parameters[0], 2);
            }
            if (sequence == 1) {
                AttachLayer(*this, 857, parameters[0], 3);
            }
        }
        break;
    case 858:
        StartAngle(*this);
        if (sequence == 0) {
            full[0] = parameters[0];
            full[1] = 0;
            full[2] = 1;
            full[3] = 0;
            SpawnChild(858, position.x, position.y, direction, -1, full, 3);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            full[0] = 0;
            full[1] = 0;
            full[2] = 3;
            full[3] = 0;
            Spawn(858, position.x, position.y, direction, 1, full, 4);
        }
        break;
    case 859:
        StartHaloLayers(*this, 859, full);
        break;
    case 860:
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            SetTrail(990, 4, 10, 1, kBlendAdd);
            ObjectSetup::StartMotion(*this);
            rotation.z = -Atan2(speed.y, speed.x);
        }
        if (sequence == 2) {
            float args[] = {0, 0, 3};
            Spawn(860, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 3) {
            action_values[0] = 0.4f;
        }
        if (sequence == 4) {
            StartWideTrail(*this, 10);
        }
        if (sequence == 8) {
            StartWideTrail(*this, 8);
        }
        if (sequence == 5) {
            scale.y = scale.x = 2;
        }
        if (sequence == 6) {
            scale.y = scale.x = 2;
            action_values[0] = 0.4f;
        }
        if (sequence == 7) {
            action_values[0] = 0.4f;
        }
        break;
    case 861:
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
            channels.alpha = 0;
        }
        if (sequence == 1) {
            render_mode = kGrayscale;
            channels.alpha = 128;
            AttachLayer(*this, 861, parameters[0], 2);
        }
        if (sequence == 2) {
            channels.alpha = 0;
        }
        if (sequence == 3) {
            ignore_time_stop = 1;
            channels.alpha = 128;
        }
        break;
    case 862:
        ignore_time_stop = 1;
        SelectPositive(*this);
        if (sequence == 0) {
            StartHalo(*this, 859, full);
        }
        if (sequence == 1) {
            StartFlare(*this);
        }
        if (sequence == 2) {
            rotation.z = 0;
            scale.y = scale.x = 0;
        }
        if (sequence == 3) {
            rotation.z = 0;
            scale.y = scale.x = 0;
        }
        SetFade(*this);
        if (sequence == 7) {
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        if (sequence == 8) {
            ignore_time_stop = 1;
        }
        if (sequence == 9) {
            ignore_time_stop = 1;
            action_values[0] += 3.0f - RandomRange(7);
            action_values[1] += 5.0f - RandomRange(11);
            action_values[2] += 5.0f - RandomRange(11);
            rotation.x = static_cast<float>(RandomRange(360));
            rotation.y = static_cast<float>(RandomRange(360));
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 10) {
            ignore_time_stop = 1;
        }
        break;
    case 900:
        collision_limit = 1;
        SelectPositive(*this);
        if (sequence == 0) {
            StartAimed(*this, 856);
        }
        break;
    case 901:
        StartHaloLayers(*this, 901, full);
        if (sequence == 7) {
            rotation.z = parameters[0];
            collision_limit = 1;
            StartMoving(*this, 901, 8);
        }
        if (sequence == 8) {
            rotation.z = parameters[0];
        }
        break;
    case 920:
        StartStoryLayer(*this, 920);
        break;
    case 930:
        StartStoryLayer(*this, 930);
        break;
    case 980:
        InitializeParticles();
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
        break;
    case 998:
        break;
    }
}
