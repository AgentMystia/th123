#include "fighters/utsuho.h"
#include "fighters/action_start.h"

namespace {

__forceinline void BeginFlight(Utsuho& fighter, float speed) {
    fighter.Reset();
    fighter.speed.x = 0;
    fighter.speed.y = 0;
    fighter.gravity.y = 0.6f;
    fighter.center.x = 0;
    fighter.center.y = 95;
    fighter.action_values[0] = speed;
    fighter.action_data[3] = 0;
    fighter.action_values[4] = 0;
}

__forceinline void SpawnColumn(Utsuho& fighter, float* parameters, float x) {
    parameters[2] = 5;
    fighter.Spawn(970, x, 242, 1, 1, parameters, 4);
    parameters[2] = 4;
    fighter.Spawn(970, x, 240, 1, 1, parameters, 4);
}

__forceinline void SpawnRows(Utsuho& fighter, float* parameters) {
    parameters[2] = 3;
    parameters[3] = 90;
    fighter.Spawn(970, 0, 64, 1, 1, parameters, 4);
    parameters[2] = 2;
    fighter.Spawn(970, 0, 64, 1, 1, parameters, 4);
    parameters[2] = 3;
    fighter.Spawn(970, 0, 416, 1, 1, parameters, 4);
    parameters[2] = 2;
    fighter.Spawn(970, 0, 416, 1, 1, parameters, 4);
}

} // namespace

void Utsuho::InitializeAction() {
    using namespace action_start;
    clamp_horizontal = true;
    switch (action) {
    case kWalkForward:
        speed.x = 6;
        break;
    case kWalkBack:
        speed.x = -5;
        break;
    case kFlight:
        BeginFlight(*this, 12);
        break;
    case 216:
        BeginFlight(*this, 14);
        break;
    case kAlternateFlight:
        BeginFlight(*this, 13.5f);
        break;

    // Normal attacks
    case 300:
    case 303:
    case 330:
        GroundAttack(*this, 1);
        break;
    case 301:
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
        speed.x = 15;
        collision = kNoContact;
        collision_limit = 1;
        gravity.y = 0;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
    case 308:
        Slow(*this, 0.2f);
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        gravity.y = 0;
        break;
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
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 321:
    case 322:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Ranged attacks
    case 400:
        collision = kHitContact;
        Stop();
        unknown_89c = false;
        action_data[3] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 401:
        collision = kHitContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 402:
        collision = kHitContact;
        Stop();
        ResetShotCounters(*this);
        unknown_89c = false;
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
        action_data[3] = 0;
        unknown_89c = false;
        unknown_7f4[0] = 1;
        gravity.y = 0;
        action_data[1] = 0;
        collision = kHitContact;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        break;
    case 405:
        action_data[3] = 0;
        unknown_7f4[0] = 0;
        gravity.y = 0;
        action_data[1] = 0;
        collision = kHitContact;
        action_data[0] = 0;
        Slow(*this, 0.2f);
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
    case 410:
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 1;
        break;
    case 411:
        collision = kHitContact;
        Stop();
        action_data[3] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 412:
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 0;
        break;
    case 414:
        gravity.y = 0;
        collision = kHitContact;
        Slow(*this, 0.2f);
        action_data[4] = 0;
        action_data[3] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 415:
    case 416:
        collision = kHitContact;
        action_data[3] = 0;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        action_data[1] = 0;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        break;
    case 418:
        speed.x = 15;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 2;
        break;

    // Skills
    case 500:
    case 501:
        skill_index = 0;
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        unknown_7f4[0] = 0;
        break;
    case 505:
    case 506:
    case 507:
    case 508:
        skill_index = 4;
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        PlayCharacterSound(25);
        unknown_7f4[0] = 0;
        break;
    case 510:
    case 512:
        skill_index = 8;
        Stop();
        action_values[0] = 0;
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 0;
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
        unknown_7f4[0] = 0;
        collision_limit = 99;
        break;
    case 525:
    case 526:
        skill_index = 5;
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        unknown_7f4[0] = 0;
        break;
    case 530:
    case 531:
        skill_index = 9;
        Stop();
        preserve_speed = false;
        collision = kNoContact;
        unknown_7f4[0] = 0;
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 542:
    case 543:
        skill_index = 2;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.1f);
        gravity.y = 0.01f;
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
        skill_index = 11;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 552:
    case 553:
        skill_index = 11;
        gravity.y = 0;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.1f);
        break;
    case 560:
    case 561:
    case 562:
    case 563:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        action_values[1] = 0;
        action_values[2] = 0;
        action_values[3] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        skill_index = 7;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 567:
    case 568:
        skill_index = 7;
        collision = kNoContact;
        action_data[3] = 0;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        action_data[1] = 0;
        action_data[0] = 0;
        Slow(*this, 0.2f);
        break;
    case 570:
    case 571:
        skill_index = 11;
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 0;
        break;
    case 572:
    case 573:
        gravity.y = 0;
        Slow(*this, 0.1f);
        collision = kNoContact;
        unknown_7f4[0] = 0;
        skill_index = 11;
        break;

    // Spell cards
    case 600:
    case 601:
    case 605:
    case 606:
    case 607:
    case 650:
    case 655:
    case 707:
    case 722:
    case 731:
        Stop();
        break;
    case 602:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 603:
    case 604:
    case 653:
        collision = kHitContact;
        Stop();
        break;
    case 608:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 609:
    case 659:
        action_values[0] = 0;
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 9;
        Stop();
        break;
    case 610:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        collision_limit = 4;
        Stop();
        break;
    case 611:
    case 616:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 612:
    case 613:
    case 614:
    case 662:
        collision = kNoContact;
        Stop();
        break;

    // Story actions
    case 708:
        Stop();
        action_data[0] = 0;
        break;
    case 710:
        Stop();
        TurnKeepingSpeed();
        break;
    case 720:
        action_values[2] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        collision_limit = 4;
        Stop();
        break;
    case 721:
        Stop();
        action_data[1] = 0;
        action_data[4] = 0;
        action_data[3] = 0;
        break;
    case 730:
    case 732:
        // Keep the current motion.
        break;
    case 733:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        break;
    case 740:
        Stop();
        // Keep the existing scene on repeated entry.
        if (!flag_868) {
            story_card_captured = true;
            ShowStoryCard(-1);
            SetSpellBackground(2, -1);
            accumulated_damage = 0;
            RestoreHealth();
            flag_868 = true;
            counters[4] = 0;
            counters[3] = 1;
            counters[1] = 0;
            counters[2] = 0;
            counters[0] = 0;
            PlayCommonSound(23);
            unknown_882[0] = 1;
            unknown_86a = 1;

            float parameters[4];
            parameters[0] = 0;
            parameters[1] = 0;
            parameters[2] = 0;
            Spawn(1201, 180, 130, 1, 2, parameters, 3);
            parameters[2] = 1;
            Spawn(1202, position.x, position.y + 100, direction, -1, parameters, 3);

            parameters[0] = 0;
            parameters[1] = 1;
            SpawnRows(*this, parameters);

            // Column pairs share the fourth slot with the rows.
            parameters[0] = 240;
            parameters[1] = 1;
            SpawnColumn(*this, parameters, 320);
            SpawnColumn(*this, parameters, 0);
            SpawnColumn(*this, parameters, 640);
            SpawnColumn(*this, parameters, 960);

            parameters[3] = 120;
            parameters[2] = 6;
            Spawn(970, 960, 240, 1, 1, parameters, 4);
        }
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
