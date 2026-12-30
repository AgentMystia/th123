#pragma once

#include "fighters/namazu_story.h"
#include "sound/track.h"

namespace namazu_update {

// The last card rotates between a jump and a stationary attack. A jump can
// advance the phase as HP drops, or the timer can interrupt either action.
__forceinline void StartFinalAttack(Namazu& fighter) {
    fighter.SetAction(756);
    float args[3] = {0, 0, 1};
    fighter.Spawn(944, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    fighter.PlayCharacterSound(6);
}

__forceinline void SetJumpSpeed(Namazu& fighter, int direction) {
    fighter.TurnKeepingSpeed();
    if (fighter.direction == direction) {
        fighter.speed.x = RandomRange(40) * 0.1f + 2;
    } else {
        fighter.speed.x = -2.0f - RandomRange(40) * 0.1f;
    }
}

__forceinline void FinalJump(Namazu& fighter, short action) {
    if (!fighter.sequence && !(fighter.sequence_time % 2)) {
        Gather(fighter);
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= 0.3f;
        if (!(fighter.sequence_time % 2)) {
            Gather(fighter);
        }
        if (fighter.IsLanding()) {
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
            fighter.PlayCharacterSound(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            float args[3];
            ImpactRing(fighter, args, true, 940);
            ImpactDebris(fighter, args, 940);
            fighter.SetSequence(3);
            fighter.ShakeCamera(10);
            return;
        }
    }
    if (fighter.Advance()) {
        if (fighter.story_countdown <= 10) {
            if (action == 754) {
                fighter.SetAction(756);
            } else {
                StartFinalAttack(fighter);
            }
        } else {
            fighter.SetAction(action + 1);
            if (action != 754) {
                fighter.TurnKeepingSpeed();
            }
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.y = RandomRange(30) * 0.1f + 10;
        if (fighter.position.x < 400) {
            SetJumpSpeed(fighter, 1);
        } else if (fighter.position.x > 880) {
            SetJumpSpeed(fighter, -1);
        } else {
            fighter.speed.x = 3.0f - RandomRange(60) * 0.1f;
        }
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            fighter.action_values[0] = 15;
            fighter.action_data[1] = 300;
            fighter.action_values[1] = 270;
            fighter.action_data[2] = 14;
            fighter.action_data[3] = 60;
            fighter.action_values[2] = 10;
            break;
        case 2:
            fighter.action_data[0] = 90;
            fighter.action_values[0] = 12;
            fighter.action_data[1] = 270;
            fighter.action_values[1] = 240;
            fighter.action_data[2] = 20;
            fighter.action_data[3] = 90;
            fighter.action_values[2] = 8;
            break;
        case 1:
            fighter.action_data[0] = 120;
            fighter.action_values[0] = 8;
            fighter.action_data[1] = 240;
            fighter.action_values[1] = 240;
            fighter.action_data[2] = 30;
            fighter.action_data[3] = 120;
            fighter.action_values[2] = 6;
            break;
        case 0:
            fighter.action_data[0] = 120;
            fighter.action_values[0] = 6;
            fighter.action_data[1] = 210;
            fighter.action_values[1] = 240;
            fighter.action_data[2] = 30;
            fighter.action_data[3] = 150;
            fighter.action_values[2] = 0;
            break;
        }
        if (action != 754 &&
            static_cast<float>(fighter.hp) / fighter.max_hp <= (action == 750 ? 0.66f : 0.33f)) {
            fighter.SetAction(action + 2, 1);
            float args[3] = {0, 0, action == 750 ? 0.0f : 1.0f};
            fighter.Spawn(944, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
            fighter.PlayCharacterSound(6);
            ImpactRing(fighter, args, true, 0, action == 750 ? 15 : 20);
        }
    }
}

__forceinline void SetQuakeParameters(Namazu& fighter) {
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 90;
            fighter.action_data[1] = 210;
            fighter.action_values[2] = 30;
            fighter.action_data[2] = 400;
            break;
        case 2:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 240;
            fighter.action_values[2] = 22;
            fighter.action_data[2] = 300;
            break;
        case 1:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 270;
            fighter.action_values[2] = 16;
            fighter.action_data[2] = 200;
            break;
        case 0:
            fighter.action_data[0] = 150;
            fighter.action_data[1] = 300;
            fighter.action_values[2] = 10;
            fighter.action_data[2] = 150;
            break;
        }
    }
}

__forceinline void Quake(Namazu& fighter, short id) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (fighter.action_data[2] <= 0) {
        return;
    }
#endif
    assert(fighter.action_data[2] > 0);
    float args[3] = {-90, 40, (RandomRange(100) >= 50) + 4.0f};
    fighter.Spawn(id, fighter.position.x + fighter.action_data[2] -
                  RandomRange(fighter.action_data[2]) * 2.0f,
                  fighter.position.y - 100, fighter.direction, 1, args, 3);
    --fighter.action_values[2];
    for (float i = 0; i < 2; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 15;
        args[2] = 0;
        fighter.Spawn(971, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 20, fighter.direction,
                      1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
    fighter.ShakeCamera(3);
}

__forceinline void FinalQuake(Namazu& fighter, short action, short id, int sound) {
    if (Charge(fighter, action == 755)) {
        return;
    }
    if (fighter.sequence == 3) {
        if (!(fighter.sequence_time % 6) && fighter.action_values[2] > 0) {
            Quake(fighter, id);
        }
        if (fighter.sequence_time >= fighter.action_data[1]) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.Advance()) {
        if (fighter.story_countdown <= 10) {
            if (action == 755) {
                fighter.SetAction(756);
            } else {
                StartFinalAttack(fighter);
            }
        } else {
            fighter.SetAction(action - 1);
        }
    }
    SetQuakeParameters(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.ShakeCamera(15);
        fighter.PlayCharacterSound(sound);
    }
}

__forceinline void EndStory(Namazu& fighter) {
    float args[3] = {2, 0, 0};
    fighter.Spawn(1250, 0, 0, 1, 2, args, 3);
    FadeStageTrack(3000, 0);
    fighter.opponent->round_score = 0;
    fighter.opponent->knocked_out = 3;
    fighter.opponent->hp = 0;
    fighter.opponent->knockback.x = 2;
    fighter.opponent->knockback.y = 80;
    fighter.opponent->SetAction(77);
    fighter.opponent->recovery_delay = 6000;
    fighter.ShakeCamera(30);
    fighter.PlayCharacterSound(8);
    ImpactRing(fighter, args, true, 943, 30);
    for (float i = 0; i < 15; ++i) {
        args[0] = -static_cast<float>(RandomRange(70)) - 20;
        args[1] = RandomRange(80) * 0.1f + 10;
        args[2] = (RandomRange(100) >= 50) + 4.0f;
        fighter.Spawn(900, i * 85 + RandomRange(40), fighter.position.y - RandomRange(200),
                      fighter.direction, 1, args, 3);
    }
    ImpactDebris(fighter, args, 943);
}

__forceinline void Story756(Namazu& fighter) {
    if (!fighter.sequence && !(fighter.sequence_time % 2)) {
        Gather(fighter);
    }
    if (fighter.sequence == 1) {
        float args[3];
        if (!(fighter.sequence_time % 180)) {
            fighter.PlayCharacterSound(7);
        }
        if (RandomRange(100) <= 10) {
            fighter.ShakeCamera(2);
            for (int i = 0; i < 12; ++i) {
                args[0] = -10.0f - RandomRange(160);
                args[1] = RandomRange(50) * 0.1f + 4;
                args[2] = (RandomRange(100) >= 50) + 2.0f;
                fighter.Spawn(940, fighter.position.x + 400 - RandomRange(800),
                              fighter.position.y + Sin(-args[0]) * 20, fighter.direction, 1, args, 3);
            }
        }
        if (!(fighter.sequence_time % 2)) {
            Gather(fighter, args);
        }
        if (fighter.story_countdown <= 0) {
            fighter.story_card_captured = false;
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.opponent->hit_stop = 10;
        if (!(fighter.sequence_time % 20)) {
            fighter.ShakeCamera(30);
            float args[3];
            ImpactRing(fighter, args, true, 0, 30);
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(752);
    }
    SetQuakeParameters(fighter);
    if (EnteredSequence(fighter, 3)) {
        EndStory(fighter);
    }
}

} // namespace namazu_update
