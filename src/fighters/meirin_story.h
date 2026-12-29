#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/meirin.h"
#include "fighters/meirin_update.h"
#include "fighters/story_motion.h"

namespace meirin_update {

using namespace action_update;

__forceinline bool LandDuringEntrance(Meirin& fighter) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return true;
        }
    }
    return false;
}

__forceinline void StoryMovement(Meirin& fighter) {
    if (fighter.sequence == 7) {
        fighter.direction = 1;
        fighter.speed.x = 5;
        if (fighter.position.x > fighter.action_data[0]) {
            fighter.SetSequence(1);
            fighter.speed.x = 0;
            return;
        }
    }
    if (fighter.sequence == 8) {
        fighter.direction = -1;
        fighter.speed.x = 5;
        if (--fighter.action_data[0] <= 0) {
            fighter.SetSequence(1);
            fighter.speed.x = 0;
            return;
        }
    }
    if (fighter.sequence == 11) {
        fighter.direction = 1;
        fighter.speed.x = 5;
        if (--fighter.action_data[0] <= 0) {
            fighter.SetSequence(1);
            fighter.speed.x = 0;
            return;
        }
    }
    if (fighter.sequence == 12) {
        fighter.direction = -1;
        fighter.speed.x = 5;
        if (fighter.position.x < fighter.action_data[0]) {
            fighter.position.x = static_cast<float>(fighter.action_data[0]);
            fighter.SetSequence(1);
            fighter.speed.x = 0;
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(1);
        fighter.ShakeCamera(5);
        fighter.CreateEffect(58, fighter.position.x + fighter.direction * 72,
                             fighter.position.y, fighter.direction, -1);
    }
}

__forceinline void GatherLight(Meirin& fighter) {
    float parameters[3];
    parameters[0] = static_cast<float>(RandomRange(360));
    parameters[1] = static_cast<float>(RandomRange(400)) + 200;
    parameters[2] = static_cast<float>(RandomRange(100) >= 50);
    fighter.Spawn(970, fighter.position.x + fighter.direction *
                      (fighter.attack_frame->effect_x + Cos(-parameters[0]) * parameters[1]),
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-parameters[0]) * parameters[1],
                  fighter.direction, 1, parameters, 3);
}

__forceinline bool ChargeStoryAttack(Meirin& fighter, bool turn) {
    if (fighter.sequence == 0 && fighter.sequence_time % 2 == 0) {
        GatherLight(fighter);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 2 == 0 &&
            fighter.sequence_time <= fighter.action_data[0] - 30) {
            GatherLight(fighter);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            if (turn) {
                fighter.TurnKeepingSpeed();
            }
            return true;
        }
    }
    return false;
}

__forceinline bool StoryLanding(Meirin& fighter, short last_ground, bool hover) {
    if (fighter.sequence <= last_ground || fighter.sequence == 6) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (hover && fighter.sequence <= 3 && fighter.speed.y <= 1) {
            fighter.speed.y = 1;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            return true;
        }
    }
    return false;
}

__forceinline void PowerBurst(Meirin& fighter) {
    if (g_Difficulty == 3) {
        fighter.ShakeCamera(10);
        fighter.PlayCharacterSound(15);
        float parameters[] = {0, 0, 1};
        fighter.Spawn(902, fighter.position.x + fighter.direction * 79, fighter.position.y,
                      fighter.direction, -1, parameters, 3);
    } else if (g_Difficulty == 2) {
        fighter.ShakeCamera(10);
        fighter.PlayCharacterSound(15);
        float parameters[] = {0, 0, 0};
        fighter.Spawn(902, fighter.position.x + fighter.direction * 79, fighter.position.y,
                      fighter.direction, -1, parameters, 3);
    } else {
        fighter.CreateEffect(58, fighter.position.x + fighter.direction * 76,
                             fighter.position.y, fighter.direction, -1);
        fighter.ShakeCamera(5);
        fighter.PlayCharacterSound(15);
    }
}

__forceinline void SetFan(Meirin& fighter, short charge, float speed, short count, float spread,
                          float minimum, short range, bool enable) {
    fighter.action_data[0] = charge;
    if (enable) {
        fighter.collision_limit = 1;
    }
    fighter.action_values[0] = speed;
    fighter.action_data[1] = count;
    fighter.action_values[1] = spread;
    fighter.action_values[2] = minimum;
    fighter.action_data[2] = range;
}

__forceinline void StoryFan(Meirin& fighter, float (&parameters)[3], bool upward) {
    for (int i = 0; i < fighter.action_data[1]; ++i) {
        if (upward) {
            parameters[0] = static_cast<float>(
                RandomRange(static_cast<int>(fighter.action_values[1]) * 2))
                - 25 - fighter.action_values[1];
        } else {
            parameters[0] = static_cast<float>(
                RandomRange(static_cast<int>(fighter.action_values[1]) * 2))
                + 45 - fighter.action_values[1];
        }
        parameters[1] = RandomRange(fighter.action_data[2]) * 0.1f + fighter.action_values[2];
        parameters[2] = static_cast<float>(i % 7 + 5);
        EmitAtFrame(fighter, 900, parameters);
    }
}

__forceinline void RisingFan(Meirin& fighter) {
    if (StoryLanding(fighter, 2, false) || ChargeStoryAttack(fighter, true)) {
        return;
    }
    if (fighter.sequence == 3) {
        fighter.action_values[0] -= 0.75f;
        if (fighter.action_values[0] <= 5) {
            fighter.action_values[0] = 5;
        }
        fighter.SetVelocity(-25, fighter.action_values[0]);
        if (fighter.action_values[0] <= 5) {
            ++fighter.action_data[3];
            fighter.collision_limit = 0;
            if (fighter.action_data[3] >= 60) {
                fighter.gravity.y = 0.5f;
                fighter.NextSequence();
                return;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        PowerBurst(fighter);
        switch (g_Difficulty) {
        case 3:
            SetFan(fighter, 60, 30, 30, 50, 4, 160, true);
            break;
        case 2:
            SetFan(fighter, 90, 30, 20, 37.5f, 6, 115, true);
            break;
        case 1:
            SetFan(fighter, 120, 25, 15, 30, 8, 70, true);
            break;
        case 0:
            SetFan(fighter, 150, 25, 10, 25, 10, 30, false);
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(20);
        fighter.SetVelocity(-25, fighter.action_values[0]);
        float parameters[3];
        // The four difficulty presets all emit a nonempty fan. Its last
        // angle and speed feed the two following layers.
        StoryFan(fighter, parameters, true);
        parameters[2] = 3;
        fighter.Spawn(900, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        parameters[2] = 4;
        fighter.Spawn(900, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        for (float i = 0; i < 30; ++i) {
            parameters[0] = i * 12;
            parameters[1] = 40;
            parameters[2] = 4;
            ImpactRay(fighter, parameters);
        }
        SkillFlash(fighter, -1);
    }
}

__forceinline void FallingFan(Meirin& fighter) {
    if (StoryLanding(fighter, 1, false) || ChargeStoryAttack(fighter, true)) {
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
    if (EnteredSequence(fighter, 5)) {
        switch (g_Difficulty) {
        case 3:
            SetFan(fighter, 10, 30, 35, 45, 3, 220, true);
            break;
        case 2:
            SetFan(fighter, 20, 20, 27, 40, 5, 150, true);
            break;
        case 1:
            SetFan(fighter, 30, 20, 20, 35, 8, 70, true);
            break;
        case 0:
            SetFan(fighter, 40, 15, 15, 30, 10, 30, false);
            break;
        }
        float parameters[3];
        StoryFan(fighter, parameters, false);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(9);
        fighter.speed.x = (fighter.opponent->position.x - fighter.position.x) * fighter.direction
                          / 100 + RandomRange(50) * 0.1f;
        if (RandomRange(100) <= 50) {
            fighter.speed.x = 2;
        }
        fighter.speed.y = 22.5f;
        fighter.gravity.y = 0.75f;
        SpawnAtEffectPoint(fighter, 900, 1);
    }
    if (fighter.sequence == 3 && fighter.speed.y < 0) {
        fighter.PlayCharacterSound(10);
        fighter.NextSequence();
        return;
    }
}

__forceinline void SetStoryRush(Meirin& fighter, short charge, char hits, float speed,
                                short delay, float spread, float pattern) {
    fighter.action_data[0] = charge;
    fighter.collision_limit = hits;
    fighter.action_values[0] = speed;
    fighter.action_data[1] = delay;
    fighter.action_values[1] = spread;
    fighter.action_values[2] = pattern;
}

__forceinline void StoryRush(Meirin& fighter) {
    if (fighter.sequence != 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    if (ChargeStoryAttack(fighter, true)) {
        return;
    }
    if (fighter.sequence == 3 && fighter.collision != AttackObject::kNoContact) {
        if (++fighter.action_data[4] >= 4) {
            fighter.action_data[4] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    if (fighter.sequence == 4) {
        BrakeForward(fighter, 1);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            SetStoryRush(fighter, 60, 7, 30, 2, 40, 3);
            break;
        case 2:
            SetStoryRush(fighter, 60, 6, 30, 5, 20, 2);
            break;
        case 1:
            SetStoryRush(fighter, 90, 5, 25, 0, 4, 1);
            break;
        case 0:
            SetStoryRush(fighter, 120, 4, 15, 0, 4, 1);
            break;
        }
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        float parameters[] = {0, 0, 0, fighter.action_values[2]};
        fighter.Spawn(901, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 4);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(6);
        fighter.speed.x = fighter.action_values[0];
        fighter.speed.y = 4;
        fighter.gravity.y = 0.4f;
        float parameters[] = {0, 0, 9};
        fighter.Spawn(901, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        SkillFlash(fighter, -1);
    }
}

__forceinline void EmitShowerShot(Meirin& fighter, float (&parameters)[3]) {
    fighter.Spawn(910, fighter.position.x + fighter.direction *
                      (fighter.attack_frame->effect_x + Cos(-parameters[0]) * (parameters[1] * 8)),
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-parameters[0]) * (parameters[1] * 8), fighter.direction, 1,
                  parameters, 3);
}

__forceinline void FinalShowerRing(Meirin& fighter, unsigned range, float speed) {
    float parameters[3];
    for (float i = 0; i < 30; ++i) {
        parameters[0] = i * 12 + RandomRange(6);
        parameters[1] = RandomRange(range) * 0.1f + speed;
        parameters[2] = static_cast<float>(static_cast<int>(i) % 7);
        EmitShowerShot(fighter, parameters);
    }
}

__forceinline void FireShower(Meirin& fighter, bool air) {
    if (fighter.direction == 1) {
        if (fighter.speed.x > 0 && fighter.WallDirection() == -1) {
            fighter.speed.x = -fighter.speed.x;
        }
        if (fighter.speed.x < 0 && fighter.WallDirection() == 1) {
            fighter.speed.x = -fighter.speed.x;
        }
    }
    if (fighter.direction == -1) {
        if (fighter.speed.x > 0 && fighter.WallDirection() == 1) {
            fighter.speed.x = -fighter.speed.x;
        }
        if (fighter.speed.x < 0 && fighter.WallDirection() == -1) {
            fighter.speed.x = -fighter.speed.x;
        }
    }

    ++fighter.action_values[0];
    if (fighter.action_values[0] > fighter.action_values[3]) {
        fighter.action_values[0] = fighter.action_values[3];
    }
    if (fighter.sequence_time <= fighter.action_data[3]) {
        if (fighter.sequence_time % fighter.action_data[1] == 0) {
            for (int i = 0; i < fighter.action_data[2]; ++i) {
                float parameters[3];
                parameters[0] = static_cast<float>(
                    RandomRange(static_cast<int>(fighter.action_values[0]) * 2))
                    - fighter.action_values[0] + (air ? 90 : -90);
                const float variation =
                    RandomRange(static_cast<int>(fighter.action_values[2])) * 0.1f;
                parameters[1] = fighter.action_values[1] + variation;
                parameters[2] = static_cast<float>(RandomRange(7));
                EmitShowerShot(fighter, parameters);
            }
        }
        if (fighter.sequence_time == fighter.action_data[3]) {
            if (g_Difficulty == 3) {
                FinalShowerRing(fighter, 20, 2);
            }
            if (g_Difficulty == 2 || g_Difficulty == 3) {
                FinalShowerRing(fighter, 45, 9);
            }
        }
    }
    if (fighter.sequence_time >= fighter.action_data[3] + fighter.action_data[4]) {
        fighter.NextSequence();
        fighter.gravity.y = 0.15f;
    }
}

__forceinline void SetShower(Meirin& fighter, short charge, short interval, short count,
                             short duration, short recovery, float spread, float speed,
                             float range, float max_spread) {
    fighter.action_data[0] = charge;
    fighter.action_data[1] = interval;
    fighter.action_data[2] = count;
    fighter.action_data[3] = duration;
    fighter.action_data[4] = recovery;
    fighter.action_values[0] = spread;
    fighter.action_values[1] = speed;
    fighter.action_values[2] = range;
    fighter.action_values[3] = max_spread;
}

__forceinline void StoryShower(Meirin& fighter, bool air) {
    if (air) {
        if (StoryLanding(fighter, 2, true)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (ChargeStoryAttack(fighter, false)) {
        return;
    }
    if (fighter.sequence == 3) {
        FireShower(fighter, air);
    }
    if (!air && fighter.sequence == 4) {
        if (fighter.speed.x > 0) {
            fighter.speed.x -= 0.25f;
            if (fighter.speed.x < 0) {
                fighter.speed.x = 0;
            }
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x += 0.25f;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            SetShower(fighter, 45, 3, 3, 240, air ? 0 : 60, 35, 3, 80, 120);
            break;
        case 2:
            SetShower(fighter, 45, 3, 2, 210, air ? 0 : 60, 30, 4, 60, 90);
            break;
        case 1:
            SetShower(fighter, 60, 3, 2, 210, air ? 0 : 90, 25, 5, 40, 75);
            break;
        case 0:
            SetShower(fighter, 75, 4, 2, 180, air ? 0 : 90, 20, 6, 20, 45);
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.TurnKeepingSpeed();
        fighter.PlayCharacterSound(102);
        fighter.speed.x = RandomRange(air ? 30 : 50) * 0.1f + 2;
        if (air) {
            fighter.speed.y = 7.5f;
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace meirin_update
