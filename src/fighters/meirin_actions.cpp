#include "fighters/meirin.h"
#include "fighters/action_start.h"

void Meirin::InitializeAction() {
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
    // Keep the two chains separate. Grouping all adjacent actions changes
    // the switch tree that VC8 emits for the entire fighter.
    case 300:
    case 303:
    case 321:
    case 323:
    case 330:
        GroundAttack(*this, 1);
        break;
    case 301:
    case 322:
    case 324:
        GroundAttack(*this, 1);
        break;
    case 302:
        CancelSlide(*this);
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.x = 15;
        preserve_speed = false;
        collision = kNoContact;
        speed.y = 0;
        collision_limit = 1;
        gravity.y = 0;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
    case 308:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Stop();
        break;
    case 310:
        gravity.y = 0.5f;
        SingleHit(*this);
        break;
    case 320:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;

    // Shots
    case 400:
    case 401:
    case 410:
    case 411:
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 402:
        collision = kHitContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 404:
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 405:
    case 406:
        collision = kHitContact;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        gravity.y = 0;
        break;
    case 408:
        speed.x = 15;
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
        collision = kHitContact;
        Stop();
        break;
    case 414:
    case 416:
        gravity.y = 0;
        collision = kHitContact;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 415:
        collision = kHitContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 418:
        speed.x = 15;
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
    case 501:
        skill_index = 0;
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        if (skill_levels[0] >= 3) {
            SetSequence(3);
        }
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
        action_values[0] = 0;
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        break;
    case 510:
    case 511:
    case 512:
    case 513:
        skill_index = 8;
        collision = kNoContact;
        collision_limit = 0;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 525:
    case 526:
        skill_index = 5;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 530:
    case 531:
        skill_index = 9;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 550:
    case 551:
        skill_index = 10;
        action_values[0] = 25;
        collision = kNoContact;
        Stop();
        collision_limit = 1;
        break;
    case 560:
    case 561:
        action_data[0] = 0;
        skill_index = 3;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        skill_index = 7;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 567:
    case 568:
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
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 572:
    case 573:
        action_values[0] = 0;
        skill_index = 11;
        collision = kNoContact;
        action_data[0] = 0;
        action_data[1] = 0;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spells
    case 600:
        collision = kNoContact;
        action_data[0] = 0;
        collision_limit = 1;
        Stop();
        break;
    case 601:
        action_values[0] = 0;
        collision = kNoContact;
        action_values[1] = 0;
        action_data[0] = 0;
        action_values[2] = 0;
        collision_limit = 1;
        Stop();
        break;
    case 602:
    case 603:
    case 608:
    case 611:
        collision = kNoContact;
        Stop();
        break;
    case 604:
    case 605:
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 606:
        action_data[0] = 0;
        action_values[0] = 0;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 607:
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[0] = 0;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 609:
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        action_values[1] = 0;
        break;

    // Story actions
    case 710:
    case 711:
    case 720:
    case 721:
        collision = kNoContact;
        Stop();
        collision_limit = 0;
        break;
    case 712:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[4] = 0;
        break;
    case kStoryEntrance:
        action_data[0] = 0;
        PlayCharacterSound(5);
        break;
    case kStoryAppearance:
        PlayCharacterSound(5);
        Stop();
        speed.x = 15;
        action_data[0] = 0;
        speed.y = 0;
        gravity.y = 0.5f;
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
