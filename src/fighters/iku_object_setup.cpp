#include "fighters/iku.h"
#include "fighters/object_setup.h"

namespace {

typedef IkuObject Object;

__forceinline void RandomizeTurn(Object& object) {
    object.rotation.z = object.parameters[0];
    if (RandomRange(100) <= 49) {
        object.action_values[1] = 1;
    } else {
        object.action_values[1] = -1;
    }
}

__forceinline void RandomizeTilt(Object& object) {
    object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.5f;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.y = RandomRange(90) - 45.0f;
    object.rotation.x = RandomRange(90) - 45.0f;
}

__forceinline void RandomizeFlash(Object& object) {
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.5f;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.collision_limit = 1;
}

__forceinline void CreatePair(Object& object, short id) {
    float upper[3] = {0, 1, 0};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, upper, 3);
    upper[0] = 0;
    upper[1] = -1;
    upper[2] = 0;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, upper, 3);
}

__forceinline void CreateLayers(Object& object, short id) {
    float args[3] = {0, 0, 3};
    object.SpawnChild(id, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    args[2] = 5;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 6;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 9;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline void CreateRing(Object& object) {
    float args[4];
    args[0] = 0;
    args[1] = 0;
    args[2] = 1;
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[3] = static_cast<float>(RandomRange(360));
    for (float i = 0; i < 12; ++i) {
        args[0] = i * 30 + RandomRange(20);
        args[1] = RandomRange(10) + 17.5f;
        args[2] = 2;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
    if (object.fighter->skill_levels[9] >= 4) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 6;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

} // namespace

void IkuObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);

    switch (action) {
    case 800:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        break;
    case 801:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
        }
        if (sequence == 3) {
            collision_limit = 1;
            float args[3] = {0, 0, 4};
            SpawnChild(801, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 4) {
            action_data[0] = 255;
            SetTrail(991, 32, 30, 1, kBlendAdd);
        }
        if (sequence == 5) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 6) {
            scale.y = 0.5f;
        }
        break;
    case 802:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
            float args[3] = {-20, 0, 3};
            SpawnChild(802, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            RandomizeTurn(*this);
        }
        if (sequence == 3) {
            rotation.x = direction * parameters[0];
            rotation.y = 70;
        }
        if (sequence == 4) {
            rotation.y = 70;
            rotation.z = parameters[0];
            rotation.x = direction * -20.0f;
        }
        if (sequence == 5) {
            RandomizeTurn(*this);
        }
        break;
    case 810:
        scale.x = 2;
        scale.y = 0.75f;
        skill_index = 0;
        break;
    case 811:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
        }
        break;
    case 812:
        rotation.z = parameters[0];
        collision_limit = 3;
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        action_values[0] = 1000;
        if (sequence == 2) {
            collision_limit = 1;
        }
        break;
    case 813:
        rotation.z = parameters[0];
        collision_limit = 1;
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 6) {
            float args[3] = {static_cast<float>(RandomRange(360)), 0, 1};
            Spawn(813, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 7) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(5) * 0.1f + 1.25f;
        }
        break;
    case 815:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3) {
            collision_limit = 4;
            if (fighter->skill_levels[4] >= 3) {
                collision_limit = 5;
            }
        }
        if (sequence == 1 || sequence == 4) {
            collision_limit = 5;
            if (fighter->skill_levels[4] >= 3) {
                collision_limit = 6;
            }
        }
        if (sequence == 2) {
            RandomizeTurn(*this);
        }
        break;
    case 816:
        skill_index = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 6) {
            collision_limit = 1;
            float args[3] = {0, 0, 3};
            SpawnChild(816, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            RandomizeTurn(*this);
        }
        if (sequence == 3) {
            rotation.y = 70;
        }
        if (sequence == 4) {
            rotation.y = 70;
            rotation.z = parameters[0];
            speed.x = -4;
        }
        if (sequence == 5) {
            RandomizeTurn(*this);
        }
        break;
    case 817:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 0.5f;
        }
        if (sequence == 1) {
            collision_limit = 1;
            scale.y = 5;
            scale.x = 2;
        }
        if (sequence == 2) {
            collision_limit = 1;
            scale.y = 4;
        }
        if (sequence == 3) {
            action_values[0] = 0.5f;
        }
        if (sequence == 6) {
            scale.y = 30;
            float args[3] = {0, 0, 9};
            SpawnChild(817, position.x, 0, direction, -1, args, 3);
        }
        if (sequence == 9) {
            channels.alpha = 0;
        }
        break;
    case 818:
        skill_index = 7;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = parameters[0];
            speed.y = parameters[1];
            float first[3] = {0, 0, 1};
            SpawnChild(818, position.x, position.y, direction, 1, first, 3);
            first[0] = 0;
            first[1] = 0;
            first[2] = 3;
            Spawn(818, position.x, position.y, direction, 1, first, 3);
        }
        if (sequence == 1) {
            action_data[0] = 255;
            SetTrail(990, 15, 30, 1, kBlendAdd);
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(5, 0.1f) + 0.75f;
        }
        if (sequence == 3) {
            float args[3] = {0, 0, 4};
            Spawn(818, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 4) {
            action_values[0] = ObjectSetup::RandomStep(10, 0.01f) + 0.25f;
            rotation.x = RandomRange(120) - 60.0f;
            rotation.y = RandomRange(120) - 60.0f;
        }
        break;
    case 820:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        break;
    case 821:
        skill_index = 9;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            CreateRing(*this);
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 2) {
            TransformPolar(parameters[0], parameters[1], parameters[3], 1, 0.25f);
            parameters[0] = transformed_angle;
            parameters[1] = transformed_length;
        }
        if (sequence == 4) {
            scale.x = 2;
            scale.y = 2;
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
        }
        break;
    case 822:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        skill_index = 10;
        if (sequence == 1) {
            SetRect(0, 0, 0, 64);
            scale.x = 1;
            collision_limit = 99;
            scale.y = 0;
            if (linked_parent) {
                AttachCollision(linked_parent);
            } else {
                float args[4] = {parameters[0] + 180, parameters[1], 1, 180};
                SpawnChild(822, position.x, position.y, direction, 1, args, 4);
            }
        }
        if (sequence == 3) {
            scale.x = RandomRange(10) * 0.1f + 1;
            scale.y = RandomRange(10) * 0.1f + 1;
        }
        break;
    case 823:
        rotation.z = parameters[0];
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.x = 0;
            collision_limit = 2;
            if (fighter->skill_levels[11] >= 2) {
                collision_limit = 3;
            }
            if (fighter->skill_levels[11] >= 4) {
                collision_limit = 4;
            }
            CreatePair(*this, 823);
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(5, 0.1f) + 0.75f;
        }
        break;
    case 850:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
        }
        if (sequence == 1) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            action_values[2] = 1;
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        if (sequence == 4) {
            action_values[0] = 1;
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(60) * 0.01f + 1;
        }
        break;
    case 851:
        scale.x = 2;
        scale.y = 0.75f;
        break;
    case 852:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        action_values[0] = 1000;
        if (sequence == 2) {
            collision_limit = 1;
        }
        if (sequence == 5) {
            float args[3] = {0, 0, 6};
            Spawn(852, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 853:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.x = 0;
            scale.y = 0;
        }
        if (sequence == 1) {
            scale.y = 4;
        }
        if (sequence == 2) {
            action_values[0] = 1;
            collision_limit = 26;
        }
        break;
    case 856:
        rotation.z = parameters[0];
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[3] = {static_cast<float>(RandomRange(360)), 0, 1};
            Spawn(856, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 857:
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            RandomizeTilt(*this);
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            RandomizeTilt(*this);
        }
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
            scale.y = 4;
        }
        if (sequence == 2) {
            collision = kNoContact;
            collision_limit = 1;
            CreateLayers(*this, 859);
        }
        if (sequence == 3) {
            channels.alpha = 0;
        }
        if (sequence == 4) {
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.5f;
        }
        if (sequence == 7) {
            RandomizeFlash(*this);
        }
        break;
    case 860:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            action_values[2] = 45;
            action_values[3] = parameters[0];
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            collision_limit = 1;
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        if (sequence == 4) {
            scale.x = 0;
            scale.y = 0;
        }
        if (sequence == 6) {
            collision_limit = 1;
        }
        break;
    case 861:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[3] = {parameters[0] + 162, 0, 2};
            SpawnChild(861, position.x, position.y, direction, 1, args, 3);
            action_values[0] = 8;
        }
        if (sequence == 2) {
            scale.x = 0;
            collision_limit = 99;
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(5, 0.1f) + 0.75f;
        }
        if (sequence == 4) {
            for (float i = 0; i < 5; ++i) {
                float args[3] = {i * 72 - 90, 0, 0};
                SpawnChild(861, position.x, position.y, direction, 1, args, 3);
            }
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 898:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            scale.x = 2;
            scale.y = 2;
        }
        break;
    case 899:
        rotation.z = parameters[0];
        if (parameters[2] > 0) {
            ObjectSetup::SelectSequence(*this);
        }
        break;
    case 900:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.x = 0;
            collision_limit = 4;
            CreatePair(*this, 900);
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(5, 0.1f) + 0.75f;
        }
        if (sequence == 4) {
            scale.y = 4;
            collision_limit = 1;
            scale.x = 0.25f;
        }
        if (sequence == 5) {
            float args[3] = {0, 0, 4};
            SpawnChild(900, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 7) {
            collision_limit = 1;
        }
        break;
    case 910:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
            scale.y = 4;
        }
        if (sequence == 2) {
            action_values[0] = 0.5f;
        }
        if (sequence == 4) {
            scale.y = 30;
            float args[3] = {0, 0, 6};
            SpawnChild(910, position.x, 0, direction, -1, args, 3);
        }
        if (sequence == 6) {
            channels.alpha = 0;
        }
        if (sequence == 7) {
            RandomizeFlash(*this);
        }
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
            scale.y = 4;
        }
        if (sequence == 2) {
            collision_limit = 1;
            CreateLayers(*this, 920);
        }
        if (sequence == 3) {
            channels.alpha = 0;
        }
        if (sequence == 4) {
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.5f;
        }
        if (sequence == 7) {
            RandomizeFlash(*this);
        }
        break;
    case 930:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            collision_limit = 1;
            rotation.z += 90;
            scale.x = 15;
            scale.y = 0;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 995:
        screen_space = true;
        if (parameters[2] > 0) {
            ObjectSetup::SelectSequence(*this);
        }
        if (sequence == 1) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 1;
        }
        break;
    case 998:
        rotation.z = static_cast<float>(RandomRange(360));
        rotation.y = 60;
        break;
    default:
        InitializeCommonAction();
    }
}
