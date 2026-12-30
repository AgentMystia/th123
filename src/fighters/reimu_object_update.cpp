#include "fighters/reimu.h"

#include "fighters/reimu_object_motion.h"
#include "fighters/reimu_object_skills.h"
#include "fighters/reimu_object_spells.h"
#include "fighters/reimu_object_story.h"

namespace {

using namespace reimu_objects;

// The second type of needle slows on block and keeps going until it has
// exhausted its hits. Both types spin away on a lost clash.
__forceinline void Needle(Object& object, bool pierce) {
    if (FirstTick(object)) {
        object.SetTrail(993, 4, 30, 1, kBlendAdd);
        object.action_data[0] = 0;
    }
    object.rotation.z = object.parameters[0];
    object.SetVelocity(object.parameters[0], 35);
    object.CheckGraze(10);
    if ((pierce && object.collision == AttackObject::kBlocked) ||
        object.collision == AttackObject::kHitContact || object.collision == AttackObject::kObjectHit) {
        object.SetVelocity(object.parameters[0], 2);
        if (++object.action_data[0] > 3) {
            object.action_data[0] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    if ((object.collision == AttackObject::kBlocked || object.collision == AttackObject::kClashLost) &&
        (!pierce || object.collision_limit <= 0)) {
        object.SetSequence(2);
        object.collision_limit = 0;
        object.ClearTrail();
        object.speed.x = 8 - (RandomU32() % 20) * 0.1f;
        object.speed.y = (RandomU32() % 25) * 0.1f + 5;
    }
}

} // namespace

void ReimuObject::Update() {
    using namespace reimu_objects;
    switch (action) {
    case 800:
        if (!CanUpdateShot(*this)) {
            return;
        }
        if (Entered(*this, 0)) {
            SetTrail(993, 10, 10, 1, kBlendAdd);
            collision_limit = 1;
            action_data[0] = 0;
        }
        if (Entered(*this, 1)) {
            scale.y = scale.x = 2;
        }
        if (sequence == 0) {
            ++action_data[0];
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1] + action_data[0] * 0.2f);
        }
        if (sequence < 2) {
            Move(*this);
        }
        if (sequence == 1) {
            scale.x += 0.1f;
            scale.y *= 0.65f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.x += 0.4f;
            scale.y += 0.4f;
            if (channels.alpha >= 25) {
                channels.alpha -= 25;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
        }
        if (collision && sequence == 0) {
            speed.x = 0;
            speed.y = 0;
            ClearTrail();
            NextSequence();
            float spark[] = {-rotation.z, 0, 2};
            fighter->Spawn(800, position.x, position.y, direction, 1, spark, 3);
            return;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        FinishAt(*this, 2);
        return;

    case 801:
        if (Outside(*this, -240) || collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence < 2 && SpawnOnHit(0, 3, 8)) {
            --lifetime;
            return;
        }
        rotation.z += 18;
        switch (sequence) {
        case 0:
            ExpandSeal(*this);
            break;
        case 1:
            parameters[1] += 0.35f;
            if (parameters[3] == 0) {
                action_data[4] = 1;
            }
            if (!action_data[4]) {
                TurnTowardOpponent(0, 2.5f, 100);
                if (sequence_time % 5 == 0) {
                    // The initializer also reads the charge flag in slot three.
#ifdef TH123_MATCH_RETAIL_LAYOUT
                    const int count = 3;
#else
                    const int count = 4;
#endif
                    float spark[count] = {rotation.z, 0, 3};
                    Spawn(801, position.x, position.y, direction, 1, spark, count);
                }
            } else {
                TurnTowardOpponent(0, 0.5f, 100);
            }
            StartMotion(*this);
            if (collision) {
                parameters[1] = 2;
                ++action_data[2];
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                if (CheckGraze(10)) {
                    SetSequence(2);
                    return;
                }
                if (!collision) {
                    action_data[2] = 0;
                }
                if (!collision_limit) {
                    SetSequence(2);
                    return;
                }
                if (action_data[2] > 5) {
                    action_data[2] = 0;
                    collision = kNoContact;
                }
            }
            if (sequence_time > 60) {
                NextSequence();
            }
            break;
        case 2:
            speed.x = 0;
            speed.y = 0;
            GrowFlash(*this, 10, 0.15f);
            break;
        case 3:
            speed.x = 0;
            speed.y = 0;
            GrowFlash(*this, 15, 0.1f);
            break;
        }
        Move(*this);
        FinishAt(*this, 2);
        return;

    case 804:
        if (Canceled(*this)) {
            return;
        }
        if (sequence < 2 && SpawnOnHit(0, 0, 5)) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            Needle(*this, false);
        }
        if (sequence == 1) {
            Needle(*this, true);
        }
        if (sequence == 2) {
            speed.y -= 0.25f;
            if (position.y + speed.y < 0) {
                speed.y = -speed.y;
            }
            rotation.z += 40;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
        }
        if (sequence < 2) {
            Move(*this);
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        FinishAt(*this, 2);
        return;

    case 807:
        if (sequence == 0 && SpawnOnHit(0, 3, 10)) {
            --lifetime;
            return;
        }
        if (sequence == 1 && SpawnOnHit(0, 0, 0)) {
            --lifetime;
            return;
        }
        if (sequence == 0 || sequence == 1) {
            rotation.z += 10;
            if (CheckGraze(20)) {
                collision_limit = 0;
            }
            if (sequence_time >= 10 || !collision_limit) {
                collision_limit = 0;
                speed.x = 1.5f;
                if (!Fade(*this, 15)) {
                    return;
                }
                collision_limit = 0;
            }
        }
        position.x += direction * speed.x;
        AdvanceLifetime(*this);
        return;

    case 808:
        if (sequence == 0) {
            if (SpawnOnHit(1, 2, 5)) {
                --lifetime;
                return;
            }
            speed.y = 5;
            rotation.z += 5;
            CheckGraze(0);
            if (sequence_time == 5 && position.y < 960) {
                float ring[] = {0, 0, 0};
                Spawn(808, position.x, position.y + 80, direction, 1, ring, 3);
                ring[2] = 1;
                Spawn(808, position.x, position.y + 80, direction, 1, ring, 3);
            }
            if (sequence_time > 10) {
                if (!Fade(*this, 15)) {
                    return;
                }
                collision_limit = 0;
            }
        }
        if (sequence == 1) {
            speed.y = 3;
            rotation.z += 5;
            if (sequence_time > 10) {
                if (channels.alpha > 15) {
                    channels.alpha -= 15;
                } else {
                    --lifetime;
                    return;
                }
                collision_limit = 0;
            }
        }
        position.y += speed.y;
        AdvanceLifetime(*this);
        return;

    case 810:
        if (Outside(*this, -240) || collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence < 3 && SpawnOnHit(0, 2, 8)) {
            --lifetime;
            return;
        }
        rotation.z += 18;
        if (sequence == 0) {
            ExpandSeal(*this);
        }
        if (sequence == 1) {
            parameters[1] -= 1.5f;
            if (parameters[1] <= 0) {
                parameters[1] = 0;
                if (++action_data[0] > 15) {
                    fighter->PlayCharacterSound(26);
                    NextSequence();
                    return;
                }
            }
            if (!HomingContact(*this)) {
                return;
            }
        }
        if (sequence == 2) {
            parameters[1] += 0.75f;
            TurnTowardOpponent(0, 2, 100);
            if (sequence_time % 5 == 0) {
                SealShadow(*this, 810, 4);
            }
            if (!HomingContact(*this)) {
                return;
            }
            if (sequence_time > 60 || collision_limit <= 0) {
                NextSequence();
            }
        }
        if (sequence == 3) {
            speed.x = 0;
            speed.y = 0;
            GrowFlash(*this, 10, 0.15f);
        }
        if (sequence == 4) {
            speed.x = 0;
            speed.y = 0;
            GrowFlash(*this, 15, 0.1f);
        }
        Move(*this);
        FinishAt(*this, 2);
        return;

    case 811:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            if (Entered(*this, 0)) {
                SetTrail(990, 20, 10, 1, kBlendAdd);
            }
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1] * action_values[0]);
            if (CheckGraze(15)) {
                collision_limit = 0;
            }
            if (CheckCancel(1)) {
                collision_limit = 0;
            }
            if (collision) {
                if (!action_data[0]) {
                    FanImpact(*this);
                }
                if (collision_limit > 0) {
                    action_values[0] = 0.1f;
                }
                if (++action_data[0] >= 3) {
                    action_data[0] = 0;
                    action_values[0] = 0.5f;
                    collision = kNoContact;
                }
            } else {
                action_values[0] += 0.5f;
                if (action_values[0] >= 1) {
                    action_values[0] = 1;
                }
            }
            if (sequence_time % 4 == 0) {
                float spark[] = {rotation.z, 5, 5};
                Spawn(811, position.x + RandomRange(32) - 16, position.y + RandomRange(32) - 16,
                      direction, 1, spark, 3);
            }
            if (!collision_limit) {
                ClearTrail();
                SetSequence(2);
                scale.y = 2;
                return;
            }
            Move(*this);
        }
        if (sequence == 1) {
            if (linked_parent) {
                rotation.z = linked_parent->parameters[0];
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence == 2) {
                    --lifetime;
                    return;
                }
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            parameters[1] -= 1.5f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            StartMotion(*this);
            Move(*this);
            scale.x += 0.01f;
            scale.y *= 0.85f;
            if (scale.y < 0.02f) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            scale.y = scale.x += 0.1f;
            if (channels.alpha < 30) {
                --lifetime;
                return;
            }
            channels.alpha -= 30;
            channels.green -= 30;
        }
        if (sequence == 4) {
            if (channels.green >= 40) {
                channels.green -= 40;
            } else {
                channels.green = 0;
                if (channels.alpha < 40) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 40;
            }
        }
        if (sequence == 5) {
            StartMotion(*this);
            Move(*this);
            scale.x += 0.02f;
            scale.y *= 0.95f;
            if (!Fade(*this, 10)) {
                return;
            }
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        FinishAt(*this, 2);
        return;

    case 812:
        if (Outside(*this, -240) || collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 1 && SpawnOnHit(0, 2, 8)) {
            --lifetime;
            return;
        }
        if (sequence == 2 && SpawnOnHit(0, 0, 4)) {
            --lifetime;
            return;
        }
        rotation.z += 18;
        switch (sequence) {
        case 0:
            ExpandSeal(*this);
            Move(*this);
            break;
        case 1:
            parameters[1] -= 1.5f;
            if (parameters[1] <= 0) {
                parameters[1] = 0;
                ++action_data[0];
                if (sequence_time % 3 == 0) {
                    SealShadow(*this, 812, 3);
                }
                if (action_data[0] > 3) {
                    SplitSeal(*this);
                    return;
                }
            }
            StartMotion(*this);
            CheckGraze(GrazeLimit(*this, 8));
            if (collision) {
                SetSequence(3);
                return;
            }
            Move(*this);
            break;
        case 2:
            parameters[1] += 0.75f;
            if (sequence_time % 5 == 0) {
                SealShadow(*this, 812, 4);
            }
            StartMotion(*this);
            speed.x += Cos(parameters[3]) * action_values[0];
            speed.y += Sin(parameters[3]) * action_values[0];
            action_values[0] -= 0.25f;
            if (action_values[0] < 0) {
                action_values[0] = 0;
            }
            if (collision) {
                SetSequence(3);
                return;
            }
            Move(*this);
            break;
        case 3:
        case 4:
            GrowFlash(*this, 25, 0.1f);
            break;
        }
        FinishAt(*this, 2);
        return;

    case 815:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 && sequence_time == 15) {
            PlaceBarrier(*this, 4);
            fighter->PlayCharacterSound(5);
            --lifetime;
            return;
        }
        if (sequence == 1) {
            scale.x += Cos(sequence_time * 3.0f) * 0.1f;
            scale.y += Cos(sequence_time * 3.0f) * 0.1f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
        }
        if (sequence == 2 && sequence_time == 15) {
            SetSequence(1);
            return;
        }
        if (sequence == 0 || sequence == 2) {
            StartMotion(*this);
            position.x += direction * speed.x;
            position.y -= speed.y;
        }
        {
            const int duration = BarrierDuration(*this);
            if ((sequence == 3 && (sequence_time > duration || !collision_limit)) || sequence == 4) {
                collision_limit = 0;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    channels.alpha = 0;
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 3) {
            if (SpawnOnHit(1, 5, 10)) {
                --lifetime;
                return;
            }
            if (CheckGraze(10) || (fighter->action >= 520 && fighter->action <= 524 &&
                                   fighter->sequence == 0)) {
                collision_limit = 0;
            }
            if (collision_limit > 0) {
                CheckCancel(3);
                if (collision == kClashLost || collision == kClashWon) {
                    collision = kNoContact;
                }
                RefreshContact(*this);
            }
        }
        if (sequence == 4 && sequence_time == 5) {
            PlaceBarrier(*this, 3);
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        FinishAt(*this, 2);
        return;

    case 816:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!HorizontalPanel(*this)) {
                return;
            }
            break;
        case 4:
            if (!VerticalPanel(*this)) {
                return;
            }
            break;
        case 2:
        case 6:
            scale.x += 0.02f;
            scale.y += 0.02f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
            break;
        case 3:
        case 7:
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.green -= 10;
                channels.red -= 10;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
            break;
        case 8:
            rotation.z += 2;
            if (!action_data[0]) {
                Reveal(*this, 20);
                if (fighter->action == 527 || fighter->action == 528) {
                    if (fighter->sequence <= 2) {
                        position.x = fighter->position.x;
                        position.y = fighter->position.y;
                    } else {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 4)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 8)) {
            --lifetime;
        }
        return;

    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (sequence_time >= 30 && TriggerTrap(*this)) {
                return;
            }
            if (ExpireTrap(*this)) {
                return;
            }
            break;
        case 1:
            scale.x += 0.5f;
            scale.y += 0.5f;
            if (channels.red >= 20) {
                channels.green -= 20;
                channels.red -= 20;
            } else {
                if (!DrainAlpha(*this, 20)) {
                    return;
                }
                channels.red = 0;
                channels.green = 0;
            }
            break;
        case 2:
            scale.y = scale.x = ObjectSetup::RandomStep(100, 0.01f) + 1;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (linked_parent->sequence != 0 && linked_parent->sequence != 9) {
                --lifetime;
                return;
            }
            break;
        // The sparks, pillar and fading flash share one animation step.
        // All phases then test for entry into sequences 1 and 2.
        case 3:
            if (Entered(*this, 3)) {
                SetTrail(992, 4, 60, 1, kBlendAdd);
            }
            parameters[0] += RandomRange(360) - 180;
            parameters[1] = static_cast<float>(RandomRange(60) + 40);
            StartMotion(*this);
            SetTrailAlpha(static_cast<unsigned char>(action_values[0]));
            if (action_values[0] >= 5) {
                action_values[0] -= 5;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            goto advanceFlash;
        case 4:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            TrapPillar(*this);
            goto advanceFlash;
        case 6:
        case 7:
            scale.y = scale.x = ObjectSetup::RandomStep(10, 0.01f) + 1;
            if (sequence_time >= 40) {
                action_data[0] = 1;
                if (sequence_time < 55) {
                    break;
                }
                if (!DrainAlpha(*this, 20)) {
                    return;
                }
                channels.green -= 20;
                channels.red -= 20;
            advanceFlash:
                AdvanceLifetime(*this);
                goto finishTrap;
            }
            if (sequence_time % 10 == 0) {
                if (sequence_time <= 20) {
                    fighter->PlayCharacterSound(16);
                }
                float glow[] = {0, 0, 1};
                fighter->Spawn(817, position.x, position.y, direction, -1, glow, 3);
            }
            break;
        case 8:
            parameters[1] *= 0.9f;
            rotation.z = action_values[1] + rotation.z;
            action_values[1] *= 0.98f;
            StartMotion(*this);
            if (channels.red >= static_cast<char>(action_values[0])) {
                channels.green -= static_cast<char>(action_values[0]);
                channels.red -= static_cast<char>(action_values[0]);
            } else {
                if (channels.alpha >= static_cast<char>(action_values[0])) {
                    channels.alpha -= static_cast<char>(action_values[0]);
                } else {
                    --lifetime;
                    return;
                }
                channels.red = 0;
                channels.green = 0;
            }
            Move(*this);
            break;
        case 9:
            if (speed.x > 0) {
                speed.x -= 0.5f;
                if (speed.x < 0) {
                    speed.x = 0;
                }
            } else if (TriggerTrap(*this)) {
                return;
            }
            if (ExpireTrap(*this)) {
                return;
            }
            position.x += direction * speed.x;
            break;
        }
        AdvanceLifetime(*this);
    finishTrap:
        if (Entered(*this, 1)) {
            --lifetime;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 820:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action != 541 && fighter->action != 542) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 3 && fighter->sequence != 4) {
                SetSequence(2);
                return;
            }
            FollowFighter(*this);
            break;
        case 3:
            if (fighter->action != 540 && fighter->action != 542) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 3) {
                --lifetime;
                return;
            }
            FollowFighter(*this);
            break;
        }
        FinishAt(*this, 3);
        return;

    case 821:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 && SpawnOnHit(0, 0, 3)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 0)) {
            SetTrail(993, 4, 5, 1, kBlendAdd);
            collision_limit = 1;
            action_data[0] = 0;
        }
        if (Entered(*this, 1)) {
            scale.y = scale.x = 2;
        }
        if (sequence == 0) {
            rotation.z = parameters[0];
            StartMotion(*this);
            CheckGraze(3);
            if (collision_limit <= 0 && collision != kHitContact) {
                BounceNeedle(*this, true);
                return;
            }
            if (position.y <= 0) {
                BounceNeedle(*this, false);
                return;
            }
        }
        if (sequence <= 1) {
            Move(*this);
        }
        if (sequence == 1) {
            speed.y -= 0.25f;
            rotation.z += 35;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.x += 0.02f;
            scale.y += 0.02f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            rotation.z -= 35;
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            if ((fighter->action != 530 && fighter->action != 531) ||
                (fighter->sequence == 3 && fighter->frame >= 4)) {
                --lifetime;
                return;
            }
            if (fighter->sequence >= 4) {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            rotation.z += 10;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        FinishAt(*this, 2);
        return;

    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0) {
                ShatterOrb(*this);
                return;
            }
            if (frame == 0) {
                parameters[1] *= 0.85f;
                if (parameters[1] < 0.5f) {
                    parameters[1] = 0.5f;
                }
                if (sequence_time >= 15) {
                    collision_limit = 0;
                }
                if (sequence_time >= parameters[3]) {
                    ReleaseOrb(*this);
                    return;
                }
                StartMotion(*this);
            }
            if (frame == 1) {
                if (!frame_time) {
                    SetTrail(992, 10, 10, 1, kBlendAdd);
                }
                if (collision) {
                    ShatterOrb(*this);
                    return;
                }
                TurnTowardOpponent(0, 0.1f, 100);
                rotation.z = parameters[0];
                parameters[1] += 1.5f;
                StartMotion(*this);
                if (position.x > kStageWidth + 100 || position.x < -100 ||
                    position.y < -400 || position.y > 1080) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            rotation.z = linked_parent->rotation.z;
            scale.y = scale.x = Sin(sequence_time * 10.0f) * 0.1f + 1;
            Reveal(*this, 50);
            break;
        case 2:
            scale.y = scale.x -= 0.05f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x += 0.1f;
            rotation.z = action_values[0] + rotation.z;
            if (!frame_time) {
                OrbDebris(*this);
            }
            if (action_values[0] > 0) {
                action_values[0] -= 0.1f;
                if (action_values[0] < 0.1f) {
                    action_values[0] = 0.1f;
                }
            }
            if (action_values[0] < 0) {
                action_values[0] += 0.1f;
                if (action_values[0] > -0.1f) {
                    action_values[0] = -0.1f;
                }
            }
            if (channels.red < 15) {
                --lifetime;
                return;
            }
            channels.red -= 15;
            channels.green -= 15;
            channels.alpha -= 15;
            speed.y += 0.1f;
            break;
        case 5:
        case 6:
            scale.x *= 0.99f;
            scale.y += 0.005f;
            if (channels.alpha < 4) {
                --lifetime;
                return;
            }
            channels.red -= 4;
            channels.green -= 4;
            channels.alpha -= 4;
            speed.y -= 0.1f;
            // The horizontal component governs the vertical reset.
            if (speed.x < 1) {
                speed.y = 1;
            }
            break;
        }
        Move(*this);
        FinishAt(*this, 2);
        return;

    case 825:
        if (sequence == 0) {
            if (!IsKick(*this)) {
                --lifetime;
                return;
            }
            FollowFighter(*this);
        }
        if (sequence == 1 && fighter->action != 614 && fighter->action != 565 &&
            fighter->action != 566) {
            --lifetime;
            return;
        }
        if (!IsKick(*this) || fighter->hit_stop) {
            return;
        }
        if (sequence == 1) {
            rotation.z = parameters[0];
            SetVelocity(parameters[0], 35);
            scale.x += 0.1f;
            scale.y *= 0.85f;
        }
        FinishAt(*this, 1);
        return;

    case 826:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action != 565 && fighter->action != 566) {
                --lifetime;
                return;
            }
            if (fighter->sequence > 1) {
                SetSequence(2);
                return;
            }
            FollowFighter(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 827:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 2:
            CheckGraze(fighter->skill_levels[11] * 3 + 7);
            if (collision == kGrazed) {
                NextSequence();
                return;
            }
            if (collision && ++action_data[0] >= 7) {
                collision = kNoContact;
                action_data[0] = 0;
            }
            if (fighter->action < 570 || fighter->action > 574 || fighter->sequence != 2) {
                NextSequence();
                return;
            }
            FollowFighter(*this);
            break;
        }
        FinishAt(*this, 2);
        return;

    case 848:
        switch (sequence) {
        case 1:
            scale.y = scale.x += 0.025f;
            if (fighter->action != 302) {
                --lifetime;
                return;
            }
            if (!fighter->frame) {
                --lifetime;
                return;
            }
            break;
        case 3:
            rotation.z += 6;
            if (!action_data[0]) {
                if (sequence_time % 3 == 0) {
                    SealShadow(*this, 848, 4);
                }
                if (fighter->action != 306) {
                    action_data[0] = 1;
                    return;
                }
                if (!fighter->sequence && !fighter->frame) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->sequence == 2) {
                    action_data[0] = 1;
                    return;
                }
                FollowSource(150, 65);
            } else {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            rotation.z -= 5;
            scale.y = scale.x += 0.05f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (fighter->action != 308) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 6)) {
            --lifetime;
        }
        return;

    case 850:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 2) {
            CheckGraze(0);
            if (collision && frame < 2) {
                OrbImpact(*this, false);
                return;
            }
            if (frame == 0) {
                TurnTowardOpponent(0, action_values[0] + 1, 100);
                IncreaseTurn(*this, 2.5f);
                action_data[1] += 15;
                GrowOrb(*this, false);
                OrbSpeed(*this);
            }
            if (frame == 1) {
                action_data[1] += 75;
                TurnTowardOpponent(0, 2, 100);
                OrbSpeed(*this);
            }
            if (frame == 2 && !ShrinkOrb(*this)) {
                return;
            }
            OrbSpeed(*this);
        }
        if (sequence >= 3 && sequence <= 5) {
            CheckGraze(0);
            CheckCancel(2);
            if (collision && frame < 2) {
                OrbImpact(*this, true);
                return;
            }
            if (frame == 0) {
                parameters[1] -= 0.6f;
                if (parameters[1] <= 0) {
                    parameters[1] = 0;
                    TurnTowardOpponent(0, 180, 100);
                    scale.y = scale.x = 1;
                    NextFrame();
                    return;
                }
                GrowOrb(*this, true);
                StartMotion(*this);
            }
            if (frame == 1) {
                IncreaseTurn(*this, 2);
                parameters[1] += 1.5f;
                action_data[1] += 75;
                TurnTowardOpponent(0, action_values[0], 100);
                StartMotion(*this);
            }
            if (frame == 2 && !ShrinkOrb(*this)) {
                return;
            }
        }
        Move(*this);
        rotation.z += 10;
        if (position.x > kStageWidth + 200 || position.x < -200 ||
            position.y > 1580 || position.y < -640) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 851:
        if (!Shield(*this, 851, 604, 60)) {
            return;
        }
        if (sequence == 2) {
            Pulse(*this, 0.05f);
            if (channels.alpha > 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 852: {
        if (fighter->action == 609) {
            position.x = fighter->position.x + direction * 228;
            position.y = fighter->position.y + 93;
        }
        if (sequence < 2) {
            // Release on a late sequence, interruption or the final contact.
            if ((fighter->action == 609 && fighter->sequence > 1) ||
                fighter->action != 609 || !collision_limit) {
                fighter->action_data[4] = 1;
                scale.y = scale.x = 3;
                SetSequence(2);
                return;
            }
            if (sequence_time % 10 == 0) {
                float spark[] = {0, 0, 3};
                Spawn(852, position.x, position.y, direction, 1, spark, 3);
            }
        }
        rotation.z -= 2;
        CheckGraze(0);
        ResetAfterHit(*this);
        if (sequence == 2) {
            scale.x *= 0.8f;
            scale.y *= 0.8f;
            if (!DrainAlpha(*this, 15)) {
                return;
            }
        }
        if (sequence == 3) {
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (!DrainAlpha(*this, 20)) {
                return;
            }
        }
        FinishAt(*this, 3);
        return;
    }

    case 853:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        CheckGraze(0);
        if (!frame_time && frame == 1) {
            collision = kNoContact;
            SetTrail(static_cast<short>(993 - sequence), 40, 15, 1, kBlendAdd);
        }
        if (collision && frame < 2) {
            OrbImpact(*this, false);
            return;
        }
        if (!Pursue(*this)) {
            return;
        }
        if (position.x > kStageWidth + 400 || position.x < -400 ||
            position.y > 1480 || position.y < -520) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 854:
        if (sequence == 0) {
            scale.x += 0.125f;
            if (scale.x > 1) {
                scale.x = 1;
            }
            scale.y = scale.x;
        }
        CheckGraze(0);
        CheckCancel(2);
        if (sequence == 1) {
            channels.red = channels.green = 192 - static_cast<char>(Cos(sequence_time * 3.0f) * -63);
            scale.y = scale.x = 1;
            ResetAfterHit(*this);
            if (collision_limit <= 0 || sequence_time >= 300 || fighter->IsHit()) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            Pulse(*this, 0.025f);
            if (!FadeBlue(*this, 20)) {
                return;
            }
        }
        if (sequence == 3) {
            scale.x += 0.4f;
            scale.y += 0.4f;
            if (!FadeBlue(*this, 30)) {
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 855:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (collision == kGrazed) {
            collision = kNoContact;
        }
        action_data[3] += 5;
        if (action_data[3] > 90) {
            action_data[3] = 90;
        }
        scale.y = Sin(static_cast<float>(action_data[3]));
        scale.x = 4 - Sin(static_cast<float>(action_data[3])) * 3;
        if (!action_data[0]) {
            speed.x = 1.5f;
            speed.y = 0;
            if (sequence_time > 10) {
                scale.y = scale.x = 1;
                action_data[2] = 0;
                action_data[1] = 0;
                action_data[0] = 1;
            }
        }
        if (action_data[0] == 1) {
            collision_limit = 1;
            if (collision == kGrazed) {
                collision = kNoContact;
            }
            if (collision && ++action_data[2] > 10) {
                action_data[2] = 0;
                collision = kNoContact;
            }
            if (++action_data[1] > 300) {
                action_data[0] = 2;
            }
        }
        if (action_data[0] == 2) {
            collision_limit = 0;
            if (!DimBlue(*this, 8)) {
                return;
            }
        }
        Move(*this);
        if (position.x > kStageWidth + 200 || position.x < -200 ||
            position.y > 1280 || position.y < -320) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 856:
        if (!Shield(*this, 856, 606, 120)) {
            return;
        }
        if (sequence == 2) {
            Pulse(*this, 0.05f);
            if (channels.alpha > 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 857:
        switch (sequence) {
        case 0:
        case 1:
            if (sequence_time % 4 == 0) {
                rotation.z = static_cast<float>(RandomRange(360));
            }
            if (!action_data[0]) {
                parameters[1] *= 0.85f;
                if (sequence_time >= 15) {
                    action_data[0] = 1;
                    if (parameters[1] > 2) {
                        parameters[1] = 2;
                    }
                    sequence_time = 0;
                }
            }
            if (action_data[0] == 1 && sequence_time >= 60) {
                action_data[0] = 2;
            }
            if (!BandCorner(*this)) {
                return;
            }
            break;
        case 3:
            if (!Band(*this, false)) {
                return;
            }
            break;
        }
        AdvanceBand(*this);
        return;

    case 858:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        CheckGraze(0);
        if (collision == kClashLost) {
            collision_limit = 0;
        }
        if (sequence == 0) {
            if (FirstTick(*this)) {
                SetVelocity(parameters[0], 15);
            }
            speed.y -= 0.5f;
            if (IsLanding()) {
                ++action_data[0];
                ClearTrail();
                speed.y *= -0.7f;
                if (speed.y > 17.5f) {
                    speed.y = 17.5f;
                }
                collision = kNoContact;
                if (action_data[0] >= 2 && !frame) {
                    SetFrame(1);
                    collision_limit = 0;
                    sequence_time = 0;
                    return;
                }
                SetTrail(992, 60, 20, 1, kBlendAdd);
            }
            if ((position.x > kStageWidth - 20 && direction == 1) ||
                (position.x < 20 && direction == -1)) {
                direction = -direction;
                collision = kNoContact;
            }
            if (!frame && !collision_limit) {
                NextFrame();
                sequence_time = 0;
                ClearTrail();
            }
            if (frame == 1 && sequence_time >= 0) {
                scale.x *= 0.95f;
                scale.y *= 0.95f;
                if (!DrainAlpha(*this, 10)) {
                    return;
                }
            }
            Move(*this);
            rotation.z += 10;
        }
        if (sequence == 1 && !DimBlue(*this, 12)) {
            return;
        }
        if (sequence == 2) {
            scale.x += 0.25f;
            scale.y += 0.25f;
            if (!DimBlue(*this, 20)) {
                return;
            }
        }
        if (!OutsideSpell(*this)) {
            AdvanceLifetime(*this);
            if (!sequence && !frame_time && frame == 1) {
                ClearTrail();
            }
        } else {
            --lifetime;
        }
        return;

    case 859:
        if (Entered(*this, 0)) {
            collision_limit = 99;
            action_data[0] = 0;
        }
        if (sequence == 0) {
            speed.x = 0;
            speed.y = 0;
        }
        if (sequence == 1) {
            speed.x += 0.05f;
        }
        if (collision == kGrazed) {
            ++collision_limit;
            collision = kNoContact;
        }
        if (collision && ++action_data[0] > 5) {
            action_data[0] = 0;
            collision = kNoContact;
        }
        rotation.z -= 1;
        Move(*this);
        if (position.x > kStageWidth + 400 || position.x < -400) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 866:
        if (collision && ++action_data[1] > 15) {
            action_data[1] = 0;
            collision = kNoContact;
        }
        if (sequence <= 1) {
            switch (action_data[0]) {
            case 0:
                Descent(*this);
                break;
            case 1:
                if (!DimBlue(*this, 10)) {
                    return;
                }
                break;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x += 0.01f;
            StartMotion(*this);
            parameters[1] -= 1.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 869:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!FantasyMarker(*this)) {
                return;
            }
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            channels.alpha = MarkerIntensity(*this);
            channels.red = MarkerIntensity(*this);
            channels.green = MarkerIntensity(*this);
            break;
        case 2:
            scale.y = scale.x += 0.15f;
            if (!DrainAlpha(*this, 15)) {
                return;
            }
            channels.green -= 15;
            channels.red -= 15;
            break;
        case 3:
            CheckGraze(0);
            Move(*this);
            if (Outside(*this, -200)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x += 0.5f;
            if (!DrainAlpha(*this, 10)) {
                return;
            }
            break;
        case 5:
            rotation.z = action_values[0] + rotation.z;
            action_values[0] *= 0.95f;
            scale.x += 0.15f;
            scale.y *= 0.97f;
            if (sequence_time < 15) {
                --lifetime;
                return;
            }
            if (!DrainAlpha(*this, 15)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 890:
        scale.y = scale.x = Sin(static_cast<float>(sequence_time * 6)) * 2 + 1;
        if (!DrainAlpha(*this, 25)) {
            return;
        }
        FinishAt(*this, 1);
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 891:
        rotation.z = parameters[0];
        StartMotion(*this);
        scale.x += 0.1f;
        scale.y *= 0.8f;
        if (!DrainAlpha(*this, 10)) {
            return;
        }
        Move(*this);
        FinishAt(*this, 1);
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 900:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->IsHit() || hp < 0) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                parameters[0] -= action_values[0] * 2;
                if (sequence_time >= static_cast<int>(parameters[3])) {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                parameters[1] *= 0.99f;
                if (parameters[1] <= 1) {
                    ReleaseSeal(*this);
                    return;
                }
                parameters[0] += action_values[0];
            }
            rotation.z = parameters[0];
            StartMotion(*this);
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (sequence_time % 5 == 0) {
                float args[] = {0, 0, 4};
                Spawn(900, position.x, position.y, direction, -1, args, 3);
            }
            break;
        case 2:
        case 5:
        case 6:
            if (!action_data[2]) {
                CheckGraze(10);
                if (collision == kClashLost || collision == kClashWon || collision == kGrazed) {
                    action_data[2] = 1;
                    collision_limit = 0;
                }
                if (collision && ++action_data[1] >= 3) {
                    action_data[1] = 0;
                    collision = kNoContact;
                }
                if (!collision_limit || fighter->IsHit() || sequence_time >= action_data[0]) {
                    action_data[2] = 1;
                    collision_limit = 0;
                    return;
                }
            } else {
                scale.y = scale.x += 0.1f;
                if (!DrainAlpha(*this, 20)) {
                    return;
                }
                channels.green -= 20;
                channels.red -= 20;
            }
            break;
        case 3:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.9f;
            break;
        case 4:
            scale.y = scale.x *= 0.96f;
            if (!DrainAlpha(*this, 10)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 901:
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            rotation.z += 5;
            CheckGraze(0);
            if (sequence_time == 4 && position.y < 960 && position.y > -200 &&
                position.x < kStageWidth + 200 && position.x > -200) {
                RisingRings(*this);
            }
            if (!FadeRing(*this)) {
                return;
            }
            break;
        case 1:
            speed.y = 3;
            rotation.z += 5;
            if (!FadeRing(*this)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 910:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            CheckGraze(0);
            if (!frame_time && frame == 1) {
                collision = kNoContact;
                SetTrail(static_cast<short>(993 - sequence), 40, 15, 1, kBlendAdd);
            }
            if (frame < 2) {
                if (fighter->IsHit()) {
                    collision_limit = 0;
                    OrbImpact(*this, false, false);
                }
                if (collision) {
                    collision_limit = 0;
                    OrbImpact(*this, false);
                    return;
                }
            }
            if (!Pursue(*this)) {
                return;
            }
            if (position.x > kStageWidth + 400 || position.x < -400 ||
                position.y > 1480 || position.y < -520) {
                --lifetime;
                return;
            }
            break;
        case 3:
        case 4:
        case 5:
            Spin(*this);
            if (!action_data[0]) {
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                    return;
                }
                SealOrbit(*this);
                RotateSeal(*this);
                parameters[1] = 200 - Cos(static_cast<float>(sequence_time)) * 200;
                if (sequence_time >= 90) {
                    parameters[1] = 200;
                    SetSequence(sequence + 6);
                    return;
                }
            }
            if (action_data[0] == 1) {
                --lifetime;
                return;
            }
            break;
        case 6:
        case 7:
        case 8:
            Spin(*this);
            if (!action_data[0]) {
                RotateSeal(*this);
                parameters[3] += 1;
                if (parameters[3] >= 60) {
                    parameters[3] = 180;
                    SetSequence(sequence + 3);
                    collision_limit = 0;
                    collision = kNoContact;
                    return;
                }
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                    return;
                }
                SealOrbit(*this);
                CheckGraze(0);
                CheckCancel(0);
                if (collision && ++action_data[1] >= 5) {
                    action_data[1] = 0;
                    collision = kNoContact;
                    collision_limit = 1;
                }
                if (fighter->action == 720 && fighter->sequence == 2) {
                    ReleaseOrbVolley(*this, 6);
                    return;
                }
            }
            if (action_data[0] == 1) {
                --lifetime;
                return;
            }
            break;
        case 9:
        case 10:
        case 11:
            Spin(*this);
            if (!action_data[0]) {
                RotateSeal(*this);
                parameters[3] -= 1;
                if (parameters[3] <= 0) {
                    SealBurst(*this);
                    return;
                }
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                    return;
                }
                if (hp < -SealResistance()) {
                    fighter->accumulated_damage += action_data[4];
                    --lifetime;
                    return;
                }
                SealOrbit(*this);
                if (fighter->action == 720 && fighter->sequence == 2) {
                    ReleaseOrbVolley(*this, 9);
                    return;
                }
            }
            if (action_data[0] == 1) {
                --lifetime;
                return;
            }
            break;
        case 12:
        case 13:
        case 14:
            scale.y = scale.x += parameters[1];
            parameters[1] -= 0.05f;
            if (parameters[1] < 0.01f) {
                parameters[1] = 0.01f;
            }
            if (!DrainAlpha(*this, 10)) {
                return;
            }
            break;
        case 15:
        case 16:
        case 17:
            if (!action_data[0]) {
                if (g_Difficulty == 2) {
                    CheckGraze(5);
                }
                if (g_Difficulty == 3) {
                    CheckGraze(0);
                }
                if (collision_limit <= 0 || sequence_time >= 180 || fighter->IsHit()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                    speed.x *= 0.25f;
                    speed.y *= 0.25f;
                }
            } else if (!DrainAlpha(*this, 20)) {
                return;
            }
            Move(*this);
            break;
        }
        FinishAt(*this, 1);
        if (Entered(*this, 2)) {
            --lifetime;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 920:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            Spin(*this);
            if (!action_data[0]) {
                SpreadBand(*this);
            }
            if (action_data[0] == 1 && sequence_time >= static_cast<int>(parameters[3])) {
                action_data[0] = 2;
            }
            if (!BandCorner(*this)) {
                return;
            }
            break;
        case 3:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!Band(*this, true)) {
                return;
            }
            break;
        }
        AdvanceBand(*this);
        return;

    case 921:
        if (sequence == 0 && !DrainAlpha(*this, 10)) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 922:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            StartMotion(*this);
            if (!action_data[0]) {
                if (collision_limit <= 0 || sequence_time >= action_data[1]) {
                    collision_limit = 0;
                    action_data[0] = 1;
                    parameters[1] = 1;
                }
            } else if (!DrainAlpha(*this, 10)) {
                return;
            }
            Move(*this);
            if (position.x > kStageWidth || position.x < -40 ||
                position.y > 960 || position.y < -200) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 930:
        switch (sequence) {
        case 0:
        case 1: {
            GrazeBarrier(*this);
            short resistance;
            if (!BarrierLimit(resistance)) {
                --lifetime;
                return;
            }
            if (collision_limit > 0 && hp >= -resistance) {
                if (!action_data[0]) {
                    if (fighter->action != 740) {
                        EndBarrier(*this);
                        SetSequence(2);
                        return;
                    }
                    AlignBarrier(*this);
                    if (fighter->sequence == 3 && fighter->frame == 8) {
                        LaunchBarrier(*this);
                        return;
                    }
                }
                if (action_data[0] == 1 && fighter->IsHit()) {
                    EndBarrier(*this);
                    SetSequence(2);
                    return;
                }
            } else {
                if (hp < -resistance) {
                    fighter->accumulated_damage += 200;
                    --lifetime;
                    return;
                }
                SetSequence(2);
                return;
            }
            break;
        }
        case 2:
            scale.y = scale.x *= 0.97f;
            speed.x = 0;
            speed.y = 0;
            if (!DrainAlpha(*this, 10)) {
                return;
            }
            break;
        case 3: {
            GrazeBarrier(*this);
            short resistance;
            if (!BarrierLimit(resistance)) {
                --lifetime;
                return;
            }
            if (collision_limit > 0 && hp >= -resistance) {
                if (fighter->IsHit()) {
                    EndBarrier(*this);
                    SetSequence(2);
                    return;
                }
            } else {
                if (hp < -resistance) {
                    fighter->accumulated_damage += 200;
                    --lifetime;
                    return;
                }
                SetSequence(2);
                return;
            }
            break;
        }
        }
        AdvanceBarrier(*this);
        return;

    case 931:
    case 932:
    case 933:
        switch (sequence) {
        case 0:
        case 1:
            GrazeBarrier(*this);
            if (!action_data[0]) {
                if (fighter->action != 740) {
                    EndBarrier(*this);
                    return;
                }
                AlignBarrier(*this);
                if (fighter->sequence == 3 && fighter->frame == 8) {
                    fighter->PlayCharacterSound(13);
                    action_data[0] = 1;
                    TurnTowardOpponent(0, 180, 100);
                    SetVelocity(parameters[0], 2);
                    return;
                }
            }
            if (action_data[0] == 1 && fighter->IsHit()) {
                EndBarrier(*this);
                return;
            }
            if (action_data[0] == 2) {
                collision_limit = 0;
                scale.y = scale.x *= 0.98f;
                if (!DrainAlpha(*this, 10)) {
                    return;
                }
            }
            break;
        }
        AdvanceBarrier(*this);
        return;

    case 951:
        channels.alpha = fighter->channels.alpha;
        if (sequence == 0 || sequence == 3) {
            position.y = fighter->position.y;
        } else {
            position.y = fighter->GroundHeight();
        }
        position.x = fighter->position.x;
        fighter->entrance_effect_spawned = 1;
        if (fighter->action <= 49 || (fighter->action >= 200 && fighter->action <= 700)) {
            EndOrnament(*this);
            return;
        }
        if (fighter->sequence == 9 && fighter->action == 780) {
            EndOrnament(*this);
            return;
        }
        if (fighter->sequence == 0 && fighter->frame == 0 &&
            ((fighter->action >= 70 && fighter->action <= 88) || fighter->action == 181 ||
             fighter->action == 180 || fighter->action == 145 || fighter->action == 149)) {
            EndOrnament(*this);
            return;
        }
        if (fighter->sequence == 0 && fighter->frame == 0 &&
            fighter->action >= 100 && fighter->action <= 111) {
            EndOrnament(*this);
            return;
        }
        if (sequence == 0 && (fighter->action == 96 || fighter->action == 97) &&
            fighter->sequence == 3) {
            NextSequence();
            rotation.z = 0;
            return;
        }
        if (sequence == 0 && fighter->action == 780 && fighter->sequence == 4) {
            NextSequence();
            rotation.z = 0;
            return;
        }
        if (sequence == 1 &&
            (fighter->action == 199 || fighter->action == 198 || fighter->action == 197 ||
             fighter->action == 796 || fighter->action == 771) &&
            fighter->sequence == 0 && fighter->frame == 3) {
            NextSequence();
            return;
        }
        if (sequence == 1 && fighter->action == 780 && fighter->sequence == 8) {
            NextSequence();
            return;
        }
        if (sequence == 1 && fighter->action == 788 && fighter->sequence == 7) {
            NextSequence();
            return;
        }
        if (sequence == 3 &&
            (fighter->action == 199 || fighter->action == 198 || fighter->action == 197 ||
             fighter->action == 796) && fighter->sequence == 2) {
            EndOrnament(*this);
            return;
        }
        if (sequence == 3 && fighter->action == 780 && fighter->sequence == 9) {
            EndOrnament(*this);
            return;
        }
        if (sequence == 3 && fighter->action == 788 && fighter->sequence == 7 &&
            fighter->frame >= 7) {
            EndOrnament(*this);
            return;
        }
        if (sequence == 0 || sequence == 3) {
            rotation.z -= 35;
        }
        if (sequence == 1 && frame == 4) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 970:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.98f;
            rotation.z += action_values[0];
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (channels.alpha <= 240) {
                    channels.alpha += 15;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
                Gather(*this);
            }
            if (action_data[0] == 1) {
                ++action_data[1];
                Gather(*this);
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                Gather(*this);
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 971:
        switch (sequence) {
        case 0:
            speed.x *= 0.995f;
            speed.y += 0.25f;
            scale.y = scale.x += 0.01f;
            if (sequence_time >= 20 && !DrainAlpha(*this, 5)) {
                return;
            }
            break;
        case 1:
            parameters[1] *= 0.99f;
            scale.y = scale.x += 0.02f;
            StartMotion(*this);
            if (!DrainAlpha(*this, 5)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;

    case 998:
        rotation.z += 5;
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                GuardPoint(*this, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                GuardPoint(*this, 94);
            }
            if (fighter->action == 158) {
                GuardPoint(*this, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1) {
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 999:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            fighter->position.x = position.x;
            if (position.x > kStageWidth + 200 || position.x < -200) {
                --lifetime;
                return;
            }
            if (sequence >= 1) {
                speed.y -= gravity.y;
            }
            break;
        case 4:
            speed.y -= 0.35f;
            if (position.y + speed.y <= GroundHeight()) {
                fighter->unknown_86c[0] = 1;
                position.y = GroundHeight();
                speed.x = 0;
                speed.y = 0;
                gravity.y = 0;
                SetSequence(5);
                return;
            }
            break;
        case 6:
            if (fighter->unknown_86c[1] == 1) {
                NextSequence();
                direction = 1;
                return;
            }
            break;
        case 7:
        case 8:
            if (sequence >= 8) {
                speed.y -= gravity.y;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            LaunchEntrance(*this);
        }
        if (Entered(*this, 8)) {
            LaunchEntrance(*this);
        }
        return;

    default:
        UpdateCommonAction();
        return;
    }
}
