#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/komachi.h"
#include "fighters/komachi_skills.h"
#include "fighters/spell_update.h"

namespace komachi_update {

using namespace action_update;

__forceinline void EdgeSpirits(Komachi& fighter) {
    float args[3];
    args[0] = RandomRange(12) + 6.0f;
    args[1] = RandomRange(8) + 2.0f;
    args[2] = 0;
    if (fighter.direction == 1) {
        fighter.Spawn(853, g_Camera.left - 50, fighter.position.y + 20 + RandomRange(300),
                      fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(853, g_Camera.right + 50, fighter.position.y + 20 + RandomRange(300),
                      fighter.direction, 1, args, 3);
    }
}

__forceinline bool AdvanceSpellRush(Komachi& fighter, bool spirits) {
    if (spirits) {
        fighter.speed.x += 0.1f;
        if (fighter.speed.x > 4) {
            fighter.speed.x = 3;
        }
    } else {
        fighter.speed.x += fighter.gravity.x;
        if (fighter.speed.x > 25) {
            fighter.speed.x = 17.5f;
        }
        if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] >= 10) {
            fighter.action_data[0] = 0;
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
        }
    }
    if (!(fighter.sequence_time % 2)) {
        RushParticle(fighter, true, spirits);
    }
    if (spirits && !(fighter.sequence_time % 4) && fighter.sequence_time <= 120) {
        EdgeSpirits(fighter);
    }
    if (fighter.sequence_time >= (spirits ? 150 : 50)) {
        if (spirits) {
            fighter.NextSequence();
        } else {
            FinishRush(fighter);
        }
        return true;
    }
    return false;
}

// Keep the fractional half until damage is handed to the battle manager.
// At one point or less this card deals no damage.
__forceinline void HalfLife(Komachi& fighter) {
    fighter.action_values[0] = fighter.opponent->hp * 0.5f;
    if (fighter.action_values[0] <= 1) {
        fighter.action_values[0] = 0;
    }
    fighter.ApplyDamage(static_cast<int>(fighter.action_values[0]), 850, 1, false);
    fighter.opponent->knockback.x = 35;
    fighter.opponent->knockback.y = 15;
    fighter.opponent->limit = 100;
    fighter.opponent->SetAction(74);
    fighter.PlayCharacterSound(52);
    fighter.ShakeCamera(20);
    fighter.CreateEffect(12, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                         fighter.direction, 1);
    CoinRing(fighter, 120, 45, 40, 13);
}

__forceinline void LifeEffect(Komachi& fighter, bool opponent, float* args) {
    if (opponent) {
        fighter.Spawn(854, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                      fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(854, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline void LifeBurst(Komachi& fighter, bool opponent, float* args) {
    args[0] = 0;
    args[1] = 0;
    args[2] = 5;
    LifeEffect(fighter, opponent, args);
    for (int i = 0; i < 6; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(75) * 0.1f + 10;
        args[2] = 4;
        LifeEffect(fighter, opponent, args);
    }
}

__forceinline void ExchangeLife(Komachi& fighter) {
    if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame) {
        float args[3];
        for (float i = 0; i < 8; ++i) {
            args[0] = i * 45;
            args[1] = 0;
            args[2] = 0;
            LifeEffect(fighter, false, args);
        }
        for (float i = 0; i < 8; ++i) {
            args[0] = i * 45;
            args[1] = 0;
            args[2] = 1;
            LifeEffect(fighter, true, args);
        }
        fighter.PlayCharacterSound(55);
    }
    if (fighter.action_data[0] == 1) {
        fighter.action_values[0] = static_cast<float>(fighter.opponent->hp);
        fighter.action_values[1] = static_cast<float>(fighter.hp);
        fighter.opponent->hp = static_cast<short>(fighter.action_values[1]);
        fighter.hp = static_cast<short>(fighter.action_values[0]);
        fighter.ShakeCamera(3);
        float args[3];
        CoinRing(fighter, 120, 45, 40, 13, args);
        LifeBurst(fighter, true, args);
        LifeBurst(fighter, false, args);
        fighter.PlayCharacterSound(56);
        fighter.action_data[0] = 2;
        fighter.action_data[1] = 0;
    }
    if (fighter.action_data[0] == 2 && ++fighter.action_data[1] >= 30) {
        fighter.opponent->knockback.x = 5;
        fighter.opponent->knockback.y = 10;
        fighter.opponent->SetAction(71);
        fighter.NextSequence();
    }
}

// The opening hit holds the opponent in the same action for either card.
// Half Life resolves on the swing. Exchange waits for a signal from 854.
// Keep the frame checks and flash together here. Calling CastSpell changes
// how VC8 passes the layer for the effect on frame 2 of action 601.
__forceinline void LifeSpell(Komachi& fighter, bool exchange) {
    fighter.SetSpellBackground(4, 2);
    fighter.CheckLedge();
    if (!fighter.sequence && fighter.collision == AttackObject::kHitContact) {
        if (!exchange) {
            float args[3] = {0, 0, 1};
            fighter.Spawn(851, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                          fighter.direction, 1, args, 3);
        }
        fighter.opponent->SetAction(102);
        fighter.opponent->Stop();
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame && fighter.sequence == 1) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (!fighter.frame_time && fighter.frame == 2) {
            fighter.pending_time_stop = 40;
            fighter.PlayCommonSound(23);
            fighter.CreateEffect(115, fighter.position.x + 71 * fighter.direction,
                                 fighter.position.y + 73, fighter.direction, 1);
            SpendSpellCard(fighter);
        }
        if (!exchange && !fighter.frame_time && fighter.frame == 4) {
            fighter.speed.x = 20;
        }
        if (!fighter.frame_time && fighter.frame == (exchange ? 6 : 7)) {
            CoinRing(fighter, 120, 45, 40, 13);
        }
        if (!exchange && !fighter.frame_time && fighter.frame == 8) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 1) {
        if (!fighter.frame_time && fighter.frame == 3) {
            fighter.PlayCharacterSound(51);
        }
        if (!exchange && !fighter.frame_time && fighter.frame == 14) {
            HalfLife(fighter);
        }
    }
    if (exchange && fighter.sequence == 2) {
        ExchangeLife(fighter);
    }
}

__forceinline bool MoveSpellRush(Komachi& fighter, bool spirits) {
    if ((!fighter.sequence && fighter.frame >= 10) || fighter.sequence == 1 ||
        fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(4, 2);
    if (fighter.sequence == 1 && AdvanceSpellRush(fighter, spirits)) {
        return false;
    }
    if (fighter.sequence == 2 && fighter.frame <= 1) {
        BrakeForward(fighter, spirits ? 0.1f : 1.0f);
        RushParticle(fighter, false, spirits);
    }
    return true;
}

} // namespace komachi_update
