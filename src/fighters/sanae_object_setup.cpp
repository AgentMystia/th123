#include "fighters/sanae.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace {

typedef SanaeObject Object;

__forceinline void StartSpark(Object& object, float size, float base, bool change_angle) {
    object.scale.y = object.scale.x = RandomRange(200) * 0.01f + size;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.parameters[1] = RandomRange(15) * 0.1f + base;
    if (change_angle) {
        object.parameters[0] = static_cast<float>(RandomRange(360));
    }
}

__forceinline void StartComet(Object& object) {
    object.action_values[0] = RandomRange(10) - 5.0f;
    StartSpark(object, 1, 15, true);
}

// These effects draw directly from the shared generator.
__forceinline void StartDust(Object& object) {
    object.scale.y = object.scale.x = (RandomU32() % 100) * 0.01f + 1;
    object.rotation.z = static_cast<float>(RandomU32() % 360);
}

__forceinline void ReadSpeed(Object& object) {
    object.speed.x = object.parameters[0];
    object.speed.y = object.parameters[1];
}

__forceinline void StartAtFrame(Object& object, bool tint) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(12) - 6.0f;
    object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
    if (tint) {
        object.SetHue(RandomRange(360));
    }
    object.action_values[1] = object.direction * object.fighter->attack_frame->effect_x +
                              object.fighter->position.x;
    object.action_values[2] = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void StartLayers(Object& object, short id) {
    object.rotation.z = object.parameters[0];
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        float args[] = {object.parameters[0], 0, 1, object.scale.x};
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 4);
        args[2] = 2;
        object.Spawn(id, object.position.x, object.position.y, object.direction, -1, args, 4);
        args[2] = 3;
        object.Spawn(id, object.position.x, object.position.y, object.direction, -1, args, 4);
    }
    if (object.sequence == 1 || object.sequence == 2 || object.sequence == 3) {
        object.scale.x = object.parameters[3];
        object.scale.y = object.parameters[3];
    }
}

__forceinline void SpawnPair(Object& object, short id, float angle) {
    float args[] = {0, angle, 1};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartOrbit(Object& object) {
    object.rotation.y = 60;
    object.rotation.z = object.parameters[1];
    object.parameters[1] = 0;
    object.action_values[3] = 2;
    float args[4];
    args[0] = 0;
    args[1] = object.rotation.z;
    object.action_values[0] = object.position.x;
    object.action_values[1] = object.position.y;
    object.collision_limit = 5;
    args[2] = 1;
    object.SpawnChild(805, object.position.x, object.position.y, object.direction, 1, args, 3);
    // Only the central object creates the other four points.
    if (object.parameters[3] == 0) {
        args[2] = 2;
        object.SpawnChild(805, object.position.x, object.position.y, object.direction, 1, args, 3);
        for (float i = 1; i < 5; ++i) {
            args[0] = object.parameters[0];
            args[1] = object.rotation.z;
            args[2] = 6;
            args[3] = i * 72;
            object.SpawnChild(805, object.position.x, object.position.y, object.direction, 1,
                              args, 4);
        }
    }
    if (object.linked_parent) {
        object.AttachCollision(object.linked_parent);
    }
}

__forceinline void StartPillar(Object& object) {
    object.center.x = static_cast<float>(object.attack_frame->effect_x);
    object.center.y = static_cast<float>(-object.attack_frame->effect_y);
    object.channels.alpha = 0;
    object.scale.x = 0.05f;
    object.scale.y = 3;
}

__forceinline void SetGroundMask(Object& object) {
    object.SetMask(995);
    object.mask->scale.y = object.mask->scale.x = 10;
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.GroundHeight();
    object.mask->direction = object.direction;
}

__forceinline void StartSplash(Object& object) {
    SetGroundMask(object);
    float args[3];
    for (float i = 0; i < 10; ++i) {
        args[0] = i * 36 + RandomRange(15);
        args[1] = RandomRange(30) * 0.1f + 20;
        args[2] = 2;
        object.Spawn(848, object.position.x, object.GroundHeight(), object.direction,
                     1 - 2 * (Sin(-args[0]) >= 0), args, 3);
    }
    for (float i = 0; i < 5; ++i) {
        args[0] = -30.0f - RandomRange(120);
        args[1] = RandomRange(30) * 0.1f + 15;
        args[2] = 5.0f + (RandomRange(100) >= 50);
        object.Spawn(808, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    object.center.x = 0;
    object.center.y = 95;
}

__forceinline void StartFall(Object& object) {
    object.gravity.y = 0.5f;
    object.speed.y = -45;
    object.collision_limit = 1;
    object.shadow = true;
    object.shadow_offset = -6;
    if (object.parameters[3] == 1) {
        float args[] = {0, 0, 4, 0};
        object.SpawnChild(822, object.position.x - object.direction * 200, object.position.y,
                          -object.direction, 1, args, 4);
        if (object.fighter->skill_levels[10] >= 2) {
            object.SpawnChild(822, object.position.x + object.direction * 75, object.position.y,
                              object.direction, 1, args, 4);
            object.SpawnChild(822, object.position.x - object.direction * 275, object.position.y,
                              -object.direction, 1, args, 4);
        }
        if (object.fighter->skill_levels[10] >= 4) {
            object.SpawnChild(822, object.position.x + object.direction * 150, object.position.y,
                              object.direction, 1, args, 4);
            object.SpawnChild(822, object.position.x - object.direction * 350, object.position.y,
                              -object.direction, 1, args, 4);
        }
    }
    if (object.linked_parent) {
        object.AttachCollision(object.linked_parent);
    }
}

__forceinline void StartFrog(Object& object, bool skill) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.collision_limit = 1;
        ReadSpeed(object);
    }
    if (object.sequence == 5) {
        object.collision_limit = skill ? object.fighter->skill_levels[1] + 10 : 14;
    }
    if (object.sequence == 7) {
        object.collision_limit = 1;
    }
    if (object.sequence == 8 || object.sequence == 16 || (skill && object.sequence == 17)) {
        object.collision_limit = 1;
    }
    if (object.sequence == 9 || object.sequence == 12) {
        object.action_values[0] = 0.5f;
    }
    if (object.sequence == 10 || object.sequence == 13) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(10) - 5.0f;
    }
    if (object.sequence == 11) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = 0.2f;
    }
    if (object.sequence == 14) {
        object.scale.y = object.scale.x = 0.1f;
    }
}

__forceinline void StartShard(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.75f;
    ObjectSetup::StartMotion(object);
}

__forceinline void StartLeaf(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(10) - 5.0f;
    object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.75f;
}

__forceinline void StartWind(Object& object, bool expand) {
    if (object.sequence == 4) {
        object.rotation.z = object.parameters[0];
        ObjectSetup::StartMotion(object);
        object.collision_limit = 1;
        if (expand) {
            object.action_values[0] = RandomRange(50) * 0.01f + 0.75f;
        }
        object.scale.y = object.scale.x = 0.2f;
    }
    if (object.sequence == 5) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = 2;
    }
    if (object.sequence == 6) {
        object.rotation.z = object.parameters[0];
    }
    if (object.sequence == 7) {
        object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
    }
}

__forceinline void SpawnDebris(Object& object, short action, int count, int arc, float angle,
                               int speed, float base) {
    for (int i = 0; i < count; ++i) {
        float args[] = {-static_cast<float>(RandomRange(arc)) - angle,
                        RandomRange(speed) + base, 1};
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartDebris(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(100, 0.01f) + 0.5f;
    ObjectSetup::StartMotion(object);
}

__forceinline void StartStory(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        switch (g_Difficulty) {
        case 3: object.action_data[0] = 25; break;
        case 2: object.action_data[0] = 20; break;
        case 1: object.action_data[0] = 15; break;
        case 0: object.action_data[0] = 10; break;
        }
    }
    if (object.sequence == 1) {
        switch (g_Difficulty) {
        case 3: object.action_values[0] = 2; break;
        case 2: object.action_values[0] = 1; break;
        case 1: object.action_values[0] = 0.5f; break;
        case 0: object.action_values[0] = 0; break;
        }
        object.collision_limit = 1;
        float args[] = {0, 0, 2};
        object.SpawnChild(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 2) {
        object.SetTrail(992, 40, 20, 1, kBlendAdd);
    }
    if (object.sequence == 4) {
        object.rotation.z = object.parameters[0];
        object.action_values[0] = 0.2f;
    }
}

__forceinline void StartColumn(Object& object) {
    float args[4];
    args[0] = object.parameters[0];
    args[1] = 0;
    args[2] = 10;
    object.SpawnChild(920, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[1] = 5;
    args[2] = 9;
    args[3] = 0.2f;
    object.SpawnChild(920, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[1] = 15;
    args[3] = 0.4f;
    object.SpawnChild(920, object.position.x, object.position.y, object.direction, 1, args, 4);
}

} // namespace

void SanaeObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        StartLayers(*this, 800);
        break;
    case 802:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = 6;
            speed.y = 12.5f;
        }
        if (sequence == 2) {
            StartComet(*this);
        }
        if (sequence == 3) {
            StartComet(*this);
        }
        break;
    case 803:
        collision_limit = 10;
        center.x = -40;
        break;
    case 804:
        collision_limit = 1;
        break;
    case 805:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            SpawnPair(*this, 805, 0);
            rotation.y = 60;
        }
        if (sequence == 1) {
            rotation.z = parameters[1];
            channels.green = channels.blue = 0;
            rotation.y = 60;
        }
        if (sequence == 2) {
            rotation.y = 60;
            channels.green = channels.blue = 0;
        }
        if (sequence == 3) {
            rotation.z = parameters[1];
            channels.green = channels.blue = 0;
            rotation.y = 60;
            scale.y = scale.x = parameters[3];
        }
        if (sequence == 4) {
            rotation.y = 60;
            rotation.z = parameters[1];
            parameters[1] = 0;
            collision_limit = 4;
            SpawnPair(*this, 805, rotation.z);
        }
        if (sequence == 5) {
            collision_limit = 1;
            SpawnPair(*this, 805, 0);
            rotation.y = 60;
        }
        if (sequence == 6) {
            StartOrbit(*this);
        }
        break;
    case 806:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 6) {
            SpawnPair(*this, 806, 0);
        }
        if (sequence == 1 || sequence == 5) {
            rotation.z = parameters[1];
            channels.green = channels.red = 0;
        }
        if (sequence == 2) {
            channels.green = channels.red = 0;
        }
        if (sequence == 3) {
            rotation.z = parameters[1];
            channels.green = channels.red = 0;
            scale.y = scale.x = parameters[3];
        }
        if (sequence == 4) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            float args[] = {0, rotation.z, 5};
            SpawnChild(806, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 807:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            for (float i = 0; i < 8; ++i) {
                float args[] = {i * 45, 100, 1};
                SpawnChild(807, position.x, position.y, direction,
                           1 - 2 * (Cos(-args[0]) >= 0), args, 3);
            }
        }
        if (sequence == 1) {
            channels.alpha = 0;
            rotation.z = 90;
        }
        if (sequence == 3) {
            StartPillar(*this);
        }
        break;
    case 808:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartSplash(*this);
        }
        if (sequence == 3) {
            rotation.x = 75;
            collision_limit = 5;
            rotation.y = static_cast<float>(direction * -20);
        }
        if (sequence == 5 || sequence == 6) {
            ObjectSetup::StartMotion(*this);
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        }
        if (sequence == 7) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 809:
        scale.x = parameters[1];
        scale.y = parameters[1];
        channels.alpha = 128;
        ObjectSetup::SelectSequence(*this);
        rotation.z = parameters[0];
        break;
    case 810:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.x = scale.y = 0.1f;
            action_values[1] = fighter->skill_levels[0] * 0.1f + 1;
            action_values[0] = action_values[1] * 0.07f;
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            action_values[0] = RandomRange(9) - 4.0f;
        }
        if (sequence == 3) {
            scale.x = scale.y = 0.1f;
            action_values[1] = fighter->skill_levels[0] * 0.1f + 0.7f;
            action_values[0] = action_values[1] * 0.07f;
        }
        if (sequence == 4) {
            scale.x = scale.y = 0.1f;
            action_values[1] = fighter->skill_levels[0] * 0.1f + 1;
            action_values[0] = action_values[1] * 0.035f;
        }
        break;
    case 811:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            position.y = GroundHeight();
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 1) {
            StartShard(*this);
        }
        break;
    case 812:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = RandomRange(60) * 0.1f - 3;
            channels.alpha = 0;
            scale.x = ObjectSetup::RandomStep(25, 0.01f) + 0.5f;
            if (fighter->skill_levels[8] >= 2) {
                scale.x *= 1.5f;
            }
            if (fighter->skill_levels[8] >= 4) {
                scale.x *= 1.5f;
            }
            scale.y = scale.x;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 3) {
            channels.alpha = 0;
            if (linked_parent) {
                scale.y = scale.x = linked_parent->scale.x;
                rotation.x = RandomRange(80) - 40.0f;
                rotation.y = RandomRange(80) - 40.0f;
            }
        }
        break;
    case 815:
        skill_index = 1;
        StartFrog(*this, true);
        break;
    case 816:
        skill_index = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            collision_limit = 1;
            float args[] = {0, 0, 2};
            SpawnChild(816, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            action_data[4] = 255;
            SetTrail(992, 40, 20, 1, kBlendAdd);
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
            action_values[0] = 0.2f;
        }
        break;
    case 817:
        skill_index = 9;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            ReadSpeed(*this);
        }
        if (sequence == 2 || sequence == 7) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.75f;
        }
        if (sequence == 3) {
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 4) {
            StartShard(*this);
        }
        if (sequence == 5 || sequence == 6) {
            StartDust(*this);
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 820:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4) {
            AttachCollision(fighter);
            collision_limit = 1;
            StartPillar(*this);
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = 0.05f;
            float args[] = {0, 0, 1};
            SpawnChild(821, position.x, position.y, direction, 1, args, 3);
            scale.x = 2;
        }
        if (sequence == 1) {
            scale.y = 0.05f;
            scale.x = 16;
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            speed.x = 25;
        }
        if (sequence == 3) {
            StartPillar(*this);
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartPillar(*this);
        }
        if (sequence == 4) {
            StartFall(*this);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(11) - 5.0f;
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
        }
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            center.x = 0;
            center.y = 100;
            scale.x = 0.05f;
            scale.y = 3;
        }
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            channels.alpha = 0;
            action_values[0] = 0.7f;
        }
        if (sequence == 6) {
            StartShard(*this);
        }
        if (sequence == 7) {
            collision_limit = 1;
        }
        if (sequence == 8) {
            collision_limit = 1;
            ReadSpeed(*this);
        }
        break;
    case 826:
        skill_index = 7;
        collision_limit = 99;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            center.x = 0;
            center.y = 100;
            channels.alpha = 0;
            scale.x = 0.05f;
            scale.y = 3;
        }
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.y = 15;
            channels.alpha = 0;
            center.x = 0;
            center.y = 100;
            scale.x = 0.05f;
            scale.y = 3;
            SetGroundMask(*this);
        }
        if (sequence == 6) {
            rotation.x = 80;
            rotation.z = parameters[0];
            channels.alpha = 0;
        }
        if (sequence == 7) {
            StartLeaf(*this);
        }
        if (sequence == 8 || sequence == 9) {
            StartLeaf(*this);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 11) {
            if (Sin(-parameters[0]) > 0) {
                layer = -1;
            } else {
                layer = 1;
            }
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
            SetGroundMask(*this);
        }
        break;
    case 848:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            rotation.z = parameters[0];
            if (RandomRange(100) <= 49) {
                action_values[1] = 1;
            } else {
                action_values[1] = -1;
            }
        }
        break;
    case 849:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.y = scale.x = 2;
        }
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            skill_index = 5;
            collision_limit = 5;
        }
        break;
    case 850:
        StartLayers(*this, 850);
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = RandomRange(60) * 0.1f - 3;
            channels.alpha = 0;
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
            float args[] = {parameters[0], 0.35f, 3};
            SpawnChild(851, position.x, position.y, direction, -1, args, 3);
            collision_limit = 1;
        }
        StartWind(*this, false);
        break;
    case 852:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = RandomRange(60) * 0.1f - 3;
            rotation.z = static_cast<float>(RandomRange(360));
            float args[] = {parameters[0] + 162, 0, 2};
            SpawnChild(852, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            scale.y = 0.1f;
            SetRect(0, 0, Sin(72) * fighter->action_values[0] * 2, 128);
        }
        if (sequence == 3) {
            ignore_time_stop = 1;
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
        }
        if (sequence == 4) {
            ignore_time_stop = 1;
            scale.y = scale.x = 2;
            for (int i = 0; i < 5; ++i) {
                float args[] = {static_cast<float>(RandomRange(360)), RandomRange(10) + 10.0f, 3};
                Spawn(852, position.x, position.y, direction, 1, args, 3);
            }
        }
        break;
    case 853:
        StartFrog(*this, false);
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            position.y = GroundHeight();
            const float size = parameters[1];
            scale.y = scale.x = size;
            if (scale.x >= 0.5f) {
                SpawnDebris(*this, 854, 4, 60, 60, 10, 10);
            }
        }
        if (sequence == 1) {
            StartDebris(*this);
        }
        if (sequence == 2) {
            action_data[1] = 0;
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachCollision(linked_parent);
            scale.y = scale.x = 2;
            collision_limit = 1;
            SpawnDebris(*this, 855, 4, 60, 60, 10, 10);
        }
        if (sequence == 1) {
            collision_limit = 1;
            StartDebris(*this);
        }
        if (sequence == 2) {
            collision_limit = 1;
            action_data[1] = 0;
            for (float i = 0; i < 7; ++i) {
                float args[] = {i * 45 + parameters[0] + 45, 40, 0};
                SpawnChild(855, position.x, position.y, direction,
                           1 - 2 * (Sin(-args[0]) > 0), args, 3);
            }
        }
        if (sequence == 4) {
            SpawnDebris(*this, 855, 8, 40, 70, 15, 15);
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            scale.y = scale.x = 0;
            rotation.z = static_cast<float>(RandomRange(360));
            float args[] = {parameters[0], 0.35f, 3};
            Spawn(856, position.x, position.y, direction, -1, args, 3);
        }
        StartWind(*this, true);
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = -90;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 1) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
        }
        if (sequence == 2) {
            scale.y = scale.x = 0.75f;
            channels.alpha = 0;
            float args[] = {0, 0, 4};
            SpawnChild(857, position.x, position.y, direction, 1, args, 3);
            args[2] = 5;
            SpawnChild(857, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 4) {
            scale.y = scale.x = 0.75f;
        }
        if (sequence == 5) {
            scale.y = scale.x = 0.75f;
        }
        if (sequence == 6) {
            rotation.z = parameters[0];
            channels.alpha = 0;
            scale.y = scale.x = RandomRange(4) * 0.1f + 0.8f;
        }
        if (sequence == 7) {
            rotation.z = parameters[0];
            channels.alpha = 0;
            scale.y = scale.x = RandomRange(4) * 0.1f + 0.8f;
        }
        break;
    case 860:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            float args[] = {parameters[0], 0, 2, parameters[3]};
            SpawnChild(860, position.x, position.y, direction, 1, args, 4);
        }
        if (sequence == 1) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            SetRect(0, 0, 0, 32);
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
            scale.y = 0.1f;
            SetRect(0, 0, 1380, 128);
            float args[] = {parameters[0], 0, 4, parameters[3]};
            SpawnChild(860, position.x, position.y, direction, 1, args, 4);
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
            scale.y = 0.1f;
            SetRect(0, 0, 1380, 128);
        }
        break;
    case 900:
        StartStory(*this);
        break;
    case 901:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 8) {
            rotation.z = parameters[0];
            collision_limit = 1;
        }
        if (sequence >= 11 && sequence <= 14) {
            rotation.z = static_cast<float>(RandomRange(360));
            collision_limit = 1;
        }
        if (sequence >= 15 && sequence <= 18) {
            rotation.z = parameters[0];
        }
        if (sequence == 19) {
            scale.x = 2;
            collision_limit = 0;
            rotation.z = parameters[0];
            scale.y = 0.1f;
        }
        break;
    case 902:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            StartDust(*this);
        }
        break;
    case 910:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 2) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.75f;
        }
        if (sequence == 3) {
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 4) {
            StartShard(*this);
        }
        if (sequence == 7) {
            collision_limit = 1;
        }
        break;
    case 912:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        SetFrame(static_cast<short>(parameters[3]));
        action_data[0] = 0;
        break;
    case 913:
        scale.y = scale.x = 1;
        channels.blue = channels.green = channels.red = channels.alpha = 255;
        collision_limit = 1;
        collision = kNoContact;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        SetFrame(static_cast<short>(parameters[3]));
        if (sequence <= 3) {
            scale.y = scale.x = 0.5f;
            action_values[0] = RandomRange(1) * 16.0f - 8;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 920:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 3 || sequence == 5) {
            scale.x = 10;
        }
        if (sequence == 2) {
            scale.x = 10;
        }
        if (sequence == 4) {
            scale.x = 6;
        }
        if (sequence == 6) {
            scale.x = 4;
        }
        if (sequence == 10) {
            scale.x = 10;
            scale.y = 0;
        }
        if (sequence == 11) {
            StartColumn(*this);
        }
        if (sequence == 12) {
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.5f;
        }
        break;
    case 921:
        rotation.z = static_cast<float>(RandomRange(360));
        ObjectSetup::SelectSequence(*this);
        collision_limit = 1;
        ObjectSetup::StartMotion(*this);
        scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        break;
    case 950:
        position.x = 320;
        position.y = 240;
        screen_space = true;
        ignore_time_stop = 1;
        scale.x = 2;
        rotation.z = -fighter->wind_angle;
        action_values[0] = 0;
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartAtFrame(*this, true);
        }
        if (sequence == 1) {
            StartAtFrame(*this, false);
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 981:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            channels.alpha = 0;
        }
        break;
    case 990:
        ObjectSetup::SelectSequence(*this);
        break;
    case 996:
        screen_space = true;
        ObjectSetup::SelectSequence(*this);
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        ObjectSetup::SelectSequence(*this);
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 4) {
            ReadSpeed(*this);
        }
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
