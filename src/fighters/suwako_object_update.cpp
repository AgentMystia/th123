#include "fighters/suwako.h"

// Keep the distance tests on the single-precision fabs overload.
#pragma inline_depth(0)
#include "fighters/suwako_object_shots.h"
#include "fighters/suwako_object_skills.h"
#include "fighters/suwako_object_spells.h"
#include "fighters/suwako_object_story.h"

void SuwakoObject::Update() {
    using namespace suwako_objects;

    double facing;
    float& vx = speed.x;
    float& growth = action_values[0];
    float* const& values = parameters;
    float& width = scale.x;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0: {
            action_values[0] = Sin(action_values[1]) * 20;
            parameters[1] += 0.25f;
            action_values[1] += 8;
            SetVelocity(parameters[0] + action_values[0], parameters[1]);
            if (SpawnOnHit(0, 0, 4)) {
                Retire(*this);
                return;
            }
            if (sequence_time > 180 || collision_limit <= 0) {
                SplitDroplet(*this);
                Retire(*this);
                return;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        }
        case 1:
            speed.y -= 0.3f;
            if (!Fade(*this, 7)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.02f);
            break;
        case 2:
            if (!Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.05f);
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 801:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || SpawnOnHit(0, 2, 5)) {
                Retire(*this);
                return;
            }
            rotation.z += 33;
            if (sequence_time % 3 == 0) {
                float args[3] = {rotation.z, 0, 1};
                Spawn(801, position.x, position.y, direction, 1, args, 3);
            }
            if (position.x > 1480 || position.x < -400 || position.y > 1100 || position.y < -300) {
                Retire(*this);
                return;
            }
            CheckGraze(action_data[1]);
            CheckCancel(action_data[2]);
            if (collision != kNoContact) {
                if (collision == kClashLost || collision == kClashWon || collision == kGrazed ||
                    collision_limit <= 0) {
                    SetSequence(3);
                    vx *= -0.5f;
                    speed.y = 7.5f;
                    return;
                }
                collision = kNoContact;
            }
            if (parameters[3] > 0) {
                BounceStone(*this);
            }
            Move(*this);
            break;
        case 1:
            rotation.z += 10;
            Grow(*this, 0.02f);
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                Retire(*this);
                return;
            }
            channels.green -= 15;
            channels.blue -= 15;
            break;
        case 2:
            width += 0.1f;
            scale.y += 0.1f;
            if (channels.alpha <= 20) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
            channels.green -= 20;
            channels.blue -= 20;
            break;
        case 3:
            speed.y -= 0.5f;
            rotation.z += 5;
            rotation.y += 5;
            rotation.x += 5;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 805:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            StartMotion(*this);
            position.y = GroundHeight();
            if (SpawnOnHit(0, 4, 5)) {
                Retire(*this);
                return;
            }
            if (!sequence_time) {
                fighter->PlayCharacterSound(7);
            }
            if (sequence_time % 5 == 0) {
                SurfaceSpray(*this);
            }
            if (fabs(position.x - opponent->position.x) <= 75) {
                BreakSurface(*this);
                Retire(*this);
                return;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            if (frame >= 7) {
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
            } else if (SpawnOnHit(0, 4, 5)) {
                SetFrame(7);
                return;
            }
            break;
        case 2:
        case 3:
            if (frame <= 18 && collision_limit > 0 && SpawnOnHit(0, 2, 5)) {
                collision_limit = 0;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 3)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 4)) {
            Retire(*this);
        }
        return;

    case 806:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (!action_data[0]) {
                rotation.z += action_values[1];
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                if ((fighter->action != 412 && fighter->action != 414) ||
                    (fighter->action == 414 && fighter->sequence == 3)) {
                    action_data[0] = 2;
                    collision_limit = 0;
                    return;
                }
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    collision_limit = 1;
                }
                if (collision != kNoContact) {
                    ScatterOrbit(*this);
                    Retire(*this);
                    return;
                }
                position.x = fighter->position.x + Cos(-parameters[0]) * parameters[1] * direction;
                position.y = fighter->position.y - fighter->attack_frame->effect_y +
                             Sin(-parameters[0]) * (parameters[1] * 0.2f) + growth;
                layer = 1 - 2 * (Sin(-parameters[0]) >= 0);
                parameters[0] += 6;
                if (fighter->release_orbiting_shots) {
                    action_data[0] = 1;
                    collision_limit = 1;
                    parameters[0] = 15.0f - RandomRange(30);
                    parameters[1] = RandomRange(10) + 15.0f;
                    StartMotion(*this);
                    channels.alpha = 255;
                }
            }
            // The released shot already accelerates and checks grazing on this tick.
            if (action_data[0] == 1) {
                rotation.z += action_values[1] * 3;
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                parameters[1] += 0.25f;
                StartMotion(*this);
                CheckGraze(1);
                if (collision != kNoContact) {
                    ScatterOrbit(*this);
                    Retire(*this);
                    return;
                }
                if (position.x > 1580 || position.x < -300 || position.y > 1200 || position.y < -200) {
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 2) {
                speed.y -= 0.5f;
                rotation.z += action_values[1];
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 2:
        case 3:
            speed.y -= 0.5f;
            rotation.z += growth;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 807:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 3)) {
                Retire(*this);
                return;
            }
            if (!action_data[0]) {
                width += 0.07f;
                if (width > 1) {
                    width = 1;
                    collision_limit = 1;
                    action_data[0] = 1;
                }
                scale.y = width;
            }
            speed.y -= 1.25f;
            if (sequence_time % 12 == 0) {
                float args[4] = {0, 0, 2, width};
                Spawn(807, position.x, position.y, direction, 1, args, 4);
            }
            CheckGraze(3);
            if (position.y < GroundHeight() || collision != kNoContact) {
                float args[4] = {-10.0f - RandomRange(160), RandomRange(6) + 7.0f, 2,
                                 RandomRange(5) * 0.1f + 1};
                Spawn(807, position.x, position.y, direction, 1, args, 4);
                SetSequence(1);
                speed.y = vx = 0;
                fighter->PlayCharacterSound(9);
                return;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            Grow(*this, 0.2f);
            if (!FadeToBlue(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            speed.y -= 0.3f;
            Grow(*this, 0.005f);
            if (!FadeToBlue(*this, 8)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 4)) {
            Retire(*this);
        }
        return;

    case 808:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (SpawnOnHit(0, 0, 3)) {
                    Retire(*this);
                    return;
                }
                speed.y -= 0.2f;
                Grow(*this, 0.075f);
                CheckCancel(4);
                if (position.y < GroundHeight() || collision != kNoContact) {
                    collision_limit = 0;
                    SplitSplash(*this);
                    action_data[0] = 1;
                    scale.y = width *= 1.2f;
                    return;
                }
            } else {
                speed.y = vx = 0;
                Grow(*this, 0.1f);
                if (!FadeToBlue(*this, 20)) {
                    Retire(*this);
                    return;
                }
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            speed.y -= 0.2f;
            Grow(*this, 0.005f);
            if (!FadeToBlue(*this, 8)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 809:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            ObjectMotion::Accumulate(rotation.z, growth);
            growth *= 0.95f;
            if (growth < 1) {
                growth = 1;
            }
            if (SpawnOnHit(0, 4, 5)) {
                Retire(*this);
                return;
            }
            if (speed.y < 0) {
                ClearMask();
            }
            speed.y -= 0.2f;
            CheckGraze(0);
            if (collision != kNoContact || (position.y <= GroundHeight() && speed.y < 0)) {
                ScatterShell(*this, true);
                Retire(*this);
                return;
            }
            if (position.x > 1580 || position.x < -300 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 1:
        case 2:
            ObjectMotion::Accumulate(rotation.z, growth);
            growth *= 0.95f;
            if (growth < 1) {
                growth = 1;
            }
            if (SpawnOnHit(0, 0, 2)) {
                Retire(*this);
                return;
            }
            if (speed.y < 0) {
                ClearMask();
            }
            speed.y -= 0.2f;
            CheckGraze(0);
            if (collision != kNoContact || (position.y <= GroundHeight() && speed.y < 0)) {
                ScatterShell(*this, false);
                Retire(*this);
                return;
            }
            if (position.x > 1580 || position.x < -300 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 6:
            if (!FallingFlake(*this, 0.5f, growth)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
        case 8:
        case 9:
            if (!FallingFlake(*this, 0.25f, growth)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 810: {
        // Skill jets scale with the spawn size. Story jets (920) use a fixed cutoff.
        enum { story = false };
        switch (sequence) {
        case 0:
            if (!action_data[1]) {
                if ((fighter->action == 500 || fighter->action == 501) && fighter->sequence <= 2) {
                    position.y = fighter->position.y;
                    position.x = fighter->position.x;
                    if (sequence_time % 5 == 0) {
                        WaterSpray(*this, -20, 140, 5);
                    }
                } else {
                    action_data[1] = 1;
                }
                GrowJet(*this, story);
            } else {
                speed.y -= 0.2f;
                width *= 0.97f;
                if (width < (story ? 0.01f : parameters[1] * 0.01f) || !FadeToBlue(*this, 5)) {
                    Retire(*this);
                    return;
                }
                scale.y = width;
            }
            break;
        case 1:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            action_values[1] = linked_parent->position.y - position.y;
            growth += 30;
            width = linked_parent->scale.x * 2;
            if (!action_data[1]) {
                SetExtraBox(static_cast<int>(-32 * width), static_cast<int>(-action_values[1]),
                            static_cast<int>(32 * width), 0, static_cast<short>(parameters[0]), 0, 0);
                if ((fighter->action == 500 || fighter->action == 501) && fighter->sequence <= 2) {
                    CheckGraze(0);
                    if (collision != kNoContact && ++action_data[0] >= 6) {
                        action_data[0] = 0;
                        collision = kNoContact;
                    }
                } else {
                    action_data[1] = 1;
                    collision_limit = 0;
                }
                if (sequence_time % 3 == 0) {
                    WaterSpray(*this, -30, 120, 8);
                }
            } else {
                if (channels.alpha < 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
                channels.green -= 20;
                channels.red -= 20;
                if (width < parameters[1] * 0.01f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 2:
            speed.y -= 0.3f;
            Grow(*this, 0.005f);
            if (!FadeToBlue(*this, 8)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!action_data[1]) {
                if ((fighter->action == 502 || fighter->action == 503) && fighter->sequence <= 3) {
                    action_values[2] += 0.5f;
                    growth -= action_values[2] + 18;
                    position.y = growth + fighter->position.y;
                    if (position.y <= GroundHeight()) {
                        position.y = GroundHeight();
                    }
                    position.x = fighter->position.x;
                    if (sequence_time % 5 == 0) {
                        WaterSpray(*this, -20, 140, 5);
                    }
                } else {
                    action_data[1] = 1;
                }
                GrowJet(*this, story);
            } else {
                speed.y -= 0.2f;
                width *= 0.97f;
                if (width < (story ? 0.01f : parameters[1] * 0.01f) || !FadeToBlue(*this, 5)) {
                    Retire(*this);
                    return;
                }
                scale.y = width;
            }
            break;
        case 4:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = fighter->position.y;
            action_values[1] = linked_parent->position.y - position.y;
            growth -= 30;
            width = linked_parent->scale.x * 2;
            if (!action_data[1]) {
                SetExtraBox(static_cast<int>(-32 * width), static_cast<int>(-action_values[1]),
                            static_cast<int>(32 * width), 0, static_cast<short>(parameters[0]), 0, 0);
                if ((fighter->action == 502 || fighter->action == 503) && fighter->sequence <= 3) {
                    CheckGraze(0);
                    if (collision != kNoContact && ++action_data[0] >= 6) {
                        action_data[0] = 0;
                        collision = kNoContact;
                    }
                } else {
                    action_data[1] = 1;
                    collision_limit = 0;
                }
                if (sequence_time % 3 == 0) {
                    WaterSpray(*this, -30, 120, 8);
                }
            } else {
                if (channels.alpha < 20) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 20;
                channels.green -= 20;
                channels.red -= 20;
                if (width < parameters[1] * 0.01f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 5:
            if (!action_data[0]) {
                GrowJet(*this, story);
                position.x = fighter->position.x;
                position.y = fighter->position.y;
                if (fighter->action != 502 && fighter->action != 503) {
                    action_data[0] = 1;
                } else if (fighter->sequence >= 4) {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.98f;
                if (++action_data[0] >= 15) {
                    if (channels.alpha < 20) {
                        Retire(*this);
                        return;
                    }
                    channels.alpha -= 20;
                    channels.green -= 20;
                    channels.red -= 20;
                    if (width < parameters[1] * 0.01f) {
                        Retire(*this);
                        return;
                    }
                }
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence == 1) {
            SetRect(0, growth, 512, -action_values[1]);
        }
        if (sequence == 4) {
            SetRect(0, growth, 512, -action_values[1]);
        }
        return;
    }

    case 811:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 4, 5)) {
                Retire(*this);
                return;
            }
            if (ReplaceTrap(*this)) {
                Retire(*this);
                return;
            }
            if (position.y < GroundHeight()) {
                position.y = GroundHeight();
            }
            if (position.y > GroundHeight()) {
                SetSequence(1);
                return;
            }
            if (sequence_time >= 45 && !opponent->IsDown() && !opponent->IsWakingUp()) {
                float distance = fabs(opponent->position.x - position.x);
                if (distance <= 100 || (fighter->skill_levels[4] >= 2 && distance <= 125) ||
                    (fighter->skill_levels[4] >= 4 && distance <= 150)) {
                    fighter->PlayCharacterSound(22);
                    SpringTrap(*this, true);
                    Retire(*this);
                    return;
                }
                fighter->PlayCharacterSound(21);
                SetSequence(1);
                vx = parameters[0];
                speed.y = parameters[1];
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 4, 5)) {
                Retire(*this);
                return;
            }
            if (ReplaceTrap(*this)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.5f;
            if (IsLanding()) {
                if (GroundHeight() - position.y <= 30) {
                    position.y = GroundHeight();
                    vx = 0;
                    speed.y = 0;
                    SetSequence(0);
                    return;
                }
                SpringTrap(*this, false);
                Retire(*this);
                return;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            speed.y -= 0.3f;
            vx *= 0.98f;
            Grow(*this, 0.005f);
            if (!FadeToBlue(*this, 3)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
        case 5:
        case 6:
            CheckGraze(0);
            CheckCancel(0);
            if (sequence_time >= 5) {
                collision_limit = 0;
            }
            if (!SpreadSplash(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            Grow(*this, growth);
            growth *= 0.9f;
            if (channels.alpha <= 5) {
                Retire(*this);
                return;
            }
            channels.alpha -= 5;
            channels.red -= 5;
            channels.green -= 5;
            break;
        case 7:
        case 8:
        case 9:
            CheckGraze(0);
            CheckCancel(0);
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2) || EnteredSequence(*this, 8)) {
            Retire(*this);
            return;
        }
        if (sequence == 9 && EnteredFrame(*this, 30)) {
            collision_limit = 1;
            collision = kNoContact;
        }
        if (EnteredSequence(*this, 9)) {
            Retire(*this);
            return;
        }
        if (EnteredSequence(*this, 10)) {
            Retire(*this);
        }
        return;

    case 812:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            if (SpawnOnHit(0, 0, 2)) {
                Retire(*this);
                return;
            }
            if (collision_limit <= 0) {
                SplitRain(*this, false);
                Retire(*this);
                return;
            }
            if (!action_data[0]) {
                action_values[1] += 0.15f;
                if (action_values[1] > 1) {
                    action_values[1] = 1;
                    action_data[0] = 1;
                }
                scale.y = scale.x = growth * action_values[1];
            } else if (sequence_time > 180) {
                SplitRain(*this, false);
                Retire(*this);
                return;
            }
            speed.y -= 1.25f;
            if ((sequence == 4 || sequence == 6 || sequence == 8) && speed.y < -5) {
                speed.y = -5;
            }
            if (position.y <= GroundHeight()) {
                SplitRain(*this, true);
                fighter->PlayCharacterSound(9);
                Retire(*this);
                return;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            speed.y -= 0.3f;
            if (!Fade(*this, 7)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.02f);
            break;
        case 2:
            if (!Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.15f);
            break;
        case 3:
            if (!SpreadSplash(*this, true, true)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 815:
        switch (sequence) {
        case 0:
        case 1:
        case 3:
        case 4:
        case 6:
        case 7:
        case 9:
        case 10:
            if (fighter->action < 520 || fighter->action > 524 || fighter->sequence > 3) {
                if (sequence == 0 || sequence == 3 || sequence == 6 || sequence == 9) {
                    SetSequence(sequence + 2);
                } else {
                    SetSequence(sequence + 1);
                }
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y - fighter->attack_frame->effect_y;
            growth += 6;
            width = Sin(growth) * 0.05f + 1;
            scale.y = Sin(growth + 90) * 0.05f + 1;
            break;
        case 12:
            Grow(*this, growth);
            growth *= 0.9f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (EnteredSequence(*this, 3) || EnteredSequence(*this, 6) || EnteredSequence(*this, 9) ||
            EnteredSequence(*this, 12)) {
            Retire(*this);
        }
        return;

    case 816:
        switch (sequence) {
        case 0:
            if (!FollowDive(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            if (!FollowDive(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 817:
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
            SetHue(sequence_time * 6);
            if (!action_data[0]) {
                parameters[1] *= 0.92f;
                if (sequence_time <= 10) {
                    width += 0.2f;
                    if (width > 1.5f) {
                        width = 1.5f;
                    }
                    scale.y = width;
                }
                if (sequence_time >= 10) {
                    scale.y = width *= 0.9f;
                }
                if (sequence_time >= 20) {
                    ReleaseLight(*this);
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 2 && !FadeLight(*this)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 1:
            SetHue(sequence_time * 15);
            scale.y = width *= 0.98f;
            if (channels.alpha <= 4) {
                Retire(*this);
                return;
            }
            channels.alpha -= 4;
            break;
        case 3:
            scale.y = width += parameters[1];
            parameters[1] *= 0.98f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            if (channels.green >= 20) {
                channels.green -= 20;
                channels.red -= 20;
            }
            break;
        case 4:
            TurnTowardOpponent(0, 0.5f, 100);
            if (SpawnOnHit(0, 1, 4)) {
                Retire(*this);
                return;
            }
            SetHue(sequence_time * 12);
            if (sequence_time % 2 == 0) {
                TrailLight(*this);
            }
            if (collision_limit <= 0) {
                if (!FadeLight(*this)) {
                    Retire(*this);
                    return;
                }
            } else {
                parameters[1] += 0.75f;
                if (parameters[1] >= 30) {
                    parameters[1] = 30;
                }
                width += 0.05f;
                if (width > 1.5f) {
                    width = 1.5f;
                    collision_limit = 1;
                    action_data[0] = 1;
                }
                scale.y = width;
            }
            rotation.z = parameters[0];
            StartMotion(*this);
            Move(*this);
            if (position.x > 1880 || position.x < -600 || position.y > 1000 || position.y < -380) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            SetHue(static_cast<int>(parameters[3]) + sequence_time * 12);
            scale.y *= 0.97f;
            if (!Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            Retire(*this);
        }
        return;

    case 820:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
        case 5:
        case 6:
            if (sequence_time >= 3) {
                collision_limit = 0;
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            Grow(*this, growth);
            growth *= 0.95f;
            if (growth <= 0.02f) {
                action_values[1] = 0.02f;
            }
            break;
        case 1:
            if (!DriftSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
        case 3:
            if (!BounceSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!SpinSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence > 0 && sequence < 7 && !frame_time) {
            Retire(*this);
        }
        return;

    case 821:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (!action_data[0]) {
                OrbitSpark(*this, 5);
                rotation.z += action_values[1];
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                if (fighter->action < 545 || fighter->action > 549) {
                    action_data[0] = 2;
                    collision_limit = 0;
                    return;
                }
                position.x = fighter->position.x + Cos(-parameters[0]) * parameters[1] * direction;
                position.y = fighter->position.y - fighter->attack_frame->effect_y +
                             Sin(-parameters[0]) * (parameters[1] * 0.2f) + growth;
                layer = 1 - 2 * (Sin(-parameters[0]) >= 0);
                parameters[0] += 10;
                if (fighter->sequence == 3 && fighter->frame == 1) {
                    action_data[0] = 1;
                    collision_limit = 1;
                    parameters[0] = fighter->attack_frame->unknown_a0[2] + (15.0f - RandomRange(30));
                    parameters[1] = RandomRange(5) + 20.0f;
                    StartMotion(*this);
                    channels.alpha = 255;
                }
                if (channels.alpha <= 225) {
                    channels.alpha += 30;
                } else {
                    channels.alpha = 255;
                }
            }
            if (action_data[0] == 1) {
                OrbitSpark(*this, 10);
                rotation.z += action_values[1] * 3;
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                parameters[1] += 0.25f;
                StartMotion(*this);
                CheckGraze(1);
                if (collision != AttackObject::kNoContact || position.y <= GroundHeight()) {
                    ScatterSparks(*this, 4, 6, false);
                    Retire(*this);
                    return;
                }
                if (position.x > 1580 || position.x < -300 || position.y > 1200 || position.y < -200) {
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 2 && !FallingFlake(*this, 0.5f, action_values[1])) {
                Retire(*this);
                return;
            }
            break;
        case 2:
        case 3:
            vx *= 0.98f;
            if (!FallingFlake(*this, 0.5f, growth)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 5:
            if (!action_data[0]) {
                OrbitSpark(*this, 5);
                rotation.z += action_values[1];
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                if (fighter->action < 545 || fighter->action > 549) {
                    action_data[0] = 2;
                    collision_limit = 0;
                    return;
                }
                position.x = fighter->position.x + Cos(-parameters[0]) * parameters[1] * direction;
                position.y = fighter->action_values[0] + Sin(-parameters[0]) * (parameters[1] * 0.2f) + growth;
                layer = 1 - 2 * (Sin(-parameters[0]) >= 0);
                parameters[0] += 10;
                if (fighter->sequence == 2 && fighter->frame == 1) {
                    action_data[0] = 1;
                    collision_limit = 1;
                    parameters[0] = fighter->attack_frame->unknown_a0[2] + (15.0f - RandomRange(30));
                    parameters[1] = RandomRange(5) + 20.0f;
                    StartMotion(*this);
                    channels.alpha = 255;
                }
                if (channels.alpha <= 225) {
                    channels.alpha += 30;
                } else {
                    channels.alpha = 255;
                }
            }
            if (action_data[0] == 1) {
                OrbitSpark(*this, 10);
                rotation.z += action_values[1] * 3;
                if (SpawnOnHit(0, 0, 4)) {
                    Retire(*this);
                    return;
                }
                parameters[1] += 0.25f;
                StartMotion(*this);
                CheckGraze(1);
                if (collision != AttackObject::kNoContact || position.y <= GroundHeight()) {
                    fighter->PlayCharacterSound(43);
                    ScatterSparks(*this, 4, 6, true);
                    Retire(*this);
                    return;
                }
                if (position.x > 1580 || position.x < -300 || position.y > 1200 || position.y < -200) {
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 2 && !FallingFlake(*this, 0.5f, action_values[1])) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            rotation.z += growth;
            speed.y -= 0.2f;
            vx *= 0.99f;
            scale.y = width *= 0.98f;
            if (!Fade(*this, 6)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
        case 8:
            vx *= 0.98f;
            speed.y -= 0.75f;
            rotation.z += growth;
            if (collision != kNoContact || (speed.y < 0 && position.y <= GroundHeight())) {
                fighter->PlayCharacterSound(43);
                ScatterSparks(*this, 3, 2, false);
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 822:
        switch (sequence) {
        case 0:
        case 1:
            if (!action_data[0]) {
                WaveSpray(*this, false);
                if (fighter->action < 550 || fighter->action > 554) {
                    action_data[0] = 1;
                    SetMask(995);
                    mask->scale.y = mask->scale.x = 10;
                    mask->position.x = position.x;
                    mask->position.y = position.y;
                    mask->direction = direction;
                } else if (fighter->sequence <= 1) {
                    vx = fighter->speed.x;
                    direction = fighter->direction;
                    position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else {
                    action_data[0] = 1;
                    SetMask(995);
                    mask->scale.y = mask->scale.x = 10;
                    mask->position.x = position.x;
                    mask->position.y = position.y;
                    mask->direction = direction;
                }
            } else {
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
                speed.y -= 0.4f;
                vx -= 0.35f;
                if (vx < 0) {
                    vx = 0;
                }
                Move(*this);
            }
            break;
        case 2:
        case 3:
            if (!action_data[0]) {
                WaveSpray(*this, true);
                if (fighter->action < 550 || fighter->action > 554) {
                    action_data[0] = 1;
                    SetMask(995);
                    mask->scale.y = mask->scale.x = 10;
                    mask->position.x = position.x;
                    mask->position.y = position.y;
                    mask->direction = direction;
                } else if (fighter->sequence <= 1) {
                    vx = fighter->speed.x;
                    direction = fighter->direction;
                    position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else {
                    action_data[0] = 1;
                    SetMask(995);
                    mask->scale.y = mask->scale.x = 10;
                    mask->position.x = position.x;
                    mask->position.y = position.y;
                    mask->direction = direction;
                }
            } else {
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
                speed.y -= 0.4f;
                vx -= 0.35f;
                if (vx < 0) {
                    vx = 0;
                }
                Move(*this);
            }
            break;
        case 6:
        case 7:
            rotation.z += growth;
            speed.y -= 0.5f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (channels.alpha >= 8) {
                channels.alpha -= 8;
                Move(*this);
            } else {
                Retire(*this);
                return;
            }
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 825:
        switch (sequence) {
        case 0:
        case 8:
        case 9:
            if (collision == kClashCanceled || SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            TurnTowardOpponent(0, 180, 100);
            parameters[1] = Cos(sequence_time * 6.0f) * 2 + 2;
            StartMotion(*this);
            if (!action_data[0]) {
                action_values[2] += 0.05f;
                if (action_values[2] >= 1) {
                    action_values[2] = 1;
                    action_data[0] = 1;
                    collision_limit = 4;
                }
            } else {
                CurseOnContact(*this);
                if (collision_limit <= 0 ||
                    sequence_time >=
                        static_cast<float>(fighter->skill_levels[3] * 60.0f + 120 + parameters[3] * 60) ||
                    (fighter->action >= 560 && fighter->action <= 564 && !fighter->sequence &&
                     !fighter->frame)) {
                    CurseParticles(*this, true);
                    Retire(*this);
                    return;
                }
                if (sequence_time % 30 == 0) {
                    CurseParticles(*this, false);
                }
            }
            width = (Sin(static_cast<float>(sequence_time * 8)) * 0.1f + 0.9f) * action_values[2];
            scale.y = (Sin(static_cast<float>(sequence_time * 8 + 90)) * 0.1f + 0.9f) * action_values[2];
            CheckGraze(1);
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 1:
        case 2:
        case 3: {
            float& angle = rotation.z;
            angle += growth;
        }
            Grow(*this, 0.01f);
            parameters[1] *= 0.95f;
            StartMotion(*this);
            growth += 0.005f;
            speed.y += growth;
            if (!Fade(*this, 4)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            speed.y -= 0.1f;
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 6)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 7)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 8)) {
            Retire(*this);
        }
        return;

    case 826:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (sequence_time % 80 == 0) {
                float args[3] = {static_cast<float>(action_data[1]), parameters[1], 2};
                Spawn(826, position.x, position.y, direction, 1, args, 3);
            }
            if ((fighter->action >= 565 && fighter->action <= 569 && !fighter->sequence &&
                 fighter->frame <= 1) ||
                sequence_time >= fighter->skill_levels[7] * 90 + 240) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            Grow(*this, 0.01f);
            ObjectMotion::Accumulate(rotation.z, growth);
            growth *= 0.98f;
            parameters[1] *= 0.97f;
            StartMotion(*this);
            speed.y *= 0.2f;
            if (!Fade(*this, 12)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            CurseField(*this);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 3)) {
            Retire(*this);
        }
        return;

    case 827:
        switch (sequence) {
        case 4:
            speed.y -= 0.025f;
            position.y += speed.y;
            break;
        case 5:
            if (!action_data[0]) {
                rotation.z += 2;
                width += 0.05f;
                if (width > 1) {
                    width = 1;
                }
                scale.y = width;
                if (fighter->bonus_condition) {
                    ++parameters[0];
                    parameters[1] = Sin(sequence_time * 2.0f) * 35 + 100;
                    if (fighter->bonus_orbs_fast) {
                        parameters[0] += 4;
                    }
                    position.x = opponent->position.x + Cos(-parameters[0]) * parameters[1] * direction;
                    position.y = opponent->position.y + 100 + Sin(-parameters[0]) * parameters[1] * 0.25f;
                    if (Sin(-parameters[0]) > 0) {
                        layer = -1;
                    } else {
                        layer = 1;
                    }
                } else {
                    action_data[0] = 1;
                    fighter->bonus_orbs_active = false;
                }
            } else if (!Fade(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 5)) {
            Retire(*this);
        }
        return;

    case 848:
        switch (sequence) {
        case 0:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 322 && fighter->action != 418 && fighter->action != 696) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            if (parameters[1] == 0 && fighter->action == 307 && fighter->frame > 4) {
                FollowOffset(*this, 67, 110);
            }
            if (parameters[1] == 1 && fighter->action == 308 && fighter->frame > 4) {
                FollowOffset(*this, 30, 30);
            }
            if (parameters[1] == 2 && fighter->action == 408 && fighter->sequence > 0) {
                FollowOffset(*this, 106, 103);
            }
            break;
        case 2:
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            MoveShallow(*this);
            rotation.z += action_values[1];
            Grow(*this, 0.02f);
            if (sequence_time >= 0) {
                if (channels.alpha <= 5) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 5;
            }
            MoveShallow(*this);
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 2)) {
            Retire(*this);
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            float args[3] = {static_cast<float>(RandomRange(360)),
                             static_cast<float>(RandomRange(10) * 0.1f) + 1, 2};
            Spawn(848, position.x, position.y, direction, 1, args, 3);
        }
        return;

    case 849:
        if (sequence == 0) {
            FollowOffset(*this, 109, 84);
            if (fighter->action != 500 || fighter->sequence != 1) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 1) {
            FollowOffset(*this, 61, 232);
            if ((fighter->action != 520 && fighter->action != 521) || fighter->sequence != 1) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 2) {
            FollowOffset(*this, 61, 232);
            if (fighter->action != 606 || fighter->sequence != 1) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            skill_index = 5;
            if (collision == kGrazed) {
                ++collision_limit;
                collision = kNoContact;
            }
            if (collision != kNoContact && ++action_data[0] > 5) {
                collision = kNoContact;
                action_data[0] = 0;
            }
            FollowSource(38, 54);
            if (!(fighter->action == 525 && fighter->sequence == 1) &&
                !(fighter->action == 526 && fighter->sequence == 1)) {
                Retire(*this);
                return;
            }
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 850:
        switch (sequence) {
        case 0:
            if (fighter->action == 600) {
                CheckGraze(0);
                if (collision != AttackObject::kNoContact && ++action_data[0] >= 6) {
                    action_data[0] = 0;
                    collision = AttackObject::kNoContact;
                    collision_limit = 1;
                }
                if (fighter->sequence <= 3) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else {
                    collision = AttackObject::kNoContact;
                    collision_limit = 1;
                    SetSequence(2);
                    return;
                }
            } else {
                SetSequence(2);
                collision_limit = 0;
                return;
            }
            break;
        case 1:
            if (fighter->action == 600) {
                if (sequence_time % 10 == 0) {
                    FountainPulse(*this);
                }
                CheckGraze(0);
                if (collision != AttackObject::kNoContact && ++action_data[0] >= 6) {
                    action_data[0] = 0;
                    collision = AttackObject::kNoContact;
                    collision_limit = 1;
                }
                if (fighter->sequence <= 3) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else {
                    collision = AttackObject::kNoContact;
                    collision_limit = 1;
                    SetSequence(2);
                    return;
                }
            } else {
                SetSequence(2);
                collision_limit = 0;
                return;
            }
            break;
        case 3:
            Grow(*this, growth);
            growth *= 0.9f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            width += parameters[1];
            parameters[1] *= 0.95f;
            scale.y = width;
            if (!Fade(*this, 30)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 3)) {
            Retire(*this);
        }
        return;

    case 851:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                Grow(*this, 0.025f);
                speed.y -= 0.2f;
                if (RandomRange(100) <= 1) {
                    float args[3] = {static_cast<float>(RandomRange(360)), static_cast<float>(RandomRange(3)),
                                     1};
                    Spawn(851, position.x, position.y, direction, 1, args, 3);
                }
                if (position.y < GroundHeight() || collision != kNoContact) {
                    SprayWave(*this);
                    action_data[0] = 1;
                    scale.y = width *= 1.2f;
                }
            } else {
                vx = 0;
                speed.y = 0;
                Grow(*this, 0.1f);
                if (!FadeToBlue(*this, 20)) {
                    Retire(*this);
                    return;
                }
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1200 || position.y < -200) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            speed.y -= 0.2f;
            vx *= 0.98f;
            Grow(*this, 0.01f);
            if (!FadeToBlue(*this, 8)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 852:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                position.x = fighter->position.x - direction * fighter->action_values[0];
                position.y = fighter->action_values[1];
                CheckGraze(0);
                if (collision != kNoContact && ++action_data[4] > 10) {
                    action_data[4] = 0;
                    collision_limit = 1;
                    collision = kNoContact;
                }
                if (fighter->action == 602 || fighter->action == 652) {
                    if (fighter->attack_frame->unknown_a0[2] == 1) {
                        collision_limit = 1;
                        collision = kNoContact;
                        action_data[4] = 0;
                        NextSequence();
                        return;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                collision_limit = 0;
                if (!FadeCrush(*this)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            if (!action_data[0]) {
                position.x = fighter->position.x - direction * fighter->action_values[0];
                position.y = 0;
                speed.y = 0;
                if (fighter->action_values[0] >= 30) {
                    CrushSpray(*this);
                }
                if (fighter->action == 602 || fighter->action == 652) {
                    if (fighter->sequence > 4) {
                        action_data[0] = 1;
                        return;
                    }
                    if (collision != kNoContact && ++action_data[1] >= 4) {
                        action_data[1] = 0;
                        collision = kNoContact;
                        collision_limit = 1;
                    }
                    if (fighter->action_values[0] <= 30) {
                        collision_limit = 0;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else if (!FadeCrush(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            Grow(*this, growth);
            growth *= 0.95f;
            if (sequence_time >= 5) {
                collision_limit = 0;
            }
            if (!Fade(*this, 6)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            Grow(*this, growth);
            growth *= 0.9f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!DriftSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 6:
            if (!BounceSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                return Retire(*this);
            }
            Grow(*this, 0.015f);
            ObjectMotion::Accumulate(rotation.z, growth);
            growth *= 0.92f;
            StartMotion(*this);
            parameters[1] *= 0.94f;
            facing = direction;
            // Both sprays finish the tick with the same quarter-speed vertical motion.
            goto move_spray;
        }
        if (Advance()) {
            Retire(*this);
        }
        return;

    case 853:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (!FallingRain(*this, growth, false)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
        case 5:
            speed.y -= 0.3f;
            if (!Fade(*this, 7)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.02f);
            break;
        case 2:
            if (!Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.15f);
            break;
        case 4:
            if (!FallingRain(*this, growth, true)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
        case 6:
            if (!SpreadSplash(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 854:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            rotation.z += 33;
            if (sequence_time % 2 == 0) {
                float args[3] = {rotation.z, 0, 1};
                Spawn(854, position.x, position.y, direction, 1, args, 3);
            }
            if (position.x > 1480 || position.x < -400 || position.y > 1100 || position.y < -300) {
                Retire(*this);
                return;
            }
            CheckGraze(10);
            CheckCancel(2);
            if (fighter->IsHit()) {
                DropStone(*this);
                return;
            }
            if (collision != kNoContact) {
                if (fighter->IsHit() || collision == kClashLost || collision == kClashWon ||
                    collision == kGrazed || collision_limit <= 0) {
                    DropStone(*this);
                    return;
                }
                if (++action_data[2] >= 4) {
                    collision = kNoContact;
                    action_data[2] = 0;
                }
            }
            if (parameters[3] > 0) {
                BounceStone(*this, 854);
                if (position.y + 63 >= g_Camera.top && speed.y > 0) {
                    fighter->PlayCharacterSound(2);
                    speed.y *= -1;
                    --parameters[3];
                }
            }
            Move(*this);
            break;
        case 1:
            rotation.z += 10;
            Grow(*this, 0.04f);
            if (!Fade(*this, 12)) {
                Retire(*this);
                return;
            }
            channels.green -= 12;
            channels.blue -= 12;
            break;
        case 2:
            width += 0.05f;
            scale.y += 0.05f;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            channels.green -= 10;
            channels.blue -= 10;
            break;
        case 3:
            speed.y -= 0.5f;
            rotation.z += 5;
            rotation.y += 5;
            rotation.x += 5;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 855:
        switch (sequence) {
        case 0:
            if (linked_parent) {
                CheckGraze(0);
                CheckCancel(0);
                if (RandomRange(100) <= 4) {
                    float args[3] = {60.0f - RandomRange(60), RandomRange(50) * 0.1f + 10, 2};
                    Spawn(855, position.x - direction * static_cast<float>(RandomRange(100)), position.y,
                          direction, 1, args, 3);
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.98f;
                if (channels.alpha >= 6) {
                    channels.alpha -= 6;
                } else {
                    return Retire(*this);
                }
                channels.red -= 6;
                channels.green -= 6;
            }
            break;
        case 1:
            if (linked_parent) {
                CheckGraze(0);
                CheckCancel(0);
                if (RandomRange(100) <= 4) {
                    float args[3] = {60.0f - RandomRange(60), RandomRange(50) * 0.1f + 10, 2};
                    Spawn(855, position.x - direction * static_cast<float>(RandomRange(200)), position.y,
                          direction, 1, args, 3);
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.98f;
                if (channels.alpha >= 6) {
                    channels.alpha -= 6;
                } else {
                    return Retire(*this);
                }
                channels.red -= 6;
                channels.green -= 6;
            }
            break;
        case 2:
            speed.y -= 0.5f;
            vx *= 0.99f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                return Retire(*this);
            }
            channels.red -= 10;
            channels.green -= 10;
            break;
        case 3:
        case 4:
            mask->position.x = position.x;
            if (!linked_parent && !Fade(*this, 20)) {
                return Retire(*this);
            }
            break;
        case 5:
            CheckGraze(0);
            CheckCancel(0);
            if (collision != kNoContact && ++action_data[0] >= 6) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            if (sequence_time >= 150) {
                return Retire(*this);
            }
            if (sequence_time <= 120 && RandomRange(100) <= 8) {
                float args[3] = {0, 0, 3.0f + (RandomRange(100) >= 50)};
                SpawnChild(855, position.x, position.y + RandomRange(75), direction, -1, args, 3);
            }
            if (sequence_time % 20 == 0) {
                float args[3] = {0, 0, 1};
                if (!sequence_time) {
                    args[2] = 0;
                }
                SpawnChild(855, position.x, position.y, direction, 1, args, 3);
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 856:
        switch (sequence) {
        case 0:
        case 1:
            speed.y = 38;
            vx = 8.8f;
            if ((fighter->action != 606 && fighter->action != 656) ||
                ((fighter->action == 606 || fighter->action == 656) && fighter->sequence == 2)) {
                SplitColumn(*this);
                Retire(*this);
                return;
            }
            if (position.y > 1280) {
                Retire(*this);
                return;
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            speed.y -= 0.5f;
            vx *= 0.99f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
            parameters[1] *= 0.97f;
            StartMotion(*this);
            Grow(*this, 0.01f);
            if (!Fade(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        case 9:
            if ((fighter->action != 606 && fighter->action != 656) ||
                ((fighter->action == 606 || fighter->action == 656) && fighter->sequence == 2)) {
                ShakeCamera(15);
                fighter->PlayCharacterSound(106);
                Retire(*this);
                return;
            }
            ColumnPulse(*this);
            break;
        case 10:
            if (sequence_time >= 2) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 857:
        switch (sequence) {
        case 0:
            SetHue(sequence_time * 6);
            ++action_data[1];
            if (!action_data[0]) {
                width += 0.2f;
                if (width > 1.5f) {
                    width = 1.5f;
                    collision_limit = 1;
                    action_data[0] = 1;
                }
                scale.y = width;
            }
            if (action_data[0] == 1 && (collision != kNoContact || action_data[1] >= 80)) {
                action_data[0] = 2;
                collision_limit = 0;
            }
            if (action_data[0] == 2) {
                parameters[1] *= 0.95f;
                scale.y = width *= 0.9f;
                StartMotion(*this);
                if (width < 0.5f && !Fade(*this, 15)) {
                    return Retire(*this);
                }
            }
            break;
        case 1:
        case 2:
            scale.y = width *= 0.95f;
            if (channels.alpha > 20) {
                channels.alpha -= 20;
            } else {
                return Retire(*this);
            }
            break;
        case 3:
            if (fighter->action == 657 && fighter->sequence == 1) {
                position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                position.y = fighter->position.y - fighter->attack_frame->effect_y;
            }
            Grow(*this, 0.05f);
            if (channels.alpha > 6) {
                channels.alpha -= 6;
            } else {
                return Retire(*this);
            }
            SetHue(sequence_time * 6);
            break;
        }
        Move(*this);
        return AdvanceLifetime(*this);

    case 858:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                Brighten(*this);
                width += action_values[3] + 0.04f;
                action_values[3] *= 0.92f;
                scale.y = width;
                SetExtraBox(static_cast<int>(-100 * width), 20, static_cast<int>(100 * width), -20,
                            static_cast<short>(parameters[0]), 0, 0);
                CheckGraze(0);
                if (collision == kHitContact && fighter->action == 608 && fighter->sequence == 1) {
                    action_data[0] = 1;
                    fighter->action_data[0] = 1;
                }
                if (fighter->action != 608) {
                    action_data[0] = 1;
                    collision_limit = 0;
                } else if (fighter->sequence != 1) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                collision_limit = 0;
                if (!Fade(*this, 5)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            if (!Fade(*this, 6)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.005f);
            StartMotion(*this);
            parameters[1] *= 0.98f;
            speed.y *= 0.15f;
            break;
        case 2:
        case 3:
            if (fighter->action != 608) {
                Retire(*this);
                return;
            }
            if (fighter->sequence == 4) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!action_data[0]) {
                if (linked_parent) {
                    position.x = linked_parent->position.x;
                    position.y = linked_parent->position.y;
                    width = linked_parent->scale.x;
                    scale.y = linked_parent->scale.y;
                } else {
                    action_data[0] = 1;
                }
            } else if (!Fade(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            scale.y = width += parameters[1];
            parameters[1] *= 0.97f;
            if (!action_data[0]) {
                if (fighter->action != 608) {
                    action_data[0] = 1;
                } else if (fighter->sequence > 3) {
                    action_data[0] = 1;
                }
            } else if (!Fade(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!action_data[0]) {
                Brighten(*this);
                if (fighter->action != 608) {
                    Retire(*this);
                    return;
                }
                if (fighter->sequence > 3) {
                    Retire(*this);
                    return;
                }
                position.x = opponent->position.x;
                position.y = opponent->GroundHeight();
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 6)) {
            Retire(*this);
        }
        return;

    case 859:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                Retire(*this);
                return;
            }
            GatherFlame(*this);
            if (fighter->action != 609 && fighter->action != 659) {
                action_data[2] = 1;
            }
            rotation.z += 33;
            position.x += (parameters[0] - position.x) * 0.3f;
            position.y += (parameters[1] - position.y) * 0.3f;
            if (sequence_time >= 10) {
                rotation.z = 0;
                collision_limit = 3;
                action_data[0] = 0;
                NextSequence();
                return;
            }
            break;
        case 1:
        case 2:
            if (fighter->action != 609 && fighter->action != 659) {
                action_data[2] = 1;
            }
            if (sequence == 2) {
                CheckGraze(0);
                CheckCancel(0);
                if (collision != kNoContact && ++action_data[0] >= 3) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
                if (sequence_time >= 20) {
                    collision_limit = 0;
                    action_data[1] = 1;
                }
                if (sequence_time >= parameters[3] + 30) {
                    if (fighter->sequence >= 4 || action_data[2]) {
                        ScatterFlame(*this);
                        Retire(*this);
                        return;
                    }
                    parameters[3] = 0;
                    fighter->PlayCharacterSound(109);
                    SetSequence(0);
                    parameters[0] = opponent->position.x;
                    parameters[1] = opponent->position.y + 100;
                }
            }
            break;
        case 3:
            parameters[1] *= 0.95f;
            scale.y = width -= 0.005f;
            if (!FadeToRed(*this, 5)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 4:
            if (sequence_time % 4 == 0) {
                rotation.z = static_cast<float>(RandomRange(360));
            }
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (!linked_parent->action_data[1]) {
                width = 2;
                scale.y = 2;
            } else {
                width = 0.75f;
                scale.y = 0.75f;
            }
            break;
        case 5:
            ExpandFlame(*this, values, 0.01);
            if (!FadeToRed(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!action_data[0]) {
                ExpandFlame(*this, values, 0.025);
                if (fighter->action != 609 && fighter->action != 659) {
                    Retire(*this);
                    return;
                }
                if (fighter->sequence == 2 && fighter->frame == 1) {
                    action_data[0] = 1;
                    return;
                }
                position.x = fighter->position.x;
                position.y = fighter->position.y - fighter->attack_frame->effect_y;
            } else {
                Grow(*this, 0.1f);
                if (channels.alpha >= 35) {
                    channels.alpha -= 35;
                    channels.blue -= 35;
                    channels.green -= 35;
                } else {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 7:
            scale.y = width *= 0.9f;
            if (!FadeToRed(*this, 35)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 2)) {
            collision_limit = 3;
            collision = kNoContact;
            float args[3] = {0, 0, 5};
            Spawn(859, position.x, position.y, direction, -1, args, 3);
            action_data[0] = 0;
            action_data[1] = 0;
        }
        return;

    case 860:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence == 0) {
            ObjectMotion::Accumulate(rotation.z, growth);
            growth += 0.1f;
            parameters[1] += 1;
            StartMotion(*this);
            if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
                Retire(*this);
                return;
            }
            if (sequence_time % 10 == 0) {
                float args[4] = {0, 0, 1, 0};
                SpawnChild(860, position.x, position.y, direction, 1, args, 4);
            }
            if (collision == kGrazed) {
                collision = kNoContact;
                ++collision_limit;
            }
            if (collision != kNoContact) {
                if (collision_limit <= 0) {
                    Retire(*this);
                    fighter->PlayCharacterSound(21);
                    for (int i = 0; i < 12; ++i) {
                        float args[4] = {0, 0, 2, 0};
                        Spawn(860, position.x, position.y, direction, 1, args, 4);
                    }
                    return;
                }
            }
            if (collision != kNoContact) {
                collision = kNoContact;
            }
            Move(*this);
        }
        if (sequence == 1) {
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                hit_stop = linked_parent->hit_stop;
                if (channels.alpha < 20) {
                    Retire(*this);
                    return;
                }
                width += 0.1f;
                scale.y += 0.1f;
                channels.alpha -= 20;
            } else {
                if (channels.alpha <= 30) {
                    Retire(*this);
                    return;
                }
                width += 0.25f;
                scale.y += 0.25f;
                channels.alpha -= 30;
            }
        }
        if (sequence == 2) {
            parameters[1] -= 0.5f;
            if (parameters[1] < 0) {
                parameters[1] = 0;
            }
            StartMotion(*this);
            rotation.z += growth;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            width += 0.005f;
            scale.y += 0.005f;
            channels.alpha -= 10;
            Move(*this);
        }
        if (sequence == 3) {
            if (channels.alpha <= 8) {
                Retire(*this);
                return;
            }
            scale.y = width += Cos(static_cast<float>(sequence_time * 3)) * 0.25f;
            channels.alpha -= 8;
        }
        if (sequence == 4) {
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            hit_stop = linked_parent->hit_stop;
            rotation.z -= growth;
            growth += 0.1f;
            if (channels.alpha > 128) {
                channels.alpha -= 20;
            } else {
                channels.alpha = 128;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.y = width = Cos(static_cast<float>(sequence_time * 20)) * 0.1f + 1.2f;
        }
        AdvanceLifetime(*this);
        return;

    case 862:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            Grow(*this, 0.025f);
            if (!action_data[0]) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (++action_data[0] >= 60 && !Fade(*this, 6)) {
                Retire(*this);
                return;
            }
            speed.y -= 0.01f;
            vx = Sin(parameters[1]) * 4;
            parameters[1] += 3;
            break;
        case 1:
            if (!action_data[0]) {
                growth += 0.025f;
                if (growth >= parameters[0]) {
                    growth = parameters[0];
                }
                width = (Sin(sequence_time * 4.0f) * 0.1f + 1) * growth;
                scale.y = (Sin(sequence_time * 4.0f + 90) * 0.1f + 1) * growth;
                if (sequence_time >= 90) {
                    action_data[0] = 1;
                }
                speed.y -= 0.01f;
                vx = Sin(parameters[1]) * 3;
                parameters[1] += 2;
            } else {
                vx = 0;
                speed.y = 0;
                width += 0.2f;
                scale.y += 0.2f;
                if (!Fade(*this, 20)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 863:
        if (collision == kClashCanceled) {
            Retire(*this);
            return;
        }
        if (sequence <= 1) {
            rotation.z += 8;
            if (position.x > 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
            if (sequence_time % 5 == 0) {
                float args[4] = {0, 0, 6, 0};
                SpawnChild(863, position.x, position.y, direction, -1, args, 4);
            }
            if (!sequence) {
                speed.y -= 0.5f;
            }
            if (position.y <= GroundHeight()) {
                WaveImpact(*this);
                return;
            }
            Move(*this);
        }
        if (sequence == 2) {
            if (sequence_time >= 0 && sequence_time % 3 == 0 && sequence_time <= 15) {
                GroundWaves(*this);
            }
            if (sequence_time >= 60) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 3) {
            if (!frame) {
                if (collision == kGrazed) {
                    collision = kNoContact;
                    ++collision_limit;
                }
                if (collision != kNoContact && ++action_data[2] > 10) {
                    action_data[2] = 0;
                    collision = kNoContact;
                }
                width = sequence_time % 2 * 0.1f + 1;
                scale.y = sequence_time % 2 * 0.1f + 1;
            }
            if (frame == 1) {
                width *= 1.05f;
                scale.y *= 1.05f;
                if (channels.alpha < 30) {
                    Retire(*this);
                    return;
                }
                if (sequence_time > 10) {
                    channels.alpha -= 30;
                }
            }
        }
        if (sequence == 4) {
            Grow(*this, growth);
            growth -= 0.15f;
            if (growth <= 0.05f) {
                growth = 0.05f;
            }
            if (channels.alpha < 5) {
                Retire(*this);
                return;
            }
            channels.alpha -= 5;
            channels.red -= 5;
            channels.green -= 5;
        }
        if (sequence == 5) {
            StartMotion(*this);
            parameters[1] -= 1.25f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            Move(*this);
            width += 0.01f;
            scale.y += 0.01f;
            if (channels.alpha < 10) {
                Retire(*this);
                return;
            }
            if (sequence_time >= parameters[3]) {
                channels.alpha -= 10;
                channels.red -= 10;
                channels.green -= 10;
            }
            Move(*this);
        }
        if (sequence == 6) {
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            width += 0.3f;
            scale.y += 0.3f;
            if (channels.alpha < 30) {
                Retire(*this);
                return;
            }
            channels.alpha -= 30;
            channels.red -= 30;
            channels.green -= 30;
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
            Retire(*this);
        }
        if (EnteredSequence(*this, 2)) {
            Retire(*this);
        }
        return;

    case 869:
        switch (sequence) {
        case 1:
        case 3:
        case 5:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            } else {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                if (fighter->action != 619) {
                    action_data[0] = 2;
                    return;
                }
                if (fighter->sequence >= 5) {
                    action_data[0] = 2;
                    return;
                }
                BeamContact(*this);
            }
            if (action_data[0] == 2 && !FadeBeam(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
        case 4:
        case 6:
            scale.y += 0.2f;
            width += 0.05f;
            if (channels.alpha > 5) {
                channels.alpha -= 5;
            } else {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if (!action_data[0]) {
                if (sequence_time % 2 == 0) {
                    BeamSpark(*this, 920, 70, 10);
                }
                if (fighter->action == 619) {
                    FollowOffset(*this, 100, 105);
                    if (fighter->action != 619 || fighter->sequence < 5) {
                        break;
                    }
                }
                action_data[0] = 1;
            } else {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 9:
            if (!action_data[0]) {
                growth += parameters[1];
                parameters[1] *= 0.95f;
                Grow(*this, parameters[3]);
                parameters[3] *= 0.8f;
                if (fighter->action == 619 && fighter->sequence == 4) {
                    parameters[3] = 0.75f;
                    parameters[1] = 7;
                    action_data[0] = 1;
                }
                if (fighter->action != 619) {
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 1) {
                growth += parameters[1];
                parameters[1] *= 0.9f;
                Grow(*this, parameters[3]);
                parameters[3] *= 0.95f;
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    Retire(*this);
                    return;
                }
            }
            if (!linked_parent) {
                action_data[0] = 2;
                return;
            }
            position.x = linked_parent->position.x + Cos(-parameters[0]) * growth * direction;
            position.y = linked_parent->position.y + Sin(-parameters[0]) * growth;
            if (action_data[0] == 2) {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 10:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            if (!action_data[0]) {
                if (fighter->action != 619) {
                    action_data[0] = 2;
                    return;
                }
                if (scale.y < 0.1f) {
                    scale.y += 0.005f;
                } else {
                    scale.y = 0.1f;
                    collision_limit = 1;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                if (fighter->action != 619) {
                    action_data[0] = 2;
                    return;
                }
                if (fighter->sequence == 4) {
                    OpenBeam(*this);
                    return;
                }
                BeamContact(*this);
            }
            if (action_data[0] == 2 && !FadeBeam(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 11:
            if (!action_data[0]) {
                if (sequence_time % 2 == 0) {
                    BeamSpark(*this, 869, 30, 2);
                }
                if (fighter->action == 619) {
                    FollowOffset(*this, 100, 105);
                    if (fighter->action == 619 && fighter->sequence == 4) {
                        SetSequence(7);
                        return;
                    }
                }
                if (fighter->action != 619) {
                    action_data[0] = 1;
                    return;
                }
            } else {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 12:
            StartMotion(*this);
            parameters[1] *= 0.95f;
            scale.y = width *= 0.98f;
            if (sequence_time >= 10 && !Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 900:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                }
                position.x = fighter->position.x - direction * fighter->action_values[0];
                position.y = fighter->action_values[1];
                if (fighter->action == 602) {
                    if (fighter->attack_frame->unknown_a0[2] == 1) {
                        NextSequence();
                        return;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else if (!FadeCrush(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            if (!action_data[0]) {
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                }
                position.x = fighter->position.x - direction * fighter->action_values[0];
                position.y = 0;
                speed.y = 0;
                if (fighter->action_values[0] >= 30) {
                    CrushSpray(*this);
                }
                if (fighter->action == 602) {
                    if (fighter->sequence > 4) {
                        action_data[0] = 1;
                        return;
                    }
                    if (collision != kNoContact && ++action_data[1] >= 4) {
                        action_data[1] = 0;
                        collision = kNoContact;
                        collision_limit = 1;
                    }
                    if (fighter->action_values[0] <= 30) {
                        collision_limit = 0;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else if (!FadeCrush(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            Grow(*this, growth);
            growth *= 0.95f;
            if (sequence_time >= 5) {
                collision_limit = 0;
            }
            if (!Fade(*this, 6)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            Grow(*this, growth);
            growth *= 0.9f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!DriftSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 6:
            if (!BounceSpray(*this, 0.35f)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                return Retire(*this);
            }
            Grow(*this, 0.015f);
            ObjectMotion::Accumulate(rotation.z, growth);
            growth *= 0.92f;
            StartMotion(*this);
            parameters[1] *= 0.94f;
            facing = direction;
move_spray:
            position.x += facing * vx;
            position.y += speed.y * 0.25f;
            break;
        case 8:
            if (!ConvergingWave(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 9:
            if (!ConvergingWave(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                fighter->ShakeCamera(3);
                if (collision != kNoContact && ++action_data[1] >= 10) {
                    action_data[1] = 0;
                    collision_limit = 1;
                    collision = kNoContact;
                }
                parameters[1] -= parameters[3];
                CloseWave(*this, false, true);
            }
            if (action_data[0] == 2 && !SinkWave(*this, -600)) {
                Retire(*this);
                return;
            }
            break;
        case 12:
        case 13:
            if (fighter->IsHit()) {
                action_data[0] = 1;
            }
            rotation.z += growth;
            speed.y -= 0.35f;
            if (collision != kNoContact) {
                action_data[0] = 1;
            }
            if (speed.y < 0 && position.y <= GroundHeight()) {
                action_data[0] = 1;
                collision_limit = 0;
                speed.y *= -0.85f;
                vx *= 0.75f;
            }
            if (action_data[0]) {
                collision_limit = 0;
                if (!Fade(*this, 7)) {
                    Retire(*this);
                    return;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 910:
        switch (sequence) {
        case 0:
            if (fighter->action != 720) {
                Retire(*this);
                return;
            }
            GrowDrill(*this);
            if (fighter->sequence > 6) {
                Retire(*this);
                return;
            }
            if (!FollowDrill(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
        case 2:
        case 3:
            GrowDrill(*this);
            if (fighter->action != 720) {
                Retire(*this);
                return;
            }
            rotation.z += 22.5f;
            CheckGraze(0);
            if (collision != kNoContact && ++action_data[0] >= 15) {
                collision = kNoContact;
                action_data[0] = 0;
            }
            if (fighter->sequence > 6) {
                Retire(*this);
                return;
            }
            if (!FollowDrill(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (EnteredSequence(*this, 1)) {
            if (g_Difficulty == 3) {
                SetSequence(3);
            }
            if (g_Difficulty == 2) {
                SetSequence(2);
            }
        }
        return;

    case 911:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || fighter->IsHit()) {
                Retire(*this);
                return;
            }
            rotation.z += 33;
            if (sequence_time % 3 == 0) {
                float args[3] = {rotation.z, 0, 1};
                Spawn(911, position.x, position.y, direction, 1, args, 3);
            }
            if (position.x > 1480 || position.x < -400 || position.y > 1100 || position.y < -300) {
                Retire(*this);
                return;
            }
            CheckGraze(20);
            CheckCancel(2);
            if (collision != kNoContact) {
                if (collision == kClashLost || collision == kClashWon || collision == kGrazed ||
                    collision_limit <= 0) {
                    DropStone(*this);
                    return;
                }
                if (++action_data[1] >= 6) {
                    collision = kNoContact;
                    action_data[1] = 0;
                }
            }
            if (parameters[3] > 0) {
                if (position.y + 63 >= 860 && speed.y > 0) {
                    fighter->PlayCharacterSound(2);
                    speed.y *= -1;
                    --parameters[3];
                    float args[3] = {0, 0, 2};
                    Spawn(911, position.x, position.y + 63, direction, -1, args, 3);
                }
                BounceStone(*this, 911, 911);
            }
            Move(*this);
            break;
        case 1:
            rotation.z += 10;
            Grow(*this, 0.02f);
            if (!Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            channels.green -= 15;
            channels.blue -= 15;
            break;
        case 2:
            width += 0.1f;
            scale.y += 0.1f;
            if (channels.alpha <= 20) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
            channels.green -= 20;
            channels.blue -= 20;
            break;
        case 3:
            speed.y -= 0.5f;
            rotation.z += 5;
            rotation.y += 5;
            rotation.x += 5;
            if (channels.alpha <= 10) {
                Retire(*this);
                return;
            }
            channels.alpha -= 10;
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 920: {
        enum { story = true };
        switch (sequence) {
        case 0:
            if (!action_data[1]) {
                if (fighter->IsHit()) {
                    action_data[1] = 1;
                }
                if (sequence_time % 5 == 0) {
                    WaterSpray(*this, -20, 140, 5, 920);
                }
                if (speed.y > 0) {
                    speed.y -= 0.75f;
                    width += 0.07f;
                    if (width > 1) {
                        width = 1;
                    }
                } else {
                    speed.y -= 0.025f;
                    width *= 0.995f;
                    if (position.y <= GroundHeight()) {
                        Retire(*this);
                        return;
                    }
                }
            } else {
                width *= 0.98f;
                if (width < 0.01f || position.y <= GroundHeight() || !FadeToBlue(*this, 5)) {
                    Retire(*this);
                    return;
                }
                scale.y = width;
                position.y += speed.y;
                break;
            }
            scale.y = width;
            position.y += speed.y;
            break;
        case 1:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            action_values[1] = linked_parent->position.y - position.y;
            growth += 30;
            width = linked_parent->scale.x * 3;
            action_data[1] = linked_parent->action_data[1];
            if (position.y < GroundHeight()) {
                Retire(*this);
                return;
            }
            if (!action_data[1]) {
                SetExtraBox(static_cast<int>(-32 * width), static_cast<int>(-action_values[1]),
                            static_cast<int>(32 * width), 0, static_cast<short>(parameters[0]), 0, 0);
                CheckGraze(0);
                if (collision != kNoContact && ++action_data[0] >= 6) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
                if (sequence_time % 3 == 0) {
                    WaterSpray(*this, -30, 120, 8, 920);
                }
            } else {
                collision_limit = 0;
                if (!Fade(*this, 20)) {
                    Retire(*this);
                    return;
                }
                channels.green -= 20;
                channels.red -= 20;
                if (width < 0.01f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 2:
            speed.y -= 0.3f;
            Grow(*this, 0.005f);
            if (!FadeToBlue(*this, 8)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!action_data[1]) {
                if ((fighter->action == 502 || fighter->action == 503) && fighter->sequence <= 3) {
                    action_values[2] += 0.5f;
                    growth -= action_values[2] + 18;
                    position.y = growth + fighter->position.y;
                    if (position.y <= GroundHeight()) {
                        position.y = GroundHeight();
                    }
                    position.x = fighter->position.x;
                    if (sequence_time % 5 == 0) {
                        WaterSpray(*this, -20, 140, 5);
                    }
                } else {
                    action_data[1] = 1;
                }
                GrowJet(*this, story);
            } else {
                speed.y -= 0.2f;
                width *= 0.97f;
                if (width < (story ? 0.01f : parameters[1] * 0.01f) || !FadeToBlue(*this, 5)) {
                    Retire(*this);
                    return;
                }
                scale.y = width;
            }
            break;
        case 4:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = fighter->position.y;
            action_values[1] = linked_parent->position.y - position.y;
            growth -= 30;
            width = linked_parent->scale.x * 2;
            if (!action_data[1]) {
                SetExtraBox(static_cast<int>(-32 * width), static_cast<int>(-action_values[1]),
                            static_cast<int>(32 * width), 0, static_cast<short>(parameters[0]), 0, 0);
                if ((fighter->action == 502 || fighter->action == 503) && fighter->sequence <= 3) {
                    CheckGraze(0);
                    if (collision != kNoContact && ++action_data[0] >= 6) {
                        action_data[0] = 0;
                        collision = kNoContact;
                    }
                } else {
                    action_data[1] = 1;
                    collision_limit = 0;
                }
                if (sequence_time % 3 == 0) {
                    WaterSpray(*this, -30, 120, 8);
                }
            } else {
                if (!Fade(*this, 20)) {
                    Retire(*this);
                    return;
                }
                channels.green -= 20;
                channels.red -= 20;
                if (width < 0.01f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 5:
            if (!action_data[0]) {
                GrowJet(*this, story);
                position.x = fighter->position.x;
                position.y = fighter->position.y;
                if (fighter->action != 502 && fighter->action != 503) {
                    action_data[0] = 1;
                } else if (fighter->sequence >= 4) {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.98f;
                if (++action_data[0] >= 15) {
                    if (!Fade(*this, 20)) {
                        Retire(*this);
                        return;
                    }
                    channels.green -= 20;
                    channels.red -= 20;
                    if (width < 0.01f) {
                        Retire(*this);
                        return;
                    }
                }
            }
            break;
        case 6:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                position.x = fighter->position.x + Cos(-parameters[0]) * parameters[1] * direction;
                position.y = fighter->position.y + 100 + Sin(-parameters[0]) * parameters[1] * 0.2f;
                // The original passes the result of the comparison to the integer sine overload.
                if (Sin(-parameters[0] > 0)) {
                    layer = -1;
                } else {
                    layer = 1;
                }
                if (channels.alpha <= 240) {
                    channels.alpha += 15;
                } else {
                    channels.alpha = 255;
                }
                parameters[0] += 1;
                parameters[1] += 0.25f;
                scale.y = width = Sin(parameters[0]) * 0.1f + growth;
                if (fighter->action == 730 && fighter->sequence >= 3) {
                    parameters[0] = RandomRange(140) + 20.0f;
                    action_data[0] = 1;
                    parameters[0] += RandomRange(30) - 15.0f;
                    parameters[1] = RandomRange(8) + 2.0f;
                    StartMotion(*this);
                }
            }
            if (action_data[0] == 1) {
                channels.alpha = 255;
                parameters[1] += 0.15f;
                StartMotion(*this);
                if (position.y <= GroundHeight() && speed.y < 0) {
                    position.y = GroundHeight();
                    fighter->PlayCharacterSound(150);
                    float args[3] = {-90, RandomRange(10) + 17.5f, 0};
                    Spawn(920, position.x, position.y, direction, 1, args, 3);
                    fighter->ShakeCamera(6);
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 2) {
                vx = 0;
                speed.y = 0;
                scale.y = width *= 0.95f;
                if (!Fade(*this, 8)) {
                    Retire(*this);
                    return;
                }
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                position.x = fighter->position.x + Cos(-parameters[0]) * parameters[1] * direction;
                position.y = fighter->position.y + 300 + Sin(-parameters[0]) * parameters[1] * 0.2f;
                // The original passes the result of the comparison to the integer sine overload.
                if (Sin(-parameters[0] > 0)) {
                    layer = -1;
                } else {
                    layer = 1;
                }
                if (channels.alpha <= 240) {
                    channels.alpha += 15;
                } else {
                    channels.alpha = 255;
                }
                parameters[0] += 1;
                parameters[1] += 0.25f;
                scale.y = width = Sin(parameters[0]) * 0.1f + growth;
                if (fighter->action == 731 && fighter->sequence >= 3) {
                    TurnTowardOpponent(0, 180, 100);
                    action_data[0] = 1;
                    parameters[0] += RandomRange(30) - 15.0f;
                    parameters[1] = RandomRange(8) + 2.0f;
                    StartMotion(*this);
                }
            }
            if (action_data[0] == 1) {
                channels.alpha = 255;
                parameters[1] += 0.15f;
                StartMotion(*this);
                if (position.y <= GroundHeight() && speed.y < 0) {
                    position.y = GroundHeight();
                    fighter->PlayCharacterSound(150);
                    float args[3] = {-90, RandomRange(10) + 17.5f, 0};
                    Spawn(920, position.x, position.y, direction, 1, args, 3);
                    fighter->ShakeCamera(6);
                    Retire(*this);
                    return;
                }
            }
            if (action_data[0] == 2) {
                vx = 0;
                speed.y = 0;
                scale.y = width *= 0.95f;
                if (!Fade(*this, 8)) {
                    Retire(*this);
                    return;
                }
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence == 1) {
            SetRect(0, growth, 64, -action_values[1]);
        }
        if (sequence == 4) {
            SetRect(0, growth, 512, -action_values[1]);
        }
        return;
    }

    case 930:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
                if ((fighter->action == 740 && fighter->sequence <= 5) ||
                    (fighter->action == 741 && !fighter->sequence) ||
                    (fighter->action == 741 && fighter->sequence >= 3)) {
                    position.x = fighter->position.x;
                    position.y = GroundHeight();
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.99f;
                if (!Fade(*this, 6)) {
                    Retire(*this);
                    return;
                }
                channels.green -= 6;
                channels.blue -= 6;
            }
            break;
        case 1:
            CheckGraze(3);
            if (fighter->IsHit()) {
                Retire(*this);
                return;
            }
            if (collision_limit <= 0) {
                ScatterLights(*this, false, false);
                Retire(*this);
                return;
            }
            if (sequence_time % 20 == 0) {
                float args[3] = {static_cast<float>(RandomRange(360)), 0, 2.0f};
                Spawn(930, position.x + 20 - RandomRange(40), position.y + 20 - RandomRange(40), direction, 1,
                      args, 3);
            }
            speed.y -= 0.2f;
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                ScatterLights(*this, false, true);
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 2:
            if (!RisingLight(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
            width += growth;
            growth -= 0.2f;
            if (growth <= 0.05f) {
                growth = 0.05f;
            }
            scale.y += action_values[1];
            action_values[1] -= 0.1f;
            if (action_values[1] <= -0.025f) {
                action_values[1] = -0.025f;
            }
            if (sequence_time >= 10 && !Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            width += growth;
            growth -= 0.2f;
            if (growth <= 0.05f) {
                growth = 0.05f;
            }
            scale.y += action_values[1];
            action_values[1] -= 0.1f;
            if (action_values[1] <= -0.025f) {
                action_values[1] = -0.025f;
            }
            if (sequence_time >= 10 && !Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            Grow(*this, 0.2f);
            if (sequence_time >= 3 && !Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            CheckGraze(0);
            if (fighter->IsHit()) {
                Retire(*this);
                return;
            }
            if (collision_limit <= 0) {
                ScatterLights(*this, true, false);
                Retire(*this);
                return;
            }
            if (sequence_time % 20 == 0) {
                float args[3] = {static_cast<float>(RandomRange(360)), 0, 7.0f};
                Spawn(930, position.x + 20 - RandomRange(40), position.y + 20 - RandomRange(40), direction, 1,
                      args, 3);
            }
            speed.y -= 0.2f;
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                ScatterLights(*this, true, true);
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 7:
            if (!RisingLight(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            return AdvanceLifetime(*this);
        }
        AdvanceLifetime(*this);
        return;

    case 940:
        switch (sequence) {
        case 0:
            if (!FinalLight(*this, 0.1f, 2, false)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
        case 2:
            scale.y = width *= 0.95f;
            if (channels.alpha <= 20) {
                Retire(*this);
                return;
            }
            channels.alpha -= 20;
            break;
        case 3:
            if (fighter->action == 657 && fighter->sequence == 1) {
                position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                position.y = fighter->position.y - fighter->attack_frame->effect_y;
            }
            Grow(*this, 0.05f);
            if (channels.alpha <= 6) {
                Retire(*this);
                return;
            }
            channels.alpha -= 6;
            SetHue(sequence_time * 6);
            break;
        case 4:
            if (!FinalLight(*this, 0.1f, 1, false)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!FinalLight(*this, 0.5f, 3, true)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 941:
        switch (sequence) {
        case 0:
        case 1:
            growth *= 1.02f;
            rotation.z += growth;
            speed.y += 0.5f;
            if (position.y > 1280) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            speed.y = -position.y * 0.15f;
            CheckGraze(0);
            if (sequence_time >= 60 || fighter->IsHit() || fighter->story_countdown <= 0) {
                BurstPillar(*this);
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (fighter->IsHit()) {
                Retire(*this);
                return;
            }
            if (sequence_time <= 60) {
                if (RandomRange(100) <= 15) {
                    float args[3] = {RandomRange(10) - 95.0f, static_cast<float>(RandomRange(2)),
                                     static_cast<float>(RandomRange(100) > 5)};
                    Spawn(941, position.x, position.y, direction, 1, args, 3);
                }
            } else if (sequence_time >= 120) {
                fighter->PlayCharacterSound(22);
                float args[3] = {RandomRange(10) - 95.0f, 0, 2};
                Spawn(941, position.x, -1380, direction, 1, args, 3);
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 948: {
        float& scroll = action_values[1];
        scroll += 0.5f;
        if (scroll >= 30) {
            scroll = 30;
        }
        action_values[0] += scroll;
        if (action_values[0] >= 2400) {
            action_values[0] -= 1200;
        }
        SetBackgroundOffset(0, action_values[0]);
        return;
    }

    case 949:
        if (fighter->hp > 0) {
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
        return;

    case 970:
        switch (sequence) {
        case 0:
        case 1:
            parameters[1] *= 0.95f;
            scale.y = width *= 0.98f;
            rotation.z += growth;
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
                OrbitSpiral(*this);
            }
            if (action_data[0] == 1) {
                ++action_data[1];
                OrbitSpiral(*this);
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                OrbitSpiral(*this);
                if (channels.alpha <= 5) {
                    Retire(*this);
                    return;
                }
                channels.alpha -= 5;
            }
            break;
        case 2:
            position.y += growth;
            if (position.y > 1280) {
                position.y = 1280;
            }
            growth += 1.5f;
            width += 0.05f;
            scale.y += 0.02f;
            SetGroundHeight(0, 1280, position.y);
            if (sequence_time >= 60) {
                SetGroundHeight(0, 1280, 0);
                Retire(*this);
                return;
            }
            break;
        case 3:
            growth += 1.5f;
            if (growth >= 10) {
                growth = 10;
            }
            fighter->ShakeCamera(growth);
            if (channels.alpha <= 250) {
                channels.alpha += 5;
            } else {
                channels.alpha = 255;
            }
            scale.y += 0.05f;
            if (sequence_time == 120) {
                float args[3] = {0, 0, 2};
                Spawn(970, 640, 0, 1, -2, args, 3);
                fighter->ShakeCamera(20);
            }
            if (sequence_time >= 120) {
                speed.y += 0.2f;
            }
            if (sequence_time >= 180) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            growth -= 30;
            if (fighter->action == 750) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (sequence_time % 40 == 0) {
                float args[3] = {0, 0, 6};
                Spawn(970, RandomRange(640) + 320.0f, -640, 1 - 2 * (RandomRange(100) > 50), 1, args, 3);
            }
            break;
        case 6:
            position.y += 75;
            if (position.y > 640 && !Fade(*this, 8)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
        case 8:
        case 9:
        case 10:
            if (position.y <= 0 && sequence <= 9 && !action_data[0]) {
                action_data[0] = 1;
                float args[3] = {0, 0, sequence + 1.0f};
                Spawn(970, 0, 511, 1, -2, args, 3);
            }
            if (position.y <= -512) {
                Retire(*this);
                return;
            }
            position.y -= 0.375f;
            if (sequence == 10 && position.y < 0) {
                position.y = 0;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 4) {
            SetRect(0, growth, 1280, 960);
        }
        return;

    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;

    case 989:
        switch (sequence) {
        case 1:
        case 15:
            if (frame <= 6) {
                position.x = fighter->position.x - (sequence == 15) * direction * 50;
                position.y = fighter->position.y;
            } else if (!SinkSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Fade(*this, 7)) {
                Retire(*this);
                return;
            }
            Grow(*this, 0.01f);
            {
                float& angle = rotation.z;
                angle += growth;
            }
            growth *= 0.92f;
            StartMotion(*this);
            parameters[1] *= 0.94f;
            MoveShallow(*this);
            break;
        case 3:
        case 4:
            if (!Fade(*this, 7)) {
                Retire(*this);
                return;
            }
            ObjectMotion::Accumulate(rotation.z, growth);
            growth *= 0.95f;
            speed.y -= 0.5f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.85f;
            }
            Move(*this);
            break;
        case 5:
        case 6:
            RelayContact(*this, fighter->action == 302 || fighter->action == 408);
            if (frame >= 5 && !Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            growth *= 0.85f;
            Grow(*this, growth);
            if (fighter->action == 303 && !fighter->sequence) {
                if (fighter->collision != kNoContact) {
                    collision_limit = 0;
                }
                position.x = fighter->position.x + fighter->direction * fighter->attack_frame->effect_x;
                position.y = fighter->position.y - fighter->attack_frame->effect_y;
            } else {
                collision_limit = 0;
            }
            if (frame == 1 && !Fade(*this, 25)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
            RelayContact(*this, fighter->action == 304);
            if (frame >= 10 && !Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 9:
            RelayContact(*this, fighter->action == 304);
            if (frame > 6 && !SinkSpray(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            RelayContact(*this, fighter->action == 309);
            if (frame >= 5 && !Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 12:
            if (frame < 7) {
                if (fighter->action != 303) {
                    SetFrame(7);
                    return;
                }
                if (collision != kNoContact) {
                    fighter->collision = collision;
                }
            } else if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 13:
            if (fighter->action != 332 || fighter->sequence > 2) {
                Retire(*this);
                return;
            }
            direction = fighter->direction;
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            break;
        case 14:
            vx *= 0.98f;
            speed.y += 0.25f;
            scale.y = width *= 0.98f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 16:
            if (fighter->action != 331) {
                SprayRocks(*this);
                fighter->PlayCharacterSound(4);
                fighter->ShakeCamera(4);
                Retire(*this);
                return;
            }
            if (!fighter->sequence && !fighter->frame) {
                SprayRocks(*this);
                fighter->PlayCharacterSound(4);
                fighter->ShakeCamera(4);
                Retire(*this);
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            direction = fighter->direction;
            break;
        case 17:
            rotation.z += growth;
            speed.y -= 0.5f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y -= speed.y;
            }
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 18:
        case 19:
            speed.y -= 0.5f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y = 0;
            }
            if (fighter->action == 332 && fighter->sequence == 1) {
                position.x = fighter->position.x;
                position.y += speed.y;
            } else {
                Retire(*this);
                return;
            }
            break;
        case 20:
            scale.x += 0.03f;
            action_values[0] -= 0.0025f;
            if (action_values[0] <= -0.025f) {
                action_values[0] = -0.025f;
            }
            if (scale.y > 0.1f) {
                scale.y += action_values[0];
                if (scale.y <= 0.1f) {
                    scale.y = 0.1f;
                }
            } else {
                scale.y *= 0.98f;
            }
            if (action_values[0] < 0) {
                action_values[1] += 0.0015f;
                scale.x += action_values[1];
                if (channels.alpha >= 7) {
                    channels.alpha -= 7;
                } else {
                    Retire(*this);
                    return;
                }
            }
            break;
        }
        if ((sequence != 1 && sequence != 16) || !fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (EnteredSequence(*this, 6) || EnteredSequence(*this, 7) || EnteredSequence(*this, 9)) {
            Retire(*this);
            return;
        }
        if (EnteredSequence(*this, 11)) {
            Retire(*this);
            return;
        }
        if (EnteredSequence(*this, 12)) {
            Retire(*this);
            return;
        }
        return;

    case 990:
        if (sequence <= 6) {
            position.x = fighter->position.x;
            position.y = GroundHeight();
            direction = fighter->direction;
        }
        switch (sequence) {
        case 1:
            if (fighter->action == 3) {
                SetSequence(3);
                channels.alpha = 255;
                shadow = true;
                return;
            }
            if (fighter->action == 1 || fighter->action == 655) {
                break;
            }
            if (OnLeaf(*this)) {
                SetSequence(2);
                ShowLeaf(*this);
                return;
            }
            HideLeaf(*this);
            break;
        case 2:
            if (fighter->action == 3) {
                NextSequence();
                ShowLeaf(*this);
                return;
            }
            if (fighter->action == 1) {
                SetSequence(1);
                ShowLeaf(*this);
                return;
            }
            if (OnLeaf(*this)) {
                ShowLeaf(*this);
                return;
            }
            HideLeaf(*this);
            break;
        case 3:
            if (fighter->action == 1 || fighter->action == 655) {
                SetSequence(1);
                ShowLeaf(*this);
                return;
            }
            if (fighter->action == 3) {
                break;
            }
            if (OnLeaf(*this)) {
                channels.alpha = 255;
                shadow = true;
                SetSequence(2);
                return;
            }
            HideLeaf(*this);
            break;
        case 4:
            if (fighter->action == 3) {
                SetSequence(6);
                ShowLeaf(*this);
                return;
            }
            if (fighter->action == 1 || fighter->action == 655) {
                break;
            }
            if (OnLeaf(*this)) {
                shadow = true;
                SetSequence(5);
                channels.alpha = 255;
                return;
            }
            HideLeaf(*this);
            break;
        case 5:
            if (fighter->action == 3) {
                NextSequence();
                ShowLeaf(*this);
                return;
            }
            if (fighter->action == 1) {
                SetSequence(4);
                ShowLeaf(*this);
                return;
            }
            if (OnLeaf(*this)) {
                ShowLeaf(*this);
                return;
            }
            if (channels.alpha) {
                HideLeaf(*this);
                float args[3] = {0, 0, 8};
                Spawn(990, position.x, position.y, direction, -1, args, 3);
            }
            break;
        case 6:
            if (fighter->action == 1 || fighter->action == 655) {
                SetSequence(4);
                ShowLeaf(*this);
                return;
            }
            if (fighter->action == 3) {
                break;
            }
            if (OnLeaf(*this)) {
                channels.alpha = 255;
                shadow = true;
                SetSequence(5);
                return;
            }
            HideLeaf(*this);
            break;
        case 7:
        case 8:
            scale.y = width *= 0.995f;
            if (channels.blue >= 10) {
                channels.blue -= 10;
            } else {
                channels.blue = 0;
                if (channels.red < 8) {
                    Retire(*this);
                    return;
                }
                channels.red -= 8;
                channels.green -= 8;
                channels.alpha -= 8;
            }
            break;
        }
        Advance();
        if (sequence == 1 && EnteredFrame(*this, 3) && channels.alpha == 255) {
            fighter->PlayCharacterSound(18);
        }
        if (EnteredSequence(*this, 4)) {
            channels.alpha = 0;
            shadow = false;
            SetSequence(2);
            return;
        }
        if (EnteredSequence(*this, 7)) {
            channels.alpha = 0;
            shadow = false;
            SetSequence(5);
        }
        return;

    case 998:
        rotation.z += 15;
        if (!sequence) {
            if (!action_data[0]) {
                if (fighter->action > 153 && fighter->action < 158) {
                    FollowOffset(*this, 40, 148);
                }
                if (fighter->action > 149 && fighter->action < 154) {
                    FollowOffset(*this, 40, 58);
                }
                if (fighter->action == 158) {
                    FollowOffset(*this, 50, 121);
                }
                if (fighter->action < 150 || fighter->action > 158) {
                    action_data[0] = 1;
                    fighter->guard_effect_active = 0;
                }
                if (sequence_time % 5 == 0) {
                    float args[3] = {0, 0, 1};
                    Spawn(998, position.x, position.y, direction, 1, args, 3);
                }
            } else {
                scale.y = width *= 0.95f;
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
        }
        if (sequence == 1) {
            rotation.z += 10;
            Grow(*this, 0.05f);
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                Retire(*this);
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 999:
        switch (sequence) {
        case 0:
        case 1:
            fighter->position.x = position.x;
            if (position.x > 1480 || position.x < -200) {
                Retire(*this);
                return;
            }
            if (sequence >= 1) {
                speed.y -= gravity.y;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
            vx = 15;
            speed.y = 15;
            gravity.y = 0.2f;
        }
        return;
    default:
        UpdateCommonAction();
        return;
    }
}
#pragma inline_depth()
