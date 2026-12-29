#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/story_update.h"
#include "fighters/yukari.h"
#include "fighters/yukari_portals.h"
#include "fighters/yukari_spells.h"

#include <cassert>

namespace yukari_update {

using namespace action_update;

enum PortalTarget { kTrackOpponent, kRandomHeight };

__forceinline void StoryRing(Yukari& fighter, float* shot, int period) {
    for (float i = 0; i < 12; ++i) {
        shot[0] = i * 30;
        if (fighter.action_data[2] % period == 0) {
            fighter.Spawn(900, fighter.position.x, fighter.position.y + 100, fighter.direction, 1,
                          shot, 3);
        } else {
            fighter.Spawn(900, fighter.position.x, fighter.position.y + 100, -fighter.direction, 1,
                          shot, 3);
        }
    }
}

__forceinline void RingWave(Yukari& fighter, int interval, int extra_wave) {
    if (fighter.action_data[1] % interval == 0) {
        fighter.PlayCharacterSound(2);
        float shot[3];
        shot[1] = 0;
        shot[2] = 0;
        StoryRing(fighter, shot, 2);
        if (extra_wave && fighter.action_data[2] % extra_wave == 0) {
            shot[2] = 1;
            StoryRing(fighter, shot, 4);
        }
        ++fighter.action_data[2];
    }
}

__forceinline void StoryRings(Yukari& fighter) {
    if (fighter.sequence >= 1 && fighter.sequence <= 3) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.speed.y < 0 && !fighter.action_data[0]) {
            fighter.speed.y = 0;
            fighter.action_data[0] = 1;
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.speed.y < 0) {
            fighter.speed.y = 0;
        }
        if (fighter.action_data[0] == 1) {
            if (fighter.action_data[1] >= 390) {
                fighter.NextSequence();
                fighter.gravity.y = 0.15f;
                return;
            }
            switch (g_Difficulty) {
            case 3:
                RingWave(fighter, 60, 2);
                break;
            case 2:
                RingWave(fighter, 72, 2);
                break;
            case 1:
                RingWave(fighter, 72, 3);
                break;
            case 0:
                RingWave(fighter, 90, 0);
                break;
            }
            ++fighter.action_data[1];
        }
    }
    if (fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            return;
        }
    }
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = RandomRange(10) - 5.0f;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.25f;
    }
}

__forceinline void StoryPortal(Yukari& fighter, int object, int frame) {
    if (EnteredFrame(fighter, frame)) {
        if (object == 910) {
            fighter.center.x = 0;
            fighter.center.y = 135;
        }
        float portal[3];
        portal[0] = 0;
        portal[1] = 0;
        portal[2] = 1;
        fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction, -1, portal,
                      3);
        PortalRims(fighter, portal, object, true);
        fighter.PlayCharacterSound(1);
    }
    if (EnteredFrame(fighter, frame == 1 ? 5 : 6)) {
        float portal[3];
        portal[0] = 0;
        portal[1] = 0;
        portal[2] = 5;
        fighter.Spawn(object, fighter.position.x, fighter.position.y, fighter.direction, 1, portal,
                      3);
        fighter.PlayCharacterSound(5);
    }
}

__forceinline void StoryExit(Yukari& fighter) {
    float portal[3];
    portal[0] = 0;
    portal[1] = 0;
    portal[2] = 6;
    fighter.Spawn(910, fighter.position.x, fighter.position.y, fighter.direction, 1, portal, 3);
}

__forceinline void StoryLaunch(Yukari& fighter, float type) {
    float portal[3];
    PortalRims(fighter, portal, 910);
    portal[2] = type;
    fighter.Spawn(910, fighter.position.x, fighter.position.y - 250, fighter.direction, 1, portal,
                  3);
    fighter.PlayCharacterSound(1);
}

__forceinline void PortalBurst(Yukari& fighter, int count, int angle, int spread,
                              int speed, int speed_range, float* shot) {
    fighter.action_data[4] = 1;
    for (int i = 0; i < count; ++i) {
        shot[0] = static_cast<float>(angle) - RandomRange(spread);
        shot[1] = RandomRange(speed_range) * 0.1f + speed;
        shot[2] = 12;
        fighter.Spawn(910, fighter.position.x + 100 - RandomRange(200), fighter.owner->position.y,
                      fighter.direction, 1, shot, 3);
    }
}

__forceinline void StorySpin(Yukari& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    SpinSound(fighter);
    RenewSpinContact(fighter);
    if (fighter.IsLanding()) {
        fighter.Reset();
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.NextSequence();
    }
}

__forceinline void TrackOpponent(Yukari& fighter) {
    if (fighter.frame == 0) {
        if (!fighter.frame_time) {
            fighter.speed.x = (fighter.opponent->position.x - fighter.position.x) *
                              fighter.direction / 60;
            fighter.speed.y = 0;
        }
        if (fighter.frame_time == 60) {
            fighter.speed.x = 0;
        }
        switch (g_Difficulty) {
        case 3:
            if (fighter.sequence_time >= 60) {
                fighter.NextFrame();
                fighter.speed.x = 0;
            }
            break;
        // The middle difficulties share the delay. Keeping their cases
        // separate preserves VC8's use of the common threshold.
        case 2:
            if (fighter.sequence_time >= 70) {
                fighter.NextFrame();
                fighter.speed.x = 0;
            }
            break;
        case 1:
            if (fighter.sequence_time >= 70) {
                fighter.NextFrame();
                fighter.speed.x = 0;
            }
            break;
        case 0:
            if (fighter.sequence_time >= 90) {
                fighter.NextFrame();
                fighter.speed.x = 0;
            }
            break;
        }
    }
    if (EnteredFrame(fighter, 0)) {
        StoryExit(fighter);
    }
    if (EnteredFrame(fighter, 1)) {
        fighter.speed.x = 6;
        StoryLaunch(fighter, 9);
    }
}

__forceinline void PickPortalHeight(Yukari& fighter) {
    if (EnteredFrame(fighter, 0)) {
        fighter.speed.y = 0;
        float height = static_cast<float>(RandomRange(3));
        if (height == 0) {
            fighter.position.y = 0;
        }
        if (height == 1) {
            fighter.position.y = 200;
        }
        if (height == 2) {
            fighter.position.y = 400;
        }
        StoryExit(fighter);
    }
    if (fighter.frame == 0) {
        if (fighter.frame_time < 10) {
            fighter.speed.x = 7;
        }
        if (fighter.frame_time == 10) {
            fighter.speed.x = 7;
            StoryLaunch(fighter, 10);
        }
    }
    if (fighter.frame == 1) {
        RenewSpinContact(fighter);
    }
}

__forceinline void StoryPortalAttack(Yukari& fighter, PortalTarget target) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    story::AdvanceStory(fighter);
    if (target == kTrackOpponent && EnteredSequence(fighter, 1)) {
        fighter.speed.x = 30;
    }
    if (fighter.sequence == 0) {
        StoryPortal(fighter, 910, 1);
    }
    if (fighter.sequence == 1) {
        if (target == kTrackOpponent) {
            TrackOpponent(fighter);
        } else {
            PickPortalHeight(fighter);
        }
    }
    if (fighter.sequence == 2) {
        if (target == kTrackOpponent && !fighter.action_data[4]) {
            float shot[3];
            switch (g_Difficulty) {
            case 1:
                PortalBurst(fighter, 13, -60, 60, 5, 70, shot);
                break;
            case 2:
                PortalBurst(fighter, 18, -50, 80, 8, 80, shot);
                break;
            case 3:
                PortalBurst(fighter, 23, -40, 100, 10, 100, shot);
                break;
            }
        }
        StorySpin(fighter);
    }
}

__forceinline void StoryScatter(Yukari& fighter) {
    fighter.speed.x *= 0.98f;
    fighter.speed.y *= 0.98f;
    if (fighter.sequence == 1 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(704);
        fighter.scatter_delay = static_cast<short>(RandomRange(60) + 120);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.scatter_timer = 270;
            break;
        case 2:
            fighter.scatter_timer = 240;
            break;
        case 1:
            fighter.scatter_timer = 210;
            break;
        case 0:
            fighter.scatter_timer = 180;
            break;
        }
    }
    if (EnteredSequence(fighter, 3) && fighter.position.y <= fighter.GroundHeight()) {
        fighter.Stop();
        fighter.SetAction(Character::kStoryIdle);
        fighter.scatter_delay = static_cast<short>(RandomRange(60) + 120);
    }
}

__forceinline void StoryTarget(Yukari& fighter) {
    if (fighter.action_data[0] == 1) {
        if (fighter.action_data[1] % 5 == 0) {
            // The original only assigns a limit for the four story difficulties.
            assert(g_Difficulty >= 0 && g_Difficulty <= 3);
            short limit;
#ifndef TH123_MATCH_RETAIL_LAYOUT
            limit = 3;
#endif
            switch (g_Difficulty) {
            case 3:
                limit = 5;
                break;
            case 2:
                limit = 4;
                break;
            case 1:
            case 0:
                limit = 3;
                break;
            }
            if (fighter.action_data[2] < limit) {
                TargetGap(fighter, kAirShot, 930);
            }
            ++fighter.action_data[2];
        }
        ++fighter.action_data[1];
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 5)) {
        fighter.action_data[0] = 1;
    }
}

__forceinline void StoryEntrance(Yukari& fighter) {
    fighter.position.x = 640;
    fighter.position.y = 200;
    if (!fighter.action_data[0]) {
        if (fighter.sequence == 0) {
            fighter.SetSequence(1);
        }
        ++fighter.action_data[1];
        if (fighter.action_data[1] == 60) {
            story::StartCard(fighter);
        }
        if (fighter.action_data[1] >= 60) {
            if (fighter.channels.alpha <= 250) {
                fighter.channels.alpha += 5;
            } else {
                fighter.channels.alpha = 255;
                fighter.action_data[0] = 1;
                fighter.action_data[1] = 0;
            }
        }
    }
    if (fighter.action_data[0] == 1) {
        ++fighter.action_data[1];
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 1 && !fighter.frame && !fighter.frame_time &&
        fighter.action_data[0] == 1 && fighter.action_data[1] >= 60) {
        fighter.NextSequence();
    }
}

} // namespace yukari_update
