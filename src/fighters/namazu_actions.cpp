#include "fighters/namazu.h"
#include "fighters/action_start.h"

void Namazu::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 4;
        break;
    case kWalkBack:
        speed.x = -4;
        break;

    // Hit reactions
    case kFirstHit:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
        knockback.x = 0;
        action_data[0] = 0;
        knockback.y = 0;
        action_data[1] = 0;
        rotation.z = 0;
        clamp_horizontal = true;
        clamp_vertical = true;
        speed.x = -6;
        speed.y = 6;
        gravity.y = 0.2f;
        break;
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 88:
    case 89:
        clamp_horizontal = true;
        clamp_vertical = true;
        speed.x = -knockback.x;
        speed.y = knockback.y * 0.5f;
        gravity.y = 0.2f;
        action_data[0] = 0;
        if (speed.x > 0) {
            action_data[0] = 1;
        }
        if (speed.x < 0) {
            action_data[0] = -1;
        }
        rotation.z = 0;
        break;

    case kAlternateFlight:
        Reset();
        // Fall through.
    case kFlight:
        FlightMotion(*this, 9, 95);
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
        GroundAttack(*this, 1);
        unknown_7f4[0] = 1;
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.y = 0;
        preserve_speed = false;
        speed.x = 12;
        collision = kNoContact;
        collision_limit = 1;
        gravity.y = 0;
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
        collision_limit = 4;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 310:
        speed.x = 0;
        action_data[0] = 0;
        speed.y = 0;
        collision = kNoContact;
        gravity.y = 0.5f;
        collision_limit = 99;
        break;
    case 320:
        preserve_speed = false;
        Stop();
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 321:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 411:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 402:
    case 410:
    case 412:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
        action_data[3] = 0;
        gravity.y = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 408:
        speed.x = 14.5f;
        speed.y = 0;
        preserve_speed = false;
        SingleHit(*this);
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        SingleHit(*this);
        break;
    case 414:
    case 416:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        action_data[2] = 0;
        break;
    case 415:
        action_data[2] = 0;
        gravity.y = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 418:
        speed.x = 15;
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Skills
    case 500:
    case 501:
        StartSkillShot(*this, 0, false);
        break;
    case 502:
    case 503:
        StartSkillShot(*this, 0, true);
        break;
    case 505:
    case 506:
        StartSkillShot(*this, 4, false);
        break;
    case 507:
    case 508:
        StartSkillShot(*this, 4, true);
        break;
    case 510:
    case 511:
        skill_index = 8;
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        action_values[1] = 0;
        break;
    case 512:
    case 513:
        preserve_speed = false;
        action_data[0] = 0;
        skill_index = 8;
        collision = kHitContact;
        Slow(*this, 0.2f);
        gravity.y = 0;
        action_values[1] = 0;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 522:
    case 523:
        collision = kNoContact;
        preserve_speed = false;
        skill_index = 1;
        Slow(*this, 0.2f);
        gravity.y = 0;
        break;
    case 525:
    case 526:
        skill_index = 5;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 540:
    case 541:
        skill_index = 2;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kNoContact;
        Stop();
        ResetCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 547:
        skill_index = 2;
        collision = kNoContact;
        collision_limit = 1;
        unknown_7f4[0] = 0;
        break;
    case 560:
    case 561:
        StartSkillStrike(*this, 3);
        break;
    case 562:
        skill_index = 3;
        action_data[3] = 0;
        gravity.y = 0;
        action_data[1] = 0;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
    case 567:
        StartSkillStrike(*this, 7);
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spell cards
    case 600:
    case 602:
    case 605:
    case 606:
        collision = kHitContact;
        Stop();
        break;
    case 601:
    case 604:
    case 608:
    case 610:
    case 611:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 651:
        gravity.y = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        speed.y *= 0.2f;
        speed.x *= 0.2f;
        break;
    case 603:
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 607:
    case 657:
        collision = kHitContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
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
    case kStoryIdle:
        // Keep the current motion.
        break;
    case 701:
    case 702:
    case 703:
        if (!preserve_speed) {
            Stop();
        }
        break;
    case 704:
    case 707:
    case 740:
        Stop();
        break;
    case 705:
        speed.x = 6;
        break;
    case 706:
        speed.x = -6;
        break;
    case 708:
        speed.x = 0;
        // Fall through.
    case 709:
        action_data[0] = 0;
        break;
    case 710:
    case 720:
        StopAttack(*this, kNoContact);
        break;
    case 725:
        speed.x = 4;
        action_data[0] = 0;
        break;
    case 726:
        speed.x = -4;
        action_data[0] = 0;
        break;
    case 730:
    case 731:
        collision = kNoContact;
        Stop();
        break;
    case kStoryEntrance:
        action_data[0] = 0;
        PlayCharacterSound(50);
        break;
    case kStoryAppearance:
        action_data[0] = 0;
        PlayCharacterSound(50);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
