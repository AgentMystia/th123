#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/suika.h"
#include "fighters/suika_skills.h"
#include "fighters/suika_giant.h"

namespace suika_update {

using namespace action_update;

__forceinline void FloatLaunch(Suika& fighter) {
    CastWithTimeStop(fighter, 0, 100);
    float args[3] = { 0, 0, 0 };
    fighter.Spawn(850, fighter.position.x, fighter.position.y + 100,
                  fighter.direction, 1, args, 3);
    fighter.PlayCharacterSound(50);
    fighter.speed.y = 10;
}

// Both capture spells pull the opponent along the same path. The spirit
// version changes the victim's action after positioning them.
__forceinline void Capture(Suika& fighter, bool drain) {
    if (fighter.position.x > 750 && fighter.direction == 1) {
        fighter.position.x = 750;
    }
    if (fighter.position.x < 550 && fighter.direction == -1) {
        fighter.position.x = 550;
    }
    fighter.NextSequence();
    if (!drain) {
        fighter.opponent->SetAction(102);
    }
    fighter.opponent->position.x = fighter.position.x + 510 * fighter.direction;
    fighter.opponent->position.y = fighter.position.y;
    fighter.opponent->Stop();
    if (drain) {
        fighter.opponent->SetAction(102);
    }
}

__forceinline void ReleaseCapture(Suika& fighter, bool drain) {
    if (drain) {
        fighter.spirit_drain_time = 600;
    } else {
        fighter.opponent->BreakOrbs(1);
    }
    if (fighter.opponent->hp > 0) {
        fighter.opponent->SetAction(53);
        fighter.opponent->direction = fighter.direction;
    } else {
        fighter.opponent->knockback.x = -5;
        fighter.opponent->knockback.y = 12;
        fighter.opponent->SetAction(77);
        fighter.opponent->direction = -fighter.direction;
    }
}

__forceinline void CarryOpponent(Suika& fighter) {
    fighter.opponent->position.x = fighter.position.x + (fighter.speed.x + 45) * fighter.direction;
    fighter.opponent->position.y = fighter.position.y + 120 + fighter.speed.y;
}

__forceinline void LaunchOpponent(Suika& fighter) {
    ThrowCamera(fighter, false);
    fighter.opponent->direction = -fighter.direction;
    fighter.opponent->knockback.x = 36;
    fighter.opponent->knockback.y = -18;
    fighter.opponent->SetAction(88);
    fighter.speed.y = 6;
    fighter.speed.x = -6;
    fighter.gravity.y = 0.75f;
    fighter.PlayCharacterSound(51);
}

__forceinline void ReleaseVortex(Suika& fighter) {
    float args[3] = { 0, 0, 0 };
    fighter.Spawn(856, fighter.position.x + 140 * fighter.direction, fighter.position.y + 70,
                  fighter.direction, 1, args, 3);
    fighter.PlayCharacterSound(19);
    args[0] = 0;
    args[1] = 2;
    args[2] = 1;
    fighter.Spawn(856, fighter.position.x + 140 * fighter.direction, fighter.position.y + 70,
                  fighter.direction, 1, args, 3);
    args[2] = 3;
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 - 20;
        args[1] = 30;
        if (args[0] < 90 || args[0] > 270) {
            fighter.action_data[0] = -1;
        } else {
            fighter.action_data[0] = 1;
        }
        fighter.Spawn(856, fighter.position.x + 140 * fighter.direction, fighter.position.y + 70,
                      fighter.direction, fighter.action_data[0], args, 3);
    }
}

// The three-stage throw carries the same victim through two ground impacts
// and a last rotating jump. A successful landing skips the frame advance.
__forceinline void ThrowDamage(Suika& fighter, int amount) {
    if (!fighter.weather_immunity && fighter.weather == Character::kShortenOnCardUse) {
        fighter.ApplyDamage(amount * 5 / 4, 980, 1, true);
    } else {
        fighter.ApplyDamage(amount, 980, 1, true);
    }
}

__forceinline void BounceImpact(Suika& fighter, bool second) {
    HoldOpponent(fighter, 83, 0, 0);
    fighter.opponent->hit_stop = 20;
    fighter.opponent->SetAction(97);
    fighter.opponent->SetSequence(3);
    fighter.opponent->Stop();
    if (!fighter.frame_time) {
        ThrowDamage(fighter, second ? 1000 : 500);
        fighter.CreateEffect(3, fighter.position.x + 95 * fighter.direction,
                             fighter.position.y + 10, fighter.direction, 1);
        fighter.PlayCharacterSound(5);
        if (second) {
            float args[3];
            args[2] = 1;
            for (float i = 0; i < 10; ++i) {
                args[0] = i * 36 + RandomRange(20);
                args[1] = RandomRange(8) + 30.0f;
                SelectLayer(fighter, args[0]);
                fighter.Spawn(811, fighter.position.x + 95 * fighter.direction,
                              fighter.position.y, fighter.direction,
                              fighter.action_data[0], args, 3);
            }
        }
    }
}

__forceinline void BounceFrames(Suika& fighter, bool second) {
    switch (fighter.frame) {
    case 0:
        HoldOpponent(fighter, 10, 120, 0);
        fighter.opponent->SetAction(109);
        break;
    case 1:
        HoldOpponent(fighter, 55, 117, -45);
        fighter.opponent->SetAction(109);
        break;
    case 2:
        BounceImpact(fighter, second);
        break;
    case 4:
        HoldOpponent(fighter, 60, 55, 0);
        fighter.opponent->SetAction(103);
        break;
    case 5:
        HoldOpponent(fighter, 48, 120, 0);
        fighter.opponent->SetAction(103);
        break;
    }
}

__forceinline void RiseWithOpponent(Suika& fighter) {
    switch (fighter.frame) {
    case 0:
        HoldOpponent(fighter, -25, 143, 0);
        fighter.opponent->SetAction(107);
        break;
    case 1:
        HoldOpponent(fighter, -35, 140, 0);
        fighter.opponent->SetAction(107);
        break;
    }
}

__forceinline void DropWithOpponent(Suika& fighter) {
    if (!fighter.frame) {
        fighter.opponent->rotation.z = 0;
        fighter.opponent->position.x = fighter.position.x +
            (-30 * fighter.speed.x) * fighter.direction;
        fighter.opponent->position.y = fighter.position.y + 110 + fighter.speed.y;
        fighter.opponent->SetAction(107);
    }
}

__forceinline void FinishThrow(Suika& fighter) {
    fighter.opponent->direction = -fighter.direction;
    fighter.opponent->speed.x = 0;
    fighter.opponent->speed.y = 0;
    fighter.opponent->SetAction(89);
    fighter.PlayCharacterSound(51);
    fighter.ShakeCamera(20);
    fighter.PlayCharacterSound(12);
    fighter.opponent->position.x = fighter.position.x + 60 * fighter.direction;
    fighter.opponent->position.y = fighter.opponent->GroundHeight();
    ThrowDamage(fighter, 5500);
    fighter.CreateEffect(4, fighter.position.x + 37 * fighter.direction,
                         fighter.position.y + 10, fighter.direction, 1);
    fighter.opponent->rotation.z = 0;
    fighter.opponent->hit_stop = 44;
    float args[3];
    args[2] = 0;
    for (float i = 0; i < 10; ++i) {
        args[0] = i * 36 + RandomRange(20);
        args[1] = RandomRange(8) + 45.0f;
        SelectLayer(fighter, args[0]);
        fighter.Spawn(858, fighter.position.x + 37 * fighter.direction, fighter.position.y,
                      fighter.direction, fighter.action_data[0], args, 3);
    }
    args[2] = 3;
    for (float i = 0; i < 5; ++i) {
        args[0] = i * -36 - RandomRange(20);
        args[1] = RandomRange(25) + 60.0f;
        fighter.Spawn(858, fighter.position.x + 37 * fighter.direction, fighter.position.y,
                      fighter.direction, 1, args, 3);
    }
    args[2] = 1;
    fighter.Spawn(858, fighter.position.x + 37 * fighter.direction, fighter.position.y,
                  fighter.direction, 1, args, 3);
    args[2] = 2;
    fighter.Spawn(858, fighter.position.x + 37 * fighter.direction, fighter.position.y,
                  fighter.direction, -1, args, 3);
}

__forceinline void SwingRing(Suika& fighter, int count, int step, int sound, float shake) {
    fighter.PlayCharacterSound(sound);
    fighter.ShakeCamera(shake);
    for (float i = 0; i < count; ++i) {
        float args[3] = { i * step, RandomRange(30) * 0.1f + count, 6 };
        fighter.Spawn(862,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
}

__forceinline void GrowSwing(Suika& fighter, float step, float maximum) {
    fighter.scale.x += step;
    if (fighter.scale.x > maximum) {
        fighter.scale.x = maximum;
    }
    fighter.scale.y = fighter.scale.x;
}

} // namespace suika_update
