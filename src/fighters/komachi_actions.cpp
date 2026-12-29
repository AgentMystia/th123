#include "fighters/komachi.h"
#include "fighters/action_start.h"

void Komachi::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 6;
        break;
    case kWalkBack:
        speed.x = -5;
        break;
    case kFlight:
    case kAlternateFlight:
        Flight(*this, 12, 95);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 321:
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
        SingleHit(*this);
        break;
    case 307:
    case 308:
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 310:
        gravity.y = 0.5f;
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 320:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;

    // Shots
    case 400:
    case 401:
    case 402:
        collision = kHitContact;
        Stop();
        action_values[0] = 0;
        action_values[1] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[2] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 405:
    case 406:
        action_values[0] = 0;
        action_data[0] = 0;
        action_values[1] = 0;
        action_data[1] = 0;
        action_values[2] = 0;
        action_data[2] = 0;
        gravity.y = 0;
        collision = kHitContact;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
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
    case 410:
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 1;
        break;
    case 411:
        collision = kHitContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 412:
        unknown_7f4[0] = 1;
        collision = kNoContact;
        Stop();
        ResetCounters(*this);
        break;
    case 414:
        gravity.y = 0;
        ResetCounters(*this);
        Slow(*this, 0.2f);
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 415:
    case 416:
        gravity.y = 0;
        ResetShotCounters(*this);
        collision = kHitContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 418:
        speed.x = 17.5f;
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
    case 501:
        skill_index = 0;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        break;
    case 505:
    case 506:
        skill_index = 4;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 507:
    case 508:
        collision_limit = 0;
        preserve_speed = false;
        skill_index = 4;
        collision = kHitContact;
        Slow(*this, 0.1f);
        unknown_7f4[0] = 1;
        gravity.y = 0;
        break;
    case 510:
    case 511:
        skill_index = 8;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        collision = kHitContact;
        preserve_speed = false;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 525:
        skill_index = 5;
        Stop();
        collision_limit = 8;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 526:
        skill_index = 5;
        Stop();
        collision_limit = 12;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 530:
    case 531:
        skill_index = 9;
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 540:
    case 541:
    case 542:
    case 543:
        skill_index = 2;
        action_data[4] = 0;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 550:
        collision_limit = 1;
        action_values[0] = 0;
        skill_index = 10;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 551:
        collision_limit = 1;
        action_values[0] = 1;
        skill_index = 10;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        skill_index = 7;
        collision = kHitContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        unknown_7f4[0] = 1;
        break;
    case 570:
    case 571:
        skill_index = 11;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 599:
        collision = kHitContact;
        Stop();
        ResetCounters(*this);
        break;

    // Spells
    case 600:
        SingleHit(*this);
        Stop();
        break;
    case 601:
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 602:
    case 605:
    case 606:
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 603:
        action_data[0] = 0;
        collision_limit = 0;
        collision = kHitContact;
        Stop();
        break;
    case 604:
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        break;
    case 607:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 611:
        collision_limit = 1;
        collision = kNoContact;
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
    case 710:
    case 720:
    case 730:
        Stop();
        action_data[0] = 0;
        break;
    case 711:
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        break;
    case 732:
        Stop();
        action_data[0] = 0;
        action_data[4] = 0;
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
