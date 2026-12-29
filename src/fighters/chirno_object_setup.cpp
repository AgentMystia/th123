#include "fighters/chirno.h"
#include "fighters/object_setup.h"
#include "core/math.h"

namespace {

typedef ChirnoObject Object;

// Bind the two parameter slots separately. Taking them by reference also
// preserves VC8's operand order for the ellipse radii in action 856.
__forceinline void StartMotion(Object& object) {
    const float& angle = object.parameters[0];
    const float& speed = object.parameters[1];
    object.SetVelocity(angle, speed);
}

// A cloud chooses its rotation and spin before its size. Moving fragments
// consume one extra random value for the animation delay.
__forceinline void StartFlake(Object& object, int spread, float offset, int sizes, float base) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(spread) - offset;
    object.scale.y = object.scale.x = RandomRange(sizes) * 0.01f + base;
}

__forceinline void StartFragment(Object& object, int sizes, float base, int spread = 12) {
    StartMotion(object);
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.action_values[0] = RandomRange(spread) - spread / 2.0f;
    object.action_data[0] = static_cast<short>(RandomRange(10));
    object.scale.y = object.scale.x = RandomRange(sizes) * 0.01f + base;
}

__forceinline void SpawnFlakes(Object& object, short id, int count, int speeds,
                               float speed, float sequence) {
    for (int i = 0; i < count; ++i) {
        float args[] = {static_cast<float>(RandomRange(360)),
                        RandomRange(speeds) + speed, sequence};
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartShot(Object& object) {
    object.collision_limit = 1;
    object.scale.y = object.scale.x = RandomRange(20) * 0.01f + 0.9f;
    object.rotation.z = object.parameters[0];
}

__forceinline void StartShotFlakes(Object& object) {
    if (object.sequence == 2) {
        StartFlake(object, 10, 5, 40, 0.8f);
    }
    if (object.sequence == 3) {
        StartFlake(object, 6, 3, 60, 0.7f);
    }
    if (object.sequence == 4 || object.sequence == 5) {
        StartFragment(object, 40, 0.8f);
    }
    if (object.sequence == 6) {
        StartFlake(object, 6, 3, 60, 0.7f);
    }
}

__forceinline void StartCrystal(Object& object, float base) {
    if (object.sequence == 1 || object.sequence == 2) {
        object.scale.y = object.scale.x = 0;
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(4) - 2.0f;
        object.action_values[1] = RandomRange(15) * 0.1f + base;
    }
}

__forceinline void StartCrystalFlakes(Object& object) {
    StartCrystal(object, 0.5f);
    if (object.sequence == 3) {
        StartFlake(object, 10, 5, 40, 0.8f);
    }
    if (object.sequence == 4) {
        StartFlake(object, 6, 3, 60, 0.7f);
    }
}

__forceinline void StartDirectedShot(Object& object) {
    object.rotation.z = object.parameters[0];
    StartMotion(object);
    object.collision_limit = 1;
}

__forceinline void StartSpray(Object& object, short id, bool attach) {
    float args[3];
    for (int i = 0; i < 3; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 5.0f;
        args[2] = 3;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (attach) {
        // Keep the angle and speed from the last piece.
        args[2] = 0;
        object.SpawnChild(id, object.position.x, object.position.y, object.direction, -1, args, 3);
    } else {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(5) + 4.0f;
        args[2] = 2;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void SpawnRing(Object& object, short id) {
    for (int angle = 0; angle < 360; angle += 60) {
        float args[] = {static_cast<float>(RandomRange(40)) + angle,
                        RandomRange(10) + 5.0f, 3};
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StartIcePieces(Object& object, bool ignore_stop) {
    if (object.sequence == 2) {
        if (ignore_stop) {
            object.ignore_time_stop = 1;
        }
        StartFlake(object, 6, 3, 60, 0.7f);
    }
    if (object.sequence == 3) {
        if (ignore_stop) {
            object.ignore_time_stop = 1;
        }
        StartMotion(object);
        StartFlake(object, 12, 6, 80, 0.8f);
    }
}

__forceinline void StartIce(Object& object, short id, bool ignore_stop = false) {
    if (object.sequence == 0) {
        if (ignore_stop) {
            object.ignore_time_stop = 1;
        }
        object.action_values[0] = 0.5f;
    }
    if (object.sequence == 1) {
        if (ignore_stop) {
            object.ignore_time_stop = 1;
        }
        StartSpray(object, id, false);
    }
    StartIcePieces(object, ignore_stop);
    if (object.sequence == 4) {
        SpawnRing(object, id);
    }
}

__forceinline void StartIceFragments(Object& object, int sizes = 80, float base = 0.8f) {
    if (object.sequence == 8 || object.sequence == 9) {
        StartFragment(object, sizes, base);
    }
}

__forceinline void StartIcicle(Object& object, float height, bool horizontal = false) {
    object.collision_limit = 0;
    object.SetMask(995);
    object.mask->scale.y = object.mask->scale.x = 10;
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.position.y + height;
    object.mask->direction = object.direction;
    if (horizontal) {
        object.rotation.z = object.parameters[0];
        object.scale.x = RandomRange(20) * 0.01f + 0.8f;
        object.scale.y = object.scale.x * 0.5f;
    } else {
        object.rotation.z = object.parameters[0] + 90;
        object.scale.y = object.scale.x = RandomRange(20) * 0.01f + 0.8f;
    }
}

__forceinline void StartBeam(Object& object, short id, float height, char limit) {
    object.SetRect(0, 0, 0, 256);
    object.scale.x = 1;
    object.scale.y = height;
    object.collision_limit = limit;
    float args[] = {0, 0, 1};
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void StartWall(Object& object) {
    if (object.sequence == 5 || object.sequence == 6) {
        object.collision_limit = 0;
    }
    StartIceFragments(object, 100, 1);
}

__forceinline void StartChips(Object& object) {
    if (object.sequence == 1 || object.sequence == 2) {
        object.action_values[0] = RandomRange(11) - 5.0f;
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = RandomRange(6) * 0.1f + 0.8f;
        StartMotion(object);
    }
    if (object.sequence == 3) {
        object.action_values[0] = RandomRange(5) - 2.0f;
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
    }
    if (object.sequence == 4) {
        object.action_values[0] = RandomRange(11) - 5.0f;
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = RandomRange(3) * 0.1f + 0.9f;
    }
}

__forceinline void StartMist(Object& object) {
    if (object.sequence == 1) {
        object.action_values[0] = RandomRange(40) + 10.0f;
        object.position.x = object.fighter->position.x +
            object.direction * (Cos(-object.parameters[0]) * object.action_values[0] + 58);
        object.position.y = object.fighter->position.y + 107 +
            Sin(-object.parameters[0]) * object.action_values[0];
        float args[] = {0, 0, 2};
        object.Spawn(848, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence == 3) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(4) - 2.0f;
    }
    if (object.sequence == 5) {
        object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(20) * 0.1f - 1;
    }
    if (object.sequence == 6) {
        object.scale.y = object.scale.x = RandomRange(100) * 0.01f + 0.5f;
        SpawnFlakes(object, 848, 4, 8, 8, 3);
        SpawnFlakes(object, 848, 2, 4, 4, 5);
    }
    if (object.sequence == 7) {
        object.scale.y = object.scale.x = 0.1f;
    }
}

__forceinline void StartFan(Object& object, short id) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0) {
        object.channels.alpha = 128;
    }
    if (object.sequence == 1) {
        StartSpray(object, id, true);
    }
    StartIcePieces(object, false);
    if (object.sequence == 4) {
        SpawnRing(object, id);
    }
    if (object.sequence == 5) {
        StartMotion(object);
        object.speed.y *= 0.5f;
        object.rotation.z = -Atan2(object.speed.y, object.speed.x);
        float width = Cos(-object.parameters[0]);
        if (width < 0) {
            width = -width;
        }
        object.scale.y = object.scale.x = 0.5f + width * 0.5f;
        object.collision_limit = 1;
    }
    StartIceFragments(object);
    if (object.sequence == 10 || object.sequence == 11) {
        StartFragment(object, 80, 0.8f);
    }
}

__forceinline void PlaceOnEllipse(Object& object) {
    if (object.linked_parent) {
        object.position.x = object.linked_parent->position.x +
            object.linked_parent->scale.x * object.parameters[1] *
            Cos(-object.parameters[0]) * object.direction;
        object.position.y = object.linked_parent->position.y +
            object.linked_parent->scale.y * object.parameters[1] * Sin(-object.parameters[0]);
    }
}

__forceinline void StartEllipse(Object& object) {
    if (object.sequence == 0) {
        object.collision_limit = 1;
        object.scale.x = 1;
        object.scale.y = 0.25f;
    }
    if (object.sequence == 1) {
        PlaceOnEllipse(object);
        object.action_values[0] = RandomRange(50) * 0.1f + 6;
        object.action_values[1] = RandomRange(10) * 0.1f + 0.5f;
    }
    StartIcePieces(object, false);
    if (object.sequence == 4) {
        SpawnRing(object, 852);
    }
    if (object.sequence == 7) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.rotation.y = RandomRange(20) - 10.0f;
        object.rotation.x = RandomRange(20) + 65.0f;
        if (object.linked_parent) {
            object.scale.y = object.scale.x = (RandomRange(25) * 0.01f + 1) *
                                               object.linked_parent->scale.x;
        }
    }
    StartIceFragments(object);
    if (object.sequence == 10 || object.sequence == 11) {
        PlaceOnEllipse(object);
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(30) * 0.1f + 5;
        object.action_values[1] = RandomRange(10) * 0.1f + 0.5f;
        object.action_values[2] = 6.0f - RandomRange(13);
    }
}

__forceinline void StartStory(Object& object, short id) {
    ObjectSetup::SelectSequence(object);
    if (object.sequence == 0 || object.sequence == 14) {
        object.action_values[0] = 0.5f;
    }
    if (object.sequence == 1) {
        StartSpray(object, id, false);
    }
    StartIcePieces(object, false);
    if (object.sequence == 4) {
        SpawnRing(object, id);
    }
    if (object.sequence == 5 || object.sequence == 6 || object.sequence == 7) {
        StartDirectedShot(object);
    }
    if (object.sequence == 8 || object.sequence == 9 ||
        (id == 910 && (object.sequence == 16 || object.sequence == 17))) {
        StartFragment(object, 80, 0.8f);
    }
    if (object.sequence >= 10 && object.sequence <= 13) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.action_values[0] = RandomRange(12) - 6.0f;
        object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 0.5f;
    }
    if (id == 910 && object.sequence == 15) {
        object.rotation.z = static_cast<float>(RandomRange(360));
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

void ChirnoObject::InitializeAction() {
    ObjectSetup::ResetActionState(*this);
    switch (action) {
    case 800:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0 || sequence == 7) {
            StartShot(*this);
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            SpawnFlakes(*this, 800, 6, 5, 2, 2);
            SpawnFlakes(*this, 800, 6, 12, 6, 6);
        }
        StartShotFlakes(*this);
        break;
    case 801:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 6;
            rotation.z = parameters[0];
        }
        if (sequence == 1) {
            scale.y = scale.x = 0.1f;
            rotation.x = parameters[0];
            rotation.y = 70;
        }
        StartShotFlakes(*this);
        break;
    case 802:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartShot(*this);
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        StartShotFlakes(*this);
        if (sequence == 7) {
            StartMotion(*this);
        }
        break;
    case 803:
        center.x = -40;
        collision_limit = 10;
        break;
    case 804:
        collision_limit = 1;
        break;
    case 805:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 3;
            StartMotion(*this);
        }
        StartCrystalFlakes(*this);
        break;
    case 806:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartMotion(*this);
        }
        StartCrystal(*this, 1);
        if (sequence == 3) {
            collision_limit = 1;
            StartFlake(*this, 10, 5, 40, 0.8f);
        }
        if (sequence == 4) {
            StartFlake(*this, 6, 3, 60, 0.7f);
        }
        if (sequence == 6 || sequence == 7) {
            StartFragment(*this, 80, 0.8f);
        }
        break;
    case 807:
    case 808:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        StartCrystal(*this, 1);
        if (sequence == 3) {
            StartFlake(*this, 10, 5, 60, 0.7f);
        }
        if (sequence == 4) {
            StartFlake(*this, 6, 3, 60, 0.7f);
        }
        if (sequence == 6 || sequence == 7) {
            StartFragment(*this, 80, 0.8f);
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
        StartIce(*this, 810);
        if (sequence == 5) {
            StartDirectedShot(*this);
        }
        StartIceFragments(*this);
        break;
    case 811:
        skill_index = 4;
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        if (sequence == 5) {
            StartIcicle(*this, 120);
        }
        if (sequence == 6) {
            StartIcicle(*this, 240);
        }
        StartIceFragments(*this);
        if (sequence == 11) {
            collision_limit = 1;
        }
        break;
    case 812:
        skill_index = 8;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            action_values[0] = 300;
            if (fighter->skill_levels[8] >= 2) {
                action_values[0] = 450;
            }
            if (fighter->skill_levels[8] >= 4) {
                action_values[0] = 600;
            }
            StartBeam(*this, 812, 1, 1);
        }
        break;
    case 815:
        skill_index = 1;
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        if (sequence == 5 || sequence == 6) {
            collision_limit = 0;
            hp = 800;
            if (fighter->skill_levels[1] >= 1) {
                hp = 1300;
            }
            if (fighter->skill_levels[1] >= 2) {
                hp = 1450;
            }
            if (fighter->skill_levels[1] >= 3) {
                hp = 1600;
            }
            if (fighter->skill_levels[1] >= 4) {
                hp = 1800;
            }
        }
        StartIceFragments(*this, 100, 1);
        break;
    case 816:
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        StartWall(*this);
        break;
    case 817:
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        StartWall(*this);
        break;
    case 820:
        skill_index = 2;
        collision_limit = 1;
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        if (sequence == 5) {
            if (fighter->skill_levels[2] >= 2) {
                SetFrame(1);
            }
            if (fighter->skill_levels[2] >= 4) {
                SetFrame(2);
            }
            collision_limit = 0;
            scale.y = scale.x = 0.25f;
        }
        if (sequence == 6) {
            collision_limit = 1;
            rotation.z = static_cast<float>(RandomRange(360));
            StartMotion(*this);
        }
        StartIceFragments(*this, 125, 0.25f);
        if (sequence == 11) {
            collision_limit = 1;
            SetMask(995);
            mask->scale.y = mask->scale.x = 10;
            mask->position.x = position.x;
            mask->position.y = GroundHeight();
            mask->direction = direction;
            scale.y = scale.x = RandomRange(20) * 0.01f + 0.8f;
        }
        break;
    case 821:
        skill_index = 6;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartMotion(*this);
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
        }
        if (sequence == 2) {
            scale.y = scale.x = 0.1f;
            rotation.z = parameters[0];
        }
        if (sequence == 3) {
            StartDirectedShot(*this);
        }
        if (sequence == 4 || sequence == 5) {
            StartFragment(*this, 80, 0.8f, 20);
        }
        if (sequence == 6) {
            StartFlake(*this, 6, 3, 60, 0.7f);
        }
        break;
    case 822:
        skill_index = 10;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
            StartMotion(*this);
        }
        if (sequence == 1) {
            StartSpray(*this, 810, false);
        }
        StartIcePieces(*this, false);
        if (sequence == 5) {
            speed.y = 4;
            SpawnRing(*this, 810);
            opponent->SetAction(102);
            opponent->Stop();
        }
        if (sequence == 6) {
            collision_limit = 1;
            rotation.z = static_cast<float>(RandomRange(360));
            StartMotion(*this);
        }
        StartIceFragments(*this, 125, 0.25f);
        break;
    case 825:
        skill_index = 3;
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        StartCrystalFlakes(*this);
        break;
    case 826:
        skill_index = 7;
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        if (sequence == 5) {
            StartIcicle(*this, 120);
        }
        if (sequence == 6) {
            StartIcicle(*this, 120, true);
        }
        StartIceFragments(*this);
        if (sequence == 11) {
            collision_limit = 1;
        }
        break;
    case 827:
        skill_index = 11;
        ObjectSetup::SelectSequence(*this);
        StartChips(*this);
        break;
    case 848:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        StartMist(*this);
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
        StartIce(*this, 850, true);
        if (sequence == 5) {
            StartDirectedShot(*this);
        }
        StartIceFragments(*this);
        break;
    case 851:
        ObjectSetup::SelectSequence(*this);
        StartIce(*this, 810);
        if (sequence == 5) {
            StartIcicle(*this, 120);
        }
        if (sequence == 6) {
            StartIcicle(*this, 240);
        }
        StartIceFragments(*this);
        if (sequence == 10) {
            collision_limit = 1;
        }
        if (sequence >= 11 && sequence <= 14) {
            scale.y = scale.x = 0.1f;
        }
        break;
    case 852:
        StartFan(*this, 852);
        break;
    case 853:
        break;
    case 854:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            ignore_time_stop = 1;
            scale.y = scale.x = 0;
        }
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
        }
        StartIcePieces(*this, false);
        if (sequence == 4) {
            rotation.z = parameters[0];
            collision_limit = 1;
            action_values[0] = 0.2f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 0.8f;
            float args[] = {parameters[0], 0, 15};
            SpawnChild(854, position.x, position.y, direction, 1, args, 3);
        }
        StartIceFragments(*this);
        if (sequence == 10 || sequence == 11) {
            StartFragment(*this, 80, 0.8f);
        }
        if (sequence == 12) {
            collision_limit = 1;
        }
        if (sequence == 14) {
            screen_space = true;
        }
        if (sequence == 15) {
            rotation.z = parameters[0];
            action_values[0] = 0.2f;
            scale.y = scale.x = RandomRange(5) * 0.1f + 1;
            SetHue(RandomRange(360));
        }
        break;
    case 855:
        StartFan(*this, 855);
        break;
    case 856:
        ObjectSetup::SelectSequence(*this);
        StartEllipse(*this);
        break;
    case 857:
        ObjectSetup::SelectSequence(*this);
        StartChips(*this);
        break;
    case 858:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            collision_limit = 1;
        }
        StartChips(*this);
        break;
    case 860:
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            channels.alpha = 0;
        }
        if (sequence == 1) {
            StartSpray(*this, 810, false);
        }
        StartIcePieces(*this, false);
        if (sequence == 4) {
            collision_limit = 1;
        }
        StartWall(*this);
        break;
    case 863:
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            StartBeam(*this, 863, 1.5f, 15);
        }
        break;
    case 900:
        StartStory(*this, 900);
        break;
    case 910:
        StartStory(*this, 910);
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
        StartMotion(*this);
        scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        break;
    case 989:
        collision_limit = 1;
        rotation.z = parameters[0];
        ObjectSetup::SelectSequence(*this);
        if (sequence == 0) {
            float args[] = {0, 0, 1};
            SpawnChild(989, position.x, position.y, direction, 1, args, 3);
            channels.blue = channels.green = channels.red = 0;
        }
        if (sequence == 1) {
            channels.alpha = 0;
        }
        break;
    case 980:
        InitializeParticles();
        break;
    case 990:
        ObjectSetup::SelectSequence(*this);
        break;
    case 998:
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
