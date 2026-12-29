#include "fighters/suika.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef SuikaObject Object;

__forceinline void ReadSpeed(Object& object) {
    object.speed.x = object.parameters[0];
    object.speed.y = object.parameters[1];
}

__forceinline void StartDrift(Object& object) {
    ObjectSetup::StartMotion(object);
    if (object.speed.x > 0) {
        object.action_values[0] = -0.15f;
    } else {
        object.action_values[0] = 0.15f;
    }
}

__forceinline void StartShot(Object& object) {
    object.collision_limit = 1;
    object.rotation.z = object.parameters[0];
    ObjectSetup::StartMotion(object);
    ObjectSetup::SelectSequence(object);
}

__forceinline void RandomSprite(Object& object, bool scaled) {
    object.action_values[0] = ObjectSetup::RandomStep(100, 0.1f) - 5;
    object.rotation.z = static_cast<float>(RandomRange(360));
    if (scaled) {
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + object.parameters[3];
    } else {
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 1;
    }
}

__forceinline void PlaceInOrbit(Object& object) {
    if (object.linked_parent) {
        object.position.x = Cos(object.parameters[0]) * object.parameters[1] +
                            object.linked_parent->position.x;
        object.position.y = Sin(object.parameters[0]) * object.parameters[1] +
                            object.linked_parent->position.y;
    }
}

__forceinline void StartBurst(Object& object, short action, int first) {
    if (object.sequence == first || (action == 810 && object.sequence == 5)) {
        if (action == 855) {
            object.collision_limit = 1;
        }
        float args[3];
        args[2] = static_cast<float>(first + 2);
        for (float i = 0; i < 4; ++i) {
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(8) + 4.0f;
            object.Spawn(action, object.position.x, object.position.y, object.direction,
                         1, args, 3);
        }
    }
    if (object.sequence == first + 1) {
        object.rotation.x = static_cast<float>(RandomRange(360));
        object.rotation.y = static_cast<float>(RandomRange(360));
    }
    if (object.sequence == first + 2) {
        RandomSprite(object, false);
    }
}

__forceinline void StartFlake(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 1;
    object.action_values[0] = 5 - RandomRange(100) * 0.1f;
}

__forceinline void Slow(Object& object) {
    object.speed.x *= 0.6f;
    object.speed.y *= 0.8f;
}

__forceinline void StartLayers(Object& object, short action) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0 || (action == 857 && object.sequence == 9)) {
        object.collision_limit = 1;
        ObjectSetup::StartMotion(object);
        float args[] = {0, 0, 1};
        object.Spawn(action, object.position.x, object.position.y, object.direction, -1, args, 3);
        if (action == 857 && object.sequence == 9) {
            Slow(object);
        }
    }
    const int last = action == 821 ? 7 : 8;
    if (object.sequence == 2 || object.sequence == 3 || object.sequence == last) {
        if (action == 821) {
            object.rotation.z = static_cast<float>(RandomRange(360));
        } else {
            object.rotation.z = object.parameters[0];
        }
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(25, 0.01f) + 1;
        object.action_values[0] = 0.2f;
    }
    if (object.sequence == 4) {
        object.rotation.z = object.parameters[0];
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(25, 0.01f) + 1;
        object.action_values[0] = RandomRange(10) - 5.0f;
    }
    if (object.sequence == 5 || object.sequence == 8 ||
        (action == 857 && object.sequence == 10)) {
        object.action_values[0] = 0.2f;
        object.action_values[1] = 0.4f;
    }
    if (object.sequence == 6) {
        object.collision_limit = 1;
        ObjectSetup::StartMotion(object);
        if (action == 857) {
            Slow(object);
        }
    }
}

__forceinline void MovingSpark(Object& object) {
    ObjectSetup::StartMotion(object);
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 1;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void StartSpin(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.scale.y = object.scale.x = 0;
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
    if (object.sequence == 1) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void RandomSpin(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
    object.action_values[0] = RandomRange(10) - 5.0f;
}

} // namespace

void SuikaObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ReadSpeed(*this);
        }
        if (sequence == 3) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(40) * 0.1f - 2;
        }
        break;
    case 801:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ReadSpeed(*this);
        }
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 4) {
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 810:
        skill_index = 0;
        StartShot(*this);
        StartBurst(*this, 810, 1);
        break;
    case 811:
        skill_index = 1;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartDrift(*this);
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.05f + 1;
        }
        if (sequence == 2) {
            rotation.x = 80;
        }
        if (sequence == 3) {
            StartDrift(*this);
        }
        if (sequence == 4) {
            StartDrift(*this);
        }
        break;
    case 812:
        skill_index = 2;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ReadSpeed(*this);
            if (speed.y > 0) {
                action_values[0] = -0.1f;
            } else {
                action_values[0] = 0.1f;
            }
        }
        if (sequence == 2) {
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 813:
        skill_index = 3;
        collision_limit = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3) {
            ReadSpeed(*this);
        }
        if (sequence == 2 || sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 815:
        skill_index = 4;
        StartShot(*this);
        if (sequence == 3) {
            scale.y = scale.x = parameters[3];
        }
        if (sequence == 4) {
            RandomSprite(*this, true);
        }
        if (sequence == 5) {
            RandomSprite(*this, true);
        }
        if (sequence == 10) {
            speed.y = speed.x = 0;
            PlaceInOrbit(*this);
        }
        break;
    case 816:
        skill_index = 5;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            StartDrift(*this);
        }
        if (sequence == 1) {
            speed.y = 5;
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.05f + 1;
        }
        if (sequence == 3) {
            rotation.x = 80;
        }
        break;
    case 817:
        skill_index = 6;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 2 || sequence == 4 || sequence == 5) {
            if (sequence == 5) {
                channels.alpha = 0;
            }
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
            action_values[0] = RandomRange(10) - 5.0f;
        }
        if (sequence == 3) {
            collision_limit = 1;
        }
        break;
    case 818:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3) {
            ReadSpeed(*this);
        }
        if (sequence == 2 || sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 7) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(40) * 0.01f + 0.9f;
        }
        break;
    case 820:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 1) {
            StartFlake(*this);
        }
        if (sequence == 3) {
            scale.x = RandomRange(10) * 0.1f + 0.5f;
            scale.y = RandomRange(10) * 0.1f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 821:
        skill_index = 9;
        StartLayers(*this, 821);
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.1f;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            rotation.z = parameters[0];
            action_values[1] = 0.25f;
            if (fighter->skill_levels[10] >= 2) {
                action_values[1] = 0.5f;
            }
            if (fighter->skill_levels[10] >= 4) {
                action_values[1] = 0.75f;
            }
        }
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
            scale.x = RandomRange(20) * 0.1f + 1;
            scale.y = RandomRange(10) * 0.1f + 1;
        }
        break;
    case 823:
        StartSpin(*this);
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            float size = RandomRange(50) * 0.01f + 0.75f;
            channels.alpha = 0;
            scale.y = scale.x = size;
        }
        break;
    case 848:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            rotation.z = parameters[0];
        }
        break;
    case 850:
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            MovingSpark(*this);
        }
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            channels.red = 0;
            channels.green = 0;
        }
        break;
    case 852:
        ObjectSetup::SelectSequence(*this);
        break;
    case 853:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            MovingSpark(*this);
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(15) * 0.1f + 1;
            action_values[0] = static_cast<float>(RandomRange(10));
            if (RandomRange(100) <= 50) {
                action_values[0] *= -1;
            }
            action_data[0] = static_cast<short>(RandomRange(35) + 45);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(10) - 5.0f;
        }
        if (sequence == 3) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 5) {
            ObjectSetup::StartMotion(*this);
        }
        StartBurst(*this, 855, 6);
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 5;
        }
        if (sequence == 1) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(15, 0.1f) + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
            channels.alpha = 0;
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(20, 0.01f) + 0.8f;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 857:
        StartLayers(*this, 857);
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            action_values[0] = RandomRange(50) * 0.1f - 2.5f;
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
        }
        break;
    case 862:
        StartShot(*this);
        StartBurst(*this, 810, 1);
        if (sequence == 6) {
            StartFlake(*this);
        }
        break;
    case 900:
        StartSpin(*this);
        if (sequence == 2) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 901:
        StartSpin(*this);
        if (sequence == 2) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 910:
        StartLayers(*this, 910);
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(10) - 5.0f;
        }
        break;
    case 921:
        StartShot(*this);
        StartBurst(*this, 921, 1);
        if (sequence == 4) {
            scale.y = scale.x = RandomRange(30) * 0.01f + 0.85f;
            collision_limit = 1;
        }
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[0] = RandomRange(60) * 0.1f - 3;
            scale.y = scale.x = RandomRange(75) * 0.01f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 2) {
            RandomSpin(*this);
        }
        if (sequence == 4) {
            scale.y = scale.x = 3;
            channels.alpha = 0;
        }
        break;
    case 940:
        rotation.z = parameters[0];
        ObjectSetup::StartMotion(*this);
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 2) {
            collision_limit = 1;
        }
        if (sequence == 4) {
            RandomSprite(*this, true);
        }
        if (sequence == 5) {
            RandomSprite(*this, true);
        }
        if (sequence == 10) {
            speed.y = speed.x = 0;
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
            PlaceInOrbit(*this);
        }
        if (sequence == 14) {
            collision_limit = 1;
            action_values[0] = 0.55f;
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 16) {
            channels.alpha = 0;
            action_values[0] = 0.4f;
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 17) {
            collision_limit = 1;
            scale.x = 2;
        }
        if (sequence == 18) {
            scale.y = scale.x = 0.1f;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            RandomSpin(*this);
        }
        if (sequence == 1) {
            RandomSpin(*this);
        }
        break;
    default:
        InitializeCommonAction();
    }
}
