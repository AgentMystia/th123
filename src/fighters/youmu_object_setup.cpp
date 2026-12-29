#include "fighters/youmu.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace {

typedef YoumuObject Object;

__forceinline void Aim(Object& object) {
    object.action_values[2] = -Atan2(object.opponent->position.y - object.position.y + 100,
                                    (object.opponent->position.x - object.position.x) *
                                        object.direction);
    if (object.action_values[2] > object.parameters[4] + 10) {
        object.action_values[2] = object.parameters[4] + 10;
    }
    if (object.action_values[2] < object.parameters[4] - 10) {
        object.action_values[2] = object.parameters[4] - 10;
    }
    object.parameters[0] = object.action_values[2];
    object.action_values[2] = 0;
    object.rotation.z = object.parameters[0];
}

__forceinline void Scatter(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.x = object.direction * object.parameters[0];
    object.rotation.y = static_cast<float>(RandomRange(30) + 50);
}

__forceinline void RandomSprite(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(100, 0.01f) + 0.5f;
    ObjectSetup::StartMotion(object);
}

__forceinline void MovingSpark(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
    ObjectSetup::StartMotion(object);
    object.action_values[0] = 3.0f - RandomRange(6);
}

__forceinline void StartMask(Object& object) {
    object.rotation.z = object.parameters[0];
    object.action_values[0] = 0.2f;
    object.scale.x = ObjectSetup::RandomStep(15, 0.1f) + 0.5f;
    object.scale.y = 0.1f + ObjectSetup::RandomStep(5, 0.1f);
    object.SetMask(991);
    object.mask->scale.y = object.mask->scale.x = 10;
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y;
    object.mask->direction = object.direction;
}

__forceinline void StartArc(Object& object) {
    object.collision_limit = 2;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.x = Cos(-object.parameters[0]) * 45;
    object.rotation.y = Sin(-object.parameters[0]) * 45;
}

__forceinline void RandomTilt(Object& object) {
    object.rotation.x = object.direction * (RandomRange(80) - 40.0f);
    object.rotation.y = RandomRange(80) - 40.0f;
    object.collision_limit = 1;
}

__forceinline void StartBurst(Object& object) {
    object.rotation.z = object.parameters[0];
    ObjectSetup::StartMotion(object);
    object.collision_limit = 1;
}

} // namespace

void YoumuObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            Aim(*this);
        }
        break;
    case 801:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[3] = {0, 0, 2};
            Spawn(801, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 810:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 3) {
            rotation.y = -60;
            collision_limit = 1;
            rotation.x = static_cast<float>(direction * 30);
            if (fighter->skill_levels[0] == 0) {
                action_data[0] = 30;
                speed.x = 2;
            }
            if (fighter->skill_levels[0] >= 1) {
                action_data[0] = 50;
                speed.x = 3;
            }
            if (fighter->skill_levels[0] >= 4) {
                action_data[0] = 80;
                speed.x = 4;
            }
            if (sequence == 1) {
                scale.y = scale.x = 1.1f;
            }
            if (sequence == 2) {
                scale.y = scale.x = 1.2f;
            }
            if (sequence == 3) {
                scale.y = scale.x = 1.3f;
            }
        } else {
            rotation.z = parameters[0];
            if (sequence == 4) {
                collision_limit = 1;
                float args[3] = {parameters[0], 0, 5};
                Spawn(810, position.x, position.y, direction, 1, args, 3);
            }
        }
        break;
    case 811:
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 812:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        break;
    case 813:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        }
        if (sequence == 1) {
            Scatter(*this);
        }
        break;
    case 815:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            center.x = 40;
            center.y = 90;
        }
        if (sequence == 3) {
            collision_limit = 1;
            if (fighter->skill_levels[4] >= 4) {
                collision_limit = 2;
            }
            center.x = 40;
            center.y = 90;
        }
        speed.x = parameters[0];
        speed.y = parameters[1];
        break;
    case 817:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 2) {
            scale.y = scale.x = parameters[3];
            collision_limit = 1;
            center.x = 220;
            AttachCollision(fighter);
        }
        if (sequence == 4) {
            MovingSpark(*this);
        }
        break;
    case 818:
        rotation.z = parameters[0];
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.5f;
            collision_limit = 1;
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = 6.0f - RandomRange(12);
            scale.y = scale.x = 0.5f;
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 820:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartArc(*this);
        }
        if (sequence == 1) {
            StartArc(*this);
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.x = parameters[0];
            rotation.y = parameters[1];
        }
        break;
    case 821:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 822:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = 5.0f - RandomRange(11);
        }
        break;
    case 823:
        rotation.z = parameters[0];
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 5) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            float args[3] = {0, 0, 1};
            Spawn(823, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            action_values[0] = 0.25f;
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.25f;
        }
        if (sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(5) * 0.1f + 1;
        }
        break;
    case 848:
        ObjectSetup::SelectSequence(*this);
        break;
    case 850:
        scale.y = scale.x = 2;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 851:
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 852:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[0] = RandomRange(5) + 10.0f;
            action_values[1] = ObjectSetup::RandomStep(10, 0.01f) + 0.4f;
        }
        break;
    case 853:
        ignore_time_stop = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            collision_limit = 1;
        }
        if (sequence == 3) {
            scale.y = 3;
        }
        break;
    case 854:
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 855:
        ignore_time_stop = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[0] = RandomRange(5) + 10.0f;
            action_values[1] = ObjectSetup::RandomStep(10, 0.01f) + 0.6f;
        }
        if (sequence == 2) {
            scale.y = ObjectSetup::RandomStep(10, 0.1f) + 1;
            // Unlike the vertical scale, this uses the full draw.
            scale.x = RandomU32() + 0.75f;
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            MovingSpark(*this);
        }
        if (sequence == 2) {
            StartMask(*this);
        }
        if (sequence == 4) {
            collision_limit = 1;
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 4) {
            RandomSprite(*this);
            action_values[0] = 5.0f - RandomRange(10);
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = 15;
            action_values[2] = 45;
        }
        if (sequence == 4) {
            RandomSprite(*this);
            action_values[0] = 5.0f - RandomRange(10);
        }
        if (sequence == 5) {
            rotation.x = RandomRange(60) - 30.0f;
            rotation.y = RandomRange(60) - 30.0f;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(11) - 5.0f;
            action_values[1] = RandomRange(11) - 5.0f;
            action_values[2] = RandomRange(11) - 5.0f;
            scale.y = scale.x = RandomRange(15) * 0.1f + 1;
        }
        if (sequence == 6) {
            action_values[0] = 10;
            rotation.z = parameters[0];
            rotation.x = 70;
        }
        if (sequence == 7) {
            rotation.z = parameters[0];
            rotation.x = 70;
        }
        if (sequence == 8) {
            scale.x = 3;
            scale.y = 6;
        }
        if (sequence == 9) {
            rotation.x = 70;
        }
        if (sequence == 10) {
            scale.y = scale.x = RandomRange(125) * 0.01f + 0.75f;
        }
        break;
    case 862:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            action_values[0] = RandomRange(9) - 4.0f;
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        }
        break;
    case 899:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        unknown_1a1 = 1;
        if (sequence == 1) {
            speed.y = 4;
        }
        if (sequence == 4) {
            Scatter(*this);
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            speed.y = 0;
            rotation.z = parameters[0];
        }
        if (sequence == 2) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
            action_values[1] = RandomRange(50) * 0.1f - 2.5f;
        }
        break;
    case 901:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            MovingSpark(*this);
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
        }
        if (sequence == 3) {
            RandomTilt(*this);
        }
        if (sequence == 4) {
            RandomTilt(*this);
        }
        if (sequence == 6) {
            switch (g_Difficulty) {
            case 3:
                action_data[1] = 15;
                action_data[2] = 12;
                break;
            case 2:
                action_data[1] = 20;
                action_data[2] = 10;
                break;
            case 1:
                action_data[1] = 25;
                action_data[2] = 7;
                break;
            case 0:
                action_data[1] = 30;
                action_data[2] = 4;
                break;
            }
        }
        if (sequence == 7) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        break;
    case 902:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            RandomSprite(*this);
            action_values[0] = 3.0f - RandomRange(6);
            collision_limit = 1;
        }
        if (sequence == 2) {
            StartMask(*this);
        }
        if (sequence == 4) {
            collision_limit = 1;
        }
        if (sequence == 6) {
            collision_limit = 1;
        }
        if (sequence == 10) {
            RandomSprite(*this);
            action_values[0] = 5.0f - RandomRange(10);
            collision_limit = 1;
        }
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = parameters[0];
            scale.x = 20;
            scale.y = 0.1f;
        }
        if (sequence == 2) {
            StartBurst(*this);
        }
        if (sequence == 3) {
            StartBurst(*this);
        }
        if (sequence == 6) {
            action_values[0] = 0.5f;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        if (sequence == 3) {
            speed.y = -3;
        }
        break;
    default:
        InitializeCommonAction();
    }
}
