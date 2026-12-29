#include "fighters/komachi.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"

#include <cassert>

namespace {

typedef KomachiObject Object;

__forceinline void StartTrail(Object& object, short texture) {
    object.SetTrail(texture, 20, 30, 2, kBlendAdd);
    object.action_values[0] = object.position.x;
    object.action_values[1] = object.position.y;
    ObjectSetup::StartMotion(object);
}

__forceinline void RandomSprite(Object& object) {
    ObjectSetup::StartMotion(object);
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = 1.25f;
}

__forceinline void StartSpark(Object& object, unsigned int spread) {
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(spread, 0.1f) + 1;
    object.action_data[0] = static_cast<short>(RandomRange(20) + 10);
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void MovingSpark(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = 0.5f;
    ObjectSetup::StartMotion(object);
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 1;
}

__forceinline void StartRing(Object& object, short action) {
    object.skill_index = 2;
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.channels.alpha = 0;
    }
    if (object.sequence == 1) {
        for (int i = 0; i < 12; ++i) {
            float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(30) + 10.0f, 3};
            object.Spawn(action, object.position.x, object.position.y, object.direction,
                         1, args, 3);
        }
    }
    if (object.sequence == 3) {
        object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
    }
}

__forceinline void StartLongTrail(Object& object) {
    if (object.sequence == 0) {
        object.SetTrail(993, 20, 30, 2, kBlendAdd);
        ObjectSetup::StartMotion(object);
    }
    if (object.sequence == 1) {
        RandomSprite(object);
    }
}

__forceinline void Scatter(Object& object, short action, int count) {
    for (int i = 0; i < count; ++i) {
        float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(8) + 6.0f, 1};
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartSplit(Object& object) {
    // Action 830 creates sequence 2 with mode 0 on collision 1 (0x65e4a6)
    // and mode 1 on collision 2 (0x65e532). These are its only two callers.
    assert(object.parameters[1] == 0 || object.parameters[1] == 1);
    int count;
    if (object.parameters[1] == 0) {
        count = (object.fighter->skill_levels[11] + 1) * 3;
    }
    if (object.parameters[1] == 1) {
        count = object.fighter->skill_levels[11] + 1;
    }
    Scatter(object, 830, count);
}

} // namespace

void KomachiObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 801:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartTrail(*this, 991);
        }
        if (sequence == 1) {
            RandomSprite(*this);
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        if (sequence == 4) {
            rotation.y = parameters[0];
            rotation.x = parameters[1];
        }
        break;
    case 810:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1 || sequence == 4 || sequence == 5) {
            collision_limit = 1;
            action_values[0] = 2;
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(15, 0.1f) + 1;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 3) {
            StartSpark(*this, 15);
        }
        break;
    case 811:
        skill_index = 4;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 812:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            position.y = GroundHeight();
        }
        if (sequence == 1) {
            StartSpark(*this, 15);
        }
        if (sequence == 2) {
            collision_limit = 1;
            position.y = GroundHeight();
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(15, 0.1f) + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(25) * 0.01f + 0.25f;
        }
        break;
    case 815:
        skill_index = 1;
        scale.y = scale.x = RandomRange(40) * 0.01f + 0.8f;
        rotation.z = static_cast<float>(RandomU32() % 360);
        ObjectSetup::SelectSequence(*this);
        action_data[0] = 0;
        if (sequence == 0 || sequence == 3) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            RandomSprite(*this);
        }
        break;
    case 817:
        skill_index = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = static_cast<float>(RandomRange(50) * 0.01f) + parameters[0];
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.x = RandomRange(30) - 15.0f;
            rotation.y = RandomRange(20) + 50.0f;
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            if (RandomRange(100) <= 49) {
                action_values[1] = 1;
            } else {
                action_values[1] = -1;
            }
        }
        break;
    case 820:
        StartRing(*this, 820);
        if (sequence == 4) {
            collision_limit = 1;
        }
        if (sequence == 5) {
            speed.y = 4;
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
            action_values[0] = 1;
        }
        if (sequence == 4) {
            action_values[0] = 0.35f;
        }
        if (sequence == 2 || sequence == 3) {
            scale.x = parameters[0];
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 10.0f - RandomRange(20);
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
            channels.alpha = 0;
        }
        break;
    case 825:
        collision_limit = 1;
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartTrail(*this, 994);
        }
        action_data[0] = 0;
        if (sequence == 1) {
            RandomSprite(*this);
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        break;
    case 826:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        break;
    case 827:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        StartLongTrail(*this);
        if (sequence == 2 || sequence == 3) {
            collision_limit = 1;
        }
        break;
    case 830:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4 || sequence == 5) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = 1.55f;
        }
        if (sequence == 2) {
            StartSplit(*this);
        }
        if (sequence == 3) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = 1.5f;
        }
        if (sequence == 6) {
            collision_limit = 1;
        }
        break;
    case 850:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            MovingSpark(*this);
        }
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            channels.alpha = 0;
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 852:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartTrail(*this, 991);
        }
        if (sequence == 1) {
            RandomSprite(*this);
        }
        break;
    case 853:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = parameters[0];
            collision_limit = 1;
            sequence_time = static_cast<short>(RandomRange(360));
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
        }
        if (sequence == 3) {
            MovingSpark(*this);
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 1) {
            action_values[1] = 10;
            speed.y = 10;
        }
        if (sequence == 2 || sequence == 3) {
            MovingSpark(*this);
        }
        if (sequence == 4) {
            scale.y = scale.x = ObjectSetup::RandomStep(15, 0.1f) + 0.5f;
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        StartLongTrail(*this);
        if (sequence == 2) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            speed.y = parameters[1];
        }
        if (sequence == 1) {
            StartSpark(*this, 25);
        }
        if (sequence == 2) {
            action_values[0] = 1;
        }
        if (sequence == 3) {
            StartSpark(*this, 15);
            action_values[1] = RandomRange(8) - 4.0f;
        }
        if (sequence == 4) {
            action_values[0] = 0.6f;
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            scale.y = scale.x = RandomRange(30) * 0.01f + 0.9f;
        }
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = 1.5f;
            action_values[0] = RandomRange(75) * 0.01f + 0.25f;
        }
        if (sequence == 2) {
            Scatter(*this, 857, 7);
        }
        if (sequence == 3) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = 1.5f;
        }
        break;
    case 861:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 4;
            action_values[0] = 1;
        }
        if (sequence == 4) {
            action_values[0] = 0.5f;
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            action_values[0] = RandomRange(20) * 0.1f + 2;
            if (RandomRange(100) < 50) {
                action_values[0] = -action_values[0];
            }
        }
        if (sequence == 1) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 2) {
            collision_limit = 1;
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        if (sequence == 4) {
            collision_limit = 1;
            action_values[0] = 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 901:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[0] = 1;
        }
        if (sequence == 2 || sequence == 3) {
            scale.x = 2;
        }
        if (sequence == 4) {
            action_values[0] = 0.6f;
        }
        if (sequence == 6) {
            StartSpark(*this, 15);
            action_values[1] = RandomRange(8) - 4.0f;
        }
        if (sequence == 7) {
            StartSpark(*this, 25);
        }
        if (sequence >= 10 && sequence <= 13) {
            collision_limit = 1;
            speed.y = parameters[1];
        }
        break;
    case 902:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            rotation.z = parameters[0];
            float args[3] = {0, 0, 2};
            Spawn(902, position.x, position.y, direction, 1, args, 3);
            args[2] = 3;
            Spawn(902, position.x, position.y, direction, 1, args, 3);
            switch (g_Difficulty) {
            case 3:
            case 2:
                action_data[0] = 480;
                break;
            case 1:
                action_data[0] = 300;
                break;
            case 0:
                action_data[0] = 240;
                break;
            }
        }
        if (sequence == 1) {
            StartSpark(*this, 15);
        }
        break;
    case 930:
        StartRing(*this, 930);
        break;
    case 980:
        InitializeParticles();
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        break;
    default:
        InitializeCommonAction();
    }
}
