#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/remilia.h"
#include "fighters/remilia_update.h"

namespace remilia_update {

using namespace action_update;

__forceinline void RushBurst(Remilia& fighter) {
    float particles[3];
    particles[2] = 0;
    particles[1] = 30;
    for (float i = 0; i < 8; ++i) {
        particles[0] = i * 45 + RandomRange(25);
        fighter.Spawn(810, fighter.position.x, fighter.position.y, fighter.direction,
                      (Sin(particles[0]) >= 0) * 2 - 1, particles, 3);
    }
}

__forceinline void RushRecovery(Remilia& fighter) {
    if (fighter.frame == 3 && !fighter.action_data[0] &&
        ((fighter.frame_time >= 15 && fighter.skill_levels[0] >= 1) ||
         (fighter.frame_time >= 10 && fighter.skill_levels[0] >= 3) ||
         (fighter.frame_time >= 5 && fighter.skill_levels[0] >= 4))) {
        fighter.NextFrame();
    }
}

__forceinline void RushFollowup(Remilia& fighter, short next) {
    fighter.ResetInputHistory();
    fighter.action_data[0] = next;
    fighter.SetAction(505, next);
}

__forceinline void RushTrail(Remilia& fighter, float style) {
    float trail[3] = {0, 0, style};
    fighter.Spawn(811, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
}

__forceinline void FirstRush(Remilia& fighter, bool heavy) {
    if (EnteredFrame(fighter, 4)) {
        fighter.speed.x = heavy ? 30.0f : 10.0f;
        SkillFlash(fighter, -1);
    }
    if (!fighter.frame_time && fighter.frame == 5) {
        fighter.PlayCharacterSound(21);
        fighter.speed.x = heavy ? 5.0f : 4.0f;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(30);
        RushTrail(fighter, 0);
    }
}

__forceinline void FinalRush(Remilia& fighter, short start) {
    if (EnteredFrame(fighter, start)) {
        fighter.speed.x = 20;
        SkillFlash(fighter, -1);
        RushTrail(fighter, 2);
    }
    if (EnteredFrame(fighter, start + 2)) {
        fighter.PlayCharacterSound(22);
        fighter.speed.x = 5;
        fighter.GainCardGauge(30);
    }
}

__forceinline void ReverseRush(Remilia& fighter, bool back) {
    if (back) {
        fighter.PlayCharacterSound(24);
        fighter.speed.x = 25;
    } else {
        fighter.direction = -fighter.direction;
        fighter.speed.x = 25;
        fighter.PlayCharacterSound(24);
    }
    RushBurst(fighter);
}

__forceinline bool BeginCrossingRush(Remilia& fighter, bool back) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    if (fighter.Advance()) {
        ReverseRush(fighter, back);
        fighter.SetSequence(1);
        return true;
    }
    if (fighter.sequence == 0 || fighter.sequence == 3 || fighter.sequence == 4) {
        if (EnteredFrame(fighter, 2)) {
            fighter.speed.x = back ? -30.0f : 40.0f;
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(50);
            fighter.PlayCharacterSound(10);
            RushBurst(fighter);
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.speed.x *= 0.5f;
        }
        if (fighter.frame >= 4) {
            if (back) {
                fighter.speed.x += 1;
                if (fighter.speed.x > 0) {
                    fighter.speed.x = 0;
                }
            } else {
                BrakeForward(fighter, 1);
            }
        }
    }
    return false;
}

__forceinline void CrossForward(Remilia& fighter) {
    if (BeginCrossingRush(fighter, false)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        ReverseRush(fighter, false);
    }
    if (fighter.sequence == 1) {
        if (fighter.frame >= 3) {
            BrakeForward(fighter, 1);
        }
        if (fighter.collision) {
            fighter.NextSequence();
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
            fighter.speed.x = 15;
            return;
        }
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        ReverseRush(fighter, false);
        fighter.SetSequence(1);
        return;
    }
    if (fighter.sequence == 2) {
        if (fighter.frame >= 2) {
            BrakeForward(fighter, 1);
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.PlayCharacterSound(21);
            RushBurst(fighter);
        }
    }
}

__forceinline void SummonRing(Remilia& fighter, float speed, bool charged) {
    fighter.PlayCharacterSound(11);
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    switch (fighter.skill_levels[1]) {
    case 0:
        fighter.action_values[1] = charged ? 5.0f : 3.0f;
        break;
    case 1:
    case 2:
    case 3:
        fighter.action_values[1] = charged ? 6.0f : 4.0f;
        break;
    case 4:
        fighter.action_values[1] = charged ? 7.0f : 5.0f;
        break;
    }
    float ring[4];
    for (float i = 0; i < fighter.action_values[1]; ++i) {
        ring[0] = 360 * i / fighter.action_values[1];
        ring[1] = speed;
        ring[2] = 0;
        ring[3] = i * 5 + 60;
        fighter.Spawn(815, fighter.position.x + fighter.direction * 40, fighter.position.y + 102,
                      fighter.direction, 1, ring, 4);
    }
    ring[2] = 2;
    fighter.Spawn(815, fighter.position.x + fighter.direction * 40, fighter.position.y + 102,
                  fighter.direction, 1, ring, 3);
    ring[2] = 3;
    fighter.Spawn(815, fighter.position.x + fighter.direction * 40, fighter.position.y + 102,
                  fighter.direction, 1, ring, 3);
}

__forceinline void Ring(Remilia& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    CheckCharge(fighter, heavy ? 2 : 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 3) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x, fighter.position.y + 107,
                                 fighter.direction, 1);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            SummonRing(fighter, heavy ? 9.0f : 7.0f, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 3)) {
        SummonRing(fighter, heavy ? 9.0f : 7.0f, true);
    }
}

__forceinline void FamiliarPair(Remilia& fighter, bool aimed) {
    if (aimed) {
        fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
            (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
        if (fighter.action_values[2] < -30) {
            fighter.action_values[2] = -30;
        }
        if (fighter.action_values[2] > 30) {
            fighter.action_values[2] = 30;
        }
    }
    float familiar[4] = {aimed ? fighter.action_values[2] : 0.0f, 0, 0, 0};
    fighter.Spawn(816, fighter.position.x + fighter.direction * 20, fighter.position.y + 100,
                  fighter.direction, 1, familiar, 4);
    familiar[2] = aimed ? 5.0f : 1.0f;
    fighter.Spawn(816, fighter.position.x + fighter.direction * 20, fighter.position.y + 100,
                  fighter.direction, 1, familiar, 4);
    fighter.PlayCharacterSound(16);
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void HoldFamiliar(Remilia& fighter, bool airborne) {
    fighter.skill_index = 5;
    CheckCharge(fighter, 1);
    if (fighter.sequence == 2 &&
        (fighter.sequence_time >= (fighter.skill_levels[5] + 1) * 10 || !fighter.charging)) {
        fighter.NextSequence();
        if (airborne) {
            fighter.gravity.y = 0.5f;
        }
        return;
    }
    AdvanceOrIdle(fighter);
    if (airborne) {
        if (fighter.sequence == 3 && EnteredFrame(fighter, 4)) {
            fighter.gravity.y = 0.5f;
        }
        if (EnteredSequence(fighter, 4)) {
            fighter.SetAction(Character::kFalling);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        FamiliarPair(fighter, false);
    }
}

__forceinline bool FamiliarReturned(Remilia& fighter) {
    fighter.skill_index = 5;
    CheckCharge(fighter, 2);
    if (fighter.sequence == 2 && fighter.action_data[0] == 1) {
        fighter.SetSequence(4);
        return true;
    }
    return false;
}

__forceinline void LaunchArcShot(Remilia& fighter, bool heavy, float i) {
    // Object 817 reads the first three floats. The retail call copies four
    // from a three-float slot. The normal build supplies a zero for the fourth.
#ifdef TH123_MATCH_RETAIL_LAYOUT
    float shot[3];
#else
    float shot[4];
    shot[3] = 0;
#endif
    if (heavy) {
        shot[0] = fighter.action_values[2] - i * 6 - 20;
    } else {
        shot[0] = fighter.action_values[2] - i * 6;
    }
    shot[1] = 42;
    shot[2] = 0;
    fighter.Spawn(817,
        fighter.position.x + (Cos(-shot[0]) * 200 - 120) * fighter.direction,
        fighter.position.y + Sin(-shot[0]) * 200 + 100, fighter.direction, 1, shot, 4);
}

__forceinline void ArcVolley(Remilia& fighter, bool heavy, bool charged) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 120);
    fighter.PlayCharacterSound(20);
    fighter.GainCardGauge(50);
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < -15) {
        fighter.action_values[2] = -15;
    }
    if (fighter.action_values[2] > 0) {
        fighter.action_values[2] = 0;
    }
    if (charged) {
        for (float i = 0; i < 6; ++i) {
            LaunchArcShot(fighter, heavy, i);
        }
    } else {
        for (float i = 0; i < fighter.skill_levels[9] + 1; ++i) {
            LaunchArcShot(fighter, heavy, i);
        }
    }
}

__forceinline bool AdvanceArcShot(Remilia& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    CheckCharge(fighter, heavy ? 2 : 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return true;
    }
    return false;
}

__forceinline void LightArcShot(Remilia& fighter) {
    if (AdvanceArcShot(fighter, false)) {
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 10) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 140,
                                 fighter.position.y + 160, fighter.direction, 1);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 12)) {
            ArcVolley(fighter, false, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 3)) {
        ArcVolley(fighter, false, true);
    }
}

__forceinline bool LandSpiral(Remilia& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 6) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    if (fighter.sequence == 0 && fighter.skill_levels[2] >= 1) {
        fighter.strike_immunity = 2;
    }
    if (fighter.sequence < 6) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(6);
            fighter.position.y = fighter.GroundHeight();
            return true;
        }
    }
    return false;
}

__forceinline void Spiral(Remilia& fighter, bool heavy) {
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        if (fighter.collision_limit > 0 && fighter.collision && ++fighter.action_data[0] >= 4) {
            fighter.action_data[0] = 0;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(12);
        fighter.speed.x = heavy ? 15.0f : 10.0f;
        fighter.speed.y = heavy ? 11.0f : 12.5f;
        fighter.gravity.y = heavy ? 0.35f : 0.4f;
        float trail[] = {0, 0, heavy ? 1.0f : 0.0f};
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.speed.x *= 0.5f;
    }
}

__forceinline void UpwardShot(Remilia& fighter, float angle) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        float shot[] = {angle, 20, 4};
        if (fighter.skill_levels[6] <= 3) {
            shot[2] = 3;
        }
        if (fighter.skill_levels[6] <= 1) {
            shot[2] = 0;
        }
        fighter.Spawn(821, fighter.position.x + fighter.direction * 110, fighter.position.y + 227,
                      fighter.direction, 1, shot, 3);
        shot[0] = 0;
        shot[1] = 0.5f;
        shot[2] = 2;
        fighter.Spawn(821, fighter.position.x + fighter.direction * 80, fighter.position.y,
                      fighter.direction, -1, shot, 3);
        fighter.PlayCharacterSound(23);
    }
}

__forceinline void DrainFlash(Remilia& fighter, int id, int sound) {
    fighter.CreateEffect(id,
                         fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    fighter.PlayCommonSound(sound);
}

__forceinline void DrainDamage(Remilia& fighter) {
    fighter.life_drain = 0.5f;
    if (fighter.skill_levels[10] >= 2) {
        fighter.life_drain = 0.65f;
    }
    if (fighter.skill_levels[10] >= 3) {
        fighter.life_drain = 0.75f;
    }
    if (fighter.skill_levels[10] >= 4) {
        fighter.life_drain = 0.8f;
    }
    int damage = static_cast<int>((fighter.skill_levels[10] * 0.1f + 1) * 10 * fighter.skill_scale);
    fighter.ApplyDamage(damage, 1000, 0, true);
}

__forceinline void ReleaseBite(Remilia& fighter, bool heavy) {
    int damage = heavy ? 300 :
        static_cast<int>((fighter.skill_levels[10] * 0.1f + 1) * 100 * fighter.skill_scale);
    if (fighter.weather == Character::kFastRecharge) {
        damage = static_cast<int>(damage * 1.25f);
    }
    fighter.ApplyDamage(damage, 850, 1, true);
    DrainFlash(fighter, 2, 3);
    fighter.opponent->knockback.x = 24.5f;
    fighter.opponent->knockback.y = 12.5f;
    fighter.opponent->limit = 100;
    fighter.opponent->SetAction(74);
    fighter.opponent->hit_stop = 5;
    fighter.speed.x = -12;
    fighter.speed.y = 12.5f;
    fighter.gravity.y = 0.75f;
}

__forceinline bool LandBite(Remilia& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 4 || (fighter.sequence == 3 && fighter.frame >= 3)) {
            fighter.speed.x += 0.1f;
            if (fighter.speed.x > -2) {
                fighter.speed.x = -2;
            }
        }
        if (fighter.sequence == 4 && fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return true;
        }
    }
    return false;
}

__forceinline void LightBite(Remilia& fighter) {
    if (LandBite(fighter)) {
        return;
    }
    fighter.skill_index = 10;
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 5)) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            fighter.speed.x = 10;
            fighter.PlayCharacterSound(26);
        }
        if (fighter.frame >= 11) {
            BrakeForward(fighter, 0.5f);
        }
        fighter.collision_limit = fighter.opponent->IsGrounded() ? 1 : 0;
        if (fighter.collision == AttackObject::kHitContact ||
            fighter.collision == AttackObject::kArmoredHit) {
            fighter.Stop();
            fighter.NextSequence();
            fighter.opponent->SetAction(100);
            fighter.opponent->hit_stop = 600;
            fighter.position.x = fighter.opponent->position.x - fighter.direction * 50;
            fighter.position.y = fighter.opponent->position.y;
            return;
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 4)) {
        DrainFlash(fighter, 6, 6);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(25);
    }
    if (fighter.sequence == 2) {
        DrainDamage(fighter);
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        ReleaseBite(fighter, false);
    }
}

__forceinline bool AimWallDive(Remilia& fighter, bool forward) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 3;
    CheckCharge(fighter, 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.action_data[0] = 1;
        fighter.SpendSpirit(200, 120);
        fighter.speed.x = forward ? 30 + fighter.skill_levels[3] * 5.0f :
                                    -30 - fighter.skill_levels[3] * 5.0f;
        fighter.speed.y = 15;
        fighter.gravity.y = 0.3f;
        fighter.PlayCharacterSound(13);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
            (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
        if (fighter.action_values[2] < 10) {
            fighter.action_values[2] = 10;
        }
        if (fighter.action_values[2] > 70) {
            fighter.action_values[2] = 70;
        }
        fighter.SetVelocity(fighter.action_values[2], 50);
        fighter.GainCardGauge(50);
        fighter.center.x = 0;
        fighter.center.y = 80;
        fighter.rotation.z = fighter.action_values[2];
        fighter.PlayCharacterSound(14);
        float trail[3] = {fighter.rotation.z, 0, 0};
        fighter.Spawn(825, fighter.position.x, fighter.position.y, fighter.direction, -1, trail, 3);
        return true;
    }
    return false;
}

__forceinline void BackwardWallDive(Remilia& fighter) {
    if (AimWallDive(fighter, false)) {
        return;
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence == 2) {
        if (fighter.WallDirection()) {
            fighter.gravity.y = fighter.speed.y = fighter.speed.x = 0;
            fighter.NextSequence();
            return;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(5);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence == 3 && fighter.frame == 2 &&
        fighter.frame_time >= 2 && fighter.skill_levels[3] >= 1) {
        fighter.NextFrame();
    }
    if (fighter.sequence == 4) {
        if (fighter.IsLanding()) {
            fighter.Reset();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            fighter.NextSequence();
        }
        if (fighter.WallDirection() || fighter.collision == AttackObject::kBlocked ||
            fighter.collision == AttackObject::kArmoredHit) {
            fighter.Reset();
            fighter.SetAction(564);
            fighter.speed.x = -12.5f;
            fighter.speed.y = 10;
            fighter.gravity.y = 0.5f;
            return;
        }
        if (fighter.sequence_time >= 45) {
            fighter.Reset();
            fighter.SetAction(564);
            fighter.SetSequence(2);
            return;
        }
    }
    if (fighter.sequence == 5) {
        BrakeForward(fighter, 5);
    }
}

__forceinline void ImpactWaves(Remilia& fighter) {
    fighter.NextSequence();
    fighter.ShakeCamera(8);
    fighter.PlayCharacterSound(18);
    fighter.position.y = fighter.GroundHeight();
    fighter.speed.x = -15;
    fighter.speed.y = 12.5f;
    fighter.gravity.y = 0.5f;
    float wave[] = {0, 0, 0};
    fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction, -1, wave, 3);
    wave[1] = 15;
    wave[2] = 1;
    for (float i = 0; i < 6; ++i) {
        wave[0] = i * 60 + 30 + RandomRange(30);
        if (wave[0] >= 0 && wave[0] <= 180) {
            fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction,
                          1, wave, 3);
        } else {
            fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction,
                          -1, wave, 3);
        }
    }
    wave[0] = 0;
    wave[1] = 50;
    wave[2] = 6;
    if (fighter.skill_levels[7] <= 3) {
        wave[1] = 42.5f;
        wave[2] = 4;
    }
    if (fighter.skill_levels[7] <= 1) {
        wave[1] = 35;
        wave[2] = 4;
    }
    fighter.Spawn(826, fighter.position.x + fighter.direction * 50, fighter.position.y,
                  fighter.direction, 1, wave, 3);
    fighter.Spawn(826, fighter.position.x + fighter.direction * 50, fighter.position.y,
                  -fighter.direction, 1, wave, 3);
}

__forceinline void VerticalDive(Remilia& fighter, float speed) {
    if (fighter.sequence == 6) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % 2 == 0) {
            float smoke[] = {0, 0, 3};
            fighter.Spawn(826, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, -1, smoke, 3);
        }
        if (fighter.IsLanding()) {
            ImpactWaves(fighter);
        }
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.speed.x += 0.3f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            return;
        }
    }
    fighter.skill_index = 7;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(13);
        fighter.speed.x = speed;
        fighter.speed.y = (700 - fighter.position.y) * 0.05f;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.Stop();
    }
    if (EnteredSequence(fighter, 3)) {
        float trail[] = {0, 0, 2};
        fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
        fighter.speed.y = -50;
        fighter.GainCardGauge(50);
    }
}

__forceinline void AirShot(Remilia& fighter, bool heavy) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(3);
            return;
        }
    }
    fighter.skill_index = 11;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(13);
        fighter.speed.x = heavy ? -6.0f : -4.0f;
        fighter.speed.y = 17.5f;
        fighter.gravity.y = 0.5f;
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 11)) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        float shot[3] = {heavy ? 30.0f : 45.0f, 20, 5};
        if (fighter.skill_levels[11] >= 3) {
            shot[2] = 0;
        }
        fighter.Spawn(827, fighter.position.x + fighter.direction * 60, fighter.position.y + 20,
                      fighter.direction, 1, shot, 3);
        shot[1] = 0.3f;
        shot[2] = 4;
        fighter.Spawn(827, fighter.position.x + fighter.direction * 60, fighter.position.y + 20,
                      fighter.direction, 1, shot, 3);
        fighter.speed.y = 10;
        fighter.speed.x = -7.5f;
        fighter.gravity.y = 0.75f;
    }
}

} // namespace remilia_update
