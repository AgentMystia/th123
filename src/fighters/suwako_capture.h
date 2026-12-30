#pragma once

#include "fighters/suwako_spells.h"

namespace suwako_update {

__forceinline void BeginCapture(Suwako& fighter) {
    fighter.SetSequence(3);
    fighter.action_data[1] = 60;
    fighter.action_data[2] = 150;

    float params[4] = {15, fighter.action_data[2], 254, 0};
    fighter.Spawn(1251, 0, 0, 1, -2, params, 4);
    params[0] = 0;
    params[1] = 0;
    params[2] = 6;
    fighter.Spawn(858, fighter.opponent->position.x, fighter.opponent->GroundHeight(), 1, 1, params, 3);
    params[0] = 0;
    params[1] = 0.3f;
    params[2] = 5;
    fighter.Spawn(858, fighter.opponent->position.x, fighter.opponent->position.y, 1, 2, params, 3);
    fighter.opponent->shadow = false;
    fighter.opponent->clamp_vertical = false;
    fighter.opponent->SetAction(100);
    fighter.opponent->Stop();
}

__forceinline void CaptureShot(Suwako& fighter, int side, bool outer) {
    float params[3];
    params[0] = 0;
    params[1] = RandomRange(outer ? 30 : 40) * 0.01f + (outer ? 0.7f : 0.3f);
    params[2] = 2;
    if (side == 1) {
        fighter.Spawn(858, fighter.opponent->position.x - (outer ? 250 : 150) - RandomRange(40),
                      fighter.position.y + (outer ? 10 : 30) + RandomRange(outer ? 20 : 25), 1, 1, params,
                      3);
    } else {
        fighter.Spawn(858, fighter.opponent->position.x + (outer ? 250 : 150) + RandomRange(40),
                      fighter.position.y + (outer ? 10 : 30) + RandomRange(outer ? 20 : 25), -1, 1,
                      params, 3);
    }
}

__forceinline void CaptureHit(Suwako& fighter) {
    fighter.PlayCommonSound(3);
    if (RandomRange(100) <= 50) {
        fighter.CreateEffect(8, fighter.opponent->position.x + 100 - RandomRange(200),
                             fighter.opponent->position.y - 0.0f + RandomRange(200), fighter.direction,
                             1);
    } else {
        fighter.CreateEffect(12, fighter.opponent->position.x + 100 - RandomRange(200),
                             fighter.opponent->position.y - 0.0f + RandomRange(200), fighter.direction,
                             1);
    }
    float damage = 50;
    if (fighter.weather == 1) {
        damage = 62.5f;
    }
    fighter.ApplyDamage(static_cast<int>(damage), 999, 1, true);
}

__forceinline void ReleaseCapture(Suwako& fighter) {
    fighter.PlayCharacterSound(114);
    float params[4] = {254, 10, 6, 0};
    fighter.Spawn(1250, 0, 0, 1, 3, params, 4);
    fighter.opponent->recovery_delay = 6000;
    fighter.opponent->limit = 100;
    fighter.opponent->position.y = fighter.opponent->GroundHeight() + 20;
    fighter.opponent->knockback.x = 5;
    fighter.opponent->knockback.y = 17.5f;
    fighter.opponent->SetAction(71);
    fighter.CreateEffect(4, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                         fighter.direction, 1);
    float damage = 5000;
    if (fighter.weather == 1) {
        damage = 6250;
    }
    fighter.ApplyDamage(static_cast<int>(damage), 850, 1, true);
    fighter.SetSequence(4);
    fighter.opponent->clamp_vertical = true;
    fighter.opponent->shadow = true;
}

__forceinline void CaptureSpell(Suwako& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && !fighter.frame_time) {
        if (fighter.frame == 3) {
            fighter.Stop();
            CastAtEffect(fighter);
        }
        if (EnteredFrame(fighter, 8)) {
            for (float i = 0; i < 20; ++i) {
                float params[3];
                params[0] = RandomRange(10);
                params[0] += i * 18;
                params[1] = RandomRange(120) * 0.1f + 4;
                params[2] = 1;
                fighter.Spawn(858, fighter.position.x + fighter.direction * 20, fighter.position.y,
                              fighter.direction, 1 - 2 * (Sin(-params[0]) > 0), params, 3);
            }
            fighter.PlayCharacterSound(112);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(858, fighter.position.x + fighter.direction * 20, fighter.position.y,
                      fighter.direction, -1, params, 3);
    }
    if (fighter.sequence == 1) {
        if (fighter.action_data[0] == 1) {
            BeginCapture(fighter);
            return;
        }
        if (fighter.sequence_time >= 150) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence != 3) {
        return;
    }
    if (fighter.sequence_time % 6 == 0) {
        fighter.opponent->position.y -= 1;
    }
    if (fighter.sequence_time == fighter.action_data[1]) {
        fighter.PlayCharacterSound(113);
        CaptureShot(fighter, 1, false);
    }
    if (fighter.sequence_time == fighter.action_data[1] + 5) {
        CaptureShot(fighter, -1, false);
    }
    if (fighter.sequence_time == fighter.action_data[1] + 10) {
        CaptureShot(fighter, -1, true);
    }
    if (fighter.sequence_time == fighter.action_data[1] + 15) {
        CaptureShot(fighter, 1, true);
    }
    if (fighter.sequence_time == fighter.action_data[2]) {
        float params[4] = {15, 150, 254, 0};
        fighter.Spawn(1251, 0, 0, 1, 2, params, 4);
    }
    if (fighter.sequence_time >= fighter.action_data[2] + 20 &&
        fighter.sequence_time <= fighter.action_data[2] + 135 && fighter.sequence_time % 4 == 0) {
        CaptureHit(fighter);
    }
    if (fighter.sequence_time == fighter.action_data[2] + 150) {
        ReleaseCapture(fighter);
    }
}

} // namespace suwako_update
