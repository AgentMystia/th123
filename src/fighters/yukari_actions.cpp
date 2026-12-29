#include "fighters/yukari.h"
#include "fighters/action_start.h"
#include "battle/hit_motion.h"

namespace {

__forceinline void ResetSkillShot(Yukari& fighter) {
    fighter.action_data[1] = 0;
    fighter.action_data[3] = 0;
    fighter.action_data[0] = 0;
    fighter.unknown_7f4[0] = 1;
}

__forceinline void OpenGap(Yukari& fighter, float x) {
    fighter.Stop();
    float parameters[3];
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 0;
    fighter.action_data[0] = 0;
    fighter.Spawn(899, x, 100, fighter.direction, -1, parameters, 3);
    fighter.PlayCharacterSound(1);
}

} // namespace

void Yukari::InitializeAction() {
    using namespace action_start;
    using namespace hit_motion;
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
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case 72:
        Launch(*this, 1.3f);
        rotation.z = 0;
        break;
    case 73:
    case 88:
        Launch(*this, 0.8f);
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case 74:
    case 75:
        Launch(*this, 0.8f);
        rotation.z = 0;
        break;
    case 76:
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
        Launch(*this, 0.8f);
        center_x = 0;
        center_y = 85;
        center.x = center_x;
        center.y = center_y;
        rotation.z = 0;
        break;
    case 78:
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
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        // The round reset clears the one-shot flag for object 999.
        if (!unknown_890) {
            unknown_890 = 1;
            Spawn(999, position.x, position.y, direction, 1, 0, 0);
        }
        CreateEffect(58, position.x, 0, direction, -1);
        rotation.z = 0;
        break;
    case 145:
        speed.x = -10;
        speed.y = 14;
        gravity.y = 0.5f;
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case kFlight:
    case kAlternateFlight:
        Reset();
        speed.x = 0;
        speed.y = 0;
        action_data[3] = 0;
        gravity.y = 0.6f;
        center.x = 0;
        center.y = 115;
        action_values[0] = 10;
        action_values[4] = 0;
        break;

    // Normal attacks
    case 300:
    case 330:
        // These attacks consume their first animation tick on entry.
        if (!frame_time && !frame) {
            if (!preserve_speed) {
                Stop();
            }
            collision_limit = 1;
            collision = kNoContact;
        }
        if (preserve_speed) {
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
                preserve_speed = false;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (!frame_time && frame == 3) {
            PlayCommonSound(27);
            preserve_speed = false;
        }
        break;
    case 301:
    case 303:
    case 320:
        GroundAttack(*this, 1);
        break;
    case 302:
        GroundAttack(*this, 1);
        unknown_7f4[0] = 1;
        break;
    case 304:
        speed.y = 0;
        collision_limit = 1;
        gravity.y = 0;
        collision = kNoContact;
        Stop();
        preserve_speed = false;
        unknown_7f4[0] = 1;
        break;
    case 305:
        speed.x = 10;
        collision = kNoContact;
        preserve_speed = false;
        action_data[4] = 0;
        collision_limit = 1;
        break;
    case 306:
    case 307:
    case 309:
        SingleHit(*this);
        break;
    case 308:
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        break;
    case 310:
        speed.x = 15;
        gravity.y = 0.5f;
        action_data[0] = 0;
        collision = kNoContact;
        center.x = 0;
        collision_limit = 3;
        center.y = 105;
        break;
    case 321:
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 322:
        Stop();
        collision_limit = 1;
        collision = kNoContact;
        break;

    // Ranged attacks
    case 400:
    case 401:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        unknown_7f4[0] = 1;
        break;
    case 402:
        collision = kNoContact;
        Stop();
        action_values[1] = 0;
        ResetCounters(*this);
        break;
    case 404:
    case 405:
        gravity.y = 0;
        collision = kNoContact;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        Slow(*this, 0.2f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 406:
        action_values[1] = 0;
        collision = kNoContact;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        gravity.y = 0;
        Slow(*this, 0.1f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 408:
    case 418:
        speed.x = 12.5f;
        speed.y = 0;
        gravity.y = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 410:
    case 411:
    case 412:
        collision = kNoContact;
        Stop();
        action_data[1] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 414:
    case 415:
    case 416:
        Slow(*this, 0.25f);
        collision = kNoContact;
        action_data[1] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;

    // Skills
    case 500:
    case 501:
    case 502:
    case 503:
        skill_index = 0;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 505:
    case 506:
        skill_index = 4;
        collision = kHitContact;
        Stop();
        ResetSkillShot(*this);
        break;
    case 510:
    case 511:
        skill_index = 8;
        collision = kHitContact;
        Stop();
        ResetSkillShot(*this);
        break;
    case 512:
    case 513:
        skill_index = 8;
        gravity.y = 0;
        collision = kHitContact;
        Slow(*this, 0.1f);
        ResetSkillShot(*this);
        break;
    case 520:
        skill_index = 1;
        action_data[0] = 0;
        collision_limit = 4;
        if (skill_levels[1] >= 3) {
            collision_limit = 5;
        }
        collision = kNoContact;
        Stop();
        break;
    case 521:
        action_data[0] = 0;
        collision = kNoContact;
        skill_index = 1;
        collision_limit = 4;
        Stop();
        break;
    case 522:
    case 523:
        skill_index = 1;
        collision = kNoContact;
        Slow(*this, 0.25f);
        break;
    case 525:
    case 526:
        skill_index = 5;
        action_data[0] = 0;
        collision_limit = 0;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        break;
    case 527:
    case 528:
        skill_index = 5;
        collision_limit = 0;
        collision = kHitContact;
        gravity.y = 0.025f;
        Slow(*this, 0.1f);
        action_data[0] = 0;
        unknown_7f4[0] = 1;
        break;
    case 530:
    case 531:
        skill_index = 9;
        collision_limit = 0;
        collision = kHitContact;
        Stop();
        unknown_7f4[0] = 1;
        action_data[0] = 0;
        break;
    case 540:
    case 541:
    case 542:
    case 543:
        skill_index = 2;
        Stop();
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 545:
    case 546:
        unknown_7f4[0] = 1;
        skill_index = 6;
        Stop();
        collision_limit = 1;
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 547:
    case 548:
        unknown_7f4[0] = 1;
        skill_index = 6;
        Stop();
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 550:
    case 551:
        skill_index = 10;
        Stop();
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 552:
    case 553:
        skill_index = 10;
        gravity.y = 0;
        Slow(*this, 0.1f);
        collision = kHitContact;
        preserve_speed = false;
        break;
    case 560:
    case 561:
        skill_index = 3;
        Stop();
        action_values[1] = 0;
        collision_limit = 0;
        collision = kNoContact;
        action_data[0] = 0;
        break;
    case 562:
    case 563:
        skill_index = 3;
        Stop();
        action_values[1] = 0;
        collision_limit = 0;
        collision = kNoContact;
        action_data[0] = 0;
        break;
    case 565:
    case 566:
        skill_index = 7;
        Stop();
        action_values[0] = 10;
        center.x = 0;
        action_data[0] = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 10;
        unknown_7f4[0] = 1;
        center.y = 135;
        break;
    case 570:
    case 571:
    case 572:
    case 573:
        skill_index = 11;
        Stop();
        collision_limit = 0;
        collision = kNoContact;
        break;

    // Spell cards
    case 600:
    case 601:
    case 602:
    case 603:
        collision = kHitContact;
        Stop();
        break;
    case 604:
    case 605:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 606:
    case 608:
    case 656:
    case 658:
        action_values[0] = 0;
        action_data[0] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        Stop();
        break;
    case 607:
    case 657:
    case 740:
    case 741:
    case 750:
        collision = kNoContact;
        Stop();
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        action_data[3] = 0;
        break;
    case 615:
        Stop();
        collision = kNoContact;
        break;

    // Story actions
    case 700:
    case 701:
        action_data[0] = 0;
        action_data[1] = 0;
        collision = kHitContact;
        Stop();
        gravity.y = 0.25f;
        break;
    case 708:
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        collision = kHitContact;
        Stop();
        break;
    case 710:
        action_data[0] = 0;
        action_data[1] = 0;
        action_data[2] = 0;
        Stop();
        break;
    case 720:
        Stop();
        action_data[0] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        collision_limit = 1;
        break;
    case 721:
        Stop();
        action_data[0] = 0;
        preserve_speed = false;
        collision = kNoContact;
        collision_limit = 10;
        break;
    case 730:
        action_data[0] = 0;
        action_data[4] = 0;
        collision = kNoContact;
        break;
    case kStoryEntrance:
        OpenGap(*this, 360);
        break;
    case kStoryAppearance:
        OpenGap(*this, 920);
        break;
    default:
        InitializeCommonAction();
        break;
    }
}
