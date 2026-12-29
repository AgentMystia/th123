#include "fighters/yukari.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef YukariObject Object;

__forceinline void SelectNonzero(Object& object) {
    if (object.parameters[2] != 0) {
        ObjectSetup::SelectSequence(object);
    }
}

__forceinline void MaskPosition(Object& object) {
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y;
}

__forceinline void SetFighterMask(Object& object, float width, bool use_fighter) {
    object.fighter->mask->position.x = object.position.x;
    object.fighter->mask->position.y = object.position.y;
    object.fighter->mask->scale.x = width;
    object.fighter->mask->scale.y = 2;
    object.fighter->mask->direction = use_fighter ? object.fighter->direction : object.direction;
}

__forceinline void StartGap(Object& object, short action) {
    object.action_values[0] = 1;
    object.scale.y = object.scale.x = 0;
    float args[3] = {0, 0, 5};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartGate(Object& object, short action) {
    object.rotation.z = object.parameters[0];
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        StartGap(object, action);
    }
    if (object.sequence == 1) {
        object.action_values[0] = 18;
    }
    if (object.sequence == 2) {
        object.collision_limit = 1;
        object.scale.y = 4;
    }
    if (object.sequence == 4) {
        StartGap(object, action);
    }
}

__forceinline void EdgePair(Object& object, float sequence, double spacing) {
    float args[3] = {0, 1, sequence};
    object.SpawnChild(817, (object.direction == -1) * 1280.0, object.position.y + spacing,
                      object.direction, 1, args, 3);
    object.SpawnChild(817, (object.direction == -1) * 1280.0, object.position.y - spacing,
                      object.direction, 1, args, 3);
}

__forceinline void StartEdge(Object& object, float sequence, double near_gap, double far_gap) {
    if (object.parameters[1] == 0 && object.fighter->skill_levels[9] >= 3) {
        EdgePair(object, sequence, near_gap);
    }
    if (object.parameters[1] == 0 && object.fighter->skill_levels[9] >= 4) {
        EdgePair(object, sequence, far_gap);
    }
}

__forceinline void StartSpark(Object& object) {
    if (object.sequence == 5) {
        object.rotation.z = object.parameters[0];
        object.collision_limit = 1;
    }
    if (object.sequence == 6 || object.sequence == 7) {
        object.scale.y = object.scale.x = RandomRange(75) * 0.01f + 0.25f;
    }
}

__forceinline void Fade(Object& object) {
    object.channels.alpha = 0;
    if (object.parameters[3] != 0) {
        object.channels.blue = 0;
        object.channels.green = 0;
    }
}

__forceinline void StartRing(Object& object) {
    object.rotation.x = 85;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(20) - 10.0f;
}

__forceinline void FloorMask(Object& object) {
    object.SetMask(992);
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.fighter->position.y;
    object.mask->scale.x = 10;
    object.mask->scale.y = 2;
    object.mask->direction = object.direction;
}

__forceinline void StartPortal(Object& object, short action) {
    FloorMask(object);
    float args[3] = {0, 0, 0};
    object.SpawnChild(action, object.position.x, object.position.y + 130, object.direction, 1,
                      args, 3);
}

__forceinline void StartPortalEffect(Object& object) {
    if (object.sequence == 4) {
        StartRing(object);
    }
    if (object.sequence == 5) {
        object.SetMask(992);
        MaskPosition(object);
        object.mask->scale.y = object.mask->scale.x = 2;
        object.mask->direction = object.direction;
    }
}

__forceinline void StartPortalPair(Object& object, short action, float vx, float vy) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        FloorMask(object);
    }
    StartPortalEffect(object);
    if (object.sequence == 9) {
        object.center.x = 0;
        object.center.y = 135;
        object.collision_limit = 1;
        object.speed.x = vx;
        object.speed.y = vy;
        object.action_values[0] = -230;
        StartPortal(object, action);
    }
    if (object.sequence == 10) {
        object.center.x = 0;
        object.center.y = 135;
        object.collision_limit = 1;
        object.action_values[0] = -250;
        StartPortal(object, action);
    }
}

__forceinline void StartTilt(Object& object) {
    object.rotation.z = object.parameters[0];
    object.rotation.x = static_cast<float>(object.direction * -30);
    object.rotation.y = 60;
    SelectNonzero(object);
    if (object.sequence == 0) {
        object.scale.y = object.scale.x = 0.2f;
    }
    if (object.sequence == 2) {
        object.scale.y = object.scale.x = object.parameters[1];
    }
}

__forceinline void StartLayer(Object& object, bool freeze) {
    object.rotation.z = object.parameters[0];
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        if (freeze) {
            object.ignore_time_stop = 1;
        }
        object.scale.y = object.scale.x = 0;
        object.action_values[0] = RandomRange(75) * 0.01f + 0.75f;
        object.action_values[1] = 1;
        object.action_values[2] = 1;
    }
    if (object.sequence == 1) {
        ObjectSetup::StartMotion(object);
        object.collision_limit = 1;
        object.SetMask(993);
        MaskPosition(object);
        object.mask->direction = object.direction;
        object.scale.x = 1.5f;
        object.scale.y = RandomRange(5) * 0.1f + 0.5f;
    }
    if (object.sequence == 2) {
        object.action_values[0] = 0.4f;
    }
}

} // namespace

void YukariObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            SetMask(992);
            mask->position.x = position.x;
            mask->position.y = GroundHeight() - 3;
            mask->direction = direction;
        }
        if (sequence == 2) {
            SetMask(990);
            mask->position.x = position.x;
            mask->position.y = position.y - 10;
            mask->direction = direction;
        }
        if (sequence == 4) {
            scale.x = 0;
        }
        if (sequence == 5) {
            float args[3] = {0, 1, 4};
            Spawn(800, position.x, position.y, direction, -1, args, 3);
        }
        break;
    case 801:
        collision_limit = 1;
        rotation.z = parameters[0];
        action_values[0] = 255;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 4) {
            scale.y = scale.x = RandomBetween(5, 15) * 0.1f;
        }
        break;
    case 810:
        collision_limit = 1;
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            position.y = GroundHeight() + 650;
        }
        if (sequence == 1 || sequence == 2 || sequence == 3) {
            speed.y = -25;
            SetMask(990);
            MaskPosition(*this);
            mask->direction = direction;
        }
        if (sequence == 5) {
            collision_limit = static_cast<char>(parameters[0]);
        }
        break;
    case 811:
        collision_limit = 1;
        skill_index = 4;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            speed.y = -25;
            SetMask(993);
            mask->position.x = position.x - direction * (Cos(-parameters[0]) * 100.0 - 105.0);
            mask->position.y = position.y - Sin(-parameters[0]) * 100.0;
            mask->scale.y = mask->scale.x = 4;
            mask->direction = direction;
        }
        break;
    case 812:
        skill_index = 8;
        StartGate(*this, 812);
        break;
    case 815:
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        break;
    case 816:
        collision_limit = 0;
        collision = 0;
        skill_index = 5;
        // fall through
    case 848:
        ObjectSetup::SelectSequence(*this);
        break;
    case 817:
        skill_index = 9;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartEdge(*this, 0, 75, 125);
        }
        if (sequence == 1) {
            StartEdge(*this, 1, 50, 80);
        }
        if (sequence == 0 || sequence == 1) {
            collision_limit = 1;
            if (linked_parent) {
                AttachCollision(linked_parent);
            }
        }
        break;
    case 820:
        skill_index = 2;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3 || sequence == 9) {
            scale.x = 0;
        }
        if (sequence == 7) {
            rotation.z = parameters[0];
        }
        if (sequence == 8) {
            rotation.x = static_cast<float>(RandomRange(360));
            rotation.y = static_cast<float>(RandomRange(360));
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0;
        }
        if (sequence == 2) {
            collision_limit = 0;
        }
        if (sequence == 4) {
            rotation.z = parameters[0];
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 5) {
            rotation.z = parameters[0];
            scale.y = scale.x = RandomBetween(5, 15) * 0.1f;
        }
        if (sequence == 6) {
            action_values[0] = 0.25f;
            rotation.z = parameters[0];
            scale.y = scale.x = 0.5f;
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.x = 0;
        }
        if (sequence == 2) {
            Fade(*this);
            float args[4] = {parameters[0], 0, 3, parameters[3]};
            SpawnChild(822, position.x, position.y, direction, 1, args, 4);
        }
        if (sequence == 3) {
            Fade(*this);
        }
        StartSpark(*this);
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.x = 0;
            action_values[0] = 0.2f;
        }
        if (sequence == 1) {
            scale.x = 0;
            action_values[0] = 0.1f;
            fighter->SetMask(993);
            SetFighterMask(*this, 2, false);
        }
        if (sequence == 2) {
            fighter->SetMask(990);
            SetFighterMask(*this, 4, false);
        }
        break;
    case 826:
        StartPortalPair(*this, 826, 6, 30);
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        break;
    case 849:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = -6;
            speed.y = 4;
        }
        if (sequence == 1) {
            speed.x = 6;
        }
        break;
    case 850:
        StartTilt(*this);
        break;
    case 851:
        SelectNonzero(*this);
        if (sequence == 0) {
            action_values[0] = 1;
            scale.x = 0;
            scale.y = 3;
            ignore_time_stop = 1;
        }
        break;
    case 852:
        SelectNonzero(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        break;
    case 853:
        StartTilt(*this);
        if (sequence == 3) {
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 4) {
            rotation.x = 75;
            channels.alpha = 0;
            rotation.z = 0;
            rotation.y = 0;
        }
        break;
    case 854:
        SelectNonzero(*this);
        if (sequence == 0) {
            action_values[0] = 1;
            scale.x = 0;
            scale.y = 3;
            collision_limit = 1;
            ignore_time_stop = 1;
        }
        break;
    case 855:
        SelectNonzero(*this);
        if (sequence == 1) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 3) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 4) {
            scale.x = RandomRange(10) * 0.05f + 1;
            scale.y = RandomRange(10) * 0.1f + 1;
            rotation.z = parameters[0];
        }
        break;
    case 856:
        StartLayer(*this, true);
        break;
    case 857:
        StartGate(*this, 857);
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.x = 0;
            ignore_time_stop = 1;
            scale.y = action_values[0] = RandomRange(5) * 0.1f + 0.5f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 2) {
            ignore_time_stop = 1;
            channels.alpha = 0;
            float args[3] = {parameters[0], 0, 3};
            if (linked_parent) {
                scale.y = scale.x = linked_parent->action_values[0];
            }
            SpawnChild(858, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 3) {
            ignore_time_stop = 1;
            channels.alpha = 0;
            if (linked_parent) {
                scale.y = scale.x = linked_parent->scale.x;
            }
        }
        StartSpark(*this);
        break;
    case 865:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 0.3f;
        }
        if (sequence == 1) {
            shadow = true;
            SetMask(993);
            MaskPosition(*this);
            mask->scale.x = 20;
            mask->scale.y = 4;
            mask->direction = direction;
        }
        break;
    case 899:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            scale.x = 0;
            action_values[0] = 0.1f;
            fighter->SetMask(993);
            SetFighterMask(*this, 2, true);
        }
        StartPortalEffect(*this);
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            action_values[2] = 10;
            action_values[0] = position.x;
            action_values[1] = position.y;
        }
        if (sequence == 1) {
            action_values[2] = 12;
            collision_limit = 1;
            action_values[0] = position.x;
            action_values[1] = position.y;
        }
        break;
    case 910:
        StartPortalPair(*this, 910, 0, 20);
        if (sequence == 12) {
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            scale.y = scale.x = RandomRange(6) * 0.1f + 0.75f;
            for (int i = 0; i < 3; ++i) {
                float args[3] = {-10.0f - RandomRange(80), RandomRange(8) + 5.0f, 13};
                Spawn(910, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 13) {
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x = RandomRange(6) * 0.1f + 0.75f;
        }
        break;
    case 920:
        StartLayer(*this, false);
        break;
    case 930:
        StartGate(*this, 930);
        break;
    case 940:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            action_values[0] = 1;
            action_values[1] = 1;
            scale.x = 0;
            scale.y = 0.1f;
        }
        if (sequence == 3) {
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 981:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 6) {
            StartRing(*this);
        }
        break;
    case 998:
        rotation.x = static_cast<float>(direction * -30.0);
        rotation.y = 65;
        break;
    case 999:
        screen_space = false;
        center.x = 60;
        center.y = 135;
        break;
    default:
        InitializeCommonAction();
    }
}
