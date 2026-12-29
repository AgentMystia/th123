#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/suika.h"
#include "fighters/suika_attacks.h"

namespace suika_update {

using namespace action_update;

__forceinline void MarkCharge(Suika& fighter, int x, int y) {
    if (x < 0) {
        fighter.CreateEffect(62, fighter.position.x - (-x) * fighter.direction,
                             fighter.position.y + y, fighter.direction, 1);
    } else {
        fighter.CreateEffect(62, fighter.position.x + x * fighter.direction,
                             fighter.position.y + y, fighter.direction, 1);
    }
    fighter.action_data[1] = 1;
}

__forceinline void ReleaseSmash(Suika& fighter, bool high, bool charged) {
    float args[4] = { high ? -60.0f : 0.0f, charged ? 25.0f : 8.0f, high ? 4.0f : 0.0f,
        charged ? 120.0f : 15.0f + 5.0f * fighter.skill_levels[0] };
    fighter.Spawn(810, fighter.position.x + (high ? 80 : 140) * fighter.direction,
                  fighter.position.y + (high ? 166 : 70), fighter.direction, 1, args, 4);
    fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction,
                         fighter.position.y, fighter.direction, -1);
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(10);
    fighter.ShakeCamera(charged ? 12.0f : 8.0f);
}

// Skill 108 surrounds the landing point with an evenly spaced ring, then
// scatters six more fragments. The layer follows the vertical velocity.
__forceinline void LandFragment(Suika& fighter, float (&args)[3]) {
    fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction,
                  1 - 2 * (Sin(-args[0]) > 0), args, 3);
}

__forceinline void LandBurst(Suika& fighter, int tier) {
    float args[3];
    for (float i = 0; i < (tier == 1 ? 10 : 15); ++i) {
        args[0] = i * (tier == 1 ? 36 : 24) + RandomRange(20);
        args[1] = RandomRange(25) * 0.1f + (tier == 1 ? 10 : 15);
        args[2] = 1;
        LandFragment(fighter, args);
    }
    for (float i = 0; i < 6; ++i) {
        args[0] = RandomRange(160) + 10.0f;
        args[1] = RandomRange(25) * 0.1f + 10;
        args[2] = 3;
        LandFragment(fighter, args);
    }
    args[1] = tier == 1 ? 1.0f : tier == 2 ? 1.5f : 2.0f;
    args[2] = 0;
    fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    if (tier == 3) {
        args[1] = 0.5f;
        args[2] = 2;
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
        fighter.PlayCharacterSound(12);
        fighter.SetSequence(5);
        fighter.ShakeCamera(15);
    } else {
        fighter.SetSequence(tier == 1 ? 3 : 4);
        fighter.PlayCharacterSound(12);
        fighter.ShakeCamera(tier == 1 ? 10.0f : 12.0f);
    }
}

__forceinline void SpendSkill(Suika& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void ReboundBurst(Suika& fighter, short sequence) {
    fighter.PlayCharacterSound(12);
    fighter.ShakeCamera(6);
    fighter.SetSequence(sequence);
    fighter.position.y = fighter.GroundHeight();
    fighter.speed.x = -12.5f;
    fighter.speed.y = 5.5f;
    fighter.gravity.y = 0.35f;
    float args[3] = { 0, 0, 0 };
    fighter.Spawn(811, fighter.position.x + 40 * fighter.direction, fighter.position.y,
                  fighter.direction, 1, args, 3);
    args[2] = 2;
    fighter.Spawn(811, fighter.position.x + 40 * fighter.direction, fighter.position.y,
                  fighter.direction, -1, args, 3);
    args[2] = 1;
    Scatter(fighter, args, false);
}

__forceinline void GroundBurst(Suika& fighter, short sound) {
    fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
    fighter.PlayCharacterSound(sound);
    SpendSkill(fighter);
}

__forceinline void Puff(Suika& fighter, bool fast) {
    if (fighter.sequence_time % 2 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(fast ? 5 : 3) + (fast ? 5.0f : 1.0f);
        args[2] = 5;
        fighter.Spawn(817, fighter.position.x + RandomRange(60) - 30,
                      fighter.position.y + RandomRange(60) + 30, fighter.direction, 1, args, 3);
    }
}

__forceinline void EnterMist(Suika& fighter, bool alternate) {
    if (fighter.frame == 2 && fighter.frame_time >= (alternate ? 13 : 3) &&
        fighter.skill_levels[6] >= 3) {
        fighter.NextFrame();
    }
    if (EnteredFrame(fighter, 3)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.action_values[2] = static_cast<float>(RandomRange(45));
        fighter.action_values[0] = 10;
        fighter.action_values[1] = 15;
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(19);
    }
    if (fighter.frame >= 2) {
        Puff(fighter, !alternate);
        if (fighter.frame == 3) {
            if (fighter.channels.alpha >= 15) {
                fighter.channels.alpha -= 15;
            } else {
                fighter.channels.alpha = 0;
            }
        }
    }
}

__forceinline void ExitMist(Suika& fighter, bool alternate) {
    fighter.channels.alpha = 255;
    fighter.PlayCharacterSound(20);
    fighter.action_values[0] = 0;
    fighter.NextSequence();
    fighter.speed.x *= 0.3f;
    fighter.speed.y = 10;
    fighter.gravity.y = 0.5f;
    // The two versions recover for different fractions of the time spent
    // in mist. The first divides by a floating-point half step at level 3.
    if (alternate) {
        int divisor = 2;
        if (fighter.skill_levels[6] >= 3) {
            divisor = 3;
        }
        if (fighter.skill_levels[6] >= 4) {
            divisor = 4;
        }
        fighter.action_data[1] /= divisor;
    } else {
        float divisor = 2;
        if (fighter.skill_levels[6] >= 3) {
            divisor = 2.5f;
        }
        if (fighter.skill_levels[6] >= 4) {
            divisor = 3;
        }
        fighter.action_data[1] = static_cast<short>(fighter.action_data[1] / divisor);
    }
}

__forceinline void SteerMist(Suika& fighter, bool alternate) {
    float rate = alternate ? 0.03f + fighter.skill_levels[6] * 0.02f
    : fighter.skill_levels[6] * 0.05f;
    fighter.action_values[3] += fighter.input.horizontal * rate * fighter.direction;
    fighter.action_values[4] -= fighter.input.vertical * rate;
    if (fighter.action_values[3] > 10) {
        fighter.action_values[3] = 10;
    }
    if (fighter.action_values[3] < -10) {
        fighter.action_values[3] = -10;
    }
    if (fighter.action_values[4] > 10) {
        fighter.action_values[4] = 10;
    }
    if (fighter.action_values[4] < -10) {
        fighter.action_values[4] = -10;
    }
    fighter.speed.x = fighter.action_values[3];
    if (fighter.position.y >= 300 && fighter.action_values[4] > 0) {
        fighter.speed.y = 0;
    } else {
        fighter.speed.y = fighter.action_values[4];
    }
}

__forceinline void ThrowOrb(Suika& fighter, float speed, bool upgraded, bool charged) {
    if (upgraded) {
        float args[4] = { speed, 10, charged ? 3.0f : 0.0f, charged ? 1.0f : 0.0f };
        fighter.Spawn(818, fighter.position.x + 100 * fighter.direction, fighter.position.y + 85,
                      fighter.direction, 1, args, 4);
    } else {
        float args[3] = { speed, 6, charged ? 3.0f : 0.0f };
        fighter.Spawn(813, fighter.position.x + 100 * fighter.direction, fighter.position.y + 85,
                      fighter.direction, -1, args, 3);
    }
    SpendSkill(fighter);
    fighter.PlayCharacterSound(14);
}

__forceinline void EmitBarrageShot(Suika& fighter) {
    float args[3];
    args[0] = static_cast<float>(fighter.action_data[2] + 30.0f - RandomU32() % 60);
    args[1] = 15;
    args[2] = static_cast<float>(RandomRange(4));
    fighter.Spawn(808, fighter.position.x + 44 * fighter.direction, fighter.position.y + 85,
                  fighter.direction, 1, args, 3);
}

__forceinline void DrawVortex(Suika& fighter) {
    for (float i = 0; i < 12; ++i) {
        float args[3] = { 30 * i + RandomRange(20), 250, 2 };
        fighter.Spawn(823, fighter.position.x + Cos(-args[0]) * args[1] * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * args[1] * 0.2f,
                      fighter.direction, 1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
}

__forceinline void HoldOpponent(Suika& fighter, int x, int y, float angle,
                                bool moving = true) {
    fighter.opponent->rotation.z = angle;
    if (!moving) {
        if (x < 0) {
            fighter.opponent->position.x = fighter.position.x - (-x) * fighter.direction;
        } else {
            fighter.opponent->position.x = fighter.position.x + x * fighter.direction;
        }
        fighter.opponent->position.y = fighter.position.y + y;
        return;
    }
    fighter.opponent->position.x = fighter.position.x + (fighter.speed.x + x) * fighter.direction;
    fighter.opponent->position.y = y ? fighter.position.y + y + fighter.speed.y
    : fighter.position.y + fighter.speed.y;
}

__forceinline void StartThrow(Suika& fighter, short sequence) {
    fighter.Stop();
    fighter.SetSequence(sequence);
    fighter.opponent->Stop();
    HoldOpponent(fighter, 70, 0, 0);
    fighter.opponent->SetAction(100);
}

__forceinline void ThrowCamera(Suika& fighter, bool enabled) {
    fighter.OverrideCameraX(enabled, fighter.position.x);
    fighter.OverrideCameraY(enabled, fighter.position.y);
}

// The jump rotates the opponent once. The spell holds position while
// the skill compensates for Suika's next movement step.
__forceinline void RotateOpponent(Suika& fighter, bool moving) {
    switch (fighter.frame) {
    case 0:
        HoldOpponent(fighter, 44, 128, -135, moving);
        break;
    case 1:
        HoldOpponent(fighter, 50, 85, -60, moving);
        break;
    case 2:
        HoldOpponent(fighter, 20, 60, -10, moving);
        break;
    case 3:
        HoldOpponent(fighter, -28, 50, 45, moving);
        break;
    case 4:
        HoldOpponent(fighter, -55, 100, 90, moving);
        break;
    case 5:
        HoldOpponent(fighter, -50, 140, 135, moving);
        break;
    case 6:
        HoldOpponent(fighter, -5, 150, 180, moving);
        break;
    }
}

__forceinline void ThrowImpact(Suika& fighter) {
    fighter.opponent->direction = -fighter.direction;
    fighter.opponent->speed.x = 0;
    fighter.opponent->speed.y = 0;
    fighter.opponent->SetAction(97);
    fighter.PlayCharacterSound(51);
    fighter.ShakeCamera(20);
    fighter.PlayCharacterSound(12);
    fighter.opponent->position.x = fighter.position.x + 60 * fighter.direction;
    fighter.opponent->position.y = fighter.opponent->GroundHeight();
    const int base = static_cast<int>(1500 + fighter.skill_levels[11] * 0.1f);
    fighter.ApplyDamage(static_cast<int>(base * fighter.skill_scale), 750, 1, true);
    fighter.CreateEffect(4, fighter.position.x + 37 * fighter.direction,
                         fighter.position.y + 10, fighter.direction, 1);
    fighter.opponent->rotation.z = 0;
    fighter.opponent->hit_stop = 44;
    float args[3] = { 0, 0, 2 };
    fighter.Spawn(858, fighter.position.x + 37 * fighter.direction, fighter.position.y,
                  fighter.direction, -1, args, 3);
}

__forceinline void TraceGround(Suika& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        float args[3];
        fighter.action_data[2] = static_cast<short>(RandomU32() % 35);
        args[0] = static_cast<float>(-20 - fighter.action_data[2]);
        args[1] = static_cast<float>(static_cast<short>(RandomU32() % 5 + 10));
        args[2] = 0;
        fighter.Spawn(807, fighter.position.x +
                      20 * (fighter.action_data[0] + 1) * fighter.direction,
                      fighter.position.y, fighter.direction, 1, args, 3);
        args[0] = static_cast<float>(RandomU32() % 360);
        args[1] = 0;
        args[2] = 1;
        fighter.Spawn(801, fighter.position.x +
                      20 * (fighter.action_data[0] + 1) * fighter.direction,
                      fighter.position.y, fighter.direction, 1, args, 3);
        if (fighter.action_data[0] == 1) {
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 120);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 5)) {
        fighter.action_data[0] = 1;
    }
}

__forceinline void ExpandMist(float& spread, const float& speed) {
    spread += speed;
}

} // namespace suika_update
