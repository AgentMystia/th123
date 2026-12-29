#include "fighters/marisa.h"
#include "fighters/action_start.h"

namespace {

__forceinline void GroundShot(Marisa& fighter) {
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    action_start::ResetShotCounters(fighter);
    fighter.unknown_7f4[0] = 1;
}

__forceinline void AirShot(Marisa& fighter) {
    fighter.gravity.y = 0;
    fighter.collision = AttackObject::kNoContact;
    action_start::Slow(fighter, 0.2f);
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 0;
    fighter.unknown_7f4[0] = 1;
    fighter.action_data[3] = 0;
}

__forceinline void StartStrike(Marisa& fighter, char hits) {
    fighter.Stop();
    fighter.collision_limit = hits;
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.action_data[0] = 0;
}

} // namespace

void Marisa::InitializeAction() {
    using namespace action_start;
    // Each object spawn copies its own three parameters into the object pool.
    float shot_parameters[3];
    float spell_parameters[3];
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
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 320:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 402:
    case 411:
        GroundShot(*this);
        break;
    case 404:
    case 406:
    case 415:
        AirShot(*this);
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
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 1;
        break;
    case 412:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Stop();
        action_values[0] = 0;
        ResetCounters(*this);
        break;
    case 414:
        gravity.y = 0;
        collision = kNoContact;
        ResetShotCounters(*this);
        Slow(*this, 0.2f);
        action_data[4] = 0;
        unknown_7f4[0] = 1;
        break;
    case 416:
        collision = kNoContact;
        action_data[4] = 0;
        collision_limit = 1;
        break;
    case 418:
        speed.x = 17.5f;
        GroundAttack(*this, 1);
        break;
    case 420:
    case 421:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_890[2] = 0;
        unknown_890[0] = 0;
        break;
    case 422:
        gravity.y = 0;
        collision = kNoContact;
        ResetShotCounters(*this);
        Slow(*this, 0.2f);
        unknown_890[2] = 0;
        unknown_890[0] = 0;
        break;
    case 430:
    case 431:
        collision = kNoContact;
        Stop();
        ResetCounters(*this);
        unknown_890[2] = 0;
        unknown_890[0] = 0;
        break;
    case 432:
        gravity.y = 0;
        collision = kNoContact;
        ResetCounters(*this);
        unknown_890[2] = 0;
        Slow(*this, 0.2f);
        unknown_890[0] = 0;
        break;

    // Skills
    case 500:
        skill_index = 0;
        Stop();
        gravity.y = 0.55f;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        break;
    case 504:
        skill_index = 0;
        Stop();
        speed.x = 10;
        speed.y = 10;
        gravity.y = 0.55f;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        collision = skill_levels[0] >= 1 ? kHitContact : kNoContact;
        break;
    case 505:
    case 506:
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
        skill_index = 8;
        Stop();
        action_values[0] = 0;
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 520:
        skill_index = 1;
        StartStrike(*this, 99);
        if (skill_levels[1] >= 1) {
            strike_immunity = 2;
        }
        break;
    case 521:
        skill_index = 1;
        StartStrike(*this, 99);
        break;
    case 525:
    case 526:
        skill_index = 5;
        StartStrike(*this, 0);
        break;
    case 530:
    case 531:
        skill_index = 9;
        StartStrike(*this, 0);
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        action_data[1] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        unknown_7f4[0] = 1;
        break;
    case 542:
    case 543:
        skill_index = 2;
        Slow(*this, 0.1f);
        collision = kNoContact;
        gravity.y = 0.025f;
        action_values[0] = 0;
        action_data[1] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        unknown_7f4[0] = 1;
        shot_parameters[0] = 0;
        shot_parameters[1] = 0;
        shot_parameters[2] = 11;
        Spawn(820, position.x, position.y, direction, -1, shot_parameters, 3);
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
        collision = kNoContact;
        ResetCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 550:
    case 551:
        skill_index = 10;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 552:
    case 553:
        skill_index = 10;
        collision = kNoContact;
        ResetCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 562:
    case 563:
        action_values[0] = 0;
        collision = kNoContact;
        gravity.y = 0;
        ResetShotCounters(*this);
        skill_index = 3;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 565:
    case 566:
        skill_index = 7;
        GroundShot(*this);
        break;
    case 567:
    case 568:
        skill_index = 7;
        AirShot(*this);
        break;
    case 570:
    case 571:
        skill_index = 11;
        GroundShot(*this);
        break;
    case 572:
    case 573:
        skill_index = 11;
        AirShot(*this);
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spell cards
    case 600:
    case 601:
    case 602:
    case 610:
    case 611:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 603:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        if (!IsLanding()) {
            spell_parameters[0] = 0;
            spell_parameters[1] = 0;
            spell_parameters[2] = 10;
            Spawn(853, position.x, position.y, direction, -1, spell_parameters, 3);
        }
        break;
    case 604:
        action_values[0] = 0;
        action_values[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 605:
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 6;
        Stop();
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 606:
        StartStrike(*this, 99);
        break;
    case 607:
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 608:
    case 658:
        action_data[0] = 0;
        action_values[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 609:
        Stop();
        preserve_speed = false;
        break;
    case 612:
        collision = kHitContact;
        Stop();
        break;
    case 613:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 614:
        collision = kNoContact;
        Stop();
        break;
    case 615:
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 1;
        if (unknown_890[1] > 0) {
            NextSequence();
        }
        break;
    case 619:
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        break;

    // Story actions
    case 707:
    case 720:
    case 721:
    case 722:
    case 730:
        Stop();
        break;
    case 708:
        Stop();
        action_data[0] = 0;
        break;
    case 710:
    case 711:
        Stop();
        TurnKeepingSpeed();
        break;
    case 733:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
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
