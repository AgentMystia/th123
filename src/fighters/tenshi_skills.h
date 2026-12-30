#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/tenshi.h"
#include "fighters/tenshi_spells.h"

#include <math.h>

namespace tenshi_update {

using namespace action_update;

__forceinline void UpdateGroundSkillState(Tenshi& fighter, char index, int button) {
    fighter.skill_index = index;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
}

__forceinline void SpawnGroundWavePair(Tenshi& fighter, float speed, bool use_ground) {
    float args[3] = {0, speed, 0};
    if (use_ground) {
        fighter.Spawn(810, fighter.position.x, fighter.GroundHeight(), fighter.direction, 1, args, 3);
        fighter.Spawn(810, fighter.position.x, fighter.GroundHeight(), -fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(810, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        fighter.Spawn(810, fighter.position.x, fighter.position.y, -fighter.direction, 1, args, 3);
    }
}

__forceinline void SpawnSkillFlashPair(Tenshi& fighter, bool use_ground) {
    if (use_ground) {
        fighter.CreateEffect(127, fighter.position.x, fighter.GroundHeight(), fighter.direction, -1);
        fighter.CreateEffect(127, fighter.position.x, fighter.GroundHeight(), -fighter.direction, -1);
    } else {
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, -fighter.direction, -1);
    }
}

__forceinline void GroundSeismicSkill(Tenshi& fighter, float speed) {
    fighter.CheckLedge();
    UpdateGroundSkillState(fighter, 0, 1);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 10)) {
        SpawnGroundWavePair(fighter, speed, false);
        SpawnSkillFlashPair(fighter, false);
        PaySkill(fighter);
        fighter.ShakeCamera(10);
    }
}

__forceinline void AirSeismicBody(Tenshi& fighter, float speed) {
    UpdateGroundSkillState(fighter, 0, 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 10)) {
            SpawnGroundWavePair(fighter, speed, true);
            SpawnSkillFlashPair(fighter, true);
            PaySkill(fighter);
            fighter.ShakeCamera(10);
        }
        if (EnteredFrame(fighter, 14)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void EarthPillarBarrage(Tenshi& fighter) {
    fighter.CheckLedge();
    UpdateGroundSkillState(fighter, 4, 1);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 10)) {
        float args[3];
        if (fighter.opponent->position.y <= fighter.opponent->GroundHeight()) {
            args[0] = 0;
            args[1] = 0;
            args[2] = 6;
            fighter.Spawn(811, fighter.opponent->position.x, fighter.opponent->position.y,
                          fighter.direction, 1, args, 3);
        }
        for (float i = 0; i < 22; ++i) {
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = 20;
            args[2] = 5;
            fighter.Spawn(811, RandomRange(40) + i * 60, 20.0f - RandomRange(40),
                          fighter.direction, 1, args, 3);
        }
        for (float i = 0; i < 14; ++i) {
            args[0] = -static_cast<float>(RandomRange(90)) - 45;
            args[1] = RandomRange(10) + 5.0f;
            args[2] = 2;
            fighter.Spawn(811, RandomRange(60) + i * 90, 20.0f - RandomRange(40),
                          fighter.direction, 1, args, 3);
        }
        for (float i = 0; i < 10; ++i) {
            args[0] = -static_cast<float>(RandomRange(90)) - 45;
            args[1] = RandomRange(8) + 4.0f;
            args[2] = 3;
            fighter.Spawn(811, RandomRange(100) + i * 120, 20.0f - RandomRange(40),
                          fighter.direction, 1, args, 3);
        }
        for (float i = 0; i < 8; ++i) {
            args[0] = -static_cast<float>(RandomRange(90)) - 45;
            args[1] = RandomRange(6) + 3.0f;
            args[2] = 4;
            fighter.Spawn(811, RandomRange(120) + i * 160, 20.0f - RandomRange(40),
                          fighter.direction, 1, args, 3);
        }
        SpawnSkillFlashPair(fighter, false);
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(18);
        fighter.GainCardGauge(50);
        fighter.ShakeCamera(10);
    }
}

__forceinline void EarthPillarBurst(Tenshi& fighter) {
    fighter.CheckLedge();
    UpdateGroundSkillState(fighter, 4, 1);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 10)) {
        float args[3] = {0, 0, 7};
        fighter.Spawn(811, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, args, 3);
        SpawnSkillFlashPair(fighter, false);
        PaySkill(fighter);
    }
}

__forceinline void ScarletBeamSkill(Tenshi& fighter, float angle) {
    fighter.CheckLedge();
    UpdateGroundSkillState(fighter, 8, 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 7)) {
        float args[3] = {angle, 25, 0};
        fighter.Spawn(812,
                      fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, args, 3);
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(21);
        fighter.GainCardGauge(50);
        fighter.ShakeCamera(10);
        for (float i = 0; i < 15; ++i) {
            args[0] = RandomRange(10) + i * 24;
            args[1] = RandomRange(20) * 0.1f + 12.5f;
            args[2] = 1;
            fighter.Spawn(812,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, args, 3);
        }
    }
}

__forceinline void BeamRecoilRecovery(Tenshi& fighter) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
        fighter.speed.x += 0.3f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x += 0.1f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kLand);
            return;
        }
    }
    AdvanceOrFall(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void SpawnKeystonePair(Tenshi& fighter, int offset, float type) {
    float args[3] = {90, 30, type};
    fighter.Spawn(815, fighter.position.x - offset * fighter.direction, 1000,
                  fighter.direction, 1, args, 3);
    fighter.Spawn(815, fighter.position.x + offset * fighter.direction, 1000,
                  fighter.direction, 1, args, 3);
    PaySkill(fighter);
    fighter.PlayCharacterSound(11);
}

__forceinline void GroundKeystoneSkill(Tenshi& fighter, int offset, float type) {
    fighter.CheckLedge();
    UpdateGroundSkillState(fighter, 1, 1);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        SpawnKeystonePair(fighter, offset, type);
    }
}

__forceinline void AirKeystoneBody(Tenshi& fighter, int offset, float type) {
    UpdateGroundSkillState(fighter, 0, 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            SpawnKeystonePair(fighter, offset, type);
        }
        if (EnteredFrame(fighter, 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void OrbitingStonesSkill(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            for (float i = 0; i < 4; ++i) {
                float args[3] = {-i * 90, 100, 0};
                fighter.Spawn(816, fighter.position.x + Cos(-args[0]) * args[1] * fighter.direction,
                              fighter.position.y + Sin(-args[0]) * (args[1] * 0.25f),
                              fighter.direction, 1, args, 3);
                ++fighter.unknown_920[0];
            }
            fighter.unknown_91a = fighter.skill_levels[5] * 90 + 150;
            PaySkill(fighter);
            fighter.PlayCharacterSound(16);
        }
        if (fighter.frame >= 6) {
            fighter.unknown_91a = fighter.skill_levels[5] * 90 + 150;
        }
    }
}

__forceinline void GuardBarrierSkill(Tenshi& fighter, bool airborne, short kind,
                                     int delay, int card_gain) {
    if (airborne) {
        if (fighter.sequence == 1) {
            fighter.CheckLedge();
        } else {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.position.y = fighter.GroundHeight();
                fighter.Stop();
                fighter.NextSequence();
                return;
            }
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (airborne && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = 1;
            fighter.unknown_91c = kind;
            fighter.SpendSpirit(200, delay);
            fighter.GainCardGauge(card_gain);
            fighter.PlayCharacterSound(11);
        }
        if (airborne && EnteredFrame(fighter, 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void ScarletAuraSkill(Tenshi& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            float args[4] = {0, 0, 1, 0};
            if (fighter.action == 531) {
                args[3] = 1;
            }
            fighter.Spawn(817, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, args, 4);
        }
        if (EnteredFrame(fighter, 10)) {
            PaySkill(fighter);
        }
    }
}

__forceinline void SwordThrowSkill(Tenshi& fighter, bool airborne, float variant) {
    if (airborne) {
        if (fighter.sequence == 5) {
            fighter.CheckLedge();
        } else {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.SetSequence(5);
                fighter.Stop();
                fighter.position.y = fighter.GroundHeight();
                return;
            }
        }
    } else {
        fighter.CheckLedge();
    }
    UpdateGroundSkillState(fighter, 2, 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetSequence(4);
        if (!airborne) {
            return;
        }
    }
    if (airborne) {
        if (EnteredSequence(fighter, 4)) {
            fighter.gravity.y = 0.5f;
        }
        if (EnteredSequence(fighter, 5)) {
            fighter.SetAction(Character::kFalling);
        }
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float args[4] = {-10, 20, 3, variant};
        fighter.Spawn(820, fighter.position.x + 70 * fighter.direction,
                      fighter.position.y + 115, fighter.direction, 1, args, 4);
        PaySkill(fighter);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 30) {
        if (fighter.skill_levels[2] < 3) {
            fighter.NextSequence();
        } else {
            fighter.SetSequence(3);
        }
        return;
    }
    if (!airborne && fighter.sequence == 2 && fighter.sequence_time >= 30) {
        fighter.NextSequence();
    }
}

__forceinline void LightningSkySkill(Tenshi& fighter, bool airborne, int button,
                                     int min_hold, int max_hold, float extra) {
    if (airborne) {
        if (fighter.sequence == 4) {
            fighter.CheckLedge();
        }
    } else {
        fighter.CheckLedge();
    }
    UpdateGroundSkillState(fighter, 6, button);
    if (airborne) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 3 && fighter.frame >= 2 && fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (airborne && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        float args[4];
        args[0] = 0;
        args[1] = 1;
        args[2] = 1;
        if (fighter.skill_levels[6] >= 3) {
            args[2] = 9;
        }
        args[3] = extra;
        fighter.Spawn(821, fighter.position.x, fighter.position.y + 200,
                      fighter.direction, 1, args, 4);
        args[1] = -1;
        fighter.Spawn(821, fighter.position.x, fighter.position.y - 100,
                      fighter.direction, 1, args, 4);
        PaySkill(fighter);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= min_hold &&
        (fighter.sequence_time >= max_hold || !fighter.charging)) {
        fighter.collision = 1;
        fighter.NextSequence();
        return;
    }
    if (airborne && fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void EarthSpireSkill(Tenshi& fighter, bool strong) {
    fighter.CheckLedge();
    fighter.skill_index = 10;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            PaySkill(fighter);
            fighter.PlayCommonSound(29);
            fighter.collision = 1;
            float args[4];
            args[0] = 0;
            args[1] = 0;
            args[2] = 0;
            if (fighter.skill_levels[10] >= 3) {
                args[2] = 4;
            }
            args[3] = 0;
            fighter.Spawn(822, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 4);
            fighter.PlayCharacterSound(17);
        }
        if (EnteredFrame(fighter, 7)) {
            float args[4] = {0, 0, 0, 0};
            args[2] = 8;
            fighter.Spawn(822, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 4);
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.collision = 1;
            float args[4];
            args[0] = 0;
            args[1] = strong ? 20.0f : 12.5f;
            args[2] = 3;
            args[3] = 0;
            for (float i = 0; i < 8; ++i) {
                args[0] = i * 45 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    fighter.Spawn(848, fighter.position.x + 100 * fighter.direction,
                                  fighter.position.y, fighter.direction, 1, args, 3);
                } else {
                    fighter.Spawn(848, fighter.position.x + 100 * fighter.direction,
                                  fighter.position.y, fighter.direction, -1, args, 3);
                }
            }
            args[0] = 0;
            args[1] = strong ? 22.5f : 10.0f;
            args[2] = 12;
            if (fighter.skill_levels[10] >= 3) {
                args[2] = 13;
            }
            if (strong) {
                args[3] = 40;
                if (fighter.skill_levels[10] >= 2) {
                    args[3] = 80;
                }
                if (fighter.skill_levels[10] >= 4) {
                    args[3] = 160;
                }
            } else {
                args[3] = 40;
                if (fighter.skill_levels[10] >= 2) {
                    args[3] = 50;
                }
                if (fighter.skill_levels[10] >= 4) {
                    args[3] = 60;
                }
            }
            fighter.Spawn(822, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, args, 4);
            fighter.PlayCharacterSound(17);
        }
    }
}



__forceinline void SwordDashSkill(Tenshi& fighter, bool strong) {
    fighter.CheckLedge();
    UpdateGroundSkillState(fighter, 3, 2);
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 0.75f);
    }
    if (fighter.sequence == 3) {
        BrakeForward(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 1)) {
        PaySkill(fighter);
        if (strong) {
            fighter.speed.x = 15;
            if (fighter.skill_levels[3] >= 2) {
                fighter.speed.x = 17;
            }
            if (fighter.skill_levels[3] >= 4) {
                fighter.speed.x = 19;
            }
        } else {
            fighter.speed.x = 10;
            if (fighter.skill_levels[3] >= 2) {
                fighter.speed.x = 11.5f;
            }
            if (fighter.skill_levels[3] >= 4) {
                fighter.speed.x = 13;
            }
        }
        fighter.PlayCharacterSound(19);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
    }
    if (fighter.sequence == 1) {
        if (fighter.skill_levels[3] >= 4) {
            float args[3];
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = static_cast<float>(RandomRange(6));
            args[2] = 0;
            fighter.Spawn(825, fighter.position.x + 36 * fighter.direction,
                          fighter.position.y + 112, fighter.direction, -1, args, 3);
        }
        if (fabs(fighter.position.x - fighter.opponent->position.x) <= 200 ||
            fighter.sequence_time >= (strong ? 8 : 4)) {
            fighter.NextSequence();
            fighter.speed.x = 25;
            fighter.CreateEffect(127, fighter.position.x, fighter.position.y,
                                 fighter.direction, -1);
            return;
        }
        if (fighter.sequence_time >= (strong ? 40 : 20)) {
            fighter.SetSequence(3);
            return;
        }
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 1)) {
            fighter.PlayCharacterSound(14);
        }
        if (EnteredFrame(fighter, 2) && fighter.skill_levels[3] >= 4) {
            float args[3];
            args[1] = 20;
            args[2] = 3;
            for (float i = 0; i < 8; ++i) {
                args[0] = i * 45 + RandomRange(30);
                if (args[0] >= 0 && args[0] <= 180) {
                    fighter.Spawn(848, fighter.position.x + 150 * fighter.direction,
                                  fighter.position.y, fighter.direction, 1, args, 3);
                } else {
                    fighter.Spawn(848, fighter.position.x + 150 * fighter.direction,
                                  fighter.position.y, fighter.direction, -1, args, 3);
                }
            }
        }
    }
}



__forceinline void SwordComboSkill(Tenshi& fighter, bool strong) {
    fighter.CheckLedge();
    fighter.skill_index = 7;
    if (fighter.input.buttons[strong ? 2 : 1] == 1) {
        ++fighter.action_data[1];
    }
    if (!fighter.sequence) {
        BrakeForward(fighter, 4);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            if (strong) {
                fighter.PlayCommonSound(29);
                PaySkill(fighter);
            } else {
                if (!fighter.action_data[0]) {
                    PaySkill(fighter);
                    fighter.action_data[0] = 1;
                }
                fighter.PlayCommonSound(29);
            }
            fighter.collision_limit = 1;
            fighter.collision = 0;
        }
        if (strong && EnteredFrame(fighter, 7)) {
            fighter.PlayCommonSound(29);
            fighter.collision_limit = 1;
            fighter.collision = 0;
            if (!fighter.action_data[0]) {
                fighter.speed.x = 20;
                ++fighter.action_data[0];
            }
        }
        if (EnteredFrame(fighter, 8)) {
            if (!strong) {
                fighter.collision_limit = 1;
                fighter.collision = 0;
            }
            SpawnRockBurst(fighter, fighter.position.x + 100 * fighter.direction,
                           fighter.position.y, 8, 45, 20, 3);
            fighter.PlayCharacterSound(17);
        }
        if (EnteredFrame(fighter, 11) && fighter.action_data[1] >= 2) {
            if (fighter.skill_levels[7] >= 3 &&
                fighter.input.horizontal * fighter.direction > 0) {
                fighter.speed.x = strong ? 13.0f : 10.0f;
            }
            fighter.action_data[1] = 0;
            fighter.SetFrame(2);
            fighter.PlayCommonSound(29);
            fighter.collision_limit = 1;
            fighter.collision = 0;
            return;
        }
        if (strong && EnteredFrame(fighter, 12)) {
            fighter.collision_limit = 1;
            fighter.collision = 0;
            SpawnRockBurst(fighter, fighter.position.x + 100 * fighter.direction,
                           fighter.position.y, 8, 45, 20, 3);
            fighter.PlayCharacterSound(17);
            fighter.speed.x = 20;
        }
        if (strong && EnteredFrame(fighter, 14) && fighter.skill_levels[7] >= 2 &&
            fighter.input.vertical < 0 && fighter.collision == AttackObject::kHitContact) {
            fighter.SetAction(208);
        }
    }
}

__forceinline void AirSwordLaserSkill(Tenshi& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() &&
        fighter.speed.y < 0 && fighter.sequence < 5) {
        fighter.SetSequence(5);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (fighter.sequence < 2 && !fighter.input.buttons[2]) {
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
        fighter.collision = 1;
        PaySkill(fighter, 60);
        float args[3] = {0, 0, 0};
        if (fighter.action_data[4] == 1) {
            fighter.Spawn(824, fighter.position.x + 48 * fighter.direction,
                          fighter.position.y + 104, fighter.direction, 1, args, 3);
        } else {
            fighter.Spawn(824, fighter.position.x + 48 * fighter.direction,
                          fighter.position.y + 104, fighter.direction, 1, args, 3);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float args[3] = {0, 0, 4};
        fighter.Spawn(824, fighter.position.x - 48 * fighter.direction,
                      fighter.position.y + 104, fighter.direction, 1, args, 3);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 10 &&
        (!fighter.charging || fighter.sequence_time > 25)) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 40) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.6f;
    }
}

__forceinline void SpawnRisingSwords(Tenshi& fighter, float count, float step,
                                     float speed_base) {
    for (float i = 0; i < count; ++i) {
        float args[3];
        args[0] = RandomRange(10) + i * step;
        args[1] = RandomRange(20) * 0.1f + speed_base;
        args[2] = 0;
        fighter.Spawn(827, fighter.position.x, fighter.position.y,
                      fighter.direction, 1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
}

__forceinline void RisingSwordsSkill(Tenshi& fighter, bool strong, bool airborne) {
    if (airborne) {
        if (fighter.sequence == 4) {
            fighter.CheckLedge();
        } else if (fighter.sequence == 3 && fighter.sequence_time >= 60) {
            fighter.SetAction(Character::kFalling);
            return;
        } else {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.Stop();
                fighter.position.y = fighter.GroundHeight();
                fighter.SetSequence(4);
                return;
            }
        }
    } else if ((!fighter.sequence && fighter.frame <= 6) || fighter.sequence == 4) {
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
    fighter.skill_index = 11;
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.gravity.y = 0.5f;
        BrakeForward(fighter, 0.1f);
        if (airborne) {
            int limit = 24;
            if (fighter.skill_levels[11] >= 3) {
                limit = 18;
            }
            if (fighter.skill_levels[11] >= 4) {
                limit = 12;
            }
            if (fighter.sequence == 3 && fighter.sequence_time >= limit) {
                fighter.SetAction(Character::kFalling);
                return;
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, airborne ? 5 : 7)) {
        PaySkill(fighter);
        fighter.PlayCharacterSound(20);
        fighter.collision_limit = 1;
        fighter.collision = 0;
        if (airborne) {
            fighter.air_moves = 3;
        }
        fighter.speed.x = strong ? 8.0f : 7.0f;
        fighter.speed.y = strong ? 14.5f : 12.0f;
        SpawnRisingSwords(fighter, strong ? 18.0f : 15.0f, strong ? 20.0f : 24.0f,
                          strong ? 15.0f : 12.5f);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.speed.y *= 0.5f;
    }
}

__forceinline void SwordWaveSkill(Tenshi& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        fighter.action_data[2] = static_cast<short>(RandomU32() % 35);
        float args[3] = {static_cast<float>(-20 - fighter.action_data[2]),
                         static_cast<float>(static_cast<short>(RandomU32() % 5 + 10)), 0};
        fighter.Spawn(807,
                      fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, args, 3);
        args[0] = static_cast<float>(RandomU32() % 360);
        args[1] = 0;
        args[2] = 1;
        fighter.Spawn(801,
                      fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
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

} // namespace tenshi_update
