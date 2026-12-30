#include "fighters/alice.h"
// Keep the floating-point distance calls in the doll stopping checks.
#pragma inline_depth(0)
#include "fighters/alice_object_motion.h"
#include "fighters/alice_object_shots.h"
#include "fighters/alice_object_skills.h"
#include "fighters/alice_object_circle.h"
#include "fighters/alice_object_spells.h"
#include "fighters/alice_object_control.h"
#include "fighters/alice_object_story.h"

void AliceObject::Update() {
    using namespace alice_objects;
    float& worldX = position.x;
    float& width = scale.x;
    float& angleZ = rotation.z;

    switch (action) {
    // Basic shots and the four placed dolls.
    case 800:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence <= 6) {
            if (!frame) {
                SetHue(static_cast<int>(parameters[3]) + sequence_time * 4);
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                if (collision != kNoContact) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    NextFrame();
                    float args[4] = {0, 0, 7, sequence_time * 4.0f + parameters[3]};
                    Spawn(800, position.x, position.y, direction, 1, args, 4);
                    return;
                }
                if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -160) {
                    Retire(*this);
                    return;
                }
                StartMotion(*this);
                Move(*this);
            }
            if (frame == 1) {
                scale.y = width *= 0.85f;
                if (channels.alpha <= 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
            }
        } else {
            SetHue(static_cast<int>(parameters[3]) + sequence_time * 4);
            scale.y = width += 0.02f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
        }
        return AdvanceLifetime(*this);

    case 801:
        if (sequence <= 6) {
            if (Hit(*this) && sequence <= 5) {
                SetSequence(6);
            }
            if (fighter->action > 399 && fighter->action < 410) {
                if (((fighter->action == 404 && fighter->sequence == 8) ||
                     (fighter->action == 405 && fighter->sequence == 8) ||
                     (fighter->action == 406 && fighter->sequence == 8)) && sequence <= 4) {
                    Recall(*this, 5);
                }
            } else if (sequence <= 4) {
                if ((fighter->action >= 400 && fighter->action <= 407 && !fighter->sequence && !fighter->frame) ||
                    fighter->action <= 399 || fighter->action >= 408) {
                    Recall(*this, 5);
                }
            }
            switch (sequence) {
            case 0:
                ApproachOffset(*this);
                if (sequence_time >= 10) {
                    SetSequence(2);
                }
                FollowOwner(*this);
                break;
            case 2:
                FollowOwner(*this);
                break;
            case 3:
                if (sequence_time % 3 == 0 && action_data[0] <= 6) {
                    DollVolley(*this);
                }
                if (sequence_time >= 30) {
                    NextSequence();
                }
                FollowOwner(*this);
                break;
            case 5:
                if (ReturnToOwner()) {
                    return;
                }
                worldX += speed.x;
                position.y += speed.y;
                break;
            case 6:
                if (!Fall(*this)) {
                    Retire(*this);
                    return;
                }
                break;
            }
        }
        if (sequence >= 7 && sequence <= 12) {
            if ((Hit(*this) || hp <= -500) && sequence <= 9) {
                SetSequence(6);
                return;
            }
            if (fighter->action != 402 && sequence <= 9) {
                Recall(*this, 5);
            }
            switch (sequence) {
            case 7:
                if (EnteredSequence(*this, 7)) {
                    speed.x = 27.5f;
                    speed.y = 0;
                }
                if (sequence_time >= 4) {
                    NextSequence();
                    return;
                }
                position.x += direction * speed.x;
                break;
            case 8:
            case 9:
                speed.x -= 4;
                if (speed.x < 4) {
                    speed.x = 4;
                }
                if (EnteredSequence(*this, 9)) {
                    float args[3] = {0, 0, 10};
                    SpawnChild(801, position.x + direction * 45, position.y + 5, direction, 1, args, 3);
                }
                if (sequence == 9 && sequence_time >= 40) {
                    Recall(*this, 5);
                }
                position.x += direction * speed.x;
                break;
            case 10:
                if (!linked_parent) {
                    Retire(*this);
                    return;
                }
                if (linked_parent->sequence == 9) {
                    if (collision != kNoContact) {
                        if (action_data[0] >= 7) {
                            action_data[0] = 0;
                            collision = kNoContact;
                        } else {
                            ++action_data[0];
                        }
                    }
                    position.x = linked_parent->position.x + direction * 45;
                    position.y = linked_parent->position.y + 5;
                } else {
                    collision_limit = 0;
                    scale.y = width *= 0.85f;
                    if (width <= 0.01f) {
                        Retire(*this);
                        return;
                    }
                }
                break;
            case 11:
                angleZ += 15;
                if (!linked_parent) {
                    Retire(*this);
                    return;
                }
                FollowParent(*this);
                if (linked_parent->collision_limit <= 0) {
                    scale.y *= 0.65f;
                    if (scale.y <= 0.01f) {
                        Retire(*this);
                        return;
                    }
                } else {
                    scale.y += 0.3f;
                    if (scale.y > 3) {
                        scale.y = 3;
                    }
                }
                break;
            case 12:
                if (!linked_parent) {
                    Retire(*this);
                    return;
                }
                FollowParent(*this);
                width = scale.y = Sin(sequence_time * 3) * 6;
                if (!Fade(*this, 9)) {
                    Retire(*this);
                    return;
                }
                break;
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            StartReturn(*this);
        }
        return;

    case 802:
        if (Hit(*this) && sequence <= 5) {
            SetSequence(6);
        }
        if ((fighter->action <= 399 || fighter->action >= 410) && sequence <= 4) {
            Recall(*this, 5);
        }
        if (((fighter->action == 404 && fighter->sequence == 8) ||
             (fighter->action == 406 && fighter->sequence == 8)) && sequence <= 4) {
            Recall(*this, 5);
        }
        switch (sequence) {
        case 0:
            ApproachOffset(*this);
            if (sequence_time >= 10) {
                SetSequence(1);
            }
            FollowOwner(*this);
            break;
        case 1:
            if (fighter->sequence >= 5) {
                NextSequence();
            }
            FollowOwner(*this);
            break;
        case 2:
            FollowOwner(*this);
            break;
        case 3:
            if (sequence_time % 3 == 0 && action_data[0] <= 12) {
                DollVolley(*this, true);
            }
            if (sequence_time >= 40) {
                NextSequence();
            }
            FollowOwner(*this);
            break;
        case 5:
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
            break;
        case 6:
            if (!Fall(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            StartReturn(*this);
        }
        return;

    case 803:
        if (Hit(*this) && sequence <= 4) {
            SetSequence(5);
        }
        if ((fighter->action <= 399 || fighter->action >= 410) && sequence <= 3) {
            Recall(*this, 4);
        } else if (fighter->sequence >= 8) {
            Recall(*this, 4);
        }
        switch (sequence) {
        case 0:
            if (Brake(*this, sequence_time > 60)) {
                NextSequence();
                return;
            }
            Move(*this);
            break;
        case 2:
            if (sequence_time % 3 == 0 && action_data[0] <= 7) {
                fighter->PlayCharacterSound(0);
                ++action_data[0];
                if (action_values[2] < -20) {
                    action_values[2] = -20;
                }
                if (action_values[2] > 20) {
                    action_values[2] = 20;
                }
                float args[4] = {RandomRange(60) - 30.0f, 30, 0, action_data[0] * 35.0f};
                Spawn(804, position.x + direction * 20, position.y + 5, direction, 1, args, 4);
                args[2] += 7;
                Spawn(800, position.x + direction * 20, position.y + 5, direction, 1, args, 4);
                fighter->PlayCharacterSound(0);
            }
            if (sequence_time >= 30) {
                NextSequence();
            }
            break;
        case 4:
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
            break;
        case 5:
            if (!Fall(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (UpdateThread(5)) {
                return;
            }
            break;
        case 7:
            if (Brake(*this, sequence_time >= 6)) {
                NextSequence();
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 4)) {
            StartReturn(*this);
        }
        return;

    case 804:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence <= 6) {
            if (!frame) {
                SetHue(static_cast<int>(parameters[3]) + sequence_time * 8);
                SlowBullet(*this);
                if (SpawnOnHit(0, 0, 3)) {
                    Retire(*this);
                    return;
                }
                if (sequence_time >= 30) {
                    NextFrame();
                    return;
                }
                if (collision != kNoContact) {
                    NextFrame();
                    parameters[1] = 0.5f;
                    for (int i = 0; i < 4; ++i) {
                        float args[4] = {static_cast<float>(RandomRange(360)), RandomRange(30) + 10.0f,
                                         static_cast<float>(sequence + 7), sequence_time * 8.0f + parameters[3]};
                        Spawn(804, position.x, position.y, direction, 1, args, 4);
                    }
                    return;
                }
                if (ShotOutside(*this)) {
                    Retire(*this);
                    return;
                }
                StartMotion(*this);
                Move(*this);
            }
            if (frame == 1) {
                SlowBullet(*this);
                StartMotion(*this);
                Move(*this);
                scale.y = width *= 0.85f;
                if (channels.alpha <= 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
            }
        } else {
            SetHue(static_cast<int>(parameters[3]) + sequence_time * 8);
            SlowBullet(*this);
            StartMotion(*this);
            Move(*this);
            scale.y = width *= 0.85f;
            if (channels.alpha <= action_data[0]) {
                Retire(*this);
                return;
            }
            channels.alpha -= static_cast<unsigned char>(action_data[0]);
        }
        return AdvanceLifetime(*this);

    case 805:
        if (Hit(*this) && sequence <= 5) {
            SetSequence(6);
        }
        if (sequence != 6 && sequence != 7 && (hp < -600 || fighter->hp <= 0)) {
            SetSequence(6);
        }
        switch (sequence) {
        case 0:
            StartMotion(*this);
            parameters[1] -= 2;
            if (parameters[1] < 0) {
                parameters[1] = 0;
                NextSequence();
                return;
            }
            Move(*this);
            if (position.y < GroundHeight()) {
                position.y = GroundHeight();
            }
            break;
        case 1:
            if (sequence_time >= 60) {
                NextSequence();
                return;
            }
            if ((fighter->action == 410 || fighter->action == 411 || fighter->action == 412 ||
                 fighter->action == 414 || fighter->action == 415 || fighter->action == 416) &&
                fighter->sequence == 1) {
                NextSequence();
                action_data[1] = 1;
                return;
            }
            break;
        case 3:
            if (action_data[1] == 1) {
                if (!sequence_time) {
                    AimDoll(*this, 1);
                    float args[3] = {action_values[2], 0, 0};
                    SpawnChild(807, position.x + direction * 20, position.y + 5, direction, 1, args, 3);
                }
                if (sequence_time >= 90) {
                    NextSequence();
                }
            } else {
                if (sequence_time % 3 == 0 && action_data[0] <= 7 && position.x > -40 && position.x < 1320) {
                    AimDoll(*this, 0);
                    float args[4] = {action_values[2] + 18 - action_data[0] * 4.0f, 12.5f, 0, 0};
                    ShotPair(*this, args, 20, 5, 806);
                }
                if (sequence_time >= 30) {
                    NextSequence();
                }
            }
            break;
        case 5:
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
            break;
        case 6:
            if (!Fall(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if (SpellDoll(*this) && linked_parent &&
                ((linked_parent->action == 805 && linked_parent->sequence == 8) || linked_parent->action == 859)) {
                scale.y = 5;
                SetAction(859);
                SetSequence(4);
                collision_limit = 1;
                action_data[0] = 0;
                return;
            }
            if (UpdateThread(6)) {
                return;
            }
            break;
        case 8:
#ifndef TH123_MATCH_RETAIL_LAYOUT
            // A direct jump to this sequence bypasses PlaceDoll.
            if (doll_slot < 0 || doll_slot >= 4) {
                Retire(*this);
                return;
            }
#endif
            if (fighter->hp <= 0 || opponent->hp <= 0) {
                --fighter->doll_counts[Alice::kPlaced];
                fighter->advance_doll[doll_slot] = false;
                SetSequence(6);
                return;
            }
            if (fighter->advance_doll[doll_slot]) {
                NextSequence();
                fighter->advance_doll[doll_slot] = false;
                return;
            }
            RememberSlot(*this);
            if (fighter->action == 560 && fighter->sequence == 1) {
                --fighter->doll_counts[Alice::kPlaced];
                SetAction(825);
                SetSequence(1);
                sequence_time = 0;
                return;
            }
            if (SpellDoll(*this)) {
                --fighter->doll_counts[Alice::kPlaced];
                SetAction(859);
                SetSequence(1);
                action_data[0] = 0;
                collision_limit = 1;
                sequence_time = 0;
                return;
            }
            if ((fighter->action == 566 || fighter->action == 569) && fighter->release_doll == true) {
                --fighter->doll_counts[Alice::kPlaced];
                SetAction(834);
                SetSequence(7);
                FaceOpponent(*this);
                sequence_time = 0;
                return;
            }
            break;
        case 10:
            if (sequence_time >= 60) {
                SetSequence(5);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            PlaceDoll(*this);
        }
        return;

    case 806:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence <= 6) {
            if (!frame) {
                SetHue(sequence_time * 4);
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                if (collision != kNoContact || sequence_time > 60) {
                    NextFrame();
                    float args[4] = {0, 0, static_cast<float>(sequence + 7), sequence_time * 4.0f};
                    Spawn(806, position.x, position.y, direction, 1, args, 4);
                    return;
                }
                if (ShotOutside(*this)) {
                    Retire(*this);
                    return;
                }
                StartMotion(*this);
                Move(*this);
            }
            if (frame == 1) {
                scale.y = width *= 0.85f;
                if (channels.alpha <= 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
            }
        } else {
            SetHue(static_cast<int>(parameters[3]) + sequence_time * 4);
            scale.y = width += 0.02f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
        }
        return AdvanceLifetime(*this);

    case 807:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (Hit(*this) && frame <= 1) {
            for (float i = 0; i < 12; ++i) {
                CreateEffect(201, position.x + i * 130 * Cos(angleZ) * direction,
                             position.y + Sin(angleZ) * 130, direction, 1);
            }
            Retire(*this);
            return;
        }
        if (frame <= 1) {
            if (linked_parent) {
                if (linked_parent->sequence == 6) {
                    SetFrame(2);
                    return;
                }
            } else {
                SetFrame(2);
                return;
            }
        }
        if (!frame && sequence_time >= 20) {
            scale.y += 0.15f;
            if (scale.y >= 2) {
                collision_limit = 4;
                scale.y = 2;
                NextFrame();
            }
        }
        if (frame == 1) {
            CheckGraze(0);
            if (collision != kNoContact && ++action_data[0] >= 7) {
                action_data[0] = 0;
                collision = kNoContact;
            }
        }
        if (frame == 2) {
            collision_limit = 0;
            scale.y *= 0.9f;
            if (frame_time >= 60) {
                Retire(*this);
                return;
            }
        }
        return AdvanceLifetime(*this);

    // Doll attacks, explosions and fragment effects.
    case 810:
        if (sequence <= 2 && (SpawnOnHit(0, 1, 3) || hp <= -750)) {
            SetSequence(3);
        }
        if (!sequence) {
            if (StartingDoll(*this)) {
                NextSequence();
                layer = -1;
                FaceOwner(*this);
                return;
            }
            StartMotion(*this);
            parameters[0] -= 2;
            parameters[1] -= 1;
            if (parameters[1] < 0) {
                parameters[1] = 0;
                NextSequence();
                return;
            }
            Move(*this);
            if (position.y < 0) {
                position.y = 0;
            }
        }
        if (sequence == 1) {
            if (!sequence_time) {
                AttachLight(*this, 810, 5);
            }
            if (sequence_time % 15 == 0) {
                fighter->PlayCharacterSound(4);
            }
            CheckGraze(0);
            if (accumulated_damage > 0) {
                SetSequence(3);
                return;
            }
            ReleaseContact(*this, 4);
            float duration = 80;
            if (fighter->skill_levels[0] >= 1) {
                duration = 120;
            }
            if (fighter->skill_levels[0] >= 3) {
                duration = 180;
            }
            if (sequence_time >= duration || collision_limit <= 0 || StartingDoll(*this)) {
                NextSequence();
                layer = -1;
                FaceOwner(*this);
                return;
            }
        }
        if (sequence == 2) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4 && UpdateThread(3)) {
            return;
        }
        if (sequence == 5) {
            angleZ += 25;
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            if (linked_parent->sequence != 1) {
                if (!EndShine(*this)) {
                    Retire(*this);
                    return;
                }
            } else {
                Shine(*this, 3);
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            StartReturn(*this);
        }
        return;

    case 811:
        if (!sequence) {
            if (SpawnOnHit(0, 1, 3) || hp <= -500) {
                SetSequence(1);
            }
            if (!sequence_time) {
                AttachLight(*this, 811, 3);
            }
            CheckGraze(0);
            if (!action_data[0]) {
                parameters[1] -= 0.5f;
                if (parameters[1] < 0) {
                    parameters[1] = 0;
                    action_data[0] = 1;
                }
                StartMotion(*this);
                Move(*this);
            }
            if (action_data[0] == 1 && ++action_data[1] >= 30) {
                if (fighter->skill_levels[4] >= 3) {
                    collision_limit = 1;
                    collision = kNoContact;
                }
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                parameters[0] = -Atan2(fighter->position.y + 100 - position.y, fighter->position.x - position.x);
                parameters[1] += 0.5f;
                // The cap applies to action_values[0]. The speed keeps increasing.
                if (action_values[0] > 20) {
                    action_values[0] = 20;
                }
                StartMotion(*this);
                worldX += speed.x;
                position.y += speed.y;
                if (NearOwner(*this)) {
                    Retire(*this);
                    return;
                }
            }
        }
        if (sequence == 1 && !Fall(*this, 10)) {
            Retire(*this);
            return;
        }
        if (sequence == 2 && UpdateThread(1)) {
            return;
        }
        if (sequence == 3) {
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            if (linked_parent->sequence) {
                if (!EndShine(*this)) {
                    Retire(*this);
                    return;
                }
            } else {
                FollowParent(*this);
                Shine(*this, 2.5f);
            }
            angleZ += 25;
        }
        return AdvanceLifetime(*this);

    case 812:
        skill_index = 8;
        if (sequence <= 2 || sequence == 11 || sequence == 12) {
            if (SpawnOnHit(0, 1, 3) || hp < 0) {
                SetSequence(3);
                return;
            }
            if (fighter->action >= 510 && fighter->action <= 513 && !fighter->sequence && !fighter->frame) {
                SetSequence(6);
                return;
            }
        }
        if ((!sequence || sequence == 1) && !action_data[0]) {
            if (!sequence) {
                angleZ -= 20;
                if (action_values[2] >= 90 && ++action_data[2] >= 20) {
                    angleZ = 0;
                    NextSequence();
                }
                parameters[0] -= 3;
            }
            action_values[2] += 4;
            if (action_values[2] >= 90) {
                action_values[2] = 90;
            }
            parameters[1] = Sin(action_values[2]) * action_values[4];
            position.x = action_values[0] + Cos(-parameters[0]) * parameters[1] * direction;
            position.y = action_values[1] + Sin(-parameters[0]) * parameters[1];
        }
        if (sequence == 2 && ((!parameters[3] && !fighter->input.buttons[1]) ||
                              (parameters[3] == 1 && !fighter->input.buttons[2]))) {
            SetSequence(11);
            action_data[1] = 0;
            return;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4) {
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            FollowParent(*this);
            if (!linked_parent->collision_limit || linked_parent->sequence != 2) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 5) {
            width += parameters[1];
            parameters[1] *= 0.92f;
            scale.y = width;
            if (!Fade(*this, 20)) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 6) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 7 && UpdateThread(3)) {
            return;
        }
        if (sequence == 9) {
            if (!linked_parent || !linked_parent->action_data[0]) {
                NextSequence();
                return;
            }
            FollowParent(*this);
        }
        if (sequence == 11) {
            angleZ += 40;
            if (++action_data[1] > 10) {
                parameters[0] += 170;
                parameters[1] = 20;
                angleZ = parameters[0];
                fighter->PlayCharacterSound(5);
                SetSequence(12);
                StartMotion(*this);
                layer = 1;
                float args[3] = {angleZ, 0.3f, 9};
                SpawnChild(812, position.x, position.y, direction, 1, args, 3);
                args[2] = 5;
                Spawn(812, position.x, position.y, direction, 1, args, 3);
                return;
            }
        }
        if (sequence == 12) {
            CheckGraze(10);
            action_values[2] += 2;
            parameters[1] *= 0.92f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            if (sequence_time >= 10) {
                action_data[0] = 0;
                collision_limit = 0;
            }
            if (sequence_time >= 60) {
                SetSequence(6);
                return;
            }
            Move(*this);
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 11)) {
            Retire(*this);
        }
        return;

    case 815:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 4)) {
                Retire(*this);
                return;
            }
            if (position.y + speed.y <= GroundHeight()) {
                ShakeCamera(5);
                NextSequence();
                DollBurst(*this, 815);
                fighter->PlayCharacterSound(6);
                position.y = GroundHeight();
                speed.y = -speed.y;
                speed.x *= 0.2f;
                render_mode = kGrayscale;
                return;
            }
            if (hp < 0) {
                NextSequence();
                DollBurst(*this, 815);
                speed.y = -speed.y;
                speed.x = -speed.x * 0.2f;
                render_mode = kGrayscale;
                return;
            }
            if (collision == kHitContact || collision == kArmoredHit) {
                AttachToOpponent(*this);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            break;
        case 1:
            render_mode = kGrayscale;
            if (!SpentDoll(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            if (!BurstCore(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!BurstCore(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!BurstRing(*this, 0.02f)) {
                Retire(*this);
                return;
            }
            return AdvanceLifetime(*this);
        case 4:
            if (!BurstFlash(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (SpawnOnHit(0, 1, 4)) {
                Retire(*this);
                return;
            }
            position.x = opponent->position.x - action_values[0];
            position.y = opponent->position.y - action_values[1];
            if (sequence_time >= 120) {
                ShakeCamera(5);
                SetSequence(1);
                DollBurst(*this, 815, 5);
                fighter->PlayCharacterSound(6);
                speed.y = RandomRange(30) * 0.1f + 5;
                speed.x = 5.0f - RandomRange(10);
                return;
            }
            break;
        }
        return AdvanceLifetime(*this);

    case 816:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            angleZ += 15;
            if (angleZ >= 360) {
                angleZ = 360;
            }
            if (SpawnOnHit(0, 1, 4)) {
                Retire(*this);
                return;
            }
            if (speed.y < 0 && Square(opponent->position.x - position.x) +
                Square(opponent->position.y + 100 - position.y) <= 2500) {
                BounceDoll(*this);
                return;
            }
            if (position.y + speed.y <= GroundHeight() || hp < 0) {
                BounceDoll(*this);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 1;
            Move(*this);
            break;
        case 1:
            if (!SpentDoll(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            CheckGraze(0);
            scale.y = width -= 0.01f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            return AdvanceLifetime(*this);
        case 3:
            if (!BurstRing(*this, 0.04f)) {
                Retire(*this);
                return;
            }
            return AdvanceLifetime(*this);
        case 4:
            if (!BurstFlash(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!BurstColumn(*this, 816)) {
                Retire(*this);
                return;
            }
            break;
        }
        return AdvanceLifetime(*this);

    case 817:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if ((fighter->action == 530 || fighter->action == 531) &&
                !fighter->sequence && !fighter->frame) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            if (position.y + speed.y <= GroundHeight()) {
                speed.x = 0;
                speed.y = 0;
                NextSequence();
                position.y = GroundHeight();
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            break;
        case 1:
            if ((fighter->action == 530 || fighter->action == 531) &&
                !fighter->sequence && !fighter->frame) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            speed.x = 2;
            speed.y = 0;
            if (position.y > GroundHeight()) {
                SetSequence(0);
                return;
            }
            if (fighter->skill_levels[9] >= 2 && !action_data[0] &&
                InFront(*this) && opponent->position.y > position.y) {
                action_data[0] = 1;
                SetSequence(7);
                speed.x = 4;
                speed.y = (fighter->skill_levels[9] - 2.0f) * 4 + 7;
                return;
            }
            if (NearRunner(*this, 2500) || position.y < GroundHeight() || hp < 0) {
                BurstRunner(*this, true);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            CheckGraze(0);
            scale.y = width -= 0.01f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            return AdvanceLifetime(*this);
        case 3:
            if (!BurstRing(*this, 0.02f)) {
                Retire(*this);
                return;
            }
            return AdvanceLifetime(*this);
        case 4:
            if (!BurstFlash(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!BurstColumn(*this, 817)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!SpentDoll(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 7:
            if ((fighter->action == 530 || fighter->action == 531) &&
                !fighter->sequence && !fighter->frame) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight()) {
                SetSequence(1);
                position.y = GroundHeight();
                speed.y = 0;
                return;
            }
            if ((Square(position.x - opponent->position.x) <= 10000 &&
                 Square(position.y - opponent->position.y) <= 10000) || hp < 0) {
                BurstRunner(*this, false);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 8:
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight() || NearRunner(*this, 2500) ||
                position.y < GroundHeight() || hp < 0) {
                BurstRunner(*this, false);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 9:
            if ((fighter->action == 530 || fighter->action == 531) &&
                !fighter->sequence && !fighter->frame) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            if (position.y + speed.y <= GroundHeight()) {
                speed.x = 0;
                speed.y = 0;
                NextSequence();
                position.y = GroundHeight();
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            break;
        case 10:
            if ((fighter->action == 530 || fighter->action == 531) &&
                !fighter->sequence && !fighter->frame) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            speed.x = fighter->skill_levels[9] + 3.0f;
            speed.y = 0;
            if (position.y > GroundHeight()) {
                SetSequence(0);
                return;
            }
            if (fighter->skill_levels[9] >= 2 && InFront(*this) && opponent->position.y <= position.y) {
                SetSequence(8);
                CreateEffect(1, position.x, position.y, direction, 1);
                fighter->PlayCommonSound(1);
                speed.x += 3;
                speed.y = 4;
                return;
            }
            if (NearRunner(*this, 2500) || position.y < GroundHeight() || hp < 0) {
                BurstRunner(*this, true);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        return AdvanceLifetime(*this);

    case 820:
        skill_index = 2;
        if (sequence <= 4) {
            int endurance = 200;
            if (fighter->skill_levels[2] >= 1) {
                endurance = 500;
            }
            if (fighter->skill_levels[2] >= 2) {
                endurance = 650;
            }
            if (fighter->skill_levels[2] >= 3) {
                endurance = 800;
            }
            if (fighter->skill_levels[2] >= 4) {
                endurance = 950;
            }
            if (SpawnOnHit(0, 1, 3) || hp <= -endurance) {
                SetSequence(5);
            }
        }
        if (!sequence) {
            angleZ += 20;
            if (sequence_time == 18) {
                speed.y = 0;
                speed.x = 0;
                angleZ = 0;
                NextSequence();
                layer = 1;
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            if (position.y < 0) {
                position.y = 0;
            }
        }
        if (sequence == 1 && sequence_time >= static_cast<short>(parameters[3]) + (fighter->skill_levels[2] == 0) * 20) {
            NextSequence();
            return;
        }
        if (sequence == 2) {
            angleZ += 40;
            if (sequence_time >= 9) {
                angleZ = 0;
                NextSequence();
                return;
            }
        }
        if (sequence == 3) {
            if (!sequence_time) {
                fighter->PlayCharacterSound(7);
                parameters[0] = 45;
                parameters[1] = 55;
            }
            SlowDoll(*this);
            if (accumulated_damage > 0) {
                SetSequence(4);
                return;
            }
            if (action_data[0] >= 90) {
                NextSequence();
                layer = -1;
                FaceOwner(*this);
                return;
            }
            if (collision != kNoContact && fighter->skill_levels[2] >= 3) {
                collision_limit = 2;
                SetSequence(7);
                return;
            }
            ++action_data[0];
            Move(*this);
        }
        if (sequence == 4) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 5 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 6 && UpdateThread(5)) {
            return;
        }
        if (sequence == 7) {
            SlowDoll(*this);
            if (collision != kNoContact && ++action_data[1] >= 5) {
                action_data[1] = 0;
                collision = kNoContact;
            }
            if (accumulated_damage > 0) {
                SetSequence(4);
                return;
            }
            if (action_data[0] >= 90) {
                SetSequence(4);
                layer = -1;
                FaceOwner(*this);
                return;
            }
            ++action_data[0];
            Move(*this);
        }
        return AdvanceLifetime(*this);

    case 821:
        skill_index = 6;
        if (Hit(*this) && sequence <= 1) {
            SetSequence(3);
        }
        if (!sequence) {
            Move(*this);
        }
        if (sequence >= 1 && sequence <= 2) {
            Retreat(*this, 545, 549);
        }
        if (sequence == 2 && !Fade(*this, 10)) {
            Retire(*this);
            return;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4) {
            width += 0.05f;
            scale.y *= 0.8f;
            if (scale.y <= 0.01f) {
                Retire(*this);
                return;
            }
            speed.x = 10;
            position.x += direction * speed.x;
        }
        if (sequence == 5) {
            scale.y = width += 0.05f;
            if (!Fade(*this, 30)) {
                Retire(*this);
                return;
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 25;
            fighter->PlayCharacterSound(12);
            float args[3] = {0, 0, 4};
            Spawn(821, position.x + direction * 130, position.y + 4, direction, layer, args, 3);
        }
        return;

    case 822:
        skill_index = 10;
        if (sequence <= 4) {
            if (sequence <= 2) {
                if (SpawnOnHit(0, 1, 3)) {
                    SetSequence(5);
                    return;
                }
            } else if (SpawnOnHit(0, 0, 0)) {
                SetSequence(5);
                return;
            }
        }
        if (!sequence) {
            angleZ += 20;
            StartMotion(*this);
            parameters[1] *= 0.98f;
            if (sequence_time == 10) {
                speed.y = 0;
                speed.x = 0;
                angleZ = -static_cast<float>(RandomRange(15));
                NextSequence();
                layer = 1;
                return;
            }
            Move(*this);
        }
        if (sequence == 1 || sequence == 2) {
            if (fighter->action != 550 && fighter->action != 551) {
                SetSequence(4);
                return;
            }
            if (fighter->sequence == 1) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                ++action_data[1];
                if (action_data[1] >= static_cast<int>(parameters[3])) {
                    fighter->PlayCharacterSound(14);
                    float args[3] = {angleZ - RandomRange(10),
                                     RandomRange(10) + 15.0f + parameters[4], 6};
                    Spawn(822, position.x + direction * 30, position.y + 15, direction, 1, args, 3);
                    SetSequence(3);
                    return;
                }
            }
        }
        if (sequence == 3 && sequence_time >= 30) {
            angleZ = 0;
            NextSequence();
            return;
        }
        if (sequence == 4) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 5 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 6) {
            if (!frame) {
                if (!action_data[0]) {
                    if (SpawnOnHit(0, 0, 4)) {
                        Retire(*this);
                        return;
                    }
                    CheckCancel(10);
                    if (collision == kGrazed || collision == kBlocked ||
                        collision == kClashLost || collision == kClashWon) {
                        action_data[0] = 1;
                        speed.x = -4.0f - RandomRange(20) * 0.1f;
                        speed.y = RandomRange(30) * 0.1f + 12;
                        ClearTrail();
                        return;
                    }
                    if (collision == kHitContact || collision == kArmoredHit) {
                        action_values[1] = opponent->position.x - position.x;
                        action_values[2] = opponent->position.y - position.y;
                        speed.x = 0;
                        speed.y = 0;
                        SetFrame(1);
                        ClearTrail();
                        return;
                    }
                    speed.y -= 0.35f;
                    speed.x -= 0.1f;
                    if (speed.x < 2) {
                        speed.x = 2;
                    }
                    angleZ = -Atan2(speed.y, speed.x);
                } else {
                    angleZ -= 30;
                    if (!Fade(*this, 10)) {
                        Retire(*this);
                        return;
                    }
                    speed.y -= 0.25f;
                }
            }
            if (frame == 1) {
                position.x = opponent->position.x - action_values[1];
                position.y = opponent->position.y - action_values[2];
                if (sequence_time >= 10 && !Fade(*this, 15)) {
                    Retire(*this);
                    return;
                }
            }
            if (position.x > 1780 || position.x < -500 || position.y > 1280 || position.y < -200) {
                Retire(*this);
                return;
            }
            Move(*this);
        }
        if (sequence == 7 && UpdateThread(5)) {
            return;
        }
        return AdvanceLifetime(*this);

    case 825:
        skill_index = 3;
        if (sequence <= 2 && (SpawnOnHit(0, 1, 3) || hp <= -750)) {
            SetSequence(3);
        }
        if (!sequence) {
            StartMotion(*this);
            parameters[0] -= 2;
            parameters[1] -= 1;
            if (parameters[1] < 0) {
                parameters[1] = 0;
                NextSequence();
                return;
            }
            Move(*this);
            if (position.y < 0) {
                position.y = 0;
            }
        }
        if (sequence == 1) {
            Aim(*this);
            SetVelocity(action_values[2], 2);
            if (!sequence_time) {
                AttachLight(*this, 825, 5);
            }
            if (sequence_time % 15 == 0) {
                fighter->PlayCharacterSound(4);
            }
            CheckGraze(0);
            if (accumulated_damage > 0) {
                SetSequence(3);
                return;
            }
            ReleaseContact(*this, 4);
            if (sequence_time >= (fighter->skill_levels[3] + 18) * 5 || collision_limit <= 0) {
                NextSequence();
                layer = -1;
                FaceOwner(*this);
                return;
            }
            Move(*this);
        }
        if (sequence == 2) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4 && UpdateThread(3)) {
            return;
        }
        if (sequence == 5) {
            angleZ += 25;
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            if (linked_parent->sequence != 1) {
                if (!EndShine(*this)) {
                    Retire(*this);
                    return;
                }
            } else {
                FollowParent(*this);
                Shine(*this, 3);
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            StartReturn(*this);
        }
        return;

    case 827:
        switch (sequence) {
        case 0:
        case 3:
            CheckGraze(fighter->skill_levels[11] * 2 + 1);
            if (!action_data[0]) {
                DollBurst(*this, 827, 1);
                if (collision == kGrazed || collision == kClashLost || collision == kClashWon) {
                    action_data[0] = 1;
                    collision_limit = 0;
                    return;
                }
                if (SpawnOnHit(0, 3, 5)) {
                    Retire(*this);
                    return;
                }
                VisitDoll(*this, 35);
                StartMotion(*this);
            } else {
                speed.x = 0;
                speed.y = 0;
                scale.y = width *= 0.95f;
                if (!Fade(*this, 15)) {
                    Retire(*this);
                    return;
                }
            }
            if (!FollowDolls(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
        case 4:
            scale.y = width *= 0.98f;
            if (channels.alpha <= 5) {
                Retire(*this);
                return;
            }
            channels.alpha -= 5;
            channels.green -= 5;
            channels.blue -= 5;
            break;
        case 2:
            scale.y = width += action_values[0];
            action_values[0] -= 0.2f;
            if (action_values[0] < 0.05f) {
                action_values[0] = 0.05f;
            }
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            break;
        case 5:
        case 6:
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            DollBurst(*this, 827, 1);
            CheckGraze(0);
            VisitDoll(*this, 15);
            StartMotion(*this);
            if (!FollowDolls(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        return AdvanceLifetime(*this);

    // Beams and follow-up effects.
    case 830:
        if (!sequence) {
            action_values[0] += action_values[1];
            action_values[1] -= 1.5f;
            if (action_values[1] < 0) {
                action_values[1] = 0;
            }
            direction = fighter->direction;
            position.x = fighter->position.x +
                         Cos(fighter->orbit_angle * 4 + parameters[2] * 120) * action_values[0];
            position.y = fighter->position.y + 100 +
                         Sin(fighter->orbit_angle * 4 + parameters[2] * 120) * action_values[0] * 0.25f;
            layer = static_cast<int>(fighter->orbit_angle * 4 + parameters[2] * 120) % 360 > 180 ? 1 : -1;
            if (fighter->hp <= 0) {
                NextSequence();
                speed.x = 0;
                speed.y = 0;
                return;
            }
            if ((fighter->action == 565 || fighter->action == 567) && fighter->release_doll == true &&
                fighter->doll_counts[Alice::kStored] == parameters[2]) {
                --fighter->doll_counts[Alice::kStored];
                fighter->release_doll = false;
                SetAction(831);
                SetSequence(0);
                sequence_time = 0;
                return;
            }
            if ((fighter->action == 566 || fighter->action == 569) && fighter->release_doll == true) {
                --fighter->doll_counts[Alice::kStored];
                SetAction(834);
                SetSequence(0);
                sequence_time = 0;
                return;
            }
        }
        if (sequence == 1) {
            speed.y -= 0.5f;
            worldX += speed.x;
            position.y += speed.y;
            angleZ += 15;
            if (channels.alpha < 20) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
        }
        return AdvanceLifetime(*this);

    case 831:
        if (Hit(*this) && sequence <= 3) {
            SetSequence(4);
            speed.x = 0;
            speed.y = 0;
            return;
        }
        if (!sequence) {
            ApproachBeamOwner(*this);
            if (sequence_time >= 16) {
                NextSequence();
                direction = fighter->direction;
                position.x = fighter->position.x + direction * 50;
                position.y = fighter->position.y + 115;
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 1) {
            if (!sequence_time && !frame_time && !frame) {
                FireBeam(*this, 831);
            }
            position.x = fighter->position.x + direction * 50;
            position.y = fighter->position.y + 115;
        }
        if (sequence == 1 && BeamEnded(*this, false)) {
            EndBeam(*this);
            return;
        }
        if (sequence == 3) {
            if (ReturnToOwner()) {
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 4 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 5 && !BeamFlash(*this, false)) {
            Retire(*this);
            return;
        }
        if (sequence == 6) {
            if (Hit(*this)) {
                if (action_data[0] <= 1) {
                    ScatterBeam(*this, 30, 40, 20);
                    Retire(*this);
                    return;
                }
            } else if (action_data[0] <= 1 && BeamEnded(*this, false)) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (linked_parent) {
                    FollowParent(*this);
                }
                scale.y += 0.1f;
                if (scale.y > 0.7f) {
                    scale.y = 0.7f;
                    action_data[0] = 1;
                    collision_limit = 10;
                    return;
                }
            }
            if (action_data[0] == 1) {
                const int graze = 0;
                if (linked_parent) {
                    FollowParent(*this);
                    if (linked_parent->action_data[0] == 1) {
                        action_data[0] = 2;
                    }
                }
                CheckGraze(graze);
                if (collision != AttackObject::kNoContact && ++action_data[1] >= 3) {
                    action_data[1] = 0;
                    collision = AttackObject::kNoContact;
                }
            }
            if (!FadeBeam(*this)) {
                Retire(*this);
                return;
            }
        }
        return AdvanceLifetime(*this);

    case 834:
        if (Hit(*this) && (sequence <= 3 || sequence >= 7)) {
            SetSequence(4);
            speed.x = 0;
            speed.y = 0;
            return;
        }
        if (!sequence) {
            float x = fighter->position.x + fighter->direction * 75 +
                      Cos(fighter->orbit_angle * 3 + parameters[2] * 120) * 20;
            float y = fighter->position.y + 100 +
                      Sin(fighter->orbit_angle * 3 + parameters[2] * 120) * 80;
            ApproachBeamPosition(*this, x, y);
            if (sequence_time >= 16) {
                NextSequence();
                direction = fighter->direction;
                position.x = x;
                position.y = y;
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 1) {
            if (!sequence_time && !frame_time && !frame) {
                FireBeam(*this, 834);
            }
            float x = fighter->position.x + fighter->direction * 75 +
                      Cos(fighter->orbit_angle * 3 + parameters[2] * 120) * 20;
            float y = fighter->position.y + 100 +
                      Sin(fighter->orbit_angle * 3 + parameters[2] * 120) * 80;
            position.x = x;
            position.y = y;
        }
        if (sequence == 1 && BeamEnded(*this, true)) {
            EndBeam(*this);
            return;
        }
        if (sequence == 3) {
            if (ReturnToOwner()) {
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 4) {
            if (speed.x > 5) {
                speed.x = 5;
            }
            if (speed.x < -5) {
                speed.x = -5;
            }
            if (speed.y > 5) {
                speed.y = 5;
            }
            if (speed.y < -5) {
                speed.y = -5;
            }
            speed.y -= 0.5f;
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
            angleZ += 15;
            if (channels.alpha < 20) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
        }
        if (sequence == 5 && !BeamFlash(*this, true)) {
            Retire(*this);
            return;
        }
        if (sequence == 6) {
            if (Hit(*this)) {
                if (action_data[0] <= 1) {
                    ScatterBeam(*this, 20, 60, 30);
                    Retire(*this);
                    return;
                }
            } else if (action_data[0] <= 1 && BeamEnded(*this, true)) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (linked_parent) {
                    FollowParent(*this);
                }
                scale.y += 0.1f;
                if (scale.y > 0.7f) {
                    scale.y = 0.7f;
                    action_data[0] = 1;
                    collision_limit = 10;
                    return;
                }
            }
            if (action_data[0] == 1) {
                BeamContact(*this);
            }
            if (!FadeBeam(*this)) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 7 && sequence_time >= 16) {
            NextSequence();
            return;
        }
        if (sequence == 8) {
            if (!sequence_time && !frame_time && !frame) {
                FireBeam(*this, 834);
            }
            if (BeamEnded(*this, true)) {
                SetSequence(2);
                return;
            }
        }
        return AdvanceLifetime(*this);

    // Circular attacks and thrusts relative to Alice.
    case 849:
        switch (sequence) {
        case 1:
        case 2:
        case 3:
            if (Hit(*this) && sequence <= 3) {
                SetSequence(4);
                return;
            }
            if (fighter->action != 301 && sequence <= 2) {
                SetSequence(3);
                action_values[0] = 0;
                return;
            }
            if (EnteredSequence(*this, 1)) {
                speed.x = 30;
                speed.y = 5;
            }
            if (sequence <= 2) {
                {
                    const float& dx = speed.x;
                    Thrust(*this, dx, 2);
                }
            }
            if (sequence == 3) {
                if (ReturnToOwner()) {
                    return;
                }
                worldX += speed.x;
                position.y += speed.y;
            }
            break;
        case 4:
            if (!Fall(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            width += 0.01f;
            scale.y *= 0.8f;
            if (scale.y <= 0.05f) {
                Retire(*this);
                return;
            }
            SetVelocity(parameters[0], 15);
            Move(*this);
            break;
        case 6:
        case 7:
        case 8:
        case 26:
            if (Hit(*this) && sequence <= 7) {
                SetSequence(4);
                action_values[0] = 0;
                return;
            }
            if (fighter->action != 302 && sequence <= 7) {
                EndCircle(*this);
                return;
            }
            if (sequence == 6) {
                if (linked_parent) {
                    position.x = linked_parent->position.x + direction * action_values[0];
                    position.y = linked_parent->position.y + action_values[1];
                } else {
                    SetSequence(3);
                    FaceOwner(*this);
                    ClearOffset(*this);
                    return;
                }
                action_values[0] += parameters[3] * 5 * Cos(parameters[0]);
                action_values[1] += parameters[3] * 15 * Sin(parameters[0]);
            }
            if (sequence == 7) {
                if (!sequence_time && !frame_time && !frame) {
                    CircleSpark(*this);
                }
                if (linked_parent) {
                    position.x = linked_parent->position.x + direction * action_values[0];
                    position.y = linked_parent->position.y + action_values[1];
                } else {
                    SetSequence(3);
                    FaceOwner(*this);
                    ClearOffset(*this);
                    return;
                }
            }
            if (sequence == 8 || sequence == 26) {
                if ((Hit(*this) || fighter->action != 302) && frame <= 1) {
                    SetFrame(2);
                    return;
                }
                if (EnteredSequence(*this, 8)) {
                    StartCircleMotion(*this);
                }
                {
                    const float& dx = speed.x;
                    CircleMotion(*this, dx, 110, 105);
                }
                if (frame == 1) {
                    fighter->collision = collision;
                }
                if (frame == 2 && frame_time == 10) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 9:
            if (!CircleTrail(*this)) {
                Retire(*this);
                return;
            }
            speed.x = 10;
            position.x += direction * 10.0f;
            break;
        case 10:
            if (UpdateThread(4)) {
                return;
            }
            break;
        case 11:
        case 12:
            if (Hit(*this)) {
                SetSequence(4);
                angleZ = 0;
                action_values[0] = 0;
                return;
            }
            if (fighter->action != 304) {
                SetSequence(3);
                angleZ = 0;
                ClearOffset(*this);
                return;
            }
            StartMotion(*this);
            parameters[1] -= 4;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            {
                const float& dx = speed.x;
                MoveFromOwner(*this, dx, 30, 100);
            }
            if (collision != kNoContact) {
                fighter->collision = collision;
            }
            if (sequence == 12) {
                if (sequence_time >= 3) {
                    collision_limit = 0;
                }
                if (sequence_time >= 10) {
                    SetSequence(3);
                    angleZ = 0;
                    ClearOffset(*this);
                    return;
                }
            }
            break;
        case 13:
            if (!CircleTrail(*this)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 14:
        case 15:
        case 16:
            if (Hit(*this) && sequence <= 15) {
                SetSequence(4);
                action_values[0] = 0;
                return;
            }
            if ((fighter->action != 307 || fighter->sequence == 1) && sequence <= 15) {
                EndCircle(*this);
                return;
            }
            if (sequence == 14) {
                if (linked_parent) {
                    position.x = linked_parent->position.x + direction * action_values[0];
                    position.y = linked_parent->position.y + action_values[1];
                } else {
                    SetSequence(3);
                    FaceOwner(*this);
                    ClearOffset(*this);
                    return;
                }
                action_values[0] += Cos(parameters[0]) * 5;
                action_values[1] += Sin(parameters[0]) * 10;
            }
            if (sequence == 15) {
                if (!sequence_time && !frame_time && !frame) {
                    CircleSpark(*this);
                }
                if (linked_parent) {
                    position.x = linked_parent->position.x + direction * action_values[0];
                    position.y = linked_parent->position.y + action_values[1];
                } else {
                    SetSequence(3);
                    FaceOwner(*this);
                    ClearOffset(*this);
                    return;
                }
            }
            if (sequence == 16) {
                if ((Hit(*this) || fighter->action != 307 || fighter->sequence == 1) && frame <= 1) {
                    SetFrame(2);
                    return;
                }
                if (!sequence_time && !frame_time && !frame) {
                    StartCircleMotion(*this);
                }
                {
                    const float& dx = speed.x;
                    CircleMotion(*this, dx, 50, 140);
                }
                if (fighter->action == 307 && fighter->sequence == 0) {
                    fighter->collision = collision;
                }
                if (frame == 2 && frame_time == 10) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 17:
        case 18:
            if (Hit(*this) && sequence <= 18) {
                SetSequence(4);
                action_values[0] = 0;
                return;
            }
            if (fighter->action != 308 && sequence <= 18) {
                EndCircle(*this);
                return;
            }
            if (sequence == 17) {
                CircleWindup(*this);
            }
            if (sequence == 18) {
                DiagonalThrust(*this, 45, 25, 95);
                if (sequence_time >= 26) {
                    EndCircle(*this);
                    return;
                }
            }
            break;
        case 19:
        case 20:
            if (Hit(*this)) {
                SetSequence(4);
                return;
            }
            if (fighter->action != 408 && sequence <= 20) {
                SetSequence(3);
                action_values[0] = 0;
                FaceOwner(*this);
                return;
            }
            if (EnteredSequence(*this, 19)) {
                speed.x = 30;
                speed.y = 5;
            }
            if (sequence <= 20) {
                {
                    const float& dx = speed.x;
                    Thrust(*this, dx, 20);
                }
            }
            break;
        case 21:
            StartRing(*this);
            if (Hit(*this)) {
                SetSequence(4);
                return;
            }
            if (fighter->action != 418) {
                SetSequence(3);
                FaceOwner(*this);
                action_values[0] = 0;
                return;
            }
            OrbitDoll(*this, false);
            if (!RingContact(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 22:
            if (!DollRing(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 23:
            StartRing(*this);
            if (Hit(*this)) {
                SetSequence(4);
                return;
            }
            if (fighter->action != 418) {
                SetSequence(3);
                FaceOwner(*this);
                action_values[0] = 0;
                return;
            }
            OrbitDoll(*this, true);
            if (!RingContact(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 24:
        case 25:
            if (Hit(*this) && sequence <= 24) {
                SetSequence(4);
                action_values[0] = 0;
                return;
            }
            if ((fighter->action != 309 || fighter->sequence == 4) && sequence <= 24) {
                EndCircle(*this);
                return;
            }
            if (sequence == 24) {
                CircleWindup(*this);
            }
            if (sequence == 25) {
                DiagonalThrust(*this, -45, 30, 120);
                if (sequence_time >= 18) {
                    EndCircle(*this);
                    return;
                }
            }
            break;
        }
        if (Advance()) {
            Retire(*this);
            return;
        }
        if (sequence == 2 && frame >= 1 && !frame_time) {
            CircleAttack(*this);
        }
        if (sequence == 20 && frame >= 1 && !frame_time) {
            CircleAttack(*this);
        }
        if (EnteredSequence(*this, 21)) {
            SetSequence(3);
        }
        if (EnteredSequence(*this, 3)) {
            FaceOwner(*this);
            action_values[0] = 0;
        }
        if (EnteredSequence(*this, 12)) {
            fighter->PlayCommonSound(27);
            float args[3] = {parameters[0], 3, 13};
            Spawn(849, position.x, position.y, direction, 1, args, 3);
        }
        return;

    // Spell effects and their child objects.
    case 850:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (!sequence) {
            if (!fighter->time_stop) {
                ignore_time_stop = 0;
            }
            angleZ += 30;
            if (position.y + speed.y <= GroundHeight()) {
                SpellImpact(*this, 850, 21);
                speed.y = -speed.y * 0.5f;
                speed.x *= 0.2f;
                return;
            }
            speed.y -= 1;
            Move(*this);
        }
        if (sequence == 1 && !SpellDebris(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 2) {
            CheckGraze(0);
            scale.y = width -= 0.005f;
            if (channels.alpha <= 5) {
                Retire(*this);
                return;
            }
            channels.alpha -= 5;
            channels.green -= 5;
            channels.blue -= 5;
        }
        if (sequence == 3 && !SpellRing(*this, 0.2f)) {
            Retire(*this);
            return;
        }
        if (sequence == 4 && !SpellFlash(*this, 0.01f)) {
            Retire(*this);
            return;
        }
        if (sequence == 5 && !SpellSpark(*this, false)) {
            Retire(*this);
            return;
        }
        return AdvanceLifetime(*this);

    case 851:
        if (sequence <= 1) {
            MoveAnchor(*this);
        }
        if (!sequence && action_values[2] == 1) {
            fighter->PlayCharacterSound(39);
            OpenAnchor(*this);
            return;
        }
        if (sequence == 1) {
            if (!sequence_time) {
                float args[4];
                args[0] = 0;
                args[1] = 0;
                args[2] = 5;
                args[3] = 0;
                SpawnChild(851, position.x, position.y, direction, 1, args, 4);
            }
            CheckGraze(0);
            if (collision != AttackObject::kNoContact && ++action_data[2] >= 30) {
                action_data[2] = 0;
                collision = AttackObject::kNoContact;
                collision_limit = 1;
            }
            if (sequence_time >= 120) {
                collision_limit = 0;
                NextSequence();
                layer = -1;
                action_values[0] = 0;
                FaceOwner(*this);
                return;
            }
        }
        if (sequence == 2) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4 && UpdateThread(3)) {
            return;
        }
        if (sequence == 5 && !AnchorRing(*this)) {
            Retire(*this);
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            StartReturn(*this);
        }
        return;

    case 852:
        if (Hit(*this) && sequence <= 3) {
            SetSequence(4);
            speed.x = 0;
            speed.y = 0;
            return;
        }
        if (!sequence) {
            ApproachBeamOwner(*this);
            if (sequence_time >= 16) {
                NextSequence();
                direction = fighter->direction;
                position.x = fighter->position.x + direction * 50;
                position.y = fighter->position.y + 115;
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 1) {
            if (!sequence_time && !frame_time && !frame) {
                FireBeam(*this, 852, 23);
            }
            position.x = fighter->position.x + direction * 50;
            position.y = fighter->position.y + 115;
        }
        if (sequence == 1 && ((fighter->action != 602 && fighter->action != 652) ||
                              ((fighter->action == 602 || fighter->action == 652) && fighter->sequence >= 3))) {
            EndBeam(*this);
            return;
        }
        if (sequence == 3) {
            if (ReturnToOwner()) {
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 4 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 5 && !SpellEmitter(*this, false)) {
            Retire(*this);
            return;
        }
        if (sequence == 6) {
            if (Hit(*this)) {
                if (action_data[0] <= 1) {
                    Retire(*this);
                    return;
                }
            } else if (action_data[0] <= 1 && EndSpellBeam(*this)) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (linked_parent) {
                    FollowParent(*this);
                }
                scale.y += 0.15f;
                if (scale.y > 1) {
                    scale.y = 1;
                    action_data[0] = 1;
                    collision_limit = 20;
                    return;
                }
            }
            if (action_data[0] == 1) {
                if (sequence_time % 2 == 0) {
                    float args[3] = {0, 0, 7};
                    SpawnChild(852, position.x + direction * static_cast<float>(RandomRange(960)),
                               position.y, direction, 1, args, 3);
                }
                BeamContact(*this);
            }
            if (!FadeBeam(*this)) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 7) {
            scale.y = width += 0.05f;
            angleZ += 30;
            if (linked_parent) {
                position.y = linked_parent->position.y;
            }
            if (Hit(*this) || channels.alpha < 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            position.x += direction * 25;
            if (position.x > 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
        }
        return AdvanceLifetime(*this);

    case 853:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (!sequence) {
            angleZ += 30;
            if (position.y + speed.y <= GroundHeight()) {
                SpellImpact(*this, 853, 25);
                speed.y = 17.5f;
                speed.x *= 0.2f;
                return;
            }
            speed.y -= 2;
            Move(*this);
        }
        if (sequence == 1 && !SpellDebris(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 2) {
            CheckGraze(0);
            scale.y = width -= 0.005f;
        }
        if (sequence == 3 && !SpellRing(*this, 0.3f)) {
            Retire(*this);
            return;
        }
        if (sequence == 4 && !SpellFlash(*this, 0.05f)) {
            Retire(*this);
            return;
        }
        if (sequence == 5 && !SpellSpark(*this, true)) {
            Retire(*this);
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 3)) {
            Retire(*this);
        }
        return;

    case 854:
        if (sequence <= 1) {
            if (parameters[3] <= 359) {
                OrbitAnchor(*this, 4, 150);
            } else {
                OrbitAnchor(*this, -4, 250);
            }
        }
        if (!sequence) {
            collision_limit = 0;
            if (action_values[2] <= 2) {
                OpenAnchor(*this);
                return;
            }
        }
        if (sequence == 1) {
            if (!sequence_time) {
                float args[4];
                args[0] = 0;
                args[1] = 0;
                args[2] = parameters[3] < 360 ? 5.0f : 6.0f;
                args[3] = 0;
                SpawnChild(854, position.x, position.y, direction, 1, args, 4);
            }
            CheckGraze(0);
            if (collision != AttackObject::kNoContact && ++action_data[2] >= 30) {
                action_data[2] = 0;
                collision = AttackObject::kNoContact;
                collision_limit = 1;
            }
            if (sequence_time >= 120) {
                collision_limit = 0;
                NextSequence();
                layer = -1;
                action_values[0] = 0;
                FaceOwner(*this);
                return;
            }
        }
        if (sequence == 2) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4 && UpdateThread(3)) {
            return;
        }
        if ((sequence == 5 || sequence == 6) && !AnchorRing(*this)) {
            Retire(*this);
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            StartReturn(*this);
        }
        return;

    case 855:
        if (Hit(*this) && sequence <= 3) {
            SetSequence(4);
            speed.x = 0;
            speed.y = 0;
            return;
        }
        if (!sequence) {
            float x = fighter->position.x + fighter->direction * 75 +
                      (action_values[4] * 0.25f + 20) * Cos(fighter->orbit_angle * 4 + parameters[3] * 60);
            float y = fighter->position.y + 100 +
                      (action_values[4] + 80) * Sin(fighter->orbit_angle * 4 + parameters[3] * 60);
            ApproachBeamPosition(*this, x, y);
            if (sequence_time >= 16) {
                NextSequence();
                direction = fighter->direction;
                position.x = x;
                position.y = y;
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 1) {
            if (!sequence_time && !frame_time && !frame) {
                FireBeam(*this, 855, 27);
            }
            float x = fighter->position.x + fighter->direction * 75 +
                      (action_values[4] * 0.25f + 20) * Cos(fighter->orbit_angle * 4 + parameters[3] * 60);
            float y = fighter->position.y + 100 +
                      (action_values[4] + 80) * Sin(fighter->orbit_angle * 4 + parameters[3] * 60);
            action_values[4] += 2;
            position.x = x;
            position.y = y;
        }
        if (sequence == 1 && (fighter->action != 605 || fighter->sequence >= 3)) {
            EndBeam(*this);
            return;
        }
        if (sequence == 3) {
            if (ReturnToOwner()) {
                return;
            }
            {
                const float& dx = speed.x;
                position.x += dx;
            }
            position.y += speed.y;
        }
        if (sequence == 4 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 5 && !SpellEmitter(*this, true)) {
            Retire(*this);
            return;
        }
        if (sequence == 6) {
            if (Hit(*this)) {
                if (action_data[0] <= 1) {
                    Retire(*this);
                    return;
                }
            } else if (action_data[0] <= 1 && fighter->action != 605) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (linked_parent) {
                    FollowParent(*this);
                }
                scale.y += 0.1f;
                if (scale.y > 0.5f) {
                    scale.y = 0.5f;
                    action_data[0] = 1;
                    collision_limit = 10;
                    return;
                }
            }
            if (action_data[0] == 1) {
                BeamContact(*this);
            }
            if (!FadeBeam(*this)) {
                Retire(*this);
                return;
            }
        }
        return AdvanceLifetime(*this);

    case 856:
        if (Hit(*this) && sequence <= 5) {
            SetSequence(6);
        }
        if (!sequence) {
            StartMotion(*this);
            parameters[1] -= 1;
            if (parameters[1] <= 0) {
                parameters[1] = 0;
                direction = -direction;
                NextSequence();
                return;
            }
            Move(*this);
        }
        if (sequence == 1 && sequence_time >= 10) {
            NextSequence();
            return;
        }
        if (sequence == 3) {
            if (!sequence_time) {
                fighter->PlayCharacterSound(29);
                float args[4];
                args[0] = -(static_cast<int>(parameters[3]) % 4 * 8) + 60.0f;
                args[1] = 0;
                args[2] = 8;
                args[3] = parameters[3];
                SpawnChild(856, position.x + direction * 20, position.y + 5, direction, 1, args, 4);
            }
            if (sequence_time >= 120) {
                NextSequence();
            }
        }
        if (sequence == 5) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 6 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 7 && UpdateThread(6)) {
            return;
        }
        if (sequence == 8) {
            angleZ += action_values[0];
            action_values[0] *= 0.9f;
            if (collision == kClashCanceled || !linked_parent ||
                linked_parent->sequence == 6 || linked_parent->sequence == 5) {
                Retire(*this);
                return;
            }
            if (linked_parent->sequence == 4) {
                SetFrame(2);
                return;
            }
            if (!frame && sequence_time >= 10) {
                scale.y += 0.15f;
                if (scale.y >= 2) {
                    collision_limit = 4;
                    scale.y = 2;
                    NextFrame();
                }
            }
            if (frame == 1) {
                scale.y = (sequence_time & 2) * 0.2f + 2;
                CheckGraze(0);
                ReleaseContact(*this, 7);
            }
            if (frame == 2) {
                scale.y *= 0.8f;
                if (frame_time >= 20) {
                    Retire(*this);
                    return;
                }
            }
        }
        if (sequence == 9) {
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            if (!action_data[0]) {
                scale.y = width = sequence_time % 2 * 0.2f + 1;
                if (linked_parent->frame == 2) {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                scale.y *= 0.9f;
                if (frame_time >= 60) {
                    Retire(*this);
                    return;
                }
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            StartReturn(*this);
        }
        return;

    case 857:
        if (sequence == 0 || sequence == 1) {
            if (fighter->hp <= 0) {
                SetSequence(5);
                return;
            }
            if (!sequence) {
                parameters[1] -= 2;
                if (parameters[1] < 0) {
                    parameters[1] = 0;
                    NextSequence();
                    return;
                }
            }
            if (sequence == 1) {
                if (sequence_time == 10) {
                    fighter->PlayCharacterSound(30);
                    // The supplied angle replaces the angle to the opponent.
                    action_values[0] = -Atan2(opponent->position.y + 100 - position.y,
                                             direction * (opponent->position.x - position.x));
                    action_values[0] = parameters[3];
                    float args[3] = {0, 0, 3};
                    SpawnChild(857, position.x + direction * 40, position.y + 5, direction, 1, args, 3);
                    args[0] = action_values[0];
                    args[1] = 0;
                    args[2] = 2;
                    SpawnChild(857, position.x + direction * 40, position.y + 5, direction, -1, args, 3);
                }
                if (sequence_time == 20) {
                    LaunchSpoke(*this, 90);
                }
                if (sequence_time == 30) {
                    LaunchSpoke(*this, 180);
                }
                if (sequence_time == 40) {
                    LaunchSpoke(*this, 270);
                }
                if (sequence_time <= 300) {
                    action_values[1] += action_values[2];
                    action_values[2] += 0.01f;
                }
                if (sequence_time >= 300 || action_data[0] >= 95) {
                    StopSpokes(*this);
                    return;
                }
            }
            StartMotion(*this);
            Move(*this);
        }
        if (sequence == 2 && !UpdateSpoke(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 3 && !UpdateHub(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4) {
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            FollowParent(*this);
            scale.y = width += 0.2f;
            if (!Fade(*this, 8)) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 5 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 6) {
            if (ReturnToOwner()) {
                return;
            }
            worldX += speed.x;
            position.y += speed.y;
        }
        if (sequence == 7 && UpdateThread(5)) {
            return;
        }
        if (sequence == 8) {
            if (fighter->hp > 0) {
                if (sequence_time >= 30) {
                    SetSequence(6);
                    return;
                }
            } else {
                return SetSequence(5);
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            StartReturn(*this);
        }
        return;

    // Player-controlled doll and the line connecting it to Alice.
    case 858: {
        const float& velocity = speed.x;
        if (sequence != 15 && sequence <= 19 && fighter->action >= 50 && fighter->action <= 149) {
            SetSequence(15);
            speed.x = 0;
            speed.y = 0;
            return;
        }
        if (sequence != 15 && sequence != 16 && sequence <= 19 &&
            (fighter->action != 608 || fighter->sequence > 1)) {
            SetSequence(15);
            speed.x = -10;
            speed.y = 12;
            render_mode = kGrayscale;
            DollBurst(*this, 858, 37);
            fighter->PlayCharacterSound(6);
            fighter->ShakeCamera(8);
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            action_data[3] = 0;
            SteerDoll(*this);
            if (Pressed(*this, 0) && StrikeCommand(*this, 0)) {
                return;
            }
            if (Pressed(*this, 1)) {
                StartFiring(*this, 11);
                return;
            }
            if (Pressed(*this, 2)) {
                StartFiring(*this, 13);
                return;
            }
            position.x += velocity * direction;
            position.y += speed.y;
            ClampControlled(*this);
            break;
        case 2:
            if (EnteredSequence(*this, 2)) {
                collision = kNoContact;
                action_data[1] = 0;
                speed.x = 30;
                speed.y = 2;
            }
            speed.x -= 3;
            if (speed.x <= 1) {
                speed.x = 1;
            }
            speed.y -= 0.5f;
            if (speed.y < 0.5f) {
                speed.y = 0.5f;
            }
            if (frame >= 2) {
                if (collision != kNoContact) {
                    action_data[1] = 1;
                }
                if (sequence_time % 2 == 0 && frame >= 1 && frame <= 7) {
                    action_values[2] = RandomRange(90) - 45.0f;
                    float args[3] = {action_values[2], 0, 21};
                    Spawn(858, position.x + Cos(-action_values[2]) * 100 * direction,
                          position.y + Sin(-action_values[2]) * 100, direction, 1, args, 3);
                }
            }
            if (Pressed(*this, 0) && action_data[1] == 1 && StrikeCommand(*this, 2)) {
                return;
            }
            if (Pressed(*this, 1) && action_data[1] == 1) {
                StartFiring(*this, 11);
                return;
            }
            if (Pressed(*this, 2) && action_data[1] == 1) {
                StartFiring(*this, 13);
                return;
            }
            Move(*this);
            ClampControlled(*this);
            break;
        case 3:
        case 4:
        case 5:
            if (EnteredSequence(*this, 3)) {
                speed.x = 0;
                speed.y = 0;
                collision = kNoContact;
            }
            if (sequence == 4 && sequence_time >= 16) {
                NextSequence();
                return;
            }
            if (sequence >= 4) {
                speed.x -= 3;
                if (speed.x <= 0.5f) {
                    speed.x = 0.5f;
                }
            }
            if (Pressed(*this, 0) && collision != kNoContact && action_data[3] <= 1 && StrikeCommand(*this, 3)) {
                return;
            }
            if (Pressed(*this, 1) && collision != kNoContact) {
                StartFiring(*this, 11);
                return;
            }
            if (Pressed(*this, 2) && collision != kNoContact) {
                StartFiring(*this, 13);
                return;
            }
            Move(*this);
            ClampControlled(*this);
            break;
        case 6:
            if (EnteredSequence(*this, 6)) {
                speed.x = 0;
                speed.y = 0;
                collision = kNoContact;
            }
            angleZ += 40;
            SlowStrike(*this);
            if (sequence_time >= 9) {
                angleZ = 0;
                NextSequence();
                fighter->PlayCharacterSound(7);
                float args[3] = {45, 25, 22};
                SpawnChild(858, position.x + direction * 105, position.y - 105, direction, 1, args, 3);
                parameters[0] = 45;
                parameters[1] = 35;
                collision_limit = 1;
                collision = kNoContact;
                return;
            }
            Move(*this);
            ClampControlled(*this);
            break;
        case 7:
            SlowDive(*this, 2);
            if (sequence_time >= 20) {
                NextSequence();
                return;
            }
            if (Pressed(*this, 0) && collision != kNoContact && action_data[3] <= 1 && StrikeCommand(*this, 7)) {
                return;
            }
            if (Pressed(*this, 1) && collision != kNoContact) {
                StartFiring(*this, 11);
                return;
            }
            if (Pressed(*this, 2) && collision != kNoContact) {
                StartFiring(*this, 13);
                return;
            }
            Move(*this);
            ClampControlled(*this);
            break;
        case 8:
            SlowDive(*this, 5);
            if (sequence_time >= 30) {
                SetSequence(0);
                return;
            }
            if (Pressed(*this, 1) && collision != kNoContact) {
                StartFiring(*this, 11);
                return;
            }
            if (Pressed(*this, 2) && collision != kNoContact) {
                StartFiring(*this, 13);
                return;
            }
            Move(*this);
            ClampControlled(*this);
            break;
        case 9:
            if (EnteredSequence(*this, 9)) {
                action_data[1] = 0;
                speed.x = 0;
                speed.y = 0;
                collision = kNoContact;
            }
            SlowStrike(*this);
            Move(*this);
            ClampControlled(*this);
            break;
        case 10:
            if (!sequence_time) {
                float args[3] = {0, 0, 23};
                SpawnChild(858, position.x, position.y, direction, 1, args, 3);
            }
            if (!(sequence_time % 15)) {
                fighter->PlayCharacterSound(4);
            }
            if (collision != kNoContact) {
                action_data[1] = 1;
                if (++action_data[0] >= 4) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            if (sequence_time >= 45) {
                SetSequence(0);
                if (position.x - fighter->position.x > 0) {
                    direction = 1;
                }
                if (position.x - fighter->position.x < 0) {
                    direction = -1;
                }
                return;
            }
            speed.y *= 0.95f;
            speed.x *= 0.95f;
            if (Pressed(*this, 0) && action_data[1] == 1 && action_data[3] <= 1 && StrikeCommand(*this, 10)) {
                return;
            }
            if (Pressed(*this, 1) && action_data[1] == 1) {
                StartFiring(*this, 11);
                return;
            }
            if (Pressed(*this, 2) && action_data[1] == 1) {
                StartFiring(*this, 13);
                return;
            }
            Move(*this);
            ClampControlled(*this);
            break;
        case 11:
            action_data[0] = 0;
            SteerFiring(*this, 4);
            position.x += velocity * direction;
            position.y += speed.y;
            ClampControlled(*this);
            break;
        case 12:
            if (sequence_time % 2 == 0 && action_data[0] <= 9) {
                ControlledVolley(*this);
            }
            if (sequence_time >= 18 && Pressed(*this, 2)) {
                StartFiring(*this, 13);
                return;
            }
            if (sequence_time >= 40) {
                SetSequence(0);
            }
            SteerFiring(*this, 4);
            position.x += velocity * direction;
            position.y += speed.y;
            ClampControlled(*this);
            break;
        case 13:
            action_data[0] = 0;
            SteerFiring(*this, 2);
            position.x += velocity * direction;
            position.y += speed.y;
            ClampControlled(*this);
            break;
        case 14:
            SteerFiring(*this, 2);
            if (EnteredSequence(*this, 14)) {
                fighter->PlayCharacterSound(9);
                float args[3] = {0, 0, 33};
                SpawnChild(858, position.x + direction * 20, position.y + 5, direction, 1, args, 3);
            }
            if (sequence_time >= 75) {
                SetSequence(0);
            }
            position.x += velocity * direction;
            position.y += speed.y;
            ClampControlled(*this);
            break;
        case 15:
            if (speed.x > 5) {
                speed.x = 5;
            }
            if (speed.x < -5) {
                speed.x = -5;
            }
            if (speed.y > 5) {
                speed.y = 5;
            }
            if (speed.y < -5) {
                speed.y = -5;
            }
            speed.y -= 0.5f;
            angleZ += 15;
            if (channels.alpha < 20) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
            Move(*this);
            break;
        case 16:
            if (ReturnToOwner()) {
                return;
            }
            position.x += velocity;
            position.y += speed.y;
            break;
        case 20:
            if (UpdateThread(15)) {
                return;
            }
            break;
        case 21:
            width += 0.01f;
            scale.y *= 0.8f;
            if (scale.y <= 0.05f) {
                Retire(*this);
                return;
            }
            SetVelocity(parameters[0], 15);
            Move(*this);
            break;
        case 22:
            if (!action_data[0]) {
                if (linked_parent) {
                    if (linked_parent->sequence != 4 && linked_parent->sequence != 7) {
                        action_data[0] = 1;
                    } else {
                        direction = linked_parent->direction;
                        FollowParent(*this);
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y *= 0.95f;
                if (!Fade(*this, 20)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 23:
            angleZ += 25;
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            FollowParent(*this);
            if (linked_parent->sequence != 10) {
                if (channels.alpha < 20) {
                    Retire(*this);
                    return;
                }
                width += 0.1f;
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                scale.x += 0.1f;
                if (scale.x > 3) {
                    width = 2.5f;
                }
                scale.y = width;
                if (channels.alpha <= 225) {
                    channels.alpha += 30;
                } else {
                    channels.alpha = 255;
                }
            }
            Move(*this);
            break;
        case 24:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            FollowParent(*this);
            if (linked_parent->sequence == 15 || linked_parent->sequence == 16) {
                Retire(*this);
                return;
            }
            break;
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
            if (!frame) {
                SetHue(static_cast<int>(parameters[3]) + sequence_time * 4);
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                if (collision != kNoContact) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    NextFrame();
                    float args[4] = {0, 0, 7, sequence_time * 4.0f + parameters[3]};
                    Spawn(800, position.x, position.y, direction, 1, args, 4);
                    return;
                }
                if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -160) {
                    Retire(*this);
                    return;
                }
                StartMotion(*this);
                Move(*this);
            }
            if (frame == 1) {
                scale.y = width *= 0.85f;
                if (channels.alpha <= 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
            }
            break;
        case 33:
            if (linked_parent) {
                if (!action_data[0]) {
                    if (linked_parent->sequence != 14) {
                        action_data[0] = 1;
                    }
                    if (sequence_time < 45) {
                        position.x = linked_parent->position.x + direction * 60;
                        position.y = linked_parent->position.y + 5;
                        scale.y = width = (sequence_time & 2) * 0.2f + 1;
                    } else {
                        action_data[0] = 1;
                    }
                    if (Hit(*this)) {
                        Retire(*this);
                        return;
                    }
                }
            } else {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                scale.y = width *= 0.85f;
                if (width < 0.02f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 34:
            if (linked_parent) {
                if (action_data[0] <= 1 && linked_parent->action_data[0] == 1) {
                    action_data[0] = 2;
                }
                if (!action_data[0]) {
                    FollowParent(*this);
                    scale.y += 0.1f;
                    if (scale.y > 0.75f) {
                        scale.y = 0.75f;
                        action_data[0] = 1;
                        collision_limit = 10;
                        return;
                    }
                }
                if (action_data[0] == 1) {
                    FollowParent(*this);
                    if (linked_parent->action_data[0] == 1) {
                        action_data[0] = 2;
                    }
                    CheckGraze(0);
                    if (collision != kNoContact && ++action_data[1] >= 3) {
                        action_data[1] = 0;
                        collision = kNoContact;
                    }
                }
            } else {
                action_data[0] = 2;
            }
            if (!FadeBeam(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 35:
            if (!BurstRing(*this, 0.02f)) {
                Retire(*this);
                return;
            }
            break;
        case 36:
            if (!BurstFlash(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 37:
            if (!BurstCore(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        Advance();
        if (EnteredSequence(*this, 3)) {
            SetSequence(0);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            float args[3] = {0, 0, 22};
            SpawnChild(858, position.x + direction * 40, position.y, direction, 1, args, 3);
            collision_limit = 1;
            collision = kNoContact;
            fighter->PlayCharacterSound(7);
            speed.x = 40;
            speed.y = 0;
        }
        if (EnteredSequence(*this, 6) || EnteredSequence(*this, 9)) {
            SetSequence(0);
            return;
        }
        if (EnteredSequence(*this, 10)) {
            speed.y = 15;
            speed.x = action_values[4] * 15;
            action_data[0] = 0;
        }
        if (EnteredSequence(*this, 11) || EnteredSequence(*this, 13) || EnteredSequence(*this, 15)) {
            SetSequence(0);
            return;
        }
        if (sequence == 2) {
            if (frame >= 2 && frame <= 6 && !frame_time) {
                fighter->PlayCommonSound(28);
                collision_limit = 1;
                if (collision != kNoContact) {
                    action_data[0] = 1;
                }
                collision = kNoContact;
            }
            if (EnteredFrame(*this, 8) && action_data[0] > 0) {
                collision = kHitContact;
            }
        }
        return;
    }

    case 859:
        switch (sequence) {
        case 1:
        case 2:
            if (!HoldingThread(*this)) {
                SetSequence(3);
                return;
            }
            if (sequence == 2) {
                CheckGraze(0);
                CheckCancel(0);
                RearmThread(*this);
                if (!(sequence_time % 3)) {
                    float args[3];
                    args[0] = RandomRange(360);
                    args[1] = RandomRange(15) + 5.0f;
                    args[2] = 6;
                    Spawn(859, position.x, position.y, direction, -1, args, 3);
                }
            }
            break;
        case 3:
            if (!Fall(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            CheckGraze(0);
            CheckCancel(0);
            if (!HoldingThread(*this)) {
                Retire(*this);
                return;
            }
            SetExtraBox(0, 40, static_cast<int>(width * 256), -40, static_cast<short>(angleZ), 0, 0);
            if (UpdateThread(6)) {
                return;
            }
            RearmThread(*this);
            break;
        case 5:
            if (!action_data[0]) {
                if (!linked_parent || linked_parent->sequence != 2) {
                    action_data[0] = 1;
                } else {
                    FollowParent(*this);
                }
            } else if (!FadeThread(*this, 0.98f)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            StartMotion(*this);
            parameters[1] *= 0.95f;
            if (!FadeThread(*this, 0.99f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            float args[3] = {0, 0, 5};
            SpawnChild(859, position.x, position.y, direction, -1, args, 3);
        }
        return;

    case 860:
        if (Hit(*this) && sequence <= 1) {
            SetSequence(3);
        }
        if (!sequence) {
            Move(*this);
        }
        if (sequence >= 1 && sequence <= 2) {
            Retreat(*this);
        }
        if (sequence == 2 && !Fade(*this, 10)) {
            Retire(*this);
            return;
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 4) {
            width += 0.05f;
            scale.y *= 0.8f;
            if (scale.y <= 0.01f) {
                Retire(*this);
                return;
            }
            speed.x = 10;
            position.x += direction * speed.x;
        }
        if (sequence == 5) {
            scale.y = width += 0.05f;
            if (!Fade(*this, 30)) {
                Retire(*this);
                return;
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 25;
            fighter->PlayCharacterSound(12);
            float args[3] = {0, 0, 4};
            Spawn(860, position.x + direction * 130, position.y + 4, direction, layer, args, 3);
        }
        return;

    case 861:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (position.y + speed.y <= GroundHeight()) {
                speed.x = 0;
                speed.y = 0;
                NextSequence();
                position.y = GroundHeight();
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            break;
        case 1:
            if (hp < 0) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            speed.x = 2;
            speed.y = 0;
            if (position.y > GroundHeight()) {
                SetSequence(0);
                return;
            }
            if (NearRunner(*this, 2500) || position.y < GroundHeight() || hp < 0) {
                BurstSpellRunner(*this, true, false);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            CheckGraze(0);
            scale.y = width -= 0.01f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            return AdvanceLifetime(*this);
        case 3:
            if (!BurstRing(*this, 0.02f)) {
                Retire(*this);
                return;
            }
            return AdvanceLifetime(*this);
        case 4:
            if (!BurstFlash(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!BurstColumn(*this, 861)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!SpentDoll(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 7:
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight() + action_values[2] && speed.y < 0) {
                SetSequence(10);
                position.y = GroundHeight() + action_values[2];
                speed.y = 0;
                return;
            }
            if ((Square(position.x - opponent->position.x) <= 10000 &&
                 Square(position.y - opponent->position.y) <= 10000) || hp < 0) {
                BurstSpellRunner(*this, false, false);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 8:
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight() + action_values[2] || NearRunner(*this, 2500) ||
                position.y < GroundHeight() + action_values[2] || hp < 0) {
                BurstSpellRunner(*this, false, false);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 9:
            if (hp < 0) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            if (position.y + speed.y <= GroundHeight() + action_values[2]) {
                speed.x = 0;
                speed.y = 0;
                NextSequence();
                position.y = GroundHeight() + action_values[2];
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            break;
        case 10:
            if (hp < 0) {
                SetSequence(6);
                speed.x = 0;
                speed.y = 7.5f;
                return;
            }
            speed.x = action_values[0];
            speed.y = 0;
            if (position.y > GroundHeight() + action_values[2]) {
                SetSequence(9);
                return;
            }
            if (action_data[1] == 1 && InFront(*this) && opponent->position.y <= position.y) {
                SetSequence(8);
                CreateEffect(1, position.x, position.y, direction, 1);
                fighter->PlayCommonSound(1);
                speed.x += 3;
                speed.y = 8;
                return;
            }
            if (action_data[1] == 2 && InFront(*this) && opponent->position.y > position.y) {
                action_data[0] = 1;
                SetSequence(7);
                speed.x = 4;
                speed.y = 15;
                return;
            }
            if (NearRunner(*this, 2500) || position.y < GroundHeight() + action_values[2] || hp < 0) {
                BurstSpellRunner(*this, true, true);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        return AdvanceLifetime(*this);

    // Story attacks and difficulty-dependent patterns.
    case 900:
        if (sequence <= 4 && (fighter->IsHit() || hp < 0)) {
            SetSequence(5);
            speed.x *= 0.25f;
            speed.y *= 0.25f;
            return;
        }
        if (!sequence) {
            angleZ += 20;
            parameters[1] *= 0.97f;
            StartMotion(*this);
            if (parameters[1] <= 1) {
                speed.y = 0;
                speed.x = 0;
                angleZ = 0;
                NextSequence();
                layer = 1;
                return;
            }
            Move(*this);
        }
        if (sequence == 1 && sequence_time >= 0) {
            NextSequence();
            FaceStoryTarget(*this);
            return;
        }
        if (sequence == 3 && StoryVolley(*this)) {
            return;
        }
        if (sequence == 4) {
            TurnTowardOpponent(0, 2, 100);
            parameters[1] += 0.75f;
            StartMotion(*this);
            angleZ = parameters[0];
            if (position.x > 1480 || position.x < -100 || position.y > 1000) {
                Retire(*this);
                return;
            }
            if (sequence_time % 3 == 0) {
                float args[3] = {0, 0, 6};
                Spawn(902, position.x, position.y, direction, -1, args, 3);
            }
            if (position.y <= GroundHeight() ||
                (opponent->position.x - position.x) * (opponent->position.x - position.x) +
                (opponent->position.y + 100 - position.y) * (opponent->position.y + 100 - position.y) <= 5625) {
                ShakeCamera(5);
                NextSequence();
                DollBurst(*this, 902);
                fighter->PlayCharacterSound(6);
                return;
            }
            Move(*this);
        }
        if (sequence == 5 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 6 && UpdateThread(5)) {
            return;
        }
        if (sequence == 7) {
            SlowDoll(*this);
            if (collision != kNoContact && ++action_data[1] >= 5) {
                action_data[1] = 0;
                collision = kNoContact;
            }
            if (accumulated_damage > 0) {
                SetSequence(4);
                return;
            }
            if (action_data[0] >= 90) {
                SetSequence(4);
                layer = -1;
                FaceOwner(*this);
                return;
            }
            ++action_data[0];
            Move(*this);
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 3)) {
            action_values[1] = RandomRange(7);
        }
        return;

    case 901:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence <= 6) {
            if (!frame) {
                if (collision != kNoContact || sequence_time >= 20 || fighter->IsHit()) {
                    NextFrame();
                    return;
                }
                if (DollOutside(*this)) {
                    Retire(*this);
                    return;
                }
                StartMotion(*this);
                Move(*this);
            }
            if (frame == 1) {
                scale.y = width *= 0.85f;
                if (channels.alpha <= 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
            }
        } else {
            scale.y = width *= 0.9f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
        }
        return AdvanceLifetime(*this);

    case 902:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 4)) {
                Retire(*this);
                return;
            }
            if (position.y + speed.y <= GroundHeight() || hp < 0) {
                ShakeCamera(5);
                NextSequence();
                DollBurst(*this, 815);
                fighter->PlayCharacterSound(6);
                position.y = GroundHeight();
                speed.y = -speed.y;
                speed.x *= 0.2f;
                return;
            }
            if (collision == kHitContact || collision == kArmoredHit) {
                AttachToOpponent(*this);
                return;
            }
            if (DollOutside(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            Move(*this);
            break;
        case 1:
            render_mode = kGrayscale;
            if (!SpentDoll(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            CheckGraze(0);
            scale.y = width -= 0.01f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            return AdvanceLifetime(*this);
        case 3:
            if (!BurstRing(*this, 0.02f)) {
                Retire(*this);
                return;
            }
            return AdvanceLifetime(*this);
        case 4:
            if (!BurstFlash(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            scale.y = width *= 0.98f;
            if (!Fade(*this, 8)) {
                Retire(*this);
                return;
            }
            channels.blue -= 8;
            channels.green -= 8;
            break;
        }
        return AdvanceLifetime(*this);

    case 910:
        if (sequence <= 4 && (fighter->IsHit() || hp < 0)) {
            --fighter->wave_doll_count;
            SetSequence(5);
            return;
        }
        if (sequence == 0) {
            if (linked_parent) {
                direction = linked_parent->direction;
                OrbitLeader(*this);
                angleZ += 20;
                parameters[0] += action_values[1];
                action_values[1] -= 0.5f;
                if (action_values[1] <= 1) {
                    action_values[1] = 1;
                }
                parameters[1] += action_values[0];
                action_values[0] -= 1;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                }
                if (sequence_time == 60) {
                    angleZ = 0;
                    SetSequence(4);
                    layer = 1;
                    return;
                }
            } else {
                LoseWaveDoll(*this);
                return;
            }
        }
        if (sequence == 1) {
            if (linked_parent) {
                direction = linked_parent->direction;
                OrbitLeader(*this);
                if (linked_parent->action_data[0] == 2) {
                    NextSequence();
                    return;
                }
                parameters[0] += 1;
            } else {
                LoseWaveDoll(*this);
                return;
            }
        }
        if (sequence == 2) {
            if (linked_parent) {
                direction = linked_parent->direction;
                OrbitLeader(*this);
                if (linked_parent->action_data[1] == 2) {
                    NextSequence();
                    angleZ = linked_parent->parameters[0];
                    collision_limit = 1;
                    collision = kNoContact;
                    float args[3] = {angleZ, 0, 7};
                    SpawnChild(910, position.x, position.y, direction, 1, args, 3);
                    return;
                }
                parameters[0] += 1;
                angleZ += 40;
            } else {
                LoseWaveDoll(*this);
                return;
            }
        }
        if (sequence == 3) {
            CheckGraze(0);
            if (linked_parent) {
                direction = linked_parent->direction;
                angleZ = linked_parent->parameters[0];
                OrbitLeader(*this);
                if (linked_parent->action_data[0] == 3) {
                    NextSequence();
                    return;
                }
            } else {
                LoseWaveDoll(*this);
                return;
            }
        }
        if (sequence == 4) {
            angleZ += 20;
            if (angleZ > 360) {
                angleZ = 360;
            }
            if (linked_parent) {
                direction = linked_parent->direction;
                OrbitLeader(*this);
                if (linked_parent->action_data[0] == 1) {
                    SetSequence(2);
                    return;
                }
                parameters[0] += 1;
            } else {
                LoseWaveDoll(*this);
                return;
            }
        }
        if (sequence == 5 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 6 && UpdateThread(5)) {
            return;
        }
        if (sequence == 7) {
            if (!linked_parent || linked_parent->sequence != 3) {
                NextSequence();
                return;
            }
            direction = linked_parent->direction;
            angleZ = linked_parent->rotation.z;
            FollowParent(*this);
        }
        if (sequence == 9) {
            if (fighter->IsHit()) {
                Retire(*this);
                return;
            }
            LeadWave(*this);
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 9)) {
            Retire(*this);
        }
        return;

    case 920:
        if (sequence <= 1 && (fighter->IsHit() || hp < 0)) {
            --fighter->wave_doll_count;
            SetSequence(2);
            return;
        }
        if (!sequence) {
            if (sequence_time >= 120) {
                angleZ = 0;
                NextSequence();
                return;
            }
            angleZ += 20;
            Spiral(*this);
        }
        if (sequence == 1) {
            int delay;
            switch (g_Difficulty) {
            case 2:
            case 3: delay = 180; break;
            case 1: delay = 240; break;
            case 0: delay = 300; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
            default: return;
#endif
            }
            if (sequence_time >= delay - 127) {
                render_mode = kColor;
                mode_color.red = static_cast<unsigned char>((sequence_time - delay) * 2 - 2);
                mode_color.blue = mode_color.red;
                mode_color.green = mode_color.red;
            }
            if (sequence_time >= delay) {
                float args[3] = {0, 0.1f, 4};
                Spawn(920, position.x, position.y, direction, 1, args, 3);
                fighter->PlayCharacterSound(21);
                ShakeCamera(6);
                speed.x = RandomRange(10) - 5.0f;
                speed.y = RandomRange(50) * 0.1f + 12.5f;
                render_mode = kGrayscale;
                SetSequence(3);
                return;
            }
            angleZ = 0;
            Spiral(*this);
        }
        if (sequence == 2) {
            if (speed.x > 5) {
                speed.x = 5;
            }
            if (speed.x < -5) {
                speed.x = -5;
            }
            if (speed.y > 5) {
                speed.y = 5;
            }
            if (speed.y < -5) {
                speed.y = -5;
            }
            speed.y -= 0.5f;
            angleZ += 15;
            if (!Fade(*this, 20)) {
                Retire(*this);
                return;
            }
            Move(*this);
        }
        if (sequence == 3) {
            speed.y -= 0.5f;
            angleZ += 30;
            // This sequence tests ten but subtracts twenty.
            if (channels.alpha < 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
            Move(*this);
        }
        if (sequence == 4) {
            if (!action_data[0]) {
                CheckGraze(0);
                CheckCancel(3);
                scale.y = width += parameters[1];
                parameters[1] *= 0.92f;
                if (!collision_limit || fighter->IsHit() || sequence_time > action_data[1]) {
                    collision_limit = 0;
                    action_data[0] = 1;
                }
            } else {
                collision_limit = 0;
                scale.y = width *= 0.98f;
                if (!FadeFragment(*this)) {
                    Retire(*this);
                    return;
                }
            }
        }
        if (sequence == 5) {
            scale.y = width += parameters[1];
            SlowFragment(*this);
            if (!FadeFragment(*this)) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 6) {
            scale.y = scale.x += 0.01f;
            SlowFragment(*this);
            StartMotion(*this);
            angleZ += action_values[0];
            if (!FadeFragment(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
        }
        return AdvanceLifetime(*this);

    case 930: {
        const float& dx = speed.x;
        switch (sequence) {
        case 0:
            angleZ += 20;
            if (angleZ > 360) {
                angleZ -= 360;
            }
            speed.x -= 0.4f;
            if (speed.x < 0) {
                speed.x = 0;
            }
            if (sequence_time >= 30) {
                NextSequence();
                return;
            }
            Move(*this);
            break;
        case 1:
            angleZ += 20;
            if (angleZ > 360) {
                angleZ = 360;
            }
            if (sequence_time >= 20) {
                NextSequence();
                return;
            }
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
            }
            break;
        case 2:
            if (sequence_time >= 30) {
                NextSequence();
                fighter->PlayCharacterSound(36);
                fighter->ShakeCamera(10);
                return;
            }
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
            }
            break;
        case 3:
            width += 0.5f;
            if (width > 4) {
                width = 1;
                scale.y = 1;
                NextSequence();
                return;
            }
            scale.y = width;
            break;
        case 4:
            if (sequence_time >= 90) {
                action_values[0] = position.x;
                action_values[1] = position.y;
                NextSequence();
                return;
            }
            break;
        case 5:
            if (fighter->IsHit()) {
                ScatterOrbit(*this);
                Retire(*this);
                return;
            }
            ApproachOrbit(*this, true);
            if (fighter->action_data[0] == 1) {
                if (position.x > opponent->position.x) {
                    direction = -1;
                } else {
                    direction = 1;
                }
                SetSequence(6);
                return;
            }
            if (fighter->action_data[0] == 2) {
                SetSequence(9);
                return;
            }
            position.x += dx;
            position.y += speed.y;
            break;
        case 6:
        case 7:
        case 8:
            if (fighter->IsHit()) {
                ScatterOrbit(*this);
                Retire(*this);
                return;
            }
            ApproachOrbit(*this, false);
            if (sequence == 6) {
                GatherShards(*this);
                if (sequence_time >= 60) {
                    StartStoryBeam(*this);
                    return;
                }
            }
            if (sequence == 7) {
                int delay;
                switch (g_Difficulty) {
                case 3: delay = 180; break;
                case 2: delay = 120; break;
                case 1: delay = 80; break;
                case 0: delay = 40; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
                default: return;
#endif
                }
                if (sequence_time >= delay) {
                    action_data[0] = 1;
                }
                if (sequence_time >= 180) {
                    NextSequence();
                    return;
                }
            }
            position.x += dx;
            position.y += speed.y;
            break;
        case 9:
        case 10:
        case 11:
            if (fighter->IsHit()) {
                ScatterOrbit(*this);
                Retire(*this);
                return;
            }
            ApproachOrbit(*this, false);
            if (sequence == 9) {
                GatherShards(*this);
                if (sequence_time >= 60) {
                    StartStoryRush(*this);
                    return;
                }
            }
            if (sequence == 10) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
                if (!action_data[1]) {
                    return;
                }
#endif
                if (sequence_time % action_data[1] == 0 && action_data[2] > 0) {
                    float args[3];
                    args[0] = RandomRange(360);
                    args[1] = RandomRange(70) * 0.1f + 8;
                    args[2] = 0;
                    Spawn(932, position.x, position.y, direction, -1, args, 3);
                    fighter->PlayCharacterSound(3);
                    --action_data[2];
                }
                if (sequence_time >= 150) {
                    NextSequence();
                    return;
                }
            }
            position.x += dx;
            position.y += speed.y;
            break;
        case 16:
            if (!Fade(*this, 3)) {
                Retire(*this);
                return;
            }
            channels.blue -= 3;
            channels.green -= 3;
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 9)) {
            SetSequence(5);
            return;
        }
        if (EnteredSequence(*this, 12)) {
            SetSequence(5);
            return;
        }
        if (EnteredSequence(*this, 16)) {
            SetSequence(5);
            return;
        }
        return;

    }
    case 931:
        if (sequence >= 1 && sequence <= 3) {
            if (fighter->IsHit()) {
                if (action_data[0] <= 1) {
                    Retire(*this);
                    return;
                }
            } else if (action_data[0] <= 1 && linked_parent && linked_parent->sequence != 7) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (linked_parent) {
                    AttachStoryBeam(*this);
                } else {
                    action_data[0] = 2;
                }
                scale.y += 0.15f;
                if (scale.y > 1) {
                    scale.y = 1;
                    action_data[0] = 1;
                    collision_limit = 20;
                    return;
                }
            }
            if (action_data[0] == 1) {
                if (sequence_time % 2 == 0) {
                    float args[3] = {0, 0, 7};
                    SpawnChild(931, position.x + direction * static_cast<float>(RandomRange(960)), position.y,
                               direction, 1, args, 3);
                }
                if (!linked_parent) {
                    action_data[0] = 2;
                } else {
                    AttachStoryBeam(*this);
                    if (linked_parent->action_data[0] == 1) {
                        action_data[0] = 2;
                    }
                }
                CheckGraze(0);
                if (collision != kNoContact && ++action_data[1] >= 3) {
                    action_data[1] = 0;
                    collision = kNoContact;
                }
            }
            if (!FadeBeam(*this)) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 5) {
            if (!action_data[0]) {
                if (!linked_parent) {
                    Retire(*this);
                    return;
                }
                FollowParent(*this);
                if (linked_parent->action_data[0] == 2) {
                    action_data[0] = 1;
                }
                scale.y = width = (sequence_time & 2) * 0.2f + 1;
                if (fighter->IsHit()) {
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 1) {
                scale.y = width *= 0.85f;
                if (width < 0.02f) {
                    Retire(*this);
                    return;
                }
            }
        }
        if (sequence == 7) {
            scale.y = width += 0.05f;
            angleZ += 30;
            if (linked_parent) {
                position.y = linked_parent->position.y;
            }
            if (fighter->IsHit() || channels.alpha < 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            position.x += direction * 25;
            if (position.x > 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
        }
        return AdvanceLifetime(*this);

    case 932:
        if (sequence <= 2 && (fighter->IsHit() || hp < 0)) {
            SetSequence(3);
            return;
        }
        if (!sequence) {
            angleZ += 30;
            if (sequence_time >= 120) {
                NextSequence();
                layer = -1;
                if (position.x - fighter->position.x > 0) {
                    direction = -1;
                } else {
                    direction = 1;
                }
                fighter->PlayCharacterSound(8);
                TurnTowardOpponent(0, 180, 100);
                angleZ = 0;
                return;
            }
            StartMotion(*this);
            parameters[1] *= 0.95f;
            Move(*this);
        }
        if (sequence == 1) {
            if (!sequence_time) {
                float args[3] = {0, 0, 5};
                SpawnChild(932, position.x, position.y, direction, 1, args, 3);
            }
            CheckGraze(0);
            if (collision != kNoContact && ++action_data[0] >= 4) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            StartMotion(*this);
            parameters[1] += 0.2f;
            if (parameters[1] >= 15) {
                parameters[1] = 15;
            }
            Move(*this);
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -300) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 3 && !Fall(*this)) {
            Retire(*this);
            return;
        }
        if (sequence == 5) {
            angleZ += 25;
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            if (linked_parent->sequence != 1) {
                if (channels.alpha < 20) {
                    Retire(*this);
                    return;
                }
                width += 0.1f;
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                FollowParent(*this);
                scale.x += 0.1f;
                if (scale.x > 3) {
                    width = 2.5f;
                }
                scale.y = width;
                if (channels.alpha <= 225) {
                    channels.alpha += 30;
                } else {
                    channels.alpha = 255;
                }
            }
        }
        return AdvanceLifetime(*this);

    case 933:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (!OrbitShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        return AdvanceLifetime(*this);

    case 940:
        if (sequence >= 6 && sequence <= 11) {
            if (position.y > 30) {
                speed.y -= 0.01f;
                if (speed.y <= -1.5f) {
                    speed.y = -1.5f;
                }
            } else {
                speed.y += 0.01f;
                if (speed.y >= 1.5f) {
                    speed.y = 1.5f;
                }
            }
            if (opponent->hp > 0) {
                --fighter->story_countdown_start;
            }
            if (fighter->story_countdown_start <= 0) {
                --fighter->story_countdown;
                fighter->story_countdown_start = 60;
                if (fighter->story_countdown >= 0 && fighter->story_countdown <= 9) {
                    fighter->PlayCommonSound(74);
                    float args[3] = {0, 0, 6};
                    Spawn(1203, 320, 130, 1, 3, args, 3);
                }
            }
            if (fighter->story_countdown <= 0) {
                fighter->ShakeCamera(3);
                if (++action_data[3] >= action_data[4]) {
                    float args[3] = {0, 0, 0};
                    Spawn(942, position.x + 150 - RandomRange(300), position.y + RandomRange(500),
                          direction, 1, args, 3);
                    action_data[4] -= 3;
                    if (action_data[4] <= 10) {
                        action_data[4] = 10;
                    }
                    action_data[3] = 0;
                }
                if (fighter->story_countdown <= -8) {
                    fighter->PlayCharacterSound(21);
                    Retire(*this);
                    return;
                }
            }
        }
        switch (sequence) {
        case 5:
            if (!action_data[0]) {
                scale.y = width += 0.005f;
                if (width >= 1) {
                    width = 1;
                    scale.y = 1;
                    action_data[0] = 1;
                    sequence_time = 0;
                } else if (sequence_time % 15 == 0) {
                    ScatterGiant(*this, 12, 30, 10);
                }
                if (mode_color.red > 1) {
                    mode_color.red -= 2;
                    mode_color.green = mode_color.red;
                    mode_color.blue = mode_color.red;
                } else {
                    render_mode = kNormal;
                }
            }
            if (action_data[0] == 1 && sequence_time >= 30) {
                fighter->story_countdown = 60;
                fighter->story_countdown_start = 60;
                NextSequence();
                action_values[2] = opponent->position.x;
                return;
            }
            break;
        case 6:
            speed.x = direction * ((action_values[2] - position.x) * 0.05f);
            break;
        case 7:
            speed.x = direction * ((action_values[2] - position.x) * 0.05f);
            switch (g_Difficulty) {
            case 3: action_data[0] = 60; break;
            case 2: action_data[0] = 90; break;
            case 1: action_data[0] = 120; break;
            case 0: action_data[0] = 150; break;
            }
            if (fighter->story_countdown <= 10) {
                action_data[0] = static_cast<short>(action_data[0] * 0.4f);
            } else if (fighter->story_countdown <= 30) {
                action_data[0] = static_cast<short>(action_data[0] * 0.55f);
            } else if (fighter->story_countdown <= 40) {
                action_data[0] = static_cast<short>(action_data[0] * 0.675f);
            } else if (fighter->story_countdown <= 50) {
                action_data[0] = static_cast<short>(action_data[0] * 0.8f);
            }
            if (sequence_time >= action_data[0]) {
                NextSequence();
                return;
            }
            break;
        case 8:
            speed.x = 0;
            break;
        case 9:
            switch (g_Difficulty) {
            case 3: action_data[0] = 20; break;
            case 2: action_data[0] = 25; break;
            case 1: action_data[0] = 30; break;
            case 0: action_data[0] = 35; break;
            }
            if (fighter->story_countdown <= 15) {
                action_data[0] = static_cast<short>(action_data[0] * 0.1f);
            } else if (fighter->story_countdown <= 35) {
                action_data[0] = static_cast<short>(action_data[0] * 0.3f);
            } else if (fighter->story_countdown <= 45) {
                action_data[0] = static_cast<short>(action_data[0] * 0.5f);
            } else if (fighter->story_countdown <= 55) {
                action_data[0] = static_cast<short>(action_data[0] * 0.75f);
            }
            if (sequence_time >= action_data[0]) {
                NextSequence();
                return;
            }
            break;
        case 11:
            if (fighter->story_countdown >= 1 && opponent->hp > 0) {
                action_values[2] = opponent->position.x;
                SetSequence(6);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 7)) {
            WarningLines(*this);
        }
        if (sequence != 8) {
            return;
        }
        if (EnteredFrame(*this, 1)) {
            fighter->PlayCharacterSound(38);
            ScatterGiant(*this, 20, 18, 17.5f);
        }
        if (EnteredFrame(*this, 2)) {
            if (fighter->story_countdown <= 20) {
                CountdownBurst(*this, true);
            } else if (fighter->story_countdown <= 40) {
                CountdownBurst(*this, false);
            }
        }
        return;

    case 941:
        switch (sequence) {
        case 0:
            angleZ += action_values[0];
            action_values[0] *= 0.98f;
            scale.y = width += 0.03f;
            if (channels.alpha < 8) {
                Retire(*this);
                return;
            }
            channels.alpha -= 6;
            StartMotion(*this);
            speed.y *= 0.15f;
            break;
        case 1:
            width += parameters[1];
            parameters[1] *= 0.97f;
            scale.y *= 0.99f;
            if (!linked_parent || linked_parent->sequence == 11) {
                Retire(*this);
                return;
            }
            if (linked_parent->sequence == 8 && linked_parent->frame == 2) {
                float args[3] = {angleZ, 0, 2};
                if (g_Difficulty == 2) {
                    args[2] = 3;
                } else if (g_Difficulty == 3) {
                    args[2] = 4;
                }
                Spawn(941, position.x, position.y, direction, 1, args, 3);
                Retire(*this);
                return;
            }
            break;
        case 2:
        case 3:
        case 4:
            width += 0.02f;
            if (sequence_time >= 10) {
                collision_limit = 0;
                scale.y *= 0.98f;
                if (!Fade(*this, 5)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 5:
            if (fighter->story_countdown <= 0) {
                action_data[0] = 1;
            }
            if (!action_data[0] && (sequence_time >= 180 || collision_limit <= 0)) {
                action_data[0] = 1;
                collision_limit = 0;
            }
            if (action_data[0] == 1) {
                scale.y = width *= 0.95f;
                if (!Fade(*this, 5)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        }
        Move(*this);
        return AdvanceLifetime(*this);

    case 942:
        switch (sequence) {
        case 0:
            if (sequence_time >= 10) {
                scale.y = width *= 0.98f;
                if (!Fade(*this, 6)) {
                    Retire(*this);
                    return;
                }
                channels.green -= 6;
                channels.blue -= 6;
            }
            break;
        case 1:
            scale.y = width += parameters[1];
            parameters[1] = 0.1455f;
            if (!Fade(*this, 6)) {
                Retire(*this);
                return;
            }
            channels.green -= 6;
            channels.blue -= 6;
            break;
        case 2:
            angleZ += action_values[0];
            action_values[0] *= 0.995f;
            scale.y = scale.x += 0.01f;
            parameters[1] *= 0.97f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            if (!FadeFragment(*this)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            break;
        }
        Move(*this);
        return AdvanceLifetime(*this);

    // Stage effects and the final animation transitions.
    case 970:
        switch (sequence) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6:
            if (OrbitShard(*this)) {
                break;
            }
            Retire(*this);
            return;
        }
        return AdvanceLifetime(*this);

    case 980:
        UpdateParticles();
        return AdvanceLifetime(*this);

    case 998:
        if (!sequence) {
            if (fighter->action > 153 && fighter->action < 158) {
                GuardOffset(*this, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                GuardOffset(*this, 110);
            }
            if (fighter->action == 158) {
                GuardOffset(*this, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1) {
            if (channels.alpha < 10) {
                Retire(*this);
                return;
            }
            channels.green -= 10;
            channels.blue -= 10;
            channels.alpha -= 10;
        }
        return AdvanceLifetime(*this);

    case 999:
        switch (sequence) {
        case 0:
            speed.y -= 0.3f;
            if (position.y + speed.y <= GroundHeight()) {
                fighter->unknown_86c[0] = 1;
                position.y = GroundHeight();
                speed.x = 0;
                speed.y = 0;
                gravity.y = 0;
                SetSequence(1);
                return;
            }
            break;
        case 2:
            if (fighter->unknown_86c[1] == 1) {
                NextSequence();
                direction = 1;
                return;
            }
            break;
        case 3:
        case 4:
            if (sequence >= 4) {
                speed.y -= gravity.y;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 4)) {
            speed.x = 15;
            speed.y = 15;
            gravity.y = 0.2f;
        }
        return;
    default:
        UpdateCommonAction();
        return;
    }
    AdvanceLifetime(*this);
}

#pragma inline_depth()
