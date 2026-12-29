#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/komachi.h"
#include "fighters/komachi_attacks.h"

namespace komachi_update {

using namespace action_update;

__forceinline void SkillCost(Komachi& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void GroundSpirit(Komachi& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, heavy ? 10 : 9)) {
        float args[3] = {0, heavy ? 20.0f : 10.0f, 0};
        fighter.Spawn(810, fighter.position.x + 200 * fighter.direction, fighter.position.y,
                      fighter.direction, 1, args, 3);
        SkillCost(fighter);
        fighter.PlayCharacterSound(10);
    }
}

__forceinline void PlaceSpirit(Komachi& fighter, int x, int y, float* args) {
    if (!x) {
        fighter.Spawn(811, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(811, fighter.position.x - x * fighter.direction,
                      y ? fighter.position.y - y : fighter.position.y,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline void SpiritField(Komachi& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 7)) {
        float args[3] = {0, 0, 0};
        PlaceSpirit(fighter, 0, 0, args);
        if (fighter.skill_levels[4] >= 4) {
            args[2] = 3;
            PlaceSpirit(fighter, 0, 0, args);
        }
        CoinRing(fighter, 120, 60, 30, 10, args);
        SkillCost(fighter);
        fighter.PlayCharacterSound(16);
    }
}

__forceinline void SpiritFromEdge(Komachi& fighter, bool behind) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 9)) {
        float args[3] = {0, 10, 0};
        if (fighter.skill_levels[8] >= 4) {
            args[2] = 2;
        }
        if (behind) {
            if (fighter.direction == -1) {
                fighter.Spawn(812, g_Camera.right + 100, fighter.position.y,
                              fighter.direction, 1, args, 3);
            } else {
                fighter.Spawn(812, g_Camera.left - 100, fighter.position.y,
                              fighter.direction, 1, args, 3);
            }
        } else if (fighter.direction == 1) {
            fighter.Spawn(812, g_Camera.right + 100, fighter.position.y,
                          -fighter.direction, 1, args, 3);
        } else {
            fighter.Spawn(812, g_Camera.left - 100, fighter.position.y,
                          -fighter.direction, 1, args, 3);
        }
        SkillCost(fighter);
        fighter.PlayCharacterSound(10);
    }
}

__forceinline void SpiritRain(Komachi& fighter, float speed) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    if (fighter.action_data[0] == 1) {
        int count = 5;
        if (fighter.skill_levels[1] >= 2) {
            count = 6;
        }
        if (fighter.skill_levels[1] >= 4) {
            count = 8;
        }
        if (fighter.action_data[1] < count) {
            if (!(fighter.action_data[2] % 3)) {
                float args[3];
                args[0] = -80.0f - RandomRange(20);
                args[1] = speed + RandomRange(50) * 0.1f;
                args[2] = 3;
                fighter.Spawn(815, fighter.position.x + 113 * fighter.direction, fighter.position.y,
                              fighter.direction, 1, args, 3);
                ++fighter.action_data[1];
            }
            ++fighter.action_data[2];
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 10)) {
        fighter.action_data[0] = 1;
        fighter.PlayCharacterSound(12);
        SkillCost(fighter);
    }
}

__forceinline bool SpinCoins(Komachi& fighter, int duration, bool powered) {
    if (fighter.collision_limit > 0 && fighter.collision != AttackObject::kNoContact &&
        ++fighter.action_data[0] >= 5) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
    if (!(fighter.sequence_time % 5)) {
        fighter.PlayCharacterSound(29);
        float args[3] = {powered ? 1.5f : 1.0f, RandomRange(5) + (powered ? 20.0f : 10.0f), 0};
        fighter.Spawn(817, fighter.position.x + 120 * fighter.direction,
                      fighter.position.y + 140, fighter.direction, 1, args, 3);
    }
    if (!(fighter.sequence_time % 15)) {
        CoinRing(fighter, 120, 60, 30);
    }
    if (fighter.sequence_time >= duration) {
        fighter.NextSequence();
        return true;
    }
    return false;
}

__forceinline void CoinSpin(Komachi& fighter, bool moving) {
    fighter.CheckLedge();
    fighter.skill_index = 5;
    if (moving) {
        BrakeForward(fighter, 0.25f);
    }
    if (fighter.sequence == 1 && SpinCoins(fighter, moving ? 65 : 20, false)) {
        return;
    }
    if (fighter.sequence == 3 && SpinCoins(fighter, moving ? 65 : 20, true)) {
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        SkillFlash(fighter, -1);
        fighter.PlayCharacterSound(18);
        SkillCost(fighter);
        if (fighter.skill_levels[5] >= 4) {
            fighter.SetSequence(3);
            return;
        }
    }
    if (moving && !fighter.sequence && EnteredFrame(fighter, 5)) {
        fighter.speed.x = 10;
    }
}

// A hit makes the rush change sequence immediately. At full speed the
// player may branch into the same follow-ups without hitting anything.
__forceinline void RushParticle(Komachi& fighter, bool accelerating, bool spirits = false) {
    float args[3];
    args[0] = (accelerating ? -45.0f : -10.0f) - RandomRange(accelerating ? 90 : 60);
    args[1] = RandomRange(5) + (accelerating ? 5.0f : 10.0f);
    args[2] = spirits ? 3.0f : 1.0f;
    fighter.Spawn(spirits ? 853 : 850, fighter.position.x + 80 * fighter.direction,
                  fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void BranchRush(Komachi& fighter, short sequence) {
    fighter.SetSequence(sequence);
    fighter.collision = AttackObject::kNoContact;
    fighter.collision_limit = 1;
}

__forceinline void FinishRush(Komachi& fighter) {
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.NextSequence();
}

__forceinline bool AccelerateRush(Komachi& fighter, bool heavy) {
    fighter.speed.x += fighter.gravity.x;
    if (fighter.speed.x > 15) {
        fighter.speed.x = 15;
    }
    if (!(fighter.sequence_time % 2)) {
        RushParticle(fighter, true);
    }
    if (fighter.collision == AttackObject::kHitContact ||
        fighter.collision == AttackObject::kArmoredHit ||
        fighter.collision == AttackObject::kBlocked) {
        FinishRush(fighter);
    } else {
        if (fighter.speed.x >= 15 && fighter.input.buttons[0] > 0) {
            BranchRush(fighter, heavy ? 7 : 5);
            return true;
        }
        if (fighter.speed.x >= 15 &&
            (fighter.input.buttons[1] > 0 || fighter.input.buttons[2] > 0) &&
            fighter.skill_levels[9] >= 2) {
            BranchRush(fighter, heavy ? 5 : 7);
            return true;
        }
    }
    if (fighter.sequence_time >= 50) {
        FinishRush(fighter);
        return true;
    }
    return false;
}

__forceinline void RushJump(Komachi& fighter, float speed) {
    fighter.speed.x = speed;
    fighter.speed.y = 7.5f;
    fighter.gravity.y = 0.5f;
}

__forceinline void ExchangeMarker(Komachi& fighter, float* args, bool opponent,
                                  char layer, short action = 820) {
    if (opponent) {
        fighter.Spawn(action, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                      fighter.direction, layer, args, 3);
    } else {
        fighter.Spawn(action, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, layer, args, 3);
    }
}

__forceinline void ExchangeCoins(Komachi& fighter, float* args, bool opponent) {
    for (int angle = 0; angle < 360; angle += 45) {
        args[0] = angle + 30.0f + RandomRange(40);
        args[1] = 13;
        args[2] = 2;
        if (args[0] >= 0 && args[0] <= 180) {
            if (opponent) {
                fighter.Spawn(817, fighter.opponent->position.x, fighter.opponent->position.y,
                              fighter.direction, 1, args, 3);
            } else {
                fighter.Spawn(817, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, args, 3);
            }
        } else if (opponent) {
            fighter.Spawn(817, fighter.opponent->position.x, fighter.opponent->position.y,
                          fighter.direction, -1, args, 3);
        } else {
            fighter.Spawn(817, fighter.position.x, fighter.position.y,
                          fighter.direction, -1, args, 3);
        }
    }
}

// Opponent actions above 599 block the swap. The sound and completion
// flag still apply.
__forceinline void SwapPlaces(Komachi& fighter, bool story = false) {
    const short action = story ? 930 : 820;
    if (fighter.opponent->action <= Character::kLastSkill) {
        float args[3] = {0, 0, 1};
        ExchangeMarker(fighter, args, false, 1, action);
        args[1] = 1;
        ExchangeMarker(fighter, args, true, 1, action);
        args[1] = 0;
        args[2] = 2;
        ExchangeMarker(fighter, args, false, 1, action);
        args[1] = 1;
        ExchangeMarker(fighter, args, true, 1, action);
        if (fighter.IsGrounded()) {
            ExchangeCoins(fighter, args, false);
        }
        if (fighter.opponent->IsGrounded()) {
            ExchangeCoins(fighter, args, true);
        }
        fighter.action_values[0] = fighter.position.x;
        fighter.action_values[1] = fighter.position.y;
        fighter.position.x = fighter.opponent->position.x;
        fighter.position.y = fighter.opponent->position.y;
        fighter.opponent->position.x = fighter.action_values[0];
        fighter.opponent->position.y = fighter.action_values[1];
        if (!story) {
            fighter.TurnKeepingSpeed();
        }
    }
    fighter.PlayCharacterSound(13);
    if (!story) {
        SkillCost(fighter);
    }
    fighter.action_data[4] = 1;
}

__forceinline void WaitForExchange(Komachi& fighter) {
    int delay = 40;
    if (fighter.skill_levels[2] >= 1) {
        delay = 25;
    }
    if (fighter.skill_levels[2] >= 4) {
        delay = 10;
    }
    if (fighter.sequence_time >= delay) {
        fighter.NextSequence();
    }
}

// The two buttons choose whether the level-dependent pause precedes
// or follows the exchange of positions.
__forceinline void Exchange(Komachi& fighter, bool pause_first) {
    fighter.skill_index = 2;
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    AdvanceOrFall(fighter);
    if (pause_first && fighter.sequence == 1) {
        WaitForExchange(fighter);
    }
    if (EnteredSequence(fighter, 2)) {
        SwapPlaces(fighter);
    }
    if (!pause_first && fighter.sequence == 2) {
        WaitForExchange(fighter);
    }
    if (EnteredSequence(fighter, 3) && !fighter.IsGrounded()) {
        fighter.SetSequence(4);
        return;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        float args[3] = {0, 0, 0};
        ExchangeMarker(fighter, args, false, -1);
        args[1] = 1;
        ExchangeMarker(fighter, args, false, -1);
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void PlaceSeal(Komachi& fighter, bool charged, bool target) {
    float args[3];
    args[0] = charged ? 2.0f : 1.2f;
    if (fighter.skill_levels[6] >= 3) {
        args[0] = charged ? 2.25f : 1.5f;
    }
    args[1] = 10;
    args[2] = 0;
    if (target) {
        const float x = fighter.opponent->position.x;
        fighter.Spawn(821, x, fighter.position.y, fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(821, x, fighter.position.y, fighter.direction, -1, args, 3);
    } else {
        fighter.Spawn(821, fighter.position.x + 200 * fighter.direction, fighter.position.y,
                      fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(821, fighter.position.x + 200 * fighter.direction, fighter.position.y,
                      fighter.direction, -1, args, 3);
    }
    SkillCost(fighter);
    fighter.PlayCharacterSound(19);
}

__forceinline void Seal(Komachi& fighter, bool target) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    if (!fighter.input.buttons[target ? 2 : 1]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 7) && fighter.charging) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - 100 * fighter.direction,
                                 fighter.position.y + 164, fighter.direction, 1);
            return;
        }
        if (EnteredFrame(fighter, 10)) {
            PlaceSeal(fighter, false, target);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 4)) {
        PlaceSeal(fighter, true, false);
    }
}

__forceinline void BuildRecoil(Komachi& fighter) {
    fighter.action_values[0] += 0.2f;
    if (fighter.action_values[0] > 4 + 1.5f * fighter.skill_levels[10]) {
        fighter.action_values[0] = 4 + 1.5f * fighter.skill_levels[10];
    }
}

__forceinline void ApplyRecoil(Komachi& fighter) {
    fighter.recoil_x = fighter.action_values[0];
    if ((fighter.opponent->position.x > fighter.position.x && fighter.opponent->direction == 1) ||
        (fighter.opponent->position.x < fighter.position.x && fighter.opponent->direction == -1)) {
        fighter.recoil_x = -fighter.action_values[0];
    }
}

__forceinline void ShootSpiritFan(Komachi& fighter, bool high, bool second) {
    fighter.PlayCharacterSound(14);
    float args[3];
    if (second) {
        args[0] = fighter.action_values[2] - fighter.action_data[3] * 25.0f +
            (high ? -37.5f : 12.5f);
    } else {
        args[0] = fighter.action_values[2] - fighter.action_data[2] * 25.0f +
            (high ? -25.0f : 25.0f);
    }
    args[1] = 7;
    args[2] = 0;
    fighter.Spawn(825, fighter.position.x + 90 * fighter.direction,
                  fighter.position.y + 180, fighter.direction, 1, args, 3);
    ++fighter.action_data[second ? 3 : 2];
}

__forceinline bool ChargeFan(Komachi& fighter) {
    if (EnteredFrame(fighter, 3) && fighter.charging) {
        fighter.NextSequence();
        fighter.CreateEffect(62, fighter.position.x + 10 * fighter.direction,
                             fighter.position.y + 135, fighter.direction, 1);
        return true;
    }
    return false;
}

__forceinline void BeginSpiritFan(Komachi& fighter) {
    fighter.action_data[0] = 1;
    SkillCost(fighter);
    AimSpirit(fighter, -20, 10);
}

__forceinline void AimedFan(Komachi& fighter, bool high) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    if (fighter.sequence < 2 && !fighter.input.buttons[high ? 2 : 1]) {
        fighter.charging = false;
    }
    if (fighter.action_data[0] == 1) {
        if (!fighter.sequence) {
            if (!(fighter.action_data[1] % 6)) {
                fighter.collision = AttackObject::kHitContact;
                if (fighter.action_data[2] < 3 + (fighter.skill_levels[3] >= 4)) {
                    ShootSpiritFan(fighter, high, false);
                }
            }
        } else if (!(fighter.action_data[1] % 6)) {
            fighter.collision = AttackObject::kHitContact;
            const int bonus = fighter.skill_levels[3] >= 4;
            if (fighter.action_data[2] < 3 + bonus) {
                ShootSpiritFan(fighter, high, false);
            } else if (fighter.action_data[3] < 2 + bonus) {
                ShootSpiritFan(fighter, high, true);
            }
        }
        ++fighter.action_data[1];
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (ChargeFan(fighter)) {
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            BeginSpiritFan(fighter);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        BeginSpiritFan(fighter);
    }
}

__forceinline void ShootWideFan(Komachi& fighter, bool charged) {
    if (!(fighter.action_data[1] % 5) && fighter.action_data[2] < (charged ? 2 : 1)) {
        fighter.PlayCharacterSound(14);
        float args[3];
        args[0] = charged ? 45.0f - fighter.action_data[2] * 90.0f :
        fighter.action_data[2] * -60.0f;
        args[1] = 7;
        args[2] = 0;
        fighter.Spawn(827, fighter.position.x + 90 * fighter.direction,
                      fighter.position.y + 180, fighter.direction, 1, args, 3);
        ++fighter.action_data[2];
    }
    ++fighter.action_data[1];
}

__forceinline void WideFan(Komachi& fighter, int button) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[button]) {
        fighter.charging = false;
    }
    if (fighter.action_data[0] == 1) {
        if (!fighter.sequence) {
            ShootWideFan(fighter, false);
        }
        if (fighter.sequence == 1) {
            ShootWideFan(fighter, true);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (ChargeFan(fighter)) {
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.action_data[0] = 1;
            SkillCost(fighter);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        fighter.action_data[0] = 1;
        SkillCost(fighter);
    }
}

__forceinline void AimAirFan(Komachi& fighter) {
    fighter.action_data[2] = -static_cast<short>(Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
    if (fighter.action_data[2] < -10) {
        fighter.action_data[2] = -10;
    }
    if (fighter.action_data[2] > 10) {
        fighter.action_data[2] = 10;
    }
}

__forceinline void AirFanShot(Komachi& fighter) {
    float args[3];
    args[0] = fighter.action_data[2] + 30.0f - RandomU32() % 60;
    args[1] = 15;
    args[2] = static_cast<float>(RandomRange(4));
    fighter.Spawn(808, fighter.position.x + 44 * fighter.direction, fighter.position.y + 85,
                  fighter.direction, 1, args, 3);
}

__forceinline void CoinBurst(Komachi& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 11;
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, heavy ? 11 : 7)) {
        SkillCost(fighter);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(21);
        float args[3];
        CoinRing(fighter, 180, 60, 30, 10, args);
        args[0] = 0;
        args[1] = 0;
        args[2] = heavy ? 5.0f : 0.0f;
        fighter.Spawn(830, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        fighter.spirit_trigger_time = 2;
        ScatterSpirits(fighter, args);
    }
}

__forceinline bool MoveRush(Komachi& fighter, bool heavy) {
    fighter.skill_index = 9;
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (!fighter.sequence && fighter.frame >= 7) {
        fighter.speed.x += fighter.gravity.x;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 1 && AccelerateRush(fighter, heavy)) {
        return false;
    }
    if (fighter.sequence == 2 && fighter.frame <= 1) {
        BrakeForward(fighter, 0.05f);
        RushParticle(fighter, false);
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            return false;
        }
    }
    if (fighter.sequence == 5 && fighter.frame <= 1) {
        BrakeForward(fighter, 0.1f);
        RushParticle(fighter, false);
    }
    return true;
}

__forceinline void RushCues(Komachi& fighter) {
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        fighter.speed.x = -10;
        fighter.gravity.x = 1;
        fighter.PlayCharacterSound(50);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(16);
    }
    if (fighter.sequence == 6 && EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(16);
    }
    if (fighter.sequence == 8 && EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(16);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 7.5f;
    }
    if (EnteredSequence(fighter, 3)) {
        RushJump(fighter, -4);
    }
}

__forceinline void ReleaseRecoil(Komachi& fighter) {
    if (fighter.sequence == 2) {
        fighter.action_values[0] -= 0.4f;
        if (fighter.action_values[0] < 0) {
            fighter.action_values[0] = 0;
        }
        fighter.recoil_x = fighter.action_values[0];
        if (fighter.direction == fighter.opponent->direction) {
            fighter.recoil_x = -fighter.action_values[0];
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        SkillCost(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(20);
        fighter.collision = AttackObject::kHitContact;
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 3)) {
        fighter.PlayCharacterSound(16);
        CoinRing(fighter, 120, 60, 30);
    }
}

} // namespace komachi_update
