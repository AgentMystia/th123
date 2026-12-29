#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/marisa.h"
#include "fighters/story_defense.h"

namespace marisa_update {

using namespace action_update;

__forceinline void StoryEntrance(Marisa& fighter, bool opponent) {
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
            fighter.position.x = opponent ? 800 : 480;
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(opponent ? Character::kStoryIdle : Character::kIdle);
    }
}

template<int count>
__forceinline void ArcShot(Marisa& fighter, short id, const float& radius,
                           float (&parameters)[count]) {
    fighter.Spawn(id,
                  fighter.position.x +
                      (fighter.attack_frame->effect_x + Cos(-parameters[0]) * radius)
                          * fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-parameters[0]) * radius,
                  fighter.direction, 1, parameters, count);
}

__forceinline void ChargeParticle(Marisa& fighter, bool initial) {
    float parameters[3];
    parameters[0] = static_cast<float>(RandomRange(360));
    parameters[1] = RandomRange(400) + 200.0f;
    parameters[2] = initial ? static_cast<float>(RandomRange(100) >= 50)
                            : static_cast<float>(RandomRange(8));
    ArcShot(fighter, 970, parameters[1], parameters);
}

__forceinline void SetRecovery(Marisa& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 90;
        break;
    case 2:
        fighter.action_data[0] = 120;
        break;
    case 1:
        fighter.action_data[0] = 150;
        break;
    case 0:
        fighter.action_data[0] = 150;
        break;
    }
}

__forceinline void StorySpiral(Marisa& fighter) {
    fighter.CheckLedge();
    if (!fighter.sequence && fighter.sequence_time % 10 == 0) {
        ChargeParticle(fighter, true);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 10 == 0 &&
            fighter.sequence_time <= fighter.action_data[0] - 30) {
            ChargeParticle(fighter, false);
        }
        if (fighter.sequence_time % 3 == 0 && fighter.sequence_time <= fighter.action_data[1]) {
            float parameters[] = {
                fighter.action_values[3], RandomRange(25) + 100.0f,
                static_cast<float>(RandomRange(4)),
                RandomRange(fighter.action_data[2]) * 0.1f + fighter.action_values[2]
            };
            ArcShot(fighter, 900, parameters[1], parameters);
            fighter.action_values[3] -= 23;
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            fighter.TurnKeepingSpeed();
            return;
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time > fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 300;
            fighter.action_data[1] = 290;
            fighter.action_data[2] = 45;
            fighter.action_values[2] = 0.25f;
            fighter.action_values[3] = 0;
            break;
        case 2:
            fighter.action_data[0] = 300;
            fighter.action_data[1] = 270;
            fighter.action_data[2] = 30;
            fighter.action_values[2] = 0.5f;
            fighter.action_values[3] = 0;
            break;
        case 1:
            fighter.action_data[0] = 300;
            fighter.action_data[1] = 240;
            fighter.action_data[2] = 20;
            fighter.action_values[2] = 1;
            fighter.action_values[3] = 0;
            break;
        case 0:
            fighter.action_data[0] = 300;
            fighter.action_data[1] = 120;
            fighter.action_data[2] = 10;
            fighter.action_values[2] = 1.5f;
            fighter.action_values[3] = 0;
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(21);
        SetRecovery(fighter);
    }
}

__forceinline void SetVolley(Marisa& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 120;
        fighter.action_values[0] = 5;
        fighter.action_values[1] = 40;
        break;
    case 2:
        fighter.action_data[0] = 120;
        fighter.action_values[0] = 4;
        fighter.action_values[1] = 40;
        break;
    case 1:
        fighter.action_data[0] = 150;
        fighter.action_values[0] = 3;
        fighter.action_values[1] = 45;
        break;
    case 0:
        fighter.action_data[0] = 180;
        fighter.action_values[0] = 3;
        fighter.action_values[1] = 45;
        break;
    }
}

__forceinline void FireVolley(Marisa& fighter, bool air) {
    fighter.PlayCharacterSound(29);
    if (air) {
        fighter.TrackOpponent(90, 45);
        fighter.speed.x = -6;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.35f;
    } else {
        fighter.TrackOpponent(45, -45);
    }
    for (float i = 0; i < fighter.action_values[0]; ++i) {
        float parameters[] = {
            i * fighter.action_values[1] -
                (fighter.action_values[0] - 1) * fighter.action_values[1] * 0.5f +
                fighter.aim_angle,
            RandomRange(20) * 0.1f + 8, 0};
        ArcShot(fighter, 910, 50, parameters);
    }
    SetRecovery(fighter);
}

__forceinline bool ChargeStory(Marisa& fighter, short first) {
    if (fighter.sequence == first && fighter.sequence_time % 10 == 0) {
        ChargeParticle(fighter, true);
    }
    if (fighter.sequence == first + 1) {
        if (fighter.sequence_time % 2 == 0 &&
            fighter.sequence_time <= fighter.action_data[0] - 30) {
            ChargeParticle(fighter, false);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            fighter.TurnKeepingSpeed();
            return true;
        }
    }
    return false;
}

__forceinline void StoryVolley(Marisa& fighter) {
    fighter.CheckLedge();
    if (ChargeStory(fighter, 0)) {
        return;
    }
    if (fighter.sequence == 3 && fighter.sequence_time > fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        SetVolley(fighter);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        FireVolley(fighter, false);
    }
}

__forceinline void AirStoryVolley(Marisa& fighter) {
    if (!fighter.sequence || fighter.sequence == 8) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(8);
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
        if (fighter.sequence_time % 2 == 0 &&
            fighter.sequence_time <= fighter.action_data[0] - 30) {
            ChargeParticle(fighter, false);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.TurnKeepingSpeed();
            fighter.NextSequence();
            fighter.TurnKeepingSpeed();
            return;
        }
    }
    if (fighter.sequence == 5 && fighter.sequence_time > 60) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = -3;
        fighter.speed.y = 15;
        fighter.gravity.y = 0.4f;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.gravity.y = 0;
        SetVolley(fighter);
    }
    if (EnteredSequence(fighter, 5)) {
        FireVolley(fighter, true);
    }
}

// Drift around a target height, accelerating back towards the firing point
// each time it is crossed. The air version aims at the center of the stage.
__forceinline void Hover(Marisa& fighter, bool air) {
    if (air) {
        if (fighter.position.x > 640) {
            if (fighter.direction == 1) {
                fighter.speed.x -= 0.04f;
            } else {
                fighter.speed.x += 0.04f;
            }
        } else {
            if (fighter.direction == 1) {
                fighter.speed.x += 0.04f;
            } else {
                fighter.speed.x -= 0.04f;
            }
        }
    } else if (fighter.direction == 1) {
        if (fighter.position.x > 320) {
            fighter.speed.x -= 0.05f;
        } else {
            fighter.speed.x += 0.05f;
        }
    } else {
        if (fighter.position.x < 960) {
            fighter.speed.x -= 0.05f;
        } else {
            fighter.speed.x += 0.05f;
        }
    }
    const float max_x = air ? 6.0f : 12.0f;
    if (fighter.speed.x > max_x) {
        fighter.speed.x = max_x;
    }
    if (fighter.speed.x < -max_x) {
        fighter.speed.x = -max_x;
    }
    if (fighter.position.y < (air ? 270 : 150)) {
        fighter.speed.y += air ? 0.0125f : 0.025f;
    } else {
        fighter.speed.y -= air ? 0.0125f : 0.025f;
    }
    const float max_y = air ? 2.5f : 4.5f;
    if (fighter.speed.y > max_y) {
        fighter.speed.y = max_y;
    }
    if (fighter.speed.y < -max_y) {
        fighter.speed.y = -max_y;
    }
}

__forceinline void SetStoryBeam(Marisa& fighter, bool air) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = air ? 60 : 120;
        fighter.action_values[0] = 2;
        break;
    case 2:
        fighter.action_data[0] = air ? 90 : 150;
        fighter.action_values[0] = 1.5f;
        break;
    case 1:
        fighter.action_data[0] = air ? 120 : 180;
        fighter.action_values[0] = 1;
        break;
    case 0:
        fighter.action_data[0] = air ? 180 : 240;
        fighter.action_values[0] = 1;
        break;
    }
}

__forceinline void FireStoryBeam(Marisa& fighter, bool air) {
    fighter.PlayCharacterSound(10);
    float parameters[] = {0, 25, air ? 12.0f : 10.0f, fighter.action_values[0]};
    fighter.Spawn(920,
                  fighter.position.x + fighter.direction *
                      (fighter.attack_frame->effect_x + (air ? 200 : 0)),
                  fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, 1, parameters, 4);
    // All four difficulty slots use the same timer after the shot.
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = air ? 240 : 180;
        break;
    case 2:
        fighter.action_data[0] = air ? 240 : 180;
        break;
    case 1:
        fighter.action_data[0] = air ? 240 : 180;
        break;
    case 0:
        fighter.action_data[0] = air ? 240 : 180;
        break;
    }
    if (air) {
        fighter.action_data[0] += static_cast<short>(RandomRange(150));
    }
}

__forceinline void StoryBeam(Marisa& fighter) {
    if (fighter.sequence > 1 && fighter.sequence != 6) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 5 && fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.NextSequence();
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (ChargeStory(fighter, 0)) {
        return;
    }
    if (fighter.sequence == 3) {
        Hover(fighter, false);
        if (fighter.sequence_time > fighter.action_data[0]) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        SetStoryBeam(fighter, false);
        float parameters[] = {0, 0, 4};
        fighter.Spawn(920, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        FireStoryBeam(fighter, false);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(733);
        fighter.SetSequence(2);
    }
}

__forceinline void SpinningStoryBeam(Marisa& fighter) {
    if (fighter.sequence > 1 && fighter.sequence != 8) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 7 && fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.NextSequence();
            fighter.rotation.z = 0;
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
    }
    if (ChargeStory(fighter, 2)) {
        return;
    }
    if (fighter.sequence == 3 && fighter.sequence_time > fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 5) {
        fighter.action_values[1] += 0.02f;
        if (fighter.action_values[1] > 3) {
            fighter.action_values[1] = 3;
        }
        fighter.center.x = static_cast<float>(fighter.attack_frame->effect_x);
        fighter.center.y = -static_cast<float>(fighter.attack_frame->effect_y);
        fighter.rotation.z += fighter.action_values[1];
        Hover(fighter, true);
        if (fighter.sequence_time > fighter.action_data[0]) {
            fighter.speed.y = 7.5f;
            fighter.gravity.y = 0.25f;
            fighter.rotation.z = static_cast<int>(fighter.rotation.z) % 360 - 720.0f;
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 6 || fighter.sequence == 7) {
        fighter.rotation.z *= 0.92f;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        SetStoryBeam(fighter, true);
    }
    if (EnteredSequence(fighter, 5)) {
        FireStoryBeam(fighter, true);
    }
}

} // namespace marisa_update
