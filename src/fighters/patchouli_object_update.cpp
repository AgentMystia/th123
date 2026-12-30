#include "fighters/patchouli.h"

// Keep fabs(float) as the out-of-line call used by action 860.
#pragma inline_depth(0)
#include "fighters/patchouli_object_motion.h"
#include "fighters/patchouli_object_skills.h"
#include "fighters/patchouli_object_spells.h"
#include "fighters/patchouli_object_story.h"

void PatchouliObject::Update() {
    using namespace patchouli_objects;

    // Keep live references across callbacks. Their binding order also fixes
    // the x87 operand order used by the individual effects below.
    float& shot_x = position.x;
    float& vertical_speed = speed.y;

    switch (action) {
    case 800:
        if (Outside(*this, 1240, -240) || collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (Entered(*this, 0)) {
            SetTrail(991, 10, 10, 1, kBlendAdd);
        }
        switch (sequence) {
        case 0:
            if (frame <= 1) {
                if (SpawnOnHit(0, 0, 5)) {
                    --lifetime;
                    return;
                }
                TurnTowardOpponent(0, 0.5f, 100);
                SetVelocity(parameters[0], action_data[0] * 0.1f + parameters[1]);
                scale.y = scale.x = static_cast<float>((RandomBetween(0, 4) - 2) * 0.05 + 1);
                CheckGraze(3);
                CheckCancel(3);
                if (collision && frame == 1) {
                    ScatterShot(*this);
                    return;
                }
            }
            if (frame == 2) {
                speed.y = speed.x = 0;
                scale.x *= 0.99f;
                scale.y *= 0.99f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    channels.alpha = 0;
                    --lifetime;
                    return;
                }
            }
            action_data[0] += 2;
            Move(*this);
            break;
        case 1:
            scale.x *= 0.95f;
            scale.y *= 0.95f;
            StartMotion(*this);
            Decelerate(*this, 0.25f, 0.5f);
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            rotation.z += 12.5f;
            if (CheckGraze(5)) {
                collision_limit = 0;
            }
            parameters[1] -= 0.75f;
            if (parameters[1] <= 2) {
                parameters[1] = 2;
            }
            StartMotion(*this);
            ShotContact(*this);
            if (collision_limit <= 0) {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    channels.alpha = 0;
                    --lifetime;
                    return;
                }
            } else {
                if (SpawnOnHit(0, 0, 5)) {
                    --lifetime;
                    return;
                }
                if (sequence_time >= 60) {
                    collision_limit = 0;
                }
                if (sequence_time % 10 == 0) {
                    float args[] = {rotation.z, 0.2f, 3};
                    Spawn(800, position.x, position.y, direction, 1, args, 3);
                }
            }
            Move(*this);
            break;
        case 3:
            scale.y = scale.x += 0.1f;
            rotation.z += 12.5f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                channels.alpha = 0;
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    case 801: {
        float& drift = action_values[1];

        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (position.x > kStageWidth + 100 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            action_values[0] += 0.3f;
            TurnTowardOpponent(0, 2, 100);
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1] + action_values[0]);
            CheckGraze(6);
            CheckCancel(2);
            if (frame_time >= 180 || collision) {
                EndShot(*this);
            }
            break;
        case 2:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.8f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x -= 0.02f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 25) {
                channels.alpha -= 25;
                channels.green -= 25;
                channels.blue -= 25;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            rotation.z = parameters[0];
            SetVelocity(parameters[0], parameters[1] + action_values[0]);
            if (collision || position.y + speed.y <= GroundHeight()) {
                EndShot(*this);
            }
            break;
        case 6:
            if (frame == 0) {
                if (SpawnOnHit(0, 0, 4)) {
                    --lifetime;
                    return;
                }
                CheckGraze(3);
                if (collision) {
                    speed.y = speed.x = 0;
                    SetFrame(1);
                    scale.y = scale.x = 2;
                    float args[3];
                    args[2] = 8;
                    for (int i = 0; i < 3; ++i) {
                        args[0] = static_cast<float>(RandomRange(360));
                        args[1] = RandomStep(20, 0.1f) + 4;
                        Spawn(801, position.x, position.y, direction, 1, args, 3);
                    }
                    return;
                }
            }
            if (frame == 1) {
                scale.x *= 0.99f;
                scale.y *= 0.99f;
                if (channels.alpha >= 30) {
                    channels.alpha -= 30;
                } else {
                    channels.alpha = 0;
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            scale.y = scale.x += 0.01f;
            if (channels.alpha >= 30) {
                channels.alpha -= 30;
                channels.green -= 30;
                channels.red -= 30;
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            scale.y = scale.x += action_values[0];
            speed.y -= 0.3f;
            action_values[0] -= 0.3f;
            if (action_values[0] < 0.05f) {
                action_values[0] = 0.05f;
            }
            if (sequence_time >= 30) {
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 9:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            Rise(*this, 2);
            if (sequence_time >= 60 || collision_limit <= 0) {
                --lifetime;
                return;
            }
            ShotContact(*this);
            if (sequence_time % 2 == 0) {
                Ember(*this, 5);
            }
            break;
        case 10:
            rotation.z += action_values[0];
            drift += 0.1f;
            action_values[0] *= 0.95f;
            scale.y = scale.x += 0.005f;
            Decelerate(*this, 0.25f, 0);
            StartMotion(*this);
            vertical_speed += drift;
            if (sequence_time >= 10) {
                if (channels.alpha >= 8) {
                    channels.alpha -= 8;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 12:
            FallingShot(*this);
            if (!action_data[0]) {
                CheckGraze(6);
                if (collision_limit <= 0 || sequence_time >= 60) {
                    Burst(*this);
                    return;
                }
                if (collision) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (collision == kGrazed) {
                        Burst(*this);
                        return;
                    }
                    Cooldown(*this, 1, 10);
                }
                if (sequence_time % 2 == 0) {
                    Ember(*this, 3);
                }
            } else {
                if (channels.alpha >= 20) {
                    channels.blue -= 20;
                    channels.green -= 20;
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }
    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            FireParticle(*this);
            if (FireImpact(*this, 10)) {
                return;
            }
        }
        if (sequence == 1) {
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            if (FireImpact(*this, 3)) {
                return;
            }
        }
        if (sequence == 2) {
            scale.x -= 0.01f;
            scale.y -= 0.01f;
            if (sequence_time > 10) {
                if (channels.alpha <= 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
                if (channels.blue > 20) {
                    channels.blue -= 20;
                    channels.green -= 20;
                }
            }
        }
        if (sequence == 3) {
            scale.y = scale.x += Cos(sequence_time * 3) * 0.1f;
            if (channels.green > 10) {
                channels.blue -= 10;
                channels.green -= 10;
            }
            if (sequence_time > 10) {
                if (channels.alpha <= 15) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 15;
            }
        }
        if (sequence == 5) {
            Spin(*this, 0.92f);
            scale.y = scale.x += 0.05f;
            if (!FadeToRed(*this, 8)) {
                return;
            }
            speed.y += 0.1f;
        }
        if (sequence == 6) {
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            if (fighter->skill_levels[0] <= 3) {
                FireParticle(*this);
            } else {
                FirePair(*this);
            }
            if (FireImpact(*this, 10)) {
                return;
            }
        }
        if (sequence == 7) {
            scale.y = scale.x += 0.005f;
            StartMotion(*this);
            parameters[1] *= 0.95f;
            if (sequence_time >= 15) {
                collision_limit = 0;
                if (!FadeToRed(*this, 10)) {
                    return;
                }
            }
        }
        if (Outside(*this, 1060, -100)) {
            --lifetime;
            return;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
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
            SparkBox(*this);
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            Rise(*this, 4);
            Spin(*this, 0.95f);
            if (sequence_time < 45 && collision_limit > 0) {
                scale.y = scale.x += 0.05f;
            } else {
                collision_limit = 0;
                if (channels.green >= 10) {
                    channels.green -= 10;
                    channels.blue -= 10;
                } else if (!Fade(*this, 10)) {
                    return;
                }
            }
            Move(*this);
            break;
        case 1:
            SparkBox(*this);
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            RiseSpark(*this);
            Spin(*this, 0.95f);
            if (sequence_time < 30 && collision_limit > 0) {
                scale.y = scale.x += 0.025f;
            } else {
                collision_limit = 0;
                if (channels.green < 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.blue -= 10;
                channels.alpha -= 10;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 2:
            if (fighter->action < 510 || fighter->action > 514) {
                --lifetime;
                return;
            }
            FollowFighter(*this);
            break;
        case 1:
            Spin(*this, 0.98f);
            scale.y = scale.x += 0.01f;
            if (!Fade(*this, 5)) {
                return;
            }
            parameters[1] *= 0.95f;
            StartMotion(*this);
            speed.y *= 0.2f;
            speed.y += action_values[1];
            action_values[1] += 0.05f;
            break;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    case 815:
        if (sequence == 0) {
            RiseColumn(*this);
            if (SpawnOnHit(0, 0, 0)) {
                NextSequence();
                collision_limit = 0;
                return;
            }
            ColumnSpray(*this);
            CheckGraze(0);
            if (collision && collision_limit > 0 && ++action_data[1] > 10) {
                action_data[1] = 0;
                collision = kNoContact;
            }
            if (sequence_time >= 30 || ((fighter->action == 520 || fighter->action == 521) &&
                                        !fighter->sequence && !fighter->frame)) {
                NextSequence();
                collision_limit = 0;
                return;
            }
        }
        if (sequence == 1) {
            scale.x *= 0.95f;
            speed.y = -2;
            if (!Fade(*this, 15)) {
                return;
            }
        }
        if (sequence == 2) {
            scale.x += 0.05f;
            if (action_values[0] > 0) {
                action_values[0] -= 0.1f;
            }
            if (action_values[0] <= 0) {
                action_values[0] = 0;
                if (!FadeToBlue(*this, 5)) {
                    return;
                }
            }
            scale.y += action_values[0];
            scale.y *= 0.98f;
        }
        if (sequence == 3) {
            if (!action_data[0]) {
                if (channels.alpha <= 235) {
                    channels.alpha += 25;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (!FadeToBlue(*this, 10)) {
                return;
            }
            scale.y = scale.x += 0.025f;
        }
        if (sequence == 4) {
            if (SpawnOnHit(0, 0, 0)) {
                --lifetime;
                return;
            }
            speed.y = speed.x = 0;
            if (sequence_time % 10 == 0) {
                float args[] = {0, 0, 3};
                Spawn(815, position.x, GroundHeight(), direction, -1, args, 3);
            }
            if (sequence_time > parameters[1]) {
                StartColumn(*this);
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            speed.x *= 0.95f;
            speed.y -= 0.35f;
            if (!Fade(*this, 5)) {
                return;
            }
            channels.red -= 5;
            channels.green -= 5;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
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
            if (fighter->IsDown()) {
                PopBubble(*this, false);
                return;
            }
            FloatBubble(*this);
            Sway(*this);
            if (frame == 1 && ++action_data[4] >= 180) {
                ReleaseBubble(*this, false);
                return;
            }
            if (hp < 0) {
                PopBubble(*this, true);
                return;
            }
            break;
        case 1:
        case 4:
            scale.y = scale.x += 0.2f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 2:
            if (sequence_time >= 20 && !Fade(*this, 10)) {
                return;
            }
            speed.y -= 0.25f;
            speed.x *= 0.98f;
            break;
        case 3:
            if (fighter->IsDown()) {
                PopBubble(*this, false);
                return;
            }
            FloatBubble(*this);
            if (frame == 0) {
                scale.x += 0.1f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
            }
            if (frame == 1 && ++action_data[4] >= 180) {
                ReleaseBubble(*this, true);
                return;
            }
            if (hp < 0) {
                PopBubble(*this, true);
                return;
            }
            break;
        case 5:
            if (frame == 0) {
                if (SpawnOnHit(0, 0, 4)) {
                    --lifetime;
                    return;
                }
                if (fighter->hp <= 0 || collision) {
                    NextFrame();
                    return;
                }
            }
            if (frame == 1) {
                speed.y = speed.x = 0;
                scale.y = scale.x += 0.2f;
                if (!Fade(*this, 20)) {
                    return;
                }
            }
            StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 3) {
                parameters[1] = 3;
            }
            if (Outside(*this, 1000, -200)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (frame == 0) {
                if (SpawnOnHit(0, 0, 4)) {
                    --lifetime;
                    return;
                }
                if (fighter->hp <= 0 || collision) {
                    NextFrame();
                    return;
                }
            }
            if (frame == 1) {
                speed.y = speed.x = 0;
                scale.y = scale.x += 0.2f;
                if (!Fade(*this, 20)) {
                    return;
                }
            }
            StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 6) {
                parameters[1] = 6;
            }
            if (Outside(*this, 1000, -200)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            PopBubble(*this, false);
            return;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        if (Entered(*this, 4)) {
            PopBubble(*this, false);
            return;
        }
        return;
    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                speed.x -= 0.075f;
                if (speed.x < 0) {
                    speed.x = 0;
                }
                speed.y += 0.15f;
                if (SpawnOnHit(0, 0, 4)) {
                    --lifetime;
                    return;
                }
                scale.x += action_values[2] * 0.1f;
                if (scale.x > action_values[2]) {
                    scale.x = action_values[2];
                }
                scale.y = scale.x;
                if (collision == kArmoredHit) {
                    AttachBubble(*this);
                    return;
                }
                if (collision || sequence_time >= static_cast<int>(parameters[3])) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                scale.y = scale.x += 0.1f;
                if (!Fade(*this, 20)) {
                    return;
                }
            }
            break;
        case 1:
            if (!action_data[0]) {
                FollowBubble(*this);
            } else {
                scale.y = scale.x += 0.1f;
                if (!Fade(*this, 20)) {
                    return;
                }
            }
            break;
        case 2:
            if (sequence_time >= 20 && !Fade(*this, 10)) {
                return;
            }
            speed.y -= 0.25f;
            speed.x *= 0.98f;
            break;
        case 3:
            if (action_data[0] == 0) {
                InflateBubble(*this);
                if (collision == kHitContact) {
                    action_data[0] = 1;
                }
                if (sequence_time == 2) {
                    action_data[0] = 2;
                    fighter->bubble_count = 0;
                }
            }
            if (action_data[0] == 1) {
                InflateBubble(*this);
                DragBubble(*this);
                if (opponent->hp <= 0) {
                    ReleaseOpponent(*this, false);
                    return;
                }
                if (sequence_time <= 150) {
                    HoldOpponent(*this, 60, true);
                } else {
                    ReleaseOpponent(*this, true);
                    return;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x += 0.1f;
                if (!Fade(*this, 20)) {
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 820:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (channels.alpha <= 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            StartMotion(*this);
            speed.y *= 0.25f;
        }
        if (sequence == 1) {
            speed.y = speed.x = 0;
            if (action_values[0] < 0.5f) {
                action_values[0] = 0.5f;
            }
            rotation.z += action_values[0];
            scale.y = scale.x += 0.03f;
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
        }
        if (sequence == 2) {
            CheckGraze(6);
            if (collision_limit <= 0 || sequence_time >= 60) {
                collision_limit = 0;
                NextSequence();
                parameters[1] = 2;
                StartMotion(*this);
                return;
            }
            parameters[1] *= 0.95f;
            if (parameters[1] <= 2) {
                parameters[1] = 2;
            }
            StartMotion(*this);
        }
        if (Outside(*this, 1060, -100)) {
            --lifetime;
            return;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 4)) {
            --lifetime;
        }
        return;
    case 821:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            WindCharge(*this);
            if (fighter->action < 545 || fighter->action > 549) {
                CancelWind(*this);
                return;
            }
            if (fighter->sequence == 3) {
                CancelWind(*this);
                return;
            }
            if (fighter->sequence == 2) {
                ReleaseWind(*this);
                --lifetime;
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
            rotation.z -= 5;
            scale.y = scale.x -= 0.1f;
            if (channels.alpha <= 245) {
                channels.alpha += 10;
            }
            if (scale.x < 0.1f) {
                --lifetime;
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            StartMotion(*this);
            if (SpawnOnHit(0, 3, 7)) {
                --lifetime;
                return;
            }
            WindTrail(*this);
            if (fighter->skill_levels[7] >= 3 && (collision == kClashLost || collision == kClashWon)) {
                WindImpact(*this, true);
                --lifetime;
                return;
            }
            if (collision) {
                WindImpact(*this, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            SetVelocity(0, parameters[1]);
            scale.y = scale.x += parameters[0];
            parameters[0] *= 0.9f;
            parameters[1] *= 0.9f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            StartMotion(*this);
            parameters[1] *= 0.98f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 6:
            rotation.z += 20;
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.9f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
            StartMotion(*this);
            parameters[1] *= 0.95f;
            scale.y = scale.x += 0.005f;
            if (sequence_time >= 10) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            break;
        case 8:
            shot_x += parameters[1] * direction;
            parameters[1] *= 0.85f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            if (frame >= 1) {
                --lifetime;
                return;
            }
            if (sequence_time >= parameters[0]) {
                NextFrame();
                return;
            }
            if (sequence_time % 15 == 0) {
                float args[] = {0, 3, 9};
                Spawn(821, position.x, position.y, direction, 1, args, 3);
            }
            CheckGraze(0);
            CheckCancel(0);
            break;
        case 9:
            scale.y = scale.x = 4 - parameters[1];
            parameters[1] *= 0.95f;
            rotation.z -= 27;
            if (sequence_time >= 5) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 10:
            rotation.z += 2;
            if (!action_data[0]) {
                WindAura(*this);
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
        if (Outside(*this, 1060, -100)) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action < 550 || fighter->action > 554 || fighter->sequence != 1) {
                NextSequence();
                return;
            }
            AtEffect(*this);
            if (fighter->action_data[0] == 1) {
                NextSequence();
                return;
            }
            CheckGraze(0);
            if (collision) {
                Cooldown(*this, 1, 10);
            }
            break;
        case 3:
        case 4:
            if (fighter->action < 550 || fighter->action > 554) {
                action_data[0] = 1;
            } else {
                if (!action_data[0]) {
                    if (fighter->sequence == 1) {
                        AtEffect(*this);
                    } else {
                        action_data[0] = 1;
                    }
                }
                CheckGraze(0);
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
            --lifetime;
            return;
        }
        if (Entered(*this, 4)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 5)) {
            --lifetime;
        }
        return;
    case 825: {
        const float& shard_y = position.y;
        const float& shard_speed = speed.y;

        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 0)) {
                action_data[0] = 2;
            }
            if ((fighter->action != 560 && fighter->action != 561) || fighter->action_data[0] == 2) {
                action_data[0] = 2;
            }
            if (!ChargeShard(*this, 10)) {
                return;
            }
            break;
        case 1:
            scale.y = scale.x += 0.15f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            if (fighter->action != 560 && fighter->action != 561) {
                action_data[0] = 2;
            } else if (fighter->action_data[0] == 2) {
                ReleaseShard(*this);
                return;
            }
            if (!ChargeShard(*this, 20)) {
                return;
            }
            break;
        case 3:
            CheckGraze(0);
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            if (collision_limit <= 0) {
                scale.y *= 0.9f;
                scale.x += 0.1f;
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                } else {
                    --lifetime;
                    return;
                }
                parameters[1] *= 0.95f;
            } else {
                float args[] = {parameters[0], 0, 4};
                Spawn(825, position.x + direction * speed.x, shard_y + shard_speed,
                      direction, -1, args, 3);
            }
            SetVelocity(parameters[0], (Cos(parameters[0]) * 0.5f + 0.5f) * parameters[1]);
            if (RedirectShard(*this)) {
                return;
            }
            Move(*this);
            break;
        case 4:
            scale.x += 0.2f;
            scale.y *= 0.92f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.red -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (!frame) {
                rotation.z += 35;
            } else {
                SetVelocity(action_values[2], action_values[1]);
                action_values[1] += 2;
                float args[] = {action_values[2], 0, 4};
                Spawn(825, position.x, position.y, direction, -1, args, 3);
            }
            Move(*this);
            break;
        }
        if (Outside(*this, 1460, -500)) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (sequence == 5 && EnteredFrame(*this, 1)) {
            AimShard(*this);
        }
        return;
    }
    case 826:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += 60;
            if (SpawnOnHit(0, 1, 5)) {
                --lifetime;
                return;
            }
            if (sequence_time % 5 == 0) {
                float args[] = {rotation.z, 0, 2};
                Spawn(826, position.x, position.y, direction, -1, args, 3);
            }
            if (position.y <= 0 && speed.y < 0) {
                speed.y = -speed.y;
            }
            CheckGraze(0);
            if (collision_limit <= 0) {
                --lifetime;
                return;
            }
            if (collision) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                collision = kNoContact;
            }
            Move(*this);
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            rotation.z = linked_parent->rotation.z;
            break;
        case 2:
            rotation.z += 60;
            scale.y = scale.x += 0.05f;
            if (channels.red >= 25) {
                channels.red -= 25;
                channels.green -= 25;
            } else if (!Fade(*this, 25)) {
                return;
            }
            break;
        }
        if (Outside(*this, 1060, -100)) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    case 827:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 || sequence == 1) {
            speed.y -= 0.1f;
            if (speed.y <= 0) {
                speed.y = 0;
            }
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            if (!WaitForRelease(*this)) {
                return;
            }
            action_values[0] += 3;
            if (action_values[0] > 90) {
                action_values[0] = 90;
            }
            rotation.z = parameters[0] + Cos(action_values[0]) * action_values[1];
        }
        if (sequence == 2) {
            PositionMask(*this);
            StartMotion(*this);
            CheckGraze(0);
            if (position.y <= GroundHeight()) {
                speed.x = speed.y = 0;
                NextSequence();
                return;
            }
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            BladeTrail(*this);
            if (collision == kBlocked || collision == kClashLost || collision == kClashWon) {
                speed.x = -static_cast<float>(RandomRange(50)) * 0.1f - 6;
                speed.y = RandomRange(9) + 3.0f;
                SetSequence(5);
                return;
            }
            if (position.x > kStageWidth + 200 || position.x < -200) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            PositionMask(*this);
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowBlade(*this);
            if (linked_parent->sequence >= 2) {
                --lifetime;
                return;
            }
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            rotation.z -= 30;
            speed.y -= 0.5f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 6) {
            scale.x += parameters[1];
            scale.y *= 0.92f;
            parameters[1] *= 0.9f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 7) {
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.9f;
            if (parameters[1] <= 0.01f) {
                parameters[1] = 0.01f;
            }
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        if (sequence == 8) {
            scale.x += 0.01f;
            scale.y *= 0.99f;
            if (channels.alpha >= 12) {
                channels.alpha -= 12;
            } else {
                --lifetime;
                return;
            }
        }
        if (Outside(*this, 1060, -100)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 830: {
        float* const& args = parameters;

        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 1, 5)) {
                --lifetime;
                return;
            }
            if (position.y >= 1300) {
                if (args[3] <= 0) {
                    NextSequence();
                    position.y = 1300;
                    rotation.z = 0;
                    speed.y = -20;
                    ClearMask();
                    return;
                }
                --args[3];
            }
        }
        if (sequence == 1) {
            speed.y -= 0.75f;
            if (SpawnOnHit(0, 1, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (position.y + speed.y <= GroundHeight() + 50 || collision) {
                fighter->PlayCharacterSound(10);
                RockFragments(*this, 50);
                --lifetime;
                return;
            }
            RockDust(*this);
        }
        if (sequence == 2) {
            speed.y -= 0.85f;
            rotation.z += action_values[0];
            speed.x *= 0.95f;
            if (IsLanding() || collision_limit <= 0) {
                RockFragments(*this, 0);
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (!FadeOut(*this, 5)) {
                return;
            }
            StartMotion(*this);
            speed.y *= 0.25f;
        }
        if (sequence == 4) {
            rotation.z += args[1];
            args[1] *= 0.98f;
            scale.x -= 0.005f;
            scale.y -= 0.005f;
            if (!FadeOut(*this, 5)) {
                return;
            }
            speed.y -= 0.05f;
        }
        if (sequence == 5) {
            speed.x *= 0.98f;
            if (!Fade(*this, 10)) {
                return;
            }
            speed.y -= 0.5f;
            rotation.z += action_values[0];
            if (IsLanding()) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;
    }
    case 831:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!EarthColumn(*this, 200)) {
                return;
            }
            Move(*this);
            break;
        case 1:
            StartMotion(*this);
            Decelerate(*this, 0.5f, 0.5f);
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[0];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0 && !FadeOut(*this, 5)) {
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            parameters[1] *= 0.995f;
            Move(*this);
            rotation.z += action_values[0];
            scale.y = scale.x += 0.001f;
            if (sequence_time >= 0 && !FadeOut(*this, 5)) {
                return;
            }
            break;
        case 3:
            if (!EarthColumn(*this, 150)) {
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 832:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action < 590 || fighter->action > 594) {
                --lifetime;
                return;
            }
            AtEffect(*this);
            if (fighter->sequence == 2 && fighter->frame >= 3) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 0 && fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (fighter->armor_time <= 0) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action >= 590 && fighter->action <= 594 && fighter->sequence == 0) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (sequence_time >= 30) {
                if (!Fade(*this, 20)) {
                    return;
                }
                speed.y -= 0.3f;
            } else {
                StartMotion(*this);
                parameters[1] *= 0.7f;
                if (parameters[1] < 1) {
                    parameters[1] = 0;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 848:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if ((fighter->action != 301 && fighter->action != 696 && fighter->action != 418) ||
                fighter->sequence || fighter->frame < 1) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            break;
        case 1:
            if (fighter->action != 301 || fighter->sequence != 1 || fighter->frame < 1) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            break;
        case 5:
            if (fighter->action != 307 || fighter->frame < 5 || fighter->frame > 12) {
                --lifetime;
                return;
            }
            fighter->collision = collision;
            if (collision && collision_limit > 0) {
                Cooldown(*this, 1, 8);
            }
            MovingMelee(*this, 1.5f);
            break;
        case 6:
            action_data[0] = 1;
            if (fighter->action == 305) {
                if (fighter->frame < 5 || fighter->frame > 12) {
                    --lifetime;
                    return;
                }
                MeleeOffset(*this, 110, 86);
            } else if (fighter->action == 306 && fighter->frame >= 2 && fighter->frame <= 8) {
                MeleeOffset(*this, 63, 53);
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (fighter->action != 308) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 0 && fighter->frame >= 3 && fighter->frame <= 5) {
                MeleeOffset(*this, 40, 47);
            } else if (fighter->sequence == 1 && fighter->frame >= 1 && fighter->frame <= 3) {
                MeleeOffset(*this, 40, 47);
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (fighter->action != 408 || fighter->frame < 4 || fighter->frame > 12) {
                --lifetime;
                return;
            }
            MovingMelee(*this, 3);
            if (fighter->hit_stop > 0) {
                return;
            }
            break;
        case 9:
            if (fighter->action != 320 || fighter->frame > 11 || fighter->frame < 1) {
                --lifetime;
                return;
            }
            FollowSource(122, 133);
            if (fighter->hit_stop > 0) {
                return;
            }
            break;
        case 10:
            rotation.z += 10;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 10 && !Fade(*this, 10)) {
                return;
            }
            break;
        case 11:
            rotation.z -= 10;
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 12:
            if (fighter->action != 309) {
                --lifetime;
                return;
            }
            if (fighter->sequence >= 2) {
                collision_limit = 0;
                parameters[0] = 90;
                parameters[1] = 15;
                if (fighter->frame_time >= 1) {
                    --lifetime;
                    return;
                }
            } else {
                RisingMelee(*this);
            }
            StartMotion(*this);
            MoveOffset(*this);
            parameters[1] *= 0.6f;
            FollowSource(static_cast<int>(action_values[0]) + 34, static_cast<int>(action_values[1]) + 122);
            break;
        case 13:
            speed.y = speed.x = 0;
            if (action_values[0] < 0.5f) {
                action_values[0] = 0.5f;
            }
            rotation.z += action_values[0];
            scale.y = scale.x += 0.03f;
            if (!FadeOut(*this, 10)) {
                return;
            }
            break;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (!frame && !frame_time && !action_data[0]) {
            --lifetime;
        }
        return;
    case 850:
        switch (sequence) {
        case 0:
            scale.x += 0.1f;
            scale.y += 0.1f;
            if (scale.x > 2) {
                scale.x = 2;
            }
            if (scale.y > 2) {
                scale.y = 2;
            }
            if (fighter->action != 600) {
                --lifetime;
                return;
            }
            FollowSource(-55, 230);
            if (fighter->frame == 8) {
                AimFire(*this);
            }
            break;
        case 1:
            SetVelocity(parameters[0], 40);
            FireShower(*this);
            if (position.y <= GroundHeight()) {
                FireExplosion(*this);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            CheckGraze(0);
            CheckCancel(5);
            break;
        case 3:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.9f;
            if (!FadeToRed(*this, 8)) {
                return;
            }
            break;
        case 4:
            if (sequence_time >= action_data[0] && !FadeToRed(*this, 8)) {
                return;
            }
            StartMotion(*this);
            parameters[1] *= 0.95f;
            Move(*this);
            break;
        case 5:
            if (!FadeToRed(*this, 8)) {
                return;
            }
            StartMotion(*this);
            parameters[1] *= 0.9f;
            Spin(*this, 0.97f);
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            break;
        case 6:
            if (!FadeToRed(*this, 8)) {
                return;
            }
            scale.y = scale.x += 0.02f;
            speed.y -= 0.3f;
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;
    case 851:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (Outside(*this, 1060, -100)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (frame == 0 && collision) {
                CheckGraze(0);
                if (collision_limit == 0 || collision) {
                    SpellImpact(*this);
                    return;
                }
            }
            if (frame == 1) {
                scale.x *= 0.99f;
                scale.y *= 0.99f;
                if (!ClearFade(*this, 30)) {
                    return;
                }
            }
            break;
        case 2:
            scale.y = scale.x += 0.01f;
            if (!FadeToBlue(*this, 30)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += action_values[0];
            speed.y -= 0.3f;
            action_values[0] -= 0.3f;
            if (action_values[0] < 0.05f) {
                action_values[0] = 0.05f;
            }
            if (sequence_time >= 10 && !Fade(*this, 15)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 852:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z -= 15;
            if (!Orbit(*this, 0)) {
                return;
            }
            break;
        case 1:
            rotation.z += 15;
            if (!Orbit(*this, 1)) {
                return;
            }
            break;
        case 2:
            rotation.z -= 20;
            if (!Orbit(*this, 2)) {
                return;
            }
            break;
        case 3:
            rotation.z -= action_values[0];
            action_values[0] *= 0.98f;
            scale.y = scale.x += 0.005f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 853: {
        float& angle = rotation.z;

        switch (sequence) {
        case 0:
            ChargeSun(*this);
            if (fighter->action != 603 && fighter->action != 613) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 1) {
                SunRays(*this);
            }
            break;
        case 1:
            if (!action_data[0]) {
                Sun(*this);
            }
            if (action_data[0] == 1) {
                collision_limit = 0;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.blue -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            StartMotion(*this);
            scale.x += 0.1f;
            scale.y *= 0.99f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.blue -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 3:
            scale.y = scale.x += 1;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            angle += action_values[2];
            if (!action_data[0]) {
                SunRay(*this);
            }
            if (action_data[0] == 1) {
                action_values[2] *= 0.98f;
                scale.y *= 0.85f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.blue -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            StartMotion(*this);
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.blue -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 6:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            SunSpark(*this);
            if (action_data[0] == 1) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.green -= 5;
                    channels.blue -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            StartMotion(*this);
            parameters[1] *= 0.9f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.blue -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    }
    case 854:
        switch (sequence) {
        case 0:
            rotation.z -= 1;
            if (!action_data[0]) {
                if (fighter->action != 604 || fighter->sequence >= 3) {
                    action_data[0] = 2;
                    return;
                }
                WaterRing(*this);
            }
            if (action_data[0] == 2) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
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
            rotation.z = linked_parent->rotation.z;
            if (!linked_parent->action_data[0]) {
                scale.y = scale.x = linked_parent->scale.x;
                FollowSource(0, 0);
                channels.alpha = static_cast<unsigned char>(127 - Cos(static_cast<float>(sequence_time * 4)) * 127);
            }
            if (linked_parent->action_data[0] == 2) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            rotation.z = -linked_parent->rotation.z;
            if (!linked_parent->action_data[0]) {
                scale.y = scale.x = linked_parent->scale.x;
                FollowSource(0, 0);
            }
            if (linked_parent->action_data[0] == 2) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (linked_parent) {
                scale.y = scale.x = linked_parent->scale.x;
                rotation.z += action_values[0];
                if (!action_data[0]) {
                    if (channels.alpha <= 235) {
                        channels.alpha += 20;
                        channels.green += 20;
                        channels.red += 20;
                    } else {
                        channels.alpha = 255;
                        channels.green = 255;
                        channels.red = 255;
                        sequence_time = 0;
                        action_data[0] = 1;
                        return;
                    }
                }
                if (action_data[0] == 1 && sequence_time >= 40) {
                    action_data[0] = 2;
                }
                if (action_data[0] == 2) {
                    if (channels.alpha >= 10) {
                        channels.alpha -= 10;
                        channels.green -= 10;
                        channels.red -= 10;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else {
                rotation.z += action_values[0];
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            if (linked_parent) {
                WaterJet(*this);
                if (sequence_time >= 60) {
                    collision_limit = 0;
                    scale.x *= 0.9f;
                    if (channels.alpha >= 6) {
                        channels.alpha -= 6;
                        channels.green -= 6;
                        channels.red -= 6;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else {
                collision_limit = 0;
                scale.x *= 0.8f;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                scale.y = scale.x = linked_parent->scale.x;
                layer = linked_parent->layer;
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            if (linked_parent) {
                WaterDrop(*this);
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y + linked_parent->scale.y * 32;
                scale.y = scale.x = linked_parent->scale.x;
                layer = linked_parent->layer;
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            StartMotion(*this);
            parameters[1] *= 0.9f;
            Move(*this);
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 8:
            WaterRipple(*this);
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 9:
            rotation.z -= 2;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
                channels.green -= 7;
                channels.red -= 7;
            } else {
                --lifetime;
                return;
            }
            position.y += 12;
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 855:
        if (Advance()) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            parameters[0] += 2;
            if (!action_data[0]) {
                if (fighter->spell_605_time <= 0) {
                    action_data[0] = 3;
                    return;
                }
                if (channels.alpha < 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
                ElementOrbit(*this, 150, 0.98f);
            }
            if (action_data[0] == 1) {
                if (fighter->spell_605_time <= 0) {
                    action_data[0] = 3;
                    return;
                }
                ElementOrbit(*this, 150, 0.95f);
                if (ElementSkill(*this)) {
                    ReleaseElement(*this);
                }
            }
            if (action_data[0] == 2) {
                if (fighter->spell_605_time <= 0) {
                    action_data[0] = 3;
                    return;
                }
                if (++action_data[1] >= 210) {
                    action_data[1] = 0;
                    ElementFlash(*this, 0.25f, false);
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
                ElementOrbit(*this, 100, 0.95f);
            }
            if (action_data[0] == 3) {
                ElementFlash(*this, 0.5f, false);
                --lifetime;
                return;
            }
            break;
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            StartMotion(*this);
            parameters[1] *= 0.95f;
            if (sequence_time >= 5) {
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 7) {
                    channels.alpha -= 7;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
            if (parameters[1] < 0.05f) {
                parameters[1] = 0.05f;
            }
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
            if (fighter->hp <= 0) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (fighter->IsHit() && sequence_time <= 19) {
                    action_data[0] = 2;
                    collision_limit = 0;
                    return;
                }
                parameters[1] *= 0.8f;
                TurnTowardOpponent(0, 0.25f, 100);
                if (parameters[1] <= 0.1f) {
                    ElementTrail(*this);
                }
            }
            if (action_data[0] == 1) {
                parameters[1] += 0.75f;
                if (parameters[1] >= 30) {
                    parameters[1] = 30;
                }
                TurnTowardOpponent(0, 0.5f, 100);
                if (collision_limit <= 0) {
                    action_data[0] = 2;
                }
                if (position.x > kStageWidth + 200 || position.x < -200 ||
                    position.y > 1000 || position.y < -300) {
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 2) {
                ElementFlash(*this, 0.25f, true);
                --lifetime;
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.95f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            parameters[1] *= 0.95f;
            StartMotion(*this);
            Move(*this);
            break;
        }
        return;
    case 856:
        switch (sequence) {
        case 0:
            fighter->strike_immunity = 3;
            fighter->projectile_immunity = 3;
            fighter->card_gain_scale = 0;
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            if (fighter->spell_606_time <= 0) {
                ShieldRing(*this);
                SetSequence(2);
                return;
            }
            // The upper action bound belongs to the opponent.
            if (fighter->action >= 600 && opponent->action <= 689 &&
                (fighter->action != 606 || fighter->sequence < 1)) {
                ShieldRing(*this);
                fighter->spell_606_time = 0;
                SetSequence(2);
                return;
            }
            if (!frame) {
                scale.x += 0.1f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
            }
            if (frame == 1) {
                ShieldPulse(*this);
                if (hp < -3000.0f) {
                    fighter->PlayCharacterSound(13);
                    fighter->spell_606_time = 0;
                    NextSequence();
                    ShieldRing(*this);
                    return;
                }
            }
            break;
        case 1:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                fighter->unknown_892 = 360;
                --lifetime;
                return;
            }
            break;
        case 2:
        case 4:
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            speed.y -= 0.25f;
            speed.x *= 0.98f;
            break;
        case 3:
            if (action_data[0] == 0) {
                ShieldShot(*this);
            }
            if (action_data[0] == 1) {
                speed.y = speed.x = 0;
                scale.y = scale.x += 0.2f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (!action_data[0] && (fighter->hp <= 0 || collision || sequence_time >= 120)) {
                float args[3];
                ShieldBurst(*this, args, 3);
            }
            if (action_data[0] == 1) {
                speed.y = speed.x = 0;
                scale.y = scale.x += 0.2f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            if (position.x > kStageWidth + 100 || position.x < -100 || position.y > 1000 || position.y < -200) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;
    case 857:
        switch (sequence) {
        case 0:
        case 1:
            Spiral(*this);
            SpiralVolley(*this);
            if (opponent->hp <= 0 || fighter->hp <= 0 || sequence_time >= 360) {
                SpiralBurst(*this, true);
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            scale.y = scale.x = 2 - action_values[0];
            action_values[0] *= 0.98f;
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        case 4:
        case 5:
            StartMotion(*this);
            rotation.z = parameters[0] - 90;
            CheckGraze(3);
            if (position.y <= 0 || collision_limit <= 0 || sequence_time >= 600) {
                SpiralBurst(*this, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 6:
        case 7:
            scale.y = scale.x *= 0.7f;
            if (scale.x <= 0.5f && !Fade(*this, 15)) {
                return;
            }
            break;
        case 8:
        case 9:
            scale.y = scale.x = 2.5f - action_values[0] * 1.5f;
            action_values[0] *= 0.94f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 10:
        case 11:
            StartMotion(*this);
            parameters[1] *= 0.9f;
            if (!Fade(*this, 10)) {
                return;
            }
            Move(*this);
            break;
        case 12:
        case 13:
            scale.y = scale.x *= 0.98f;
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 860:
        if (!sequence) {
            if (!action_data[0]) {
                scale.x = 1 - action_values[0] * 0.75f;
                action_values[0] *= 0.92f;
                if (channels.alpha <= 250) {
                    channels.alpha += 5;
                } else {
                    channels.alpha = 255;
                    scale.x = 1;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                ++action_values[1];
                scale.x = Sin(action_values[0]) * 0.1f + 1;
                ++action_data[1];
                if (opponent->hp <= 0 || fighter->hp <= 0 || action_data[1] >= 500 ||
                    (fighter->action >= 600 && fighter->action <= 699 &&
                     (fighter->action != 610 || fighter->sequence == 0))) {
                    action_data[0] = 2;
                    return;
                }
                RestoreHealth(*this);
            }
            if (action_data[0] == 2) {
                scale.x *= 0.97f;
                if (!Fade(*this, 5)) {
                    return;
                }
            }
        }
        AdvanceLifetime(*this);
        return;
    case 861:
        switch (sequence) {
        case 0:
            SpellDust(*this);
            if (position.y > 860) {
                fighter->PlayCharacterSound(63);
                float args[] = {180, 0, 3};
                Spawn(861, position.x, position.y, direction, 1, args, 3);
                fighter->ShakeCamera(6);
                --lifetime;
                return;
            }
            break;
        case 1:
            SpellDust(*this);
            if (position.y < GroundHeight()) {
                fighter->PlayCharacterSound(63);
                float args[] = {0, 0.1f, 2};
                Spawn(861, position.x, GroundHeight(), direction, 1, args, 3);
                fighter->ShakeCamera(6);
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
            CheckGraze(0);
            scale.x += parameters[1];
            parameters[1] *= 0.85f;
            scale.y = scale.x;
            if (sequence_time == 6 && ((direction == 1 && position.x < kStageWidth) ||
                                       (direction == -1 && position.x > 0))) {
                float args[] = {parameters[0], 0.1f, static_cast<float>(sequence)};
                Spawn(861, position.x + direction * 80, position.y, direction, 1, args, 3);
            }
            break;
        case 4:
        case 5:
            parameters[1] *= 0.98f;
            StartMotion(*this);
            scale.y = scale.x += 0.005f;
            action_values[0] *= 0.98f;
            rotation.z += action_values[0];
            if (!Fade(*this, 7)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
        }
        if (Entered(*this, 4)) {
            --lifetime;
        }
        return;
    case 862:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            AdjustColumn(*this, 150);
            CheckGraze(0);
            CheckCancel(0);
            if (sequence_time == 25 && parameters[3] < 3) {
                NextColumn(*this);
            }
            if (sequence_time < 180 && hp >= 0) {
                StartMotion(*this);
            } else {
                ColumnDust(*this);
                speed.y -= 0.025f;
                if (position.y <= -512) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 1:
            StartMotion(*this);
            Decelerate(*this, 0.5f, 0.5f);
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[0];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0 && !FadeOut(*this, 5)) {
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            parameters[1] *= 0.995f;
            Move(*this);
            rotation.z += action_values[0];
            scale.y = scale.x += 0.001f;
            if (sequence_time >= 0 && !FadeOut(*this, 5)) {
                return;
            }
            break;
        case 3:
            if (!EarthColumn(*this, 150, true)) {
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 863:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                scale.y = scale.x += action_values[0];
                action_values[0] *= 0.98f;
                if (sequence_time >= 30) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
                if (sequence_time == 6 && parameters[1] <= 72 && fighter->hp > 0 && opponent->hp > 0) {
                    SpellChain(*this);
                }
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.995f;
                if (!Fade(*this, 3)) {
                    return;
                }
            }
            break;
        case 1:
            if (collision_limit <= 0) {
                ChainImpact(*this);
                --lifetime;
                return;
            }
            if (sequence_time >= 120) {
                // The lower bounds both test Y.
                if (position.x > kStageWidth + 100 || position.y < -100 ||
                    position.y > 1000 || position.y < -200) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            Decelerate(*this, 0.25f, 1);
            StartMotion(*this);
            if (sequence_time >= 10) {
                scale.y = scale.x *= 0.99f;
                if (!Fade(*this, 6)) {
                    return;
                }
            }
            break;
        case 3:
            if (fighter->action != 613) {
                --lifetime;
                return;
            }
            AtEffect(*this);
            if (fighter->sequence == 0 && fighter->frame <= 3) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 2 && fighter->frame >= 3) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (linked_parent) {
                ChainOrbit(*this);
            } else {
                ChainTrail(*this);
                if (!action_data[2] &&
                    (position.x > kStageWidth + 200 || position.x < -200 ||
                     position.y >= 1160 || position.y <= -400)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (sequence_time >= 300 || fighter->hp <= 0 ||
                (fighter->action >= 600 && fighter->action <= 689 &&
                 (fighter->action != 613 || fighter->sequence == 0))) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 890:
        if (fighter->action != 600) {
            --lifetime;
            return;
        }
        FollowSource(66, 67);
        if (fighter->frame >= 13) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 900:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (linked_parent) {
                StoryOrbit(*this);
                if (linked_parent->action_data[0] == 2) {
                    collision_limit = 0;
                    scale.y = scale.x *= 0.98f;
                    if (channels.alpha < 10) {
                        --lifetime;
                        return;
                    }
                    channels.alpha -= 10;
                    channels.green -= 10;
                    channels.blue -= 10;
                }
            } else if (!FadeOrbit(*this)) {
                return;
            }
            Move(*this);
            break;
        case 1:
            StoryParticle(*this);
            if (!Fade(*this, 10)) {
                return;
            }
            Move(*this);
            break;
        case 2:
            if (position.x > kStageWidth + 300 || position.x < -300 || position.y > 1000 || position.y < -200) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                if (collision_limit <= 0 || sequence_time >= parameters[3] || fighter->IsHit()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                scale.y = scale.x *= 0.92f;
                if (!FadeToRed(*this, 15)) {
                    return;
                }
            }
            Move(*this);
            break;
        case 3:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                ChargeOrbit(*this);
            }
            if (action_data[0] == 1) {
                LaunchOrbit(*this);
            }
            if (action_data[0] == 2) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 910:
        switch (sequence) {
        case 1:
            if (position.x > kStageWidth + 300 || position.x < -300 || position.y > 1000) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                StartMotion(*this);
                if (collision_limit <= 0 || position.y < GroundHeight() || fighter->IsHit()) {
                    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(30) * 0.1f + parameters[1], 2};
                    Spawn(910, position.x, position.y, direction, 1, args, 3);
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 2:
            StoryParticle(*this);
            if (!FadeToBlue(*this, 15)) {
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!action_data[0]) {
                if (fighter->action == 720 && fighter->sequence >= 3 && fighter->sequence <= 5) {
                    StoryRain(*this);
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.red -= 10;
                    channels.green -= 10;
                }
            }
            break;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;
    case 920:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                rotation.y *= 0.8f;
                if (rotation.y <= 1) {
                    rotation.y = 0;
                    action_data[0] = 1;
                    SplitOrb(*this);
                }
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                    return;
                }
            }
            if (action_data[0] == 1) {
                layer = 1;
                scale.y = scale.x += 0.1f;
                if (!Fade(*this, 20)) {
                    return;
                }
            }
            break;
        case 1:
            if (!action_data[0]) {
                if (sequence_time >= 90 || fighter->hp <= 0) {
                    OrbDust(*this, true);
                    --lifetime;
                    return;
                }
                if (hp < 0) {
                    OrbShots(*this, true);
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (!action_data[0]) {
                if (sequence_time >= 90) {
                    OrbShots(*this, false);
                    --lifetime;
                    return;
                }
                if (hp < 0 || fighter->hp <= 0) {
                    OrbDust(*this, false);
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
        case 5:
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 4:
        case 6:
            scale.y = scale.x += 0.3f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 7:
        case 8:
            if (action_data[0] <= 2) {
                StartMotion(*this);
                if (fighter->hp <= 0) {
                    StopOrbShot(*this);
                    return;
                }
            }
            if (!action_data[0]) {
                parameters[1] *= 0.9f;
                if (parameters[1] <= 0.1f) {
                    parameters[1] = 0;
                    action_data[0] = 1;
                    return;
                }
            }
            if (action_data[0] == 1 && ++action_data[1] >= 10) {
                AimOrbShot(*this);
                return;
            }
            if (action_data[0] == 2) {
                parameters[1] += 0.75f;
                scale.x += action_values[2];
                action_values[2] *= 0.9f;
                scale.y *= 0.95f;
                if (scale.y < 0.25f) {
                    scale.y = 0.25f;
                }
                CheckGraze(1);
                if (collision) {
                    StopOrbShot(*this);
                    return;
                }
            }
            if (action_data[0] == 3) {
                speed.y = speed.x = 0;
                scale.y = scale.x *= 0.9f;
                if (!Fade(*this, 15)) {
                    return;
                }
            }
            if (Outside(*this, 960, -200)) {
                --lifetime;
                return;
            }
            break;
        case 9:
        case 10:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            Spin(*this, 0.9f);
            scale.y = scale.x *= 0.99f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 970:
        switch (sequence) {
        case 0:
        case 1:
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
                OrbitOffset(*this);
            }
            if (action_data[0] == 1) {
                ++action_data[1];
                OrbitOffset(*this);
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                OrbitOffset(*this);
                if (!FadeOut(*this, 5)) {
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;
    case 998:
        rotation.z += 1;
        if (!sequence) {
            if (fighter->action > 153 && fighter->action < 158) {
                GuardOffset(*this, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                GuardOffset(*this, 94);
            }
            if (fighter->action == 158) {
                GuardOffset(*this, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1 && !Fade(*this, 10)) {
            return;
        }
        AdvanceLifetime(*this);
        return;
    default:
        UpdateCommonAction();
        return;
    }
}

#pragma inline_depth()
