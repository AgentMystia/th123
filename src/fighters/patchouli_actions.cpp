#include "fighters/patchouli.h"
#include "fighters/action_start.h"

namespace {

// Normal flight keeps the zero rotation center set by Reset.
__forceinline void BeginFlight(Patchouli& fighter, bool alternate) {
    fighter.Reset();
    fighter.speed.x = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.6f;
    if (alternate) {
        fighter.center.x = 0;
        fighter.center.y = 95;
    }
    fighter.action_values[0] = 9;
    fighter.action_data[3] = 0;
    fighter.action_values[4] = 0;
}

__forceinline void StartStationarySkill(Patchouli& fighter, char slot) {
    fighter.skill_index = slot;
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    fighter.unknown_7f4[0] = 1;
}

__forceinline void StoryDescent(Patchouli& fighter) {
    fighter.Stop();
    fighter.gravity.y = 0.4f;
    fighter.action_data[0] = 0;
}

} // namespace

void Patchouli::InitializeAction() {
    using namespace action_start;
    float parameters[3];

    switch (action) {
    case kWalkForward:
        speed.x = 4;
        break;
    case kWalkBack:
        speed.x = -4;
        break;
    case kFirstWakeup:
        speed.x = 11;
        break;
    case 198:
        speed.x = -11;
        break;
    case kFlight:
        BeginFlight(*this, false);
        break;
    case kAlternateFlight:
        BeginFlight(*this, true);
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
    case 321:
    case 322:
        GroundAttack(*this, 1);
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.x = 10;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 306:
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 3;
        break;
    case 307:
        Slow(*this, 0.2f);
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        gravity.y = 0;
        break;
    case 308:
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        break;
    case 309:
        collision_limit = 0;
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
        action_data[0] = 0;
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 3;
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 402:
    case 407:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
    case 409:
    case 415:
        collision = kNoContact;
        ResetShotCounters(*this);
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.y = 0;
        action_data[0] = 0;
        speed.x = 10;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 3;
        gravity.y = 0;
        break;
    case 410:
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 1;
        break;
    case 411:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 412:
        StopAttack(*this, kHitContact);
        break;
    case 414:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[3] = 0;
        unknown_7f4[0] = 1;
        action_data[4] = 0;
        break;
    case 416:
        collision = kNoContact;
        action_data[4] = 0;
        collision_limit = 1;
        break;
    case 418:
        speed.x = 8.5f;
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
    case 501:
    case 502:
    case 503:
        unknown_7f4[0] = 1;
        skill_index = 0;
        Stop();
        preserve_speed = false;
        collision = kHitContact;
        break;
    case 505:
    case 506:
        skill_index = 5;
        unknown_7f4[0] = 1;
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        break;
    case 507:
    case 508:
        skill_index = 5;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        break;
    case 510:
    case 511:
        skill_index = 10;
        unknown_7f4[0] = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        break;
    case 525:
    case 526:
        skill_index = 6;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 527:
    case 528:
        gravity.y = 0;
        Slow(*this, 0.2f);
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        skill_index = 6;
        break;
    case 530:
    case 531:
        skill_index = 11;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 532:
    case 533:
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        skill_index = 11;
        Slow(*this, 0.2f);
        gravity.y = 0.025f;
        break;
    case 540:
    case 541:
        skill_index = 2;
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 0;
        break;
    case 542:
        skill_index = 2;
        collision = kNoContact;
        collision_limit = 1;
        unknown_7f4[0] = 0;
        break;
    case 545:
    case 546:
        StartStationarySkill(*this, 6);
        break;
    case 547:
    case 548:
        gravity.y = 0.025f;
        Slow(*this, 0.1f);
        skill_index = 6;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 10;
        Spawn(821, position.x, position.y, direction, -1, parameters, 3);
        break;
    case 550:
    case 551:
        skill_index = 12;
        if (skill_levels[12] >= 2) {
            strike_immunity = 3;
        }
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        StartStationarySkill(*this, 8);
        break;
    case 567:
    case 568:
        skill_index = 8;
        collision = kNoContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 570:
    case 571:
        skill_index = 13;
        unknown_7f4[0] = 1;
        action_data[0] = 0;
        Stop();
        break;
    case 580:
    case 581:
        skill_index = 4;
        collision = kHitContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 585:
    case 586:
        StartStationarySkill(*this, 9);
        break;
    case 590:
    case 591:
        StartStationarySkill(*this, 14);
        break;

    // Spell cards
    case 600:
    case 604:
        collision = kNoContact;
        Stop();
        break;
    case 601:
    case 611:
    case 651:
    case 661:
        action_data[0] = 0;
        action_values[0] = 10;
        action_data[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 602:
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 99;
        Stop();
        break;
    case 603:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 605:
    case 606:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 607:
        Stop();
        preserve_speed = false;
        break;
    case 610:
        collision = kHitContact;
        Stop();
        break;
    case 612:
    case 613:
        StopAttack(*this, kHitContact);
        break;
    case 615:
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 1;
        break;
    case 690:
        // Patchouli has five command columns, including the extra starting skill.
        CreateEffect(71, position.x, position.y + 100, direction, 1);
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        UseFiveColumnSkill();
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
        // Fall through.
    case 709:
        action_data[0] = 0;
        break;
    case 721:
        if (position.y <= GroundHeight()) {
            Stop();
        }
        break;
    case 730:
        // Begin the story phase with a persistent spell background.
        Stop();
        story_card_captured = true;
        ShowStoryCard(-1);
        SetSpellBackground(2, -1);
        RestoreHealth();
        counters[4] = 0;
        counters[3] = 1;
        counters[1] = 0;
        counters[2] = 0;
        counters[0] = 0;
        PlayCommonSound(23);
        break;
    case kStoryEntrance:
        StoryDescent(*this);
        break;
    case kStoryAppearance:
        StoryDescent(*this);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
