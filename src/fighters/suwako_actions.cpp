#include "fighters/suwako.h"
#include "fighters/action_start.h"

namespace {

__forceinline void StartMultiHit(Suwako& fighter) {
    fighter.skill_index = 10;
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 0;
    fighter.collision_limit = 3;
    if (fighter.skill_levels[10] >= 2) {
        fighter.collision_limit = 4;
    }
    if (fighter.skill_levels[10] >= 3) {
        fighter.collision_limit = 5;
    }
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    fighter.unknown_7f4[0] = 1;
}

__forceinline void StartProjectile(Suwako& fighter) {
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    fighter.unknown_7f4[0] = 1;
    action_start::ResetShotCounters(fighter);
}

} // namespace

void Suwako::InitializeAction() {
    using namespace action_start;
    switch (action) {
    // The two walk IDs are dispatched separately even though both stop horizontal motion.
    case kWalkForward:
        speed.x = 0;
        break;
    case kWalkBack:
        speed.x = 0;
        break;
    case 206:
    case 207:
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case kFlight:
        // Keep the current speed.
        break;
    case kAlternateFlight:
        Flight(*this, 11.5f, 95);
        break;
    case 218:
    case 219:
        Stop();
        break;

    // Normal attacks
    case 300:
    case 301:
    case 330:
        GroundAttack(*this, 1);
        unknown_7f4[0] = 1;
        break;
    case 302:
        CancelSlide(*this);
        break;
    case 303:
        GroundAttack(*this, 1);
        break;
    case 304:
        preserve_speed = false;
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        action_data[0] = 0;
        break;
    case 305:
        collision_limit = 4;
        collision = kNoContact;
        speed.x = 9;
        break;
    case 306:
        collision_limit = 4;
        collision = kNoContact;
        break;
    case 307:
        Slow(*this, 0.2f);
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        collision_limit = 4;
        gravity.y = 0;
        break;
    case 308:
        PlayCharacterSound(0);
        collision_limit = 1;
        collision = kNoContact;
        Stop();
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
    case 321:
        GroundAttack(*this, 4);
        break;
    case 322:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 331:
    case 332:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;

    // Ranged attacks
    case 400:
    case 402:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        action_data[0] = 0;
        break;
    case 401:
    case 403:
    case 410:
    case 411:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 404:
        gravity.y = 0;
        collision = kNoContact;
        action_data[0] = 0;
        Slow(*this, 0.3f);
        unknown_7f4[0] = 1;
        return;
    case 405:
    case 406:
    case 415:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 408:
    case 418:
        collision = kNoContact;
        preserve_speed = false;
        speed.x = 9;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 412:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        unknown_891 = false;
        unknown_7f4[0] = 1;
        break;
    case 414:
        gravity.y = 0;
        collision = kNoContact;
        action_data[0] = 0;
        Slow(*this, 0.1f);
        unknown_891 = false;
        unknown_7f4[0] = 1;
        break;
    case 416:
        gravity.y = 0;
        collision = kNoContact;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.1f);
        break;

    // Skills
    case 500:
    case 501:
        unknown_7f4[0] = 0;
        skill_index = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 502:
    case 503:
        unknown_7f4[0] = 1;
        skill_index = 0;
        action_data[0] = 0;
        collision = kHitContact;
        speed.x *= 0.5f;
        speed.y *= 0.2f;
        gravity.y = 0;
        break;
    case 505:
    case 506:
        unknown_7f4[0] = 0;
        skill_index = 4;
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        collision = kHitContact;
        break;
    case 510:
    case 511:
    case 512:
    case 513:
        action_values[0] = 0;
        skill_index = 8;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 520:
    case 522:
        unknown_7f4[0] = 0;
        skill_index = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 4;
        break;
    case 521:
        unknown_7f4[0] = 0;
        skill_index = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 99;
        break;
    case 525:
    case 526:
        unknown_7f4[0] = 0;
        skill_index = 5;
        Stop();
        collision_limit = 10;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        if (skill_levels[5] >= 3) {
            strike_immunity = 2;
        }
        break;
    case 527:
    case 528:
        gravity.y = 0;
        unknown_7f4[0] = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        skill_index = 5;
        collision_limit = 10;
        speed.y *= 0.2f;
        break;
    case 530:
    case 531:
        unknown_7f4[0] = 0;
        skill_index = 9;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 532:
    case 533:
        gravity.y = 0;
        unknown_7f4[0] = 0;
        skill_index = 9;
        speed.y *= 0.2f;
        speed.x *= 0.2f;
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 542:
    case 543:
        skill_index = 2;
        collision = kNoContact;
        collision_limit = 1;
        unknown_7f4[0] = 1;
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
        action_values[0] = 0;
        collision = kNoContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    // The two pairs have identical limits but separate dispatch entries.
    case 550:
    case 551:
        StartMultiHit(*this);
        break;
    case 552:
    case 553:
        StartMultiHit(*this);
        break;
    case 560:
    case 561:
    case 562:
    case 563:
        skill_index = 3;
        StartProjectile(*this);
        break;
    case 565:
    case 566:
    case 567:
    case 568:
        skill_index = 7;
        StartProjectile(*this);
        break;
    case 570:
    case 571:
        skill_index = 11;
        StartProjectile(*this);
        break;

    // Spell cards
    case 600:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 601:
        collision = kNoContact;
        action_data[0] = 0;
        Stop();
        break;
    case 602:
    case 652:
        action_values[0] = 300;
        action_data[0] = 0;
        action_values[1] = -350;
        action_data[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 603:
    case 653:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 604:
    case 654:
        action_data[0] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 605:
    case 655:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 606:
    case 656:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    // Apply the same slowdown as in actions 405, 406 and 415.
    case 651:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 657:
        action_data[0] = 0;
        Slow(*this, 0.2f);
        action_values[0] = speed.x;
        action_values[1] = speed.y;
        gravity.y = 0;
        break;
    case 608:
        action_data[0] = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 609:
    case 659:
        collision = kHitContact;
        action_data[0] = 0;
        action_data[1] = 0;
        accumulated_damage = 0;
        Stop();
        break;
    case 610:
    case 611:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 612:
        collision = kHitContact;
        Stop();
        action_values[0] = 0;
        break;
    case 613:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 615:
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        ResetCounters(*this);
        break;
    case 619:
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        break;

    // Story actions
    case 707:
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
    case 730:
    case 731:
    case 740:
    case 741:
    case 742:
        collision = kNoContact;
        Stop();
        break;
    case 771:
        action_values[0] = 0;
        action_data[0] = 0;
        Stop();
        break;
    case 772:
        action_values[0] = 0;
        action_data[0] = 0;
        Stop();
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
