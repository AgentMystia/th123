#include "fighters/alice.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

#include <cmath>

namespace {

typedef AliceObject Object;

__forceinline void AttachLayer(Object& object, short id, float sequence, char layer = 1) {
    float args[] = {0, 0, sequence};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, layer, args, 3);
}

__forceinline void AttachExtended(Object& object, short id, float sequence) {
    float args[] = {0, 0, sequence, 0};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void StretchThread(Object& object) {
    // Angle tracks the opponent, while length tracks the parent.
    object.rotation.z = -Atan2(object.opponent->position.y + 100 - object.position.y,
                               object.opponent->position.x - object.position.x);
    object.action_values[0] = (object.linked_parent->position.x - object.position.x) *
                              (object.linked_parent->position.x - object.position.x);
    object.action_values[1] = (object.linked_parent->position.y - object.position.y) *
                              (object.linked_parent->position.y - object.position.y);
    object.action_values[2] = std::sqrt(object.action_values[0] + object.action_values[1]);
    object.scale.x = object.action_values[2] / 256;
}

__forceinline void StartProjectile(Object& object) {
    object.collision_limit = 1;
    object.rotation.z = object.parameters[0];
    ObjectSetup::SelectSequence(object);
    if (object.sequence >= 7) {
        object.rotation.x = RandomRange(90) - 45.0f;
        object.rotation.y = RandomRange(90) - 45.0f;
    }
}

__forceinline void StartRing(Object& object, float scale) {
    object.scale.y = object.scale.x = scale;
    object.rotation.x = RandomRange(5) + 70.0f;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.channels.alpha = 0;
}

__forceinline void StartDoll(Object& object, int skill) {
    object.skill_index = skill;
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.collision_limit = 4;
        if (object.fighter->skill_levels[skill] >= 2) {
            object.collision_limit = 5;
        }
        if (object.fighter->skill_levels[skill] >= 4) {
            ++object.collision_limit;
        }
        AttachLayer(object, 810, 4);
    }
    if (object.sequence == 4 && object.linked_parent) {
        StretchThread(object);
    }
    if (object.sequence == 5) {
        StartRing(object, 2.5f);
    }
}

__forceinline void ReadSpeed(Object& object) {
    object.speed.x = object.parameters[0];
    object.speed.y = object.parameters[1];
}

__forceinline void SpawnPair(Object& object, short action, char layer, float first, float second) {
    float args[] = {0, 0, first};
    object.Spawn(action, object.position.x, object.position.y, object.direction, layer, args, 3);
    args[2] = second;
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartImpact(Object& object, short action) {
    if (object.sequence == 2) {
        SpawnPair(object, action, 1, 3, 4);
    }
    if (object.sequence == 4) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void StartSpellImpact(Object& object, short action, bool second) {
    if (object.sequence == 0) {
        ObjectSetup::StartMotion(object);
        if (object.fighter->skill_levels[1] >= 2) {
            object.collision_limit = 1;
        }
    }
    if (object.sequence == 2 || (second && object.sequence == 5)) {
        SpawnPair(object, action, 1, 3, 4);
        object.collision_limit = 1;
    }
    if (object.sequence == 4) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void StartRetreat(Object& object, short action) {
    object.collision_limit = 1;
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.speed.x = -2;
        object.speed.y = 0;
    }
    if (object.sequence == 4) {
        float args[] = {0, 0, 5};
        object.Spawn(action, object.position.x - object.direction * 140, object.position.y,
                     object.direction, 1, args, 3);
    }
}

__forceinline void StartRay(Object& object) {
    object.collision_limit = 0;
    object.scale.x = 50;
    object.scale.y = 0.1f;
}

__forceinline void StartBeamDoll(Object& object, short action) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 5) {
        AttachLayer(object, action, 6);
    }
    if (object.sequence == 6) {
        StartRay(object);
    }
}

__forceinline void AttachCircle(Object& object, int count, float step,
                                float sequence, float scale) {
    for (int i = 0; i < count; ++i) {
        float args[4];
        args[0] = i * step + 30.0f;
        args[1] = 0;
        args[2] = sequence;
        if (scale != 0) {
            args[3] = scale;
        }
        if (args[0] <= 90 || args[0] >= 270) {
            object.SpawnChild(849, object.position.x, object.position.y, object.direction, -1,
                              args, scale == 0 ? 3 : 4);
        } else {
            object.SpawnChild(849, object.position.x, object.position.y, object.direction, 1,
                              args, scale == 0 ? 3 : 4);
        }
    }
}

__forceinline void StartDollCircle(Object& object) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 1) {
        AttachLayer(object, 849, 10);
    }
    if (object.sequence == 5 || object.sequence == 13) {
        object.rotation.z = object.parameters[0];
    }
    if (object.sequence == 6) {
        AttachLayer(object, 849, 10);
    }
    if (object.sequence == 8) {
        AttachCircle(object, 6, 60, 6, 1);
    }
    if (object.sequence == 26) {
        object.speed.x = 30;
        object.collision_limit = 1;
        object.collision = Object::kNoContact;
        object.speed.y = 0;
        AttachCircle(object, 8, 45, 6, 1.25f);
    }
    if (object.sequence == 10 && object.linked_parent) {
        StretchThread(object);
    }
    if (object.sequence == 11) {
        AttachLayer(object, 849, 10);
        object.collision_limit = 1;
        object.collision = Object::kNoContact;
        object.rotation.z = object.parameters[0];
    }
    if (object.sequence == 14) {
        AttachLayer(object, 849, 10);
    }
    if (object.sequence == 16) {
        AttachCircle(object, 6, 60, 14, 0);
    }
    if (object.sequence == 19) {
        AttachLayer(object, 849, 10);
    }
    if (object.sequence == 22) {
        StartRing(object, 2);
    }
}

__forceinline void StartBurst(Object& object, short action, float duration, int step, float speed) {
    object.collision_limit = 1;
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        if (action == 850) {
            object.ignore_time_stop = 1;
        }
        object.speed.x = fabsf(object.opponent->position.x - object.position.x) / duration;
        if (object.speed.x < 2) {
            object.speed.x = 2;
        }
        object.speed.y = 20;
    }
    if (object.sequence == 2) {
        SpawnPair(object, action, -1, 3, 4);
        for (int i = 0; i < 360; i += step) {
            float args[] = {static_cast<float>(i), speed, 5};
            object.Spawn(action, object.position.x, object.position.y, object.direction,
                         1, args, 3);
        }
    }
    if (object.sequence == 5) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void StartAnchor(Object& object, bool check_contact) {
    object.action_values[2] = 30;
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.action_values[0] = object.position.x;
        object.action_values[1] = object.position.y;
        AttachExtended(object, 851, 4);
        if (check_contact) {
            object.collision_limit = 0;
            if (object.parameters[3] == 0) {
                object.collision_limit = 1;
            }
        }
    }
    if (object.sequence == 4 && object.linked_parent) {
        StretchThread(object);
    }
    if (object.sequence == 5) {
        object.scale.y = object.scale.x = 2;
        object.rotation.x = 70;
        if (!check_contact) {
            object.rotation.z = 0;
        }
    }
    if (!check_contact && object.sequence == 6) {
        object.scale.y = object.scale.x = 2.5f;
        object.rotation.x = 70;
        object.rotation.z = 0;
    }
}

__forceinline void AttachTwin(Object& object) {
    object.speed.x = 10;
    float args[] = {0, 0, 20};
    object.SpawnChild(858, object.position.x, object.position.y, object.direction, -1, args, 3);
    args[2] = 24;
    object.SpawnChild(858, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline void StartSmallShard(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(12) - 6.0f;
    object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
}

__forceinline void StartFragment(Object& object) {
    object.action_values[0] = 5.0f - RandomRange(11);
    object.scale.y = object.scale.x = RandomRange(75) * 0.01f + 0.75f;
    object.rotation.z = static_cast<float>(RandomRange(360));
}

} // namespace

void AliceObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        StartProjectile(*this);
        break;
    case 801:
        if (parameters[2] >= 2) {
            ObjectSetup::SelectSequence(*this);
        }
        if (sequence == 0) {
            speed.x = 40;
            speed.y = 10;
        }
        if (sequence == 7) {
            AttachLayer(*this, 803, 6);
        }
        if (sequence == 10) {
            collision_limit = 8;
            float args[] = {0, 0, 12};
            SpawnChild(801, position.x, position.y, direction, 1, args, 3);
            for (float i = 0; i <= 3; ++i) {
                args[0] = 0;
                args[1] = i * 90;
                args[2] = 11;
                SpawnChild(801, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 11) {
            rotation.z = parameters[1];
            scale.x = 1;
            scale.y = 0;
        }
        if (sequence == 12) {
            scale.y = scale.x = 0;
        }
        break;
    case 802:
        speed.x = 40;
        speed.y = 10;
        break;
    case 803:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 7) {
            speed.x = parameters[1];
            speed.y = 0;
            AttachLayer(*this, 803, 6);
        }
        if (sequence == 6 && linked_parent) {
            StretchThread(*this);
        }
        break;
    case 804:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence >= 7) {
            action_data[0] = static_cast<short>(RandomRange(15) + 5);
            scale.y = scale.x = ObjectSetup::RandomStep(15, 0.1f) + 0.5f;
        }
        break;
    case 805:
#ifndef TH123_MATCH_RETAIL_LAYOUT
        // Pooled objects can retain an earlier doll's slot until placement.
        doll_slot = -1;
#endif
        if (parameters[2] >= 2) {
            ObjectSetup::SelectSequence(*this);
        }
        if (sequence == 0) {
            speed.x = 40;
            speed.y = 0;
            AttachLayer(*this, 805, 7);
        }
        if (sequence == 7 && linked_parent) {
            StretchThread(*this);
        }
        break;
    case 806:
        StartProjectile(*this);
        break;
    case 807:
        scale.x = 4;
        scale.y = 0.1f;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        action_data[0] = 0;
        break;
    case 810:
        StartDoll(*this, 0);
        break;
    case 811:
        collision_limit = 1;
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachLayer(*this, 811, 2);
        }
        if (sequence == 2 && linked_parent) {
            StretchThread(*this);
        }
        if (sequence == 3) {
            StartRing(*this, 2);
        }
        break;
    case 812:
        skill_index = 8;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachLayer(*this, 812, 7);
            action_values[0] = position.x;
            action_values[1] = position.y;
            action_values[4] = 125;
        }
        if (sequence == 7 && linked_parent) {
            StretchThread(*this);
        }
        if (sequence == 9) {
            rotation.z = parameters[0];
        }
        break;
    case 815:
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        StartSpellImpact(*this, 815, true);
        break;
    case 816:
        skill_index = 5;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ReadSpeed(*this);
            collision_limit = fighter->skill_levels[5] >= 4;
        }
        StartImpact(*this, 816);
        break;
    case 817:
        skill_index = 9;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 9) {
            shadow_offset = -6;
            shadow = true;
            ReadSpeed(*this);
        }
        StartImpact(*this, 817);
        break;
    case 820:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            ReadSpeed(*this);
            AttachExtended(*this, 820, 6);
        }
        if (sequence == 6 && linked_parent) {
            StretchThread(*this);
        }
        break;
    case 821:
        skill_index = 6;
        StartRetreat(*this, 821);
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachExtended(*this, 822, 7);
        }
        if (sequence == 6) {
            collision_limit = 1;
            rotation.z = parameters[0];
            SetTrail(991, 3, 15, 1, kBlendAdd);
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 7 && linked_parent) {
            StretchThread(*this);
        }
        break;
    case 825:
        StartDoll(*this, 3);
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3 || sequence == 5 || sequence == 6) {
            collision_limit = 1;
        }
        if (sequence == 2 || sequence == 4) {
            action_values[0] = 0.4f;
        }
        break;
    case 830:
        collision_limit = 1;
        action_values[1] = 20;
        break;
    case 831:
        skill_index = 7;
        collision_limit = 1;
        collision = kNoContact;
        StartBeamDoll(*this, 831);
        break;
    case 834:
        collision_limit = 1;
        skill_index = 7;
        StartBeamDoll(*this, 834);
        break;
    case 849:
        StartDollCircle(*this);
        break;
    case 850:
        StartBurst(*this, 850, 42, 45, 30);
        break;
    case 851:
        StartAnchor(*this, true);
        break;
    case 852:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 5) {
            AttachLayer(*this, 852, 6);
        }
        if (sequence == 6) {
            fighter->PlayCharacterSound(23);
            StartRay(*this);
        }
        if (sequence == 7) {
            rotation.y = 70;
        }
        break;
    case 853:
        StartBurst(*this, 853, 22, 30, 40);
        break;
    case 854:
        StartAnchor(*this, false);
        break;
    case 855:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 5) {
            AttachLayer(*this, 855, 6);
        }
        if (sequence == 6) {
            fighter->PlayCharacterSound(27);
            scale.x = 50;
            scale.y = 0.1f;
        }
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachLayer(*this, 856, 7);
        }
        if (sequence == 7 && linked_parent) {
            StretchThread(*this);
        }
        if (sequence == 8) {
            action_values[0] = static_cast<int>(parameters[3]) % 2 * 4 - 2.0f;
            collision = kNoContact;
            collision_limit = 0;
            scale.x = 4;
            scale.y = 0.1f;
            rotation.z = parameters[0];
            AttachExtended(*this, 856, 9);
        }
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            AttachLayer(*this, 857, 7, -1);
        }
        if (sequence == 3) {
            action_values[0] = 1;
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            scale.y = 0;
            scale.x = 1.5f;
        }
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            AttachTwin(*this);
        }
        if (sequence == 3) {
            AttachTwin(*this);
        }
        if (sequence == 21 || sequence == 22) {
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 23) {
            StartRing(*this, 2.5f);
        }
        if (sequence >= 26 && sequence <= 32) {
            collision_limit = 1;
            rotation.z = parameters[0];
        }
        if (sequence == 33) {
            AttachLayer(*this, 858, 34);
        }
        if (sequence == 34) {
            fighter->PlayCharacterSound(23);
            StartRay(*this);
        }
        if (sequence == 37) {
            SpawnPair(*this, 858, 1, 36, 35);
            collision_limit = 1;
        }
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 6) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 860:
        StartRetreat(*this, 860);
        break;
    case 861:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 9) {
            shadow = true;
            ReadSpeed(*this);
            action_values[0] = RandomRange(120) * 0.1f + 6;
            action_data[1] = static_cast<short>(RandomRange(10));
            if (sequence == 9) {
                action_values[2] = RandomRange(20) - 10.0f;
            }
            shadow = true;
            shadow_offset = action_values[2] - 6;
        }
        StartImpact(*this, 861);
        break;
    case 900:
        skill_index = 1;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 3) {
            SpawnPair(*this, 900, 1, 4, 5);
        }
        if (sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 901:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 6) {
            float args[] = {0, 0, sequence + 7.0f};
            Spawn(901, position.x, position.y, direction, 1, args, 3);
            scale.y = 0.5f;
            scale.x = 3;
        }
        break;
    case 902:
        ObjectSetup::SelectSequence(*this);
        StartSpellImpact(*this, 902, false);
        break;
    case 910:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            switch (g_Difficulty) {
            case 3:
                action_values[1] = 15;
                action_values[0] = 22.5f;
                break;
            case 2:
                action_values[1] = 15;
                action_values[0] = 20;
                break;
            case 1:
                action_values[1] = 15;
                action_values[0] = 17.5f;
                break;
            case 0:
                action_values[1] = 15;
                action_values[0] = 15;
                break;
            }
        }
        if (sequence == 7) {
            rotation.z = parameters[0];
        }
        if (sequence == 9) {
            switch (g_Difficulty) {
            case 3:
                action_values[0] = 18;
                break;
            case 2:
                action_values[0] = 15;
                break;
            case 1:
                action_values[0] = 12;
                break;
            case 0:
                action_values[0] = 8;
                break;
            }
            for (float i = 0; i < action_values[0]; ++i) {
                float args[] = {i * 360 / action_values[0], 0, 0};
                SpawnChild(910, position.x, position.y, direction, -1, args, 3);
                ++fighter->wave_doll_count;
            }
        }
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = position.x;
            action_values[2] = position.y;
        }
        if (sequence == 4) {
            collision_limit = 1;
            switch (g_Difficulty) {
            case 3:
                action_data[1] = 60;
                break;
            case 2:
                action_data[1] = 45;
                break;
            case 1:
                action_data[1] = 30;
                break;
            case 0:
                action_data[1] = 15;
                break;
            }
            float args[] = {0, 0.2f, 5};
            Spawn(920, position.x, position.y, direction, -1, args, 3);
        }
        if (sequence == 6) {
            action_values[0] = RandomRange(100) * 0.1f - 5;
        }
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            speed.x = 14.5f;
        }
        if (sequence == 16) {
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 931:
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 3) {
            AttachLayer(*this, 931, 5);
        }
        if (sequence == 5) {
            scale.y = scale.x = 2;
        }
        if (sequence <= 3) {
            fighter->PlayCharacterSound(23);
            StartRay(*this);
        }
        if (sequence == 7) {
            rotation.y = 70;
        }
        break;
    case 932:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 4;
        }
        if (sequence == 5) {
            StartRing(*this, 2.5f);
        }
        break;
    case 933:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 6) {
            StartSmallShard(*this);
            if (linked_parent) {
                action_values[1] = linked_parent->position.x;
                action_values[2] = linked_parent->position.y;
            }
        }
        break;
    case 940:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 5) {
            shadow_offset = -6;
            shadow = true;
            scale.y = scale.x = 0.1f;
            render_mode = kColor;
            mode_color.red = 254;
            mode_color.green = 254;
            mode_color.blue = 254;
            action_data[4] = 40;
        }
        break;
    case 941:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartFragment(*this);
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
        }
        if (sequence >= 2 && sequence <= 4) {
            rotation.z = parameters[0];
            collision_limit = 1;
        }
        if (sequence == 5) {
            rotation.z = parameters[0];
            collision_limit = 1;
            ObjectSetup::StartMotion(*this);
        }
        break;
    case 942:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            fighter->PlayCharacterSound(25);
            float args[3];
            args[0] = scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            args[1] = 0.15f;
            args[2] = 1;
            Spawn(942, position.x, position.y, direction, 1, args, 3);
            for (int i = 0; i < 6; ++i) {
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(6) + 10.0f;
                args[2] = 2;
                Spawn(942, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 1) {
            scale.y = scale.x = parameters[0];
        }
        if (sequence == 2) {
            StartFragment(*this);
        }
        break;
    case 970:
        ObjectSetup::SelectSequence(*this);
        if (sequence <= 6) {
            StartSmallShard(*this);
            action_values[1] = direction * fighter->attack_frame->effect_x + fighter->position.x;
            action_values[2] = fighter->position.y - fighter->attack_frame->effect_y;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 998:
        break;
    case 999:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ReadSpeed(*this);
        }
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
