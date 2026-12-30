#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/namazu.h"

namespace namazu_update {

using namespace action_update;

__forceinline void SetDiveMask(Namazu& fighter) {
    fighter.SetMask(995);
    fighter.mask->scale.y = fighter.mask->scale.x = 20;
    fighter.mask->position.x = fighter.position.x;
    fighter.mask->position.y = fighter.GroundHeight();
    fighter.mask->direction = fighter.direction;
}

// Sequence 4 reuses the three timing slots for the next attack. An animation
// transition into sequence 8 shortens the wait before the next selection.
__forceinline void SelectDive(Namazu& fighter, bool quick) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 60;
        fighter.action_data[1] = quick ? 20 : 40;
        fighter.action_data[2] = 240;
        fighter.action_data[3] = static_cast<short>(RandomRange(3));
        break;
    case 2:
        fighter.action_data[0] = 90;
        fighter.action_data[1] = quick ? 20 : 50;
        fighter.action_data[2] = 210;
        fighter.action_data[3] = static_cast<short>(RandomRange(3));
        break;
    case 1:
        fighter.action_data[0] = 120;
        fighter.action_data[1] = quick ? 30 : 60;
        fighter.action_data[2] = 180;
        fighter.action_data[3] = static_cast<short>(RandomRange(3));
        break;
    case 0:
        fighter.action_data[0] = 180;
        fighter.action_data[1] = quick ? 45 : 60;
        fighter.action_data[2] = 120;
        fighter.action_data[3] = static_cast<short>(RandomRange(3));
        break;
    }
}

__forceinline void BeginSwim(Namazu& fighter) {
    fighter.NextSequence();
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 3;
        fighter.action_data[1] = 10;
        fighter.action_data[2] = 180;
        fighter.action_data[3] = 50;
        break;
    case 2:
        fighter.action_data[0] = 2;
        fighter.action_data[1] = 10;
        fighter.action_data[2] = 180;
        fighter.action_data[3] = 50;
        break;
    case 1:
        fighter.action_data[0] = 2;
        fighter.action_data[1] = 8;
        fighter.action_data[2] = 180;
        fighter.action_data[3] = 50;
        break;
    case 0:
        fighter.action_data[0] = 1;
        fighter.action_data[1] = 6;
        fighter.action_data[2] = 180;
        fighter.action_data[3] = 60;
        break;
    }
}

__forceinline void BeginBreach(Namazu& fighter) {
    fighter.SetSequence(9);
    fighter.position.y = fighter.GroundHeight() - 340;
    SetDiveMask(fighter);
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 3;
        fighter.action_data[1] = 10;
        fighter.action_data[2] = 20;
        fighter.action_data[3] = 0;
        break;
    case 2:
        fighter.action_data[0] = 2;
        fighter.action_data[1] = 8;
        fighter.action_data[2] = 30;
        fighter.action_data[3] = 0;
        break;
    case 1:
        fighter.action_data[0] = 2;
        fighter.action_data[1] = 5;
        fighter.action_data[2] = 40;
        fighter.action_data[3] = 0;
        break;
    case 0:
        fighter.action_data[0] = 1;
        fighter.action_data[1] = 3;
        fighter.action_data[2] = 20;
        fighter.action_data[3] = 0;
        break;
    }
}

__forceinline void BeginRush(Namazu& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 2;
        fighter.action_data[1] = 10;
        fighter.action_data[2] = 40;
        fighter.action_data[3] = 0;
        break;
    case 2:
        fighter.action_data[0] = 1;
        fighter.action_data[1] = 8;
        fighter.action_data[2] = 60;
        fighter.action_data[3] = 0;
        break;
    case 1:
        fighter.action_data[0] = 0;
        fighter.action_data[1] = 5;
        fighter.action_data[2] = 60;
        fighter.action_data[3] = 0;
        break;
    case 0:
        fighter.action_data[0] = 0;
        fighter.action_data[1] = 3;
        fighter.action_data[2] = 60;
        fighter.action_data[3] = 0;
        break;
    }
    fighter.SetSequence(8);
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.TurnKeepingSpeed();
}

__forceinline void Surface(Namazu& fighter) {
    float args[3] = {0, 0, 1};
    fighter.Spawn(910, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    fighter.PlayCharacterSound(3);
}

__forceinline void Spray(Namazu& fighter, float* args, int count, bool swim, float speed) {
    for (int i = 0; i < fighter.action_data[1] * count; ++i) {
        args[0] = -static_cast<float>(RandomRange(swim ? 80 : 20)) - (swim ? 95 : 80);
        args[1] = RandomRange(swim ? 100 : 150) * 0.1f + speed;
        args[2] = 4;
        fighter.Spawn(910, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.GroundHeight() + Sin(-args[0]) * 20, fighter.direction, 1, args, 3);
    }
}

__forceinline void AccelerateRush(Namazu& fighter) {
    fighter.speed.x += 0.5f;
    if (fighter.speed.x >= 12.5f) {
        fighter.speed.x = 12.5f;
    }
}

__forceinline void Story720(Namazu& fighter) {
    if (fighter.position.y < fighter.GroundHeight()) {
        fighter.shadow = false;
    } else {
        fighter.shadow = true;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= 0.2f;
        if (!fighter.action_data[0] && fighter.speed.y < 0) {
            SetDiveMask(fighter);
            fighter.action_data[0] = 1;
        }
        if (fighter.action_data[0] == 1 && fighter.position.y <= fighter.GroundHeight()) {
            fighter.strike_immunity = 180;
            fighter.projectile_immunity = 180;
            ++fighter.action_data[0];
            Surface(fighter);
        }
        if (fighter.action_data[0] >= 2 && fighter.position.y <= -320) {
            fighter.SetSequence(4);
            SelectDive(fighter, false);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence == 4) {
        fighter.speed.y = 0;
        if (--fighter.action_data[1] <= 0) {
            if (!fighter.action_data[3]) {
                BeginSwim(fighter);
                return;
            }
            if (fighter.action_data[3] == 1) {
                BeginBreach(fighter);
                return;
            }
            if (fighter.action_data[3] == 2) {
                BeginRush(fighter);
                return;
            }
        }
    }
    if (EnteredSequence(fighter, 5)) {
        float args[3] = {0, 0, 1};
        fighter.Spawn(910, fighter.position.x, fighter.GroundHeight(), fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 5;
        fighter.Spawn(910, fighter.position.x, fighter.GroundHeight(), fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 5) {
        fighter.speed.x -= 0.2f;
        if (fighter.speed.x < 3) {
            fighter.speed.x = 3;
        }
    }
    if (fighter.sequence == 6) {
        fighter.speed.y = 0;
        // BeginSwim supplies a positive period on entry to sequence 6.
        if (
#ifndef TH123_MATCH_RETAIL_LAYOUT
            fighter.action_data[3] > 0 &&
#endif
            fighter.sequence_time % fighter.action_data[3] == 1 && fighter.action_data[0] > 0) {
            fighter.PlayCharacterSound(3);
            float args[3];
            Spray(fighter, args, 1, true, 10);
            --fighter.action_data[0];
        }
        if (fighter.action_data[2] > 0) {
            --fighter.action_data[2];
        } else {
            if (fighter.action_data[0] <= 0) {
                fighter.NextSequence();
                return;
            }
            --fighter.action_data[0];
        }
    }
    if (fighter.sequence == 7) {
        fighter.speed.x += 0.2f;
        if (fighter.speed.x > 6) {
            fighter.speed.x = 6;
        }
    }
    if (fighter.sequence == 8) {
        fighter.speed.y = 0;
        if (fighter.frame >= 4) {
            BrakeForward(fighter, 0.25f);
        } else {
            AccelerateRush(fighter);
        }
        if (EnteredFrame(fighter, 1)) {
            Surface(fighter);
        }
        if (EnteredFrame(fighter, 2)) {
            fighter.collision_limit = 1;
            fighter.collision = AttackObject::kNoContact;
        }
        if (EnteredFrame(fighter, 9)) {
            fighter.TurnKeepingSpeed();
        }
        if (fighter.frame == 9) {
            AccelerateRush(fighter);
            if (++fighter.action_data[3] > fighter.action_data[2]) {
                if (fighter.action_data[0] > 0) {
                    --fighter.action_data[0];
                    fighter.SetSequence(8);
                    fighter.action_data[3] = 0;
                    return;
                }
                fighter.speed.x = 6;
                fighter.SetSequence(4);
                fighter.position.y = fighter.GroundHeight();
                SelectDive(fighter, false);
                return;
            }
        }
    }
    if (fighter.sequence == 9) {
        fighter.mask->position.x = fighter.position.x;
        if (fighter.position.y <= fighter.GroundHeight()) {
            fighter.strike_immunity = 3;
            fighter.projectile_immunity = 3;
        }
        if (fighter.position.y <= fighter.GroundHeight() - 340) {
            fighter.position.y = fighter.GroundHeight() - 340;
            fighter.speed.y = 0;
            if (++fighter.action_data[3] >= fighter.action_data[2]) {
                if (fighter.action_data[0] > 0) {
                    fighter.PlayCharacterSound(3);
                    float args[3] = {0, 0, 1};
                    fighter.Spawn(910, fighter.position.x, fighter.GroundHeight(), fighter.direction, 1,
                                  args, 3);
                    --fighter.action_data[0];
                    fighter.action_data[4] = 0;
                    fighter.speed.y = 15;
                    fighter.gravity.y = 0.25f;
                    if (fighter.action_data[0] <= 0) {
                        fighter.speed.y = 20;
                        fighter.gravity.y = 0.25f;
                    }
                } else {
                    fighter.SetSequence(4);
                    fighter.position.y = fighter.GroundHeight();
                    fighter.ClearMask();
                    SelectDive(fighter, false);
                    return;
                }
            }
        }
        if (fighter.action_data[3] >= fighter.action_data[2]) {
            fighter.speed.y -= fighter.gravity.y;
            if (!fighter.action_data[4] && fighter.speed.y < 0 &&
                fighter.position.y <= fighter.GroundHeight()) {
                fighter.PlayCharacterSound(3);
                float args[3] = {0, 0, 1};
                fighter.Spawn(910, fighter.position.x, fighter.GroundHeight(), fighter.direction, 1,
                              args, 3);
                fighter.action_data[4] = 1;
                if (fighter.action_data[0] > 0) {
                    Spray(fighter, args, 1, false, 6);
                } else {
                    Spray(fighter, args, 2, false, 9);
                }
            }
        }
    }
    if (fighter.speed.x > 0 && fighter.direction == 1 && fighter.position.x > 1480) {
        fighter.direction = -1;
    }
    if (fighter.speed.x > 0 && fighter.direction == -1 && fighter.position.x < -200) {
        fighter.direction = 1;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.action_data[0] = 0;
        fighter.clamp_vertical = false;
        fighter.clamp_horizontal = false;
        fighter.speed.y = 7.5f;
        fighter.gravity.y = 0.5f;
        fighter.speed.x = 6;
    }
    if (EnteredSequence(fighter, 8)) {
        SelectDive(fighter, true);
        fighter.SetSequence(4);
    }
}

} // namespace namazu_update
