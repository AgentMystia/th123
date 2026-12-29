#include "fighters/alice.h"
#include "fighters/action_start.h"

void Alice::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 6;
        break;
    case kWalkBack:
        speed.x = -6;
        break;
    case kFirstWakeup:
        Stop();
        speed.x = 15;
        break;
    case 198:
        Stop();
        speed.x = -15;
        break;
    case kFlight:
    case kAlternateFlight:
        Flight(*this, 12, 95);
        break;

    // Normal attacks
    case 300:
    case 303:
    case 321:
    case 330:
        GroundAttack(*this, 1);
        break;
    case 302:
        unknown_7f4[0] = 1;
        // Fall through.
    case 301:
        if (!preserve_speed) {
            Stop();
        }
        collision = kNoContact;
        break;
    case 304:
        preserve_speed = false;
        collision_limit = 0;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        break;
    case 305:
        speed.y = 0;
        speed.x = 15;
        gravity.y = 0;
        // Fall through.
    case 320:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
        collision = kNoContact;
        Slow(*this, 0.25f);
        break;
    case 308:
        collision = kNoContact;
        action_data[0] = 0;
        action_data[1] = 0;
        collision_limit = 4;
        break;
    case 309:
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        action_data[1] = 0;
        collision_limit = 4;
        gravity.y = 0;
        break;
    case 310:
        speed.x = 0;
        action_data[0] = 0;
        speed.y = 0;
        collision = kNoContact;
        collision_limit = 99;
        gravity.y = 0.5f;
        break;
    case 322:
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;

    // Shots
    case 400:
    case 401:
    case 410:
    case 411:
    case 412:
    case 419:
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 1;
        break;
    case 402:
        StopAttack(*this, kNoContact);
        break;
    case 404:
    case 405:
    case 406:
        collision = kNoContact;
        Slow(*this, 0.2f);
        ResetCounters(*this);
        unknown_7f4[0] = 1;
        gravity.y = 0.6f;
        break;
    case 408:
        collision = kNoContact;
        preserve_speed = false;
        if (speed.x < 7.5) {
            speed.x = 7.5f;
        }
        break;
    case 409:
        preserve_speed = false;
        gravity.y = 0.35f;
        SingleHit(*this);
        break;
    case 414:
    case 415:
    case 416:
        collision = kNoContact;
        Slow(*this, 0.2f);
        gravity.y = 0.5f;
        ResetCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 418:
        collision = kNoContact;
        preserve_speed = false;
        if (speed.x < 10.0f) {
            speed.x = 10.0f;
        }
        break;

    // Skills
    // The first skill has a separate entry even though the same reset
    // also starts the other variant and the next pair of skills.
    case 500:
        StopAttack(*this, kHitContact);
        break;
    case 501:
    case 505:
    case 506:
    case 540:
    case 541:
        StopAttack(*this, kHitContact);
        break;
    case 507:
    case 508:
        gravity.y = 0;
        Slow(*this, 0.25f);
        collision = kHitContact;
        ResetCounters(*this);
        break;
    case 510:
    case 511:
    case 550:
    case 551:
    case 560:
    case 570:
        collision = kNoContact;
        Stop();
        break;
    case 512:
    case 513:
        collision = kNoContact;
        Slow(*this, 0.1f);
        gravity.y = 0.025f;
        break;
    case 520:
    case 521:
    case 522:
    case 523:
    case 525:
    case 526:
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 1;
        break;
    case 530:
    case 531:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 542:
    case 543:
        gravity.y = 0;
        Slow(*this, 0.2f);
        collision = kHitContact;
        ResetCounters(*this);
        break;
    case 545:
    case 546:
    case 568:
    case 610:
        StopAttack(*this, kNoContact);
        break;
    case 547:
    case 548:
    case 660:
        collision = kNoContact;
        Slow(*this, 0.25f);
        gravity.y = 0.5f;
        ResetCounters(*this);
        break;
    case 565:
    case 566:
        StopAttack(*this, kNoContact);
        unknown_8bc = true;
        break;
    case 567:
    case 569:
        collision = kNoContact;
        Slow(*this, 0.1f);
        ResetCounters(*this);
        unknown_8bc = false;
        gravity.y = 0;
        break;

    // Spells
    case 600:
    case 601:
    case 603:
    case 604:
    case 607:
    case 608:
    case 609:
    case 657:
    case 659:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 602:
    case 605:
    case 606:
    case 652:
        StopAttack(*this, kHitContact);
        unknown_8bc = true;
        break;
    case 611:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        break;

    // Story actions
    case 710:
        Stop();
        action_data[0] = 0;
        break;
    case 711:
        Stop();
        action_data[0] = 1;
        break;
    case 720:
    case 721:
    case 730:
        Stop();
        break;
    case 740:
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        break;
    case kStoryEntrance:
        StoryLeap(*this);
        break;
    case kStoryAppearance:
        StoryLeap(*this);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
