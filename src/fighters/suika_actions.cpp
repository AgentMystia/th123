#include "fighters/suika.h"
#include "fighters/action_start.h"
#include "core/random.h"

namespace {

__forceinline void StartRangedAttack(Suika& fighter) {
    fighter.Stop();
    fighter.action_data[3] = 0;
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 0;
    fighter.unknown_7f4[0] = 1;
}

__forceinline void StartSecondSkill(Suika& fighter, char slot) {
    fighter.skill_index = slot;
    fighter.Stop();
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.action_data[0] = 0;
}

} // namespace

void Suika::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 5.5f;
        break;
    case kWalkBack:
        speed.x = -5.5f;
        break;
    case kAlternateFlight:
        Reset();
        // Fall through.
    case kFlight:
        FlightMotion(*this, 9, 72);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 330:
        unknown_7f4[0] = 1;
        // Fall through.
    case 321:
    case 322:
        GroundAttack(*this, 1);
        break;
    case 302:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 303:
        GroundAttack(*this, 1);
        unknown_7f4[0] = 1;
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.y = 0;
        preserve_speed = false;
        speed.x = 9;
        collision = kNoContact;
        collision_limit = 2;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
        collision_limit = 1;
        collision = kNoContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 308:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        if (speed.x > 8) {
            speed.x = 8;
        }
        if (speed.x < -8) {
            speed.x = -8;
        }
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
        collision = kNoContact;
        collision_limit = 1;
        break;

    // Ranged attacks
    case 400:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 401:
        collision = kNoContact;
        StartRangedAttack(*this);
        break;
    case 402:
        collision = kNoContact;
        collision_limit = 1;
        StartRangedAttack(*this);
        break;
    case 404:
    case 405:
    case 406:
        collision = kNoContact;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.x = 10;
        preserve_speed = false;
        speed.y = 0;
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 3;
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        SingleHit(*this);
        break;
    case 410:
        collision = kNoContact;
        Stop();
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 411:
    case 412:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 414:
        gravity.y = 0;
        collision = kNoContact;
        action_data[1] = 0;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 415:
    case 416:
        action_data[0] = 0;
        gravity.y = 0;
        collision = kNoContact;
        action_data[1] = 0;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        break;
    case 418:
        speed.x = 10;
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
    case 501:
        unknown_7f4[0] = 1;
        skill_index = 0;
        Stop();
        stagger_scale = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        action_data[1] = 0;
        collision_limit = 1;
        accumulated_damage = 0;
        break;
    case 505:
    case 506:
        skill_index = 4;
        unknown_7f4[0] = 1;
        Stop();
        collision_limit = 0;
        collision = kHitContact;
        action_data[0] = 0;
        preserve_speed = false;
        action_data[1] = 0;
        break;
    case 507:
    case 508:
        skill_index = 4;
        unknown_7f4[0] = 1;
        Slow(*this, 0.1f);
        gravity.y = 0.025f;
        collision_limit = 0;
        collision = kHitContact;
        action_data[0] = 0;
        preserve_speed = false;
        action_data[1] = 0;
        break;
    case 510:
    case 511:
    case 512:
    case 513:
        unknown_7f4[0] = 1;
        skill_index = 8;
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        action_data[0] = 0;
        preserve_speed = false;
        action_data[1] = 0;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        collision_limit = 0;
        if (skill_levels[1] >= 2) {
            collision_limit = 1;
        }
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 522:
    case 523:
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
        collision_limit = 0;
        preserve_speed = false;
        collision = kHitContact;
        break;
    case 540:
    case 541:
        skill_index = 2;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 542:
    case 543:
        gravity.y = 0;
        skill_index = 2;
        collision = kNoContact;
        speed.y *= 0.2f;
        speed.x *= 0.2f;
        ResetCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 545:
    case 546:
    case 547:
    case 548:
        action_values[3] = 0;
        action_values[4] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        skill_index = 6;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 550:
    case 551:
        action_data[0] = 0;
        action_data[1] = 0;
        skill_index = 10;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        skill_index = 7;
        collision = kHitContact;
        StartRangedAttack(*this);
        break;
    case 567:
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
        action_data[0] = 0;
        action_data[1] = 0;
        collision_limit = 0;
        collision = kNoContact;
        Stop();
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spell cards
    case 600:
    case 650:
        collision = kHitContact;
        Stop();
        action_data[0] = 0;
        break;
    case 601:
    case 604:
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        break;
    case 602:
        action_data[0] = 0;
        action_values[0] = 1;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 603:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 605:
    case 730:
        action_data[0] = 0;
        action_values[0] = 2;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 606:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 607:
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 608:
        action_data[0] = 0;
        action_data[1] = 0;
        collision_limit = 0;
        collision = kNoContact;
        Stop();
        break;
    case 612:
        action_data[0] = 0;
        action_data[1] = 0;
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        break;
    case 613:
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 615:
        collision = kHitContact;
        Stop();
        action_data[4] = 0;
        action_data[3] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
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
    case 710:
    case 711:
    case 720:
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
        action_data[0] = 0;
        break;
    case 709:
        action_data[0] = 0;
        break;
    case 740:
        action_values[0] = 0;
        action_data[0] = 0;
        action_values[1] = 0;
        action_data[1] = 0;
        action_values[3] = 0;
        action_data[2] = 0;
        collision_limit = 0;
        collision = kNoContact;
        Stop();
        break;
    case 751:
        Stop();
        action_values[0] = 0;
        collision = kNoContact;
        collision_limit = 0;
        action_data[0] = 0;
        preserve_speed = false;
        action_data[1] = 0;
        break;
    case 795:
        action_values[0] = 200;
        action_data[2] = 0;
        PlayCharacterSound(19);
        break;
    case kStoryEntrance:
    case kStoryAppearance:
        speed.y = 3;
        action_data[2] = 0;
        gravity.y = 0.1f;
        PlayCharacterSound(19);
        // One object per sector. Draw the angular offset before the speed.
        for (float i = 0; i < 8; ++i) {
            float parameters[3];
            parameters[0] = i * 45 - 20 + RandomRange(40);
            parameters[1] = 16.0f + RandomRange(12);
            parameters[2] = 0;
            Spawn(999, position.x, position.y + 100, direction, 1, parameters, 3);
        }
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
