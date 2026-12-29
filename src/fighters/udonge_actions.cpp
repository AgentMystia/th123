#include "fighters/udonge.h"
#include "fighters/action_start.h"
#include "battle/hit_motion.h"

namespace {

__forceinline void GroundImpact(Udonge& fighter, float speed) {
    fighter.speed.x = speed;
    fighter.speed.y = 0;
    fighter.knockback.x = 0;
    fighter.knockback.y = 0;
    fighter.rotation.z = 0;
    fighter.RestoreOpacity();
}

__forceinline void BeginSkill(Udonge& fighter, char slot) {
    fighter.skill_index = slot;
    fighter.Stop();
    fighter.collision = AttackObject::kNoContact;
    fighter.preserve_speed = false;
    fighter.unknown_7f4[0] = 1;
}

} // namespace

void Udonge::InitializeAction() {
    using namespace action_start;
    using namespace hit_motion;
    float parameters[3];
    switch (action) {
    case kWalkForward:
        speed.x = 4;
        break;
    case kWalkBack:
        speed.x = -4;
        break;

    // Hit reactions restore visibility, except for the transition in action 99.
    case 50:
    case 57:
    case 63:
        GroundImpact(*this, -15);
        break;
    case 51:
        GroundImpact(*this, -20);
        break;
    case 52:
        GroundImpact(*this, -25);
        break;
    case 53:
        action_data[0] = 0;
        action_data[1] = 0;
        GroundImpact(*this, -25);
        break;
    case 54:
    case 60:
    case 66:
        GroundImpact(*this, 0);
        break;
    case 55:
    case 58:
    case 61:
    case 64:
    case 67:
        GroundImpact(*this, -20);
        break;
    case 56:
    case 62:
        GroundImpact(*this, -10);
        break;
    case 59:
    case 65:
        action_data[0] = 0;
        action_data[1] = 0;
        GroundImpact(*this, -25);
        break;
    case 70:
        Launch(*this, 0.8f);
        action_data[0] = 0;
        if (speed.x > 0) {
            action_data[0] = 1;
        }
        if (speed.x < 0) {
            action_data[0] = -1;
        }
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 71:
        Launch(*this, 0.5f);
        action_data[0] = 7;
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 72:
        Launch(*this, 1.3f);
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 73:
    case 88:
        Launch(*this, 0.8f);
        action_data[0] = 7;
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 74:
    case 75:
        Launch(*this, 0.8f);
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 76:
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        ++action_data[0];
        center.x = center_x;
        center.y = center_y;
        hit_stop = 5;
        ImpactEffects(*this);
        StopImpact(*this, 2);
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 77:
        Launch(*this, 0.8f);
        center.x = center_x;
        center.y = center_y;
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 78:
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y, direction, 1);
        }
        ++action_data[0];
        StopImpact(*this, 4);
        ImpactEffects(*this);
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 89:
        AdvanceWeather();
        CreateEffect(58, position.x, 0, direction, -1);
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 97:
        AdvanceWeather();
        CreateEffect(58, position.x, 0, direction, -1);
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y, direction, 1);
        }
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 98:
        Stop();
        air_moves = 0;
        action_data[0] = 0;
        RestoreOpacity();
        break;
    case 99:
        Stop();
        action_values[0] = 0;
        action_values[1] = 0;
        action_values[2] = 0;
        air_moves = 0;
        action_values[3] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_values[4] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        break;
    case 140:
        speed.x = -11;
        action_data[0] = 0;
        speed.y = 0;
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 143:
    case 144:
        speed.x = -12;
        action_data[0] = 0;
        speed.y = 0;
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 145:
        speed.x = -10;
        speed.y = 14;
        gravity.y = 0.5f;
        rotation.z = 0;
        RestoreOpacity();
        break;
    case 149:
        speed.x = -10;
        speed.y = 14;
        gravity.y = 0.5f;
        RestoreOpacity();
        break;
    case kFlight:
        speed.x = 0;
        speed.y = 0;
        gravity.y = 0.6f;
        center.x = 0;
        center.y = 95;
        action_values[0] = 9;
        action_data[3] = 0;
        action_values[4] = 0;
        break;
    case kAlternateFlight:
        Reset();
        speed.x = 0;
        speed.y = 0;
        gravity.y = 0.6f;
        center.x = 0;
        center.y = 95;
        action_values[0] = 11;
        action_data[3] = 0;
        action_values[4] = 0;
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
        if (!preserve_speed) {
            Stop();
        }
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 304:
        action_data[0] = 0;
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
        Slow(*this, 0.2f);
        collision_limit = 1;
        collision = kNoContact;
        unknown_7f4[0] = 1;
        gravity.y = 0;
        break;
    case 308:
        gravity.y = 0.5f;
        unknown_7f4[0] = 1;
        collision_limit = 1;
        collision = kNoContact;
        opacity = 0;
        parameters[0] = speed.x;
        parameters[1] = speed.y;
        parameters[2] = 5;
        Spawn(848, position.x, position.y, direction, 1, parameters, 3);
        speed.y = 5.5f;
        action_data[0] = 0;
        break;
    case 309:
        unknown_7f4[0] = 1;
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 310:
        speed.x = 0;
        speed.y = 0;
        action_data[0] = 0;
        gravity.y = 0.5f;
        collision = kNoContact;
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
    case 402:
    case 411:
        collision = kNoContact;
        Stop();
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        break;
    case 404:
    case 406:
        gravity.y = 0;
        collision = kNoContact;
        ResetShotCounters(*this);
        unknown_7f4[0] = 1;
        Slow(*this, 0.2f);
        break;
    case 408:
        speed.x = 17.5f;
        speed.y = 0;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 409:
        gravity.y = 0.35f;
        preserve_speed = false;
        action_data[0] = 0;
        collision_limit = 1;
        collision = kNoContact;
        break;
    case 410:
        StopAttack(*this, kNoContact);
        unknown_7f4[0] = 1;
        break;
    case 412:
        collision = kNoContact;
        Stop();
        break;
    case 414:
    case 415:
    case 416:
        ResetShotCounters(*this);
        collision = kHitContact;
        unknown_7f4[0] = 1;
        Slow(*this, 0.25f);
        gravity.y = 0;
        break;
    case 418:
        speed.x = 12;
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 1;
        break;

    // Skills
    case 500:
    case 501:
        BeginSkill(*this, 0);
        break;
    case 505:
    case 506:
        BeginSkill(*this, 4);
        break;
    case 507:
    case 508:
        collision = kHitContact;
        Slow(*this, 0.2f);
        unknown_7f4[0] = 1;
        gravity.y = 0;
        break;
    case 510:
    case 511:
        BeginSkill(*this, 8);
        break;
    case 520:
    case 521:
        BeginSkill(*this, 1);
        break;
    case 525:
    case 526:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        BeginSkill(*this, 5);
        break;
    case 527:
    case 528:
        action_values[0] = 0;
        action_data[0] = 0;
        gravity.y = 0;
        action_data[1] = 0;
        skill_index = 5;
        Slow(*this, 0.1f);
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 529:
        Stop();
        preserve_speed = false;
        break;
    case 530:
    case 531:
        BeginSkill(*this, 9);
        break;
    case 532:
    case 533:
        skill_index = 9;
        gravity.y = 0;
        Slow(*this, 0.2f);
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 540:
    case 541:
        skill_index = 2;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 545:
    case 546:
        skill_index = 6;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 550:
    case 551:
        skill_index = 10;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        unknown_7f4[0] = 1;
        if (skill_levels[10] >= 4) {
            graze_time = 2;
            action_data[3] = 1;
        }
        break;
    case 560:
    case 561:
        skill_index = 3;
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        unknown_7f4[0] = 1;
        break;
    case 565:
    case 566:
    case 567:
    case 568:
        skill_index = 7;
        collision = kNoContact;
        Stop();
        action_values[0] = 0;
        action_data[0] = 0;
        action_values[1] = 0;
        unknown_7f4[0] = 1;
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

    // Spell cards
    case 600:
    case 604:
    case 606:
    case 607:
    case 608:
    case 610:
    case 611:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 602:
    case 605:
    case 652:
    case 655:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 603:
        Stop();
        action_data[0] = 0;
        collision = kNoContact;
        preserve_speed = false;
        break;
    case 609:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        action_data[0] = 0;
        break;
    case 650:
        gravity.y = 0;
        Slow(*this, 0.1f);
        collision = kNoContact;
        preserve_speed = false;
        break;

    // Story actions
    case 700:
        // Preserve motion.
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
    case 710:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 725:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        break;
    case 726:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        BeginSkill(*this, 5);
        break;
    case 730:
        Stop();
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        break;
    case kStoryEntrance:
    case kStoryAppearance:
        Stop();
        speed.y = 0;
        opacity = 0;
        action_data[0] = 0;
        PlayCharacterSound(9);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
