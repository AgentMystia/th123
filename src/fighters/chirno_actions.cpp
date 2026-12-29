#include "fighters/chirno.h"
#include "fighters/action_start.h"

namespace {

__forceinline void BeginIceShot(Chirno& fighter, bool in_air) {
    fighter.action_data[0] = 3;
    if (fighter.skill_levels[0] >= 1) {
        fighter.action_data[0] = 4;
    }
    if (fighter.skill_levels[0] >= 3) {
        fighter.action_data[0] = 5;
    }
    if (in_air) {
        fighter.gravity.y = 0.05f;
    }
    fighter.action_data[1] = 0;
    fighter.action_data[2] = 0;
    fighter.action_data[3] = 0;
    fighter.skill_index = 0;
    if (in_air) {
        action_start::Slow(fighter, 0.15f);
    } else {
        fighter.Stop();
    }
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.unknown_7f4[0] = 1;
}

} // namespace

void Chirno::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 6;
        break;
    case kWalkBack:
        speed.x = -5;
        break;
    case kLand:
        Stop();
        break;
    case kFlight:
    case kAlternateFlight:
        Flight(*this, 12, 95);
        break;

    // Normal attacks
    case 300:
    case 303:
    case 322:
    case 330:
        GroundAttack(*this, 1);
        break;
    case 301:
    case 321:
        GroundAttack(*this, 3);
        break;
    case 302:
        if (!preserve_speed) {
            Stop();
        }
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.y = 0;
        speed.x = 12.5f;
        gravity.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        gravity.y = 0;
        Slow(*this, 0.2f);
        break;
    case 308:
        collision_limit = 4;
        action_data[0] = 0;
        collision = kNoContact;
        speed.x *= 0.5f;
        speed.y *= 0.2f;
        unknown_7f4[0] = 1;
        gravity.y = 0.2f;
        break;
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        gravity.y = 0.2f;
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

    // Ranged attacks
    case 400:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 401:
    case 411:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 402:
        collision = kNoContact;
        Stop();
        break;
    case 404:
    case 405:
        gravity.y = 0.05f;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 406:
    case 415:
        collision = kNoContact;
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        gravity.y = 0;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.x = 12;
        preserve_speed = false;
        speed.y = 0;
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 6;
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 410:
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 1;
        break;
    case 412:
        unknown_7f4[0] = 1;
        StopAttack(*this, kNoContact);
        break;
    case 414:
        collision = kNoContact;
        gravity.y = 0;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 416:
        collision = kNoContact;
        gravity.y = 0.05f;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 418:
        speed.x = 15;
        GroundAttack(*this, 1);
        break;
    case 420:
    case 421:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        break;
    case 422:
        collision = kNoContact;
        ResetShotCounters(*this);
        gravity.y = 0;
        Slow(*this, 0.2f);
        break;
    case 430:
    case 431:
        StopAttack(*this, kNoContact);
        break;
    case 432:
        collision = kNoContact;
        ResetCounters(*this);
        gravity.y = 0;
        Slow(*this, 0.2f);
        break;

    // Skills
    case 500:
    case 501:
        BeginIceShot(*this, false);
        break;
    case 502:
    case 503:
        BeginIceShot(*this, true);
        break;
    case 505:
    case 506:
        skill_index = 4;
        action_data[0] = 3;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 510:
    case 512:
        skill_index = 8;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        action_data[0] = 0;
        preserve_speed = false;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 525:
    case 526:
    case 527:
    case 528:
        skill_index = 5;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 530:
    case 531:
    case 532:
    case 533:
        skill_index = 9;
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 542:
        collision = kNoContact;
        unknown_7f4[0] = 0;
        skill_index = 2;
        collision_limit = 1;
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 547:
    case 548:
        skill_index = 6;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.1f);
        gravity.y = 0;
        break;
    case 550:
    case 551:
        skill_index = 10;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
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
        Slow(*this, 0.1f);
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
        unknown_7f4[0] = 1;
        gravity.y = 0;
        Slow(*this, 0.2f);
        break;
    case 570:
    case 571:
    case 572:
    case 573:
        skill_index = 11;
        action_data[0] = 0;
        collision = kNoContact;
        Stop();
        collision_limit = 1;
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spell cards
    case 600:
    case 650:
        action_data[0] = 3;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 601:
    case 602:
    case 652:
        collision = kNoContact;
        Stop();
        preserve_speed = false;
        break;
    case 603:
    case 653:
        collision = kNoContact;
        Stop();
        preserve_speed = false;
        collision_limit = 99;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 604:
    case 654:
        action_data[0] = 0;
        preserve_speed = false;
        collision = kNoContact;
        Stop();
        break;
    case 605:
    case 606:
    case 655:
        preserve_speed = false;
        collision = kNoContact;
        Stop();
        break;
    case 607:
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        action_data[0] = 0;
        collision_limit = 4;
        break;
    case 608:
    case 610:
    case 613:
    case 658:
    case 660:
    case 663:
        collision = kNoContact;
        Stop();
        break;

    // Story actions
    case 707:
    case 720:
    case 722:
        Stop();
        break;
    case 708:
        Stop();
        action_data[0] = 0;
        break;
    case 710:
    case 712:
        Stop();
        TurnKeepingSpeed();
        break;
    case 711:
        Slow(*this, 0.25f);
        TurnKeepingSpeed();
        break;
    case 721:
    case 725:
        // Preserve the counters for these two story actions.
        break;
    case 730:
    case 732:
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        break;
    case 731:
    case 733:
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[0] = 0;
        Stop();
        break;
    case 780:
        action_values[0] = 0;
        action_data[0] = 30;
        break;
    case kStoryEntrance:
        action_data[0] = 0;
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
