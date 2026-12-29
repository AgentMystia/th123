#include "fighters/yuyuko.h"
#include "core/math.h"
#include "core/random.h"

namespace {

typedef YuyukoObject Object;

// Some effects round the product before adding an offset. Others keep
// extended precision until assignment, so they use the expression directly.
__forceinline float RandomStep(unsigned int count, float step) {
    return static_cast<float>(RandomRange(count) * step);
}

__forceinline void SelectSequence(Object& object) {
    object.SetSequence(static_cast<short>(object.parameters[2]));
}

__forceinline void StartMotion(Object& object) {
    object.SetVelocity(object.parameters[0], object.parameters[1]);
}

__forceinline void CreateLinked(Object& object, short id, char layer, int sequence) {
    float args[3] = {0, 0, static_cast<float>(sequence)};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, layer, args, 3);
}

__forceinline void StartDrift(Object& object) {
    object.action_values[0] = RandomStep(100, 0.1f) - 5;
    StartMotion(object);
    object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
}

__forceinline void RerollDrift(Object& object) {
    // The initial sample is replaced before motion begins. Both draws count.
    object.action_values[0] = RandomStep(100, 0.1f) - 5;
    StartDrift(object);
}

template <int Count>
__forceinline void CreateFan(Object& object) {
    for (float i = 0; i < Count; ++i) {
        float args[3];
        args[0] = 15 * i - object.parameters[0];
        args[1] = 20;
        args[2] = Count <= 4 ? i : static_cast<float>(static_cast<int>(i) % 4);
        object.SpawnChild(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.action_data[4] = Count;
}

__forceinline void SetupFan(Object& object) {
    object.rotation.z = object.parameters[0];
    object.skill_index = 4;
    SelectSequence(object);
    if (object.sequence >= 0 && object.sequence <= 3) {
        CreateLinked(object, 811, 1, object.sequence + 8);
    }
    if (object.sequence >= 4 && object.sequence <= 7) {
        RerollDrift(object);
    }
    if (object.sequence >= 8 && object.sequence <= 11) {
        object.collision_limit = 1;
        object.action_values[0] = object.position.x;
        object.action_values[1] = object.position.y;
        object.scale.x = 0;
        object.scale.y = 2;
    }
    if (object.sequence == 13) {
        object.speed.y = 5;
    }
    if (object.sequence == 14) {
        if (object.fighter->skill_levels[4] <= 1) {
            CreateFan<3>(object);
        } else if (object.fighter->skill_levels[4] <= 2) {
            CreateFan<4>(object);
        } else if (object.fighter->skill_levels[4] <= 3) {
            CreateFan<5>(object);
        } else {
            CreateFan<6>(object);
        }
    }
}

__forceinline void SetupLinkedBurst(Object& object) {
    object.collision_limit = 1;
    object.skill_index = 5;
    object.rotation.z = object.parameters[0];
    SelectSequence(object);
    if (object.sequence >= 0 && object.sequence <= 3) {
        object.scale.y = object.scale.x = RandomRange(4) * 0.1f + 0.8f;
        CreateLinked(object, 816, -1, object.sequence + 8);
    }
    if (object.sequence >= 4 && object.sequence <= 7) {
        RerollDrift(object);
    }
    if (object.sequence == 12) {
        StartMotion(object);
        float args[3];
        // Sequence 13 scales and fades independently. Its pattern must loop
        // until removal. The pool copies these slots as bytes, and only the
        // separately spawned sequence 14 consumes the second slot.
        args[0] = 0;
        args[2] = 13;
        object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[1] = 0.5f;
        args[2] = 14;
        object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 15) {
        object.scale.y = object.scale.x = object.parameters[1];
    }
    if (object.sequence == 16) {
        object.channels.alpha = 0;
        object.collision_limit = 0;
        object.rotation.z = object.parameters[0] + 180;
        CreateLinked(object, 816, -1, 8);
    }
}

__forceinline void RandomizeSprite(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomStep(50, 0.01f) + 1;
}

__forceinline void SetupBurst(Object& object, short action) {
    object.collision_limit = 1;
    SelectSequence(object);
    if (object.sequence >= 0 && object.sequence <= 3) {
        CreateLinked(object, action, 1, object.sequence + 8);
        object.parameters[0] += 30;
        object.action_values[0] = 2;
    }
    if (object.sequence >= 4 && object.sequence <= 7) {
        RerollDrift(object);
    }
    object.rotation.z = object.parameters[0];
}

__forceinline void StartOrbit(Object& object, int sequence) {
    object.scale.x = 5;
    object.scale.y = 0.1f;
    object.position.x = object.fighter->position.x +
        Cos(-object.parameters[0] - object.fighter->action_values[0]) * object.parameters[1] *
        object.direction;
    object.position.y = object.fighter->position.y +
        Sin(-object.parameters[0] - object.fighter->action_values[0]) *
        object.parameters[1] * 0.15f;
    if (Sin(object.fighter->action_values[0] - object.parameters[0]) > 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
    object.rotation.z = Cos(object.fighter->action_values[0] - object.parameters[0]) *
        object.parameters[3] - 90;
    CreateLinked(object, 869, object.layer, sequence);
}

} // namespace

void YuyukoObject::InitializeAction() {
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
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence >= 0 && sequence <= 3) {
            scale.y = scale.x = 0.1f;
            CreateLinked(*this, 800, -1, sequence + 8);
        }
        if (sequence >= 4 && sequence <= 7) {
            StartDrift(*this);
        }
        if (sequence >= 12 && sequence <= 15) {
            CreateLinked(*this, 800, -1, sequence - 4);
        }
        break;
    case 801:
        SelectSequence(*this);
        if (sequence == 1) {
            StartMotion(*this);
            collision_limit = 1;
        }
        if (sequence == 2) {
            speed.y = position.y;
            speed.x = 0;
        }
        if (sequence == 3) {
            collision_limit = 3;
        }
        if (sequence == 4) {
            speed.y = 2;
        }
        if (sequence == 5) {
            StartMotion(*this);
            collision_limit = 1;
        }
        break;
    case 810:
        collision_limit = 1;
        rotation.z = parameters[0];
        skill_index = 0;
        SelectSequence(*this);
        if (sequence >= 0 && sequence <= 3) {
            CreateLinked(*this, 810, -1, sequence + 8);
        }
        if (sequence >= 4 && sequence <= 7) {
            RerollDrift(*this);
        }
        if (sequence == 13) {
            speed.y = 5;
        }
        break;
    case 811:
        SetupFan(*this);
        break;
    case 812:
        rotation.z = parameters[0];
        skill_index = 8;
        SelectSequence(*this);
        if (sequence == 1 || sequence == 4 || sequence == 5) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            StartDrift(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 815:
        collision_limit = 5;
        skill_index = 1;
        SelectSequence(*this);
        if (sequence >= 1 && sequence <= 3) {
            scale.x = 10;
            scale.y = 0.1f;
        }
        break;
    case 816:
        SetupLinkedBurst(*this);
        break;
    case 817:
        SelectSequence(*this);
        skill_index = 9;
        if (sequence == 1) {
            action_data[0] = 1;
            speed.x = parameters[0];
            speed.y = parameters[1];
            collision_limit = 1;
        }
        if (sequence == 2) {
            StartMotion(*this);
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
        }
        if (sequence == 3) {
            StartMotion(*this);
            speed.y += 2;
        }
        break;
    case 820:
        SelectSequence(*this);
        skill_index = 2;
        collision_limit = 3;
        action_values[0] = fighter->position.x + direction * 50;
        action_values[1] = fighter->position.y + 170;
        action_values[2] = 1;
        action_data[3] = 4;
        if (sequence == 4) {
            if (fighter->skill_levels[2] >= 1) {
                action_data[3] = 5;
            }
            if (fighter->skill_levels[2] >= 3) {
                ++action_data[3];
            }
            if (fighter->skill_levels[2] >= 4) {
                ++action_data[3];
            }
        }
        if (sequence == 3) {
            speed.y = 5;
        }
        break;
    case 821:
        skill_index = 6;
        SelectSequence(*this);
        if (sequence == 0) {
            StartMotion(*this);
        }
        if (sequence == 1) {
            action_values[0] = 255;
            collision_limit = 1;
            StartMotion(*this);
        }
        if (sequence == 3) {
            position.x = linked_parent->position.x + Cos(parameters[0]) * parameters[1];
            position.y = linked_parent->position.y + Sin(parameters[0]) * parameters[1];
            scale.y = scale.x = RandomStep(10, 0.1f) + 0.5f;
        }
        break;
    case 822:
        SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
        }
        if (sequence == 1) {
            RerollDrift(*this);
        }
        if (sequence == 5) {
            scale.y = scale.x += RandomRange(30) * 0.1f;
        }
        break;
    case 825:
        SelectSequence(*this);
        if (sequence == 0) {
            rotation.x = 40;
            rotation.y = static_cast<float>(direction * -40);
            rotation.z = static_cast<float>(RandomRange(360));
            scale.x = RandomRange(25) * 0.01f + 0.5f;
            if (fighter->skill_levels[3] >= 3) {
                scale.x += 0.25f;
            }
            scale.y = scale.x;
        }
        if (sequence == 1) {
            StartDrift(*this);
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomStep(100, 0.1f) - 5;
            StartMotion(*this);
            scale.y = scale.x = RandomRange(150) * 0.01f + 1.5f;
            speed.y *= 0.1f;
            if (speed.y < 0) {
                speed.y = -speed.y;
            }
            speed.y += RandomRange(60) * 0.1f + 3;
            action_data[0] = static_cast<short>(RandomRange(15) + 7);
        }
        break;
    case 826:
        rotation.z = parameters[0];
        skill_index = 7;
        SelectSequence(*this);
        if (sequence == 0 || sequence == 5) {
            for (int i = 0; i < 8; ++i) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(50) * 0.1f + 5;
                args[2] = 1;
                Spawn(826, position.x, position.y, direction, 1, args, 3);
            }
        } else if (sequence >= 1 && sequence <= 4) {
            RerollDrift(*this);
        }
        break;
    case 827:
        rotation.z = parameters[0];
        skill_index = 11;
        SelectSequence(*this);
        if (sequence == 1) {
            RerollDrift(*this);
        }
        break;
    case 848:
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence == 3) {
            rotation.x = static_cast<float>(direction * 60);
        }
        if (sequence == 4) {
            rotation.x = static_cast<float>(direction * 20);
        }
        if (sequence == 10) {
            action_values[0] = position.x - fighter->position.x;
            action_values[1] = position.y - fighter->position.y;
            speed.x = 25;
            speed.y = -3;
        }
        if (sequence == 11) {
            scale.y = scale.x = RandomStep(5, 0.1f) + 0.75f;
        }
        if (sequence == 12) {
            rotation.x = static_cast<float>(direction * 60);
        }
        break;
    case 850:
        SetupBurst(*this, 850);
        break;
    case 851:
        SelectSequence(*this);
        if (sequence == 1) {
            SetTrail(990, 20, 10, 1, kBlendAdd);
            speed.x = parameters[1];
            collision_limit = 1;
            sequence_time = static_cast<short>(RandomRange(360));
            scale.y = scale.x = RandomStep(50, 0.01f) + 1;
            action_values[1] = static_cast<float>(RandomRange(5)) + 3;
        }
        if (sequence == 2) {
            RandomizeSprite(*this);
        }
        if (sequence == 4) {
            scale.y = scale.x = 0;
            action_values[0] = 1;
        }
        break;
    case 852:
        SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            RandomizeSprite(*this);
        }
        if (sequence == 2) {
            RandomizeSprite(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomStep(100, 0.01f) + 1;
            action_data[0] = static_cast<short>(RandomRange(180) + 60);
            action_values[0] = static_cast<float>(RandomRange(360));
            action_values[1] = RandomStep(20, 0.1f) + 1;
            if (RandomRange(100) < 50) {
                action_values[1] *= -1;
            }
            channels.alpha = 0;
        }
        if (sequence == 4) {
            channels.alpha = 0;
        }
        break;
    case 853:
        SetupBurst(*this, 853);
        break;
    case 854:
        SelectSequence(*this);
        if (sequence == 1) {
            const float width = RandomRange(10) + 10.0f;
            const int length = RandomRange(10) + 5;
            SetTrail(990, width, length, 1, kBlendAdd);
            speed.y = parameters[1];
            collision_limit = 1;
            sequence_time = static_cast<short>(RandomRange(360));
            scale.y = scale.x = RandomStep(100, 0.01f) + 1;
            action_values[1] = static_cast<float>(RandomRange(5)) + 3;
        }
        if (sequence == 2) {
            RandomizeSprite(*this);
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            if (RandomRange(100) <= 49) {
                action_values[1] = 1;
            } else {
                action_values[1] = -1;
            }
        }
        if (sequence == 4) {
            scale.y = scale.x = 0;
            action_values[0] = 1;
            action_values[1] = 1;
        }
        // Both passes independently consume their random values.
        if (sequence == 5) {
            RerollDrift(*this);
        }
        if (sequence == 5) {
            RerollDrift(*this);
        }
        break;
    case 855:
        SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            RandomizeSprite(*this);
        }
        if (sequence == 2) {
            RandomizeSprite(*this);
        }
        if (sequence == 3) {
            action_values[0] = static_cast<float>(RandomRange(360));
            action_values[1] = RandomStep(20, 0.1f) + 1;
            action_values[2] = 200;
            action_values[3] = static_cast<float>(RandomRange(360));
            if (RandomRange(100) < 50) {
                action_values[1] *= -1;
            }
            channels.alpha = 0;
        }
        if (sequence == 4) {
            channels.alpha = 0;
        }
        if (sequence == 5) {
            StartDrift(*this);
        }
        if (sequence == 6) {
            StartMotion(*this);
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 7) {
            collision_limit = 1;
        }
        if (sequence == 9) {
            action_values[0] = RandomStep(100, 0.1f) - 5;
            StartMotion(*this);
            scale.y = scale.x = RandomRange(15) * 0.1f + 1;
        }
        break;
    case 856:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence >= 0 && sequence <= 3) {
            CreateLinked(*this, 856, -1, sequence + 8);
        }
        if (sequence >= 4 && sequence <= 7) {
            RerollDrift(*this);
        }
        if (sequence == 13) {
            speed.y = 5;
        }
        break;
    case 857:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence >= 0 && sequence <= 3) {
            scale.y = scale.x = RandomRange(4) * 0.1f + 0.8f;
            CreateLinked(*this, 816, -1, sequence + 8);
        }
        if (sequence >= 4 && sequence <= 7) {
            RerollDrift(*this);
        }
        if (sequence == 12) {
            StartMotion(*this);
            float args[3];
            for (float i = 0; i < 6; ++i) {
                args[0] = parameters[0] + RandomRange(20) - 10;
                args[1] = RandomRange(20) + 10.0f;
                args[2] = 0;
                Spawn(857, position.x, position.y, direction, -1, args, 3);
            }
            args[0] = 0;
            args[2] = 13;
            Spawn(857, position.x, position.y, direction, -1, args, 3);
            args[1] = 0.5f;
            args[2] = 15;
            Spawn(857, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 14) {
            scale.y = scale.x = 0.1f;
            ignore_time_stop = 1;
            action_values[0] = 1;
            center.y = 200;
        }
        break;
    case 858:
        SelectSequence(*this);
        if (sequence == 1) {
            action_values[2] = 1;
            action_values[0] = position.x;
            action_values[1] = position.y;
            collision_limit = 1;
            position.x = action_values[0] +
                Cos(parameters[0] + action_data[4] * 4) * parameters[1] * direction;
            position.y = action_values[1] +
                Sin(parameters[0] + action_data[4] * 4) * parameters[1];
        }
        if (sequence == 3) {
            speed.y = 5;
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(4) * 0.1f + 0.8f;
        }
        break;
    case 859:
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = RandomRange(40) * 0.01f + 0.8f;
        }
        if (sequence == 1) {
            action_values[0] = RandomRange(7) * 0.1f + 0.3f;
            StartMotion(*this);
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(25) * 0.1f + 0.5f;
            channels.alpha = 0;
            StartMotion(*this);
        }
        if (sequence == 2) {
            channels.alpha = 0;
        }
        break;
    case 869:
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence == 1 || sequence == 3) {
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 2) {
            StartOrbit(*this, 1);
        }
        if (sequence == 4) {
            StartOrbit(*this, 3);
        }
        if (sequence == 6 || sequence == 9) {
            scale.y = scale.x = 0.75f;
            collision_limit = 1;
            float args[3] = {parameters[0], 0, static_cast<float>(sequence + 1)};
            SpawnChild(869, position.x, position.y, direction, -1, args, 3);
        }
        break;
    case 900:
        action_values[0] = fighter->position.x + direction * 50;
        action_values[1] = fighter->position.y + 170;
        action_values[2] = 1;
        SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
        }
        if (sequence == 3) {
            speed.y = 5;
        }
        if (sequence == 4) {
            channels.alpha = 0;
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 901:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence == 3) {
            speed.y = 5;
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 902:
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence >= 0 && sequence <= 3) {
            collision_limit = 1;
            CreateLinked(*this, 902, -1, sequence + 8);
        }
        if (sequence >= 4 && sequence <= 7) {
            RerollDrift(*this);
        }
        break;
    case 920:
        rotation.z = parameters[0];
        SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            position.x = action_values[0] + Cos(-parameters[0]) * parameters[1] * direction;
            position.y = action_values[1] + Sin(-parameters[0]) * parameters[1];
            channels.alpha = 0;
        }
        break;
    case 922:
        SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0.05f;
            center.x = 0;
            center.y = 100;
            action_values[0] = 1;
            action_values[1] = 1;
        }
        if (sequence == 1) {
            action_values[0] = 0.4f;
            center.x = 0;
            center.y = 100;
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
        }
        if (sequence == 4) {
            action_values[0] = 0.6f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    default:
        InitializeCommonAction();
    }
}
