#include "fighters/meirin_object_skills.h"
#include "fighters/meirin_object_spells.h"
#include "fighters/meirin_object_story.h"

void MeirinObject::Update() {
    using namespace meirin_objects;
    using ObjectMotion::Move;
    using ObjectMotion::AdvanceLifetime;
    using ObjectSetup::StartMotion;

    switch (action) {
    // Standard shots and trails.
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            CheckGraze(0);
            CheckCancel(6);
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            Expand(*this, 0.8f, 0.02f);
            if (sequence_time >= 5 && !FadeBlue(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        return;
    case 801:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (collision == kClashCanceled || SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            Decelerate(*this, 0.75f, 3);
            if (sequence_time % 4 == 0) {
                ArcTrail(*this, 801);
            }
            if (position.x > 1380 || position.x < -100 ||
                position.y > 1000 || position.y < -100) {
                --lifetime;
                return;
            }
            if (sequence_time > 40 || collision != kNoContact) {
                ArcBurst(*this, 801);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            ArcSpark(*this);
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 802:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            CheckGraze(0);
            CheckCancel(6);
            if (SpawnOnHit(0, 2, 5)) {
                SetSequence(2);
                scale.y = scale.x = 1;
                return;
            }
            if (sequence == 1 && (sequence_time >= 6 || fighter->action != 402)) {
                NextSequence();
                return;
            }
            break;
        case 2:
            scale.x *= 0.8f;
            scale.y += 0.05f;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            channels.blue -= 10;
            channels.red -= 10;
            break;
        case 3:
            Expand(*this, 0.6f, 0.02f);
            if (!FadeGreen(*this, 30)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.x *= 0.98f;
            scale.y += 0.05f;
            if (!FadeGreen(*this, 25)) {
                --lifetime;
                return;
            }
            position.y += 15;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            float args[] = {0, 0, 3};
            Spawn(802, position.x, position.y, direction, 1, args, 3);
            args[2] = 4;
            Spawn(802, position.x, position.y, direction, 1, args, 3);
        }
        return;
    case 805: {
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        float swirl[3];
        float x, y;
        switch (sequence) {
        case 0:
        case 1:
        case 3:
        case 4:
            Swirl(*this, swirl, false, x, y);
            Decelerate(*this, 0.5f, 2);
            CheckGraze(0);
            if (collision == kClashLost) {
                NextSequence();
                return;
            }
            Recover(*this, 10);
            if (collision_limit <= 0) {
                if (sequence <= 1) {
                    SetSequence(2);
                    return;
                }
                SetSequence(5);
                return;
            }
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (sequence_time >= 45) {
                NextSequence();
                return;
            }
            break;
        case 6:
        case 7:
        case 9:
        case 10:
            Decelerate(*this, 0.5f, 2);
            Swirl(*this, swirl, true, x, y);
            if ((sequence == 7 || sequence == 10) && sequence_time % 15 == 0) {
                float args[] = {0, 0, 12};
                Spawn(805, position.x, position.y, direction, 1, args, 3);
            }
            CheckGraze(0);
            if (collision == kClashLost) {
                NextSequence();
                return;
            }
            Recover(*this, 10);
            if (collision_limit <= 0) {
                if (sequence <= 7) {
                    SetSequence(8);
                    return;
                }
                SetSequence(11);
                return;
            }
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (sequence_time >= 45) {
                NextSequence();
                return;
            }
            break;
        // Keep the two recovery paths distinct until VC8 allocates its float temporaries.
        case 2:
        case 5:
            SlowSwirl(*this);
            break;
        case 8:
        case 11:
            SlowSwirl(*this);
            break;
        case 12:
            speed.x = -10;
            scale.y = scale.x += 0.05f;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 3)) {
            --lifetime;
        }
        if (Beginning(*this, 6)) {
            --lifetime;
        }
        if (Beginning(*this, 9)) {
            --lifetime;
        }
        if (Beginning(*this, 12)) {
            --lifetime;
        }
        return;
    }
    case 806:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            TurnTowardOpponent(0, parameters[3], 100);
            StartMotion(*this);
            scale.y = scale.x = 1.3f - Sin(sequence_time * 12) * 0.3f;
            if (sequence_time % 3 == 0) {
                float args[] = {0, 0, 3, 0};
                Spawn(806, position.x, position.y, direction, 1, args, 4);
            }
            if (CheckGraze(10) || collision == kClashLost) {
                EndTrail(*this);
                return;
            }
            Recover(*this, 4);
            if (sequence_time >= 60 || collision_limit <= 0) {
                EndTrail(*this);
                return;
            }
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x *= 0.9f;
            if (!FadeBlue(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            rotation.z = static_cast<float>(RandomRange(360));
            if (linked_parent->sequence == 1) {
                scale.y = scale.x += 0.1f;
                if (!FadeBlue(*this, 25)) {
                    --lifetime;
                    return;
                }
            } else {
                scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1.2f;
                channels.alpha = (static_cast<int>(Sin(sequence_time * 6)) + 2) * 64;
            }
            break;
        case 3:
            rotation.z += 5;
            scale.y = scale.x += 0.15f;
            if (!FadeBlue(*this, 25)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    // Skill effects.
    case 810:
        switch (sequence) {
        case 0:
            if (fighter->action != 500 && fighter->action != 501) {
                --lifetime;
                return;
            }
            scale.x += 0.1f;
            if (scale.x > 1) {
                scale.x = 1;
            }
            scale.y = scale.x;
            if (fighter->sequence == 2) {
                action_data[0] = 1;
            }
            if (sequence_time % 3 == 0 && fighter->sequence == 1) {
                float args[] = {0, 0, 8};
                Spawn(810, position.x, position.y, direction, 1, args, 3);
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.7f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            } else {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = static_cast<float>(RandomRange(5));
                args[2] = action_data[1] + 1.0f;
                Spawn(810, position.x + RandomRange(100) - 50, position.y + RandomRange(100) - 50,
                      direction, 1, args, 3);
                ++action_data[1];
                if (action_data[1] > 6) {
                    action_data[1] -= 7;
                }
            }
            AtFrame(*this);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            action_values[1] += 0.1f;
            parameters[1] *= 0.98f;
            StartMotion(*this);
            speed.y -= action_values[1];
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 8:
            rotation.z += 8;
            scale.x *= 0.98f;
            scale.y *= 0.98f;
            if (frame >= 2 && !Fade(*this, 8)) {
                --lifetime;
                return;
            }
            break;
        case 9:
            scale.x += 0.1f;
            scale.y += 0.1f;
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 811:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (collision == kClashCanceled || SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            Decelerate(*this, 0.75f, 3);
            if (sequence_time % 4 == 0) {
                ArcTrail(*this, 811);
            }
            if (position.x > 1380 || position.x < -100 ||
                position.y > 1000 || position.y < -100) {
                --lifetime;
                return;
            }
            if (sequence_time >= 8 || collision != kNoContact) {
                ArcBurst(*this, 811);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            ArcSpark(*this);
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 14:
            if (frame == 2) {
                Expand(*this, 0.9f, 0.01f);
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 812:
        switch (sequence) {
        case 0:
            if (fighter->action < 510 || fighter->action > 514) {
                --lifetime;
                return;
            }
            direction = fighter->direction;
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->sequence == 2 ||
                (fighter->sequence == 0 && fighter->frame == 0 && fighter->frame_time == 0)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (action_data[0] == 0) {
                scale.x += 0.1f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                if (sequence_time % 4 == 0) {
                    rotation.z = static_cast<float>(RandomRange(360));
                }
                if (fighter->action < 510 || fighter->action > 514) {
                    BreakTint(*this, 812);
                    --lifetime;
                    return;
                }
                direction = fighter->direction;
                if ((fighter->sequence == 2 && fighter->action <= 511) ||
                    (fighter->sequence == 1 && fighter->action >= 512) ||
                    (fighter->sequence == 0 && fighter->frame == 0)) {
                    BreakTint(*this, 812);
                    --lifetime;
                    return;
                }
                FollowFrame(*this);
                TintTrail(*this, 812);
            }
            break;
        case 2:
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            scale.y = scale.x *= 0.97f;
            parameters[1] *= 0.98f;
            StartMotion(*this);
            Move(*this);
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        return;
    case 815:
        switch (sequence) {
        case 0:
        case 5: {
            if (!Rising(*this) || action_data[0] != 0) {
                --lifetime;
                return;
            }
            if (action_data[1] == 0 && fighter->frame == 7) {
                action_data[1] = 1;
                if (fighter->collision == kNoContact) {
                    collision_limit = 1;
                }
            }
            CheckGraze(0);
            FollowFrame(*this);
            int delay = 6;
            if (fighter->skill_levels[1] >= 3) {
                delay = 9;
            }
            if (fighter->skill_levels[1] >= 4) {
                delay = 12;
            }
            if (sequence_time >= 6) {
                scale.x += 0.2f;
                scale.y *= 0.85f;
                position.x += direction * action_values[0];
                position.y += action_values[0];
                action_values[0] += action_values[1];
                action_values[1] -= 1;
                if (sequence_time >= delay && !FadeRed(*this, 25)) {
                    --lifetime;
                    return;
                }
            }
            if (sequence_time >= delay + 6) {
                collision_limit = 0;
            }
            if (action_values[1] < 0) {
                action_values[1] = 0;
            }
            if (fighter->frame == 11) {
                action_data[0] = 1;
            }
            break;
        }
        case 1:
            if (!Rising(*this)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                if (sequence_time >= 1 && !FadeRed(*this, 15)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.01f);
                if (fighter->frame == 11) {
                    action_data[0] = 1;
                    return;
                }
                FollowFrame(*this);
            } else {
                if (sequence_time >= 1 && !FadeRed(*this, 25)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.01f);
            }
            break;
        case 2:
            if (!Rising(*this)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                if (sequence_time >= 1 && !FadeRed(*this, 5)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.02f);
                if (fighter->frame == 11) {
                    action_data[0] = 1;
                    return;
                }
                FollowFrame(*this);
            } else {
                if (sequence_time >= 1 && !FadeRed(*this, 5)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.02f);
            }
            break;
        case 3:
            if (!Rising(*this)) {
                --lifetime;
                return;
            }
            rotation.z += 10;
            if (action_data[0] == 0) {
                if (sequence_time >= 1 && !FadeRed(*this, 15)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.01f);
                if (fighter->frame == 11) {
                    action_data[0] = 1;
                    return;
                }
                FollowFrame(*this);
            } else {
                if (sequence_time >= 1 && !FadeRed(*this, 25)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.01f);
            }
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        return;
    case 816:
        switch (sequence) {
        case 0:
            if (!Falling(*this) || action_data[0] != 0) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.98f;
            Dim(*this);
            break;
        case 1:
            if (!Falling(*this)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                if (sequence_time >= 1 && !FadeRed(*this, 15)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.01f);
                if (fighter->frame == 11) {
                    action_data[0] = 1;
                    return;
                }
            } else {
                if (sequence_time >= 1 && !FadeRed(*this, 10)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.01f);
            }
            break;
        case 2:
            if (!Falling(*this)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                if (sequence_time >= 1 && !FadeRed(*this, 12)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.02f);
                if (fighter->frame == 11) {
                    action_data[0] = 1;
                    return;
                }
            } else {
                if (sequence_time >= 1 && !FadeRed(*this, 5)) {
                    --lifetime;
                    return;
                }
                GrowRing(*this, 0.02f);
            }
            break;
        case 3:
            rotation.z += action_values[0];
            if (!FadeRed(*this, 5)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            parameters[1] *= 0.95f;
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (action_data[0] == 0) {
                Brighten(*this, 20);
                FollowOverlay(*this);
            } else {
                scale.y = scale.x *= 0.99f;
                Dim(*this);
            }
            break;
        case 1:
            if (action_data[0] == 0) {
                FollowOverlay(*this);
            }
            Dim(*this);
            scale.x *= 0.95f;
            scale.y += action_values[0];
            action_values[0] *= 0.9f;
            if (action_values[0] < 0.01f) {
                action_values[0] = 0.01f;
            }
            break;
        case 2:
            if (action_data[0] == 0) {
                Brighten(*this, 10);
                FollowOverlay(*this);
            } else {
                Dim(*this);
                scale.y = scale.x *= 0.98f;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        return;
    case 820:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            Expand(*this, 0.8f, 0.01f);
            if (frame >= 10 && !Fade(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            Expand(*this, 0.8f, 0.01f);
            if (frame >= 19 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            scale.x *= 0.95f;
            scale.y *= 0.9f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            StartMotion(*this);
            parameters[1] *= 0.95f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.1f;
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 3)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 4)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 5)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 6)) {
            --lifetime;
            return;
        }
        return;
    case 821:
        switch (sequence) {
        case 0:
        case 2:
        case 3:
            if (action_data[0] == 0) {
                if (SpawnOnHit(0, 4, 5)) {
                    --lifetime;
                    return;
                }
                scale.x += 0.25f;
                if (scale.x > 1.25f) {
                    scale.x = 1.25f;
                }
                scale.y = scale.x;
                CheckGraze(0);
                if (position.y != GroundHeight() || collision_limit <= 0) {
                    action_data[0] = 1;
                }
                if (sequence_time % 3 == 0) {
                    float args[] = {0, 0, 1};
                    Spawn(821, position.x + RandomRange(50) - 25, position.y, direction, 1, args, 3);
                }
            }
            if (action_data[0] == 1) {
                parameters[1] *= 0.9f;
                collision_limit = 0;
                scale.y *= 0.9f;
                if (!Fade(*this, 30)) {
                    --lifetime;
                    return;
                }
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 1:
            rotation.z -= 1;
            scale.y *= 0.98f;
            scale.x *= 0.95f;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1480 || position.x < -200 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if ((fighter->action != 550 && fighter->action != 551) || fighter->sequence != 2) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            SwirlSpark(*this);
            break;
        case 1:
            if ((fighter->action != 550 && fighter->action != 551) || !FollowTint(*this, false)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 825:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            CheckGraze(0);
            CheckCancel(1);
            if (frame <= 6 && SpawnOnHit(0, 2, 2)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                if (fighter->action == 560 || fighter->action == 561) {
                    FollowFrame(*this);
                } else {
                    action_data[0] = 1;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        return;
    case 826:
        switch (sequence) {
        case 0:
            if (!ChargeActive(*this)) {
                --lifetime;
                return;
            }
            ChaseHand(*this, false);
            break;
        case 1:
            if (!ChargeActive(*this)) {
                --lifetime;
                return;
            }
            ChaseHand(*this, true);
            break;
        case 2:
            scale.y = scale.x *= 0.98f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (SpawnOnHit(0, 2, 2)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (collision != kNoContact) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                ++action_data[0];
                if (action_data[0] >= 2) {
                    collision = kNoContact;
                }
            }
            action_data[1] += 6;
            if (sequence_time % 2 == 0) {
                float args[] = {static_cast<float>(action_data[1]), 0, 5};
                Spawn(826, position.x, position.y, direction, 1, args, 3);
            }
            if (collision_limit <= 0) {
                --lifetime;
                return;
            }
            TurnTowardOpponent(0, parameters[3] + 1, 100);
            StartMotion(*this);
            if (position.x >= 1480 || position.x < -200 ||
                sequence_time >= parameters[3] * 6 * fighter->skill_levels[7] + 15) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            SetHue(linked_parent->action_data[1]);
            break;
        case 5:
            scale.y = scale.x *= 0.96f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (!ChargeActive(*this)) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x + fighter->direction * 110;
            position.y = fighter->position.y + 100;
            if (collision != kNoContact && collision != kClashCanceled) {
                collision = kNoContact;
                collision_limit = 1;
                ++fighter->action_data[0];
                if (fighter->action_data[0] >= 8) {
                    fighter->action_data[0] = 8;
                }
            }
            if (sequence_time % 5 == 0) {
                float args[] = {0, 0, 7};
                SpawnChild(826, position.x, position.y, direction, 1, args, 3);
            }
            break;
        case 7:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            rotation.z -= 4;
            scale.y = scale.x *= 0.98f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    return;
                }
            } else if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 827:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            speed.x *= 0.98f;
            speed.y -= 0.25f;
            rotation.z = -Atan2(speed.y, speed.x);
            if (RandomRange(100) <= 7) {
                ArcTrail(*this, 827);
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -200) {
                --lifetime;
                return;
            }
            if (collision != kNoContact || sequence_time >= 90) {
                ArcBurst(*this, 827);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            ArcSpark(*this);
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 14:
            if (action_data[0] == 0) {
                if (fighter->action < 570 || fighter->action > 573) {
                    action_data[0] = 1;
                } else if (fighter->sequence == 0 && fighter->frame == 0) {
                    action_data[0] = 1;
                } else if (fighter->sequence >= 2) {
                    action_data[0] = 1;
                } else {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y;
                }
            } else if (!Fade(*this, 12)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    // Spell and system effects.
    case 848:
        switch (sequence) {
        case 0:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 322 && fighter->action != 418 && fighter->action != 696) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (fighter->action != 308) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x + direction * speed.x;
            position.y = fighter->position.y + speed.y;
            break;
        case 2:
            StartMotion(*this);
            parameters[1] *= 0.94f;
            position.x += direction * speed.x;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 5) {
                if (channels.alpha <= 5) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 5;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
        }
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        return;
    case 849:
        if (sequence == 0) {
            FollowActor(*this, 109, 84);
            if (fighter->action != 500 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            FollowActor(*this, 61, 232);
            if (!Rising(*this) || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            FollowActor(*this, 61, 232);
            if (fighter->action != 606 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            skill_index = 5;
            if (collision == kGrazed) {
                ++collision_limit;
                collision = kNoContact;
            }
            if (collision != kNoContact) {
                ++action_data[0];
                if (action_data[0] > 5) {
                    collision = kNoContact;
                    action_data[0] = 0;
                }
            }
            FollowSource(38, 54);
            if ((fighter->action != 525 || fighter->sequence != 1) &&
                (fighter->action != 526 || fighter->sequence != 1)) {
                --lifetime;
                return;
            }
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        return;
    case 850:
        switch (sequence) {
        case 0:
            GrowAura(*this);
            break;
        case 1:
            if (!DriftAura(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        return;
    case 851:
        switch (sequence) {
        case 0:
            GrowAura(*this);
            break;
        case 1:
            if (!DriftAura(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            rotation.z += action_values[0];
            speed.y -= 0.1f;
            scale.y = scale.x *= 0.99f;
            speed.y -= 0.05f;
            if (sequence_time >= 15) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        return;
    case 852:
        switch (sequence) {
        case 0:
            rotation.z = static_cast<float>(RandomRange(360));
            scale.y = scale.x += 0.01f;
            FollowFrame(*this);
            if (fighter->action != 602) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 1) {
                ignore_time_stop = 0;
            }
            if (fighter->sequence == 2 && fighter->frame >= 1) {
                scale.y = scale.x = 1;
                NextSequence();
                return;
            }
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            if (action_data[0] == 0) {
                FlyBurst(*this, false);
            } else if (!ShrinkBurst(*this)) {
                --lifetime;
                return;
            }
            if (position.x > 1680 || position.x < -400) {
                --lifetime;
                return;
            }
            break;
        case 2:
            FollowFrame(*this);
            rotation.z += 4;
            scale.y = scale.x *= 0.99f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                    channels.green += 20;
                    channels.red += 20;
                } else {
                    channels.alpha = 255;
                    channels.green = 255;
                    channels.red = 255;
                    action_data[0] = 1;
                    return;
                }
            } else {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                    channels.green -= 20;
                    channels.red -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            FollowFrame(*this);
            scale.y = scale.x *= 0.97f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                    channels.green += 20;
                    channels.red += 20;
                } else {
                    channels.alpha = 255;
                    channels.green = 255;
                    channels.red = 255;
                    action_data[0] = 1;
                    return;
                }
            } else {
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
            ExpandSprite(*this, 0.96f);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 10;
            channels.red -= 10;
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 853:
        switch (sequence) {
        case 0:
            rotation.z = static_cast<float>(RandomRange(360));
            scale.x += 0.02f;
            if (scale.x > 1) {
                scale.x = 1;
            }
            scale.y = scale.x;
            FollowFrame(*this);
            if (fighter->action != 603) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 1) {
                ignore_time_stop = 0;
            }
            if (fighter->sequence == 2 && !fighter->time_stop) {
                collision_limit = 10;
                CheckGraze(0);
                CheckCancel(0);
                if (collision != kNoContact) {
                    ++action_data[1];
                    if (action_data[1] >= 8) {
                        action_data[1] = 0;
                        collision = kNoContact;
                    }
                }
                if (sequence_time % 8 == 0) {
                    float args[] = {0, 0, 5};
                    SpawnChild(853, position.x, position.y, direction, 1, args, 3);
                }
            }
            if (fighter->sequence == 3 && fighter->frame >= 2) {
                collision_limit = 10;
                scale.y = scale.x = 1;
                NextSequence();
                return;
            }
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            if (action_data[0] == 0) {
                FlyBurst(*this, true);
            } else if (!ShrinkBurst(*this)) {
                --lifetime;
                return;
            }
            if (position.x > 1880 || position.x < -600) {
                --lifetime;
                return;
            }
            break;
        case 2:
            FollowFrame(*this);
            rotation.z += 4;
            scale.y = scale.x *= 0.99f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    return;
                }
            } else {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            FollowFrame(*this);
            scale.y = scale.x *= 0.97f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    return;
                }
            } else {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            ExpandSprite(*this, 0.96f);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            rotation.z += 6;
            rotation.y += action_values[0];
            rotation.x += action_values[1];
            scale.y = scale.x *= 0.98f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    return;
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
        return;
    case 854:
        switch (sequence) {
        case 0:
            scale.y = scale.x *= 0.99f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            Expand(*this, 0.8f, 0.01f);
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            Expand(*this, 0.8f, 0.01f);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            SetHue(action_data[0]);
            action_data[0] += 5;
            if (parameters[1] <= 5) {
                scale.y = scale.x *= 0.98f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            parameters[1] *= 0.92f;
            StartMotion(*this);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 855:
        switch (sequence) {
        case 0:
            scale.y = scale.x *= 0.99f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            Expand(*this, 0.8f, 0.01f);
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            Expand(*this, 0.8f, 0.01f);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            SetHue(action_data[0]);
            action_data[0] += 5;
            if (parameters[1] <= 20) {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            parameters[1] *= 0.95f;
            StartMotion(*this);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 856:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            Decelerate(*this, 1.75f, 3);
            if (sequence_time % 4 == 0) {
                ArcTrail(*this, 856);
            }
            if (position.x > 1380 || position.x < -100 ||
                position.y > 1000 || position.y < -100) {
                --lifetime;
                return;
            }
            if (sequence_time >= 8 || collision != kNoContact) {
                ArcBurst(*this, 856);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            ArcSpark(*this);
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 14:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            parameters[1] -= 1.75f;
            if (parameters[1] < 3) {
                parameters[1] = 3;
            }
            scale.x += 0.075f;
            scale.y += 0.0375f;
            StartMotion(*this);
            if (sequence_time >= 6 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 857:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if ((fighter->action != 607 && fighter->action != 657) || fighter->sequence > 2) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            SwirlSpark(*this);
            break;
        case 1:
            if ((fighter->action != 607 && fighter->action != 657) || !FollowTint(*this, true)) {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
            ExpandSprite(*this, 0.95f);
            if (parameters[1] <= 0.02f) {
                parameters[1] = 0.02f;
            }
            if (sequence_time >= 25 && !Fade(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            ExpandSprite(*this, 0.96f);
            if (parameters[1] <= 0.03f) {
                parameters[1] = 0.03f;
            }
            if (sequence_time >= 20 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            SetHue(action_data[0]);
            action_data[0] += 5;
            if (parameters[1] <= 20) {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            parameters[1] *= 0.95f;
            StartMotion(*this);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 858:
        switch (sequence) {
        case 0:
            Orbit(*this);
            if (action_data[0] == 0) {
                scale.x += 0.05f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                if (parameters[1] >= 600 || fighter->hp <= 0 || opponent->hp <= 0) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
                if (std::fabs(Sin(parameters[0])) <= 0.05f) {
                    collision_limit = 1;
                    CheckGraze(0);
                } else {
                    collision = kNoContact;
                    collision_limit = 0;
                }
            } else {
                collision_limit = 0;
                scale.x *= 0.96f;
                scale.y *= 0.95f;
                if (!Fade(*this, 5)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            scale.y = scale.x += action_values[1];
            action_values[1] -= 0.05f;
            if (action_values[1] <= 0.01f) {
                action_values[1] = 0.01f;
            }
            rotation.z += action_values[0];
            action_values[0] *= 0.85f;
            if (!Fade(*this, 3)) {
                --lifetime;
                return;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            rotation.z += action_values[0];
            scale.y = scale.x *= 0.99f;
            if (speed.y > 0) {
                speed.y -= 0.75f;
            } else {
                speed.y -= 0.05f;
            }
            speed.x *= 0.98f;
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.99f;
                if (!Fade(*this, 2)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 859:
        switch (sequence) {
        case 0:
        case 1:
            if (action_data[0] == 0) {
                position.x = opponent->position.x;
                position.y = opponent->position.y + 100;
                rotation.z = parameters[3] + fighter->action_values[1];
                if (fighter->action != 609) {
                    --lifetime;
                    return;
                }
                if (fighter->sequence != 3) {
                    SetSequence(2);
                    action_data[0] = 1;
                }
            }
            break;
        case 2:
            scale.x += 0.2f;
            scale.y += 0.2f;
            break;
        case 3:
            ExpandSprite(*this, 0.8f);
            if (parameters[1] <= 0.01f) {
                parameters[1] = 0.01f;
            }
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x += 0.01f;
            SetHue(action_data[0]);
            action_data[0] += 5;
            if (parameters[1] <= 20) {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            parameters[1] *= 0.95f;
            StartMotion(*this);
            Move(*this);
            break;
        case 5:
            ExpandSprite(*this, 0.97f);
            if (channels.alpha >= 3) {
                channels.alpha -= 3;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (channels.alpha <= 250) {
                channels.alpha += 5;
            } else {
                channels.alpha = 255;
            }
            scale.y = scale.x += 0.0025f;
            if (fighter->action != 609) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 3) {
                --lifetime;
                return;
            }
            break;
        case 7:
            scale.y = scale.x *= 0.995f;
            SetHue(action_data[0]);
            action_data[0] += 5;
            if (parameters[1] <= 20) {
                scale.y = scale.x *= 0.97f;
                if (channels.alpha >= 1) {
                    channels.alpha -= 1;
                } else {
                    --lifetime;
                    return;
                }
            }
            parameters[1] *= 0.93f;
            StartMotion(*this);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 3)) {
            --lifetime;
            return;
        }
        return;
    case 861:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            SetHue(sequence_time * 2);
            if (action_data[0] == 0) {
                Brighten(*this, 20);
                FollowFan(*this);
            } else {
                scale.y = scale.x *= 0.99f;
                Dim(*this);
            }
            break;
        case 1:
            SetHue(sequence_time * 2 + static_cast<int>(parameters[1]));
            if (action_data[0] == 0) {
                FollowFan(*this);
            }
            Dim(*this);
            scale.x *= 0.95f;
            scale.y += action_values[0];
            action_values[0] *= 0.9f;
            if (action_values[0] < 0.01f) {
                action_values[0] = 0.01f;
            }
            break;
        case 2:
            SetHue(sequence_time * 2);
            if (action_data[0] == 0) {
                Brighten(*this, 10);
                FollowFan(*this);
            } else {
                Dim(*this);
                scale.y = scale.x *= 0.98f;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        return;

    // Story actions.
    case 900:
        switch (sequence) {
        case 0:
            if (fighter->action != 711) {
                --lifetime;
                return;
            }
            direction = fighter->direction;
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->sequence <= 1 || fighter->sequence >= 6) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (action_data[0] == 0) {
                scale.x += 0.1f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                if (sequence_time % 4 == 0) {
                    rotation.z = static_cast<float>(RandomRange(360));
                }
                if (fighter->action != 711) {
                    BreakTint(*this, 900);
                    --lifetime;
                    return;
                }
                direction = fighter->direction;
                if (fighter->sequence <= 1 || fighter->sequence >= 6) {
                    BreakTint(*this, 900);
                    --lifetime;
                    return;
                }
                FollowFrame(*this);
                TintTrail(*this, 900);
            }
            break;
        case 2:
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            scale.y = scale.x *= 0.97f;
            parameters[1] *= 0.98f;
            StartMotion(*this);
            Move(*this);
            break;
        case 3:
            if (fighter->action != 710 || fighter->sequence != 3) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            SwirlSpark(*this);
            break;
        case 4:
            if (fighter->action != 710 || fighter->sequence != 3) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            action_data[0] += 20;
            SetHue(action_data[0]);
            break;
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11: {
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            if (sequence_time % 10 == 0) {
                ArcTrail(*this, 811, 2);
            }
            if (position.x > 1380 || position.x < -100 ||
                position.y > 1000 || position.y < -100) {
                --lifetime;
                return;
            }
            // A difficulty outside 0..3 has no assigned duration in the retail game.
            int duration;
            switch (g_Difficulty) {
            case 3:
                duration = 240;
                break;
            case 2:
                duration = 180;
                break;
            case 1:
                duration = 120;
                break;
            case 0:
                duration = 60;
                break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
            default:
                duration = 60;
                break;
#endif
            }
            if (sequence_time >= duration || collision != kNoContact || fighter->IsHit()) {
                ArcBurst(*this, 811, 2);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        return;
    case 901:
        switch (sequence) {
        case 0:
            if (fighter->action != 712) {
                --lifetime;
                return;
            }
            scale.x += parameters[3] * 0.1f;
            if (scale.x > parameters[3]) {
                scale.x = parameters[3];
            }
            scale.y = scale.x;
            if (fighter->sequence == 4) {
                action_data[0] = 1;
            }
            if (fighter->sequence == 3) {
                if (sequence_time % 3 == 0) {
                    StorySpark(*this);
                }
                if (parameters[3] > 1) {
                    SetExtraBox(static_cast<int>(scale.x * -64), static_cast<int>(scale.x * 64),
                                static_cast<int>(scale.x * 64), static_cast<int>(scale.x * -64), 0, 0, 0);
                }
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.7f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            } else {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = static_cast<float>(RandomRange(5));
                args[2] = action_data[1] + 1.0f;
                Spawn(901, position.x + RandomRange(100) - 50, position.y + RandomRange(100) - 50,
                      direction, 1, args, 3);
                ++action_data[1];
                if (action_data[1] > 6) {
                    action_data[1] -= 7;
                }
            }
            AtFrame(*this);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            action_values[1] += 0.1f;
            parameters[1] *= 0.98f;
            StartMotion(*this);
            speed.y -= action_values[1];
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 8:
            rotation.z += 8;
            scale.x *= 0.98f;
            scale.y *= 0.98f;
            if (frame >= 2 && !Fade(*this, 8)) {
                --lifetime;
                return;
            }
            break;
        case 9:
            scale.x += 0.1f;
            scale.y += 0.1f;
            break;
        case 10:
            scale.y = scale.x *= 0.99f;
            if (!Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 10)) {
            --lifetime;
            return;
        }
        return;
    case 902:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            Expand(*this, 0.8f, 0.01f);
            if (frame >= 10 && !Fade(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x *= 0.95f;
            scale.y *= 0.9f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            parameters[1] *= 0.95f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.1f;
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 2)) {
            --lifetime;
            return;
        }
        return;
    case 910:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            speed.x *= 0.995f;
            speed.y -= 0.05f;
            rotation.z = -Atan2(speed.y, speed.x);
            if (RandomRange(100) <= 7) {
                ArcTrail(*this, 910);
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -200) {
                --lifetime;
                return;
            }
            if (collision != kNoContact || fighter->IsHit() || sequence_time >= 180) {
                ArcBurst(*this, 910);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            ArcSpark(*this);
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 20)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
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
            if (action_data[0] == 0) {
                if (channels.alpha <= 240) {
                    channels.alpha += 15;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
                FollowPoint(*this);
            }
            if (action_data[0] == 1) {
                ++action_data[1];
                FollowPoint(*this);
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                FollowPoint(*this);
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
    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;
    case 989:
        if (fighter->action < 300) {
            --lifetime;
            return;
        }
        if (fighter->hit_stop > 0) {
            return;
        }
        if (sequence == 0) {
            position.x = fighter->position.x + direction * parameters[0];
            position.y = fighter->position.y + parameters[1];
            scale.x += 0.001f;
            scale.y += 0.001f;
            if (channels.blue < 250) {
                channels.blue += 5;
            } else {
                channels.blue = 255;
                channels.green += 4;
            }
            if (sequence_time >= 120) {
                SetSequence(2);
                float args[] = {0, 0, 3};
                SpawnChild(989, position.x, position.y, direction, 1, args, 3);
                channels.blue = 255;
                channels.green = 255;
                channels.red = 255;
                return;
            }
        }
        if (sequence == 1) {
            if (channels.alpha < 250) {
                channels.alpha += 5;
            } else {
                channels.alpha = 255;
            }
            scale.x -= 0.002f;
            scale.y -= 0.002f;
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence == 2) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 2) {
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.9f;
            channels.alpha -= 10;
            channels.green -= 10;
            channels.red -= 10;
        }
        if (sequence == 3) {
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            scale.x += 0.1f;
            scale.y += 0.1f;
            channels.alpha -= 5;
            channels.green -= 5;
            channels.red -= 5;
        }
        AdvanceLifetime(*this);
        return;
    case 990:
        position.x = fighter->position.x - direction * 82;
        position.y = fighter->position.y + 132;
        if (!((fighter->action == 600 && fighter->sequence == 1) ||
              (fighter->action == 601 && fighter->sequence == 1) ||
              (fighter->action == 602 && fighter->sequence == 1) ||
              (fighter->action == 619 && fighter->sequence == 4) ||
              (fighter->action == 619 && fighter->sequence == 5) ||
              (fighter->action == 731 && fighter->sequence == 1) ||
              (fighter->action == 731 && fighter->sequence == 2) ||
              (fighter->action == 733 && fighter->sequence == 1) ||
              (fighter->action == 733 && fighter->sequence == 2))) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 998:
        rotation.z -= 10;
        if (action_data[0] == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                FollowActor(*this, 57, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                FollowActor(*this, 57, 94);
            }
            if (fighter->action == 158) {
                FollowActor(*this, 57, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                action_data[0] = 1;
                fighter->guard_effect_active = 0;
            }
        } else if (!Fade(*this, 10)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 999:
        switch (sequence) {
        case 0:
        case 1:
            fighter->position.x = position.x;
            if (position.x > 1480 || position.x < -200) {
                --lifetime;
                return;
            }
            if (sequence >= 1) {
                speed.y -= gravity.y;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            speed.x = 15;
            speed.y = 15;
            gravity.y = 0.2f;
        }
        return;
    default:
        UpdateCommonAction();
        return;
    }
}
