#include "fighters/reimu.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

#include <cassert>

namespace {

typedef ReimuObject Object;

__forceinline void SelectPositive(Object& object) {
    if (object.parameters[2] > 0) {
        ObjectSetup::SelectSequence(object);
    }
}

__forceinline void SelectNonzero(Object& object) {
    if (object.parameters[2] != 0) {
        ObjectSetup::SelectSequence(object);
    }
}

// Actions with a single parameter take the sequence from slot zero.
__forceinline void SelectFirst(Object& object) {
    if (object.parameters[0] != 0) {
        object.SetSequence(static_cast<short>(object.parameters[0]));
    }
}

__forceinline void StartHidden(Object& object) {
    object.scale.y = object.scale.x = 0;
    object.rotation.z = object.parameters[0];
    if (object.parameters[2] > 0) {
        ObjectSetup::SelectSequence(object);
        object.scale.y = object.scale.x = 1;
    }
}

__forceinline void AttachRing(Object& object) {
    float args[3] = {0, 0, 2};
    object.SpawnChild(817, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void AttachBand(Object& object, short action) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    float args[3] = {object.parameters[0] - 135, 0, 3};
    object.SpawnChild(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartBand(Object& object) {
    object.rotation.z = object.parameters[0];
    object.scale.y = 0.1f;
    if (object.linked_parent) {
        object.SetRect(0, 0, Sin(90) * object.linked_parent->action_values[0] * 2, 128);
    }
}

__forceinline void StartScatter(Object& object) {
    SelectNonzero(object);
    switch (object.sequence) {
    case 0:
    case 1:
    case 2:
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 1;
        object.collision_limit = 1;
        break;
    case 3:
    case 4:
    case 5:
        object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
        object.rotation.z = static_cast<float>(RandomRange(360));
        break;
    }
}

__forceinline void MovingSpark(Object& object) {
    if (object.sequence == 15 || object.sequence == 16 || object.sequence == 17) {
        object.collision_limit = 1;
        object.rotation.z = object.parameters[0];
        ObjectSetup::StartMotion(object);
        object.scale.y = object.scale.x = RandomRange(4) * 0.1f + 0.8f;
    }
}

__forceinline void SetLimit(Object& object) {
    switch (g_Difficulty) {
    case 3:
        object.collision_limit = 7;
        break;
    case 2:
        object.collision_limit = 6;
        break;
    case 1:
        object.collision_limit = 4;
        break;
    case 0:
        object.collision_limit = 3;
        break;
    }
}

__forceinline void RandomSprite(Object& object) {
    object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.75f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

} // namespace

void ReimuObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectPositive(*this);
        break;
    case 801:
        collision_limit = 3;
        if (parameters[3] != 0) {
            collision_limit = 6;
        }
        StartHidden(*this);
        break;
    case 804:
        collision_limit = 5;
        rotation.z = parameters[0];
        SelectPositive(*this);
        break;
    case 807:
        collision_limit = 1;
        speed.x = 20;
        scale.y = scale.x = 1.5f;
        rotation.z = 0;
        rotation.x = 75;
        SelectPositive(*this);
        break;
    case 808:
        collision_limit = 1;
        scale.y = scale.x = 2.5f;
        rotation.z = 0;
        rotation.x = 75;
        SelectPositive(*this);
        break;

    // Skills
    case 810:
        skill_index = 0;
        collision_limit = 2;
        StartHidden(*this);
        break;
    case 811:
        skill_index = 4;
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            collision_limit = 6;
            if (fighter->skill_levels[4] >= 3) {
                collision_limit = 7;
            }
            if (fighter->skill_levels[4] >= 4) {
                collision_limit = 8;
            }
            float args[3] = {rotation.z, 0, 1};
            SpawnChild(811, position.x, position.y, direction, 1, args, 3);
            action_values[0] = 1;
        }
        if (sequence == 4) {
            scale.x = RandomRange(20) * 0.01f + 1;
            scale.y = RandomRange(20) * 0.01f + 1;
        }
        break;
    case 812:
        skill_index = 8;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            scale.y = scale.x = 0;
        }
        if (sequence == 2) {
            action_values[0] = 13;
            collision_limit = 1;
        }
        break;
    case 815:
        skill_index = 1;
        rotation.z = -parameters[0];
        SelectNonzero(*this);
        if (sequence == 3) {
            collision_limit = 2;
            if (fighter->skill_levels[1] >= 1) {
                collision_limit = 3;
            }
            if (fighter->skill_levels[1] >= 4) {
                collision_limit = 4;
            }
        }
        break;
    case 816:
        skill_index = 5;
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            channels.alpha = 0;
            speed.x = -30;
        }
        if (sequence == 4) {
            channels.alpha = 0;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 8) {
            rotation.x = 80;
            channels.alpha = 0;
        }
        break;
    case 817:
        skill_index = 9;
        SelectPositive(*this);
        if (sequence == 0) {
            AttachRing(*this);
        }
        if (sequence == 3) {
            action_values[0] = 255;
        }
        if (sequence == 4) {
            collision = 0;
            action_values[0] = 1;
            collision_limit = 5;
        }
        if (sequence == 8) {
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.5f;
            action_values[0] = RandomRange(10) + 5.0f;
            action_values[1] = RandomRange(5) + 4.0f;
            if (RandomRange(100) <= 50) {
                action_values[1] = -action_values[1];
            }
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 9) {
            speed.x = parameters[1];
            AttachRing(*this);
        }
        break;
    case 820:
        rotation.z = parameters[0];
        SelectPositive(*this);
        break;
    case 821:
        collision_limit = 1;
        rotation.z = parameters[0];
        SelectPositive(*this);
        break;
    case 822:
        skill_index = 10;
        rotation.z = parameters[0];
        SelectPositive(*this);
        if (sequence == 0) {
            collision_limit = fighter->skill_levels[10] >= 4;
        }
        if (sequence == 1) {
            channels.alpha = 0;
        }
        if (sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
            action_values[0] = RandomRange(20) - 10.0f;
        }
        if (sequence == 5 || sequence == 6) {
            speed.y = ObjectSetup::RandomStep(40, 0.1f) + 2;
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.5f;
        }
        break;
    case 825:
        collision_limit = 1;
        rotation.z = -parameters[0];
        SelectNonzero(*this);
        break;
    case 826:
        collision_limit = 1;
        rotation.z = -parameters[0];
        SelectNonzero(*this);
        break;
    case 827:
        skill_index = 11;
        SelectNonzero(*this);
        if (sequence == 0 || sequence == 2) {
            scale.y = scale.x = parameters[1];
            collision_limit = 4;
        }
        break;
    case 848:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3 || sequence == 4) {
            rotation.x = static_cast<float>(direction * 35);
            rotation.y = 75;
        }
        break;

    // Spell cards
    case 850:
        action_data[0] = 1;
        collision_limit = 1;
        scale.y = scale.x = 0.1f;
        SelectNonzero(*this);
        break;
    case 851:
        collision_limit = 99;
        SelectFirst(*this);
        break;
    case 852:
        collision_limit = 5;
        scale.y = scale.x = 2;
        SelectNonzero(*this);
        break;
    case 853:
        action_data[0] = 1;
        action_data[1] = 1500;
        collision_limit = 1;
        scale.y = scale.x = 0.1f;
        SelectNonzero(*this);
        break;
    case 854:
        SelectFirst(*this);
        if (sequence == 0) {
            scale.y = scale.x = 0;
            collision_limit = 5;
            float args[] = {3};
            Spawn(854, position.x, position.y, direction, 1, args, 1);
        }
        break;
    case 855:
        scale.y = scale.x = 0;
        break;
    case 856:
        SelectFirst(*this);
        if (sequence == 0) {
            collision_limit = 99;
        }
        if (sequence == 2) {
            collision_limit = 1;
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachBand(*this, 857);
        }
        if (sequence == 3) {
            StartBand(*this);
        }
        break;
    case 858:
        collision_limit = 2;
        rotation.z = parameters[1];
        SelectNonzero(*this);
        if (sequence == 0) {
            SetTrail(992, 60, 20, 1, kBlendAdd);
        }
        break;
    case 859:
        collision_limit = 99;
        scale.y = scale.x = 1.5f;
        break;
    case 866:
        ignore_time_stop = 1;
        SelectNonzero(*this);
        switch (sequence) {
        case 2:
            rotation.z = static_cast<float>(RandomRange(360));
            break;
        }
        break;
    case 869:
        SelectNonzero(*this);
        ignore_time_stop = 1;
        switch (sequence) {
        case 0:
            action_values[0] = 0.2f;
            action_values[1] = 360;
            action_values[2] = 10;
            break;
        case 2:
            rotation.z = static_cast<float>(RandomRange(360));
            break;
        case 3:
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            break;
        case 5:
            action_values[0] = 10.0f - RandomRange(20);
            scale.y = RandomRange(10) * 0.1f + 0.5f;
            scale.y = RandomRange(10) * 0.1f + 0.5f;
            break;
        }
        break;
    case 890:
        SelectNonzero(*this);
        break;
    case 891:
        parameters[1] = (RandomU32() % 20) + 40.0f;
        SelectNonzero(*this);
        break;

    // Story patterns
    case 900:
        SelectNonzero(*this);
        switch (sequence) {
        case 0: {
            rotation.z = parameters[0];
            action_values[0] = RandomRange(225) * 0.01f + 0.75f;
            float args[3] = {0, 0, 1};
            SpawnChild(900, position.x, position.y, direction, -1, args, 3);
            break;
        }
        case 2:
        case 5:
        case 6:
            rotation.z = parameters[0];
            collision_limit = 8;
            switch (g_Difficulty) {
            case 3:
                action_data[0] = 360;
                break;
            case 2:
                action_data[0] = 300;
                break;
            case 1:
                action_data[0] = 240;
                break;
            case 0:
                action_data[0] = 180;
                break;
            }
            break;
        case 3:
            rotation.z = parameters[0];
            break;
        }
        break;
    case 901: {
        collision_limit = 1;
        scale.y = scale.x = 2.5f;
        // Story action 711 and its children use the four selector levels.
        // Playback must supply the same range. There is no fallback step.
        assert(g_Difficulty >= 0 && g_Difficulty <= 3);
        float step;
        switch (g_Difficulty) {
        case 3:
            step = 5;
            break;
        case 2:
            step = 3.5f;
            break;
        case 1:
            step = 2;
            break;
        case 0:
            step = 1;
            break;
        }
        TurnTowardOpponent(0, step, 100);
        rotation.z = 0;
        SelectPositive(*this);
        break;
    }
    case 902:
        SelectNonzero(*this);
        switch (sequence) {
        case 0:
        case 1:
            action_values[0] = 1;
            break;
        case 2: {
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            float args[3] = {0, 0, 3};
            Spawn(902, position.x, position.y, direction, 1, args, 3);
            break;
        }
        }
        break;
    case 903:
        StartScatter(*this);
        break;
    case 904:
        StartScatter(*this);
        break;
    // Each sequence has its own switch entry. Keep even the identical
    // rotation cases separate so VC8 shares the original jump targets.
    case 905:
        SelectNonzero(*this);
        switch (sequence) {
        case 0:
            action_values[0] = 1;
            break;
        case 2:
            rotation.z = parameters[0];
            break;
        case 3:
            rotation.z = parameters[0];
            break;
        case 4:
            rotation.z = parameters[0];
            parameters[0] = -Atan2(opponent->position.y + 100 - position.y,
                                   (opponent->position.x - position.x) * direction);
            collision_limit = 1;
            break;
        case 5:
            rotation.z = parameters[0];
            break;
        }
        break;
    case 906:
        SelectNonzero(*this);
        switch (sequence) {
        case 0:
            action_values[0] = 1;
            break;
        case 2:
            rotation.z = parameters[0];
            break;
        case 3:
            rotation.z = parameters[0];
            break;
        case 4:
            channels.alpha = 0;
            rotation.z = parameters[0];
            break;
        case 5:
            rotation.z = parameters[0];
            break;
        }
        break;
    case 907:
        SelectNonzero(*this);
        switch (sequence) {
        case 0:
            action_values[0] = 1;
            break;
        case 2:
            rotation.z = parameters[0];
            break;
        case 3:
            rotation.z = parameters[0];
            break;
        case 4:
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            collision_limit = 1;
            break;
        }
        break;
    case 908:
        SelectNonzero(*this);
        switch (sequence) {
        case 0:
            action_values[0] = 1;
            break;
        case 2:
            rotation.z = parameters[0];
            break;
        case 3:
            rotation.z = parameters[0];
            break;
        case 4:
            collision_limit = 1;
            rotation.z = parameters[0];
            break;
        case 5:
            collision_limit = 1;
            rotation.z = parameters[0];
            break;
        case 6:
            collision_limit = 1;
            rotation.z = parameters[0];
            break;
        case 7:
            collision_limit = 1;
            rotation.z = parameters[0];
            break;
        case 8:
            rotation.z = parameters[0];
            break;
        case 9:
            rotation.z = parameters[0];
            break;
        }
        break;
    case 910:
        SelectNonzero(*this);
        if (sequence <= 2) {
            action_data[0] = 1;
            action_data[1] = 1500;
            scale.y = scale.x = 0.1f;
            collision_limit = 1;
        }
        if (sequence >= 3 && sequence <= 5) {
            switch (g_Difficulty) {
            case 3:
                action_data[2] = 8;
                action_data[4] = 400;
                break;
            case 2:
                action_data[2] = 6;
                action_data[4] = 500;
                break;
            case 1:
                action_data[2] = 4;
                action_data[4] = 500;
                break;
            case 0:
                action_data[2] = 2;
                action_data[4] = 600;
                break;
            }
        }
        MovingSpark(*this);
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachBand(*this, 920);
            action_values[3] = position.x;
            action_values[4] = position.y;
        }
        if (sequence == 3) {
            StartBand(*this);
        }
        break;
    case 922:
        SelectNonzero(*this);
        if (sequence <= 3) {
            rotation.z = parameters[0];
            collision_limit = 1;
            scale.y = scale.x = RandomRange(40) * 0.01f + 0.8f;
            switch (g_Difficulty) {
            case 3:
                action_data[1] = static_cast<short>(RandomRange(80) + 80);
                break;
            case 2:
                action_data[1] = static_cast<short>(RandomRange(60) + 60);
                break;
            case 1:
                action_data[1] = static_cast<short>(RandomRange(40) + 40);
                break;
            case 0:
                action_data[1] = static_cast<short>(RandomRange(20) + 20);
                break;
            }
        }
        MovingSpark(*this);
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            SetLimit(*this);
        }
        if (sequence == 3) {
            SetLimit(*this);
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 931:
    case 932:
    case 933:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            switch (g_Difficulty) {
            case 3:
                collision_limit = 99;
                break;
            case 2:
                collision_limit = 99;
                break;
            case 1:
                collision_limit = 99;
                break;
            case 0:
                collision_limit = 99;
                break;
            }
        }
        break;
    case 951:
        center.x = -45;
        center.y = 45;
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 2) {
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
            RandomSprite(*this);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 1) {
            RandomSprite(*this);
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        rotation.z = 0;
        rotation.y = 60;
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 4) {
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        break;
    default:
        InitializeCommonAction();
    }
}
