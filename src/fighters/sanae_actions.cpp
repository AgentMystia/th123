#include "fighters/sanae.h"
#include "fighters/action_start.h"

void Sanae::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 6;
        break;
    case kWalkBack:
        speed.x = -5;
        break;
    case kFlight:
        // Ordinary flight preserves both components of the incoming velocity.
        Reset();
        gravity.y = 0.6f;
        center.x = 0;
        center.y = 95;
        action_values[0] = 3;
        action_data[3] = 0;
        action_values[4] = 0;
        break;
    case kAlternateFlight:
        Reset();
        speed.x = 0;
        speed.y = 0;
        gravity.y = 0.6f;
        center.x = 0;
        center.y = 95;
        action_values[0] = 12;
        action_data[3] = 0;
        action_values[4] = 0;
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 321:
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
        speed.x = 10;
        gravity.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 308:
        collision_limit = 1;
        collision = kNoContact;
        speed.x *= 0.5f;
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
    case 322:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Shots
    case 400:
    case 401:
    case 402:
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        assist_active[0] = false;
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
        gravity.y = 0;
        assist_active[0] = false;
        action_values[0] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.x = 10;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 3;
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        SingleHit(*this);
        break;
    case 410:
    case 411:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 412:
        collision = kNoContact;
        Stop();
        assist_active[1] = false;
        unknown_7f4[0] = 0;
        action_data[0] = 0;
        break;
    case 413:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        break;
    case 414:
        gravity.y = 0.05f;
        collision = kNoContact;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 415:
        gravity.y = 0.05f;
        collision = kNoContact;
        Slow(*this, 0.2f);
        break;
    case 416:
        gravity.y = 0.05f;
        collision = kNoContact;
        assist_active[1] = false;
        Slow(*this, 0.1f);
        unknown_7f4[0] = 0;
        break;
    case 417:
        gravity.y = 0.05f;
        collision = kNoContact;
        Slow(*this, 0.1f);
        break;
    case 418:
        speed.x = 8;
        collision_limit = 2;
        collision = kNoContact;
        break;

    // Skills
    case 500:
    case 501:
        skill_index = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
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
        collision_limit = 1;
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        break;
    case 510:
    case 511:
        skill_index = 8;
        action_data[0] = 0;
        Stop();
        preserve_speed = false;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 512:
    case 513:
        skill_index = 8;
        gravity.y = 0;
        Slow(*this, 0.25f);
        action_data[0] = 0;
        preserve_speed = false;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 525:
    case 526:
        skill_index = 5;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 527:
    case 528:
        gravity.y = 0;
        collision = kNoContact;
        preserve_speed = false;
        Slow(*this, 0.1f);
        skill_index = 5;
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
        collision_limit = 1;
        Stop();
        break;
    case 542:
    case 543:
        skill_index = 2;
        collision_limit = 1;
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.1f);
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 547:
    case 548:
        gravity.y = 0;
        collision = kNoContact;
        unknown_7f4[0] = 0;
        Slow(*this, 0.2f);
        skill_index = 6;
        break;
    case 550:
    case 551:
    case 552:
    case 553:
        skill_index = 10;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 562:
    case 563:
        skill_index = 3;
        gravity.y = 0;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 565:
    case 566:
        skill_index = 7;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 570:
    case 571:
        skill_index = 11;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 572:
    case 573:
        gravity.y = 0;
        skill_index = 11;
        action_data[3] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spells
    case 600:
        action_values[0] = 0;
        collision = kHitContact;
        preserve_speed = false;
        action_values[1] = 50;
        Stop();
        break;
    case 601:
    case 651:
        action_values[0] = 0;
        Stop();
        preserve_speed = false;
        break;
    case 602:
        action_values[0] = 200;
        Stop();
        preserve_speed = false;
        break;
    case 603:
    case 604:
    case 606:
    case 607:
        Stop();
        preserve_speed = false;
        break;
    case 605:
        Stop();
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        break;
    case 608:
    case 611:
    case 658:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 610:
        action_values[0] = 0;
        action_values[1] = 0;
        action_data[0] = 0;
        collision = kNoContact;
        Stop();
        accumulated_damage = 0;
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
    case 619:
    case 730:
    case 732:
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        break;

    // Story actions
    case 707:
    case 722:
        Stop();
        break;
    case 708:
        Stop();
        action_data[0] = 0;
        break;
    case 710:
    case 711:
    case 720:
    case 721:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 731:
    case 733:
        action_data[0] = 0;
        action_values[0] = 0;
        action_data[1] = 0;
        Stop();
        break;
    case kStoryEntrance:
        action_data[0] = 0;
        PlayCharacterSound(5);
        break;
    case kStoryAppearance:
        action_data[0] = 0;
        PlayCharacterSound(5);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
