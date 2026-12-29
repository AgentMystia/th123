#include "fighters/tenshi.h"
#include "fighters/action_start.h"
#include "battle/environment.h"

#include <cmath>

namespace {

__forceinline void SpawnTrail(Tenshi& fighter, float* parameters) {
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 2;
    fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction,
                  -1, parameters, 3);
}

__forceinline void SpawnTrail(Tenshi& fighter) {
    float parameters[3];
    SpawnTrail(fighter, parameters);
}

} // namespace

void Tenshi::InitializeAction() {
    using namespace action_start;
    // Action 404 uses a separate parameter array in the original stack frame.
    float shot_parameters[3];
    switch (action) {
    case kWalkForward:
        speed.x = 4.5f;
        break;
    case kWalkBack:
        speed.x = -4.5f;
        break;
    case kAlternateFlight:
        Reset();
        // Fall through.
    case kFlight:
        FlightMotion(*this, 12, 95);
        break;

    // Normal attacks
    case 300:
    case 301:
    case 302:
    case 330:
        GroundAttack(*this, 1);
        unknown_7f4[0] = 1;
        break;
    case 303:
    case 322:
        GroundAttack(*this, 1);
        break;
    case 304:
        StationaryStrike(*this);
        break;
    case 305:
        speed.y = 0;
        preserve_speed = false;
        speed.x = 13.5f;
        collision = kNoContact;
        collision_limit = 1;
        gravity.y = 0;
        break;
    case 306:
        SingleHit(*this);
        break;
    case 307:
        collision = kNoContact;
        action_data[0] = 0;
        collision_limit = 1;
        unknown_7f4[0] = 1;
        break;
    case 308:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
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
        collision_limit = 4;
        break;
    case 320:
        preserve_speed = false;
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        break;
    case 321:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Ranged attacks
    case 400:
        collision = kNoContact;
        Stop();
        unknown_7f4[0] = 1;
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[2] = 0;
        break;
    case 401:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 402:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 0;
        break;
    case 404:
        gravity.y = 0;
        collision = kNoContact;
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        SpawnTrail(*this, shot_parameters);
        break;
    case 405:
    case 406:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[1] = 0;
        action_data[3] = 0;
        unknown_7f4[0] = 1;
        action_data[0] = 0;
        SpawnTrail(*this);
        break;
    case 408:
        speed.x = 13.5f;
        preserve_speed = false;
        speed.y = 0;
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 4;
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        action_data[0] = 0;
        collision = kNoContact;
        collision_limit = 1;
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
        break;
    case 414:
        collision = kNoContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        SpawnTrail(*this);
        break;
    case 415:
        collision = kNoContact;
        gravity.y = 0;
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        SpawnTrail(*this);
        break;
    case 416:
        gravity.y = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        break;
    case 418:
        speed.x = 12;
        GroundAttack(*this, 1);
        break;

    // Skills
    case 500:
    case 501:
        skill_index = 0;
        Stop();
        gravity.y = 0.55f;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        collision = kHitContact;
        break;
    case 502:
    case 503:
        skill_index = 0;
        Stop();
        collision_limit = 1;
        collision = kHitContact;
        preserve_speed = false;
        action_data[0] = 0;
        SpawnTrail(*this);
        break;
    case 505:
    case 506:
        skill_index = 4;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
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
    case 514:
        rotation.z = 0;
        if (!sequence) {
            speed.y = 0;
            position.y = GroundHeight();
            speed.x = -10;
            CreateEffect(2, position.x + attack_frame->unknown_90 * direction,
                         position.y - attack_frame->effect_y, direction, 1);
            PlayCommonSound(1);
        }
        if (sequence == 1) {
            speed.y = 10;
            gravity.y = 0.5f;
            speed.x = -10;
            CreateEffect(2, position.x + attack_frame->unknown_90 * direction,
                         position.y - attack_frame->effect_y, direction, 1);
            PlayCommonSound(1);
        }
        break;
    case 520:
    case 521:
        skill_index = 1;
        Stop();
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 99;
        collision = kHitContact;
        break;
    case 522:
    case 523:
        skill_index = 1;
        Stop();
        collision_limit = 1;
        collision = kHitContact;
        preserve_speed = false;
        action_data[0] = 0;
        SpawnTrail(*this);
        break;
    case 525:
    case 526:
    case 527:
        skill_index = 5;
        Stop();
        collision_limit = 0;
        preserve_speed = false;
        action_data[0] = 0;
        collision = kHitContact;
        break;
    case 528:
    case 529:
        skill_index = 5;
        collision_limit = 0;
        collision = kHitContact;
        preserve_speed = false;
        action_data[0] = 0;
        Slow(*this, 0.15f);
        gravity.y = 0;
        SpawnTrail(*this);
        break;
    case 530:
    case 531:
        skill_index = 9;
        Stop();
        break;
    case 540:
    case 541:
    case 542:
    case 543:
        skill_index = 2;
        StopAttack(*this, kHitContact);
        unknown_7f4[0] = 0;
        if (action == 542 || action == 543) {
            SpawnTrail(*this);
        }
        break;
    case 545:
    case 546:
    case 547:
    case 548:
        skill_index = 6;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        if (action == 547 || action == 548) {
            SpawnTrail(*this);
        }
        break;
    case 550:
    case 551:
        skill_index = 10;
        collision = kNoContact;
        collision_limit = 0;
        Stop();
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
        action_data[0] = 0;
        action_data[1] = 0;
        skill_index = 7;
        collision = kNoContact;
        collision_limit = 0;
        Stop();
        break;
    case 570:
    case 571:
    case 572:
    case 573:
        skill_index = 11;
        unknown_92c = true;
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        break;
    case 599:
        StopAttack(*this, kHitContact);
        break;

    // Spell cards
    case 600:
    case 603:
    case 606:
    case 607:
    case 609:
    case 657:
    case 659:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 601:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;
    case 602:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 604:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        action_data[1] = g_WeatherId != kNoWeather;
        break;
    case 605:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        break;
    case 608:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        action_data[0] = 0;
        break;

    // Story actions
    case 700:
        // Keep the current motion.
        break;
    case 720:
        collision = kNoContact;
        collision_limit = 1;
        Stop();
        story_jump_speed.y = 25;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        story_jump_speed.x = std::fabs((position.x - opponent->position.x) / 45.0f);
        story_jump_gravity = 25.0f / 45;
        break;
    case 730:
        TurnKeepingSpeed();
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        action_data[0] = 0;
        break;
    case 731:
        Stop();
        ResetCounters(*this);
        break;
    case 740:
    case 741:
        collision = kHitContact;
        Stop();
        action_values[0] = 0;
        action_data[0] = 0;
        action_values[1] = 0;
        break;
    case 750:
        action_values[4] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        {
            float parameters[3];
            parameters[0] = 0;
            parameters[1] = 0;
            parameters[2] = 0;
            Spawn(940, position.x + 30 * direction, position.y + 120,
                  direction, 1, parameters, 3);
        }
        break;
    case 780:
        Stop();
        break;
    case 788:
        action_data[0] = 0;
        break;
    case 795:
    case kStoryEntrance:
    case kStoryAppearance:
        speed.x = 0;
        action_data[0] = 0;
        speed.y = -15;
        gravity.y = 0.5f;
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
