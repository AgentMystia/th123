#include "fighters/remilia.h"
#include "fighters/action_start.h"

namespace {

__forceinline void BeginFlight(Remilia& fighter, float speed, float center) {
    fighter.speed.x = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.6f;
    fighter.center.x = 0;
    fighter.center.y = center;
    fighter.action_values[0] = speed;
    fighter.action_data[3] = 0;
    fighter.action_values[4] = 0;
}

__forceinline void StoryJump(Remilia& fighter) {
    fighter.Stop();
    fighter.speed.x = 12;
    fighter.action_data[0] = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.5f;
}

} // namespace

void Remilia::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 6.5f;
        break;
    case kWalkBack:
        speed.x = -6.5f;
        break;
    case kFlight:
        BeginFlight(*this, 25, 75);
        break;
    case kAlternateFlight:
        Reset();
        BeginFlight(*this, 17.5f, 95);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 322:
    case 330:
        GroundAttack(*this, 1);
        break;
    case 302:
        CancelSlide(*this);
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.y = 0;
        preserve_speed = false;
        speed.x = 17.5f;
        collision = kNoContact;
        collision_limit = 1;
        gravity.y = 0;
        break;
    case 306:
    case 325:
        SingleHit(*this);
        break;
    case 307:
        Stop();
        // Fall through.
    case 308:
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 310:
        speed.x = 0;
        action_data[0] = 0;
        collision_limit = 99;
        collision = kNoContact;
        speed.y = 0;
        gravity.y = 0.5f;
        break;
    case 320:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 321:
        GroundAttack(*this, 2);
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 402:
    case 410:
    case 411:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
        collision = kNoContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.x = 17.5f;
        preserve_speed = false;
        speed.y = 0;
        SingleHit(*this);
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        SingleHit(*this);
        break;
    case 412:
        StopAttack(*this, kNoContact);
        break;
    case 414:
        gravity.y = 0.025f;
        collision = kNoContact;
        Slow(*this, 0.2f);
        ResetCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 415:
        collision = kNoContact;
        ResetShotCounters(*this);
        gravity.y = 0.025f;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 416:
        collision = kNoContact;
        gravity.y = 0.025f;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 418:
        speed.x = 17.5f;
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
    case 501:
        action_data[0] = 0;
        skill_index = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 505:
    case 506:
        skill_index = 4;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 510:
    case 511:
        skill_index = 8;
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        // Level four visits both sequences, including their frame setup.
        if (skill_levels[8] >= 2) {
            SetSequence(3);
        }
        if (skill_levels[8] >= 4) {
            SetSequence(4);
        }
        break;
    case 520:
    case 521:
        skill_index = 1;
        unknown_7f4[0] = 1;
        Stop();
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 525:
    case 526:
    case 527:
    case 528:
        skill_index = 5;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        Stop();
        preserve_speed = false;
        collision = kHitContact;
        break;
    case 530:
    case 531:
        skill_index = 9;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 540:
    case 541:
        action_data[0] = 0;
        collision_limit = 4;
        skill_index = 2;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        if (skill_levels[2] >= 1) {
            strike_immunity = 2;
        }
        break;
    case 542:
    case 547:
        collision = kNoContact;
        unknown_7f4[0] = 0;
        skill_index = 2;
        collision_limit = 1;
        break;
    case 545:
    case 546:
        skill_index = 6;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 550:
    case 551:
        skill_index = 10;
        collision_limit = 0;
        collision = kNoContact;
        Stop();
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        skill_index = 7;
        collision = kNoContact;
        Stop();
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 567:
        skill_index = 7;
        collision = kNoContact;
        ResetShotCounters(*this);
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 570:
    case 571:
        skill_index = 11;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spell cards
    case 600:
        action_values[0] = 240;
        // Fall through.
    case 601:
    case 604:
        collision = kHitContact;
        Stop();
        break;
    case 602:
    case 605:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        collision_limit = 20;
        Stop();
        break;
    case 603:
        action_values[0] = 320;
        collision = kHitContact;
        Stop();
        break;
    case 606:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 607:
    case 710:
    case 711:
        collision = kHitContact;
        Stop();
        action_values[0] = 0;
        action_values[2] = 0;
        break;
    case 608:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 609:
        SingleHit(*this);
        Stop();
        break;
    case 610:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 612:
    case 615:
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 1;
        break;
    case 613:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;

    // Story actions
    case 707:
        Stop();
        break;
    case 708:
        speed.x = 0;
        // Fall through.
    case 709:
        action_data[0] = 0;
        break;
    case 720:
    case 721:
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        action_data[0] = 0;
        break;
    case 730:
    case 731:
    case 740:
        collision = kNoContact;
        collision_limit = 0;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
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
