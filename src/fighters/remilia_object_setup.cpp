#include "fighters/remilia.h"
#include "core/random.h"

namespace {

__forceinline void SelectSequence(RemiliaObject& object) {
    object.SetSequence(static_cast<short>(object.parameters[2]));
}

// Some variants keep the sequence supplied by SetAction when the argument is zero.
__forceinline void SelectNonzeroSequence(RemiliaObject& object) {
    if (object.parameters[2] != 0) {
        SelectSequence(object);
    }
}

// The two products round to single precision before the addition.
__forceinline void RandomizeScale(RemiliaObject& object) {
    object.scale.x = static_cast<float>(RandomRange(200) * 0.01f) + 1;
    object.scale.y = static_cast<float>(RandomRange(100) * 0.01f) + 1;
}

__forceinline void RandomizeTilt(RemiliaObject& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.x = object.direction * static_cast<float>(RandomRange(20) + 50);
    if (RandomRange(100) < 50) {
        object.rotation.y = 180;
    }
    object.scale.y = object.scale.x = RandomRange(40) * 0.01f + 0.8f;
}

__forceinline void StartSpin(RemiliaObject& object) {
    object.action_values[0] = 1;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.x = RandomRange(140) - 70.0f;
    object.rotation.y = RandomRange(140) - 70.0f;
}

__forceinline void RandomizeStart(RemiliaObject& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(10) * 0.05f + 1;
}

__forceinline void RandomizeDrift(RemiliaObject& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[1] = RandomRange(20) * 0.1f - 1;
}

__forceinline void SetInitialTilt(RemiliaObject& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.rotation.x = static_cast<float>(object.direction * 85);
}

__forceinline void SetupPairedSprite(RemiliaObject& object, int tilt, int angle) {
    SelectNonzeroSequence(object);
    if (object.sequence == 0 || object.sequence == 1) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.rotation.y = 60;
        object.rotation.x = static_cast<float>(object.direction * tilt);
        object.action_values[0] = 0.6f;
        object.action_values[1] = 12;
    }
    if (object.sequence == 2) {
        object.rotation.z = static_cast<float>(angle);
        object.action_values[0] = 1;
    }
}

__forceinline void SetupAction826(RemiliaObject& object) {
    switch (object.sequence) {
    case 0:
        SetInitialTilt(object);
        break;
    case 1:
        RandomizeDrift(object);
        break;
    case 3:
        RandomizeTilt(object);
        break;
    case 4:
    case 6:
        object.collision_limit = 1;
        break;
    // Keep the two random draws in each sequence, as in the original switch.
    case 5:
        RandomizeScale(object);
        break;
    case 7:
        RandomizeScale(object);
        break;
    }
}

__forceinline void SetupAction901(RemiliaObject& object) {
    switch (object.sequence) {
    case 0:
        SetInitialTilt(object);
        break;
    case 1:
        RandomizeDrift(object);
        break;
    case 2:
        object.rotation.z = object.parameters[0];
        break;
    case 3:
        RandomizeTilt(object);
        break;
    case 4:
        object.collision_limit = 1;
        break;
    case 5:
        RandomizeScale(object);
        break;
    case 6:
        object.scale.y = object.scale.x = 3;
        object.channels.alpha = 0;
        object.rotation.x = 85;
        break;
    case 7:
        object.collision_limit = 1;
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        break;
    // Both sequences follow the spawn angle through separate switch entries.
    case 8:
        object.rotation.z = object.parameters[0];
        break;
    case 9:
        object.rotation.z = object.parameters[0];
        break;
    case 10:
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.rotation.y = static_cast<float>(RandomRange(20) + 50);
        if (RandomRange(100) < 50) {
            object.rotation.x = 180;
        }
        object.scale.y = object.scale.x = RandomRange(40) * 0.01f + 0.8f;
        break;
    }
}

} // namespace

void RemiliaObject::InitializeAction() {
    speed.y = speed.x = 0;
    action_values[4] = action_values[3] = action_values[2] =
        action_values[1] = action_values[0] = 0;
    graze_count = 0;
    cancel_count = 0;
    collision_limit = 0;
    counter_damage_scale = 1;
    action_data[4] = action_data[3] = action_data[2] = action_data[1] = action_data[0] = 0;
    forced_counters = 0;

    switch (action) {
    case 800:
        SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            // The linked child follows the same heading in sequence 1.
            float args[3] = { parameters[0], 0, 1 };
            SpawnChild(800, position.x, position.y, direction, -1, args, 3);
            SetTrail(991, 5, 5, 1, kBlendAdd);
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
        }
        if (sequence == 2 || sequence == 3) {
            RandomizeStart(*this);
            SetVelocity(parameters[0], parameters[1]);
        }
        break;
    case 801:
        SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 10;
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            SetTrail(991, 20, 20, 1, kBlendAdd);
        }
        if (sequence == 2) {
            collision_limit = 7;
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
            SetTrail(991, 20, 20, 1, kBlendAdd);
        }
        break;
    case 803:
        collision_limit = 1;
        // Fall through.
    case 811:
    case 820:
        SelectSequence(*this);
        break;
    case 810:
        skill_index = 0;
        SelectSequence(*this);
        if (sequence == 0) {
            RandomizeStart(*this);
        }
        break;
    case 815:
        collision_limit = 1;
        rotation.z = parameters[0];
        skill_index = 1;
        SelectSequence(*this);
        if (sequence == 0) {
            rotation.y = 70;
            action_values[0] = 1;
            action_values[1] = RandomRange(360) - 180.0f;
            action_values[3] = 2 * (action_values[1] < 0);
            action_values[4] = 10;
        }
        if (sequence == 1) {
            SetTrail(991, 10, 20, 1, kBlendAdd);
            collision_limit = 2;
            SetVelocity(parameters[0], parameters[1]);
            rotation.z = parameters[0];
        }
        if (sequence == 2) {
            rotation.y = 70;
            action_values[0] = 0.15f;
        }
        if (sequence == 3) {
            rotation.y = 70;
            action_values[0] = 0.2f;
            action_values[1] = 12;
        }
        break;
    case 816:
        rotation.z = parameters[0];
        skill_index = 5;
        SelectSequence(*this);
        if (sequence <= 4) {
            collision_limit = 1;
        }
        if ((sequence == 5 || sequence == 6) && parameters[4] != 0) {
            collision_limit = 1;
        }
        break;
    case 817:
        collision_limit = 1;
        rotation.z = parameters[0];
        skill_index = 9;
        SelectSequence(*this);
        if (sequence == 0) {
            SetVelocity(parameters[0], parameters[1]);
        }
        break;
    case 821:
        skill_index = 6;
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 4;
        }
        if (sequence == 3) {
            collision_limit = 4;
        }
        if (sequence == 4) {
            collision_limit = 4;
        }
        break;
    case 825:
        skill_index = 3;
        SelectSequence(*this);
        if (sequence == 0) {
            center.x = 0;
            center.y = 80;
            rotation.z = parameters[0];
        }
        break;
    case 826:
        skill_index = 7;
        SelectSequence(*this);
        SetupAction826(*this);
        break;
    case 827:
        skill_index = 11;
        SelectSequence(*this);
        if (sequence == 0 || sequence == 5) {
            SetVelocity(parameters[0], parameters[1]);
            collision_limit = 3;
            if (fighter->skill_levels[11] >= 2) {
                collision_limit = 4;
            }
            if (fighter->skill_levels[11] >= 3) {
                collision_limit = 5;
            }
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
        }
        break;
    case 848:
        rotation.z = parameters[0];
        SelectSequence(*this);
        break;
    case 850:
        ignore_time_stop = 1;
        collision_limit = 1;
        SelectNonzeroSequence(*this);
        break;
    case 851:
        SelectNonzeroSequence(*this);
        if (sequence == 0 || sequence == 1) {
            ignore_time_stop = 1;
        }
        if (sequence == 2 || sequence == 3) {
            rotation.z = parameters[0];
            collision_limit = 1;
        }
        if (sequence == 4) {
            action_values[0] = 0.25f;
        }
        break;
    case 852:
        ignore_time_stop = 1;
        SelectNonzeroSequence(*this);
        if (sequence == 0 || sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = 45;
            rotation.x = static_cast<float>(-45 * direction);
            action_values[0] = 0.3f;
            action_values[1] = 12;
        }
        break;
    case 853:
        ignore_time_stop = 1;
        collision_limit = 1;
        SelectNonzeroSequence(*this);
        if (sequence == 4) {
            action_values[0] = 1;
        }
        if (sequence == 6) {
            scale.x = static_cast<float>(RandomRange(100) * 0.01f) + 0.25f;
            SetMask(990);
            mask->scale.x = 10;
            mask->scale.y = 10;
            mask->position.x = position.x;
            mask->position.y = position.y;
            mask->direction = direction;
            speed.y = 30;
        }
        break;
    case 854:
        SelectNonzeroSequence(*this);
        if (sequence == 0 || sequence == 1) {
            ignore_time_stop = 1;
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            collision_limit = 5;
            float args[3] = { parameters[0], 0, 6 };
            SpawnChild(854, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        if (sequence == 4) {
            action_values[0] = 0.25f;
        }
        if (sequence == 5) {
            rotation.y = 70;
            action_values[0] = 0.4f;
            action_values[1] = 12;
        }
        if (sequence == 6) {
            rotation.z = parameters[0];
        }
        if (sequence == 7) {
            action_values[0] = 0.4f;
        }
        break;
    case 855:
        SetupPairedSprite(*this, -50, -120);
        break;
    case 856:
        SetupPairedSprite(*this, 50, -60);
        break;
    case 857:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectSequence(*this);
        break;
    case 858:
        SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
        }
        break;
    case 859:
        SelectSequence(*this);
        if (sequence == 1) {
            scale.y = scale.x = 0.5f;
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 6) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 900:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectSequence(*this);
        break;
    case 901:
        SelectSequence(*this);
        SetupAction901(*this);
        break;
    case 902:
        SelectSequence(*this);
        if (sequence == 0 || sequence == 5) {
            collision_limit = 1;
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1]);
        }
        if (sequence == 1) {
            channels.alpha = 0;
            collision_limit = 0;
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1]);
        }
        if (sequence == 2) {
            StartSpin(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 903:
        SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = parameters[0];
        }
        if (sequence == 1) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 3) {
            collision_limit = 1;
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1]);
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.25f;
        }
        if (sequence == 6) {
            StartSpin(*this);
        }
        if (sequence == 7) {
            action_values[0] = 1;
            channels.alpha = 0;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        // Reset the local state without running the shared action script.
        break;
    default:
        InitializeCommonAction();
    }
}
