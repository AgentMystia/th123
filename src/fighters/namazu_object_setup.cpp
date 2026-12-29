#include "fighters/namazu.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace {

typedef NamazuObject Object;

__forceinline void AttachOverlay(Object& object, short action, char layer, float sequence) {
    float args[] = {0, 0, sequence};
    object.SpawnChild(action, object.position.x, object.position.y, object.direction,
                      layer, args, 3);
}

__forceinline void StartDust(Object& object, bool reroll) {
    if (reroll) {
        object.action_values[0] = ObjectSetup::RandomStep(100, 0.1f) - 5;
    }
    object.action_values[0] = ObjectSetup::RandomStep(100, 0.1f) - 5;
    ObjectSetup::StartMotion(object);
    object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
}

__forceinline void StartRock(Object& object, short action, char layer) {
    if (object.sequence >= 0 && object.sequence <= 3) {
        AttachOverlay(object, action, layer, object.sequence + 8);
    }
    if (object.sequence >= 4 && object.sequence <= 7) {
        StartDust(object, true);
    }
}

__forceinline void StartBurst(Object& object) {
    if (object.sequence >= 0 && object.sequence <= 3) {
        object.scale.y = object.scale.x = RandomRange(4) * 0.1f + 0.8f;
        AttachOverlay(object, 816, -1, object.sequence + 8);
    }
    if (object.sequence >= 4 && object.sequence <= 7) {
        StartDust(object, true);
    }
}

__forceinline void SpawnPair(Object& object, short action, char layer, float last) {
    // Only used for the looping flash (sequence 13). Its update consumes no
    // parameters. Spawn copies slot 1 as bytes and it is set for the next layer.
    float args[3];
    args[0] = 0;
    args[2] = 13;
    object.Spawn(action, object.position.x, object.position.y, object.direction, layer, args, 3);
    args[1] = 0.5f;
    args[2] = last;
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartRollingRock(Object& object, short action) {
    object.collision_limit = 1;
    ObjectSetup::SelectSequence(object);
    if (object.sequence >= 0 && object.sequence <= 3) {
        AttachOverlay(object, action, 1, object.sequence + 8);
        object.parameters[0] += 30;
        object.action_values[0] = 2;
    }
    if (object.sequence >= 4 && object.sequence <= 7) {
        StartDust(object, true);
    }
    object.rotation.z = object.parameters[0];
}

__forceinline void RandomSprite(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
}

__forceinline void StartCloud(Object& object, bool timed) {
    if (object.sequence == 0) {
        object.collision_limit = 1;
    }
    if (object.sequence == 1) {
        RandomSprite(object);
    }
    if (object.sequence == 2) {
        RandomSprite(object);
    }
    if (object.sequence == 3) {
        if (timed) {
            object.scale.y = object.scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
            object.action_data[0] = static_cast<short>(RandomRange(180) + 60);
        }
        object.action_values[0] = static_cast<float>(RandomRange(360));
        object.action_values[1] = ObjectSetup::RandomStep(20, 0.1f) + 1;
        if (!timed) {
            object.action_values[2] = 200;
        }
        if (RandomRange(100) < 50) {
            object.action_values[1] *= -1;
        }
        object.channels.alpha = 0;
    }
    if (object.sequence == 4) {
        object.channels.alpha = 0;
    }
}

__forceinline void StartShard(Object& object) {
    object.collision_limit = 1;
    ObjectSetup::StartMotion(object);
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(20) * 0.01f + 0.9f;
    object.action_values[0] = RandomRange(10) - 5.0f;
}

__forceinline void StartFallingRock(Object& object) {
    object.collision_limit = 1;
    ObjectSetup::StartMotion(object);
    object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
}

__forceinline void Scatter(Object& object, int count, int arc, float angle,
                            float speed, int spread, float offset) {
    for (int i = 0; i < count; ++i) {
        float args[3];
        args[0] = -static_cast<float>(RandomRange(arc)) - angle;
        args[1] = RandomRange(50) * 0.1f + speed;
        args[2] = 3;
        object.Spawn(910, object.position.x + RandomRange(spread) - offset, object.position.y,
                     object.direction, 1, args, 3);
    }
}

} // namespace

void NamazuObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence >= 0 && sequence <= 3) {
            scale.y = scale.x = 0.1f;
            AttachOverlay(*this, 800, -1, sequence + 8);
        }
        if (sequence >= 4 && sequence <= 7) {
            StartDust(*this, false);
        }
        if (sequence >= 12 && sequence <= 15) {
            AttachOverlay(*this, 800, -1, sequence - 4);
        }
        break;
    case 801:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            ObjectSetup::StartMotion(*this);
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
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        break;
    case 810:
        collision_limit = 1;
        rotation.z = parameters[0];
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        StartRock(*this, 810, -1);
        if (sequence == 13) {
            speed.y = 5;
        }
        break;
    case 811:
        rotation.z = parameters[0];
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        StartRock(*this, 811, 1);
        if (sequence >= 8 && sequence <= 11) {
            collision_limit = 1;
            action_values[0] = position.x;
            action_values[1] = position.y;
            scale.x = 0;
            scale.y = 2;
        }
        if (sequence == 13) {
            speed.y = 5;
        }
        if (sequence == 14) {
            if (fighter->skill_levels[4] <= 1) {
                for (float i = 0; i < 3; ++i) {
                    float args[] = {15 * i - parameters[0], 20, i};
                    SpawnChild(811, position.x, position.y, direction, 1, args, 3);
                }
                action_data[4] = 3;
            } else if (fighter->skill_levels[4] <= 3) {
                for (float i = 0; i < 4; ++i) {
                    float args[] = {15 * i - parameters[0], 20, i};
                    SpawnChild(811, position.x, position.y, direction, 1, args, 3);
                }
                action_data[4] = 4;
            } else {
                for (float i = 0; i < 5; ++i) {
                    float args[] = {15 * i - parameters[0], 20, static_cast<int>(i) % 4};
                    SpawnChild(811, position.x, position.y, direction, 1, args, 3);
                }
                action_data[4] = 5;
            }
        }
        break;
    case 812:
        rotation.z = parameters[0];
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 4 || sequence == 5) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            StartDust(*this, false);
        }
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 815:
        collision_limit = 5;
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            scale.x = 10;
            scale.y = 0.1f;
        }
        break;
    case 816:
        collision_limit = 1;
        skill_index = 5;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        StartBurst(*this);
        if (sequence == 12) {
            ObjectSetup::StartMotion(*this);
            SpawnPair(*this, 816, 1, 14);
        }
        if (sequence == 15) {
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 16) {
            channels.alpha = 0;
            collision_limit = 0;
            rotation.z = parameters[0] + 180;
            AttachOverlay(*this, 816, -1, 8);
        }
        break;
    case 820:
        skill_index = 2;
        collision_limit = 3;
        action_values[0] = direction * 50 + fighter->position.x;
        action_values[1] = fighter->position.y + 170;
        action_values[2] = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            speed.y = 5;
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 1) {
            action_values[0] = 255;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 3) {
            position.x = Cos(parameters[0]) * parameters[1] + linked_parent->position.x;
            position.y = Sin(parameters[0]) * parameters[1] + linked_parent->position.y;
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        break;
    case 825:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.x = 40;
            rotation.y = direction * -40;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 1) {
            StartDust(*this, true);
        }
        break;
    case 826:
        rotation.z = parameters[0];
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            for (int i = 0; i < 8; ++i) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(50) * 0.1f + 5;
                args[2] = 1;
                Spawn(826, position.x, position.y, direction, 1, args, 3);
            }
        } else if (sequence >= 1 && sequence <= 4) {
            StartDust(*this, true);
        }
        break;
    case 848:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            rotation.x = direction * 60;
        }
        if (sequence == 4) {
            rotation.x = direction * 20;
        }
        if (sequence == 10) {
            action_values[0] = position.x - fighter->position.x;
            action_values[1] = position.y - fighter->position.y;
            speed.x = 25;
            speed.y = -3;
        }
        if (sequence == 11) {
            scale.y = scale.x = ObjectSetup::RandomStep(5, 0.1f) + 0.75f;
        }
        if (sequence == 12) {
            rotation.x = direction * 70;
        }
        break;
    case 850:
        StartRollingRock(*this, 850);
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            SetTrail(990, 20, 10, 1, kBlendAdd);
            speed.x = parameters[1];
            collision_limit = 1;
            sequence_time = static_cast<short>(RandomRange(360));
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 1;
            action_values[1] = RandomRange(5) + 3.0f;
        }
        if (sequence == 2) {
            RandomSprite(*this);
        }
        if (sequence == 4) {
            scale.y = scale.x = 0;
            action_values[0] = 1;
        }
        break;
    case 852:
        ObjectSetup::SelectSequence(*this);
        StartCloud(*this, true);
        break;
    case 853:
        StartRollingRock(*this, 853);
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            float width = RandomRange(10) + 10.0f;
            int length = RandomRange(10) + 5;
            SetTrail(990, width, length, 1, kBlendAdd);
            speed.y = parameters[1];
            collision_limit = 1;
            sequence_time = static_cast<short>(RandomRange(360));
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
            action_values[1] = RandomRange(5) + 3.0f;
        }
        if (sequence == 2) {
            RandomSprite(*this);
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
        }
        // Both passes advance the shared generator, even though the second
        // overwrites the first pass.
        if (sequence == 5) {
            StartDust(*this, true);
        }
        if (sequence == 5) {
            StartDust(*this, true);
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        StartCloud(*this, false);
        if (sequence == 5) {
            StartDust(*this, false);
        }
        if (sequence == 6) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 7) {
            collision_limit = 1;
        }
        if (sequence == 9) {
            action_values[0] = ObjectSetup::RandomStep(100, 0.1f) - 5;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(15) * 0.1f + 1;
        }
        break;
    case 856:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        StartRock(*this, 856, -1);
        if (sequence == 13) {
            speed.y = 5;
        }
        break;
    case 857:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        StartBurst(*this);
        if (sequence == 12) {
            ObjectSetup::StartMotion(*this);
            for (float i = 0; i < 6; ++i) {
                float args[3];
                args[0] = parameters[0] + RandomRange(20) - 10;
                args[1] = RandomRange(20) + 10.0f;
                args[2] = 0;
                Spawn(857, position.x, position.y, direction, -1, args, 3);
            }
            SpawnPair(*this, 857, -1, 15);
        }
        if (sequence == 14) {
            scale.y = scale.x = 0.1f;
            ignore_time_stop = 1;
            action_values[0] = 1;
            center.y = 200;
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[2] = 1;
            action_values[0] = position.x;
            action_values[1] = position.y;
            collision_limit = 1;
            position.x = Cos(parameters[0] + action_data[4] * 4) * parameters[1] * direction +
                         action_values[0];
            position.y = Sin(parameters[0] + action_data[4] * 4) * parameters[1] + action_values[1];
        }
        if (sequence == 3) {
            speed.y = 5;
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(4) * 0.1f + 0.8f;
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence >= 2 && sequence <= 5) {
            StartShard(*this);
        }
        break;
    case 910:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            Scatter(*this, 13, 120, 30, 3, 300, 150);
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(30) * 0.01f + 0.8f;
            collision_limit = 1;
            Scatter(*this, 11, 60, 60, 10, 60, 30);
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(125) * 0.01f + 0.75f;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 4) {
            scale.y = scale.x = RandomRange(30) * 0.01f + 0.9f;
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 5) {
            scale.y = scale.x = 0.5f;
        }
        break;
    case 920:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartFallingRock(*this);
        }
        break;
    case 930:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartFallingRock(*this);
            switch (g_Difficulty) {
            case 3:
                action_data[1] = 1;
                action_data[2] = 15;
                action_values[1] = 30;
                break;
            case 2:
                action_data[1] = 1;
                action_data[2] = 10;
                action_values[1] = 20;
                break;
            case 1:
                action_data[1] = 1;
                action_data[2] = 5;
                action_values[1] = 10;
                break;
            case 0:
                action_data[1] = 0;
                action_data[2] = 15;
                action_values[1] = 30;
                break;
            }
        }
        if (sequence == 3) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 4) {
            StartFallingRock(*this);
            SetTrail(993, 100, 20, 1, kBlendAdd);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 6) {
            scale.y = scale.x = 0.5f;
        }
        break;
    case 940:
    case 941:
    case 942:
    case 943:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
        }
        if (sequence >= 2 && sequence <= 5) {
            SetMask(995);
            mask->scale.y = mask->scale.x = 10;
            mask->position.x = position.x;
            mask->position.y = GroundHeight();
            mask->direction = direction;
            StartShard(*this);
        }
        break;
    case 944:
        ObjectSetup::SelectSequence(*this);
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(12) - 6.0f;
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
            action_values[1] = direction * fighter->attack_frame->effect_x + fighter->position.x;
            action_values[2] = fighter->position.y - fighter->attack_frame->effect_y;
        }
        break;
    case 971:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 981:
        ObjectSetup::SelectSequence(*this);
        if (sequence >= 2 && sequence <= 5) {
            StartShard(*this);
        }
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
