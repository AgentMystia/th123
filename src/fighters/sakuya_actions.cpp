#include "fighters/sakuya.h"
#include "fighters/action_start.h"

namespace {

__forceinline void StartFirstSkill(Sakuya& fighter, char hits, bool in_air) {
    fighter.skill_index = 0;
    if (in_air) {
        action_start::Slow(fighter, 0.25f);
    } else {
        fighter.Stop();
    }
    fighter.collision_limit = hits;
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.action_data[0] = 0;
}

__forceinline void StartSecondSkill(Sakuya& fighter, char index) {
    fighter.skill_index = index;
    fighter.Stop();
    fighter.action_values[0] = 0;
    fighter.preserve_speed = false;
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 0;
    fighter.collision = AttackObject::kHitContact;
    fighter.unknown_7f4[0] = 1;
}

} // namespace

void Sakuya::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 6;
        break;
    case kWalkBack:
        speed.x = -6;
        break;
    case kAlternateFlight:
        Reset();
        // Fall through.
    case kFlight:
        FlightMotion(*this, 10.5f, 75);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 321:
    case 322:
    case 330:
        unknown_89c = true;
        GroundAttack(*this, 1);
        break;
    case 302:
        unknown_89c = true;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 304:
        unknown_89c = true;
        preserve_speed = false;
        collision_limit = 2;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 305:
        unknown_89c = true;
        speed.y = 0;
        if (speed.x < 12.5f) {
            speed.x = 12.5f;
        }
        gravity.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 306:
        action_data[0] = 0;
        collision = kNoContact;
        unknown_89c = true;
        collision_limit = 1;
        break;
    case 307:
    case 309:
        unknown_89c = true;
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 308:
        Slow(*this, 0.2f);
        unknown_89c = true;
        gravity.y = 0;
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 310:
        speed.x = 0;
        action_data[0] = 0;
        speed.y = 0;
        collision = kNoContact;
        unknown_89c = true;
        gravity.y = 0.5f;
        collision_limit = 99;
        break;
    case 320:
        unknown_89c = true;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 402:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 404:
    case 405:
    case 406:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        action_data[2] = 0;
        break;
    case 408:
        speed.x = 12.5f;
        action_data[0] = 0;
        speed.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        unknown_89c = true;
        collision_limit = 3;
        break;
    case 409:
        gravity.y = 0.35f;
        action_data[0] = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 410:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_values[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 411:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 412:
        collision = kNoContact;
        Stop();
        ResetCounters(*this);
        break;
    case 414:
        action_values[0] = 0;
        collision = kNoContact;
        gravity.y = 0;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        action_data[1] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 415:
    case 416:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 418:
        unknown_89c = true;
        if (speed.x < 12.5f) {
            speed.x = 12.5f;
        }
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
        StartFirstSkill(*this, 4, false);
        break;
    case 501:
        StartFirstSkill(*this, 5, false);
        break;
    case 502:
        StartFirstSkill(*this, 4, true);
        break;
    case 503:
        StartFirstSkill(*this, 5, true);
        break;
    case 504:
        skill_index = 0;
        Stop();
        speed.x = 10;
        preserve_speed = false;
        speed.y = 10;
        action_data[0] = 0;
        gravity.y = 0.55f;
        collision_limit = 1;
        collision = kHitContact;
        break;
    case 505:
    case 506:
        skill_index = 4;
        Stop();
        collision = kHitContact;
        collision_limit = 0;
        preserve_speed = false;
        break;
    case 510:
    case 511:
        skill_index = 8;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 520:
    case 521:
        StartSecondSkill(*this, 1);
        break;
    case 525:
    case 526:
        StartSecondSkill(*this, 5);
        break;
    case 530:
    case 531:
        skill_index = 9;
        Stop();
        collision = kHitContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 540:
    case 541:
        skill_index = 2;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 542:
    case 543:
        skill_index = 2;
        gravity.y = 0;
        collision = kNoContact;
        ResetCounters(*this);
        unknown_7f4[0] = 0;
        Slow(*this, 0.2f);
        break;
    case 545:
    case 546:
        skill_index = 6;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 547:
    case 548:
        skill_index = 6;
        gravity.y = 0;
        Slow(*this, 0.2f);
        collision = kNoContact;
        ResetCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 550:
    case 551:
        skill_index = 10;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 552:
    case 553:
        skill_index = 10;
        gravity.y = 0;
        collision = kNoContact;
        ResetCounters(*this);
        unknown_7f4[0] = 0;
        Slow(*this, 0.2f);
        break;
    case 560:
    case 561:
    case 562:
    case 563:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
    case 567:
    case 568:
        skill_index = 7;
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 570:
    case 571:
    case 572:
    case 573:
        action_data[0] = 0;
        skill_index = 11;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 599:
        collision = kHitContact;
        Stop();
        ResetCounters(*this);
        break;

    // Spell cards
    case 600:
        collision = kHitContact;
        Stop();
        break;
    case 601:
    case 602:
    case 605:
    case 607:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 603:
    case 653:
        action_data[0] = 0;
        action_values[0] = 90;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 604:
    case 608:
    case 609:
    case 610:
    case 720:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 606:
    case 656:
    case 710:
    case 711:
        Stop();
        preserve_speed = false;
        break;
    case 611:
        action_values[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 612:
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 613:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 615:
        collision = kHitContact;
        Stop();
        ResetCounters(*this);
        unknown_7f4[0] = 1;
        break;

    // Story actions
    case 707:
        Stop();
        break;
    case 708:
        speed.x = 0;
        action_data[0] = 0;
        break;
    case 721:
        action_values[1] = 0;
        action_data[0] = 0;
        Stop();
        preserve_speed = false;
        break;
    case 722:
    case 730:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        break;
    case 740:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        action_values[0] = 0;
        break;
    case kStoryEntrance:
        Stop();
        speed.x = 12;
        action_data[0] = 0;
        speed.y = 0;
        gravity.y = 0.5f;
        break;
    case kStoryAppearance:
        Stop();
        action_data[0] = 0;
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
