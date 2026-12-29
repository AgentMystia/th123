#include "fighters/udonge.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef UdongeObject Object;

__forceinline void RandomizeSpin(Object& object) {
    object.scale.y = object.scale.x = RandomRange(40) * 0.01f + 0.8f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void RandomizeTilt(Object& object) {
    object.scale.y = object.scale.x = RandomRange(40) * 0.01f + 0.8f;
    object.rotation.x = object.parameters[0];
    object.rotation.y = static_cast<float>(RandomRange(30) + 45);
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void RandomizeDrift(Object& object, unsigned int samples, float offset) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.x = 30.0f - RandomRange(60);
    object.rotation.y = 30.0f - RandomRange(60);
    object.action_values[0] = RandomRange(8) + 4.0f;
    object.action_values[1] = ObjectSetup::RandomStep(samples, 0.01f) + offset;
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
}

__forceinline void CreateFlash(Object& object, short action, int sequence, int count) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(20) * 0.1f + 0.8f;
    for (int i = 0; i < count; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(15) + 10);
        args[2] = static_cast<float>(sequence);
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void CreateTail(Object& object) {
    object.collision_limit = 1;
    float args[3] = {object.rotation.z, 0, 3};
    object.SpawnChild(800, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline void StartFade(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 3) {
        object.scale.y = object.scale.x = object.parameters[0] - 0.3f;
        object.channels.alpha = 0;
    }
}

__forceinline void CreateSpread(Object& object) {
    object.collision_limit = 1;
    if (object.parameters[3] == 1) {
        float args[4] = {0, 0, 1, 0};
        object.SpawnChild(826, object.position.x, object.position.y, -1, 1, args, 4);
    }
    if (object.parameters[3] == 2) {
        float args[4] = {45, 0, 1, 0};
        object.SpawnChild(826, object.position.x, object.position.y, -1, 1, args, 4);
        args[0] = -45;
        object.SpawnChild(826, object.position.x, object.position.y, 1, 1, args, 4);
        object.SpawnChild(826, object.position.x, object.position.y, -1, 1, args, 4);
    }
    if (object.parameters[3] == 3) {
        float args[4] = {0, 0, 1, 0};
        object.SpawnChild(826, object.position.x, object.position.y, -1, 1, args, 4);
        args[0] = -45;
        object.SpawnChild(826, object.position.x, object.position.y, 1, 1, args, 4);
        object.SpawnChild(826, object.position.x, object.position.y, -1, 1, args, 4);
        args[0] = 45;
        object.SpawnChild(826, object.position.x, object.position.y, 1, 1, args, 4);
        object.SpawnChild(826, object.position.x, object.position.y, -1, 1, args, 4);
    }
    if (object.linked_parent) {
        object.AttachCollision(object.linked_parent);
    }
}

__forceinline void StartFragment(Object& object) {
    if (object.sequence >= 3 && object.sequence <= 6) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = 3.0f - RandomRange(6);
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        ObjectSetup::StartMotion(object);
    }
    if (object.sequence == 7) {
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
    }
    if (object.sequence == 8) {
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(4, 0.1f) + 0.8f;
        object.rotation.z = static_cast<float>(RandomRange(360));
        if (RandomRange(100) <= 49) {
            object.action_values[1] = 1;
        } else {
            object.action_values[1] = -1;
        }
    }
}

__forceinline void RandomizeFlare(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 1;
    object.rotation.y = RandomRange(60) - 30.0f;
    object.rotation.x = RandomRange(60) - 30.0f;
    if (RandomRange(100) >= 50) {
        object.rotation.y += 180;
    }
}

__forceinline void CreateBurst(Object& object) {
    object.collision_limit = 1;
    float args[3] = {0, 0, 7};
    object.Spawn(859, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.Spawn(859, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.Spawn(859, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (float i = 0; i < 4; ++i) {
        float base = RandomRange(40) - i * 60 - 20;
        for (float j = 0; j < 8; ++j) {
            args[0] = RandomRange(30) + base - 15;
            args[1] = j * 7 + RandomRange(6) + 12;
            args[2] = 10;
            object.Spawn(859, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
}

} // namespace

void UdongeObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);

    switch (action) {
    case 800:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            CreateTail(*this);
            SetTrail(991, 10, 5, 1, kBlendAdd);
        }
        if (sequence == 1) {
            fighter->PlayCharacterSound(2);
            CreateFlash(*this, 800, 2, 5);
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        }
        if (sequence == 3) {
            scale.x = 2;
        }
        break;
    case 801:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 7 || sequence == 8 || sequence == 9) {
            collision_limit = 1;
        }
        if (sequence == 1 || sequence == 10 || sequence == 12) {
            scale.x = 0.2f;
            scale.y = 0.2f;
        }
        if (sequence == 2) {
            action_values[0] = 0.4f;
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
        }
        if (sequence == 5 || sequence == 6) {
            RandomizeDrift(*this, 8, 0.04f);
        }
        break;
    case 802:
        ObjectSetup::SelectSequence(*this);
        collision_limit = 1;
        break;
    case 810:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 1 || sequence == 8) {
            scale.x = 0.2f;
            scale.y = 0.2f;
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
        }
        if (sequence == 3) {
            RandomizeSpin(*this);
        }
        if (sequence == 4) {
            RandomizeTilt(*this);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 7 || sequence == 6) {
            RandomizeDrift(*this, 15, 0.1f);
        }
        break;
    case 811:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 1 || sequence == 6) {
            collision_limit = 1;
        }
        if (sequence == 3) {
            RandomizeTilt(*this);
        }
        if (sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 8 || sequence == 10 || sequence == 11) {
            collision_limit = 1;
            scale.x = 0.2f;
            scale.y = 0.2f;
        }
        if (sequence == 9) {
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
        }
        break;
    case 812:
        skill_index = 8;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 1) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            speed.x *= 0.75f;
            speed.y -= 7.5f;
        }
        if (sequence == 3) {
            collision_limit = 1;
        }
        if (sequence == 4) {
            RandomizeTilt(*this);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 7) {
            RandomizeSpin(*this);
        }
        break;
    case 815:
        skill_index = 1;
        collision_limit = 10;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            scale.x = 4;
            scale.y = 3;
            float args[3] = {0, 0, 3};
            SpawnChild(815, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 816:
        skill_index = 5;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            collision_limit = 1;
            scale.x = 35;
        }
        if (sequence == 1) {
            collision_limit = 7;
        }
        break;
    case 817:
        rotation.y = 60;
        // The action writes its skill on both sides of the rotation update.
        skill_index = 9;
        rotation.x = direction * parameters[0];
        skill_index = 9;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            collision_limit = 3;
        }
        if (sequence == 2) {
            scale.x = parameters[3];
            scale.y = parameters[3];
        }
        if (sequence == 3) {
            collision_limit = 1;
            scale.x = parameters[3];
            scale.y = parameters[3];
        }
        break;
    case 820:
        skill_index = 2;
        StartFade(*this);
        break;
    case 821:
        skill_index = 6;
        StartFade(*this);
        break;
    case 822:
        skill_index = 10;
        rotation.z = static_cast<float>(RandomRange(360));
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 10;
        }
        if (sequence == 1) {
            if (RandomRange(100) >= 50) {
                rotation.y = 180;
            }
            scale.y = scale.x = RandomRange(60) * 0.01f + 0.7f;
        }
        if (sequence == 3) {
            scale.x = ObjectSetup::RandomStep(100, 0.01f) + 0.5f;
            scale.y = ObjectSetup::RandomStep(50, 0.01f) + 0.5f;
        }
        break;
    case 825:
        skill_index = 3;
        rotation.z = parameters[0];
        gravity.y = 0;
        action_data[4] = fighter->skill_levels[3];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            speed.x = -4;
            speed.y = 13.5f;
            gravity.y = 0.45f;
        }
        if (sequence == 8) {
            CreateTail(*this);
        }
        if (sequence == 9) {
            collision_limit = 1;
        }
        if (sequence == 10) {
            scale.x = 0.2f;
            scale.y = 0.2f;
        }
        break;
    case 826:
        gravity.y = 0;
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            CreateSpread(*this);
        }
        if (sequence <= 4) {
            center.x = 0;
            center.y = 80;
        }
        if (sequence == 5) {
            action_values[0] = 0.71f;
        }
        rotation.z = -parameters[0] * direction;
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        break;
    case 847:
        attack_frame = fighter->attack_frame;
        frame_data = attack_frame;
        channels.alpha = 0;
        ApplyFrame();
        ignore_time_stop = 1;
        unknown_1ac = 0;
        direction = fighter->direction;
        position.x = direction * parameters[1] + fighter->position.x;
        position.y = fighter->position.y;
        AttachCollision(fighter);
        break;
    case 848:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 2) {
            SetFrame(static_cast<short>(parameters[1]));
        }
        if (sequence == 3) {
            speed.x = 12;
            speed.y = 7;
        }
        if (sequence == 5) {
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        break;
    case 849:
        ObjectSetup::SelectSequence(*this);
        break;
    case 850:
        rotation.y = 60;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 5;
            float args[3];
            args[1] = 0;
            args[2] = 1;
            for (float i = 0; i < 4; ++i) {
                args[0] = i * 90;
                SpawnChild(850, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 2) {
            scale.x = parameters[3];
            scale.y = parameters[3];
        }
        break;
    case 852:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 1) {
            scale.x = 0.2f;
            scale.y = 0.2f;
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
        }
        if (sequence == 3) {
            RandomizeSpin(*this);
        }
        if (sequence == 4) {
            RandomizeTilt(*this);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 853:
        rotation.y = 60;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3) {
            collision_limit = 1;
            float args[3];
            args[1] = 0;
            args[2] = 1;
            args[0] = 0;
            SpawnChild(853, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            scale.x = parameters[3];
            scale.y = parameters[3];
        }
        break;
    case 854:
        collision_limit = 99;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[3] = {0, 0, 3};
            SpawnChild(854, position.x, position.y, direction, 1, args, 3);
            args[0] = parameters[0];
            args[1] = 0.2f;
            args[2] = 4;
            SpawnChild(854, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 3) {
            scale.x = 2;
            scale.y = 2;
        }
        if (sequence == 4) {
            scale.x = 0.5f;
            scale.y = 0.5f;
        }
        break;
    case 855:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            float args[3] = {0, 0, 2};
            Spawn(856, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            action_values[0] = 0.3f;
        }
        StartFragment(*this);
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            float args[3] = {0, 0, 2};
            Spawn(857, position.x, position.y, direction, 1, args, 3);
            for (int i = 0; i < 6; ++i) {
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = 0;
                args[2] = 12;
                Spawn(857, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 2) {
            action_values[0] = 0.4f;
        }
        StartFragment(*this);
        if (sequence == 9) {
            collision_limit = 1;
        }
        if (sequence == 10) {
            rotation.z = parameters[0];
            rotation.y = 75;
        }
        if (sequence == 11) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 12) {
            rotation.z = parameters[0];
            scale.x = ObjectSetup::RandomStep(5, 0.1f) + 1;
            scale.y = ObjectSetup::RandomStep(10, 0.1f) + 1;
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        switch (sequence) {
        case 0:
            ObjectSetup::StartMotion(*this);
            break;
        case 1:
            // Keep the current frame's transform.
            return;
        case 2:
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 1;
            action_values[0] = RandomRange(20) * 0.1f - 1;
            break;
        case 3:
            scale.x = 3;
            channels.alpha = 0;
            scale.y = 3;
            break;
        }
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        switch (sequence) {
        case 0:
            rotation.z = static_cast<float>(RandomRange(360));
            break;
        case 1:
            RandomizeFlare(*this);
            break;
        case 3:
            scale.y = scale.x = RandomRange(100) * 0.01f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            break;
        case 4:
            channels.alpha = static_cast<unsigned char>(
                static_cast<unsigned char>(fighter->boost_level) * 60);
            break;
        case 5:
            scale.x = 0.05f;
            break;
        case 6:
            CreateBurst(*this);
            break;
        case 7:
            RandomizeFlare(*this);
            break;
        case 10:
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = 20.0f - RandomRange(10);
            break;
        }
        break;
    case 860:
        rotation.z = static_cast<float>(RandomRange(360));
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 7;
            float args[3] = {0, 0.4f, 2};
            Spawn(860, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            SetTrail(991, 1, 5, 120, 1, kBlendAdd);
            action_data[0] = 255;
        }
        if (sequence == 3) {
            scale.x = ObjectSetup::RandomStep(100, 0.01f) + 0.5f;
            scale.y = ObjectSetup::RandomStep(50, 0.01f) + 0.5f;
        }
        break;
    case 861:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            scale.y = scale.x = parameters[0] - 1;
            channels.alpha = 0;
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            rotation.z = parameters[0];
            float args[3] = {0, 0, 5};
            Spawn(900, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            scale.x = 0.2f;
            scale.y = 0.2f;
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
        }
        if (sequence == 3) {
            RandomizeSpin(*this);
        }
        if (sequence == 4) {
            RandomizeTilt(*this);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 7 || sequence == 6) {
            RandomizeDrift(*this, 15, 0.1f);
        }
        if (sequence == 8) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(10) - 5.0f;
        }
        break;
    case 910:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            fighter->PlayCharacterSound(2);
            CreateFlash(*this, 800, 2, 5);
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        }
        if (sequence == 3) {
            scale.x = 2;
        }
        if (sequence == 4) {
            collision_limit = 0;
            float args[3] = {rotation.z, 0, 3};
            SpawnChild(910, position.x, position.y, direction, -1, args, 3);
            args[2] = 1;
            Spawn(910, position.x, position.y, direction, -1, args, 3);
            channels.alpha = 128;
        }
        break;
    case 911:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = -Atan2(opponent->position.y + 100 - position.y,
                                     direction * (opponent->position.x - position.x));
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = parameters[0] - 0.3f;
            channels.alpha = 0;
        }
        break;
    case 912:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            scale.x = 35;
        }
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
            channels.alpha = 192;
        }
        if (sequence == 14) {
            fighter->PlayCharacterSound(2);
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            float args[3] = {rotation.z, 0, 15};
            Spawn(920, position.x, position.y, direction, 1, args, 3);
            args[0] = rotation.z;
            args[1] = 0;
            args[2] = 17;
            SpawnChild(920, position.x, position.y, direction, -1, args, 3);
        }
        if (sequence == 15) {
            CreateFlash(*this, 920, 16, 2);
        }
        if (sequence == 16) {
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        }
        if (sequence == 17) {
            scale.x = 2;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        break;
    default:
        InitializeCommonAction();
    }
}
