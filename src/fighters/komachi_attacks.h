#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/komachi.h"

namespace komachi_update {

using namespace action_update;

// The opening swing and its story counterpart slow the slide separately
// from the forward speed created by the attack.
__forceinline void OpeningStrike(Komachi& fighter, bool second) {
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    if (fighter.speed.x > 0 && (!second || fighter.frame >= 7)) {
        BrakeForward(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, second ? 4 : 2)) {
        fighter.PlayCommonSound(second ? 29 : 27);
        fighter.preserve_speed = false;
    }
    if (second && EnteredFrame(fighter, 3)) {
        fighter.speed.x = 10;
    }
    if (second && EnteredFrame(fighter, 7)) {
        fighter.speed.x *= 0.25f;
    }
}

// Sprites on the far side of the arc use the rear layer.
__forceinline void CoinRing(Komachi& fighter, int x, int step, int spread,
                            float speed, float* args) {
    for (int angle = 0; angle < 360; angle += step) {
        args[0] = angle + 30.0f + RandomRange(spread);
        args[1] = speed;
        args[2] = 2;
        if (args[0] >= 0 && args[0] <= 180) {
            fighter.Spawn(817, fighter.position.x + x * fighter.direction, fighter.position.y,
                          fighter.direction, 1, args, 3);
        } else {
            fighter.Spawn(817, fighter.position.x + x * fighter.direction, fighter.position.y,
                          fighter.direction, -1, args, 3);
        }
    }
}

__forceinline void CoinRing(Komachi& fighter, int x, int step, int spread, float speed = 10) {
    float args[3];
    CoinRing(fighter, x, step, spread, speed, args);
}

__forceinline void ChargedSwing(Komachi& fighter, bool low) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = false;
    }
    if (low && fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        if (!low) {
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (low) {
            if (EnteredFrame(fighter, 3)) {
                if (fighter.charging) {
                    fighter.NextSequence();
                    fighter.CreateEffect(62, fighter.position.x - 45 * fighter.direction,
                                         fighter.position.y + 40, fighter.direction, 1);
                    return;
                }
                fighter.PlayCommonSound(29);
            }
        } else {
            if (EnteredFrame(fighter, 4) && fighter.charging) {
                fighter.NextSequence();
                fighter.CreateEffect(62, fighter.position.x + 246 * fighter.direction,
                                     fighter.position.y + 90, fighter.direction, 1);
                return;
            }
            if (EnteredFrame(fighter, 1)) {
                fighter.PlayCommonSound(29);
                fighter.speed.x = 20;
            }
        }
        if (!low && fighter.frame >= 2) {
            BrakeForward(fighter, 5);
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 1)) {
            fighter.PlayCommonSound(29);
            CoinRing(fighter, 228, 45, 40);
        }
        if (!low) {
            BrakeForward(fighter, 5);
        }
    }
}

__forceinline void AerialSwing(Komachi& fighter, short sound_frame, unsigned sound) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.SetAction(Character::kLand);
        fighter.position.y = fighter.GroundHeight();
        fighter.gravity.y = 0;
        fighter.speed.y = 0;
        return;
    }
    AdvanceOrFall(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, sound_frame)) {
            fighter.PlayCommonSound(sound);
        }
    }
}

// Coin volleys cycle through three sprites. The timer counts animation
// updates even on the final frames after the last coin has been released.
enum Volley {
    kForwardCoins,
        kLowCoins,
        kAirCoins,
        kRisingCoins,
        kStraightCoins,
        kDivingCoins
};

__forceinline void ThrowCoins(Komachi& fighter, Volley type, int count, int x, int y) {
    if (!(fighter.action_data[1] % 2) && fighter.action_data[2] < count) {
        fighter.PlayCharacterSound(0);
        float args[3];
        if (type == kForwardCoins || type == kLowCoins) {
            args[0] = fighter.action_values[2] - fighter.action_data[2] * 5.0f + count * 2.5f;
        } else if (type == kStraightCoins) {
            args[0] = fighter.action_values[2] - fighter.action_data[2] + 6.0f;
        } else {
            args[0] = fighter.action_data[2] * 5.0f + fighter.action_values[2] - count * 2.5f;
        }
        args[1] = type == kStraightCoins ? fighter.action_data[2] * 1.5f + 9.0f
        : fighter.action_data[2] + 10.0f;
        args[2] = static_cast<float>(fighter.action_data[2] % 3);
        fighter.Spawn(800, type == kRisingCoins ? fighter.position.x - x * fighter.direction :
                      fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
        ++fighter.action_data[2];
    }
    ++fighter.action_data[1];
}

__forceinline void AimSpirit(Komachi& fighter, float low, float high) {
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < low) {
        fighter.action_values[2] = low;
    }
    if (fighter.action_values[2] > high) {
        fighter.action_values[2] = high;
    }
}

__forceinline void StartCoins(Komachi& fighter, Volley type, float low, float high) {
    fighter.GainCardGauge(30);
    if (type == kStraightCoins) {
        fighter.action_values[2] = 0;
    } else {
        if (type == kDivingCoins) {
            fighter.action_data[0] = 1;
        }
        AimSpirit(fighter, low, high);
    }
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 45);
}

__forceinline bool AdvanceSpirits(Komachi& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence < 2 && fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return false;
        }
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    return true;
}

__forceinline void SpiritShot(Komachi& fighter, bool air) {
    if (!AdvanceSpirits(fighter, air)) {
        return;
    }
    if (air) {
        if (EnteredSequence(fighter, 1) || EnteredSequence(fighter, 2)) {
            fighter.SetAction(Character::kFalling);
            return;
        }
    } else if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5)) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 60);
            fighter.PlayCharacterSound(1);
            AimSpirit(fighter, -40, 40);
            float args[3] = {fighter.action_values[2], 3, 0};
            fighter.Spawn(801, fighter.position.x + (air ? 65 : 87) * fighter.direction,
                          fighter.position.y + (air ? 175 : 184), fighter.direction, 1, args, 3);
        }
        if (air && EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

// Create each spirit on the arc in front of the scythe. The two sides
// are released in positive then negative angular order.
__forceinline void SpawnSpirit(Komachi& fighter, bool air, int y, float* args) {
    if (air) {
        fighter.Spawn(801, fighter.position.x + Cos(-args[0]) * 150 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 150 + y, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(801, fighter.position.x + (Cos(-args[0]) * 150 + 35) * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 150 + y, fighter.direction, 1, args, 3);
    }
}

__forceinline void SpiritPair(Komachi& fighter, bool air, int y, float* args,
                              float spread, float speed) {
    args[0] = fighter.action_values[2] + spread;
    args[1] = speed;
    args[2] = 2;
    SpawnSpirit(fighter, air, y, args);
    args[0] = fighter.action_values[2] - spread;
    SpawnSpirit(fighter, air, y, args);
}

__forceinline void ReleaseSpirits(Komachi& fighter, bool air, bool dive, bool charged) {
    if (dive) {
        fighter.speed.x = -5;
        fighter.speed.y = 7.5f;
        fighter.gravity.y = 0.5f;
    }
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(2);
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    AimSpirit(fighter, dive ? 40 : -10, dive ? 70 : 10);
    const int y = air ? (dive ? 100 : 140) : 120;
    float args[3];
    SpiritPair(fighter, air, y, args, air && !dive ? 15 : 10, 20);
    if (charged) {
        SpiritPair(fighter, air, y, args, air ? (dive ? 5 : 10) : 7, dive ? 16 : 24);
    }
}

__forceinline void GroundFan(Komachi& fighter) {
    AdvanceSpirits(fighter, false);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5) && fighter.charging) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - 80 * fighter.direction,
                                 fighter.position.y + 164, fighter.direction, 1);
            return;
        }
        if (EnteredFrame(fighter, 8)) {
            ReleaseSpirits(fighter, false, false, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 8)) {
        ReleaseSpirits(fighter, false, false, true);
    }
}

__forceinline void ScatteredSpirit(Komachi& fighter, float* args) {
    args[0] = static_cast<float>(RandomRange(80)) - 40;
    args[1] = static_cast<float>(RandomRange(80)) - 40;
    fighter.Spawn(801, fighter.position.x + 84 * fighter.direction,
                  fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void ChargeParticle(Komachi& fighter) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = static_cast<float>(RandomRange(150)) + 250;
    args[2] = 0;
    fighter.Spawn(822, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void ScatterSpirits(Komachi& fighter, float* args) {
    args[0] = 0;
    args[1] = 88;
    args[2] = 4;
    fighter.Spawn(801, fighter.position.x + 84 * fighter.direction,
                  fighter.position.y, fighter.direction, -1, args, 3);
    ScatteredSpirit(fighter, args);
    ScatteredSpirit(fighter, args);
}

__forceinline void SpiritCharge(Komachi& fighter) {
    AdvanceSpirits(fighter, false);
    if (fighter.sequence == 1) {
        if ((!fighter.charging && fighter.sequence_time >= 2) || fighter.sequence_time >= 120) {
            fighter.NextSequence();
            return;
        }
        if (fighter.charging && fighter.sequence_time >= 10) {
            fighter.collision = AttackObject::kHitContact;
            if (fighter.input.buttons[0] > 0 || fighter.input.buttons[1] > 0) {
                fighter.SetSequence(3);
                fighter.GainCardGauge(25);
                fighter.SpendSpirit(200, 60);
                return;
            }
        }
        if (!(fighter.sequence_time % 3)) {
            ChargeParticle(fighter);
        }
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 3)) {
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        fighter.PlayCommonSound(55);
        fighter.spirit_trigger_time = 10;
        fighter.SpendSpirit(200, 60);
        fighter.PlayCharacterSound(15);
        float args[3];
        ScatterSpirits(fighter, args);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void GroundCoins(Komachi& fighter, Volley type) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (fighter.action_data[0] == 1) {
        if (!fighter.sequence) {
            ThrowCoins(fighter, type, 6, 113, 128);
        }
        if (fighter.sequence == 1) {
            ThrowCoins(fighter, type, 10, 113, 128);
        }
    }
}

} // namespace komachi_update
