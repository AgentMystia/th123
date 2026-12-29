#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/youmu_object_motion.h"

#include <cassert>

// The companion and its attacks in action 899.
namespace youmu_objects {

// The companion leaves a puff at each ten-degree step of its idle pulse.
__forceinline void Pulse(Object& object) {
    object.action_data[0] += 2;
    if (object.action_data[0] >= 360)
        object.action_data[0] -= 360;
    object.scale.y = object.scale.x = Sin(static_cast<float>(object.action_data[0])) * 0.2f + 1;
    if (object.action_data[0] % 10 == 0) {
        float args[] = {0, 0, 1};
        object.Spawn(899, object.position.x + (RandomRange(50) - 25.0f),
                     object.position.y + (RandomRange(50) - 25.0f), object.direction, -1, args, 3);
    }
}

__forceinline void TrackCompanion(Object& object, Character* target, float rate) {
    if (object.direction == 1)
        object.speed.x = (target->position.x - 100 - object.position.x) * rate;
    if (object.direction == -1)
        object.speed.x = (target->position.x + 100 - object.position.x) * -rate;
    object.speed.y = (target->position.y + 200 - object.position.y) * rate;
}

__forceinline void AimCompanion(Object& object, float speed) {
    object.parameters[0] = -Atan2(object.opponent->position.y - object.position.y + 100,
                                 (object.opponent->position.x - object.position.x) * object.direction);
    if (object.parameters[0] > 10)
        object.parameters[0] = 10;
    if (object.parameters[0] < -10)
        object.parameters[0] = -10;
    object.parameters[1] = speed;
}

__forceinline void StartVolley(Object& object, short sequence) {
    object.hp = 0;
    object.fighter->companion_command = 0;
    object.SetSequence(sequence);
    object.action_data[0] = 0;
    object.fighter->PlayCharacterSound(1);
}

__forceinline void StartFan(Object& object, short reverse) {
    object.hp = 0;
    object.fighter->companion_command = 0;
    object.SetSequence(10);
    object.action_data[0] = 0;
    object.action_values[0] = 0;
    object.fighter->PlayCharacterSound(1);
    object.action_data[4] = reverse;
}

// A command starts the new sequence immediately and skips the idle move.
__forceinline bool CompanionIdle(Object& object) {
    object.channels.alpha = object.fighter->channels.alpha;
    object.skill_index = -1;
    object.fighter->companion_busy = false;
    object.direction = object.fighter->direction;
    if (object.fighter->action == 720 &&
        (object.fighter->sequence == 1 || object.fighter->sequence == 2)) {
        object.speed.x += 1.5f;
        object.speed.y = 0;
        if (object.position.x > 1380 || object.position.x < -100)
            object.speed.x = 0;
    } else if (!object.fighter->companion_delay) {
        TrackCompanion(object, object.fighter, 0.025f);
    } else {
        if (object.direction == 1)
            object.speed.x = (object.opponent->position.x - 100 - object.position.x) * 0.05f;
        if (object.direction == -1)
            object.speed.x = (object.opponent->position.x + 100 - object.position.x) * -0.05f;
        object.speed.y = (object.opponent->position.y + 200 - object.position.y) * 0.05f;
    }
    Pulse(object);

    if (object.fighter->companion_command == 1) {
        StartVolley(object, 2);
        return false;
    }
    if (object.fighter->companion_command == 2) {
        object.hp = 0;
        object.collision = AttackObject::kNoContact;
        object.layer = 1;
        object.collision_limit = 1;
        AimCompanion(object, 40);
        object.fighter->companion_command = 0;
        object.SetSequence(3);
        object.skill_index = -1;
        object.action_data[0] = 0;
        object.fighter->PlayCharacterSound(2);
        return false;
    }
    if (object.fighter->companion_command == 3) {
        StartVolley(object, 5);
        return false;
    }
    if (object.fighter->companion_command == 4) {
        object.hp = 0;
        object.fighter->companion_command = 0;
        object.layer = 1;
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
        object.action_data[0] = 0;
        AimCompanion(object, 30);
        object.SetSequence(8);
        object.skill_index = 3;
        object.action_data[0] = 0;
        object.fighter->PlayCharacterSound(2);
        return false;
    }
    if (object.fighter->companion_command == 7) {
        object.hp = 0;
        object.fighter->companion_command = 0;
        object.layer = 1;
        object.action_data[0] = 1;
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
        AimCompanion(object, 40);
        object.SetSequence(8);
        object.skill_index = 3;
        object.action_data[0] = 0;
        object.fighter->PlayCharacterSound(2);
        return false;
    }
    if (object.fighter->companion_command == 5) {
        StartVolley(object, 9);
        return false;
    }
    if (object.fighter->companion_command == 6) {
        StartFan(object, 0);
        return false;
    }
    if (object.fighter->companion_command == 8) {
        StartFan(object, 1);
        return false;
    }
    if (object.fighter->companion_command == 10) {
        object.SetSequence(11);
        object.action_data[0] = 0;
        return false;
    }
    return true;
}

__forceinline void CompanionBusy(Object& object) {
    object.fighter->companion_command = 0;
    object.fighter->companion_busy = true;
}

__forceinline void PrepareVolley(Object& object) {
    CompanionBusy(object);
    object.speed.x *= 0.5f;
    object.speed.y *= 0.5f;
}

__forceinline bool FinishVolley(Object& object, int duration) {
    if ((object.fighter->action > 49 && object.fighter->action < 150) ||
        object.sequence_time >= duration) {
        object.fighter->companion_busy = false;
        object.SetSequence(0);
        object.action_data[0] = 0;
        return true;
    }
    return false;
}

__forceinline void SpawnCompanionShot(Object& object, const float (&args)[4]) {
    object.Spawn(801, object.position.x + Cos(-args[0]) * 50 * object.direction,
                 object.position.y + Sin(-args[0]) * 50, object.direction, 1, args, 4);
}

__forceinline void PairedVolley(Object& object, int start, int step, float duration) {
    PrepareVolley(object);
    if (object.sequence_time >= start && object.sequence_time % 5 == 0 &&
        object.action_data[0] <= 10) {
        object.fighter->PlayCharacterSound(0);
        float args[] = {static_cast<float>(object.action_data[0] * step), 0, 1, duration};
        SpawnCompanionShot(object, args);
        args[0] = object.action_data[0] * step + 180.0f;
        SpawnCompanionShot(object, args);
        ++object.action_data[0];
    }
}

__forceinline void StopCompanion(Object& object) {
    object.speed.y = object.speed.x = 0;
    object.SetSequence(0);
    object.layer = -1;
    object.fighter->companion_busy = false;
}

__forceinline void FollowEcho(Object& object) {
    CompanionBusy(object);
    if (object.fighter->echo_time > 0) {
        object.render_mode = kGrayscale;
        object.ApplyPose(10);
        return;
    }
    object.fighter->companion_busy = false;
    object.ignore_time_stop = 0;
    object.render_mode = kNormal;
    object.channels.alpha = 255;
    object.SetSequence(0);
    object.action_data[0] = 0;
}

__forceinline void ChargeTrail(Object& object) {
    float args[] = {object.parameters[1], 0, 1};
    SpawnAtCenter(object, 813, args);
    if (object.sequence_time % 2 == 0) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = 0;
        args[2] = 0;
        object.Spawn(813, object.position.x + 50 - RandomRange(100),
                     object.position.y + 50 - RandomRange(100), object.direction, 1, args, 3);
    }
}

template<bool reinforced>
__forceinline bool ChargeActive(Object& object) {
    if (object.sequence_time >= 14 || object.position.x > 1380 || object.position.x < -100 ||
        object.hp <= (reinforced ? -1 - 150 * object.fighter->skill_levels[3] : -1) ||
        object.fighter->IsHit()) {
        object.parameters[1] -= 4;
        if (object.parameters[1] <= 0) {
            StopCompanion(object);
            return false;
        }
    } else {
        ChargeTrail(object);
    }
    return true;
}

__forceinline bool SkillCharge(Object& object) {
    object.fighter->companion_command = 0;
    object.CheckGraze(0);
    if (object.collision == AttackObject::kHitContact)
        object.fighter->companion_delay = (object.fighter->skill_levels[3] + 6) * 30;
    if (!object.action_data[0]) {
        if (!ChargeActive<false>(object))
            return false;
    }
    if (object.action_data[0] == 1) {
        if (!ChargeActive<true>(object))
            return false;
    }
    return true;
}

__forceinline void OrbitVolley(Object& object) {
    PrepareVolley(object);
    if (object.sequence_time >= 10) {
        object.speed.y = object.speed.x = 0;
        if (object.action_data[0] <= 4) {
            if (object.sequence_time % 7 == 0) {
                float args[] = {static_cast<float>(object.action_data[0] * 20),
                                object.fighter->skill_levels[7] * 0.05f + 0.4f, 0};
                SpawnAtCenter(object, 818, args);
                ++object.action_data[0];
            }
            if (object.sequence_time % 10 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), 0, 1};
                SpawnAtCenter(object, 818, args);
            }
            if (object.sequence_time % 2 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), RandomRange(60) * 0.1f + 10, 2};
                SpawnAtCenter(object, 818, args);
            }
        }
    }
}

__forceinline void FanVolley(Object& object) {
    PrepareVolley(object);
    if (object.sequence_time >= 5) {
        object.speed.y = object.speed.x = 0;
        int last;
        if (object.fighter->skill_levels[11] <= 3)
            last = 3;
        if (object.fighter->skill_levels[11] <= 1)
            last = 2;
        if (object.fighter->skill_levels[11] >= 4)
            last = 4;
        if (object.action_data[0] <= last && object.sequence_time % 7 == 0) {
            float args[3];
            if (!object.action_data[4])
                args[0] = 30 - object.action_values[0];
            else
                args[0] = static_cast<float>(30.0f - last * 10.0f) + object.action_values[0];
            args[1] = 15;
            args[2] = 5;
            if (object.fighter->skill_levels[11] >= 3)
                args[2] = 0;
            SpawnAtCenter(object, 823, args);
            ++object.action_data[0];
            object.action_values[0] += 10;
            object.fighter->PlayCharacterSound(0);
        }
    }
}

__forceinline void LimitSpeed(Object& object) {
    if (object.speed.x > 30)
        object.speed.x = 30;
    if (object.speed.x < -30)
        object.speed.x = -30;
    if (object.speed.y > 30)
        object.speed.y = 30;
    if (object.speed.y < -30)
        object.speed.y = -30;
}

__forceinline bool CheckStory(Object& object) {
    if (object.fighter->action == 740)
        return true;
    object.fighter->companion_command = 0;
    object.SetSequence(0);
    return false;
}

// All four story difficulties emit a nonempty ring. Its last angle and
// speed are carried forward to the central flash when only args[2] changes.
__forceinline void StoryRing(Object& object) {
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    float count;
    int interval;
    switch (g_Difficulty) {
    case 3:
        count = 20;
        interval = 90;
        break;
    case 2:
        count = 16;
        interval = 90;
        break;
    case 1:
        count = 12;
        interval = 120;
        break;
    case 0:
        count = 8;
        interval = 150;
        break;
    }
    if (object.sequence_time % interval == 0) {
        float args[3];
        float i = 0;
        if (0.0 < count) {
            do {
                args[0] = i * 360 / count;
                args[1] = RandomRange(15) * 0.1f + 3;
                args[2] = 3;
                SpawnAtCenter(object, 930, args);
                ++i;
            } while (i < count);
        }
        args[2] = 7;
        SpawnAtCenter(object, 930, args);
        object.fighter->PlayCharacterSound(1);
    }
    int delay;
    switch (g_Difficulty) {
    case 3:
        delay = 120;
        break;
    case 2:
        delay = 120;
        break;
    case 1:
        delay = 120;
        break;
    case 0:
        delay = 180;
        break;
    }
    if (object.sequence_time % delay == 0) {
        float args[] = {RandomRange(80) - 40.0f, 0, 0};
        object.Spawn(930, object.opponent->position.x, object.opponent->position.y + 100,
                     object.direction, 1, args, 3);
        object.fighter->PlayCharacterSound(50);
    }
}

// Object 899 alternates between following the fighter, carrying out a
// command and replaying the pose history. Sequence changes can consume the
// tick before either movement or animation advances.
__forceinline void UpdateCompanion(Object& object, Youmu* player) {
    object.opponent = player->opponent;
    if (object.sequence != 1 && object.sequence != 4 && object.sequence != 6 &&
        object.sequence != 7 && (object.fighter->action == 602 || object.fighter->action == 605)) {
        object.hp = 0;
        object.fighter->companion_command = 0;
        object.SetSequence(6);
        object.action_data[0] = 0;
        object.ignore_time_stop = 1;
        return;
    }
    switch (object.sequence) {
    case 0:
        if (!CompanionIdle(object))
            return;
        break;
    case 1:
        if (object.channels.alpha >= 13)
            object.channels.alpha -= 13;
        else {
            Retire(object);
            return;
        }
        object.scale.y = object.scale.x *= 0.94f;
        object.speed.y -= 0.1f;
        break;
    case 2:
        PairedVolley(object, 10, 20, 15);
        if (FinishVolley(object, 90))
            return;
        break;
    case 3: {
        object.fighter->companion_command = 0;
        object.CheckGraze(0);
        if (object.hp <= -1) {
            object.collision_limit = 0;
            object.parameters[1] = 0;
            StopCompanion(object);
            return;
        }
        if (object.sequence_time >= 14 || object.position.x > 1380 || object.position.x < -100 ||
            object.fighter->IsHit()) {
            object.collision_limit = 0;
            object.parameters[1] = 0;
            StopCompanion(object);
            return;
        }
        float args[] = {object.parameters[1], 0, 4};
        SpawnAtCenter(object, 899, args);
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        break;
    }
    case 4:
        if (object.channels.alpha >= 20)
            object.channels.alpha -= 20;
        else {
            Retire(object);
            return;
        }
        object.rotation.z += 15;
        object.scale.y = object.scale.x += 0.05f;
        break;
    case 5:
        PairedVolley(object, 5, 25, 8);
        if (FinishVolley(object, 90))
            return;
        break;
    case 6:
        CompanionBusy(object);
        object.layer = 1;
        if (object.fighter->action != 602 && object.fighter->action != 605) {
            object.fighter->companion_busy = false;
            object.render_mode = kNormal;
            object.SetSequence(0);
            object.layer = -1;
            object.action_data[0] = 0;
            return;
        }
        if (object.fighter->echo_time > 0) {
            object.layer = -1;
            object.channels.alpha = 128;
            object.SetSequence(7);
            return;
        }
        object.direction = object.fighter->direction;
        if (object.direction == 1)
            object.speed.x = (object.fighter->position.x - object.position.x) * 0.1f;
        if (object.direction == -1)
            object.speed.x = (object.fighter->position.x - object.position.x) * -0.1f;
        object.speed.y = (object.fighter->position.y + 100 - object.position.y) * 0.1f;
        break;
    case 7:
        FollowEcho(object);
        return;
    case 8:
        if (!SkillCharge(object))
            return;
        object.SetVelocity(object.parameters[0], object.parameters[1]);
        break;
    case 9:
        OrbitVolley(object);
        if (FinishVolley(object, 120))
            return;
        break;
    case 10:
        FanVolley(object);
        if (FinishVolley(object, 150))
            return;
        break;
    case 11:
        object.skill_index = -1;
        object.fighter->companion_busy = false;
        object.direction = -1;
        object.speed.x = (640 - object.position.x) / 30 * -1;
        object.speed.y = (350 - object.position.y) / 30;
        LimitSpeed(object);
        Pulse(object);
        if (!CheckStory(object))
            return;
        if (object.fighter->sequence == 2) {
            object.NextSequence();
            return;
        }
        break;
    case 12:
        Pulse(object);
        if (!CheckStory(object))
            return;
        object.speed.x = (object.fighter->position.x - object.position.x) / 30 * object.direction;
        object.speed.y = (object.fighter->position.y - object.position.y) / 30;
        LimitSpeed(object);
        StoryRing(object);
        break;
    }
    Move(object);
    AdvanceLifetime(object);
}

} // namespace youmu_objects
