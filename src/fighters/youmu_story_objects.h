#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/object_setup.h"
#include "fighters/youmu_object_motion.h"

#include <cassert>

// Story effects in actions 900, 901, 902, 930 and 999.
namespace youmu_objects {

__forceinline void UpdateBeamBox(Object& object) {
    object.SetExtraBox(0, 10, static_cast<int>(object.scale.x * 330), -10,
                       static_cast<short>(object.parameters[0]), 0, 0);
    object.CheckGraze(0);
    object.CheckCancel(0);
}

// Once the owner gives the signal, the tip fires a second beam towards the
// opponent. Higher difficulties also produce a radial wave from the tip.
__forceinline void FireBeam(Object& object) {
    object.action_data[2] = 1;
    float x = object.position.x + Cos(-object.parameters[0]) * (object.scale.x * 300) * object.direction;
    float y = object.position.y + Sin(-object.parameters[0]) * (object.scale.x * 300);
    float args[] = {-Atan2(object.opponent->position.y + 100 - y,
                           (object.opponent->position.x - x) * object.direction), 2, 1};
    object.Spawn(900, x, y, object.direction, 1, args, 3);
    args[1] = 0.5f;
    args[2] = 4;
    object.Spawn(900, x, y, object.direction, 1, args, 3);
    args[1] = 0.75f;
    args[2] = 4;
    object.Spawn(900, x, y, object.direction, 1, args, 3);

    if (g_Difficulty != 0) {
        object.action_values[1] = static_cast<float>(RandomRange(9));
        float count = g_Difficulty == 1 ? 10.0f : 18.0f;
        float i = 0;
        if (0.0 < count) {
            do {
                args[0] = i * (360 / count) + object.action_values[1];
                args[1] = 5;
                args[2] = 2;
                object.Spawn(900, x, y, object.direction, 1, args, 3);
                ++i;
            } while (i < count);
        }
        args[2] = 3;
        object.Spawn(900, x, y, object.direction, 1, args, 3);
    }
}

// Both beams expand, remain active, then recede. The stationary beam can
// regain its hitbox. Its moving child loses the hitbox on first contact.
template<bool secondary>
__forceinline bool ExtendBeam(Object& object, Youmu* player) {
    object.scale.x += secondary ? 0.1f : 0.01f;
    if (!object.action_data[0]) {
        if (player->hp <= 0) {
            object.action_data[0] = 2;
            return false;
        }
        object.scale.y += secondary ? 0.2f : 0.1f;
        if (object.scale.y >= 1) {
            object.action_data[0] = 1;
            object.scale.y = 1;
            object.collision_limit = 1;
        }
    }
    if (object.action_data[0] == 1) {
        if (object.fighter->hp <= 0 || object.sequence_time >= 90) {
            object.action_data[0] = 2;
            return false;
        }
        UpdateBeamBox(object);
        if (secondary) {
            if (object.collision) {
                object.action_data[0] = 2;
                object.collision_limit = 0;
            }
        } else {
            if (object.collision) {
                ++object.action_data[1];
                if (object.action_data[1] >= 10) {
                    object.action_data[1] = 0;
                    object.collision_limit = 1;
                    object.collision = AttackObject::kNoContact;
                }
            }
            if (!object.action_data[2] && object.fighter->action == 710 &&
                object.fighter->action_data[0] == 1)
                FireBeam(object);
        }
    }
    if (object.action_data[0] == 2) {
        object.collision_limit = 0;
        object.scale.y *= secondary ? 0.99f : 0.98f;
        if (!Fade(object, secondary ? 5 : 15))
            return false;
    }
    if (secondary)
        MovePolar(object);
    return true;
}

__forceinline void UpdateStoryBeam(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        if (!ExtendBeam<false>(object, player))
            return;
        break;
    case 1:
        if (!ExtendBeam<true>(object, player))
            return;
        break;
    case 2:
        if (object.frame == 0) {
            if (player->hp <= 0) {
                object.NextFrame();
                object.collision_limit = 0;
            }
            object.parameters[1] += 0.01f;
            if (object.collision) {
                object.NextFrame();
                object.collision_limit = 0;
            }
            if (OutsideStage(object)) {
                Retire(object);
                return;
            }
            MovePolar(object);
        } else {
            object.scale.y = object.scale.x -= 0.01f;
            if (!FadeBlue(object, 15)) {
                Retire(object);
                return;
            }
        }
        break;
    case 3:
        object.scale.y = object.scale.x *= 0.95f;
        if (!FadeBlue(object, 15)) {
            Retire(object);
            return;
        }
        break;
    case 4:
        object.scale.x += object.parameters[1];
        object.parameters[1] *= 0.95f;
        object.scale.y = object.scale.x;
        if (!FadeBlue(object, 10)) {
            Retire(object);
            return;
        }
        break;
    case 5:
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        object.parameters[1] -= 0.5f;
        if (object.parameters[1] < 0.5f)
            object.parameters[1] = 0.5f;
        object.position.x += object.direction * object.speed.x;
        object.position.y += object.speed.y * 0.25f;
        object.rotation.z += object.action_values[1];
        object.scale.y = object.scale.x += 0.02f;
        if (object.sequence_time >= 0) {
            if (object.channels.alpha > 5)
                object.channels.alpha -= 5;
            else {
                Retire(object);
                return;
            }
        }
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void ChargeBurst(Object& object, Youmu* player) {
    if (object.sequence_time % 2 != 0 || object.action_data[0] >= 8)
        return;

    // Build the four axes first, then fill the diagonals.
    if (object.action_data[0] == 0)
        object.action_values[0] = object.parameters[0] + 90;
    if (object.action_data[0] == 1)
        object.action_values[0] = object.parameters[0] - 90;
    if (object.action_data[0] == 2)
        object.action_values[0] = object.parameters[0];
    if (object.action_data[0] == 3)
        object.action_values[0] = object.parameters[0] + 180;
    if (object.action_data[0] == 4)
        object.action_values[0] = object.parameters[0] + 45;
    if (object.action_data[0] == 5)
        object.action_values[0] = object.parameters[0] + 135;
    if (object.action_data[0] == 6)
        object.action_values[0] = object.parameters[0] - 45;
    if (object.action_data[0] == 7)
        object.action_values[0] = object.parameters[0] - 135;
    if (object.action_data[0] % 2 == 0)
        player->PlayCharacterSound(1);
    float args[] = {object.action_values[0] + 90, 0.5f, 2};
    object.Spawn(901, object.position.x + Cos(-object.action_values[0]) * 100 * object.direction,
                 object.position.y + Sin(-object.action_values[0]) * 100, object.direction, 1, args, 3);
    ++object.action_data[0];
}

template<bool variant>
__forceinline bool BurstReady(Object& object, Youmu* player) {
    if (player->hp <= 0) {
        Retire(object);
        return true;
    }
    ChargeBurst(object, player);
    if (object.sequence_time >= object.parameters[1]) {
        float args[] = {0, 0, 0};
        SpawnAtCenter(object, 901, args);
        for (int i = 0; i < 6; ++i) {
            float spark[] = {static_cast<float>(RandomRange(360)),
                             ObjectSetup::RandomStep(50, 0.1f) + 10, 1};
            SpawnAtCenter(object, 901, spark);
        }
        args[1] = 0.5f;
        args[2] = variant ? 4.0f : 3.0f;
        SpawnAtCenter(object, 901, args);
        args[2] = 1;
        SpawnAtCenter(object, 901, args);
        if (!variant || g_Difficulty == 3) {
            for (int i = 0; i < 4; ++i) {
                float shot[] = {static_cast<float>(RandomRange(360)),
                                ObjectSetup::RandomStep(50, 0.1f) + 5, 7};
                SpawnAtCenter(object, 901, shot);
            }
        }
        object.fighter->PlayCharacterSound(4);
        Retire(object);
        return true;
    }
    return false;
}

__forceinline void StoryBurst(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        object.scale.y = object.scale.x += 0.35f;
        if (!Fade(object, 15))
            return;
        break;
    case 1:
        object.speed.y -= 0.2f;
        object.speed.x *= 0.98f;
        DampenSpin(object.action_values[0], object, 0.95f);
        object.scale.y = object.scale.x += 0.001f;
        if (!Fade(object, 5))
            return;
        Move(object);
        break;
    case 2:
        MovePolar(object);
        object.scale.x += 0.1f;
        object.scale.y *= 0.98f;
        if (object.sequence_time >= 10 && !Fade(object, 20))
            return;
        break;
    case 3:
    case 4:
        object.scale.y = object.scale.x += object.parameters[1];
        object.parameters[1] *= 0.95f;
        object.CheckGraze(0);
        if (!Fade(object, 10))
            return;
        break;
    case 5:
        if (BurstReady<false>(object, player))
            return;
        break;
    case 6:
        if (player->hp <= 0) {
            Retire(object);
            return;
        }
        if (object.sequence_time % object.action_data[1] == 0 &&
            object.action_data[0] < object.action_data[2]) {
            float args[] = {static_cast<float>(RandomRange(360)), 20, 5};
            SpawnAtCenter(object, 901, args);
            ++object.action_data[0];
            if (object.action_data[0] >= object.action_data[2]) {
                Retire(object);
                return;
            }
        }
        object.TurnTowardOpponent(0, 360, 100);
        MovePolar(object);
        break;
    case 7:
        if (object.frame == 0) {
            if (player->hp <= 0) {
                object.NextFrame();
                object.collision_limit = 0;
            }
            object.parameters[1] *= 0.98f;
            if (object.parameters[1] < 1)
                object.parameters[1] = 1;
            if (object.collision) {
                object.NextFrame();
                object.collision_limit = 0;
            }
            if (OutsideStage(object)) {
                Retire(object);
                return;
            }
            MovePolar(object);
        } else {
            object.scale.y = object.scale.x -= 0.01f;
            if (!FadeBlue(object, 15)) {
                Retire(object);
                return;
            }
        }
        break;
    case 8:
        if (BurstReady<true>(object, player))
            return;
        break;
    }
    AdvanceLifetime(object);
}

__forceinline void SpawnColumnTrail(Object& object) {
    if (object.sequence_time % 4 == 0) {
        float args[] = {10.0f - RandomRange(45), 0, 2};
        object.action_values[0] = object.position.y + 20 - RandomRange(40);
        object.Spawn(902, object.position.x + RandomRange(100) - 50, object.action_values[0],
                     object.direction, (object.position.y >= object.action_values[0]) * 2 - 1, args, 3);
    }
    if (object.sequence_time % 5 == 0) {
        float args[] = {0, 0, 4};
        SpawnAtCenter(object, 902, args);
        args[2] = 0;
        object.Spawn(902, object.position.x + 100 - RandomRange(200),
                     object.position.y + RandomRange(200), object.direction, 1, args, 3);
    }
    if (object.sequence_time % 10 == 0) {
        float args[] = {0, RandomRange(15) * 0.01f + 0.2f, 3};
        object.Spawn(902, object.position.x + 100 - RandomRange(200), object.position.y,
                     object.direction, 1, args, 3);
    }
}

__forceinline bool UpdateColumn(Object& object) {
    if (object.action_data[0] % 20 == 0 && (object.sequence == 6 || object.sequence == 7)) {
        float args[] = {0, 0, 9};
        object.Spawn(902, object.position.x + object.direction * 110, object.position.y,
                     object.direction, 1, args, 3);
    }
    ++object.action_data[0];
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (object.collision) {
        ++object.action_data[1];
        if (object.action_data[1] >= 15) {
            object.action_data[1] = 0;
            object.collision_limit = 1;
            object.collision = AttackObject::kNoContact;
        }
    }
    if (object.sequence == 7) {
        if (object.sequence_time % 5 == 0) {
            float args[] = {RandomRange(20) - 90.0f, RandomRange(15) + 20.0f, 10};
            object.Spawn(902, object.position.x + (RandomRange(150) + 25.0f) * object.direction,
                         object.position.y + 50, object.direction, 1, args, 3);
        }
        if (object.sequence_time >= object.parameters[1] || object.fighter->hp <= 0) {
            object.collision_limit = 0;
            object.NextSequence();
            return false;
        }
    }
    return true;
}

__forceinline void StoryColumn(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        object.scale.y = object.scale.x += 0.2f;
        if (object.frame >= 1) {
            if (object.channels.alpha >= 15)
                object.channels.alpha -= 15;
            else {
                Retire(object);
                return;
            }
        }
        break;
    case 1:
        object.speed.y -= 0.1f;
        object.speed.x *= 0.98f;
        DampenSpin(object.action_values[0], object, 0.98f);
        object.scale.y = object.scale.x += 0.001f;
        if (object.sequence_time >= 120 || object.collision_limit <= 0) {
            if (object.channels.alpha >= 5)
                object.channels.alpha -= 5;
            else {
                Retire(object);
                return;
            }
        }
        Move(object);
        break;
    case 2:
        Stretch(object.action_values[0], object);
        object.scale.x *= 0.98f;
        if (object.sequence_time >= 5) {
            if (object.channels.alpha >= 5)
                object.channels.alpha -= 5;
            else {
                Retire(object);
                return;
            }
        }
        break;
    case 3:
        object.scale.x += object.parameters[1];
        object.parameters[1] *= 0.95f;
        object.scale.y *= 0.99f;
        if (object.sequence_time >= 10) {
            if (object.channels.alpha >= 10)
                object.channels.alpha -= 10;
            else {
                Retire(object);
                return;
            }
        }
        break;
    case 4:
        object.CheckGraze(0);
        object.scale.y = object.scale.x += 0.2f;
        if (object.channels.alpha >= 10)
            object.channels.alpha -= 10;
        else {
            Retire(object);
            return;
        }
        break;
    case 5:
        if (player->hp <= 0) {
            Retire(object);
            return;
        }
        SpawnColumnTrail(object);
        MovePolar(object);
        if (object.position.x < -100 || object.position.x > 1380) {
            Retire(object);
            return;
        }
        break;
    case 6:
    case 7:
    case 8:
        if (!UpdateColumn(object))
            return;
        break;
    case 9:
        object.scale.y = object.scale.x += 0.2f;
        if (object.channels.alpha >= 15)
            object.channels.alpha -= 15;
        else {
            Retire(object);
            return;
        }
        break;
    case 10:
        object.speed.y -= 0.4f;
        if (object.speed.y < -3)
            object.speed.y = -3;
        object.speed.x *= 0.99f;
        if (object.action_values[0] > 0 && object.action_values[0] < 0.5f)
            object.action_values[0] = 0.5f;
        if (object.action_values[0] < 0 && object.action_values[0] > -0.5f)
            object.action_values[0] = -0.5f;
        DampenSpin(object.action_values[0], object, 0.98f);
        if (object.sequence_time >= 300 || object.collision_limit <= 0 || player->hp <= 0) {
            object.collision_limit = 0;
            if (object.channels.alpha >= 5)
                object.channels.alpha -= 5;
            else {
                Retire(object);
                return;
            }
        }
        Move(object);
        break;
    }

    AdvanceLifetime(object);
    if (AtStart(object, 9)) {
        Retire(object);
        return;
    }
    if (object.sequence == 0 && !object.frame_time && object.frame == 1) {
        for (int i = 0; i < 3; ++i) {
            float args[] = {-static_cast<float>(RandomRange(90)) - 45,
                            ObjectSetup::RandomStep(70, 0.1f) + 10, 1};
            SpawnAtCenter(object, 902, args);
        }
    }
}

__forceinline bool SplitOrb(Object& object, Youmu* player) {
    if (g_Difficulty && player->split_line_active) {
        assert(g_Difficulty >= 1 && g_Difficulty <= 3);
        // Squared perpendicular distance to the line defined by sequence 1.
        float x = object.position.x - player->split_line_origin.x;
        float y = object.position.y - player->split_line_origin.y;
        if (Square(x) + Square(y) -
            Square(Cos(object.fighter->split_line_angle) * x +
                   Sin(object.fighter->split_line_angle) * y) <= 2500) {
            float count;
            switch (g_Difficulty) {
            case 1:
                count = 3;
                break;
            case 2:
                count = 5;
                break;
            case 3:
                count = 7;
                break;
            }
            float args[] = {0, 0, 4};
            SpawnAtCenter(object, 930, args);
            int i = 0;
            if (0.0 < count) {
                do {
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(20) * 0.1f + 3;
                    args[2] = 2;
                    SpawnAtCenter(object, 930, args);
                    ++i;
                } while (i < count);
            }
            Retire(object);
            return true;
        }
    }
    return false;
}

__forceinline bool FadeOrb(Object& object) {
    object.collision_limit = 0;
    object.scale.y = object.scale.x *= 0.95f;
    object.speed.y = object.speed.x = 0;
    return Fade(object, 5);
}

__forceinline bool MoveOrb(Object& object) {
    if (object.position.x < -100 || object.position.x > 1380 ||
        object.position.y < -200 || object.position.y > 1000) {
        Retire(object);
        return false;
    }
    Move(object);
    return true;
}

// Changing sequence, advancing a frame or retiring consumes this tick.
// A disappearing line still needs its alpha step before normal animation.
enum SplitStep { kSplitDone, kSplitAdvance, kSplitFadeLine };

__forceinline SplitStep StorySplit(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
        if (!object.action_data[0]) {
            if (player->hp <= 0) {
                object.action_data[0] = 1;
                return kSplitDone;
            }
            object.scale.x += 0.2f;
            object.scale.y += 0.005f;
            if (object.sequence_time >= 60) {
                float args[] = {object.rotation.z, 0, 6};
                SpawnAtCenter(object, 930, args);
                object.fighter->PlayCharacterSound(51);
                object.scale.y = 3;
                object.collision_limit = 1;
                object.NextSequence();
                return kSplitDone;
            }
        } else {
            object.scale.y *= 0.99f;
            return kSplitFadeLine;
        }
        break;
    case 1:
        object.speed.y *= 0.9f;
        object.speed.x *= 0.98f;
        if (object.sequence_time < 10 && player->hp > 0) {
            player->split_line_active = true;
            object.fighter->split_line_origin.x = object.position.x;
            object.fighter->split_line_origin.y = object.position.y;
            object.fighter->split_line_angle = object.rotation.z;
        } else {
            player->split_line_active = false;
            return kSplitFadeLine;
        }
        break;
    case 2:
        if (object.frame == 0) {
            if (object.sequence_time >= 300 || object.collision_limit <= 0 || player->hp <= 0) {
                object.NextFrame();
                object.collision_limit = 0;
                return kSplitDone;
            }
        } else if (!FadeOrb(object)) {
            return kSplitDone;
        }
        if (!MoveOrb(object))
            return kSplitDone;
        break;
    case 3:
        if (!object.action_data[0]) {
            if (SplitOrb(object, player))
                return kSplitDone;
            if (object.sequence_time >= 300 || object.collision_limit <= 0 || object.fighter->hp <= 0) {
                float args[] = {0, 0, 4};
                SpawnAtCenter(object, 930, args);
                object.action_data[0] = 1;
                object.scale.y = object.scale.x = 2;
            }
        } else if (!FadeOrb(object)) {
            return kSplitDone;
        }
        if (!MoveOrb(object))
            return kSplitDone;
        break;
    case 4:
        object.scale.y = object.scale.x += 0.2f;
        if (!Fade(object, 10))
            return kSplitDone;
        break;
    case 6:
        object.scale.x += 0.5f;
        Stretch(object.action_values[0], object);
        // The early time test applies even when the sprite is fully opaque.
        if (object.channels.alpha < 5 || object.sequence_time < 15) {
            Retire(object);
            return kSplitDone;
        }
        object.channels.alpha -= 5;
        break;
    case 7:
        object.scale.y = object.scale.x += 0.2f;
        if (object.channels.alpha >= 15)
            object.channels.alpha -= 15;
        else {
            Retire(object);
            return kSplitDone;
        }
        break;
    }
    return kSplitAdvance;
}

__forceinline void UpdateEntrance(Object& object, Youmu* player) {
    switch (object.sequence) {
    case 0:
    case 1:
    case 2:
        player->position.x = object.position.x;
        if (object.position.x > 1480 || object.position.x < -200) {
            Retire(object);
            return;
        }
        if (object.sequence >= 1)
            object.speed.y -= object.gravity.y;
        break;
    case 3:
        object.speed.y -= 0.1f;
        if (object.position.y + object.speed.y <= object.GroundHeight()) {
            object.fighter->unknown_86c[0] = 1;
            object.position.y = object.GroundHeight();
            object.gravity.y = object.speed.y = object.speed.x = 0;
            object.SetSequence(4);
            return;
        }
        break;
    case 5:
        if (player->unknown_86c[1] == 1) {
            object.NextSequence();
            object.direction = 1;
            return;
        }
        break;
    case 6:
    case 7:
        if (object.sequence >= 7)
            object.speed.y -= object.gravity.y;
        break;
    }
    Move(object);
    AdvanceLifetime(object);
    if (AtStart(object, 1)) {
        object.speed.x = 17.5f;
        object.speed.y = 15;
        object.gravity.y = 0.2f;
    }
    if (AtStart(object, 7)) {
        object.speed.x = 10;
        object.speed.y = 14;
        object.gravity.y = 0.05f;
    }
}

} // namespace youmu_objects
