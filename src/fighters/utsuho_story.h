#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/utsuho.h"
#include "battle/environment.h"
#include "fighters/story_update.h"
#include "fighters/utsuho_warning.h"

namespace utsuho_update {

using namespace action_update;

__forceinline void Story707(Utsuho& fighter) {
    fighter.CheckLedge();
    if (fighter.speed.x > 12) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 12) {
            fighter.speed.x = 12;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        fighter.speed.x = 15;
        DashBurst(fighter, 80, 80);
    }
    if (fighter.sequence == 1) {
        DashDust(fighter, false);
        if (fighter.sequence_time > 30) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 0.5f);
    }
}

__forceinline void Story708(Utsuho& fighter) {
    if (!fighter.sequence || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 2) {
        fighter.speed.x += 2;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
        fighter.speed.y -= 0.5f;
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() &&
            fighter.speed.y < 0) {
            fighter.speed.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(2);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = -14;
        fighter.speed.y = 4;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void ChargeSpark(Utsuho& fighter) {
    if (fighter.sequence_time % 2 == 0 &&
        fighter.sequence_time <= fighter.action_data[0] - 30) {
        float args[3];
        args[0] = RandomRange(360);
        args[1] = RandomRange(400) + 200.0f;
        args[2] = RandomRange(2);
        fighter.Spawn(970, fighter.position.x + fighter.direction *
                      (fighter.attack_frame->effect_x + Cos(-args[0]) * args[1]),
                      fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-args[0]) * args[1], fighter.direction, 1, args, 3);
    }
}

__forceinline void SpawnRings(Utsuho& fighter, short sound, float pattern) {
    if (fighter.sequence_time % 4 == 0) {
        if (fighter.sequence_time % 8 == 0) {
            fighter.PlayCharacterSound(sound);
        }
        float args[4];
        for (float i = 0; i < fighter.action_values[0]; ++i) {
            args[0] = i * 360 / fighter.action_values[0] + fighter.action_values[1];
            args[1] = 10;
            args[2] = pattern;
            args[3] = 3;
            SpawnAtAnchor(fighter, 900, args, 4);
        }
        for (float i = 0; i < fighter.action_values[0]; ++i) {
            args[0] = i * 360 / fighter.action_values[0] + fighter.action_values[1];
            args[1] = 10;
            args[2] = pattern;
            args[3] = -3;
            SpawnAtAnchor(fighter, 900, args, 4);
        }
    }
}

__forceinline void SetRingPattern(Utsuho& fighter, short charge, short duration, float count,
                                  float extra) {
    fighter.action_data[0] = charge;
    fighter.action_data[1] = duration;
    fighter.action_values[0] = count;
    fighter.action_values[1] = RandomRange(360);
    fighter.action_values[2] = extra;
}

__forceinline void Story710(Utsuho& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence == 1) {
        ChargeSpark(fighter);
        SpawnRings(fighter, 1, 5);
        if (fighter.sequence_time >= fighter.action_data[0]) {
            float args[] = {0, 0.4f, 3};
            SpawnAtAnchor(fighter, 900, args);
            fighter.NextSequence();
            fighter.PlayCharacterSound(8);
            return;
        }
    }
    if (fighter.sequence == 3) {
        SpawnRings(fighter, 40, 0);
        if (fighter.sequence_time >= fighter.action_data[1]) {
            for (float i = 0; i < fighter.action_values[2]; ++i) {
                float args[3];
                args[0] = RandomRange(360);
                args[1] = RandomRange(40) * 0.1f + 3;
                args[2] = 4;
                SpawnAtAnchor(fighter, 900, args);
            }
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float args[] = {0, 0, 2};
        SpawnAtAnchor(fighter, 900, args);
        switch (g_Difficulty) {
        case 3:
            SetRingPattern(fighter, 180, 120, 8, 60);
            break;
        case 2:
            SetRingPattern(fighter, 180, 120, 6, 30);
            break;
        case 1:
            SetRingPattern(fighter, 180, 120, 6, 10);
            break;
        case 0:
            SetRingPattern(fighter, 180, 120, 4, 0);
            break;
        }
    }
}

__forceinline void SlowStoryFlight(Utsuho& fighter) {
    fighter.speed.x *= 0.98f;
    fighter.speed.y *= 0.98f;
}

__forceinline void SetRushPattern(Utsuho& fighter, short charge, short interval, short runs,
                                  short trail, float duration, float tracking) {
    fighter.action_data[0] = charge;
    fighter.action_data[1] = interval;
    fighter.action_data[2] = runs;
    fighter.action_data[3] = trail;
    fighter.action_values[0] = duration;
    fighter.action_values[1] = tracking;
}

__forceinline void Story720(Utsuho& fighter) {
    if (!fighter.sequence) {
        SlowStoryFlight(fighter);
    }
    if (fighter.sequence == 1) {
        SlowStoryFlight(fighter);
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            return;
        }
        ChargeSpark(fighter);
    }
    if (fighter.sequence >= 4 && fighter.sequence <= 6) {
        if (fighter.sequence == 4) {
            if (fighter.WallDirection() * fighter.direction < 0) {
                fighter.strike_immunity = 2;
                fighter.projectile_immunity = 2;
                fighter.sequence_time = 0;
            } else {
                fighter.clamp_horizontal = true;
                fighter.clamp_vertical = true;
                if (fighter.sequence_time >= 30) {
                    fighter.NextSequence();
                    return;
                }
            }
        }
        if (fighter.sequence >= 5) {
            SlowStoryFlight(fighter);
        }
        if (fighter.position.y > 480 && fighter.speed.y > 0) {
            fighter.speed.y = -fighter.speed.y;
        }
        if (fighter.IsLanding()) {
            fighter.speed.y *= -0.5f;
        }
        if (fighter.WallDirection() * fighter.direction > 0 && fighter.speed.x < 0) {
            fighter.speed.x = -fighter.speed.x;
        }
        if (fighter.WallDirection() * fighter.direction < 0 && fighter.speed.x > 0) {
            fighter.speed.x = -fighter.speed.x;
        }
        if (fighter.sequence == 6 && fighter.sequence_time >= 90 && fighter.opponent->hp > 0) {
            fighter.action_values[2] = 0;
            fighter.action_data[4] = 0;
            fighter.SetSequence(0);
            fighter.TurnKeepingSpeed();
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.x += 1.5f;
        if (fighter.speed.x > 60) {
            fighter.speed.x = 60;
        }
        fighter.clamp_horizontal = false;
        fighter.clamp_vertical = false;
        if (fighter.WallDirection() * fighter.direction < 0) {
            fighter.strike_immunity = 2;
            fighter.projectile_immunity = 2;
            if ((fighter.position.x > 2280 && fighter.direction > 0) ||
                (fighter.position.x < -800 && fighter.direction < 0)) {
                ++fighter.action_data[4];
                fighter.speed.x = 0;
                fighter.speed.y = 0;
                if (fighter.action_data[4] == fighter.action_data[1] - 45 &&
                    fighter.action_data[2] > 0) {
                    fighter.position.y = fighter.opponent->position.y;
                    if (fighter.position.y > 480) {
                        fighter.position.y = 480;
                    }
                    float args[4];
                    args[0] = 0;
                    args[1] = fighter.direction;
                    args[2] = 7;
                    args[3] = 60;
                    fighter.Spawn(910, 0, fighter.position.y + 100, 1, 1, args, 4);
                    args[2] = 6;
                    fighter.Spawn(910, 0, fighter.position.y + 100, 1, 1, args, 4);
                }
                if (fighter.action_data[4] > fighter.action_data[1]) {
                    if (fighter.action_data[2] > 0) {
                        fighter.speed.x = 60;
                        fighter.PlayCharacterSound(112);
                        --fighter.action_data[2];
                        fighter.action_data[4] = 0;
                        fighter.collision_limit = 4;
                        fighter.collision = AttackObject::kNoContact;
                        fighter.direction = -fighter.direction;
                    } else {
                        fighter.NextSequence();
                        fighter.speed.y = RandomRange(5) - 3.0f;
                        fighter.speed.x = -20;
                        return;
                    }
                }
            }
        } else {
            if (fighter.action_data[3] && fighter.sequence_time % fighter.action_data[3] == 0) {
                float args[4];
                args[0] = RandomRange(360);
                args[1] = RandomRange(10);
                args[2] = 0;
                args[3] = fighter.action_values[0];
                SpawnAtAnchor(fighter, 911, args, 4);
            }
            if (fighter.action_data[2] > 0) {
                if (fighter.opponent->position.y - fighter.position.y > 50) {
                    fighter.speed.y = fighter.action_values[1];
                } else if (fighter.opponent->position.y - fighter.position.y < -50) {
                    fighter.speed.y = -fighter.action_values[1];
                } else {
                    fighter.speed.y = 0;
                }
                if (fighter.position.y > 480 && fighter.speed.y > 0) {
                    fighter.speed.y = 0;
                }
            }
        }
        if (fighter.collision != AttackObject::kNoContact &&
            fighter.collision != AttackObject::kParried && ++fighter.action_values[2] >= 2) {
            fighter.action_values[2] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            SetRushPattern(fighter, 120, 60, 4, 1, 240, 3);
            break;
        case 2:
            SetRushPattern(fighter, 120, 60, 3, 2, 180, 2);
            break;
        case 1:
            SetRushPattern(fighter, 180, 90, 2, 3, 100, 1);
            break;
        case 0:
            SetRushPattern(fighter, 180, 90, 3, 0, 120, 0);
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(112);
        float args[] = {0, 0, 5};
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 120,
                      fighter.direction, 1, args, 3);
        args[0] = 90;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = -90;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 3;
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline void Story730(Utsuho& fighter) {
    if (fighter.sequence <= 1) {
        SlowStoryFlight(fighter);
        if (fighter.sequence == 1) {
            ChargeSpark(fighter);
            if (fighter.sequence_time >= fighter.action_data[0]) {
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= fighter.action_data[1]) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(732);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.TrackOpponent(180, -180);
        if (g_Difficulty == 2 || g_Difficulty == 3) {
            float args[3];
            args[0] = fighter.aim_angle;
            args[1] = 3;
            args[2] = 8;
            SpawnAtAnchor(fighter, 920, args);
            if (g_Difficulty == 3) {
                args[0] = fighter.aim_angle + 15;
                args[1] = 2;
                args[2] = 8;
                SpawnAtAnchor(fighter, 920, args);
                args[0] = fighter.aim_angle - 15;
                args[1] = 2;
                args[2] = 8;
                SpawnAtAnchor(fighter, 920, args);
            }
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(117);
        switch (g_Difficulty) {
        case 3:
            SetRingPattern(fighter, 90, 60, 12, 60);
            break;
        case 2:
            SetRingPattern(fighter, 90, 90, 10, 30);
            break;
        case 1:
            SetRingPattern(fighter, 120, 90, 8, 10);
            break;
        case 0:
            SetRingPattern(fighter, 150, 120, 6, 0);
            break;
        }
        for (float i = 0; i < fighter.action_values[0]; ++i) {
            float args[3];
            args[0] = i * 360 / fighter.action_values[0];
            args[1] = 20;
            args[2] = 6;
            SpawnAtAnchor(fighter, 920, args);
        }
    }
}

__forceinline void Story731(Utsuho& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(730);
    }
    if (fighter.sequence == 1) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = RandomRange(40) * 0.1f - 2;
        fighter.speed.y = 13;
        fighter.gravity.y = 0.35f;
    }
}

__forceinline void Story732(Utsuho& fighter) {
    if (fighter.sequence == 1) {
        fighter.SetVelocity(fighter.action_values[1], fighter.action_values[0]);
        fighter.action_values[0] *= 0.98f;
        if (fighter.action_values[0] > -1) {
            fighter.action_values[0] = -1;
        }
        if (fighter.sequence_time >= 60) {
            fighter.SetAction(730);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        if (fighter.position.y > 240) {
            fighter.action_values[1] = -10.0f - RandomRange(20);
        } else {
            fighter.action_values[1] = 10.0f + RandomRange(20);
        }
        if (fighter.position.x > 640) {
            fighter.direction = 1;
            fighter.action_values[0] = -10.0f - RandomRange(7);
        } else {
            fighter.direction = -1;
            fighter.action_values[0] = -10.0f - RandomRange(7);
        }
    }
}

__forceinline void SetSunPattern(Utsuho& fighter, short duration) {
    fighter.action_data[0] = 120;
    fighter.action_data[1] = duration;
    fighter.action_data[2] = 120;
    fighter.action_data[3] = 240;
    fighter.action_values[0] = 1.5f;
}

__forceinline void Story740(Utsuho& fighter) {
    fighter.direction = -1;
    fighter.speed.x = (640 - fighter.position.x) * -0.05f;
    fighter.speed.y = (240 - fighter.position.y) * 0.05f;
    if (fighter.sequence <= 1) {
        SlowStoryFlight(fighter);
        if (fighter.sequence == 1) {
            ChargeSpark(fighter);
            if (fighter.sequence_time >= fighter.action_data[0]) {
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % fighter.action_data[2] == 0) {
            float args[4];
            args[0] = RandomRange(360);
            args[1] = 0;
            args[2] = 0;
            args[3] = fighter.action_values[0];
            fighter.Spawn(930, fighter.position.x, fighter.position.y + 110,
                          fighter.direction, -1, args, 4);
            fighter.action_values[0] = -fighter.action_values[0];
            fighter.PlayCharacterSound(20);
        }
        if (fighter.sequence_time >= fighter.action_data[1]) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= fighter.action_data[3]) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetSequence(0);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            SetSunPattern(fighter, 720);
            fighter.action_values[1] = 10;
            break;
        case 2:
            SetSunPattern(fighter, 600);
            fighter.action_values[1] = 5;
            break;
        case 1:
            SetSunPattern(fighter, 480);
            break;
        case 0:
            SetSunPattern(fighter, 360);
            break;
        }
    }
}

__forceinline void Story770(Utsuho& fighter) {
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        utsuho::OpenStoryCard(fighter, 0);
    }
}

__forceinline void StoryEntranceShot(Utsuho& fighter) {
    fighter.aim_angle = -Atan2(fighter.opponent->position.y - fighter.position.y - 100,
                              fighter.direction * (fighter.opponent->position.x -
                                                   fighter.position.x));
    float args[3];
    args[0] = fighter.aim_angle;
    args[1] = 25;
    args[2] = 0;
    fighter.Spawn(809, fighter.position.x, fighter.position.y + 100,
                  fighter.direction, 1, args, 3);
}

__forceinline void Story780(Utsuho& fighter) {
    switch (fighter.sequence) {
    case 0:
        if (EnteredSequence(fighter, 0)) {
            StoryEntranceShot(fighter);
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            fighter.speed.x *= 0.5f;
            return;
        }
        break;
    case 1:
        BrakeForward(fighter, 0.5f);
        if (fighter.position.x < 800) {
            fighter.position.x = 800;
        }
        break;
    case 2:
        if (!fighter.action_data[0]) {
            fighter.action_data[0] = 1;
            StoryEntranceShot(fighter);
        }
        fighter.speed.y *= 0.97f;
        break;
    case 3:
    case 4:
        if (EnteredSequence(fighter, 4)) {
            fighter.speed.x = 1;
            fighter.direction = -1;
            fighter.gravity.y = 0.25f;
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.position.x = 800;
            fighter.SetAction(Character::kLand);
            return;
        }
        break;
    case 5:
        fighter.gravity.y = 0.25f;
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.position.x = 800;
            fighter.SetAction(Character::kLand);
            return;
        }
        break;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void Story788(Utsuho& fighter) {
    fighter.recoil_x = 0;
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void Story791(Utsuho& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.speed.y < 0) {
        fighter.speed.y = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.CreateEffect(63, fighter.position.x, fighter.position.y, fighter.direction, 1);
        fighter.clamp_horizontal = false;
        fighter.speed.x = 10;
        fighter.speed.y = 15;
        fighter.gravity.y = 0.1f;
    }
}

__forceinline void Story795(Utsuho& fighter) {
    if (!fighter.sequence) {
        fighter.speed.y -= 0.3f;
        if (fighter.IsLanding()) {
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    story::AdvanceStory(fighter);
}

__forceinline void Story797(Utsuho& fighter, bool story_idle) {
    if (!fighter.sequence) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x <= 0) {
            fighter.speed.x = 0;
            if (++fighter.action_data[0] >= 2) {
                fighter.NextSequence();
                fighter.speed.x = -5;
                fighter.speed.y = 5;
            }
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= 0.25f;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            fighter.PlayCommonSound(30);
            fighter.position.x = story_idle ? 800.0f : 480.0f;
            return;
        }
    }
    if (story_idle) {
        story::AdvanceStory(fighter);
    } else {
        AdvanceOrIdle(fighter);
    }
}

} // namespace utsuho_update
