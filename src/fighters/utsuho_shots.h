#pragma once

#include "fighters/action_update.h"
#include "fighters/utsuho.h"

namespace utsuho_update {

using namespace action_update;

__forceinline void LandShot(Utsuho& fighter, short recovery) {
    fighter.SetSequence(recovery);
    fighter.air_moves = 0;
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
}

__forceinline void ChargeShot(Utsuho& fighter, int x, int y) {
    fighter.CreateEffect(62, fighter.position.x + x * fighter.direction,
                         fighter.position.y + y, fighter.direction, 1);
    fighter.NextSequence();
}

__forceinline void ReleaseLightShot(Utsuho& fighter, int id) {
    if (id == 401 || id == 405) {
        fighter.SpendSpirit(200, 45);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(30);
        fighter.PlayCharacterSound(2);
        float args[] = {0, 16, 0};
        fighter.Spawn(801, fighter.position.x + (id == 401 ? 53 : 71) * fighter.direction,
                      fighter.position.y + (id == 401 ? 181 : 148), fighter.direction, 1, args, 3);
    } else {
        // Object 800 follows the effect point until it sees the release signal.
        fighter.release_light_shot = true;
        if (id == 402) {
            fighter.TrackOpponent(-70, -90);
        } else if (id == 406) {
            fighter.TrackOpponent(70, 30);
        } else {
            fighter.TrackOpponent(20, -20);
        }
        fighter.SpendSpirit(200, 45);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(30);
    }
}

__forceinline bool BeginLightShot(Utsuho& fighter, int id) {
    const bool air = id >= 404;
    if (!air || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 3) {
            LandShot(fighter, 3);
            return false;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(id == 402 ? Character::kCrouching : Character::kIdle);
    }
    return true;
}

__forceinline bool LightShot(Utsuho& fighter, int id) {
    const bool air = id >= 404;
    const bool aimed = id != 401 && id != 405;
    if (!fighter.sequence) {
        if (aimed && EnteredFrame(fighter, 1)) {
            float args[] = {0, 0, 5};
            fighter.Spawn(800,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, args, 3);
        }
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            ChargeShot(fighter, id == 402 ? 33 : 53, id == 402 ? 126 : id == 404 ? 185 : 181);
            return false;
        }
        if (EnteredFrame(fighter, id == 402 ? 6 : 7)) {
            ReleaseLightShot(fighter, id);
        }
        if (air && EnteredFrame(fighter, 14)) {
            fighter.gravity.y = 0.5f;
        }
    }
    return true;
}

__forceinline void ReleaseChargedLightShot(Utsuho& fighter, int id) {
    const bool air = id >= 404;
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, id == 402 ? 1 : 3)) {
            ReleaseLightShot(fighter, id);
        }
        if (air && EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void FireHeavyShot(Utsuho& fighter, bool air, bool charged) {
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 60);
    fighter.PlayCharacterSound(3);
    float args[] = {0, 5, 0, charged ? 1.0f : 0.0f};
    fighter.Spawn(802, fighter.position.x + (air ? 30 : 26) * fighter.direction,
                  fighter.position.y + (air ? 150 : 137), fighter.direction, 1, args, 4);
}

__forceinline void HeavyShot(Utsuho& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 2) {
            LandShot(fighter, 2);
            return;
        }
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (air && EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5) && fighter.charging) {
            ChargeShot(fighter, air ? 4 : 6, air ? 128 : 120);
            return;
        }
        if (EnteredFrame(fighter, 6)) {
            FireHeavyShot(fighter, air, false);
        }
        if (air && EnteredFrame(fighter, 14)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 4)) {
            FireHeavyShot(fighter, air, true);
        }
        if (air && EnteredFrame(fighter, 12)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void FireBeam(Utsuho& fighter, int id) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(4);
    float args[] = {id == 412 ? -30.0f : id == 416 ? 45.0f : 0.0f, 0, 1};
    const int x = id == 412 ? 106 : id == 416 ? 65 : 137;
    const int y = id == 411 ? 136 : id == 412 ? 161 : id == 415 ? 149 : 43;
    fighter.Spawn(803, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, args, 3);
}

__forceinline void BeamShot(Utsuho& fighter, int id) {
    const bool air = id >= 415;
    if (!air || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence < 3 && fighter.IsLanding()) {
            LandShot(fighter, 3);
            return;
        }
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(id == 412 ? Character::kCrouching : Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(air ? Character::kFalling :
                          id == 412 ? Character::kCrouching : Character::kIdle);
        return;
    }
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (id == 412 && EnteredFrame(fighter, 5) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x, fighter.position.y + 256,
                                 fighter.direction, 1);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 7)) {
            FireBeam(fighter, id);
        }
        if (air && EnteredFrame(fighter, 18)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 15) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 2)) {
            FireBeam(fighter, id);
        }
        if (air && EnteredFrame(fighter, 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace utsuho_update
