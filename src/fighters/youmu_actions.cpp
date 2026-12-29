#include "fighters/youmu.h"
#include "fighters/action_start.h"

namespace {

// Youmu also clears the slot that most other fighters keep across shots.
__forceinline void ResetShot(Youmu& fighter) {
    fighter.action_data[1] = 0;
    fighter.action_data[2] = 0;
    fighter.action_data[3] = 0;
    fighter.action_data[4] = 0;
    fighter.action_data[0] = 0;
    fighter.unknown_7f4[0] = 1;
}

__forceinline void StoryJump(Youmu& fighter) {
    fighter.Stop();
    fighter.PlayCommonSound(31);
    fighter.speed.x = 17.5f;
    fighter.action_data[0] = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 1.2f;
}

} // namespace

void Youmu::InitializeAction() {
    using namespace action_start;
    // The companion persists across action changes within a round.
    if (!companion_spawned) {
        float parameters[] = {0, 0, 0};
        Spawn(899, position.x - direction * 600, position.y + 100, direction, -1, parameters, 3);
        companion_spawned = true;
    }

    switch (action) {
    case kWalkForward:
        speed.x = 4;
        break;
    case kWalkBack:
        speed.x = -4;
        break;
    case kAlternateFlight:
        Reset();
        // Fall through.
    case kFlight:
        FlightMotion(*this, 14.5f, 95);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 311:
    case 321:
    case 322:
    case 323:
    case 330:
        if (!preserve_speed) {
            Stop();
        }
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        break;
    case 302:
        if (!preserve_speed) {
            Stop();
        }
        collision = kNoContact;
        action_data[4] = 0;
        unknown_7f4[0] = 1;
        current_pose.collision_limit = collision_limit = 1;
        break;
    case 304:
        preserve_speed = false;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        current_pose.collision_limit = collision_limit = 1;
        Stop();
        break;
    case 305:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        break;
    case 306:
    case 309:
        collision = kNoContact;
        action_data[0] = 0;
        current_pose.collision_limit = collision_limit = 1;
        break;
    case 307:
        Stop();
        action_values[0] = 0;
        collision = kNoContact;
        action_data[0] = 0;
        current_pose.collision_limit = collision_limit = 1;
        break;
    case 308:
        Stop();
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        break;
    case 310:
        // This limit belongs to the main fighter only.
        speed.x = 0;
        collision = kNoContact;
        speed.y = 0;
        action_data[0] = 0;
        gravity.y = 0.5f;
        collision_limit = 99;
        break;
    case 320:
        preserve_speed = false;
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 402:
    case 410:
    case 411:
    case 412:
        collision = kHitContact;
        Stop();
        ResetShot(*this);
        break;
    case 404:
    case 406:
        collision = kHitContact;
        ResetShot(*this);
        break;
    case 408:
        speed.x = 14;
        preserve_speed = false;
        collision = kNoContact;
        action_data[0] = 0;
        speed.y = 0;
        current_pose.collision_limit = collision_limit = 1;
        gravity.y = 0;
        break;
    case 414:
    case 415:
    case 416:
        gravity.y = 0;
        collision = kHitContact;
        ResetShot(*this);
        Slow(*this, 0.2f);
        break;
    case 418:
        speed.x = 14;
        preserve_speed = false;
        collision = kNoContact;
        action_data[0] = 0;
        speed.y = 0;
        current_pose.collision_limit = collision_limit = 1;
        break;

    // Skills
    case 500:
    case 501:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 505:
    case 506:
    case 560:
    case 561:
    case 565:
    case 566:
    case 570:
    case 571:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 507:
    case 508:
        collision = kNoContact;
        Slow(*this, 0.1f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        gravity.y = 0.05f;
        break;
    case 510:
    case 511:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 520:
    case 521:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        Stop();
        unknown_7f4[0] = 1;
        if (skill_levels[1] >= 1) {
            strike_immunity = 2;
        }
        break;
    case 525:
    case 526:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        Stop();
        unknown_7f4[0] = 1;
        if (skill_levels[5] >= 2) {
            SetSequence(skill_levels[5]);
        }
        break;
    case 529:
        preserve_speed = false;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        current_pose.collision_limit = collision_limit = 1;
        Stop();
        break;
    case 530:
    case 531:
        collision = kNoContact;
        collision_limit = 0;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 540:
    case 541:
    case 545:
    case 550:
    case 551:
    case 552:
    case 553:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 546:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 3;
        Stop();
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 572:
    case 573:
        gravity.y = 0;
        collision = kNoContact;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.1f);
        break;

    // Spell cards
    case 600:
    case 603:
    case 612:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 1;
        Stop();
        action_data[0] = 0;
        break;
    case 601:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 5;
        Stop();
        action_data[0] = 0;
        break;
    case 604:
        collision = kNoContact;
        current_pose.collision_limit = collision_limit = 6;
        Stop();
        action_data[0] = 0;
        break;
    case 602:
    case 605:
    case 606:
    case 607:
    case 710:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        break;
    case 608:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        UseCard(0, 0, 60);
        ReduceCardWeather();
        AdvanceWeather();
        break;

    // Story actions
    case 720:
    case 730:
        collision = kNoContact;
        Stop();
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[0] = 0;
        break;
    case kStoryEntrance:
        StoryJump(*this);
        break;
    case kStoryAppearance:
        StoryJump(*this);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
