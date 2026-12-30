#include "fighters/reimu.h"
#include "fighters/action_start.h"
#include "battle/hit_motion.h"

namespace {

__forceinline void BeginStrike(Reimu& fighter) {
    fighter.action_data[4] = 0;
    fighter.collision_limit = 1;
    fighter.preserve_speed = false;
    fighter.collision = AttackObject::kNoContact;
    fighter.fantasy_hit_locked = 0;
}

__forceinline void BeginShot(Reimu& fighter) {
    action_start::ResetShotCounters(fighter);
    fighter.charging = 1;
    fighter.fantasy_hit_locked = 1;
}

__forceinline void UseSpell(Reimu& fighter) {
    fighter.UseCard(0, 0, 60);
    fighter.ReduceCardWeather();
    fighter.AdvanceWeather();
    fighter.pending_time_stop = 40;
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115, fighter.position.x + 24 * fighter.direction, fighter.position.y + 144,
                         fighter.direction, 1);
}

} // namespace

void Reimu::InitializeAction() {
    using namespace action_start;
    using namespace hit_motion;
    float parameters[3];
    switch (action) {
    case kWalkForward:
        speed.x = 4.5f;
        break;
    case kWalkBack:
        speed.x = -4.5f;
        break;

    // Hit reactions
    case 70:
        Launch(*this, 0.8f);
        clamp_horizontal = true;
        clamp_vertical = true;
        action_data[0] = 0;
        if (speed.x > 0) {
            action_data[0] = 1;
        }
        if (speed.x < 0) {
            action_data[0] = -1;
        }
        rotation.z = 0;
        break;
    case 71:
        Launch(*this, 0.5f);
        clamp_horizontal = true;
        clamp_vertical = true;
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case 72:
        Launch(*this, 1.3f);
        ResetHitPose(*this);
        break;
    case 73:
    case 88:
        Launch(*this, 0.8f);
        clamp_horizontal = true;
        clamp_vertical = true;
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case 74:
    case 75:
        Launch(*this, 0.8f);
        ResetHitPose(*this);
        break;
    case 76:
        clamp_horizontal = true;
        clamp_vertical = true;
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        ++action_data[0];
        hit_stop = 5;
        center_x = 0;
        center_y = 85;
        ImpactEffects(*this);
        center.x = center_x;
        center.y = center_y;
        StopImpact(*this, 6);
        rotation.z = 0;
        break;
    case 77:
        clamp_horizontal = true;
        clamp_vertical = true;
        Launch(*this, 0.8f);
        center_x = 0;
        center_y = 85;
        center.x = center_x;
        center.y = center_y;
        rotation.z = 0;
        break;
    case 78:
        clamp_horizontal = true;
        clamp_vertical = true;
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        ++action_data[0];
        StopImpact(*this, 4);
        ImpactEffects(*this);
        rotation.z = 0;
        break;
    case 89:
        clamp_horizontal = true;
        clamp_vertical = true;
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        if (!entrance_effect_spawned) {
            entrance_effect_spawned = 1;
            Spawn(951, position.x, position.y, direction, 1, 0, 0);
        }
        CreateEffect(58, position.x, 0, direction, -1);
        rotation.z = 0;
        break;
    case 145:
        clamp_horizontal = true;
        clamp_vertical = true;
        speed.x = -10;
        speed.y = 14;
        gravity.y = 0.5f;
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case 149:
        clamp_horizontal = true;
        clamp_vertical = true;
        center.x = center_x;
        center.y = center_y;
        speed.x = -3;
        speed.y = 17.5f;
        gravity.y = 0.5f;
        break;
    case kAlternateFlight:
        Reset();
        // Fall through.
    case kFlight:
        FlightMotion(*this, 10, 95);
        break;

    // Normal attacks
    case 300:
        if (!preserve_speed) {
            Stop();
        }
        collision = kNoContact;
        fantasy_hit_locked = 0;
        collision_limit = 1;
        break;
    case 301:
    case 320:
    case 330:
        if (!preserve_speed) {
            Stop();
        }
        collision = kNoContact;
        fantasy_hit_locked = 0;
        collision_limit = 1;
        break;
    case 302:
        if (!preserve_speed) {
            Stop();
        }
        collision_limit = 1;
        charging = 1;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 303:
        if (!preserve_speed) {
            Stop();
        }
        collision = kNoContact;
        fantasy_hit_locked = 0;
        collision_limit = 6;
        break;
    case 304:
        Stop();
        collision_limit = 1;
        charging = 1;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 305:
        speed.x = 15;
        BeginStrike(*this);
        break;
    case 306:
        action_data[0] = 0;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        collision_limit = 1;
        break;
    case 307:
        Stop();
        action_data[0] = 0;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        collision_limit = 1;
        break;
    case 308:
    case 309:
        collision = kNoContact;
        fantasy_hit_locked = 0;
        collision_limit = 1;
        break;
    case 310:
        speed.x = 15;
        gravity.y = 0.5f;
        action_data[0] = 0;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        center.x = 0;
        collision_limit = 3;
        center.y = 105;
        break;
    case 321:
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 322:
        // Separate exits keep the moving path shared with action 305 in VC8.
        if (preserve_speed) {
            BeginStrike(*this);
            break;
        }
        Stop();
        BeginStrike(*this);
        break;

    // Ranged attacks
    case 400:
    case 401:
    case 410:
    case 412:
        collision = kNoContact;
        Stop();
        action_data[4] = 0;
        BeginShot(*this);
        break;
    case 402:
        StopAttack(*this, kNoContact);
        fantasy_hit_locked = 1;
        break;
    // An early return keeps the shared speed scaling in the 414 branch in VC8.
    case 404:
    case 406:
        gravity.y = 0;
        action_data[2] = 0;
        collision = kNoContact;
        Slow(*this, 0.2f);
        action_data[4] = 0;
        BeginShot(*this);
        return;
    case 408:
        speed.x = 14;
        speed.y = 0;
        gravity.y = 0;
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 414:
    case 416:
        collision = kNoContact;
        Slow(*this, 0.25f);
        action_data[4] = 0;
        BeginShot(*this);
        break;
    case 418:
        speed.x = 8.5f;
        speed.y = 0;
        gravity.y = 0;
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;

    // Skills
    case 500:
    case 501:
        skill_index = 0;
        collision = kNoContact;
        Stop();
        BeginShot(*this);
        break;
    case 502:
    case 503:
    case 512:
    case 513:
        skill_index = 0;
        collision = kNoContact;
        Slow(*this, 0.25f);
        BeginShot(*this);
        break;
    case 505:
    case 506:
        skill_index = 4;
        collision = kNoContact;
        Stop();
        BeginShot(*this);
        break;
    case 507:
    case 508:
        skill_index = 4;
        collision = kNoContact;
        Slow(*this, 0.25f);
        BeginShot(*this);
        break;
    case 510:
    case 511:
        skill_index = 8;
        collision = kNoContact;
        Stop();
        BeginShot(*this);
        break;
    case 520:
    case 521:
        skill_index = 1;
        collision = kNoContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 522:
    case 523:
        skill_index = 1;
        collision = kNoContact;
        fantasy_hit_locked = 1;
        Slow(*this, 0.25f);
        break;
    case 525:
    case 526:
        skill_index = 5;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 527:
    case 528:
        gravity.y = 0;
        Slow(*this, 0.1f);
        skill_index = 5;
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        fantasy_hit_locked = 1;
        {
            parameters[0] = 0;
            parameters[1] = 0;
            parameters[2] = 8;
            Spawn(816, position.x, position.y, direction, -1, parameters, 3);
        }
        break;
    case 530:
    case 531:
        skill_index = 9;
        collision = kNoContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 540:
        skill_index = 2;
        Stop();
        collision_limit = 1;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 541:
        skill_index = 2;
        Stop();
        collision_limit = 99;
        action_data[0] = 0;
        action_data[2] = 0;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 545:
    case 546:
        skill_index = 6;
        Stop();
        collision_limit = 1;
        collision = kHitContact;
        preserve_speed = false;
        fantasy_hit_locked = 1;
        break;
    case 550:
    case 551:
        skill_index = 10;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        preserve_speed = false;
        fantasy_hit_locked = 1;
        break;
    case 560:
    case 561:
        speed.x = 0;
        speed.y = 0;
        skill_index = 3;
        gravity.y = 0;
        collision_limit = 1;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        if (skill_levels[3] >= 4 && action == 560) {
            strike_immunity = 2;
        }
        break;
    case 565:
    case 566:
        speed.x = 0;
        speed.y = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        gravity.y = 0;
        action_data[2] = 0;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        skill_index = 7;
        collision_limit = 1;
        charging = 1;
        break;
    case 570:
    case 571:
    case 572:
    case 573:
        skill_index = 11;
        Stop();
        collision = kNoContact;
        fantasy_hit_locked = 1;
        charging = 1;
        break;

    // Spell cards
    case 600:
    case 601:
    case 602:
    case 605:
    case 606:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 604:
        collision = kHitContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 607:
    case 657:
        action_values[0] = 0;
        collision = kNoContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 608:
    case 658:
        action_data[2] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 609:
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[4] = 0;
        collision = kHitContact;
        Stop();
        UseSpell(*this);
        fantasy_hit_locked = 1;
        break;
    case 610:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        UseSpell(*this);
        fantasy_hit_locked = 1;
        break;
    case 612:
        Stop();
        collision = kNoContact;
        preserve_speed = false;
        collision_limit = 5;
        fantasy_hit_locked = 1;
        break;
    case 614:
        speed.x = 0;
        speed.y = 0;
        action_data[0] = 0;
        collision = kNoContact;
        gravity.y = 0;
        fantasy_hit_locked = 0;
        break;
    case 616:
        Stop();
        action_values[0] = 0;
        collision_limit = 5;
        collision = kNoContact;
        preserve_speed = false;
        fantasy_hit_locked = 1;
        break;
    case 619:
        Stop();
        action_values[0] = 0;
        fantasy_time = 0;
        fantasy_hits = 0;
        preserve_speed = false;
        collision = kNoContact;
        fantasy_hit_locked = 0;
        break;
    case 650:
    case 651:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        fantasy_hit_locked = 1;
        gravity.y = 0.25f;
        break;
    case 669:
        action_data[2] = 0;
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        fantasy_hit_locked = 1;
        break;
    case 695:
    case 696:
    case 697:
    case 698:
        fantasy_hit_locked = 0;
        // Fall through.
    default:
        InitializeCommonAction();
        break;

    // Story actions
    case 710:
    case 711:
    case 730:
    case 731:
    case 740:
        Stop();
        action_data[0] = 0;
        break;
    case 720:
    case 721:
        Stop();
        break;
    case 760:
        Stop();
        action_data[0] = 0;
        ShowStoryCard(-1);
        story_card_captured = true;
        SetSpellBackground(6, -1);
        RestoreHealth();
        PlayCommonSound(23);
        break;
    case kStoryEntrance:
        action_data[0] = 0;
        break;
    case kStoryAppearance:
        Stop();
        speed.x = 12;
        speed.y = 0;
        action_data[0] = 0;
        gravity.y = 0.5f;
        break;
    }
}
