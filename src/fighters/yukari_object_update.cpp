#include "fighters/yukari_object_motion.h"
#include "fighters/yukari_object_skills.h"
#include "fighters/yukari_object_spells.h"
#include "fighters/yukari_object_story.h"

void YukariObject::Update() {
    using namespace yukari_objects;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (frame == 0) {
                if (SpawnOnHit(0, 0, 2)) {
                    --lifetime;
                    return;
                }
                if (collision) {
                    NextFrame();
                    speed.y = speed.x = 0;
                    return;
                }
                rotation.z = parameters[0];
                StartMotion(*this);
            }
            if (frame == 1) {
                scale.y = scale.x *= 0.85f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    channels.alpha = 0;
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
        case 2:
            if (frame == 0) {
                if (sequence_time == 5) {
                    ClearMask();
                }
                if (SpawnOnHit(0, 0, 2)) {
                    --lifetime;
                    return;
                }
                if (collision) {
                    NextFrame();
                    speed.y = speed.x = 0;
                    return;
                }
                rotation.z = parameters[0];
                StartMotion(*this);
            }
            if (frame == 1) {
                scale.y = scale.x *= 0.85f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    channels.alpha = 0;
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (fighter->action == 402 && fighter->frame <= 10) {
                FollowSource(0, 0);
            } else if (fighter->action == 406 && fighter->frame <= 11) {
                FollowSource(0, 30);
            } else if (frame <= 20) {
                SetFrame(21);
                return;
            }
            break;
        case 4:
            if (!action_data[0]) {
                scale.x = 1 - parameters[1];
                parameters[1] *= 0.9f;
                if (fighter->action != 401 && fighter->action != 405) {
                    action_data[0] = 1;
                } else if (fighter->frame >= 6) {
                    action_data[0] = 1;
                }
            } else {
                scale.x *= 0.9f;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (frame == 2) {
                NeedleVolley(*this);
                if (fighter->action == 401) {
                    if (fighter->frame >= 6) {
                        NextFrame();
                        return;
                    }
                } else if (fighter->action == 405 && fighter->frame >= 7) {
                    NextFrame();
                    return;
                }
            }
            if (fighter->action != 401 && fighter->action != 405) {
                --lifetime;
                return;
            }
            if (fighter->sequence >= 2) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (Outside(*this, 800, -120)) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        if (Entered(*this, 4)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 6)) {
            --lifetime;
        }
        return;
    case 801:
        // Keep the impact bursts in their cases. Extracting them into an
        // inline function changes x87 operand order in both lift actions.
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            if (sequence_time >= parameters[3]) {
                NextSequence();
                scale.y = scale.x = 1;
                parameters[0] -= 90;
                parameters[1] = 10;
                return;
            }
            break;
        case 1:
            BlueTrail(*this);
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            if (collision) {
                NextSequence();
                speed.y = speed.x = 0;
                float args[] = {static_cast<float>(RandomRange(360)), 0, 3};
                Spawn(801, position.x, position.y, direction, 1, args, 3);
                args[2] = 4;
                for (float i = 0; i < 8; ++i) {
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(20) + 10.0f;
                    Spawn(801, position.x, position.y, direction, 1, args, 3);
                }
                return;
            }
            ++parameters[1];
            if (parameters[1] > 30) {
                parameters[1] = 30;
            }
            StartMotion(*this);
            if (position.x > kStageWidth + 400 || position.x < -400 ||
                position.y > 1400 || position.y < -520) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.98f;
            if (sequence_time >= 10) {
                ClearTrail();
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                    channels.red -= 15;
                    channels.green -= 15;
                } else {
                    --lifetime;
                    return;
                }
            } else {
                action_values[0] -= 25;
                if (action_values[0] <= 0) {
                    action_values[0] = 0;
                }
                SetTrailAlpha(static_cast<unsigned char>(action_values[0]));
            }
            break;
        case 3:
            scale.x += 0.3f;
            scale.y += 0.3f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.red -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            parameters[1] *= 0.9f;
            StartMotion(*this);
            break;
        case 5:
            BlueTrail(*this);
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            if (sequence_time >= parameters[3]) {
                SetSequence(7);
                sequence_time = 0;
                scale.y = scale.x = 1;
                parameters[0] += 90;
                parameters[1] = 10;
                action_data[0] = 0;
                return;
            }
            break;
        case 6:
            BlueTrail(*this);
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            if (sequence_time >= parameters[3]) {
                SetSequence(8);
                sequence_time = 0;
                scale.y = scale.x = 1;
                parameters[0] -= 90;
                parameters[1] = 10;
                action_data[0] = 0;
                return;
            }
            break;
        case 7:
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            if (collision) {
                NextSequence();
                speed.y = speed.x = 0;
                float args[] = {static_cast<float>(RandomRange(360)), 0, 3};
                Spawn(801, position.x, position.y, direction, 1, args, 3);
                args[2] = 4;
                for (float i = 0; i < 8; ++i) {
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(20) + 10.0f;
                    Spawn(801, position.x, position.y, direction, 1, args, 3);
                }
                return;
            }
            if (sequence_time >= parameters[3] && !action_data[0]) {
                parameters[0] += 45;
                ++action_data[0];
            }
            ++parameters[1];
            if (parameters[1] > 30) {
                parameters[1] = 30;
            }
            StartMotion(*this);
            if (position.x > kStageWidth + 400 || position.x < -400 ||
                position.y > 1400 || position.y < -520) {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            if (collision) {
                NextSequence();
                speed.y = speed.x = 0;
                float args[] = {static_cast<float>(RandomRange(360)), 0, 3};
                Spawn(801, position.x, position.y, direction, 1, args, 3);
                args[2] = 4;
                for (float i = 0; i < 8; ++i) {
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(20) + 10.0f;
                    Spawn(801, position.x, position.y, direction, 1, args, 3);
                }
                return;
            }
            if (sequence_time >= parameters[3] && !action_data[0]) {
                action_data[0] = 1;
                parameters[0] -= 45;
            }
            ++parameters[1];
            if (parameters[1] > 30) {
                parameters[1] = 30;
            }
            StartMotion(*this);
            if (position.x > kStageWidth + 400 || position.x < -400 ||
                position.y > 1400 || position.y < -520) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (Advance()) {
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
            if (fighter->action > 49 && fighter->action < 150 && frame <= 20) {
                SetFrame(21);
                return;
            }
            DropFrame(*this);
            break;
        case 1:
        case 2:
        case 3:
            if (!frame) {
                speed.y -= 0.5f;
                if (position.y + speed.y <= GroundHeight()) {
                    DropImpact(*this);
                }
            }
            if (frame == 1) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 4:
            parameters[1] *= 0.9f;
            StartMotion(*this);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        case 5:
            if (sequence_time >= 2) {
                collision_limit = 0;
            }
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.92f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            scale.y *= 0.99f;
            scale.x += parameters[1];
            parameters[1] *= 0.9f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        if (Outside(*this, 1000, -120)) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
        }
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    case 811:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                scale.y = scale.x += action_values[0];
                action_values[0] *= 0.8f;
                if (action_values[0] <= 0.01f) {
                    action_values[0] = 0;
                }
                if (sequence_time == 2) {
                    FanVolley(*this);
                }
            } else {
                scale.x *= 0.85f;
                scale.y += 0.1f;
                if (scale.x <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
            if ((fighter->action != 505 && fighter->action != 506) ||
                (!fighter->sequence && fighter->frame >= 8) ||
                (fighter->sequence == 1 && fighter->frame >= 6)) {
                action_data[0] = 1;
            }
            break;
        case 1:
            StartMotion(*this);
            CheckGraze(0);
            if (sequence_time >= 4 && !action_data[0]) {
                if (!action_data[4]) {
                    action_data[4] = collision_limit ? 2 : 1;
                }
                collision_limit = 0;
                parameters[1] *= 0.25f;
                if (parameters[1] <= 0.01f) {
                    parameters[1] = 0;
                    collision_limit = 0;
                    action_data[0] = 1;
                    sequence_time = 0;
                }
                if (fighter->action != 505 && fighter->action != 506) {
                    action_data[0] = 1;
                    collision_limit = 0;
                    sequence_time = 0;
                }
            }
            if (action_data[0] == 1 &&
                (sequence_time >= 10 || (fighter->action != 505 && fighter->action != 506))) {
                action_data[0] = 2;
                if (sequence_time >= 10 && fighter->skill_levels[4] >= 2 && action_data[4] == 2) {
                    action_data[0] = 3;
                    collision_limit = 1;
                    collision = kNoContact;
                }
                sequence_time = 0;
            }
            if (action_data[0] == 2) {
                parameters[1] = -40;
                if (sequence_time >= 10) {
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 3) {
                if (SpawnOnHit(0, 1, 2)) {
                    --lifetime;
                    return;
                }
                SetVelocity(parameters[0], Cos(-parameters[0]) * 10 + 20);
                CheckGraze(0);
                if (collision_limit <= 0) {
                    if (channels.alpha >= 15) {
                        channels.alpha -= 15;
                    } else {
                        --lifetime;
                        return;
                    }
                }
                if (position.x > kStageWidth + 400 || position.x < -400) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        if (Advance()) {
            --lifetime;
        }
        return;
    case 812:
        switch (sequence) {
        case 0:
            rotation.z += 3;
            if (sequence_time >= 80) {
                scale.y = scale.x += 0.2f;
                if (channels.alpha >= 25) {
                    channels.alpha -= 25;
                    channels.red -= 25;
                    channels.green -= 25;
                    break;
                }
                --lifetime;
                return;
            }
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (sequence_time % 6 == 0) {
                float args[] = {rotation.z, scale.x, 3};
                Spawn(812, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time == 40 || sequence_time == 45 || sequence_time == 50 ||
                (sequence_time == 55 && fighter->skill_levels[8] >= 2) ||
                (sequence_time == 60 && fighter->skill_levels[8] >= 4)) {
                BeamLine(*this);
            }
            scale.y = scale.x = 1 - action_values[0];
            action_values[0] *= 0.9f;
            break;
        case 1:
            scale.x = 18 - action_values[0];
            scale.x *= 2;
            scale.y *= 0.95f;
            action_values[0] *= 0.8f;
            if (channels.green >= 3) {
                channels.red -= 3;
                channels.green -= 3;
            } else {
                channels.red = 0;
                channels.green = 0;
            }
            if (sequence_time == parameters[1]) {
                float args[] = {parameters[0], 80, 2};
                Spawn(812, position.x, position.y, direction, 1, args, 3);
            }
            if (scale.y <= 0.005f) {
                --lifetime;
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            scale.x += 0.75f;
            scale.y *= 0.98f;
            if (sequence_time >= 40) {
                collision_limit = 0;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.red -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 3:
            rotation.z -= 3;
            scale.y = scale.x += 0.1f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            rotation.z += 3;
            if (sequence_time >= 80) {
                scale.y = scale.x += 0.2f;
                if (channels.alpha >= 25) {
                    channels.alpha -= 25;
                    channels.red -= 25;
                    channels.green -= 25;
                    break;
                }
                --lifetime;
                return;
            }
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (sequence_time % 6 == 0) {
                float args[] = {rotation.z, scale.x, 3};
                Spawn(812, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time == 40 || sequence_time == 45 || sequence_time == 50 ||
                sequence_time == 55 ||
                (sequence_time == 60 && fighter->skill_levels[8] >= 2) ||
                (sequence_time == 65 && fighter->skill_levels[8] >= 4)) {
                BeamLine(*this);
            }
            scale.y = scale.x = 1 - action_values[0];
            action_values[0] *= 0.9f;
            break;
        case 5:
            rotation.z -= 6;
            scale.y = scale.x += 0.15f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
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
    case 815:
        if (!sequence) {
            rotation.z += 20;
            if (!action_data[0]) {
                if (fighter->action == 520 || fighter->action == 521) {
                    FollowSource(0, 135);
                    if ((fighter->action == 520 && fighter->sequence >= 2) ||
                        (fighter->action == 521 && fighter->sequence >= 2)) {
                        action_data[0] = 1;
                        return;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 1 || sequence == 2) {
            rotation.z -= 20;
            if (!action_data[0]) {
                if (fighter->action == 520 || fighter->action == 521) {
                    FollowSource(0, 135);
                    if ((fighter->action == 520 && fighter->sequence >= 2) ||
                        (fighter->action == 521 && fighter->sequence >= 2)) {
                        action_data[0] = 1;
                        return;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
        }
        if (Advance()) {
            --lifetime;
        }
        return;
    case 816:
        rotation.z += 20;
        if (sequence == 0 || sequence == 2) {
            if (fighter->action < 525 || fighter->action > 529 || fighter->sequence == 3) {
                --lifetime;
                return;
            }
            if (collision && ++action_data[0] >= 10) {
                action_data[0] = 0;
                collision = kNoContact;
                collision_limit = 1;
            }
            if (fighter->sequence == 1 || (fighter->sequence == 2 && fighter->frame <= 6)) {
                FollowSource(0, 135);
            }
            if (fighter->sequence == 2 && fighter->frame == 7) {
                ReleaseSpin(*this);
                return;
            }
        }
        if (sequence == 1 || sequence == 3) {
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            if (collision_limit <= 0 || sequence_time >= 120) {
                collision_limit = 0;
                parameters[1] *= 0.85f;
                if (!Fade(*this, 10)) {
                    return;
                }
            } else {
                parameters[1] += 0.5f;
                if (parameters[1] > 15) {
                    parameters[1] = 15;
                }
            }
            CheckGraze(0);
            if (collision) {
                SpinContact(*this);
            }
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
        }
        return;
    case 817:
        switch (sequence) {
        case 0:
            CheckGraze(0);
            break;
        case 1:
            CheckGraze(0);
            break;
        }
        if (Advance()) {
            --lifetime;
        }
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    case 820:
        if (Outside(*this, 1000, -120)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 9:
        case 10:
        case 11:
            if ((sequence <= 1 || sequence == 9 || sequence == 10) && SpawnOnHit(0, 2, 8)) {
                --lifetime;
                return;
            }
            if (sequence == 0 || sequence == 9) {
                scale.x += 0.1f;
                if (scale.x >= 1) {
                    scale.x = 1;
                    NextSequence();
                    return;
                }
            }
            if (sequence == 1 || sequence == 10) {
                if (collision == kClashWon) {
                    AbsorbShot(*this);
                }
                if (sequence_time >= (fighter->skill_levels[2] + 4) * 15) {
                    NextSequence();
                    return;
                }
            }
            if ((sequence == 2 || sequence == 11) && !CloseGap(*this)) {
                return;
            }
            break;
        case 3:
            if (action_data[0] <= 1 && SpawnOnHit(0, 2, 8)) {
                fighter->stored_shots = 0;
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                scale.x += 0.1f;
                if (scale.x >= 1) {
                    scale.x = 1;
                    action_data[0] = 1;
                    sequence_time = 0;
                    return;
                }
            }
            if (action_data[0] == 1 && sequence_time % 5 == 0) {
                if (fighter->stored_shots >= 1) {
                    ReturnShot(*this);
                } else {
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 2 && !CloseGap(*this)) {
                return;
            }
            break;
        case 4:
            // The original dispatches 4 here but checks 5 before shrinking.
            if (sequence == 5) {
                scale.x *= 0.85f;
            }
            break;
        case 7:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            AimReturnedShot(*this);
            if (!collision_limit) {
                --lifetime;
                float args[] = {0, 0, 8};
                Spawn(820, position.x, position.y, direction, 1, args, 3);
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 8:
            if (channels.alpha < 30) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.2f;
            channels.alpha -= 30;
            channels.green -= 30;
            channels.red -= 30;
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 6)) {
            --lifetime;
        }
        return;
    case 821:
        switch (sequence) {
        case 0:
            TrapGlow(*this);
            if (!fighter->skill_106_count) {
                NextSequence();
                return;
            }
            if (fighter->hp <= 0 || opponent->hp <= 0) {
                fighter->skill_106_count = 0;
                NextSequence();
                return;
            }
            TrackTraps(*this);
            if (action_data[4] >= 5 && !MergeTraps(*this)) {
                return;
            }
            break;
        case 1:
            TurnTrap(*this, 10);
            // Fall through.
        case 3:
            scale.x *= 0.85f;
            scale.y += 0.1f;
            if (scale.x <= 0.01f) {
                --lifetime;
                return;
            }
            break;
        case 2:
            CheckGraze(0);
            if (action_values[0] != 1) {
                action_values[0] = Sin(static_cast<float>(sequence_time * 15));
                if (action_values[0] == 1) {
                    collision_limit = 10;
                    sequence_time = 0;
                }
            } else {
                if (collision_limit > 0) {
                    if (sequence_time >= (fighter->skill_levels[6] + 1) * 20) {
                        fighter->skill_106_count = 0;
                        NextSequence();
                        return;
                    }
                    if (collision && ++action_data[0] >= 5) {
                        action_data[0] = 0;
                        collision = kNoContact;
                    }
                    TrapParticles(*this);
                } else {
                    fighter->skill_106_count = 0;
                    NextSequence();
                    return;
                }
            }
            scale.x = (Cos(sequence_time * 50.0f) * 0.5f + 1.5f) * action_values[0];
            scale.y = (Cos(sequence_time * 50.0f + 135) * 0.5f + 1.5f) * action_values[0];
            break;
        case 4:
            scale.y = scale.x += 0.01f;
            rotation.z += parameters[1];
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (!FadeOut(*this, 2)) {
                return;
            }
            break;
        case 5:
            if (sequence_time >= 20 && !FadeToBlue(*this, 10)) {
                return;
            }
            parameters[1] *= 0.85f;
            scale.x *= 0.9f;
            scale.y += 0.2f;
            StartMotion(*this);
            Move(*this);
            break;
        case 6:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.95f;
            rotation.z += parameters[1];
            if (!FadeOut(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 822:
        if (Outside(*this, 1000, -120)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (sequence <= 1 && !action_data[0] && fighter->IsHit()) {
                action_data[0] = 1;
                SetSequence(1);
                return;
            }
            if (!action_data[0] && !sequence) {
                scale.x += 0.1f;
                if (scale.x >= 1) {
                    OpenWatcher(*this);
                    return;
                }
            }
            if (action_data[0] == 1 && !CloseGap(*this)) {
                return;
            }
            break;
        case 2:
            if (linked_parent && !action_data[0]) {
                Brighten(*this);
                if (SpawnOnHit(0, 2, 5)) {
                    linked_parent->action_data[0] = 1;
                    --lifetime;
                    return;
                }
                if (sequence_time >= (fighter->skill_levels[10] + 2) * 90) {
                    linked_parent->action_data[0] = 1;
                    action_data[0] = 1;
                }
                if (parameters[3] == 0) {
                    if (opponent->IsHit() && !opponent->IsDown() && channels.alpha == 255) {
                        FireWatcher(*this, 822);
                        return;
                    }
                } else if (opponent->IsGuarding() && channels.alpha == 255) {
                    FireWatcher(*this, 822);
                    return;
                }
            }
            parameters[0] = -Atan2(opponent->position.y + 100 - position.y,
                                   direction * (opponent->position.x - position.x));
            if (action_data[0] >= 1) {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            Brighten(*this);
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowWatcher(*this);
            if (linked_parent->sequence == 4 || linked_parent->action_data[0] >= 1) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!action_data[0]) {
                if (sequence_time >= 12) {
                    action_data[0] = 1;
                    if (linked_parent) {
                        linked_parent->action_data[0] = 1;
                    }
                }
            } else {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (!WatcherShot(*this, 822)) {
                return;
            }
            break;
        case 6:
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            WatcherSpark(*this);
            break;
        case 7:
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            WatcherSpark(*this);
            break;
        case 8:
            scale.y = scale.x *= 0.97f;
            if (channels.alpha >= 12) {
                channels.alpha -= 12;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 825:
        switch (sequence) {
        case 0:
            if (!action_data[0] && !FollowGate(*this)) {
                return;
            }
            if (action_data[0] == 1) {
                scale.x *= 0.8f;
                if (scale.x <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            ExpandGate(*this);
            if (action_values[0] <= 0.01f || (fighter->action != 560 && fighter->action != 562)) {
                fighter->ClearMask();
                if (!Fade(*this, 5)) {
                    return;
                }
            }
            break;
        case 2:
            if (sequence_time >= 10) {
                fighter->ClearMask();
            }
            if (fighter->action != 561 && fighter->action != 563) {
                fighter->ClearMask();
                if (frame <= 20) {
                    SetFrame(21);
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 826: {
        // These aliases preserve the x87 addition order here and in 910.
        float& vertical = speed.y;
        float& offset = action_values[0];

        switch (sequence) {
        case 0:
            if (!fighter->hit_stop) {
                rotation.z += 20;
            }
            if (fighter->action < 565 || fighter->action > 569) {
                --lifetime;
                return;
            }
            if ((fighter->action == 565 && fighter->sequence == 1) ||
                (fighter->action == 566 && !fighter->frame)) {
                Overhead(*this);
                mask->position.y = GroundHeight();
            } else {
                Overhead(*this);
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (fighter->action == 565 || fighter->action == 566) {
                GroundGate(*this);
            }
            break;
        case 2:
            GroundGate(*this);
            if ((fighter->action != 565 && fighter->action != 566) ||
                (fighter->action == 565 && fighter->sequence) ||
                (fighter->action == 566 && fighter->sequence)) {
                NextSequence();
                return;
            }
            break;
        case 4:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            speed.y = -20;
            position.x = fighter->position.x;
            if (position.y <= fighter->position.y - 230) {
                --lifetime;
                return;
            }
            position.y += speed.y;
            break;
        case 6:
            if (!WaitForLift(*this)) {
                return;
            }
            break;
        case 7:
            if (!WaitForLift(*this)) {
                return;
            }
            if ((fighter->action != 565 && fighter->action != 566) ||
                (fighter->action == 565 && fighter->sequence >= 2) ||
                (fighter->action == 566 && fighter->sequence >= 2)) {
                NextSequence();
                return;
            }
            break;
        case 9:
            position.x = fighter->position.x;
            speed.y -= 0.5f;
            rotation.z -= 40;
            mask->position.y = GroundHeight();
            if (!LiftFighter(*this, offset, vertical, 1)) {
                return;
            }
            break;
        case 10:
            position.x = fighter->position.x;
            position.y = fighter->position.y + action_values[0];
            mask->position.x = position.x;
            mask->position.y = GroundHeight();
            action_values[0] += 20;
            if (action_values[0] > -115) {
                action_values[0] = -115;
            }
            if (!fighter->hit_stop) {
                rotation.z -= 40;
            }
            if (fighter->action != 566) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 1 && fighter->frame == 2) {
                NextSequence();
                speed.y = 17.5f;
            }
            break;
        case 11:
            position.x = fighter->position.x;
            mask->position.x = position.x;
            mask->position.y = GroundHeight();
            speed.y -= 0.5f;
            rotation.z -= 40;
            if (!LiftFighter(*this, offset, vertical, 1)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 4)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 9)) {
            --lifetime;
        }
        return;
    }

    case 827:
        switch (sequence) {
        case 0:
        case 1:
            // SaveLocation supplies a one-based slot in the three-entry stack.
#ifndef TH123_MATCH_RETAIL_LAYOUT
            if (!(parameters[3] >= 1 && parameters[3] <= 3)) {
                SetSequence(2);
                return;
            }
#endif
            if (fighter->skill_111_count < static_cast<short>(parameters[3])) {
                SetSequence(2);
                return;
            }
            position.x = fighter->saved_x[static_cast<int>(parameters[3]) - 1];
            position.y = fighter->saved_y[static_cast<int>(parameters[3]) - 1] + 228;
            break;
        case 3:
            if ((fighter->action == 571 || fighter->action == 573) && !fighter->sequence) {
                position.x = fighter->position.x;
                position.y = fighter->position.y;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;
    case 848:
        switch (sequence) {
        case 0:
            FollowSource(0, 0);
            if (fighter->action != 301) {
                --lifetime;
                return;
            }
            break;
        case 1:
            FollowSource(0, 0);
            if (fighter->action != 306 && fighter->action != 408) {
                --lifetime;
                return;
            }
            break;
        case 2:
            FollowSource(0, 0);
            if (fighter->action != 305 && fighter->action != 309) {
                --lifetime;
                return;
            }
            break;
        case 3:
            FollowSource(0, 0);
            if (fighter->action != 307) {
                --lifetime;
                return;
            }
            break;
        case 5:
            FollowSource(0, 0);
            if (fighter->action != 321 && fighter->action != 322) {
                --lifetime;
                return;
            }
            break;
        case 6:
            FollowSource(0, 0);
            if (fighter->action != 304 && fighter->action != 418) {
                --lifetime;
                return;
            }
            break;
        }
        if (!fighter->hit_stop && Advance()) {
            --lifetime;
            return;
        }
        if (!frame && !frame_time) {
            --lifetime;
        }
        return;
    case 849:
        switch (sequence) {
        case 0:
            speed.y -= 0.1f;
            if (sequence_time >= 60 && !Fade(*this, 10)) {
                return;
            }
            break;
        case 1:
            if (fighter->action != 201) {
                --lifetime;
                return;
            }
            speed.y -= 0.1f;
            if (position.y + speed.y <= GroundHeight()) {
                --lifetime;
                fighter->SetSequence(6);
                fighter->direction = direction;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 850:
        switch (sequence) {
        case 0:
            rotation.z -= 10;
            if (fighter->action == 600) {
                if (scale.x != 1) {
                    GrowVortex(*this);
                }
                VortexLayer(*this, 850);
                if (!HoldVortex(*this, 5)) {
                    return;
                }
            } else {
                NextSequence();
                collision_limit = 0;
            }
            break;
        case 1:
            if (!ReleaseVortex(*this)) {
                return;
            }
            break;
        case 2:
            if (!VortexSpark(*this, 3)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 851:
        // Keep the parent check before the failure branch in sequence 4.
        // Both wheels share the same two lifetime exits in the original.
        if (sequence < 3) {
            if (fighter->action >= 600 && fighter->action <= 689 && !fighter->sequence && !fighter->frame) {
                scale.y = scale.x = 1;
                rotation.z = 0;
                SetSequence(3);
                return;
            }
            if (SpawnOnHit(0, 0, 0)) {
                scale.y = scale.x = 1;
                rotation.z = 0;
                SetSequence(3);
                return;
            }
        }
        switch (sequence) {
        case 0:
            if (!LaunchWheel(*this, 601)) {
                return;
            }
            break;
        case 1:
            position.x += direction * 25;
            if (std::fabs(position.x - opponent->position.x) <= 50) {
                fighter->PlayCharacterSound(52);
                NextSequence();
                collision_limit = 15;
                WheelLayer(*this);
                return;
            }
            if (position.x > kStageWidth + 200 || position.x < -200) {
                --lifetime;
                fighter->unknown_894 = false;
            }
            break;
        case 2:
            rotation.z -= 30;
            position.x += direction;
            if (collision_limit > 0) {
                CheckGraze(0);
                if (collision && ++action_data[0] >= 4) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            } else {
                rotation.z = 0;
                NextSequence();
                return;
            }
            break;
        case 3:
            if (!CloseWheel(*this)) {
                return;
            }
            break;
        case 4:
            rotation.z -= 30;
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence != 2) {
                    --lifetime;
                    return;
                }
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            rotation.z = 0;
        }
        return;
    case 852:
        if (fighter->hp <= 0 && sequence < 2) {
            SetSequence(2);
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            Move(*this);
            TraceBoundary(*this);
            if (sequence < 2 && action_data[0] >= 5) {
                SetSequence(2);
                return;
            }
            if (sequence == 2) {
                collision_limit = 0;
                if (!FadeToBlue(*this, 6)) {
                    return;
                }
                parameters[1] *= 0.95f;
            }
            StartMotion(*this);
            rotation.z = parameters[0];
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 853:
        switch (sequence) {
        case 0:
            rotation.z -= 10;
            if (fighter->action == 603) {
                if (scale.x != 1) {
                    GrowVortex(*this);
                } else {
                    PullVortex(*this);
                }
                VortexLayer(*this, 853);
                if (!HoldVortex(*this, 7)) {
                    return;
                }
            } else {
                NextSequence();
                collision_limit = 0;
            }
            break;
        case 1:
            if (!ReleaseVortex(*this)) {
                return;
            }
            break;
        case 2:
            if (!VortexSpark(*this, 10)) {
                return;
            }
            break;
        case 3:
            if (!VortexSpark(*this, -10)) {
                return;
            }
            break;
        case 4:
            if (!VortexRing(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 854:
        if (sequence < 3) {
            if (fighter->action >= 600 && fighter->action <= 689 && !fighter->sequence && !fighter->frame) {
                scale.y = scale.x = 1;
                rotation.z = 0;
                SetSequence(3);
                return;
            }
            if (SpawnOnHit(0, 0, 0)) {
                scale.y = scale.x = 1;
                rotation.z = 0;
                SetSequence(3);
                return;
            }
        }
        switch (sequence) {
        case 0:
            if (!LaunchWheel(*this, 604)) {
                return;
            }
            break;
        case 1:
        case 2:
            BounceWheel(*this);
            if (sequence_time >= 180) {
                rotation.z = 0;
                NextSequence();
                return;
            }
            break;
        case 3:
            if (!CloseWheel(*this)) {
                return;
            }
            break;
        case 4:
            rotation.z -= 30;
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence != 2) {
                    --lifetime;
                    return;
                }
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
            WheelLayer(*this);
            sequence_time = 0;
        }
        return;
    case 855:
        if (fighter->hp <= 0 && (sequence == 0 || sequence == 3)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            StartMotion(*this);
            if (sequence_time % 2 == 0) {
                EdgeSpark(*this, 30, 2);
            }
            if (position.x >= g_Camera.right && parameters[0] == 0) {
                SplitVertical(*this, 1);
                return;
            }
            if (position.x <= g_Camera.left && parameters[0] == 180) {
                SplitVertical(*this, -1);
                return;
            }
            if (position.y >= g_Camera.top && parameters[0] == -90) {
                SplitHorizontal(*this, 2);
                return;
            }
            if (position.y <= 0 && parameters[0] == 90) {
                SplitHorizontal(*this, -2);
                return;
            }
            Move(*this);
            break;
        case 1:
            parameters[1] *= 0.98f;
            StartMotion(*this);
            scale.y = scale.x *= 0.99f;
            if (!Fade(*this, 8)) {
                return;
            }
            Move(*this);
            break;
        case 3:
            if (sequence_time >= 240) {
                --lifetime;
                return;
            }
            if (sequence_time % 5 == 0) {
                EdgeSpark(*this, 50, 3);
            }
            Move(*this);
            if (sequence_time % 5 == 0) {
                EdgeMark(*this);
            }
            TrackEdge(*this);
            break;
        case 4:
            scale.x += 0.025f;
            scale.y *= 0.95f;
            if (!Fade(*this, 15)) {
                return;
            }
            PinMark(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 856:
        switch (sequence) {
        case 0:
            DelayedGate(*this);
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 6)) {
                    return;
                }
            } else {
                StretchGate(*this);
            }
            break;
        case 1:
            if (!action_data[0]) {
                if (sequence_time >= 20) {
                    ClearMask();
                }
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                }
            } else {
                ClearMask();
                scale.y *= 0.9f;
                scale.x += 0.05f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            if (position.x > kStageWidth + 200 || position.x < -200 ||
                position.y > 1100 || position.y < -150) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.9f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 857:
        switch (sequence) {
        case 0:
            if (!SpellBeam(*this)) {
                return;
            }
            break;
        case 1:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            scale.x = 18 - action_values[0];
            scale.x *= 2;
            scale.y *= 0.95f;
            action_values[0] *= 0.8f;
            if (channels.green >= 3) {
                channels.red -= 3;
                channels.green -= 3;
            } else {
                channels.red = 0;
                channels.green = 0;
            }
            if (sequence_time == parameters[1]) {
                float args[] = {parameters[0], 80, 2};
                Spawn(857, position.x, position.y, direction, 1, args, 3);
                fighter->PlayCharacterSound(23);
            }
            if (scale.y <= 0.005f) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (fighter->hp <= 0) {
                sequence_time = 40;
                collision_limit = 0;
            }
            StartMotion(*this);
            scale.x += 0.75f;
            if (scale.x >= 36) {
                scale.x = 36;
            }
            scale.y *= 0.98f;
            if (sequence_time >= 40) {
                collision_limit = 0;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.red -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 3:
            rotation.z -= 3;
            scale.y = scale.x += 0.1f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            rotation.z -= 6;
            scale.y = scale.x += 0.15f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 858:
        if (Outside(*this, 1000, -120)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (sequence <= 1 && !action_data[0] && fighter->hp <= 0) {
                action_data[0] = 1;
                SetSequence(1);
                return;
            }
            if (!action_data[0] && !sequence) {
                scale.x += action_values[0] * 0.1f;
                if (scale.x >= action_values[0]) {
                    scale.x = action_values[0];
                    SetSequence(1);
                    float args[] = {rotation.z, 0, 2};
                    SpawnChild(858, position.x, position.y, direction, 1, args, 3);
                    return;
                }
            }
            if (action_data[0] == 1 && !CloseGap(*this)) {
                return;
            }
            break;
        case 2:
            if (linked_parent && !action_data[0]) {
                Brighten(*this);
                if (fighter->hp <= 0) {
                    linked_parent->action_data[0] = 1;
                    --lifetime;
                    return;
                }
                if (sequence_time >= 600 ||
                    ((fighter->action == 608 || fighter->action == 658) && !fighter->sequence &&
                     !fighter->frame)) {
                    linked_parent->action_data[0] = 1;
                    action_data[0] = 1;
                }
                if (opponent->IsHit() && !opponent->IsDown() && channels.alpha == 255 &&
                    fighter->time_stop <= 0 &&
                    ((fighter->action != 608 && fighter->action != 658) || fighter->sequence > 2)) {
                    FireWatcher(*this, 858);
                    return;
                }
            }
            parameters[0] = -Atan2(opponent->position.y + 100 - position.y,
                                   direction * (opponent->position.x - position.x));
            if (action_data[0] >= 1) {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            Brighten(*this);
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x +
                         Cos(-linked_parent->parameters[0]) * (scale.x * 15) * direction;
            position.y = linked_parent->position.y + Sin(-linked_parent->parameters[0]) * (scale.y * 15);
            if (linked_parent->sequence == 4 || linked_parent->action_data[0] >= 1) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!action_data[0]) {
                if (sequence_time >= 12) {
                    action_data[0] = 1;
                    if (linked_parent) {
                        linked_parent->action_data[0] = 1;
                    }
                }
            } else {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (!WatcherShot(*this, 858)) {
                return;
            }
            break;
        case 6:
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            WatcherSpark(*this);
            break;
        case 7:
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            WatcherSpark(*this);
            break;
        case 8:
            scale.y = scale.x *= 0.97f;
            if (channels.alpha >= 12) {
                channels.alpha -= 12;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 865:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                scale.y = scale.x += action_values[0];
                action_values[0] *= 0.8f;
                if (action_values[0] <= 0.01f) {
                    action_values[0] = 0;
                }
                if (sequence_time == 4) {
                    Train(*this);
                    fighter->PlayCharacterSound(55);
                    fighter->PlayCharacterSound(54);
                }
                if (sequence_time == 40) {
                    Train(*this);
                }
                if (sequence_time == 76) {
                    Train(*this);
                }
                if (sequence_time == 112) {
                    Train(*this);
                }
            } else {
                scale.x *= 0.85f;
                scale.y += 0.1f;
                if (scale.x <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
            if (fighter->action != 615 || fighter->frame >= 8) {
                action_data[0] = 1;
            }
            break;
        case 1:
            speed.x = 30;
            if (sequence_time % 60 == 0 || sequence_time % 60 == 10) {
                fighter->ShakeCamera(4);
            }
            if (position.x >= kStageWidth + 1000 || position.x < -1000) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 899:
        switch (sequence) {
        case 0:
            ExpandGate(*this);
            if (sequence_time >= 60) {
                fighter->ClearMask();
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            position.x = fighter->position.x;
            break;
        case 2:
            position.x = fighter->position.x;
            if (fighter->action != 794 || fighter->sequence == 1) {
                NextSequence();
                return;
            }
            break;
        case 4:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            speed.y -= 0.3f;
            if (speed.y < -5) {
                speed.y = -5;
            }
            if (position.y <= -230) {
                --lifetime;
                return;
            }
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 4)) {
            --lifetime;
        }
        return;
    case 900: {
        // Bind the two radius operands before choosing the orbit pattern.
        float* values = action_values;
        float* const& args = parameters;
        switch (sequence) {
        case 0:
            Orbit(*this);
            if (!action_data[0]) {
                OrbitStep(*this, args, values, false);
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            Orbit(*this);
            if (!action_data[0]) {
                OrbitStep(*this, args, values, true);
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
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
        }
        return;
    }

    case 910: {
        float& vertical = speed.y;
        float& offset = action_values[0];

        switch (sequence) {
        case 0:
            if (!fighter->hit_stop) {
                rotation.z += 20;
            }
            if (linked_parent) {
                position.x = linked_parent->position.x + direction * linked_parent->speed.x;
                position.y = linked_parent->position.y + 130 + linked_parent->speed.y;
            } else {
                ClearMask();
                Overhead(*this);
                if (fighter->action != 720 && fighter->action != 721) {
                    --lifetime;
                    return;
                }
                if (fighter->sequence == 3) {
                    if (channels.alpha >= 20) {
                        channels.alpha -= 20;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 1:
        case 6:
            if (fighter->action == 720 || fighter->action == 721) {
                CopyOwner(*this);
            }
            break;
        case 2:
            CopyOwner(*this);
            if ((fighter->action != 720 && fighter->action != 721) ||
                (fighter->action == 720 && fighter->sequence) ||
                (fighter->action == 721 && fighter->sequence)) {
                NextSequence();
                return;
            }
            break;
        case 4:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            speed.y = -20;
            position.x = fighter->position.x;
            if (position.y <= fighter->position.y - 230) {
                --lifetime;
                return;
            }
            position.y += speed.y;
            break;
        case 7:
            if (fighter->action == 720 || fighter->action == 721) {
                CopyOwner(*this);
            }
            if ((fighter->action != 720 && fighter->action != 721) ||
                (fighter->action == 720 && fighter->sequence >= 2) ||
                (fighter->action == 721 && fighter->sequence >= 2)) {
                NextSequence();
                return;
            }
            break;
        case 9:
            position.x = fighter->position.x;
            speed.y -= 0.3f;
            rotation.z -= 40;
            mask->position.y = GroundHeight();
            if (!LiftFighter(*this, offset, vertical, 0.3f)) {
                return;
            }
            break;
        case 10:
            position.x = fighter->position.x;
            position.y = fighter->position.y + action_values[0];
            mask->position.x = position.x;
            mask->position.y = fighter->position.y;
            action_values[0] += 20;
            if (action_values[0] > -115) {
                action_values[0] = -115;
            }
            if (!fighter->hit_stop) {
                rotation.z -= 40;
            }
            if (fighter->action != 721) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 1 && fighter->frame == 2) {
                NextSequence();
                speed.y = 17.5f;
            }
            if (fighter->sequence == 1 && fighter->frame == 1) {
                LiftVolley(*this);
            }
            break;
        case 11:
            if (fighter->action != 721) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            mask->position.x = position.x;
            speed.y -= 0.5f;
            rotation.z -= 40;
            if (!LiftFighter(*this, offset, vertical, 1)) {
                return;
            }
            break;
        case 12:
            if (!action_data[0]) {
                if (collision || fighter->hp <= 0 || (position.y <= 0 && speed.y < 0)) {
                    scale.y = scale.x = 3;
                    action_data[0] = 1;
                }
                speed.y -= 0.15f;
                Move(*this);
            } else {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.red -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (LiftSparkOutside(*this)) {
                --lifetime;
                return;
            }
            break;
        case 13:
            speed.y -= 0.15f;
            Move(*this);
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            if (LiftSparkOutside(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 4)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 9)) {
            --lifetime;
        }
        return;
    }

    case 920:
        switch (sequence) {
        case 0:
            if (sequence_time >= 60) {
                StoryGate(*this);
                if (!Fade(*this, 6)) {
                    return;
                }
            } else {
                StretchGate(*this);
            }
            break;
        case 1:
            if (!action_data[0]) {
                if (sequence_time >= 20) {
                    ClearMask();
                }
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                }
            } else {
                ClearMask();
                scale.y *= 0.9f;
                scale.x += 0.05f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            if (position.x > kStageWidth + 200 || position.x < -200 ||
                position.y > 1100 || position.y < -150) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.9f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 930:
        switch (sequence) {
        case 0:
            if (!StoryBeam(*this)) {
                return;
            }
            break;
        case 1:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            scale.x = 18 - action_values[0];
            scale.x *= 2;
            scale.y *= 0.95f;
            action_values[0] *= 0.8f;
            if (channels.green >= 3) {
                channels.red -= 3;
                channels.green -= 3;
            } else {
                channels.red = 0;
                channels.green = 0;
            }
            if (sequence_time == parameters[1]) {
                float args[] = {parameters[0], 80, 2};
                Spawn(930, position.x, position.y, direction, 1, args, 3);
            }
            if (scale.y <= 0.005f) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (fighter->hp <= 0) {
                sequence_time = 40;
                collision_limit = 0;
            }
            StartMotion(*this);
            scale.x += 0.75f;
            scale.y *= 0.98f;
            if (sequence_time >= 40) {
                collision_limit = 0;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.red -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 3:
            rotation.z -= 3;
            scale.y = scale.x += 0.1f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!ExtraBeams(*this)) {
                return;
            }
            break;
        case 5:
            rotation.z -= 6;
            scale.y = scale.x += 0.15f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 940:
        switch (sequence) {
        case 1:
            if (!action_data[0]) {
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                    return;
                }
                scale.x = (1 - action_values[0]) * 15;
                action_values[0] *= 0.95f;
                rotation.z = (1 - action_values[1]) * 360 + parameters[0];
                action_values[1] *= 0.92f;
                if (sequence_time >= 60) {
                    if (scale.y < 2) {
                        scale.y += 0.05f;
                    }
                    if (scale.y >= 2) {
                        action_data[0] = 0;
                        scale.y = 2;
                        NextSequence();
                        collision_limit = 1;
                        return;
                    }
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.9f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.red -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            CheckGraze(0);
            CheckCancel(0);
            if (!action_data[0]) {
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                    return;
                }
                if (sequence_time >= 30) {
                    LineVolley(*this);
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.9f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.red -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            scale.x += 0.01f;
            if (collision || position.y <= 0 || fighter->hp <= 0) {
                scale.y = scale.x = 2;
                SetSequence(4);
                return;
            }
            if (!MoveLine(*this)) {
                return;
            }
            break;
        case 4:
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;
    case 981:
        if (EndHitEffect(*this)) {
            --lifetime;
            return;
        }
        if (sequence == 0 || sequence == 1) {
            if (Wakeup(*this) && fighter->frame <= 8) {
                CopyOwner(*this);
            }
            if (sequence == 1 && Wakeup(*this) && fighter->frame >= 9) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3 || sequence == 4) {
            if (Wakeup(*this) && fighter->frame >= 10 && fighter->frame <= 22) {
                position.x = fighter->position.x;
                position.y = fighter->position.y + 228;
            }
            if (sequence == 4 && Wakeup(*this) && fighter->frame >= 22) {
                NextSequence();
                return;
            }
        }
        if (sequence == 6 && !GateRing(*this)) {
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 6)) {
            --lifetime;
        }
        return;
    case 998:
        rotation.z += parameters[0];
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                FollowGuard(*this, 60, 80);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                FollowGuard(*this, 80, 130);
            }
            if (fighter->action == 158) {
                FollowGuard(*this, 75, 140);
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
        channels.alpha = fighter->channels.alpha;
        if (fighter->action <= 49 || (fighter->action >= 200 && fighter->action <= 700)) {
            --lifetime;
            fighter->hit_effect_active = 0;
            return;
        }
        if (sequence == 0) {
            position.y = fighter->position.y;
        }
        if (sequence < 3) {
            position.x = fighter->position.x;
        }
        fighter->hit_effect_active = 1;
        if (!fighter->sequence && !fighter->frame &&
            ((fighter->action >= 70 && fighter->action <= 88) || fighter->action == 181 ||
             fighter->action == 180 || fighter->action == 145)) {
            --lifetime;
            fighter->hit_effect_active = 0;
            return;
        }
        if (!fighter->sequence && !fighter->frame && fighter->action >= 100 && fighter->action <= 111) {
            --lifetime;
            fighter->hit_effect_active = 0;
            return;
        }
        if (!sequence && (fighter->action == 96 || fighter->action == 97) && fighter->sequence == 3) {
            NextSequence();
            rotation.z = 0;
            return;
        }
        if ((sequence == 1 || sequence == 2) &&
            (Wakeup(*this) || fighter->action == 796 || fighter->action == 771) &&
            !fighter->sequence && fighter->frame == 1) {
            SetSequence(3);
            return;
        }
        if (!sequence) {
            rotation.z -= 35;
        }
        if (Advance()) {
            --lifetime;
            fighter->hit_effect_active = 0;
        }
        return;
    default:
        UpdateCommonAction();
        return;
    }
}
