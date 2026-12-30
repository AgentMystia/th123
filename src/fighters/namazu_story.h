#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/namazu.h"
#include "fighters/story_update.h"

#include <cassert>

namespace namazu_update {

using namespace action_update;

// The front/back layer for the impact ring depends on which side of the ellipse
// each particle occupies. The two ripples reuse the last particle's angle.
__forceinline void ImpactRing(Namazu& fighter, float* args, bool strong,
                              short ripple = 900, float speed = 15) {
    for (float i = 0; i < (strong ? 20 : 15); ++i) {
        args[0] = i * (strong ? 18 : 24) + RandomRange(10);
        args[1] = RandomRange(strong ? 50 : 20) * 0.1f + (strong ? speed : 10);
        args[2] = 0;
        fighter.Spawn(971, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 20, fighter.direction,
                      1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
    if (strong && ripple) {
        args[1] = 0.4f;
        args[2] = 0;
        fighter.Spawn(ripple, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        args[1] = 0.3f;
        args[2] = 1;
        fighter.Spawn(ripple, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
    }
}

__forceinline void ImpactDust(Namazu& fighter) {
    float args[3];
    ImpactRing(fighter, args, false);
}

__forceinline void ImpactDebris(Namazu& fighter, float* args, short id) {
    for (int i = 0; i < 12; ++i) {
        args[0] = -10.0f - RandomRange(160);
        args[1] = RandomRange(50) * 0.1f + 15;
        args[2] = (RandomRange(100) >= 50) + 2.0f;
        fighter.Spawn(id, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 20, fighter.direction, 1, args, 3);
    }
}

__forceinline void ImpactSpray(Namazu& fighter, float* args, short id) {
    args[0] = -static_cast<float>(RandomRange(140)) - 20;
    args[1] = RandomRange(80) * 0.1f + 10;
    if (id != 981 && g_Difficulty == 2) {
        args[1] = RandomRange(100) * 0.1f + 10;
    }
    if (id != 981 && g_Difficulty == 3) {
        args[1] = RandomRange(120) * 0.1f + 10;
    }
    args[2] = (RandomRange(100) >= 50) + 4.0f;
    fighter.Spawn(id, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                  fighter.position.y + Sin(-args[0]) * 20, fighter.direction, 1, args, 3);
}

__forceinline void StoryImpact(Namazu& fighter, short id) {
    fighter.PlayCharacterSound(1);
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
    float args[3];
    ImpactRing(fighter, args, true);
    if (id == 981) {
        for (float i = 0; i < 6; ++i) {
            ImpactSpray(fighter, args, id);
        }
    } else {
        for (float i = 0; i < fighter.action_values[0]; ++i) {
            ImpactSpray(fighter, args, id);
        }
    }
    ImpactDebris(fighter, args, id);
}

__forceinline void ShowCard(Namazu& fighter, bool final_card) {
    fighter.story_card_captured = true;
    fighter.ShowStoryCard(-1);
    fighter.SetSpellBackground(2, -1);
    fighter.accumulated_damage = 0;
    fighter.RestoreHealth();
    fighter.flag_868 = true;
    fighter.counters[4] = 0;
    fighter.counters[story::kStep] = 1;
    fighter.counters[1] = 0;
    fighter.counters[0] = 0;
    fighter.PlayCommonSound(23);
    if (!final_card) {
        fighter.story_armor_state = 1;
        fighter.story_armor_icon = 1;
        float args[3] = {0, 0, 0};
        fighter.Spawn(1201, 180, 130, 1, 2, args, 3);
        args[2] = 1;
        fighter.Spawn(1202, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, -1, args, 3);
    } else {
        fighter.story_armor_icon = 1;
        fighter.story_countdown = 60;
        fighter.story_countdown_start = 60;
        float args[3] = {0, 0, 0};
        fighter.Spawn(1203, 180, 130, 1, 2, args, 3);
    }
}

__forceinline void Gather(Namazu& fighter, float* args) {
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(400) + 200.0f;
    args[2] = static_cast<float>(RandomRange(100) >= 50);
    fighter.Spawn(970,
                  fighter.position.x + (fighter.attack_frame->effect_x +
                                        Cos(-args[0]) * args[1]) * fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y + Sin(-args[0]) * args[1],
                  fighter.direction, 1, args, 3);
}

__forceinline void Gather(Namazu& fighter) {
    float args[3];
    Gather(fighter, args);
}

__forceinline bool Charge(Namazu& fighter, bool turn = true) {
    if (!fighter.sequence && !(fighter.sequence_time % 2)) {
        Gather(fighter);
    }
    if (fighter.sequence == 1) {
        if (!(fighter.sequence_time % 2) && fighter.sequence_time <= fighter.action_data[0] - 30) {
            Gather(fighter);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            if (turn) {
                fighter.TurnKeepingSpeed();
            }
            return true;
        }
    }
    return false;
}

// Wall bounce and vertical slam use the same spray but different launch angles.
__forceinline void Scatter(Namazu& fighter, float* args, bool wall) {
    if (fighter.action_values[2] > 0) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (fighter.action_data[3] <= 0) {
            return;
        }
#endif
        assert(fighter.action_data[3] > 0);
        for (float i = 0; i < fighter.action_values[2]; ++i) {
            args[0] = wall ? RandomRange(110) - 190.0f : -static_cast<float>(RandomRange(180));
            args[1] = RandomRange(fighter.action_data[3]) * 0.1f + fighter.action_values[3];
            args[2] = 0;
            fighter.Spawn(920,
                          fighter.position.x + Cos(-args[0]) * (args[1] * 10) * fighter.direction,
                          fighter.position.y + Sin(-args[0]) * (args[1] * 10), fighter.direction,
                          1, args, 3);
        }
    }
}

__forceinline void Rebound(Namazu& fighter) {
    if (EnteredSequence(fighter, 6)) {
        fighter.speed.x = fighter.action_values[0] * 0.2f;
        fighter.speed.y = -fighter.action_values[1] * 0.2f;
        fighter.gravity.y = 0.2f;
    }
}

__forceinline void Story731(Namazu& fighter) {
    if (fighter.sequence <= 2 || fighter.sequence >= 5) {
        fighter.CheckLedge();
    }
    if (Charge(fighter)) {
        return;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.speed.y < 0) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.PlayCharacterSound(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            float args[3];
            ImpactRing(fighter, args, true);
            Scatter(fighter, args, false);
            fighter.NextSequence();
            fighter.ShakeCamera(10);
            return;
        }
    }
    if (fighter.sequence == 6 && fighter.sequence_time >= 60) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            fighter.action_data[1] = 120;
            fighter.action_values[2] = 50;
            fighter.action_values[1] = 45;
            fighter.action_values[3] = 1;
            fighter.action_data[3] = 180;
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            break;
        case 2:
            fighter.action_data[0] = 90;
            fighter.action_data[1] = 150;
            fighter.action_values[2] = 40;
            fighter.action_values[1] = 45;
            fighter.action_values[3] = 2;
            fighter.action_data[3] = 160;
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
            break;
        case 1:
            fighter.action_data[0] = 90;
            fighter.action_data[1] = 150;
            fighter.action_values[2] = 25;
            fighter.action_values[1] = 45;
            fighter.action_values[3] = 3;
            fighter.action_data[3] = 100;
            fighter.collision_limit = 0;
            fighter.collision = AttackObject::kNoContact;
            break;
        case 0:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 180;
            fighter.action_values[2] = 15;
            fighter.action_values[1] = 45;
            fighter.action_values[3] = 4;
            fighter.action_data[3] = 40;
            fighter.collision_limit = 0;
            fighter.collision = AttackObject::kNoContact;
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.speed.y = fighter.action_values[1];
        fighter.speed.x = 0;
        fighter.gravity.y = 1;
    }
}

__forceinline void Story740(Namazu& fighter) {
    if (Charge(fighter)) {
        return;
    }
    if (fighter.sequence == 3) {
        if (fighter.action_values[0] > 0) {
            if (!(fighter.sequence_time % 2) &&
                fighter.sequence_time >= fighter.action_data[1] - 120) {
                Gather(fighter);
            }
#ifndef TH123_MATCH_RETAIL_LAYOUT
            if (fighter.action_data[2] <= 0) {
                AdvanceOrIdle(fighter);
                return;
            }
#endif
            assert(fighter.action_data[2] > 0);
            if (!(fighter.sequence_time % fighter.action_data[2]) &&
                fighter.sequence_time <= fighter.action_data[1] - 120) {
                float args[4] = {static_cast<float>(RandomRange(360)), 7.5f, 6,
                                 fighter.action_values[1]};
                fighter.Spawn(930, fighter.position.x + Cos(-args[0]) * 300 * fighter.direction,
                              fighter.position.y + 100 + Sin(-args[0]) * 300,
                              fighter.direction, 1, args, 4);
            }
        }
        if (fighter.sequence_time >= fighter.action_data[1]) {
            if (fighter.action_values[2] > 0) {
                float start = static_cast<float>(RandomRange(360));
                for (float i = 0; i < fighter.action_values[2]; ++i) {
                    float args[4] = {i * 360 / fighter.action_values[2] + start, 17.5f, 4,
                                     fighter.action_values[1]};
                    fighter.Spawn(930, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                                  fighter.position.y + 100 + Sin(-args[0]) * 100,
                                  fighter.direction, 1, args, 4);
                    fighter.PlayCharacterSound(4);
                }
            }
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence <= 3 && RandomRange(100) <= 4) {
        fighter.PlayCharacterSound(5);
    }
    if (fighter.sequence == 5 && fighter.sequence_time >= fighter.action_data[3]) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            fighter.action_values[0] = 15;
            fighter.action_data[1] = 360;
            fighter.action_values[1] = 240;
            fighter.action_data[2] = 22;
            fighter.action_data[3] = 180;
            fighter.action_values[2] = 10;
            break;
        case 2:
            fighter.action_data[0] = 90;
            fighter.action_values[0] = 12;
            fighter.action_data[1] = 360;
            fighter.action_values[1] = 210;
            fighter.action_data[2] = 28;
            fighter.action_data[3] = 180;
            fighter.action_values[2] = 8;
            break;
        case 1:
            fighter.action_data[0] = 120;
            fighter.action_values[0] = 9;
            fighter.action_data[1] = 300;
            fighter.action_values[1] = 180;
            fighter.action_data[2] = 35;
            fighter.action_data[3] = 210;
            fighter.action_values[2] = 6;
            break;
        case 0:
            fighter.action_data[0] = 120;
            fighter.action_values[0] = 8;
            fighter.action_data[1] = 300;
            fighter.action_values[1] = 120;
            fighter.action_data[2] = 40;
            fighter.action_data[3] = 240;
            fighter.action_values[2] = 0;
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.TurnKeepingSpeed();
        fighter.speed.x = RandomRange(30) * 0.1f;
    }
    Rebound(fighter);
}

} // namespace namazu_update
