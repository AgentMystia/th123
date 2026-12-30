#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/chirno.h"

namespace chirno_update {

using namespace action_update;

__forceinline int IceChargeInterval(const Chirno& fighter) {
    int interval = 15;
    if (fighter.skill_levels[0] >= 1) {
        interval = 12;
    }
    if (fighter.skill_levels[0] >= 2) {
        interval = 11;
    }
    if (fighter.skill_levels[0] >= 3) {
        interval = 10;
    }
    if (fighter.skill_levels[0] >= 4) {
        interval = 8;
    }
    return interval;
}

__forceinline void SpawnIcicleVolley(Chirno& fighter) {
    fighter.PlayCharacterSound(5);
    --fighter.action_data[0];
    fighter.TrackOpponent(10.0f, -10.0f);
    float params[3] = {fighter.aim_angle, 35.0f, 5.0f};
    fighter.Spawn(810, fighter.position.x + 65 * fighter.direction,
                  fighter.position.y + 117, fighter.direction, 1, params, 3);
    params[2] = 4.0f;
    fighter.Spawn(810, fighter.position.x + 65 * fighter.direction,
                  fighter.position.y + 117, fighter.direction, 1, params, 3);
}

__forceinline void Skill500(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(0);
    }
    if (fighter.sequence == 1) {
        if (!fighter.charging || fighter.sequence_time > 180) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time == 0) {
            fighter.PlayCharacterSound(18);
            float params[3] = {0, 0, 0};
            fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                          fighter.direction, 1, params, 3);
        }
        const int interval = IceChargeInterval(fighter);
        ++fighter.action_data[1];
        if (fighter.action_data[1] % interval == 0) {
            ++fighter.action_data[0];
            if (fighter.action_data[0] == 10) {
                float params[3] = {7.0f, 0.4f, 10.0f};
                fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                              fighter.direction, 1, params, 3);
                fighter.PlayCharacterSound(15);
            }
        }
        if (fighter.action_data[0] > 10) {
            fighter.action_data[0] = 10;
        }
        if (fighter.skill_levels[0] >= 1 && fighter.input.buttons[2] >= 1) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(20);
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[2] = 1;
    }
    if (fighter.sequence == 3 && fighter.action_data[0] <= 0) {
        fighter.NextSequence();
        return;
    }
    if (fighter.action_data[2] == 1 && fighter.action_data[0] > 0) {
        if (fighter.action_data[3] % 5 == 0) {
            SpawnIcicleVolley(fighter);
        }
        ++fighter.action_data[3];
    }
}

__forceinline void Skill501(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(0);
    }
    if (fighter.sequence == 1) {
        if ((!fighter.charging && fighter.sequence_time > 10) || fighter.sequence_time > 180) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time == 0) {
            fighter.PlayCharacterSound(18);
            float params[3] = {0, 0, 0};
            fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                          fighter.direction, 1, params, 3);
        }
        const int interval = IceChargeInterval(fighter);
        ++fighter.action_data[1];
        if (fighter.action_data[1] % interval == 0) {
            ++fighter.action_data[0];
            if (fighter.action_data[0] == 15) {
                float params[3] = {7.0f, 0.4f, 10.0f};
                fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                              fighter.direction, 1, params, 3);
                fighter.PlayCharacterSound(15);
            }
        }
        if (fighter.action_data[0] > 15) {
            fighter.action_data[0] = 15;
        }
        if (fighter.skill_levels[0] >= 1 && fighter.input.buttons[1] >= 1) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(20);
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[2] = 1;
    }
    if (fighter.sequence == 3 && fighter.action_data[0] <= 0) {
        fighter.NextSequence();
        return;
    }
    if (fighter.action_data[2] == 1 && fighter.action_data[0] > 0) {
        if (fighter.action_data[3] % 5 == 0) {
            SpawnIcicleVolley(fighter);
        }
        ++fighter.action_data[3];
    }
}

__forceinline void Skill502(Chirno& fighter) {
    if (fighter.sequence == 6) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            fighter.Stop();
            return;
        }
    }
    fighter.skill_index = 0;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(9);
    }
    if (EnteredSequence(fighter, 6)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 1) {
        if (!fighter.charging || fighter.sequence_time > 180) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time == 0) {
            fighter.PlayCharacterSound(18);
            float params[3] = {0, 0, 0};
            fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                          fighter.direction, 1, params, 3);
        }
        const int interval = IceChargeInterval(fighter);
        ++fighter.action_data[1];
        if (fighter.action_data[1] % interval == 0) {
            ++fighter.action_data[0];
            if (fighter.action_data[0] == 10) {
                float params[3] = {7.0f, 0.4f, 10.0f};
                fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                              fighter.direction, 1, params, 3);
                fighter.PlayCharacterSound(15);
            }
        }
        if (fighter.action_data[0] > 10) {
            fighter.action_data[0] = 10;
        }
        if (fighter.skill_levels[0] >= 1 && fighter.input.buttons[2] >= 1) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(20);
            fighter.gravity.y = 0.5f;
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[2] = 1;
    }
    if (fighter.sequence == 3 && fighter.action_data[0] <= 0) {
        fighter.NextSequence();
        return;
    }
    if (fighter.action_data[2] == 1 &&
        (fighter.sequence == 2 || fighter.sequence == 3 || fighter.sequence == 4) &&
        fighter.action_data[0] > 0) {
        if (fighter.action_data[3] % 5 == 0) {
            SpawnIcicleVolley(fighter);
        }
        ++fighter.action_data[3];
    }
    if (fighter.sequence == 4 && !fighter.frame_time && fighter.frame == 3) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void Skill503(Chirno& fighter) {
    if (fighter.sequence == 6) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            fighter.Stop();
            return;
        }
    }
    fighter.skill_index = 0;
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(9);
    }
    if (EnteredSequence(fighter, 6)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 1) {
        if ((!fighter.charging && fighter.sequence_time > 10) || fighter.sequence_time > 180) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time == 0) {
            fighter.PlayCharacterSound(18);
            float params[3] = {0, 0, 0};
            fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                          fighter.direction, 1, params, 3);
        }
        const int interval = IceChargeInterval(fighter);
        ++fighter.action_data[1];
        if (fighter.action_data[1] % interval == 0) {
            ++fighter.action_data[0];
            if (fighter.action_data[0] == 15) {
                float params[3] = {7.0f, 0.4f, 10.0f};
                fighter.Spawn(810, fighter.position.x, fighter.position.y + 220,
                              fighter.direction, 1, params, 3);
                fighter.PlayCharacterSound(15);
            }
        }
        if (fighter.action_data[0] > 15) {
            fighter.action_data[0] = 15;
        }
        if (fighter.skill_levels[0] >= 1 && fighter.input.buttons[1] >= 1) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(20);
            fighter.gravity.y = 0.5f;
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[2] = 1;
    }
    if (fighter.sequence == 3 && fighter.action_data[0] <= 0) {
        fighter.NextSequence();
        return;
    }
    if (fighter.action_data[2] == 1 &&
        (fighter.sequence == 2 || fighter.sequence == 3 || fighter.sequence == 4) &&
        fighter.action_data[0] > 0) {
        if (fighter.action_data[3] % 5 == 0) {
            SpawnIcicleVolley(fighter);
        }
        ++fighter.action_data[3];
    }
    if (fighter.sequence == 4 && !fighter.frame_time && fighter.frame == 3) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void Skill505(Chirno& fighter, int wait_frames, float offset) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 1 && fighter.sequence_time >= wait_frames) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(6);
        float params[4] = {0, 0, 10.0f, offset};
        fighter.Spawn(811, fighter.position.x + 150 * fighter.direction,
                      fighter.GroundHeight(fighter.position.x + 150 * fighter.direction),
                      fighter.direction, 1, params, 4);
        params[2] = 4.0f;
        fighter.Spawn(811, fighter.position.x + 150 * fighter.direction,
                      fighter.GroundHeight(fighter.position.x + 150 * fighter.direction),
                      fighter.direction, 1, params, 4);
    }
}

__forceinline void Skill510(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.PlayCharacterSound(8);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        float params[3] = {0, 15.0f, 0};
        fighter.Spawn(812, fighter.position.x + 86 * fighter.direction,
                      fighter.position.y + 117, fighter.direction, 1, params, 3);
        params[0] = -30.0f;
        fighter.Spawn(812, fighter.position.x + 86 * fighter.direction,
                      fighter.position.y + 117, fighter.direction, 1, params, 3);
        params[0] = 30.0f;
        fighter.Spawn(812, fighter.position.x + 86 * fighter.direction,
                      fighter.position.y + 117, fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 8) {
        fighter.NextSequence();
    }
}

__forceinline void Skill512(Chirno& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(5);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    fighter.skill_index = 8;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(9);
        return;
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 2) {
        fighter.PlayCharacterSound(8);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        float params[3] = {0, 15.0f, 0};
        fighter.Spawn(812, fighter.position.x + 86 * fighter.direction,
                      fighter.position.y + 117, fighter.direction, 1, params, 3);
        params[0] = -30.0f;
        fighter.Spawn(812, fighter.position.x + 86 * fighter.direction,
                      fighter.position.y + 117, fighter.direction, 1, params, 3);
        params[0] = 30.0f;
        fighter.Spawn(812, fighter.position.x + 86 * fighter.direction,
                      fighter.position.y + 117, fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= 8) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 4 && !fighter.frame_time && fighter.frame == 2) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void Skill520(Chirno& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    if (!(heavy ? fighter.input.buttons[2] : fighter.input.buttons[1])) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1) {
        fighter.speed.x += heavy ? 0.05f : 0.2f;
        if (fighter.speed.x > 12.5) {
            fighter.speed.x = 12.5f;
        }
        if (fighter.action_data[0] == 1) {
            fighter.speed.x *= -0.5;
            fighter.NextSequence();
            fighter.ShakeCamera(5.0f);
            return;
        }
        if (fighter.sequence_time >= 120 || (!fighter.charging && fighter.sequence_time >= 30)) {
            fighter.SetSequence(3);
            return;
        }
    }
    if (fighter.sequence == 2) {
        fighter.speed.x += 0.25;
        if (fighter.skill_levels[1] >= 3) {
            fighter.speed.x += 0.1f;
        }
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.x -= 0.25;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 6) {
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(9);
            float params[3] = {0, 0, heavy ? 6.0f : 5.0f};
            fighter.Spawn(815, fighter.position.x + 90 * fighter.direction,
                          fighter.position.y + 50, fighter.direction, -1, params, 3);
            params[2] = 4.0f;
            fighter.Spawn(815, fighter.position.x + 90 * fighter.direction,
                          fighter.position.y + 50, fighter.direction, 1, params, 3);
        }
        if (fighter.frame == 6) {
            if (!heavy) {
                if (fighter.skill_levels[1] >= 1 && fighter.frame_time >= 2) {
                    fighter.NextFrame();
                    return;
                }
            } else {
                if (fighter.skill_levels[1] >= 1 && fighter.frame_time >= 15) {
                    fighter.NextFrame();
                    return;
                }
                if (fighter.skill_levels[1] >= 4 && fighter.frame_time >= 11) {
                    fighter.NextFrame();
                    return;
                }
            }
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 3.0f;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(0);
    }
}

__forceinline void Skill525(Chirno& fighter, bool heavy) {
    fighter.skill_index = 5;
    if (fighter.sequence == 1) {
        if (fighter.collision != AttackObject::kNoContact) {
            fighter.PlayCharacterSound(4);
            fighter.SetSequence(2);
            fighter.speed.x = -8.0f;
            return;
        }
        if (fighter.sequence_time >= (heavy ? 30 : 20)) {
            fighter.SetSequence(3);
            fighter.speed.x = 10.0f;
            return;
        }
    }
    if (fighter.sequence == 2) {
        fighter.speed.x += 0.5;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.x -= 0.5;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(11);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y,
                             fighter.direction, -1);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.speed.x = heavy ? 25.0f : 15.0f;
        float params[3] = {0, 0, 5.0f};
        fighter.Spawn(816, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, params, 3);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(0);
    }
}

__forceinline void Skill527(Chirno& fighter, bool heavy) {
    fighter.skill_index = 5;
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        if (fighter.collision != AttackObject::kNoContact) {
            fighter.PlayCharacterSound(4);
            fighter.SetSequence(2);
            fighter.speed.x = -5.0f;
            fighter.speed.y = 7.0f;
            fighter.gravity.y = 0.5f;
            return;
        }
        if (fighter.sequence_time >= (heavy ? 30 : 20)) {
            fighter.SetSequence(3);
            fighter.speed.x = 6.0f;
            fighter.gravity.y = 0.35f;
            return;
        }
    }
    if (fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(11);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y,
                             fighter.direction, -1);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.speed.x = heavy ? 25.0f : 15.0f;
        float params[3] = {0, 0, 5.0f};
        fighter.Spawn(816, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, params, 3);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(9);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(9);
        return;
    }
}

__forceinline void Skill530(Chirno& fighter, bool heavy) {
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    fighter.skill_index = 9;
    if (fighter.action_data[0] % 2 == 0 && fighter.sequence <= 3) {
        float params[3] = {static_cast<float>(RandomRange(360)),
                           static_cast<float>(RandomRange(2)) + 2.0, 2.0f};
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 3) {
        float params[3] = {static_cast<float>(RandomRange(360)),
                           static_cast<float>(RandomRange(5)) + 5.0, 3.0f};
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, params, 3);
        if (fighter.collision != AttackObject::kNoContact &&
            ++fighter.action_data[1] >= 2) {
            fighter.action_data[1] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    ++fighter.action_data[0];
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(20);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.speed.x = 0;
        fighter.speed.y = heavy ? 17.5f : 13.5f;
        fighter.gravity.y = heavy ? 0.4f : 0.5f;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(12);
        fighter.collision_limit = 4;
        if (fighter.skill_levels[9] >= 2) {
            fighter.collision_limit = 5;
        }
        if (fighter.skill_levels[9] >= 4) {
            fighter.collision_limit = 6;
        }
        fighter.collision = AttackObject::kNoContact;
        fighter.speed.x = 20.0f;
        fighter.speed.y = -20.0f;
    }
}

__forceinline void Skill532(Chirno& fighter, bool heavy) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(2);
            return;
        }
    }
    fighter.skill_index = 9;
    if (fighter.action_data[0] % 2 == 0 && fighter.sequence <= 1) {
        float params[3] = {static_cast<float>(RandomRange(360)),
                           static_cast<float>(RandomRange(2)) + 2.0, 2.0f};
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, params, 3);
    }
    if (fighter.sequence == 1 || (fighter.sequence == 0 && fighter.frame >= 4)) {
        if (!heavy) {
            ++fighter.action_data[2];
        }
        float params[3] = {static_cast<float>(RandomRange(360)),
                           static_cast<float>(RandomRange(5)) + 5.0, 3.0f};
        fighter.Spawn(817, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, params, 3);
        if (fighter.collision != AttackObject::kNoContact) {
            ++fighter.action_data[1];
            if (fighter.action_data[1] >= 2) {
                fighter.action_data[1] = 0;
                fighter.collision = AttackObject::kNoContact;
            }
        }
    }
    ++fighter.action_data[0];
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 4) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(12);
        fighter.collision_limit = heavy ? 4 : 3;
        if (fighter.skill_levels[9] >= 2) {
            fighter.collision_limit = heavy ? 5 : 4;
        }
        if (fighter.skill_levels[9] >= 4) {
            fighter.collision_limit = heavy ? 6 : 5;
        }
        fighter.collision = AttackObject::kNoContact;
        fighter.speed.x = 20.0f;
        fighter.speed.y = -20.0f;
    }
    if (!heavy && fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 2 && fighter.action_data[2] <= 8) {
            fighter.SetFrame(4);
        }
        if (!fighter.frame_time && fighter.frame == 3 && fighter.action_data[2] <= 16) {
            fighter.SetFrame(4);
        }
    }
}

__forceinline void Skill540(Chirno& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 2;
    if (!(heavy ? fighter.input.buttons[2] : fighter.input.buttons[1])) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 2) {
        fighter.PlayCharacterSound(18);
        float params[3] = {0, 0, 5.0f};
        fighter.Spawn(820,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                      params, 3);
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && !fighter.frame && !fighter.charging) {
            fighter.NextSequence();
            return;
        }
        if (!fighter.charging && fighter.sequence_time >= 7) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 1) {
        fighter.PlayCharacterSound(13);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
    }
}

__forceinline void Skill542(Chirno& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence <= 1 && !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(9);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(9);
        return;
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 6) {
        fighter.PlayCharacterSound(7);
        fighter.speed.x = -4.0f;
        fighter.speed.y = 8.0f;
        fighter.gravity.y = 0.5f;
        fighter.collision = AttackObject::kHitContact;
        float params[3] = {0, 0, 1.0f};
        fighter.Spawn(820, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 62, fighter.direction, 1, params, 3);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
}

__forceinline void Skill545(Chirno& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    if (fighter.sequence <= 1 &&
        !(heavy ? fighter.input.buttons[2] : fighter.input.buttons[1])) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(0);
        return;
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        fighter.PlayCharacterSound(14);
        float params[3] = {heavy ? -45.0f : 0, 6.0f, 0};
        fighter.Spawn(821, fighter.position.x + 30 * fighter.direction,
                      fighter.position.y + 120, fighter.direction, 1, params, 3);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        for (float i = 0; i < 12; ++i) {
            params[0] = i * 30.0;
            params[1] = Sin(-params[0]) * 20.0 + 7.0;
            params[2] = 4.0f;
            fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, params, 3);
        }
    }
}

__forceinline void Skill547(Chirno& fighter, bool heavy) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 6;
    if (fighter.sequence <= 1 && !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.SetSequence(2);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || EnteredSequence(fighter, 2)) {
        fighter.SetAction(9);
        return;
    }
    if (fighter.sequence == 0) {
        if (!fighter.frame_time && fighter.frame == 3) {
            fighter.PlayCharacterSound(14);
            float params[3] = {heavy ? 45.0f : 0, 6.0f, 0};
            fighter.Spawn(821, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 120, fighter.direction, 1, params, 3);
            fighter.SpendSpirit(200, 120);
            fighter.collision = AttackObject::kHitContact;
            fighter.GainCardGauge(50);
            for (float i = 0; i < 12; ++i) {
                params[0] = i * 30.0;
                params[1] = Sin(-params[0]) * 20.0 + 7.0;
                params[2] = 4.0f;
                fighter.Spawn(805, fighter.position.x + 30 * fighter.direction,
                              fighter.position.y + 120, fighter.direction, 1, params, 3);
            }
        }
        if (!fighter.frame_time && fighter.frame == 12) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void Skill550(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 10;
    if (fighter.Advance()) {
        fighter.SetAction(3);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(3);
        return;
    }
    if (fighter.sequence == 0) {
        if (fighter.frame == 3 && fighter.frame_time >= 15 &&
            fighter.owner->skill_levels[10] >= 4) {
            fighter.NextFrame();
            return;
        }
        if (fighter.action_data[0] == 1) {
            fighter.NextSequence();
            float params[3] = {0, 0, 5.0f};
            fighter.Spawn(822, fighter.opponent->position.x,
                          fighter.opponent->position.y, -fighter.direction, 1, params, 3);
            fighter.PlayCharacterSound(19);
            return;
        }
        if (!fighter.frame_time && fighter.frame == 5) {
            fighter.PlayCharacterSound(16);
            float params[3] = {0, 15.0f, 0};
            fighter.Spawn(822, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 55, fighter.direction, 1, params, 3);
            params[0] = -45.0f;
            fighter.Spawn(822, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 55, fighter.direction, 1, params, 3);
            params[0] = 45.0f;
            fighter.Spawn(822, fighter.position.x + 30 * fighter.direction,
                          fighter.position.y + 55, fighter.direction, 1, params, 3);
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(50);
        }
    }
    if (fighter.sequence == 2) {
        if (!fighter.frame_time && fighter.frame == 6) {
            fighter.speed.x = 20.0f;
        }
        if (fighter.frame >= 6) {
            fighter.speed.x -= 0.75;
            if (fighter.speed.x < 0) {
                fighter.speed.x = 0;
            }
        }
    }
}

__forceinline void Skill551(Chirno& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 10;
    if (fighter.Advance()) {
        fighter.SetAction(9);
    }
    if (!fighter.frame_time && fighter.frame == 5) {
        float params[3] = {180.0f, 20.0f, static_cast<float>(RandomRange(6))};
        fighter.Spawn(822, fighter.position.x + 53 * fighter.direction,
                      fighter.position.y + 124, fighter.direction, 1, params, 3);
    }
}

__forceinline void SpawnFrostRing(Chirno& fighter, float speed, bool collision_first) {
    if (collision_first) {
        fighter.collision = AttackObject::kHitContact;
    }
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(17);
    if (!collision_first) {
        fighter.collision = AttackObject::kHitContact;
    }
    float params[3];
    for (float i = 0; i < 8; ++i) {
        params[0] = i * 45.0 + 22.5;
        params[1] = speed;
        params[2] = 0;
        fighter.Spawn(825,
                      fighter.position.x + Cos(-params[0]) * 75.0 * fighter.direction,
                      Sin(-params[0]) * 75.0 + fighter.position.y + 100.0,
                      fighter.direction, 1, params, 3);
    }
    params[2] = 3.0f;
    fighter.Spawn(825, fighter.position.x, fighter.position.y + 100.0,
                  fighter.direction, 1, params, 3);
}

__forceinline void Skill560(Chirno& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    if (fighter.sequence == 1 && fighter.sequence_time >= (heavy ? 48 : 40)) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && fighter.frame <= 2) {
        if (fighter.skill_levels[3] >= 4 && fighter.frame_time >= fighter.duration - 2) {
            fighter.NextFrame();
        }
        if (fighter.skill_levels[3] >= 2 && fighter.frame_time >= fighter.duration - 1) {
            fighter.NextFrame();
        }
    }
    if (!fighter.frame_time && fighter.frame == 3) {
        SpawnFrostRing(fighter, heavy ? 25.0f : 18.0f, false);
    }
}

__forceinline void Skill562(Chirno& fighter, bool heavy) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence != 1 && fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
            return;
        }
    }
    fighter.skill_index = 3;
    if (fighter.sequence == 1 && fighter.sequence_time >= (heavy ? 48 : 40)) {
        fighter.NextSequence();
        fighter.gravity.y = 0.5f;
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(9);
    }
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        SpawnFrostRing(fighter, heavy ? 25.0f : 18.0f, true);
    }
}

__forceinline void Skill565(Chirno& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 7;
    if (!(heavy ? fighter.input.buttons[2] : fighter.input.buttons[1])) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1) {
        const int seq_time = fighter.sequence_time;
        if (seq_time >= 15 && !fighter.charging) {
            fighter.NextSequence();
            return;
        }
        if (seq_time >= 60) {
            fighter.NextSequence();
            return;
        }
        const int interval = heavy ? 4 : 6;
        const int limit = heavy ? fighter.skill_levels[7] * 2 + 7 : fighter.skill_levels[7] + 5;
        if (seq_time % interval == 0 && fighter.action_data[0] < limit) {
            float params[3] = {
                static_cast<float>(-60.0 - Sin(static_cast<float>(fighter.sequence_time * 17.0)) * 15.0),
                20.0f, 6.0f};
            const float y = Sin(static_cast<float>(fighter.sequence_time * 23.0)) * 15.0 +
                            fighter.position.y;
            const float x_offset = Sin(static_cast<float>(fighter.sequence_time * 47.0)) *
                                       (heavy ? 10.0 : 20.0) +
                                   fighter.action_data[0] * (heavy ? 60.0 : 20.0);
            const int behind = y >= fighter.position.y ? 1 : 0;
            fighter.Spawn(826, fighter.position.x + fighter.direction * x_offset,
                          y - 120.0, fighter.direction, static_cast<char>(1 - behind * 2),
                          params, 3);
            fighter.PlayCharacterSound(0);
            ++fighter.action_data[0];
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        float params[3] = {0, 0, 4.0f};
        fighter.Spawn(826, fighter.position.x, fighter.position.y,
                      fighter.direction, -1, params, 3);
        fighter.collision = AttackObject::kHitContact;
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 4) {
        fighter.PlayCharacterSound(6);
    }
}

__forceinline void Skill567(Chirno& fighter, bool heavy) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 5) {
        fighter.SetSequence(5);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (fighter.sequence < 2 &&
        !(heavy ? fighter.input.buttons[2] : fighter.input.buttons[1])) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[2] = -static_cast<short>(
            Atan2(fighter.opponent->position.y - fighter.position.y,
                  (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
        if (fighter.action_data[2] < -10) {
            fighter.action_data[2] = -10;
        }
        if (fighter.action_data[2] > 10) {
            fighter.action_data[2] = 10;
        }
        fighter.PlayCharacterSound(29);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        float params[3] = {0, 0, fighter.skill_levels[7] > 3 ? 6.0f : 0};
        if (fighter.action_data[4] == 1) {
            fighter.Spawn(826, fighter.position.x + 48 * fighter.direction,
                          fighter.position.y + 104, fighter.direction, 1, params, 3);
        } else {
            fighter.Spawn(826, fighter.position.x + 48 * fighter.direction,
                          fighter.position.y + 104, fighter.direction, 1, params, 3);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float params[3] = {0, 0, 4.0f};
        fighter.Spawn(826, fighter.position.x - 48 * fighter.direction,
                      fighter.position.y + 104, fighter.direction, 1, params, 3);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(9);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 10 &&
        (!fighter.charging || fighter.sequence_time > 25)) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 40) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 4 && !fighter.frame_time && fighter.frame == 5) {
        fighter.gravity.y = 0.6f;
    }
}

__forceinline void Skill570(Chirno& fighter, bool heavy) {
    fighter.skill_index = 11;
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] >= 10) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(2);
            float params[3];
            params[0] = 0;
            params[1] = 0;
            if (fighter.skill_levels[11] >= 3) {
                params[2] = 12.0f;
                fighter.Spawn(827, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, params, 3);
            } else {
                params[2] = 9.0f;
                fighter.Spawn(827, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, params, 3);
            }
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(0);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        if (heavy) {
            fighter.speed.x = 12.5f;
            fighter.speed.y = 25.0f;
            fighter.gravity.y = 1.0f;
        } else {
            fighter.speed.x = 17.5f;
            fighter.speed.y = 10.0f;
            fighter.gravity.y = 0.75f;
        }
        if (fighter.skill_levels[11] >= 3) {
            float params[3] = {0, 0, 10.0f};
            fighter.Spawn(827, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, params, 3);
            fighter.SetSequence(3);
        } else {
            float params[3] = {0, 0, 7.0f};
            fighter.Spawn(827, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, params, 3);
        }
    }
    if ((fighter.sequence == 1 || fighter.sequence == 3) && fighter.sequence_time % 10 == 0) {
        fighter.PlayCharacterSound(105);
    }
    if (fighter.sequence == 2 && !fighter.frame_time && fighter.frame == 1) {
        fighter.PlayCharacterSound(106);
        fighter.collision = AttackObject::kNoContact;
        fighter.collision_limit = 1;
    }
}

__forceinline void Skill599(Chirno& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        fighter.action_data[2] = static_cast<short>(RandomU32() % 35);
        float params[3];
        params[0] = -20 - fighter.action_data[2];
        params[1] = static_cast<short>(RandomU32() % 5 + 10);
        params[2] = 0;
        fighter.Spawn(807, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, params, 3);
        params[0] = static_cast<float>(RandomU32() % 360);
        params[1] = 0;
        params[2] = 1.0f;
        fighter.Spawn(801, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, params, 3);
        if (fighter.action_data[0] == 1) {
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 120);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (!fighter.frame_time && fighter.frame == 5) {
        fighter.action_data[0] = 1;
    }
}

} // namespace chirno_update
