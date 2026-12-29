#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sanae.h"
#include "fighters/sanae_update.h"
#include "fighters/spell_update.h"

namespace sanae_update {

using namespace action_update;

__forceinline void ExpandingOrbit(Sanae& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % 5 == 0) {
            fighter.PlayCharacterSound(100);
            float parameters[] = {0, 0, 0, fighter.action_values[0]};
            float x = Cos(0 - fighter.action_values[0]) * fighter.action_values[1] * 0.5f;
            float y = Sin(0 - fighter.action_values[0]) * fighter.action_values[1];
            fighter.Spawn(850,
                          fighter.position.x +
                              (fighter.attack_frame->effect_x + x) * fighter.direction,
                          fighter.position.y - fighter.attack_frame->effect_y + y,
                          fighter.direction, 1, parameters, 4);
            y *= -1;
            fighter.Spawn(850,
                          fighter.position.x +
                              (fighter.attack_frame->effect_x + x) * fighter.direction,
                          fighter.position.y - fighter.attack_frame->effect_y + y,
                          fighter.direction, 1, parameters, 4);
            fighter.action_values[0] += 35;
            fighter.action_values[1] += 7;
        }
        if (fighter.sequence_time > 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        CastAtAnchor(fighter, true);
    }
}

__forceinline void FivePoints(Sanae& fighter, bool air) {
    if (air) {
        if (LandSkill(fighter, 6)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 6)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 2 && !fighter.frame_time &&
        (fighter.frame == 6 || fighter.frame == 9 || fighter.frame == 12 ||
         fighter.frame == 15 || fighter.frame == 18)) {
        fighter.PlayCharacterSound(101);
        ++fighter.action_values[0];
        float parameters[] = {fighter.action_values[0] * 144 - 90, 150, 0};
        AnchorOrbit(fighter, 851, parameters);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= (air ? 28 : 20)) {
        fighter.NextSequence();
        if (air) {
            fighter.gravity.y = 0.5f;
        }
        return;
    }
}

__forceinline void GrowingStar(Sanae& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 1 && !fighter.frame_time &&
        (fighter.frame == 6 || fighter.frame == 9 || fighter.frame == 12 ||
         fighter.frame == 15 || fighter.frame == 3)) {
        fighter.PlayCharacterSound(103);
        float parameters[] = {fighter.action_values[0] * 144 - 90, 200, 4};
        AnchorOrbit(fighter, 852, parameters);
        fighter.action_values[0] += 1.5f;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(104);
        for (float i = 0; i < 5; ++i) {
            float parameters[] = {i * 72 - 90, fighter.action_values[0], 0};
            AnchorOrbit(fighter, 852, parameters);
        }
    }
    if (fighter.sequence == 2) {
        fighter.action_values[0] += 3;
        if (fighter.sequence_time >= 96) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 48) {
        fighter.NextSequence();
        return;
    }
}

__forceinline void Dive(Sanae& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.PlayCharacterSound(108);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(3);
            fighter.ShakeCamera(10);
            float parameters[] = {0, 40, 2};
            fighter.Spawn(855, fighter.position.x, fighter.position.y, fighter.direction, 1,
                          parameters, 3);
            parameters[2] = 4;
            fighter.Spawn(855, fighter.position.x, fighter.position.y, fighter.direction, 1,
                          parameters, 3);
            return;
        }
    }
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 30) {
        fighter.NextSequence();
        fighter.position.x = fighter.opponent->position.x - 20 * fighter.direction;
        fighter.PlayCharacterSound(107);
        fighter.position.y = 1000;
        fighter.speed.y = -65;
        fighter.gravity.y = 0.5f;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(106);
        for (float i = 0; i < 8; ++i) {
            float parameters[] = {45 * i, 10, 3};
            fighter.Spawn(855, fighter.position.x, fighter.position.y, fighter.direction,
                          1, parameters, 3);
        }
    }
}

__forceinline void ScatteredRays(Sanae& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    if (air && fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.SetSpellBackground(0, 2);
    }
    if ((air || fighter.sequence < 5) && fighter.action_data[0] > 0) {
        if (fighter.sequence <= 3 && fighter.action_data[0] % 4 == 1) {
            fighter.PlayCharacterSound(19);
            float parameters[] = {
                RandomRange(40) - 20.0f, 10, static_cast<float>(RandomRange(4)), 0
            };
            fighter.Spawn(859, fighter.position.x + fighter.direction * 25,
                          fighter.position.y + (air ? 107 : 87),
                          fighter.direction, 1, parameters, 4);
        }
        ++fighter.action_data[0];
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 40) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 40) {
        fighter.NextSequence();
        return;
    }
    if (air && fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(5);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        CastSpell(fighter, -23, air ? 106 : 94);
    }
    if (!air && EnteredSequence(fighter, 6)) {
        CastSpell(fighter, -25, 106);
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
    }
    if (!air && fighter.sequence == 7 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
    }
    if (air && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.3f;
    }
}

__forceinline void Crossfire(Sanae& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        CastAtAnchor(fighter, true);
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 1)) {
            fighter.PlayCharacterSound(114);
            float parameters[] = {0, 100, 0};
            fighter.Spawn(860, (fighter.direction == -1) * 1280,
                          800 - fighter.action_values[0] * 175,
                          fighter.direction, 1, parameters, 3);
            fighter.action_values[0] += 1;
        }
        if (EnteredFrame(fighter, 4)) {
            if (fighter.action_data[0] >= 4) {
                fighter.NextSequence();
                return;
            }
            ++fighter.action_data[0];
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.PlayCharacterSound(114);
            float parameters[] = {90, 100, 0};
            fighter.Spawn(860, (fighter.direction == -1) * 1280 +
                              (fighter.action_values[1] * 320 + 160) * fighter.direction,
                          960, fighter.direction, 1, parameters, 3);
            fighter.action_values[1] += 1;
        }
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 10)) {
        fighter.PlayCharacterSound(115);
        fighter.ShakeCamera(5);
    }
}

__forceinline void RecoilShot(Sanae& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x += 0.75f;
        if (fighter.speed.x > -1) {
            fighter.speed.x = -1;
        }
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 9)) {
        CastSpell(fighter, -23, 94);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(20);
        float parameters[] = {0, 25, 0, 0};
        fighter.speed.x = -25;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.5f;
        fighter.Spawn(860, fighter.position.x + fighter.direction * 73, fighter.position.y + 95,
                      fighter.direction, 1, parameters, 4);
        fighter.CreateEffect(127, fighter.position.x + fighter.direction * 200,
                             fighter.position.y, fighter.direction, -1);
    }
}

} // namespace sanae_update
