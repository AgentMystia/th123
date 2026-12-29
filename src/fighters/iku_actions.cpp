#include "fighters/iku.h"
#include "fighters/action_start.h"

namespace {

__forceinline void BeginSkillNine(Iku& fighter) {
    fighter.skill_index = 9;
    fighter.Stop();
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 0;
    if (fighter.skill_levels[9] >= 3) {
        fighter.SetSequence(4);
        float parameters[3];
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 4;
        fighter.Spawn(821, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
    }
}

__forceinline void BeginAerialShot(Iku& fighter, float factor) {
    fighter.collision = AttackObject::kNoContact;
    fighter.speed.x *= factor;
    fighter.action_data[1] = 0;
    fighter.action_data[0] = 0;
    fighter.unknown_7f4[0] = 1;
    fighter.speed.y *= factor;
}

} // namespace

void Iku::InitializeAction() {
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
        Flight(*this, 10, 95);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 321:
    case 322:
    case 323:
    case 330:
        GroundAttack(*this, 1);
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
        speed.x = 8.5f;
        gravity.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 306:
        collision = kNoContact;
        action_data[0] = 0;
        collision_limit = 1;
        break;
    case 307:
    case 308:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 309:
        collision_limit = 4;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 310:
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
        collision_limit = 1;
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 402:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
        gravity.y = 0;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.x = 12.5f;
        speed.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        action_data[0] = 0;
        collision_limit = 1;
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        collision = kNoContact;
        action_data[0] = 0;
        collision_limit = 1;
        break;
    case 410:
        collision = kNoContact;
        Stop();
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 411:
        collision = kNoContact;
        Stop();
        action_data[3] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 412:
        collision = kNoContact;
        Stop();
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        break;
    case 414:
        gravity.y = 0;
        collision = kNoContact;
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 415:
        action_data[3] = 0;
        gravity.y = 0;
        BeginAerialShot(*this, 0.2f);
        break;
    case 416:
    case 417:
        gravity.y = 0;
        action_data[3] = 0;
        BeginAerialShot(*this, 0.15f);
        break;
    case 418:
        speed.x = 10.5f;
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Skills
    case 500:
        skill_index = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 4;
        break;
    case 501:
        skill_index = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 6;
        break;
    case 505:
    case 506:
        skill_index = 4;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 510:
    case 511:
        skill_index = 8;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        unknown_7f4[0] = 1;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        action_data[0] = 0;
        preserve_speed = false;
        collision = kNoContact;
        unknown_49d = 0;
        collision_limit = 1;
        if (skill_levels[1] >= 1) {
            SetSequence(1);
        }
        if (skill_levels[1] >= 3) {
            SetSequence(2);
        }
        break;
    case 525:
    case 526:
        skill_index = 5;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 527:
    case 528:
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        skill_index = 5;
        Slow(*this, 0.2f);
        gravity.y = 0;
        break;
    // Separate entry points keep independent parameter arrays in VC8.
    case 530:
        BeginSkillNine(*this);
        break;
    case 531:
        BeginSkillNine(*this);
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kNoContact;
        Stop();
        if (skill_levels[6] >= 2) {
            SetSequence(1);
        }
        if (skill_levels[6] >= 4) {
            SetSequence(2);
        }
        break;
    case 547:
        collision = kNoContact;
        unknown_7f4[0] = 0;
        skill_index = 2;
        collision_limit = 1;
        break;
    case 550:
    case 551:
        skill_index = 10;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 560:
    case 561:
    case 562:
    case 563:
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
        action_data[2] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 567:
    case 568:
        skill_index = 7;
        action_data[2] = 0;
        gravity.y = 0;
        BeginAerialShot(*this, 0.2f);
        break;
    case 570:
    case 571:
    case 572:
    case 573:
        skill_index = 11;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 599:
        collision = kHitContact;
        Stop();
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        break;

    // Spell cards
    case 600:
    case 602:
    case 606:
    case 611:
    case 650:
    case 661:
    case 710:
    case 720:
        collision = kNoContact;
        Stop();
        break;
    case 601:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 99;
        break;
    case 603:
        collision = kHitContact;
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
    case 607:
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 608:
        collision = kNoContact;
        Stop();
        if (sequence == 3) {
            collision_limit = 1;
            CreateEffect(69, position.x, position.y + 100, direction, 1);
            pending_time_stop = 10;
        }
        if (sequence == 4) {
            collision_limit = 4;
            CreateEffect(69, position.x, position.y + 100, direction, 1);
            pending_time_stop = 10;
        }
        break;
    case 609:
    case 610:
    case 660:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 612:
    case 615:
        collision = kHitContact;
        Stop();
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 613:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;

    // Story actions
    case 730:
        collision = kNoContact;
        Stop();
        action_data[2] = 0;
        break;
    case 740:
        Stop();
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        break;
    case 780:
        Stop();
        break;
    case 781:
        action_values[0] = 13;
        action_data[1] = 0;
        action_values[1] = 200;
        action_data[0] = 0;
        break;
    case kStoryEntrance:
    case kStoryAppearance:
        speed.x = 10;
        speed.y = -5;
        gravity.y = -0.12f;
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
