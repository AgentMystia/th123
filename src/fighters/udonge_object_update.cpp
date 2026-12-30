#include "fighters/udonge.h"

#include "core/math.h"
#include "fighters/udonge_object_motion.h"
#include "fighters/udonge_object_skills.h"
#include "fighters/udonge_object_spells.h"
#include "fighters/udonge_object_story.h"

void UdongeObject::Update() {
    using namespace udonge_objects;

    float& gravity_y = gravity.y;
    // Slot 0 drives growth in expanding shots and spin in the cloud effect.
    float& change = action_values[0];
    float& altitude = position.y;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            Slow(*this, 0.5f, 3);
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            CheckCancel(2);
            if (sequence_time <= 120 && !collision) {
                Move(*this);
                break;
            }
            for (int i = 0; i < 5; ++i) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = static_cast<float>(RandomRange(15) + 10);
                args[2] = 2;
                Spawn(800, position.x, altitude, direction, 1, args, 3);
            }
            --lifetime;
            return;
        case 1:
            scale.x -= 0.1f;
            scale.y -= 0.1f;
            break;
        case 2:
            scale.x -= 0.01f;
            scale.y -= 0.01f;
            if (scale.x < 0.5f || sequence_time > 10) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (scale.x <= 0 || channels.alpha <= 0) {
                --lifetime;
                return;
            }
            Slow(*this, 1.25f, 1);
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowBullet(*this);
            break;
        case 4:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            Slow(*this, 0.5f, 3);
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            CheckCancel(2);
            if (sequence_time <= 120 && !collision) {
                Move(*this);
                break;
            }
            for (int i = 0; i < 5; ++i) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = static_cast<float>(RandomRange(15) + 10);
                args[2] = 2;
                Spawn(800, position.x, position.y, direction, 1, args, 3);
            }
            --lifetime;
            return;
        }
        FinishShot(*this);
        return;

    case 801:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        // Both launch paths test entry into sequence zero for the trail.
        // The heavier shot in sequences 7 and 9 keeps the same test.
        if (!sequence || sequence == 8) {
            if (Entered(*this, 0)) {
                SetTrail(991, 15.0f, 10, 1, kBlendAdd);
            }
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            parameters[1] += 0.75f;
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            if (sequence_time % 4 == 0) {
                float ring[] = {rotation.z, 0, 3};
                MissilePiece(*this, ring);
            }
            Move(*this);
            CheckGraze(0);
            if (collision || sequence_time >= 30) {
                Detonate(*this, false);
                --lifetime;
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -300) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1 || sequence == 10 || sequence == 11 || sequence == 12) {
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            Blast(*this, 801);
            if (frame == 1) {
                scale.x -= 0.1f;
                scale.y -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
        }
        if (sequence == 2) {
            scale.x += change;
            action_values[0] *= 0.85f;
            if (action_values[0] <= 0.02f) {
                action_values[0] = 0.02f;
            }
            scale.y = scale.x;
            if (sequence_time >= 10) {
                if (channels.alpha >= 8) {
                    channels.alpha -= 8;
                } else {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 3) {
            scale.x += 0.04f;
            scale.y += 0.04f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (channels.alpha >= 40) {
                channels.alpha -= 40;
                channels.blue -= 40;
                channels.green -= 40;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            rotation.z += action_values[0];
            action_values[0] *= 0.9f;
            scale.y = scale.x += action_values[1];
            action_values[1] *= 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 6) {
            rotation.z -= action_values[0];
            action_values[0] *= 0.95f;
            scale.y = scale.x += action_values[1];
            action_values[1] *= 0.85f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 7 || sequence == 9) {
            if (Entered(*this, 0)) {
                SetTrail(991, 20.0f, 15, 1, kBlendAdd);
            }
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            parameters[1] += 0.75f;
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            if (sequence_time % 4 == 0) {
                float ring[] = {rotation.z, 0, 3};
                MissilePiece(*this, ring);
            }
            Move(*this);
            CheckGraze(0);
            if (collision || sequence_time >= 30) {
                Detonate(*this, true);
                --lifetime;
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -300) {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 802:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 1 || sequence == 4 || sequence == 5) {
            if (fighter->action > 49 && fighter->action < 150) {
                ScatterLine(*this);
                --lifetime;
                return;
            }
            if (fighter->action == 412) {
                position.x = fighter->position.x + fighter->direction * parameters[0];
                position.y = fighter->position.y;
                CheckGraze(0);
                if ((sequence == 1 || sequence == 5) && sequence_time >= 15) {
                    NextSequence();
                    return;
                }
            } else {
                if (sequence <= 1) {
                    SetSequence(2);
                    return;
                } else {
                    SetSequence(6);
                }
                return;
            }
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            TurnTowardOpponent(0, 0.4f, 100);
            rotation.z = parameters[0];
            if (!sequence_time || sequence_time == 5 || sequence_time == 10) {
                float args[] = {parameters[0], 0, 4};
                Spawn(810, position.x, position.y, direction, 1, args, 3);
            }
            Exhaust(*this, 810, 3);
            parameters[1] += 0.5f;
            ObjectSetup::StartMotion(*this);
            Move(*this);
            CheckGraze(0);
            if (collision || sequence_time >= 179) {
                SeekerBurst(*this);
                --lifetime;
                return;
            }
            break;
        case 1:
        case 8:
            if (!Blast(*this, 810)) {
                return;
            }
            break;
        case 2:
            if (!BlastSpark(*this, 0.5f, 15)) {
                return;
            }
            break;
        case 3:
            if (!TailGlow(*this, true)) {
                return;
            }
            break;
        case 4:
            if (!TailGlow(*this, false)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.5f;
            if (sequence_time >= 2) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (!BlastRing(*this, false)) {
                return;
            }
            break;
        case 7:
            if (!BlastRing(*this, true)) {
                return;
            }
            break;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        FinishShot(*this);
        if (Entered(*this, 8)) {
            --lifetime;
        }
        return;

    case 811:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            Slow(*this, 0.4f, 2);
            Move(*this);
            CheckGraze(0);
            Exhaust(*this, 811, 5);
            if (sequence_time >= 30 || collision) {
                SplitCluster(*this);
                --lifetime;
                return;
            }
            break;
        case 1:
        case 6:
            scale.y = scale.x *= 0.99f;
            if (frame >= 1) {
                if (!Fade(*this, 10)) {
                    return;
                }
                channels.green -= 10;
                channels.blue -= 10;
            }
            break;
        case 2:
            scale.x += 0.3f;
            scale.y += 0.3f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 3:
            if (!TailGlow(*this, false)) {
                return;
            }
            break;
        case 4:
            scale.y = scale.x *= 0.5f;
            if (sequence_time >= 4) {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (!TailGlow(*this, true)) {
                return;
            }
            break;
        case 7:
            parameters[1] *= 0.9f;
            if (parameters[1] < 0) {
                parameters[1] = 0;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            parameters[3] -= 1;
            if (parameters[3] <= 0) {
                ClusterBurst(*this);
                --lifetime;
                return;
            }
            break;
        case 8:
        case 10:
        case 11:
            if (!Blast(*this, 811)) {
                return;
            }
            break;
        case 9:
            if (!BlastSpark(*this, 1, 5)) {
                return;
            }
            break;
        }
        if (position.x > kStageWidth + 100 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            --lifetime;
        }
        return;

    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!Mine(*this)) {
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            speed.y -= 0.5f;
            rotation.z = -Atan2(speed.y, speed.x);
            if (position.y + speed.y <= GroundHeight() || collision) {
                fighter->PlayCharacterSound(2);
                MineBurst(*this, 3, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            if (!frame) {
                MinePulse(*this);
            }
            if (frame == 1) {
                scale.x -= 0.1f;
                scale.y -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!frame) {
                MinePulse(*this);
            }
            if (frame == 1) {
                scale.y = scale.x *= 0.99f;
                if (!Fade(*this, 8)) {
                    return;
                }
                channels.blue -= 8;
                channels.green -= 8;
            }
            break;
        case 4:
            rotation.z += 10;
            scale.y = scale.x += 0.25f;
            if (channels.alpha > 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.5f;
            if (sequence_time >= 2) {
                --lifetime;
                return;
            }
            break;
        case 6:
            scale.x += 0.2f;
            scale.y += 0.2f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 7:
            Slow(*this, 0.5f, 1);
            Move(*this);
            scale.x += 0.05f;
            scale.x = scale.y;
            if (channels.alpha > 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > kStageWidth + 100 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            --lifetime;
        }
        return;

    case 815:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 7) {
            if (fighter->action == 520) {
                Aim(*this, 60, 108);
            }
            if (fighter->action == 521) {
                Aim(*this, 20, 145);
            }
        }
        if (sequence <= 1 || sequence == 4 || sequence == 5) {
            if (fighter->action > 49 && fighter->action < 150) {
                Spread(*this);
                --lifetime;
                return;
            }
            rotation.z += parameters[1];
            if (fighter->action != 520 && fighter->action != 521) {
                if (sequence <= 1) {
                    SetSequence(2);
                } else {
                    SetSequence(6);
                }
                return;
            }
            CheckGraze(0);
            if (collision) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                if (++action_data[0] > 3) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            if (sequence_time >= 30 || collision_limit <= 0) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3) {
            if (linked_parent) {
                if (linked_parent->sequence == 2 || linked_parent->sequence == 6) {
                    --lifetime;
                    return;
                }
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 816:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!frame) {
                if (!Cone(*this)) {
                    return;
                }
            } else {
                goto fadeCone;
            }
            break;
        case 1:
            scale.y = scale.x = 1;
            if (collision && ++action_data[0] >= 3) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            if (sequence_time % 5 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), 0, 2};
                Spawn(816, position.x, position.y, direction, 1, args, 3);
            }
            if (collision_limit <= 0 || sequence_time >= 30 || fighter->action < 525 ||
                fighter->action > 528) {
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += 20;
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 20;
            channels.blue -= 20;
            break;
        case 3:
            if (GroundCone(*this) && fighter->sequence == 2) {
                Aim(*this, 50, 110);
            } else if (AirCone(*this) && fighter->sequence == 2) {
                Aim(*this, 50, 140);
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (GroundCone(*this) && fighter->sequence <= 1) {
                Aim(*this, 50, 110);
            }
            if (AirCone(*this) && fighter->sequence <= 1) {
                Aim(*this, 50, 140);
            }
            rotation.z = parameters[1] * fighter->cone_angle *
                         Sin(static_cast<float>(sequence_time * 3));
            goto fadeCone;
        }
        goto finishPrism;

    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (!sequence && !Prism(*this, 0)) {
            return;
        }
        if (sequence == 1 && !Prism(*this, 1)) {
            return;
        }
        if (sequence == 2) {
            ObjectSetup::StartMotion(*this);
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (!FadeRed(*this, 10)) {
                return;
            }
        }
        if (sequence == 3 && !Prism(*this, 3)) {
            return;
        }
        Move(*this);
    // The cone skips the prism movement and shares its animation tick.
    finishPrism:
        if (Advance()) {
            --lifetime;
        }
        return;

    case 820:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (fighter->action > 49 && fighter->action < 150 && sequence <= 1) {
            SetSequence(2);
            return;
        }
        if (!IllusionField(*this, 820)) {
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 821:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (fighter->action > 49 && fighter->action < 150 && sequence <= 1) {
            SetSequence(2);
            return;
        }
        if (!IllusionField(*this, 821)) {
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (!sequence) {
            if ((fighter->action != 550 && fighter->action != 551) || fighter->sequence > 1) {
                --lifetime;
                return;
            }
            FollowSource(0, 120);
            if (sequence_time % 5 == 0) {
                float args[] = {0, 0, 1};
                Spawn(822, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time % 8 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), 0, 3};
                SpawnChild(822, position.x, position.y, 1 - 2 * (RandomRange(100) > 50),
                           1, args, 3);
            }
            if (collision && ++action_data[0] >= 4) {
                action_data[0] = 0;
                collision = kNoContact;
            }
        }
        if (sequence == 1) {
            rotation.z += 10;
            scale.y = scale.x += 0.2f;
            if (!FadeRed(*this, 25)) {
                return;
            }
        }
        if (sequence == 2 && !PulseRing(*this)) {
            return;
        }
        if (sequence == 3) {
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            rotation.z += 2;
            scale.x += 0.1f;
            scale.y *= 0.95f;
        fadeCone:
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 10;
            channels.blue -= 10;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 825:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (!Clone(*this, false, false)) {
                return;
            }
            break;
        case 2:
        case 3:
            if (!Clone(*this, true, false)) {
                return;
            }
            break;
        case 4:
        case 5:
            if (!Clone(*this, false, true)) {
                return;
            }
            break;
        case 6:
        case 7:
            if (!Clone(*this, true, true)) {
                return;
            }
            break;
        case 8:
            if (!CloneBullet(*this)) {
                return;
            }
            break;
        case 9:
            if (!CloneMissile(*this)) {
                return;
            }
            break;
        case 10:
            if (!Blast(*this, 825)) {
                return;
            }
            break;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
            speed.x *= 0.2f;
            speed.y *= 0.2f;
            gravity_y = 0.05f;
        }
        if (sequence == 1 && !frame_time) {
            if (frame == 2 || frame == 5 || frame == 8 || frame == 11 ||
                frame == 14 || frame == 17 || frame == 20) {
                FireClone(*this, false);
            }
            if (EndBurst(*this, 21)) {
                return;
            }
        }
        if (sequence == 3 && !frame_time) {
            if (frame == 4 || frame == 7 || frame == 10 || frame == 13 ||
                frame == 16 || frame == 19 || frame == 22) {
                FireClone(*this, true);
            }
            if (EndBurst(*this, 23)) {
                return;
            }
        }
        if (sequence == 4 && !frame_time && frame == 4) {
            AimClone(*this, 72, 95, -10, 10);
        }
        if (sequence == 5 && action_data[4] >= 4 && sequence_time >= 4 && !action_data[1]) {
            SetSequence(4);
            ++action_data[1];
            return;
        }
        if (sequence == 6 && !frame_time && frame == 4) {
            AimClone(*this, 64, 105, 20, 50);
        }
        if (sequence == 7 && action_data[4] >= 4 && sequence_time >= 4 && !action_data[1]) {
            SetSequence(6);
            ++action_data[1];
            return;
        }
        return;

    case 826:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 3) {
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x +
                         direction * fighter->action_values[0] * Cos(parameters[0]);
            position.y = fighter->position.y +
                         direction * fighter->action_values[0] * Sin(parameters[0]);
            if (sequence == 1 && fighter->action_data[0] == 1) {
                NextSequence();
            }
            if (sequence == 2 && fighter->action_data[0] >= 20) {
                NextSequence();
                collision = kNoContact;
                collision_limit = 1;
            }
            if ((sequence == 3 && fighter->action_values[0] == 0) ||
                fighter->action < 565 || fighter->action > 568) {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            action_values[0] -= 0.1f;
            if (action_values[0] < 0.01f) {
                action_values[0] = 0.01f;
            }
            scale.y = scale.x += change;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.green -= 10;
                channels.blue -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 827:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
        case 2:
            if (!action_data[0]) {
                if (fighter->action < 570 || fighter->action > 574 || fighter->sequence != 1) {
                    action_data[0] = 1;
                    break;
                }
                position.x = fighter->position.x +
                             direction * (Cos(-parameters[0]) * fighter->action_values[0]);
                position.y = fighter->position.y +
                             Sin(-parameters[0]) * fighter->action_values[0] * 0.5f;
                if (position.x < 41) {
                    position.x = 41;
                }
                if (position.x > 1239) {
                    position.x = 1239;
                }
                if (position.y < GroundHeight()) {
                    position.y = GroundHeight();
                }
            } else if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 847:
        CopyImage(*this);
        if (!action_data[0]) {
            if (channels.alpha <= 245) {
                channels.alpha += 10;
            } else {
                channels.alpha = 255;
            }
            if (fighter->image_count <= 0) {
                action_data[0] = 2;
            }
            return;
        }
        if (action_data[0] == 1) {
            channels.alpha = fighter->channels.alpha;
            if (fighter->image_count <= 0) {
                action_data[0] = 2;
            }
            return;
        }
        if (channels.alpha >= 10) {
            channels.alpha -= 10;
        } else {
            --lifetime;
        }
        return;

    case 848:
        if (sequence <= 2) {
            speed.y = speed.x = 0;
            Dim(*this, 15);
        }
        if (sequence == 3) {
            speed.y -= 0.3f;
            Dim(*this, 15);
            Move(*this);
        }
        if (sequence == 4) {
            speed.y = speed.x = 0;
            Dim(*this, 15);
        }
        if (sequence == 5 || sequence == 6) {
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight()) {
                speed.x = speed.y = 0;
                position.y = GroundHeight();
                SetSequence(7);
                return;
            }
            Move(*this);
        }
        if (sequence >= 5 && sequence <= 7) {
            Dim(*this, 10);
            Advance();
        }
        if (sequence >= 9 && sequence <= 10) {
            if (sequence == 10) {
                Dim(*this, 10);
            }
            speed.x = parameters[1];
            Move(*this);
            Advance();
        }
        return;

    case 849:
        switch (sequence) {
        case 1:
        case 2:
            if (fighter->action != 301 && fighter->action != 321) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            if (sequence == 2) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
                    channels.green -= 12;
                    channels.blue -= 12;
                }
            }
            break;
        case 3:
        case 4:
            if (fighter->action != 307) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            if (sequence == 4) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
                    channels.green -= 12;
                    channels.blue -= 12;
                }
            }
            break;
        case 5:
        case 6:
            if (fighter->action == 305 || fighter->action == 322) {
                FollowSource(0, 0);
                if (sequence == 6) {
                    if (channels.alpha >= 12) {
                        channels.alpha -= 12;
                        channels.green -= 12;
                        channels.blue -= 12;
                    }
                    scale.y = scale.x *= 0.98f;
                }
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (fighter->action == 309) {
                FollowSource(0, 0);
                if (sequence >= 2) {
                    if (channels.alpha >= 12) {
                        channels.alpha -= 12;
                        channels.green -= 12;
                        channels.blue -= 12;
                    }
                    scale.y = scale.x *= 0.98f;
                }
            } else {
                --lifetime;
                return;
            }
            break;
        }
        if (!fighter->hit_stop && Advance()) {
            --lifetime;
        }
        return;

    case 850:
        switch (sequence) {
        case 0:
            if (!Beam(*this, false)) {
                return;
            }
            break;
        case 1:
            rotation.z += 6;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x +
                direction * (Cos(sequence_time * 6 + parameters[0]) * (sequence_time * 2) * 0.3f);
            position.y = linked_parent->position.y +
                Sin(sequence_time * 6 + parameters[0]) * (sequence_time * 2);
            scale.y = scale.x = linked_parent->scale.x;
            if (linked_parent->frame == 1) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.blue -= 10;
            } else if (sequence_time % 10 == 0) {
                float args[] = {parameters[0], 1, 2, scale.x};
                Spawn(850, position.x, position.y, direction, 1, args, 4);
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 10;
            channels.blue -= 10;
            break;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
        }
        return;

    case 852:
        switch (sequence) {
        case 0:
            rotation.z = parameters[0];
            Exhaust(*this, 852, 3);
            parameters[1] *= 0.95f;
            ObjectSetup::StartMotion(*this);
            Move(*this);
            CheckGraze(0);
            if (sequence_time >= parameters[3]) {
                TimedBurst(*this);
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!Blast(*this, 852)) {
                return;
            }
            break;
        case 2:
            if (!BlastSpark(*this, 0.5f, 15)) {
                return;
            }
            break;
        case 3:
            if (!TailGlow(*this, true, 20)) {
                return;
            }
            break;
        case 4:
            if (!TailGlow(*this, false)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.5f;
            if (sequence_time >= 2) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > kStageWidth + 100 || position.x < -100 ||
            position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            --lifetime;
        }
        return;

    case 853:
        switch (sequence) {
        case 0:
        case 3:
            if (!Beam(*this, true)) {
                return;
            }
            break;
        case 1:
            if (!BeamTrail(*this)) {
                return;
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            scale.x += 0.02f;
            scale.y += 0.02f;
            if (!FadeRed(*this, 10)) {
                return;
            }
            break;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
        }
        return;

    case 854:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 3 && fighter->action == 604) {
            Aim(*this, 20, 145);
        }
        if (sequence <= 1) {
            rotation.z += parameters[1];
            if (fighter->action != 604) {
                SetSequence(2);
                return;
            }
            if (fighter->sequence > 1) {
                SetSequence(2);
                return;
            }
            CheckGraze(0);
            if (collision && ++action_data[0] > 3) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            if (sequence_time >= 90 || collision_limit <= 0) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3) {
            if (linked_parent) {
                if (linked_parent->sequence == 2) {
                    --lifetime;
                    return;
                }
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.97f;
            if (!action_data[0]) {
                if (fighter->action == 604) {
                    Aim(*this, 35, 160);
                    if (fighter->sequence >= 2) {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else if (!Fade(*this, 25)) {
                return;
            }
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 855:
        if (sequence <= 1) {
            scale.y = scale.x += 0.8f;
            if (frame >= 2 && !FadeRed(*this, 30)) {
                return;
            }
            if (fighter->action == 605 && sequence <= 1) {
                position.x = fighter->position.x;
                position.y = fighter->position.y + 130;
            }
            CheckGraze(0);
            if (collision == kClashWon && action_data[0] < 2) {
                ++action_data[0];
                ++collision_limit;
                collision = kNoContact;
            }
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 856:
        switch (sequence) {
        case 0:
            Flicker(*this);
            CheckGraze(0);
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x *= 0.85f;
            if (sequence_time >= 10 && !FadeRed(*this, 10)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x += change;
            action_values[0] *= 0.85f;
            if (action_values[0] <= 0.01f) {
                action_values[0] = 0.01f;
            }
            if (!FadeRed(*this, 5)) {
                return;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            if (!Shards(*this, 0.25f)) {
                return;
            }
            break;
        case 7:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            if (!FadeRed(*this, 8)) {
                return;
            }
            Move(*this);
            break;
        case 8:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time < 0) {
                goto finishDrain;
            }
            if (channels.alpha > 5) {
                channels.alpha -= 5;
                goto finishDrain;
            }
            --lifetime;
            return;
        }
    // The drain occurs on entry to sequence 1, after the animation tick.
    finishDrain:
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            Drain(*this, false);
        }
        return;

    case 857:
        switch (sequence) {
        case 0:
            Flicker(*this);
            CheckGraze(0);
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x *= 0.85f;
            if (sequence_time >= 10 && !FadeRed(*this, 10)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x += change;
            action_values[0] *= 0.85f;
            if (action_values[0] <= 0.01f) {
                action_values[0] = 0.01f;
            }
            if (!FadeRed(*this, 5)) {
                return;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            if (!Shards(*this, 0.35f)) {
                return;
            }
            break;
        case 7:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            if (!FadeRed(*this, 8)) {
                return;
            }
            Move(*this);
            break;
        case 8:
            if (!FallingSpark(*this)) {
                return;
            }
            break;
        case 9:
            if (!DrainShot(*this)) {
                return;
            }
            break;
        case 10:
            scale.y = scale.x += 0.1f;
            rotation.z += 1;
            if (!DimSpark(*this, 10)) {
                return;
            }
            break;
        case 11:
            scale.y = scale.x *= 0.5f;
            if (sequence_time >= 3) {
                --lifetime;
                return;
            }
            break;
        case 12:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            Move(*this);
            scale.x += 0.01f;
            scale.y *= 0.95f;
            if (sequence_time >= 0 && !DimSpark(*this, 5)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            Drain(*this, true);
        }
        return;

    case 858:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (position.y + speed.y <= GroundHeight()) {
                float args[] = {0, 0, 1};
                Spawn(858, position.x, position.y, direction, 1, args, 3);
                args[2] = 3;
                Spawn(858, 640, -200, direction, 1, args, 3);
                fighter->PlayCharacterSound(52);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            if (sequence_time % 3 == 0) {
                float args[] = {-70.0f - RandomRange(40), RandomRange(5) + 10.0f, 2};
                Spawn(858, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time % 30 == 0) {
                fighter->PlayCharacterSound(53);
            }
            if (opponent->hp <= 0 || sequence_time >= 600) {
                --lifetime;
                return;
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x += 0.1f;
            ObjectMotion::Accumulate(rotation.z, change);
            if (!Fade(*this, 10)) {
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!PoisonCloud(*this)) {
                return;
            }
            break;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 859:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!sequence_time) {
                float args[] = {0, 0, 2};
                Spawn(859, position.x, position.y, direction, 1, args, 3);
            }
            if (!sequence_time || sequence_time == 10 || sequence_time == 20) {
                float args[] = {0, 0, 1};
                Spawn(859, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time % 5 == 0 && sequence_time >= 15) {
                float args[] = {0, 0, 3};
                Spawn(859, fighter->position.x - 100 + RandomRange(200),
                      fighter->position.y + 50 + RandomRange(200), direction, 1, args, 3);
            }
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 30) {
                channels.alpha -= 30;
            } else {
                channels.alpha = 0;
            }
            if (sequence_time >= 50) {
                --lifetime;
                return;
            }
            break;
        case 1:
            rotation.z += 5;
            scale.y = scale.x += 0.05f;
            {
                unsigned char& opacity = channels.alpha;
                if (opacity >= 10) {
                    opacity -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            scale.y = scale.x += 0.2f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x *= 0.9f;
            if (!Fade(*this, 30)) {
                return;
            }
            break;
        case 4:
            FollowSource(0, static_cast<int>(action_values[0]));
            action_values[0] += 8;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            scale.y += 0.05f;
            scale.x *= 0.995f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (sequence_time >= 2) {
                collision_limit = 0;
            }
            scale.y = scale.x *= 0.98f;
            if (channels.alpha >= 6) {
                channels.blue -= 6;
                channels.red -= 6;
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
        case 8:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 6) {
                channels.blue -= 6;
                channels.red -= 6;
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 10:
            parameters[1] *= 0.95f;
            rotation.z += action_values[0];
            action_values[0] *= 0.99f;
            scale.y = scale.x += 0.01f;
            ObjectSetup::StartMotion(*this);
            if (!FadeGreen(*this)) {
                return;
            }
            Move(*this);
            break;
        }
    // The flare and the guard effect share the animation tick after fading.
    advanceEffect:
        if (Advance()) {
            --lifetime;
        }
        return;

    case 860:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (!sequence) {
            Flicker(*this);
            if (!action_data[1] && (collision == kHitContact || collision == kArmoredHit)) {
                action_data[1] = 1;
                fighter->image_spell_time = 360;
            }
            if (fighter->action != 610 || fighter->sequence > 1) {
                --lifetime;
                return;
            }
            FollowSource(0, 120);
            if (sequence_time % 2 == 0 && sequence_time <= 20) {
                float args[] = {static_cast<float>(RandomRange(360)), 50, 1};
                Spawn(860, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time % 8 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), 0, 3};
                SpawnChild(860, position.x, position.y, 1 - 2 * (RandomRange(100) > 50),
                           1, args, 3);
            }
            if (collision && ++action_data[0] >= 4) {
                action_data[0] = 0;
                collision = kNoContact;
            }
        }
        if (sequence == 1) {
            Flicker(*this);
            scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
            parameters[0] += RandomRange(80) - 40.0f;
            parameters[1] = RandomRange(200) + 40.0f;
            ObjectSetup::StartMotion(*this);
            if (action_data[0] < 7) {
                --lifetime;
                return;
            }
            action_data[0] -= 7;
            SetTrailAlpha(static_cast<unsigned char>(action_data[0]));
            Move(*this);
        }
        if (sequence == 2) {
            scale.x += parameters[1];
            parameters[1] -= 0.05f;
            if (parameters[1] <= 0.02f) {
                parameters[1] = 0.02f;
            }
            scale.y = scale.x;
            if (!Fade(*this, 6)) {
                return;
            }
        }
        if (sequence == 3) {
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            rotation.z += 4;
            scale.x += 0.1f;
            scale.y *= 0.95f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 10;
            channels.blue -= 10;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 861:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (fighter->hp <= 0) {
            SetSequence(2);
            return;
        }
        if (!IllusionField(*this, 861)) {
            return;
        }
        if (Advance()) {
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
            if (!StoryMissile(*this)) {
                return;
            }
            break;
        case 1:
            if (!Blast(*this, 900)) {
                return;
            }
            break;
        case 2:
            if (!BlastSpark(*this, 0.5f, 15)) {
                return;
            }
            break;
        case 3:
            if (!TailGlow(*this, true, 15, 0.25f)) {
                return;
            }
            break;
        case 4:
            if (!TailGlow(*this, false)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.5f;
            if (sequence_time >= 2) {
                --lifetime;
                return;
            }
            break;
        case 6:
            rotation.z += action_values[0];
            action_values[0] *= 0.9f;
            scale.y = scale.x += action_values[1];
            action_values[1] *= 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            rotation.z -= action_values[0];
            action_values[0] *= 0.95f;
            scale.y = scale.x += action_values[1];
            action_values[1] *= 0.85f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            parameters[1] *= 0.95f;
            ObjectSetup::StartMotion(*this);
            if (!Fade(*this, 4)) {
                return;
            }
            rotation.z += action_values[0];
            action_values[0] *= 0.9f;
            scale.y = scale.x += 0.005f;
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 910:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            scale.x -= 0.1f;
            scale.y -= 0.1f;
            break;
        case 2:
            scale.x -= 0.01f;
            scale.y -= 0.01f;
            if (scale.x < 0.5f || sequence_time > 10) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (scale.x <= 0 || channels.alpha <= 0) {
                --lifetime;
                return;
            }
            Slow(*this, 1.25f, 1);
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowBullet(*this);
            break;
        case 4:
            if (!HiddenBullet(*this)) {
                return;
            }
            break;
        }
        FinishShot(*this);
        return;

    case 911:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (fighter->hp <= 0 && sequence != 2) {
            SetSequence(2);
            return;
        }
        if (!IllusionField(*this, 911)) {
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 912:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!frame) {
                if (fighter->action != 726 || fighter->sequence > 1) {
                    NextFrame();
                    return;
                }
                Aim(*this, 50, 110);
                if (parameters[1] == 0) {
                    rotation.z = fighter->cone_angle;
                } else {
                    rotation.z = -fighter->cone_angle;
                }
                scale.y = Sin(static_cast<float>(sequence_time * 10)) * 0.5f + 0.6f;
            } else {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.blue -= 10;
            }
            break;
        case 1:
            scale.y = scale.x = 1;
            if (collision && ++action_data[0] >= 3) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            if (sequence_time % 5 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), 0, 2};
                Spawn(816, position.x, position.y, direction, 1, args, 3);
            }
            if (collision_limit <= 0 || sequence_time >= 30 || fighter->action < 525 ||
                fighter->action > 528) {
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += 20;
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 20;
            channels.blue -= 20;
            break;
        case 3:
            if (GroundCone(*this) && fighter->sequence == 2) {
                Aim(*this, 50, 110);
            } else if (AirCone(*this) && fighter->sequence == 2) {
                Aim(*this, 50, 140);
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (fighter->action == 726 && fighter->sequence <= 1) {
                Aim(*this, 50, 110);
            }
            rotation.z = parameters[1] * fighter->cone_angle *
                         Sin(static_cast<float>(sequence_time * 3));
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 10;
            channels.blue -= 10;
            break;
        }
        if (Advance()) {
            --lifetime;
        }
        return;

    case 920:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (!action_data[0]) {
                speed.x -= 0.25f;
                if (speed.x < 1) {
                    speed.x = 1;
                }
                speed.y -= 0.4f;
                if (speed.y < -3) {
                    SetSequence(3);
                    return;
                }
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                }
            } else if (!DimSpark(*this, 10)) {
                return;
            }
            StopAtEdge(*this);
            Move(*this);
            break;
        case 3:
        case 4:
            if (fighter->hp <= 0) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1 && !DimSpark(*this, 10)) {
                return;
            }
            StopAtEdge(*this);
            Move(*this);
            break;
        case 11:
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        case 12:
        case 13:
            if (!action_data[0]) {
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                }
                if (sequence == 13) {
                    if (sequence_time % 5 == 0) {
                        float args[] = {action_values[0] + action_values[1], 15, 14};
                        Spawn(920, position.x + direction * 58, position.y + 110,
                              direction, 1, args, 3);
                    }
                    action_values[1] *= 0.95f;
                }
            } else if (!Fade(*this, 5)) {
                return;
            }
            StopAtEdge(*this);
            Move(*this);
            if (position.y + speed.y <= GroundHeight()) {
                speed.y = speed.x = 0;
                position.y = GroundHeight();
                SetSequence(10);
                return;
            }
            break;
        case 14:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            if (g_Difficulty == 3) {
                CheckGraze(0);
            }
            if (collision) {
                for (int i = 0; i < 2; ++i) {
                    float args[] = {static_cast<float>(RandomRange(360)),
                                    static_cast<float>(RandomRange(15) + 10), 16};
                    Spawn(920, position.x, position.y, direction, 1, args, 3);
                }
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 15:
            scale.x -= 0.1f;
            scale.y -= 0.1f;
            break;
        case 16:
            scale.x -= 0.01f;
            scale.y -= 0.01f;
            if (scale.x < 0.5f || sequence_time > 10) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (scale.x <= 0 || channels.alpha <= 0) {
                --lifetime;
                return;
            }
            Slow(*this, 1.25f, 1);
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 17:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowBullet(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 5)) {
            SetSequence(12);
            FaceOpponent(*this);
        }
        if (Entered(*this, 11) && parameters[3] == 1) {
            fighter->position.x = position.x;
            fighter->position.y = position.y;
            fighter->SetAction(Character::kStoryIdle);
            fighter->counters[2] = 60;
            --lifetime;
            return;
        }
        if (Entered(*this, 13)) {
            action_values[0] = 50.0f - RandomRange(50);
            if (g_Difficulty == 2 || g_Difficulty == 3) {
                action_values[1] = -30;
            } else {
                action_values[1] = 0;
            }
        }
        if (Entered(*this, 16)) {
            --lifetime;
        }
        return;

    case 980:
        UpdateParticles();
        if (Advance()) {
            --lifetime;
        }
        return;

    case 998:
        if (fighter->action > 153 && fighter->action < 158) {
            if (parameters[1] == 0) {
                FollowSource(30, 80);
            } else {
                FollowSource(70, 80);
            }
        }
        if (fighter->action > 149 && fighter->action < 154) {
            if (parameters[1] == 0) {
                FollowSource(20, 130);
            } else {
                FollowSource(60, 130);
            }
        }
        if (fighter->action == 158) {
            if (parameters[1] == 0) {
                FollowSource(30, 150);
            } else {
                FollowSource(70, 150);
            }
        }
        scale.x += 0.4f;
        if (scale.x > 4) {
            scale.x = 1;
        }
        scale.y = scale.x;
        if (!action_data[0] && (fighter->action < 150 || fighter->action > 158)) {
            action_data[0] = 1;
            if (parameters[1] == 0) {
                fighter->guard_effect_active = false;
            }
        }
        if (action_data[0] == 1) {
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        goto advanceEffect;

    default:
        UpdateCommonAction();
        return;
    }
}
