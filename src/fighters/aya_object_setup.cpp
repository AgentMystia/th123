#include "fighters/aya.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef AyaObject Object;

__forceinline void StartGust(Object& object, short action) {
    ObjectSetup::SelectSequence(object);
    switch (object.sequence) {
    case 0: {
        object.collision_limit = 1;
        object.rotation.z = object.parameters[0];
        float args[3] = {0, 0, 1};
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
        break;
    }
    case 2:
        object.scale.y = object.scale.x = (RandomU32() % 10) * 0.1f + 1;
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(20) + 10.0f;
        object.rotation.y = RandomRange(25) + 50.0f;
        object.rotation.x = object.direction * object.parameters[0];
        break;
    }
}

__forceinline void RandomTilt(Object& object) {
    object.scale.y = object.scale.x = (RandomU32() % 50) * 0.01f;
    object.rotation.x = (RandomU32() % 60) + 60.0f;
    object.rotation.y = (RandomU32() % 60) - 30.0f;
    object.rotation.z = static_cast<float>(RandomU32() % 360);
}

__forceinline void RandomSprite(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
}

__forceinline void StartTilt(Object& object) {
    object.action_values[0] = 0.3f;
    object.scale.y = object.scale.x = 0.25f;
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 1) {
        object.rotation.x = object.parameters[0];
        object.rotation.y = object.parameters[1];
    }
}

__forceinline void AimTrail(Object& object) {
    object.SetTrail(991, 100, 10, 1, kBlendAdd);
    object.parameters[0] = -Atan2(object.opponent->position.y + 100 - object.position.y,
                                  (object.opponent->position.x - object.position.x) *
                                      object.direction);
    if (object.parameters[0] > 10) {
        object.parameters[0] = 10;
    }
    if (object.parameters[0] < -10) {
        object.parameters[0] = -10;
    }
}

} // namespace

void AyaObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        scale.y = scale.x = 2;
        rotation.z = parameters[0];
        action_data[0] = 3;
        ObjectSetup::SelectSequence(*this);
        break;
    case 801:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 803:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
        }
        break;
    case 804:
        collision_limit = 1;
        rotation.z = parameters[0];
        break;
    case 807:
        collision_limit = 1;
        scale.y = scale.x = 2;
        rotation.z = static_cast<float>(RandomU32() % 360);
        rotation.x = 65;
        ObjectSetup::StartMotion(*this);
        ObjectSetup::SelectSequence(*this);
        break;
    case 810:
        skill_index = 0;
        collision_limit = 1;
        scale.y = scale.x = 1.5f;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 811:
        skill_index = 4;
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 812:
        skill_index = 8;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = RandomRange(20) - 10.0f;
            scale.y = scale.x = RandomRange(75) * 0.01f + 1;
        }
        if (sequence == 2) {
            rotation.z = RandomRange(20) - 10.0f;
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        }
        break;
    case 815:
        rotation.z = parameters[0];
        break;
    case 816:
        rotation.z = parameters[0];
        break;
    case 817:
        skill_index = 9;
        StartGust(*this, 817);
        break;
    case 820:
        skill_index = 2;
        action_values[0] = 0.5f;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2 || sequence == 3) {
            RandomTilt(*this);
        }
        if (sequence == 4 || sequence == 5 || sequence == 6) {
            rotation.z = parameters[0];
        }
        break;
    case 821:
        skill_index = 6;
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            if (RandomRange(100) <= 49) {
                action_values[1] = 1;
            } else {
                action_values[1] = -1;
            }
        }
        if (sequence == 3) {
            speed.x = parameters[1];
            speed.y = 0;
        }
        if (sequence == 5) {
            rotation.x = 80;
        }
        if (sequence == 6) {
            rotation.x = 80;
            channels.alpha = 128;
        }
        break;
    case 822:
        skill_index = 10;
        StartGust(*this, 822);
        break;
    case 825:
        skill_index = 3;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 826:
        skill_index = 7;
        collision_limit = 1;
        if (fighter->skill_levels[7] == 3) {
            collision_limit = 2;
        }
        if (fighter->skill_levels[7] >= 4) {
            collision_limit = 3;
        }
        StartTilt(*this);
        break;
    case 827:
        skill_index = 11;
        scale.y = scale.x = 0.25f;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 2;
        }
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
            RandomSprite(*this);
        }
        if (sequence == 2 || sequence == 4) {
            RandomSprite(*this);
        }
        if (sequence == 3) {
            speed.y = -20;
            RandomSprite(*this);
        }
        break;
    case 850:
        scale.x = 1;
        collision_limit = 1;
        scale.y = 2;
        speed.x = 10;
        break;
    case 851:
        collision_limit = 1;
        scale.y = scale.x = 1.2f;
        break;
    case 852:
        collision_limit = 1;
        scale.y = scale.x = RandomRange(50) * 0.01f + 1;
        rotation.z = static_cast<float>(RandomRange(360));
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            scale.y = scale.x = RandomRange(100) * 0.01f + 1;
        }
        if (sequence > 1) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            action_values[0] = RandomRange(20) - 10.0f;
        }
        if (sequence == 3) {
            action_values[0] = RandomRange(14) - 7.0f;
        }
        break;
    case 853:
        action_values[0] = 0.5f;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
        }
        if (sequence == 2 || sequence == 3) {
            ignore_time_stop = 1;
            RandomTilt(*this);
        }
        if (sequence == 4 || sequence == 6) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 4 || sequence == 5 || sequence == 6 || sequence == 7) {
            scale.x = RandomRange(35) * 0.01f + 0.85f;
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 8) {
            rotation.z = 180;
        }
        if (sequence == 9) {
            collision_limit = 1;
            rotation.z = parameters[0];
            scale.y = scale.x = RandomRange(50) * 0.01f + 1.25f;
        }
        if (sequence == 12) {
            collision_limit = 1;
        }
        if (sequence == 13 || sequence == 14) {
            rotation.z = parameters[0];
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        }
        break;
    case 854:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 855:
        collision_limit = 7;
        speed.x = 30;
        scale.y = scale.x = 2;
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 2 || sequence == 3) {
            if (sequence == 1) {
                AimTrail(*this);
            } else {
                scale.x = 2;
                scale.y = RandomRange(8) * 0.1f + 0.25f;
            }
            rotation.z = parameters[0];
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 4) {
            collision_limit = 1;
        }
        if (sequence == 5) {
            scale.y = 30;
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 6) {
            collision_limit = 1;
            scale.y = scale.x = 2;
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 2) {
            ObjectSetup::StartMotion(*this);
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.75f;
            action_values[0] = RandomRange(40) * 0.1f - 2;
            channels.alpha = 0;
        }
        break;
    case 858:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 861:
        collision_limit = 10;
        StartTilt(*this);
        break;
    case 862:
        scale.x = 3;
        scale.y = 2;
        rotation.z = parameters[0];
        SetSequence(static_cast<short>(parameters[1]));
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[3] = {0, 0, 1};
            SpawnChild(900, position.x, position.y + 100, direction, 1, args, 3);
            collision_limit = 1;
        }
        if (sequence == 1) {
            scale.x = 3;
            scale.y = 2;
        }
        if (sequence == 3) {
            scale.y = scale.x = 2;
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 5) {
            speed.x = 30;
            speed.y = -2;
        }
        break;
    case 901:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = parameters[0];
            action_values[0] = parameters[0];
            collision_limit = 1;
            action_values[1] = 270;
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
            collision_limit = 1;
        }
        break;
    case 902:
        scale.x = 1;
        collision_limit = 1;
        scale.y = 2;
        speed.x = parameters[1];
        break;
    case 903:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 2 || sequence == 3) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 4 || sequence == 5) {
            channels.alpha = 0;
        }
        if (sequence == 6) {
            rotation.z = parameters[0];
            scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
            scale.y = ObjectSetup::RandomStep(50, 0.01f) + 1;
        }
        if (sequence == 7) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            action_values[0] = -5 - RandomRange(50) * 0.1f;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 990:
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    case 997:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = 30;
            speed.y = 15;
        }
        break;
    default:
        InitializeCommonAction();
    }
}
