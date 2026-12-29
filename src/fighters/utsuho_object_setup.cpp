#include "fighters/utsuho.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

#include <cassert>

namespace {

typedef UtsuhoObject Object;

__forceinline void StartFlare(Object& object) {
    object.action_values[0] = 0.1f;
    object.rotation.x = static_cast<float>(RandomRange(360));
    object.rotation.y = static_cast<float>(RandomRange(360));
}

__forceinline void StartPair(Object& object, short id) {
    object.collision_limit = 1;
    float args[] = {0, 0, 2};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (id != 801) {
        args[2] = 3;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    } else {
        args[2] = 4;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 5;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartOrbit(Object& object, float angle) {
    object.action_values[0] = 150;
    object.action_values[1] = angle;
    object.collision_limit = 3;
    object.action_data[0] = 0;
    object.SetTrail(991, 20, 30, 2, kBlendAdd);
}

__forceinline void StartColumn(Object& object, short id) {
    object.rotation.z = object.parameters[0];
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 1) {
        object.SetRect(0, 0, 0, 256);
        object.scale.x = 1;
        object.scale.y = id == 815 ? 1.25f : 0.75f;
        object.collision_limit = 10;
        float args[] = {0, 0, 0};
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 2;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 3) {
        object.scale.x = RandomRange(10) * 0.1f + 1;
        object.scale.y = RandomRange(10) * 0.1f + 1;
    }
}

__forceinline void StartMask(Object& object, short sprite) {
    object.SetMask(sprite);
    object.mask->scale.x = 10;
    object.mask->scale.y = 10;
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y;
    object.mask->direction = object.direction;
}

__forceinline void PositionRing(Object& object) {
    object.position.x = object.linked_parent->position.x +
        object.direction * (Cos(180 - object.parameters[0]) * object.parameters[1]);
    object.position.y = object.linked_parent->position.y +
        Sin(180 - object.parameters[0]) * object.parameters[1];
}

__forceinline void StartRing(Object& object) {
    if (object.sequence == 4) {
        object.action_values[0] = RandomRange(5) * 0.01f + 0.05f;
        object.scale.y = object.scale.x = object.parameters[1];
    }
    if (object.sequence == 5) {
        object.rotation.z = object.parameters[0];
        PositionRing(object);
    }
    if (object.sequence == 6) {
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 1;
        PositionRing(object);
    }
}

__forceinline void StartBeam(Object& object, short id, float height, float layer) {
    object.SetRect(0, 0, 0, 256);
    object.scale.x = 1;
    object.scale.y = height;
    if (id == 822) {
        object.collision_limit = 6;
    }
    float args[] = {0, 0, layer};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = id == 822 ? 8.0f : 6.0f;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartSpark(Object& object) {
    if (object.sequence == 2) {
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
        object.collision_limit = 1;
    }
}

__forceinline void StartEmber(Object& object) {
    if (object.sequence == 5) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
        object.action_values[0] = RandomRange(6) - 3.0f;
    }
}

__forceinline void SetGlow(Object& object, float phase) {
    object.channels.green = static_cast<unsigned char>(127 + Sin(phase) * 127);
    object.channels.blue = static_cast<unsigned char>(127 + Sin(phase) * 127);
}

__forceinline void StartHalo(Object& object) {
    if (object.sequence == 3) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = object.parameters[1];
    }
    if (object.sequence == 4) {
        object.ignore_time_stop = 1;
        object.scale.y = object.scale.x = 3;
    }
    if (object.sequence == 5) {
        object.channels.alpha = 0;
        object.channels.blue = 0;
        object.channels.green = 0;
    }
}

__forceinline void StartCorona(Object& object, short id) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.collision_limit = id == 861 ? 20 : 0;
        float args[] = {0, 0, 6};
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[0] = 0;
        args[1] = RandomRange(30) * 0.01f + 0.2f;
        args[2] = 7;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[1] = RandomRange(30) * 0.01f + 0.2f;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[1] = RandomRange(30) * 0.01f + 0.2f;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[0] = 45;
        args[1] = 0;
        args[2] = 3;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[0] = -45;
        args[1] = 0;
        args[2] = 3;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 3) {
        object.scale.y = object.scale.x = 0.1f;
        object.rotation.x = object.parameters[0];
        object.rotation.y = 30;
    }
    if (object.sequence == 4) {
        object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.5f;
    }
    if (object.sequence == 5) {
        object.rotation.z = object.parameters[0];
    }
    if (object.sequence == 7) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.rotation.y = RandomRange(120) - 60.0f;
        object.rotation.x = RandomRange(120) - 60.0f;
        object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
    }
}

__forceinline void GroundMask(Object& object) {
    object.SetMask(995);
    object.mask->scale.y = object.mask->scale.x = 20;
    object.mask->position.x = object.position.x;
    object.mask->position.y = 0;
    object.mask->direction = object.direction;
}

__forceinline void StartWave(Object& object) {
    if (object.sequence == 6) {
        object.action_values[0] = 0.6f;
    }
    if (object.sequence == 7) {
        object.action_values[0] = RandomRange(15) - 7.0f;
        object.scale.y = object.scale.x = RandomRange(5) * 0.1f + 0.8f;
    }
    if (object.sequence == 8) {
        object.collision_limit = 1;
    }
}

} // namespace

void UtsuhoObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartPair(*this, 800);
        }
        if (sequence == 2) {
            StartFlare(*this);
        }
        if (sequence == 3) {
            StartFlare(*this);
        }
        if (sequence == 4) {
            collision_limit = 1;
            rotation.z = parameters[0];
            scale.y = scale.x = 0.1f;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 5) {
            SetTrail(992, 20, 10, 1, kBlendAdd);
        }
        if (sequence == 7) {
            scale.y = scale.x = RandomRange(20) * 0.1f + 0.5f;
        }
        break;
    case 801:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartPair(*this, 801);
        }
        if (sequence == 2) {
            action_values[0] = 0.1f;
        }
        if (sequence == 3) {
            StartFlare(*this);
        }
        if (sequence == 4) {
            StartOrbit(*this, 45);
        }
        if (sequence == 5) {
            StartOrbit(*this, 135);
        }
        break;
    case 802:
        ObjectSetup::SelectSequence(*this);
        rotation.z = parameters[0];
        if (sequence == 0) {
            collision_limit = 6;
            float args[3];
            args[1] = parameters[0];
            args[2] = 3;
            for (int i = 0; i < 12; ++i) {
                args[0] = static_cast<float>(RandomRange(360));
                Spawn(802, position.x, position.y, direction, 1, args, 3);
            }
            args[0] = parameters[0];
            args[2] = 1;
            Spawn(802, position.x, position.y, direction, 1, args, 3);
            args[2] = 5;
            SpawnChild(802, position.x, position.y, direction, 1, args, 3);
            if (parameters[3] != 0) {
                for (float i = 0; i < 8; ++i) {
                    args[1] = i * 45;
                    args[0] = parameters[0];
                    args[2] = 6;
                    SpawnChild(802, position.x, position.y, direction, 1, args, 3);
                }
            }
        }
        if (sequence == 1) {
            action_values[0] = 0.3f;
        }
        if (sequence == 3) {
            action_values[0] = RandomRange(30) + 5.0f;
            scale.y = scale.x = RandomRange(40) * 0.1f + 1;
        }
        if (sequence == 4) {
            action_values[0] = RandomRange(10) * 0.01f + 0.1f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.2f;
        }
        if (sequence == 6) {
            // The eight wings share the emitter's collision group.
            SetTrail(992, 60, 15, 1, kBlendAdd);
            AttachCollision(linked_parent);
        }
        break;
    case 803:
        StartColumn(*this, 803);
        break;
    case 804:
        collision_limit = 1;
        break;
    case 809:
        ObjectSetup::SelectSequence(*this);
        rotation.z = parameters[0];
        if (sequence == 0) {
            collision_limit = 6;
            float args[3];
            args[1] = parameters[0];
            args[2] = 3;
            for (int i = 0; i < 12; ++i) {
                args[0] = static_cast<float>(RandomRange(360));
                Spawn(809, position.x, position.y, direction, 1, args, 3);
            }
            args[0] = parameters[0];
            args[2] = 1;
            Spawn(809, position.x, position.y, direction, 1, args, 3);
            args[2] = 5;
            SpawnChild(809, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            action_values[0] = 0.3f;
        }
        if (sequence == 3) {
            action_values[0] = RandomRange(30) + 5.0f;
            scale.y = scale.x = RandomRange(40) * 0.1f + 1;
        }
        if (sequence == 4) {
            action_values[0] = RandomRange(10) * 0.01f + 0.1f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.2f;
        }
        break;
    case 810:
        skill_index = 0;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 4 || sequence == 5) {
            channels.alpha = 0;
            collision_limit = 0;
            if (parameters[1] <= 150) {
                action_values[2] = 100;
            } else {
                action_values[2] = 150;
            }
            float args[] = {0, 0, 1};
            SpawnChild(810, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            channels.alpha = 0;
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = ObjectSetup::RandomStep(40, 0.1f) - 2;
            action_values[1] = RandomRange(5) * 0.01f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.5f;
        }
        if (sequence == 3) {
            channels.alpha = 0;
        }
        if (sequence == 6) {
            collision_limit = 1;
            channels.alpha = 0;
        }
        break;
    case 811:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.y = scale.x = 0.2f;
            if (fighter->skill_levels[4] >= 2) {
                collision_limit = 1;
            }
        }
        if (sequence == 1) {
            action_values[0] = 0;
            scale.y = scale.x = 0;
        }
        break;
    case 812:
        skill_index = 8;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = parameters[0];
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 2) {
            rotation.z = parameters[0];
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
        }
        break;
    case 815:
        skill_index = 1;
        StartColumn(*this, 815);
        if (sequence == 5) {
            StartBeam(*this, 815, 0.05f, 4);
        }
        if (sequence == 7 || sequence == 9) {
            collision_limit = 1;
        }
        break;
    case 816:
        skill_index = 5;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 3) {
            collision_limit = 1;
            StartMask(*this, 995);
            float args[] = {0, 0, 8};
            SpawnChild(816, position.x, position.y, direction, -1, args, 3);
        }
        if (sequence == 7) {
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = RandomRange(12) - 6.0f;
        }
        break;
    case 817:
        skill_index = 9;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.y = 80;
            scale.y = scale.x = 0.5f;
        }
        if (sequence == 2) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
            action_values[0] = RandomRange(9) - 4.0f;
            action_values[1] = 10;
        }
        if (sequence == 3) {
            collision_limit = 5;
            ObjectSetup::StartMotion(*this);
        }
        if (sequence == 4 || sequence == 5 || sequence == 6) {
            float args[] = {0, 0.3f, 1};
            Spawn(817, position.x, position.y, direction, 1, args, 3);
            for (float i = 0; i < 12; ++i) {
                args[0] = i * 30 + RandomRange(10);
                args[1] = RandomRange(30) * 0.1f + 10;
                args[2] = 2;
                Spawn(817, position.x, position.y, direction, 1, args, 3);
            }
            scale.y = scale.x = 0.1f;
        }
        break;
    case 820:
        skill_index = 2;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 99;
        }
        if (sequence == 3) {
            scale.y = scale.x = parameters[1];
        }
        StartRing(*this);
        if (sequence == 7) {
            collision_limit = 1;
            if (parameters[1] == 1) {
                action_values[0] = 1;
            }
            if (parameters[1] == 2) {
                action_values[0] = 1;
            }
            if (parameters[1] == 3) {
                action_values[0] = 5;
            }
            if (parameters[1] == 4) {
                action_values[0] = 1;
            }
            if (parameters[1] == 5) {
                action_values[0] = 5;
            }
            if (parameters[1] == 6) {
                action_values[0] = 9;
            }
        }
        if (sequence == 9) {
            action_values[0] = RandomRange(10) * 0.01f + 0.1f;
            scale.y = scale.x = parameters[1];
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = RandomRange(120) - 60.0f;
            rotation.x = RandomRange(120) - 60.0f;
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            rotation.z = parameters[0];
        }
        StartRing(*this);
        if (sequence == 7) {
            collision_limit = 1;
            float args[] = {0, 0, 10};
            if (fighter->skill_levels[6] >= 3) {
                args[2] = 13;
            }
            SpawnChild(821, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 9) {
            action_values[0] = 5.0f - RandomRange(10);
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 10 || sequence == 13) {
            if (linked_parent) {
                AttachCollision(linked_parent);
            }
            action_values[1] = 0.3f;
            scale.x = 0;
            collision_limit = 1;
            float args[] = {0, 0, 12};
            SpawnChild(821, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 0.3f;
            rotation.z = parameters[0];
        }
        if (sequence == 1) {
            scale.y = scale.x = 0;
            speed.x = parameters[0];
            speed.y = parameters[1];
        }
        if (sequence == 2 || sequence == 3 || sequence == 4) {
            ObjectSetup::StartMotion(*this);
            rotation.z = parameters[0];
            collision_limit = 1;
        }
        if (sequence == 5) {
            rotation.z = parameters[0];
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.75f;
        }
        if (sequence == 6) {
            rotation.z = parameters[0];
            StartBeam(*this, 822, 0.75f, 7);
        }
        if (sequence == 9) {
            rotation.z = static_cast<float>(RandomRange(360));
            float args[] = {0, 0, 10};
            SpawnChild(822, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2 || sequence == 4) {
            StartPair(*this, 800);
        }
        break;
    case 826:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            action_values[0] = fighter->position.x;
            action_values[1] = fighter->position.y + 100;
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
        }
        if (sequence == 3) {
            scale.y = scale.x = 0;
        }
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[] = {0, 0, 6};
            SpawnChild(827, position.x, position.y, direction, 1, args, 3);
            SpawnChild(827, position.x, position.y, -direction, 1, args, 3);
        }
        if (sequence == 1) {
            collision_limit = 1;
            SetTrail(992, 60, 3, 1, kBlendAdd);
        }
        if (sequence == 3 || sequence == 5) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 6) {
            channels.alpha = 0;
        }
        if (sequence == 7) {
            rotation.z = -parameters[0];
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
        if (sequence == 4) {
            collision_limit = 1;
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
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = parameters[0];
            SetVelocity(parameters[0], 15);
        }
        StartSpark(*this);
        if (sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        StartEmber(*this);
        if (sequence == 6) {
            rotation.z = parameters[0];
        }
        if (sequence == 7) {
            rotation.z = parameters[0];
            collision_limit = 6;
            action_values[0] = 0.25f;
            float args[3];
            args[1] = parameters[0];
            args[2] = 3;
            for (int i = 0; i < 12; ++i) {
                args[0] = static_cast<float>(RandomRange(360));
                Spawn(802, position.x, position.y, direction, 1, args, 3);
            }
            args[0] = parameters[0];
            args[2] = 1;
            Spawn(802, position.x, position.y, direction, 1, args, 3);
            for (float i = 0; i < 20; ++i) {
                args[0] = i * 18;
                args[1] = 20;
                args[2] = 8;
                Spawn(850, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 8) {
            rotation.z = parameters[0];
            scale.y = scale.x = 2;
        }
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
            scale.y = scale.x = 0.1f;
        }
        StartSpark(*this);
        if (sequence == 4) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = 2;
        }
        StartEmber(*this);
        if (sequence == 7) {
            ignore_time_stop = 1;
            float args[] = {0, 0, 8};
            SpawnChild(851, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 8) {
            ignore_time_stop = 1;
        }
        if (sequence == 9) {
            ignore_time_stop = 1;
            if (linked_parent) {
                position.x = linked_parent->position.x +
                    direction * (Cos(-parameters[0]) * parameters[1]);
                position.y = linked_parent->position.y - Sin(-parameters[0]) * parameters[1];
            }
            scale.y = scale.x = RandomRange(20) * 0.1f + 1;
        }
        if (sequence == 11) {
            scale.y = scale.x = RandomRange(20) * 0.1f + 1;
        }
        break;
    case 852:
        scale.x = 4;
        scale.y = 0;
        rotation.z = -30;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 2) {
            scale.y = scale.x = 3;
        }
        if (sequence == 5) {
            scale.y = scale.x = 1;
            // These rotations use raw remainders, unlike the other sparks.
            rotation.x = RandomU32() % 20 - 50.0f;
            rotation.y = RandomU32() % 20 + 50.0f;
            rotation.z = static_cast<float>(RandomU32() % 360);
        }
        break;
    case 853:
        ignore_time_stop = 1;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            for (float i = 0; i < 12; ++i) {
                float args[] = {i * 30, 0, 2};
                SpawnChild(853, position.x, position.y, direction, 1, args, 3);
            }
        }
        if (sequence == 1) {
            if (linked_parent) {
                float angle = linked_parent->action_values[0];
                rotation.x = angle;
                float phase = angle * 2;
                rotation.y = phase;
                SetGlow(*this, phase);
            }
        }
        if (sequence == 2) {
            action_values[1] = 10;
            float args[] = {0, 0, 1};
            // Create the glow before applying this satellite's phase offset.
            SpawnChild(853, position.x, position.y, direction, 1, args, 3);
            if (linked_parent) {
                float angle = linked_parent->action_values[0] + parameters[0];
                action_values[0] = angle;
                position.x = linked_parent->position.x +
                    direction * (Cos(-angle) * parameters[1]);
                position.y = linked_parent->position.y +
                    direction * (Sin(-angle) * parameters[1]);
                float phase = angle * 2;
                SetGlow(*this, phase);
                scale.y = scale.x = Sin(phase) * 0.1f + 1;
            }
        }
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 5) {
            collision_limit = 0;
            scale.y = scale.x = 0;
        }
        break;
    case 855:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = 3;
            collision_limit = 99;
            float args[] = {0, 1, 1};
            SpawnChild(855, position.x, position.y, direction, 1, args, 3);
            scale.y = scale.x = 0.1f;
            GroundMask(*this);
        }
        if (sequence == 2) {
            scale.y = scale.x = parameters[1] * 0.5f;
        }
        StartHalo(*this);
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = 10;
            collision_limit = 99;
            float args[] = {0, 1, 1};
            SpawnChild(856, position.x, position.y, direction, 1, args, 3);
            scale.y = scale.x = 0.1f;
            args[0] = 0;
            args[1] = 1;
            args[2] = 5;
            SpawnChild(856, position.x, 0, direction, -1, args, 3);
        }
        if (sequence == 2) {
            if (linked_parent) {
                scale.x = linked_parent->scale.x;
            }
            scale.y = scale.x;
        }
        StartHalo(*this);
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 0.3f;
        }
        if (sequence == 3) {
            action_values[1] = 0.3f;
            scale.x = 0;
            collision_limit = 1;
            float args[] = {0, 0, 5};
            SpawnChild(857, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 7) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(4) * 0.1f + 0.8f;
            action_values[0] = RandomRange(6) - 3.0f;
        }
        break;
    case 858:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            rotation.y = 70;
            scale.y = scale.x = 0.5f;
        }
        if (sequence == 3) {
            scale.y = scale.x = 0;
        }
        break;
    case 859:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 3) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        break;
    case 860:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 0;
            scale.y = scale.x = 0;
        }
        if (sequence == 1) {
            scale.y = scale.x = 0;
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(10) * 0.1f + 0.5f;
        }
        if (sequence == 5) {
            ignore_time_stop = 1;
            scale.y = scale.x = 0.2f;
        }
        break;
    case 861:
        StartCorona(*this, 861);
        break;
    case 862:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = 3;
            collision_limit = 99;
            float args[] = {0, 1, 1};
            SpawnChild(855, position.x, position.y, direction, 1, args, 3);
            GroundMask(*this);
        }
        if (sequence == 1) {
            GroundMask(*this);
        }
        if (sequence == 2) {
            GroundMask(*this);
            scale.y = scale.x = parameters[1] * 0.5f;
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = parameters[1];
        }
        if (sequence == 4) {
            ignore_time_stop = 1;
            scale.y = scale.x = 3;
        }
        if (sequence == 5) {
            channels.alpha = 0;
            action_values[0] = 0.2f;
            channels.blue = 0;
            channels.green = 0;
        }
        StartWave(*this);
        break;
    case 863:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 7;
            float args[] = {0, 0.6f, 2};
            Spawn(863, position.x, position.y, direction, 1, args, 3);
        }
        break;
    case 864:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[1] = 3;
            collision_limit = 0;
            float args[] = {0, 1, 5};
            SpawnChild(864, position.x, GroundHeight(), direction, 1, args, 3);
            ignore_time_stop = 1;
        }
        if (sequence == 2) {
            scale.y = scale.x = RandomRange(100) * 0.01f + 1;
            ignore_time_stop = 1;
        }
        if (sequence == 3) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = parameters[1];
            ignore_time_stop = 1;
        }
        if (sequence == 4) {
            ignore_time_stop = 1;
            scale.y = scale.x = 1;
        }
        if (sequence == 5) {
            action_values[0] = 0.2f;
            channels.alpha = 255;
            channels.blue = 255;
            channels.green = 255;
        }
        StartWave(*this);
        if (sequence == 10) {
            ignore_time_stop = 1;
            action_values[1] = 3;
        }
        break;
    case 866:
        StartCorona(*this, 866);
        if (sequence == 8) {
            TransformPolar(parameters[0], parameters[1], parameters[3], 1, 0.25f);
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 9) {
            collision_limit = 11;
            action_values[0] = 0.5f;
        }
        if (sequence == 10) {
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x = RandomRange(10) * 0.1f + 1;
            action_values[0] = RandomRange(15) - 7.0f;
        }
        break;
    case 900:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 2) {
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 4) {
            collision_limit = 1;
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            SetTrail(992, 40, 10, 1, kBlendAdd);
        }
        if (sequence == 7) {
            scale.y = scale.x = RandomRange(20) * 0.1f + 0.5f;
        }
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
            scale.y = scale.x = (RandomU32() % 100) * 0.01f + 1;
            rotation.z = static_cast<float>(RandomU32() % 360);
        }
        break;
    case 910:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        if (sequence == 1) {
            speed.x = 0;
            speed.y = 0;
            float args[] = {0, 0, 2};
            SpawnChild(910, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 3) {
            float args[] = {0, 0, 4};
            SpawnChild(910, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 4) {
            collision_limit = 15;
        }
        if (sequence == 5) {
            center.x = 0;
            center.y = 95;
            rotation.z = parameters[0];
        }
        if (sequence == 6 || sequence == 7) {
            scale.y = scale.x = 2;
            channels.alpha = 0;
        }
        break;
    case 911:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartPair(*this, 911);
        }
        if (sequence == 2) {
            StartFlare(*this);
        }
        if (sequence == 3) {
            StartFlare(*this);
        }
        break;
    case 920:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 1) {
            collision_limit = 1;
        }
        if (sequence == 5) {
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = 5.0f - RandomRange(11);
        }
        if (sequence == 6) {
            rotation.z = static_cast<float>(RandomRange(360));
            switch (g_Difficulty) {
            case 3:
                action_data[2] = 60;
                action_values[3] = 1;
                break;
            case 2:
                action_data[2] = 40;
                action_values[3] = 0.75f;
                break;
            case 1:
                action_data[2] = 20;
                action_values[3] = 0.5f;
                break;
            case 0:
                action_data[2] = 0;
                action_values[3] = 0.5f;
                break;
            }
        }
        if (sequence == 8) {
            collision_limit = 1;
        }
        break;
    case 930:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            // Story action 740 emits sequence zero. A replay must supply
            // the same four difficulty levels as the scenario selector.
            assert(g_Difficulty >= 0 && g_Difficulty <= 3);
            float count;
            switch (g_Difficulty) {
            case 3:
                count = 9;
                break;
            case 2:
                count = 7;
                break;
            case 1:
                count = 5;
                break;
            case 0:
                count = 3;
                break;
            }
            float args[4];
            float i = 0;
            const double limit = count;
            for (; i < limit; ++i) {
                args[0] = (i + 1) * 360 / (count + 1) + parameters[0];
                args[1] = 0;
                args[2] = 2;
                args[3] = parameters[3];
                SpawnChild(930, position.x, position.y, direction, 1, args, 4);
            }
            // The last child reuses the angle of the final satellite.
            args[2] = 5;
            SpawnChild(930, position.x, position.y, direction, 1, args, 4);
            action_values[0] = position.x;
            channels.green = 128;
            action_values[1] = position.y;
            channels.blue = 128;
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 2) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            scale.y = scale.x = 0.1f;
        }
        if (sequence == 4) {
            scale.y = scale.x = RandomRange(125) * 0.01f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
            action_values[0] = 5.0f - RandomRange(11);
        }
        if (sequence == 6) {
            scale.y = scale.x = RandomRange(75) * 0.01f + 0.75f;
            rotation.z = static_cast<float>(RandomRange(360));
        }
        if (sequence == 7) {
            collision_limit = 1;
            rotation.z = parameters[0];
            scale.y = scale.x = 0.1f;
            ObjectSetup::StartMotion(*this);
        }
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
        if (sequence == 2 || sequence == 3) {
            ignore_time_stop = 1;
            screen_space = true;
            channels.alpha = 0;
        }
        if (sequence == 4 || sequence == 5) {
            ignore_time_stop = 1;
            screen_space = true;
            channels.alpha = 0;
        }
        if (sequence == 6) {
            ignore_time_stop = 1;
            screen_space = true;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 990:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[] = {0, 0, 1};
            SpawnChild(990, position.x, position.y, direction, 1, args, 3);
        }
        if (sequence == 1) {
            channels.alpha = 0;
        }
        break;
    case 998:
        scale.y = scale.x = 1.5f;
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
        break;
    }
}
