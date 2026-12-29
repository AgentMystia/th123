#include "fighters/tenshi.h"
#include "fighters/object_setup.h"
#include "battle/weather.h"
#include "core/math.h"

namespace {

typedef TenshiObject Object;

__forceinline void RandomizeTurn(Object& object) {
    if (RandomRange(100) <= 49) {
        object.action_values[1] = 1;
    } else {
        object.action_values[1] = -1;
    }
}

__forceinline void RandomizeSprite(Object& object) {
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
    object.rotation.z = static_cast<float>(RandomRange(360));
    RandomizeTurn(object);
}

__forceinline void RandomizeSpin(Object& object) {
    object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

__forceinline void CreatePair(Object& object, short action) {
    float args[3] = {0, 0, 2};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void CreateImpact(Object& object, short action) {
    object.collision_limit = 6;
    if (object.parameters[3] != 0) {
        object.collision_limit = 8;
    }
    CreatePair(object, action);
}

__forceinline void PlaceMask(Object& object) {
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.GroundHeight();
    object.mask->direction = object.direction;
}

__forceinline void GroundMask(Object& object, float size) {
    object.SetMask(990);
    object.mask->scale.x = size;
    object.mask->scale.y = size;
    PlaceMask(object);
}

__forceinline void StartShard(Object& object) {
    object.scale.y = object.scale.x = ObjectSetup::RandomStep(20, 0.01f) + 0.75f;
    ObjectSetup::StartMotion(object);
    object.action_values[1] = RandomRange(20) - 10.0f;
}

__forceinline void SetupShards(Object& object) {
    if (object.sequence == 2 || object.sequence == 3 || object.sequence == 4) {
        StartShard(object);
    }
    if (object.sequence == 5) {
        RandomizeTurn(object);
    }
    if (object.sequence == 6) {
        object.collision_limit = 1;
    }
}

__forceinline void FollowParent(Object& object) {
    object.rotation.z = object.parameters[0];
    object.scale.y = 0;
    if (object.linked_parent) {
        object.collision_limit = 1;
        object.action_values[0] = object.position.x - object.linked_parent->position.x;
        object.action_values[1] = object.position.y - object.linked_parent->position.y;
    }
}

__forceinline void RememberOffset(Object& object) {
    object.action_values[0] = object.position.x - object.fighter->position.x;
    object.action_values[1] = object.position.y - object.fighter->position.y;
    object.action_data[4] = RandomRange(100) <= 50 ? 1 : 0;
}

__forceinline void StartStreak(Object& object) {
    ObjectSetup::StartMotion(object);
    object.rotation.z = object.parameters[0];
    object.collision_limit = 1;
    object.scale.y = 0.1f;
}

__forceinline void StartColumn(Object& object) {
    if (g_VisibleWeather == 19) {
        object.channels.green = 128;
        object.channels.red = 128;
    }
    object.SetMask(989);
    object.mask->scale.x = 1.05f;
    object.mask->scale.y = 1;
    object.mask->position.x = object.position.x;
}

__forceinline void SetupGroundEffect(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.action_data[0] = static_cast<short>(object.parameters[0]);
        object.action_values[0] = 200;
        object.collision_limit = 1;
        GroundMask(object, 4);
    }
    if (object.sequence == 1) {
        object.scale.x = 1.5f;
        object.scale.y = 1.5f;
        object.action_data[0] = static_cast<short>(object.parameters[0]);
        object.collision_limit = 1;
        object.SetVelocity(-90, object.parameters[1]);
        object.SetMask(990);
        PlaceMask(object);
    }
    if (object.sequence == 4) {
        StartStreak(object);
    }
    if (object.sequence == 6) {
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
    }
    if (object.sequence == 8) {
        RememberOffset(object);
    }
    if (object.sequence == 9) {
        ObjectSetup::StartMotion(object);
        float args[3] = {0, 0, 10};
        object.SpawnChild(920, object.position.x, object.GroundHeight(), object.direction,
                          -1, args, 3);
        GroundMask(object, 4);
    }
    if (object.sequence == 10) {
        object.channels.alpha = 0;
    }
}

__forceinline void SetupRadialEffect(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 1) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.ignore_time_stop = 1;
        object.channels.alpha = 0;
        RandomizeTurn(object);
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        object.position.x = object.fighter->position.x +
            Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
        object.position.y = object.fighter->position.y +
            Sin(-object.parameters[0]) * object.parameters[1];
    }
    if (object.sequence == 2) {
        ObjectSetup::StartMotion(object);
        object.rotation.z = object.parameters[0];
        object.scale.y = 0.1f;
        float args[3] = {0, 0, 5};
        object.collision_limit = 1;
        object.Spawn(940, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 4) {
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
    }
    if (object.sequence == 7) {
        object.scale.x = 40;
        object.rotation.z = object.parameters[0];
        object.scale.y = 0;
        object.action_values[0] = 1;
        float args[3] = {object.parameters[0], 0, 6};
        object.SpawnChild(940, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 8) {
        RandomizeSprite(object);
    }
    if (object.sequence == 9) {
        object.rotation.z = object.parameters[0];
        object.collision_limit = 1;
        float args[3] = {object.parameters[0], 0, 11};
        object.SpawnChild(940, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 12) {
        object.rotation.z = object.parameters[0];
    }
    if (object.sequence == 13) {
        object.fighter->PlayCharacterSound(56);
        object.sequence_time = 0;
        float args[3] = {object.parameters[0], 180, 9};
        object.SpawnChild(940,
            object.position.x + Cos(-object.parameters[0]) * 100 * object.direction,
            object.position.y + Sin(-object.parameters[0]) * 100, object.direction, 1, args, 3);
    }
}

} // namespace

void TenshiObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            CreatePair(*this, 800);
        }
        if (sequence == 3) {
            rotation.y = 60;
        }
        if (sequence == 4) {
            CreateImpact(*this, 800);
        }
        if (sequence == 6) {
            collision_limit = 1;
            CreatePair(*this, 800);
        }
        if (sequence == 7 || sequence == 8) {
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 801:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartStreak(*this);
        }
        if (sequence == 3) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        if (sequence == 4) {
            RememberOffset(*this);
        }
        break;
    case 810:
        skill_index = 0;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            scale.y = scale.x = ObjectSetup::RandomStep(50, 0.01f) + 0.5f;
            GroundMask(*this, 10);
            ObjectSetup::StartMotion(*this);
        }
        SetupShards(*this);
        break;
    case 811:
        skill_index = 4;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        SetupShards(*this);
        break;
    case 812:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
            if (fighter->skill_levels[8] >= 2) {
                collision_limit = 4;
            }
            if (fighter->skill_levels[8] >= 4) {
                collision_limit = 5;
            }
        }
        if (sequence == 1) {
            RandomizeSpin(*this);
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
        }
        break;
    case 815:
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 8) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            hp = static_cast<short>((fighter->skill_levels[1] + 1) * 400);
            GroundMask(*this, 10);
        }
        if (sequence == 2 || sequence == 3 || sequence == 1) {
            rotation.z = parameters[0];
            StartShard(*this);
        }
        if (sequence == 4) {
            RandomizeTurn(*this);
        }
        break;
    case 816:
        skill_index = 5;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            action_values[0] = 0.25f;
            collision_limit = 1;
            action_values[1] = 100;
        }
        if (sequence == 3 || sequence == 4) {
            StartShard(*this);
        }
        break;
    case 817:
        rotation.z = parameters[0];
        skill_index = 9;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = 90;
            collision_limit = 0;
            CreatePair(*this, 817);
            GroundMask(*this, 10);
        }
        if (sequence == 3) {
            rotation.x = 60;
        }
        if (sequence == 4) {
            CreateImpact(*this, 817);
        }
        if (sequence == 6) {
            channels.alpha = 0;
        }
        if (sequence == 7 || sequence == 8) {
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 10) {
            RandomizeSpin(*this);
        }
        if (sequence == 11 || sequence == 12) {
            collision_limit = 1;
        }
        break;
    case 820:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[3] = 1;
            scale.x = 32;
            float args[3] = {0, 0, 0};
            SpawnChild(820, position.x, position.y, direction, layer, args, 3);
            FollowParent(*this);
        }
        if (sequence == 2) {
            scale.y = 0;
            rotation.z = parameters[0];
            if (linked_parent) {
                collision_limit = 1;
                action_values[0] = position.x - linked_parent->position.x;
                action_values[1] = position.y - linked_parent->position.y;
            }
        }
        if (sequence == 3) {
            action_values[0] = position.x - fighter->position.x;
            action_values[1] = position.y - fighter->position.y;
            action_values[2] = 5;
        }
        if (sequence == 5) {
            scale.x = 32;
            action_values[3] = 2;
            float args[3] = {0, 0, 4};
            SpawnChild(820, position.x, position.y, direction, layer, args, 3);
            FollowParent(*this);
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1 || sequence == 9) {
            action_values[1] = 15;
            collision_limit = 1;
            channels.alpha = 0;
            action_values[0] = parameters[3];
        }
        if (sequence == 4 || sequence == 5 || sequence == 6) {
            StartShard(*this);
        }
        if (sequence == 7 || sequence == 12) {
            collision_limit = 1;
        }
        if (sequence == 8) {
            rotation.z = parameters[0];
        }
        break;
    case 822:
        // The original script assigns a limit separately for each active sequence.
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            collision_limit = 1;
        }
        if (sequence == 4) {
            collision_limit = 1;
        }
        if (sequence == 5) {
            collision_limit = 1;
        }
        if (sequence == 9) {
            collision_limit = 1;
        }
        if (sequence == 10) {
            collision_limit = 1;
        }
        if (sequence == 11) {
            collision_limit = 1;
        }
        if (sequence == 12 || sequence == 13) {
            collision_limit = 3;
        }
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            RandomizeSpin(*this);
        }
        break;
    case 848:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = parameters[0];
        }
        if (sequence == 1) {
            RandomizeTurn(*this);
        }
        if (sequence == 2) {
            scale.x = 0;
            scale.y = 0;
            action_values[0] = 1;
        }
        if (sequence == 3) {
            RandomizeTurn(*this);
        }
        break;
    case 850:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            scale.y = scale.x = ObjectSetup::RandomStep(25, 0.01f) + 1;
            GroundMask(*this, 10);
            ObjectSetup::StartMotion(*this);
        }
        SetupShards(*this);
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = parameters[1] + 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(15) * 0.1f + 0.5f;
        }
        break;
    case 852:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            RandomizeTurn(*this);
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(10) - 5.0f;
        }
        break;
    case 853:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2 || sequence == 3 || sequence == 4) {
            StartShard(*this);
        }
        if (sequence == 5) {
            RandomizeTurn(*this);
        }
        if (sequence == 6 || sequence == 7) {
            collision_limit = 1;
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 5;
            rotation.z = parameters[0];
        }
        if (sequence == 1) {
            action_values[0] = 0.4f;
        }
        if (sequence == 2) {
            action_values[0] = ObjectSetup::RandomStep(40, 0.01f) + 0.2f;
        }
        if (sequence == 3) {
            ignore_time_stop = 1;
            channels.alpha = 0;
            RandomizeTurn(*this);
            position.x = fighter->position.x + Cos(-parameters[0]) * parameters[1] * direction;
            position.y = fighter->position.y + 100 + Sin(-parameters[0]) * parameters[1];
        }
        if (sequence == 4) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 5) {
            RandomizeTurn(*this);
        }
        if (sequence == 6) {
            collision_limit = 10;
            rotation.z = parameters[0];
        }
        if (sequence == 7) {
            scale.y = 40;
            rotation.z = parameters[0];
        }
        if (sequence == 8) {
            RandomizeTurn(*this);
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 2 || sequence == 3 || sequence == 4) {
            StartShard(*this);
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = parameters[0];
            StartShard(*this);
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            RandomizeSprite(*this);
        }
        if (sequence == 3) {
            rotation.z = parameters[0];
            collision_limit = 1;
            scale.y = 2;
            float args[3] = {parameters[0], 0, 5};
            SpawnChild(857, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 6) {
            rotation.z = parameters[0];
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        if (sequence == 1) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 899:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            scale.x = 0;
            scale.y = 3;
        }
        if (sequence == 1) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 920:
        SetupGroundEffect(*this);
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
        }
        if (sequence == 2) {
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 0.5f;
        }
        break;
    case 940:
        SetupRadialEffect(*this);
        break;
    case 960:
    case 961:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 7) {
            StartColumn(*this);
            mask->position.y = 0;
            mask->direction = direction;
        }
        break;
    case 962:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 7) {
            StartColumn(*this);
            mask->position.y = -fighter->unknown_914;
            mask->direction = direction;
            float args[3];
            args[1] = 20;
            args[2] = 4;
            for (float i = 0; i < 8; ++i) {
                args[0] = i * 45 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    Spawn(815, position.x, GroundHeight(), direction, 1, args, 3);
                } else {
                    Spawn(815, position.x, GroundHeight(), direction, -1, args, 3);
                }
            }
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 997:
        speed.x = 5;
        speed.y = 20;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            RandomizeSprite(*this);
        }
        if (sequence == 4) {
            rotation.z = -90;
        }
        break;
    default:
        InitializeCommonAction();
    }
}
