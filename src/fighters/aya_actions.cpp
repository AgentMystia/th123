#include "fighters/aya.h"
#include "fighters/action_start.h"

namespace {

// These attacks reset the shot counters in a different order from the other
// fighters. VC8 shares this sequence across the grounded and aerial variants.
__forceinline void ResetWindCounters(Aya& fighter) {
    fighter.action_data[1] = 0;
    fighter.action_data[3] = 0;
    fighter.action_data[0] = 0;
    fighter.action_data[4] = 0;
}

__forceinline void StartWindSkill(Aya& fighter, char skill) {
    fighter.skill_index = skill;
    fighter.collision = AttackObject::kNoContact;
    fighter.Stop();
    ResetWindCounters(fighter);
}

} // namespace

void Aya::InitializeAction() {
    using namespace action_start;
    switch (action) {
    case kWalkForward:
        speed.x = 5.5f;
        break;
    case kWalkBack:
        speed.x = -5.5f;
        break;
    case kFlight:
    case kAlternateFlight:
        Flight(*this, 12, 95);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 303:
    case 320:
    case 321:
    case 330:
        GroundAttack(*this, 1);
        break;
    case 302:
        if (!preserve_speed) {
            Stop();
        }
        speed.x = 0;
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.y = 0;
        speed.x = 17.5f;
        gravity.y = 0;
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
        speed.x = 0;
        action_data[0] = 0;
        speed.y = 0;
        collision = kNoContact;
        gravity.y = 0;
        collision_limit = 1;
        action_values[0] = 25;
        break;
    case 308:
        collision_limit = 1;
        speed.x = 0;
        collision = kNoContact;
        speed.y = 0;
        break;
    case 309:
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 310:
        speed.x = 0;
        action_data[0] = 0;
        speed.y = 0;
        collision = kNoContact;
        gravity.y = 0.5f;
        collision_limit = 99;
        break;
    case 322:
        if (!preserve_speed) {
            Stop();
        }
        speed.x = 0;
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        break;

    // Shots
    case 400:
    case 401:
    case 410:
    case 412:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 402:
        collision = kNoContact;
        Stop();
        ResetWindCounters(*this);
        break;
    case 404:
    case 406:
        collision = kNoContact;
        Slow(*this, 0.25f);
        gravity.y = 0.5f;
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 408:
        // This action alone advances its first animation tick on entry.
        if (!sequence_time && !frame_time && !frame && !sequence) {
            preserve_speed = false;
            speed.x = 17.5f;
            action_data[0] = 0;
            collision_limit = 1;
            speed.y = 0;
            collision = kNoContact;
        }
        speed.x -= 0.5f;
        if (speed.x < 0) {
            speed.x = 0;
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (!frame_time && frame == 6) {
            PlayCharacterSound(27);
        }
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        SingleHit(*this);
        break;
    case 411:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 414:
    case 416:
        gravity.y = 0.5f;
        collision = kNoContact;
        Slow(*this, 0.25f);
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 415:
        gravity.y = 0.5f;
        collision = kNoContact;
        Slow(*this, 0.25f);
        ResetShotCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 418:
        speed.y = 0;
        gravity.y = 0;
        action_values[0] = 25;
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        break;

    // Skills
    case 500:
        StartWindSkill(*this, 0);
        break;
    case 502:
        StartWindSkill(*this, 0);
        break;
    case 505:
    case 506:
        StartWindSkill(*this, 4);
        break;
    case 507:
    case 508:
        skill_index = 4;
        collision = kNoContact;
        Slow(*this, 0.25f);
        ResetWindCounters(*this);
        break;
    case 510:
    case 511:
        StartWindSkill(*this, 8);
        break;
    case 520:
    case 521:
    case 522:
    case 523:
        skill_index = 1;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        break;
    case 525:
    case 526:
    case 527:
    case 528:
        skill_index = 5;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        action_data[4] = 0;
        collision_limit = 1;
        break;
    case 529:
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
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 540:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        gravity.y = 0;
        ResetCounters(*this);
        Slow(*this, 0.25f);
        break;
    case 545:
        skill_index = 6;
        collision_limit = 1;
        speed.x = 0;
        collision = kNoContact;
        speed.y = 0;
        break;
    case 546:
        speed.x = 0;
        collision_limit = 0;
        collision = kNoContact;
        speed.y = 0;
        skill_index = 6;
        break;
    case 550:
    case 551:
    case 552:
    case 553:
        skill_index = 10;
        action_data[0] = 0;
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        break;
    case 554:
        skill_index = 10;
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 560:
    case 561:
        skill_index = 3;
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        collision = kNoContact;
        break;
    case 562:
    case 563:
        gravity.y = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        Slow(*this, 0.1f);
        collision = kNoContact;
        skill_index = 3;
        break;
    case 565:
    case 567:
        skill_index = 7;
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        collision = kNoContact;
        break;
    case 570:
    case 571:
        skill_index = 11;
        Stop();
        collision = kNoContact;
        break;
    case 573:
        skill_index = 11;
        gravity.y = 0;
        Slow(*this, 0.15f);
        collision = kNoContact;
        break;

    // Spells
    case 600:
    case 601:
    case 602:
    case 604:
    case 605:
    case 607:
    case 608:
    case 611:
    case 657:
    case 658:
    case 661:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 603:
        collision = kNoContact;
        Stop();
        gravity.y = 0;
        ResetCounters(*this);
        Slow(*this, 0.25f);
        break;
    case 606:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 612:
    case 662:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        break;

    // Story actions
    case 710:
    case 720:
    case 721:
    case 730:
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        Stop();
        break;
    case 740:
        action_values[0] = 0;
        action_data[0] = 0;
        action_values[1] = 0;
        action_data[1] = 0;
        action_values[2] = 0;
        action_data[2] = 0;
        action_values[3] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        action_values[4] = 0;
        Stop();
        break;
    case 791:
        Stop();
        break;
    case kStoryEntrance:
        Stop();
        speed.x = 6;
        speed.y = -30;
        action_data[0] = 0;
        PlayCharacterSound(14);
        break;
    case kStoryAppearance:
        Stop();
        speed.x = 6;
        speed.y = -30;
        action_data[0] = 0;
        PlayCharacterSound(14);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
