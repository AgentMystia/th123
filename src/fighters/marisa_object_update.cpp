#include "fighters/marisa.h"

// Keep the float fabs calls in the flask collision tests out of line.
#pragma inline_depth(0)
#include "fighters/marisa_object_motion.h"
#include "fighters/marisa_object_skills.h"
#include "fighters/marisa_object_spells.h"
#include "fighters/marisa_object_story.h"

void MarisaObject::Update() {
    using namespace marisa_objects;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (FirstTick(*this) && sequence == 0) {
            collision_limit = 1;
            action_data[0] = 0;
        }
        ++action_data[0];
        SetVelocity(parameters[0], parameters[1] + action_data[0] * 0.2f);
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            rotation.z = parameters[0];
            TurnTowardOpponent(0, parameters[3], 100);
            if (StarExpired(*this)) {
                StarImpact(*this);
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            rotation.z += 30;
            if (sequence_time == 10) {
                OrbitStarImpact(*this);
                --lifetime;
                return;
            }
            break;
        case 6:
            if (sequence_time > 20) {
                if (!ShrinkStar(*this)) {
                    --lifetime;
                    return;
                }
            } else {
                Flicker(*this, 2);
            }
            break;
        case 7:
            // The spark moves here and again at the common end of action 800.
            if (!StarSpark(*this)) {
                --lifetime;
                return;
            }
            break;
        case 8:
            Grow(*this, 0.3f);
            if (!DimAlpha(*this, 20)) {
                --lifetime;
                return;
            }
            channels.red -= 20;
            channels.green -= 20;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 801:
        switch (sequence) {
        case 0:
            if (!HomingStar(*this, false)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!HomingStar(*this, true)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            Grow(*this, 0.1f);
            if (!Dim(*this, 20)) {
                --lifetime;
                return;
            }
            channels.red -= 20;
            channels.blue -= 20;
            break;
        case 3:
            if (frame == 1) {
                Shrink(*this, 0.85f);
                if (!DimAlpha(*this, 10)) {
                    --lifetime;
                    return;
                }
                Cool(*this);
            } else if (!HomingBurst(*this, false)) {
                return;
            }
            break;
        case 4:
            if (frame == 1) {
                Shrink(*this, 0.85f);
                if (!DimAlpha(*this, 10)) {
                    --lifetime;
                    return;
                }
                Cool(*this);
            } else if (!HomingBurst(*this, true)) {
                return;
            }
            break;
        case 5:
            if (!StarSpark(*this)) {
                --lifetime;
                return;
            }
            break;
        case 6:
        case 7:
            Grow(*this, 0.3f);
            if (!DimAlpha(*this, 20)) {
                --lifetime;
                return;
            }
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
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            rotation.z += 12;
            speed.y -= 0.85f;
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            if (collision || position.y <= GroundHeight()) {
                CometImpact(*this);
                return;
            }
            break;
        case 1:
            if (frame > 0) {
                if (!ShrinkStar(*this)) {
                    --lifetime;
                    return;
                }
            } else {
                if (collision == kGrazed) {
                    collision = kNoContact;
                    ++collision_limit;
                }
                if (collision && ++action_data[2] > 5) {
                    action_data[2] = 0;
                    collision = kNoContact;
                }
                Flicker(*this, 1);
                if (!collision_limit) {
                    frame_time = 0;
                    frame = 1;
                }
            }
            break;
        case 2:
            CometParticle(*this, 0.75f, 0.25f, 1.005f);
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            CoolComet(*this);
            break;
        case 3:
            CometParticle(*this, 0.25f, 0.5f, 0.97f);
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            CoolComet(*this);
            break;
        case 4:
            Grow(*this, 0.5f);
            if (!DimAlpha(*this, 25)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 803:
        if (sequence == 0 || sequence == 1) {
            if (action_data[0] % 3 == 0) {
                collision = kNoContact;
            }
            if (fighter->action > 49 && fighter->action < 150) {
                ShatterBeam(*this, false);
                --lifetime;
                return;
            }
            if (fighter->action == 411 && fighter->sequence < 5) {
                FollowFighter(*this, 44, 85);
            } else if (fighter->action == 415 && fighter->sequence < 5) {
                FollowFighter(*this, 48, 104);
            } else {
                SetSequence(2);
            }
            ++action_data[0];
        }
        if (sequence == 2) {
            collision_limit = 0;
            scale.y *= 0.8f;
            scale.x += 0.1f;
            if (sequence_time == 40) {
                --lifetime;
                return;
            }
        }
        switch (sequence) {
        case 3:
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 0, 0)) {
                --lifetime;
                return;
            }
            if (linked_parent) {
                FollowParent(*this);
                if (linked_parent->action_data[0]) {
                    scale.y = scale.x *= 0.85f;
                    if (scale.x < 0.01f) {
                        --lifetime;
                        return;
                    }
                }
            } else {
                scale.y = scale.x *= 0.85f;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            if (!Beam(*this, false)) {
                return;
            }
            break;
        case 5:
            rotation.z = static_cast<float>(RandomRange(360));
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if (!FollowBeamTip(*this)) {
                return;
            }
            break;
        }
        AdvanceBeam(*this, 4);
        return;

    case 804:
        if (sequence == 0) {
            StartMotion(*this);
            Move(*this);
            scale.y = scale.x = RandomRange(60) * 0.01f + 0.7f;
            if (collision == kGrazed) {
                collision = kNoContact;
                ++collision_limit;
            }
            if (collision || position.y + speed.y <= GroundHeight()) {
                NextSequence();
                scale.x = 2;
                scale.y = 2;
                return;
            }
        }
        if (sequence == 1) {
            ++action_data[0];
            scale.y = scale.x *= 0.85f;
            if (!DimAlpha(*this, 10)) {
                --lifetime;
                return;
            }
        }
        if (!Outside(*this)) {
            AdvanceLifetime(*this);
        } else {
            --lifetime;
        }
        return;

    case 810:
        StartMotion(*this);
        Slow(*this, 0.5f, 0);
        rotation.z += 8;
        if (!Dim(*this, 10)) {
            --lifetime;
            return;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 811: {
        // The first value is the change for this frame. Apply it before slowing the ring.
        const float& growth = action_values[0];
        float& size = scale.x;
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || SpawnOnHit(1, 3, 7)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (fighter->skill_levels[4] >= 4) {
                CheckCancel(1);
            }
            if (sequence_time > 0 && sequence_time % 5 == 0 && sequence_time <= 10) {
                float args[3];
                SpreadDust(*this, args, true);
            }
            if (sequence_time > 120 || collision_limit <= 0) {
                NextSequence();
                return;
            }
            Move(*this);
            break;
        case 1:
            Drift(*this, 0.9f);
            break;
        case 2:
            scale.y = size += growth;
            action_values[0] -= 0.2f;
            if (action_values[0] <= 0.1f) {
                action_values[0] = 0.1f;
            }
            if (sequence_time > 10) {
                if (channels.alpha <= 8) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 8;
                channels.red -= 8;
                channels.green -= 8;
            }
            break;
        case 3:
            StartMotion(*this);
            Slow(*this, 0.5f, 0);
            scale.y = scale.x *= 0.95f;
            if (sequence_time > parameters[3]) {
                if (channels.alpha <= 15) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 15;
                channels.red -= 15;
                channels.green -= 15;
            }
            Move(*this);
            break;
        case 4:
            scale.y = size += growth;
            action_values[0] -= 0.2f;
            if (action_values[0] <= 0.1f) {
                action_values[0] = 0.1f;
            }
            if (channels.alpha <= 20) {
                --lifetime;
                return;
            }
            channels.alpha -= 20;
            channels.red -= 20;
            channels.green -= 20;
            break;
        case 5:
            StartMotion(*this);
            Slow(*this, 0.5f, 0.5f);
            MoveSpark(*this);
            Grow(*this, 0.01f);
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            Cool(*this);
            break;
        }
        FinishAt(*this, 2);
        return;
    }

    case 812:
        switch (sequence) {
        case 0:
        case 2:
            if (!BroomTip(*this, true)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!BroomTip(*this, false)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            rotation.z += action_values[0];
            scale.y = scale.x += 0.01f;
            if (!DimAlpha(*this, 7)) {
                --lifetime;
                return;
            }
            channels.green -= 7;
            channels.red -= 7;
            Drift(*this, 0.9f);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            if (!action_data[1]) {
                if (!IsBroomSpin(*this)) {
                    --lifetime;
                    return;
                }
                position.x = fighter->position.x;
                position.y = fighter->position.y + 135;
                rotation.z = fighter->rotation.z + 75;
                BroomContact(*this);
                if (fighter->sequence != 1) {
                    action_data[1] = 2;
                    collision_limit = 0;
                }
            } else {
                rotation.z -= 25;
                if (!DimAlpha(*this, 30)) {
                    --lifetime;
                    return;
                }
                channels.green -= 30;
                channels.red -= 20;
            }
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        return;

    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 3, 7)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (sequence_time % 3 == 0) {
                SpreadTrail(*this, 817);
            }
            if (sequence_time >= 15) {
                Scatter(*this);
                --lifetime;
                return;
            }
            Drift(*this, 0.9f);
            break;
        case 1:
        case 6:
            if (!ScatterField(*this)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x += 0.25f;
            if (!DimBlue(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (!ScatterDust(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        FinishAt(*this, 2);
        return;

    case 820:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action > 49 && fighter->action < 150 && sequence == 0) {
                Shatter(*this, 10);
                for (int i = 0; i < 5; ++i) {
                    CreateEffect(200, position.x, position.y, direction, 1);
                }
                --lifetime;
                return;
            }
            rotation.z += 8;
            if (sequence == 0) {
                speed.y -= 0.75f;
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            if (sequence_time % 3 == 0) {
                BottleTrail(*this);
            }
            if (position.y <= GroundHeight()) {
                BottleImpact(*this);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            if (sequence_time == 5 && fighter->skill_levels[2] >= 1) {
                BurstPair(*this, 100);
            }
            if (sequence_time == 10 && fighter->skill_levels[2] >= 4) {
                BurstPair(*this, 200);
            }
            if (sequence_time == 10) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (sequence_time > 0 && sequence_time % 5 == 0 && sequence_time <= 60) {
                BurstPair(*this, 0);
            }
            break;
        case 4:
            if (!BottleBlast(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (!BottleDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (!DimBottleFlash(*this)) {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            if (linked_parent->sequence >= 2) {
                --lifetime;
                return;
            }
            break;
        case 8:
        case 9:
        case 10:
            if (frame < 2) {
                CheckGraze(0);
                CheckCancel(10);
            }
            break;
        case 11:
            if (!BottleAura(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence > 0 && sequence < 7 && !frame_time) {
            --lifetime;
        }
        if (Entered(*this, 9)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 10)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 11)) {
            --lifetime;
        }
        return;

    case 821:
        if (sequence == 0) {
            if (SpawnOnHit(0, 3, 7)) {
                --lifetime;
                return;
            }
            speed.y -= 1;
            if (position.y + speed.y <= GroundHeight()) {
                SetSequence(3);
                speed.y = 0;
                speed.x = 0;
                position.y = 0;
                return;
            }
            rotation.z += 8;
            position.y += speed.y;
            position.x += direction * speed.x;
        }
        if (sequence == 3 && !Erupt(*this)) {
            --lifetime;
            return;
        }
        if (sequence == 5 && !RisingFlame(*this)) {
            --lifetime;
            return;
        }
        if (sequence == 6) {
            scale.y = scale.x *= 0.98f;
            if (!DimBlue(*this, 10)) {
                --lifetime;
                return;
            }
            speed.y += 0.05f;
            position.y += speed.y;
        }
        if (sequence == 7) {
            Grow(*this, 0.1f);
            if (!DimBlue(*this, 10)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 8) {
            scale.y = scale.x += 0.05f;
            if (!DimBlue(*this, 8)) {
                --lifetime;
                return;
            }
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
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            CheckFlask(*this);
            rotation.z += 8;
            BounceFlask(*this, false);
            if (sequence_time >= 180) {
                FlaskBurst(*this);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            if (sequence_time >= 20) {
                collision_limit = 0;
                Shrink(*this, 0.92f);
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                if (sequence_time >= 30) {
                    channels.alpha -= 10;
                    Cool(*this);
                }
            }
            break;
        case 2:
            if (!FlaskDust(*this)) {
                return;
            }
            break;
        case 3:
            if (!BottleFlash(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 825:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (fighter->action > 49 && fighter->action < 150) {
                Shatter(*this, 4);
                --lifetime;
                return;
            }
            rotation.z += 8;
            StartMotion(*this);
            parameters[0] *= 0.98f;
            parameters[1] += 0.75f;
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1000 || position.y < -400) {
                --lifetime;
                return;
            }
            if (frame_time > 45 || collision) {
                float args[] = {0, 0, 7};
                Spawn(825, position.x, position.y, direction, 1, args, 3);
                SetSequence(6);
                return;
            }
            Move(*this);
            break;
        case 4:
            if (sequence_time % 8) {
                float args[] = {0, 0, 5};
                SpawnChild(810, position.x, position.y, direction, 1, args, 3);
            }
            {
                const short& charge = fighter->action;
                if (charge <= 559 || charge >= 564) {
                    --lifetime;
                    return;
                }
                if (!StreamCharge<560, false>(*this, charge)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (linked_parent) {
                FollowParent(*this);
            }
            // Fall through to the common flash.
        case 7:
            scale.y = scale.x += 0.4f;
            if (!DrainAlpha(*this, 30)) {
                return;
            }
            break;
        case 6:
            scale.y = scale.x *= 0.8f;
            if (sequence_time >= 30) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 826:
        if (sequence == 0 || sequence == 1 || sequence == 6 || sequence == 7) {
            if (action_data[0] % 3 == 0) {
                collision = kNoContact;
            }
            if (action_data[0] % 6 == 0) {
                BeamFlash(*this, 3);
            }
            if (fighter->action > 49 && fighter->action < 150) {
                ShatterBeam(*this, false);
                --lifetime;
                return;
            }
            if ((fighter->action == 565 || fighter->action == 566) && fighter->sequence < 4) {
                FollowFighter(*this, 44, 85);
            } else if ((fighter->action == 567 || fighter->action == 568) && fighter->sequence < 4) {
                FollowFighter(*this, 48, 104);
            } else {
                if (sequence < 2) {
                    SetSequence(2);
                } else {
                    SetSequence(8);
                }
                return;
            }
            ++action_data[0];
        }
        if (sequence == 2 || sequence == 8) {
            collision_limit = 0;
            scale.y *= 0.8f;
            scale.x += 0.1f;
            if (sequence_time == 40) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (linked_parent) {
                FollowParent(*this);
            }
            scale.y = scale.x += 0.3f;
            if (!DrainAlpha(*this, 20)) {
                return;
            }
        }
        if (sequence == 4) {
            if (sequence_time % 2 == 0) {
                BeamFlash(*this, 5);
            }
            {
                const short& charge = fighter->action;
                if (charge <= 564 || charge >= 569) {
                    --lifetime;
                    return;
                }
                if (!StreamCharge<565, true>(*this, charge)) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 5) {
            if (linked_parent) {
                FollowParent(*this);
            }
            scale.y = scale.x += 0.4f;
            if (!DrainAlpha(*this, 30)) {
                return;
            }
        }
        switch (sequence) {
        case 9:
            if (!SkillBeamSource(*this)) {
                return;
            }
            break;
        case 10:
            if (!Beam(*this, true)) {
                return;
            }
            break;
        case 11:
            if (!BeamTip(*this)) {
                return;
            }
            break;
        }
        AdvanceBeam(*this, 10);
        return;

    case 827: {
        const float& spin = action_values[0];
        float& angle = rotation.z;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!FanStar(*this, false)) {
                return;
            }
            break;
        case 1:
            if (!FanField(*this)) {
                return;
            }
            break;
        case 2:
        case 3:
            Grow(*this, 0.3f);
            if (!DrainAlpha(*this, 20)) {
                return;
            }
            break;
        case 4:
            action_values[0] += 10;
            if (action_values[0] >= 180) {
                FanBurst(*this);
                --lifetime;
                return;
            }
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            speed.x = parameters[0] -= 1.5f;
            Move(*this);
            break;
        case 5:
            scale.y = scale.x *= 0.99f;
            if (!DrainAlpha(*this, 10)) {
                return;
            }
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 6:
            if (!FanStar(*this, true)) {
                return;
            }
            break;
        case 7:
            angle += spin;
            action_values[0] -= 0.5f;
            if (action_values[0] <= 2) {
                action_values[0] = 2;
            }
            if (!FanRay(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    }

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
            if (parameters[1] == 0 && fighter->action == 307 && fighter->frame > 4) {
                FollowFighter(*this, 67, 110);
            }
            if (parameters[1] == 1 && fighter->action == 308 && fighter->frame > 4) {
                FollowFighter(*this, 30, 30);
            }
            if (parameters[1] == 2 && fighter->action == 408 && fighter->sequence > 0) {
                FollowFighter(*this, 106, 103);
            }
            break;
        case 2:
            StartMotion(*this);
            Slow(*this, 0.5f, 0.5f);
            MoveSpark(*this);
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                return;
            }
            MoveSpark(*this);
            break;
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        if (sequence == 1 && !frame_time && frame == 3) {
            float args[] = {static_cast<float>(RandomRange(360)),
                            static_cast<float>(RandomRange(10) * 0.1f) + 1, 2};
            Spawn(848, position.x, position.y, direction, 1, args, 3);
        }
        return;

    case 849:
        if (sequence == 0) {
            FollowFighter(*this, 109, 84);
            if (fighter->action != 500 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            FollowFighter(*this, 61, 232);
            if ((fighter->action != 520 && fighter->action != 521) || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            FollowFighter(*this, 61, 232);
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
            if (collision && ++action_data[0] > 5) {
                collision = kNoContact;
                action_data[0] = 0;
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
            CheckGraze(0);
            RefreshBeam(*this);
            HoldBeam(*this, 600, 87, 60);
            scale.y -= 0.01f;
            break;
        case 1:
            if (!ReleaseBeam(*this, 0.8f)) {
                return;
            }
            position.x += direction * 30;
            break;
        case 2:
            HoldBeam(*this, 600, 87, 40);
            break;
        case 3:
            if (!FadeBeam(*this)) {
                return;
            }
            break;
        case 4:
            FollowFighter(*this, 25, 87);
            scale.y += 0.1f;
            scale.x += 0.05f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 851:
        switch (sequence) {
        case 0:
            CheckGraze(0);
            scale.y = Sin(action_values[0]);
            SwingBeam(*this);
            if (action_values[0] < 90) {
                action_values[0] += 9;
            } else {
                RefreshBeam(*this);
                HoldBeam(*this, 601, 87, 90);
                scale.y -= 0.01f;
            }
            break;
        case 1:
            SwingBeam(*this);
            if (!ReleaseBeam(*this, 0.8f)) {
                return;
            }
            SetVelocity(rotation.z, 30);
            break;
        case 2:
            HoldBeam(*this, 601, 87, 90);
            break;
        case 3:
            if (!FadeBeam(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 852:
        if (sequence == 0) {
            ChargeBeam(*this);
            HoldBeam(*this, 602, 150, 90);
            scale.y += 0.001f;
        }
        if (sequence == 1) {
            if (!ReleaseBeam(*this, 0.75f)) {
                return;
            }
            SetVelocity(-30, 10);
            Move(*this);
        }
        if (sequence == 2) {
            HoldBeam(*this, 602, 150, 70);
        }
        if (sequence == 3 && !FadeBeam(*this)) {
            return;
        }
        if (sequence == 4) {
            FollowFighter(*this, 25, 150);
            scale.y += 0.15f;
            scale.x += 0.15f;
            if (!Fade(*this, 20)) {
                return;
            }
        }
        if (sequence == 5) {
            SetVelocity(-30, 60);
            Move(*this);
            rotation.z += 30;
            scale.y += 0.4f;
            scale.x += 0.4f;
            if (!Fade(*this, 20)) {
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 853:
        if (sequence == 0) {
            ChargeBeam(*this);
            FollowBeam(*this, 90);
        }
        if (sequence == 1) {
            if (!ReleaseBeam(*this, 0.75f)) {
                return;
            }
            SetVelocity(rotation.z, 10);
            Move(*this);
        }
        if (sequence == 2) {
            FollowBeam(*this, 70);
        }
        if (sequence == 3 && !FadeBeam(*this)) {
            return;
        }
        if (sequence == 4) {
            AimBeam(*this);
            scale.y += 0.15f;
            scale.x += 0.15f;
            if (!Fade(*this, 20)) {
                return;
            }
        }
        if (sequence == 5) {
            rotation.z += 30;
            scale.y += 0.4f;
            scale.x += 0.4f;
            if (!Fade(*this, 20)) {
                return;
            }
        }
        if (sequence == 10) {
            rotation.z += 2;
            if (fighter->action != 603) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 0) {
                scale.y = scale.x = 1 - action_values[0];
                action_values[0] *= 0.8f;
                float args[] = {rotation.z, scale.x, 11};
                Spawn(853, position.x, position.y, direction, -1, args, 3);
            } else {
                if (!Fade(*this, 5)) {
                    return;
                }
                channels.green -= 5;
                channels.red -= 5;
            }
        }
        if (sequence == 11) {
            scale.y = scale.x += 0.05f;
            if (!Fade(*this, 50)) {
                return;
            }
            channels.green -= 50;
            channels.red -= 50;
        }
        AdvanceLifetime(*this);
        return;

    case 854:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            if (!OrbitSource(*this)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x += 0.025f;
            if (!DrainAlpha(*this, 5)) {
                return;
            }
            channels.green -= 5;
            channels.red -= 5;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            break;
        case 6:
            rotation.z = static_cast<float>(RandomRange(360));
            if (linked_parent) {
                layer = linked_parent->layer;
                FollowParent(*this);
                if (!linked_parent->action_data[0]) {
                    break;
                }
            }
            if (!DimSource(*this)) {
                return;
            }
            break;
        case 7:
            if (!OrbitBeam(*this, false)) {
                return;
            }
            break;
        case 8:
            if (!BeamTip(*this, true)) {
                return;
            }
            break;
        case 9:
            if (!OrbitBeam(*this, true)) {
                return;
            }
            break;
        }
        AdvanceBeam(*this, 7);
        if (sequence == 9) {
            SetRect(action_values[0], 0, action_values[1], 256);
        }
        return;

    case 856:
        if (sequence <= 5 && !OrbitStar(*this)) {
            return;
        }
        if (sequence == 6 || sequence == 7) {
            if (linked_parent && linked_parent->frame <= 1) {
                FollowParent(*this);
            }
            if (sequence == 7 && sequence_time > 5) {
                collision_limit = 0;
                collision = kNoContact;
                scale.y *= 0.85f;
                if (scale.y <= 0.05f) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 8) {
            if (linked_parent && linked_parent->frame <= 1) {
                FollowParent(*this);
            }
            scale.y = scale.x += 0.3f;
            if (!DrainAlpha(*this, 20)) {
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 855:
        if (sequence == 0) {
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 605 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            FollowFighter(*this, 61, 232);
            if (fighter->action != 605 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        return;

    case 857:
        if (sequence == 1 || sequence == 2) {
            speed.x = -30;
            speed.y = 9.99f;
        }
        if (sequence == 3 && !Sweep(*this)) {
            return;
        }
        if (sequence == 4) {
            speed.x = 80;
            speed.y = 0;
            if (fighter->sequence != 2) {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            Slow(*this, 0.5f, 1);
            StartMotion(*this);
            rotation.z += 12;
            scale.y = scale.x += 0.01f;
            if (!Fade(*this, 10)) {
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 858:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (frame == 0 && sequence < 4) {
            rotation.z += action_values[0];
            parameters[1] += 1;
            StartMotion(*this);
            TurnTowardOpponent(0, 0.2f, 100);
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            if (frame_time % 2 == 0) {
                HomingCopy(*this);
            }
            if (collision == kGrazed) {
                collision = kNoContact;
                ++collision_limit;
            }
            if (frame_time > 240 || collision) {
                --lifetime;
                HomingCopy(*this);
            }
            Move(*this);
        }
        if (frame == 1 && sequence < 4) {
            if (channels.alpha <= 30) {
                --lifetime;
                return;
            }
            scale.x -= 0.05f;
            scale.y -= 0.05f;
            channels.alpha -= 30;
        }
        if (sequence == 4) {
            if (channels.alpha <= 40) {
                --lifetime;
                return;
            }
            Grow(*this, 0.1f);
            channels.alpha -= 40;
        }
        AdvanceLifetime(*this);
        return;

    case 859:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            CheckGraze(0);
            CheckCancel(0);
            break;
        case 2:
            if (!MeteorDust(*this)) {
                return;
            }
            break;
        case 3:
            if (!MeteorShock(*this)) {
                return;
            }
            break;
        case 5:
            CheckGraze(0);
            MeteorTrail(*this);
            RefreshMeteor(*this);
            if (position.y > 1280) {
                position.y = 960;
                position.x = opponent->position.x;
                NextSequence();
                parameters[0] = 90;
                rotation.z = 90;
                StartMotion(*this);
                return;
            }
            Move(*this);
            break;
        case 6:
            CheckGraze(0);
            RefreshMeteor(*this);
            MeteorTrail(*this);
            if (position.y <= GroundHeight()) {
                MeteorImpact(*this, 859);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 8:
            if (!MeteorFlash(*this, true)) {
                return;
            }
            break;
        case 9:
            if (!MeteorFlash(*this, false)) {
                return;
            }
            break;
        }
        AdvanceImpact(*this, 859);
        return;

    case 861:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            ObjectMotion::Accumulate(rotation.z, action_values[0]);
            action_values[0] += 0.1f;
            parameters[1] += 1;
            StartMotion(*this);
            if (!ShootingStar(*this)) {
                return;
            }
        }
        if (sequence == 1) {
            if (linked_parent) {
                FollowParent(*this);
                hit_stop = linked_parent->hit_stop;
                if (channels.alpha < 20) {
                    --lifetime;
                    return;
                }
                Grow(*this, 0.1f);
                channels.alpha -= 20;
            } else {
                if (channels.alpha <= 30) {
                    --lifetime;
                    return;
                }
                Grow(*this, 0.25f);
                channels.alpha -= 30;
            }
        }
        if (sequence == 2) {
            Slow(*this, 0.5f, 0);
            StartMotion(*this);
            rotation.z += action_values[0];
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            Grow(*this, 0.005f);
            channels.alpha -= 10;
            Move(*this);
        }
        if (sequence == 3) {
            if (channels.alpha <= 8) {
                --lifetime;
                return;
            }
            scale.y = scale.x += Cos(static_cast<float>(sequence_time * 3)) * 0.25f;
            channels.alpha -= 8;
        }
        if (sequence == 4) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            hit_stop = linked_parent->hit_stop;
            rotation.z -= action_values[0];
            action_values[0] += 0.1f;
            if (channels.alpha > 128) {
                channels.alpha -= 20;
            } else {
                channels.alpha = 128;
            }
            FollowParent(*this);
            scale.y = scale.x = Cos(static_cast<float>(sequence_time * 20)) * 0.1f + 1.2f;
        }
        AdvanceLifetime(*this);
        return;

    case 862:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += action_values[0];
            speed.y -= 0.75f;
            if (position.y <= GroundHeight()) {
                float args[] = {RandomRange(15) + 10.0f, 0, 1};
                Spawn(862, position.x, position.y, direction, 1, args, 3);
                fighter->PlayCharacterSound(38);
                --lifetime;
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            break;
        case 1:
        case 2:
            CheckGraze(0);
            CheckCancel(2);
            if (sequence == 2 && sequence_time >= 2) {
                collision_limit = 0;
                scale.x *= 0.95f;
                goto fadeRing;
            }
            break;
        case 3:
            scale.y = scale.x += parameters[1];
            Damp(*this, 0.92f, 0.05f);
        fadeRing:
            if (!FadeRing(*this)) {
                return;
            }
            break;
        case 4:
            StartMotion(*this);
            Damp(*this, 0.95f, 1);
            action_values[0] += 0.05f;
            speed.y *= 0.2f;
            speed.y += action_values[0];
            rotation.z += action_values[1];
            Grow(*this, 0.01f);
            if (!DrainAlpha(*this, 8)) {
                return;
            }
            channels.red -= 8;
            channels.green -= 8;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 864:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0 || opponent->hp <= 0) {
                action_data[0] = 1;
            }
            rotation.z += 8;
            CheckFlask(*this);
            BounceFlask(*this, true);
            if (sequence_time >= 180 && position.y <= GroundHeight()) {
                speed.x = 0;
                speed.y = 0;
                MeteorImpact(*this, 864);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            CheckGraze(0);
            CheckCancel(0);
            break;
        case 2:
            if (!MeteorDust(*this)) {
                return;
            }
            break;
        case 3:
            if (!MeteorShock(*this)) {
                return;
            }
            break;
        }
        AdvanceImpact(*this, 864);
        return;

    case 865:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            if (!Satellite(*this)) {
                return;
            }
            break;
        case 6:
        case 9:
            scale.y = scale.x *= 0.9f;
            if (!FadeBlue(*this, 10)) {
                return;
            }
            break;
        case 7:
        case 10:
            scale.y = scale.x += 0.2f;
            if (!FadeBlue(*this, 10)) {
                return;
            }
            break;
        case 8:
            if (!OrbitShot(*this)) {
                return;
            }
            break;
        case 19:
        case 20:
            if (!SatelliteBeam(*this)) {
                return;
            }
            break;
        case 21:
            if (!SatelliteGlow(*this)) {
                return;
            }
            break;
        case 22:
            if (!OrbitCenter(*this)) {
                return;
            }
            break;
        case 23:
            scale.y = scale.x *= 0.98f;
            if (!DrainAlpha(*this, 25)) {
                return;
            }
            channels.red -= 25;
            channels.green -= 25;
            break;
        case 24:
            scale.y = scale.x *= 0.99f;
            if (!DrainAlpha(*this, 5)) {
                return;
            }
            channels.red -= 5;
            channels.green -= 5;
            speed.y -= 0.1f;
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 869:
        switch (sequence) {
        case 1:
        case 3:
        case 5:
            if (!Column(*this)) {
                return;
            }
            break;
        case 2:
        case 4:
        case 6:
            scale.y += 0.2f;
            scale.x += 0.05f;
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        case 7:
            if (!action_data[0]) {
                ColumnSpark(*this, 70, 10);
                if (fighter->action == 619) {
                    FollowFighter(*this, 100, 105);
                    if (fighter->action == 619 && fighter->sequence >= 5) {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 9:
            if (!ColumnRing(*this)) {
                return;
            }
            break;
        case 10:
            if (!ColumnCharge(*this)) {
                return;
            }
            break;
        case 11:
            if (!action_data[0]) {
                ColumnSpark(*this, 30, 2);
                if (!FollowColumn(*this)) {
                    return;
                }
            } else if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 12:
            StartMotion(*this);
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.98f;
            if (sequence_time >= 10 && !DrainAlpha(*this, 10)) {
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
        case 1:
        case 2:
        case 3:
            if (!StoryStar(*this)) {
                return;
            }
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            scale.y = scale.x *= 0.9f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            scale.y = scale.x += 0.05f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 12:
            scale.y = scale.x *= 0.98f;
            if (!DrainAlpha(*this, 20)) {
                return;
            }
            channels.red -= 20;
            channels.green -= 20;
            break;
        case 13:
            scale.y = scale.x += 0.2f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 14:
        case 15:
        case 16:
        case 17:
            if (!Fade(*this, 10)) {
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 18:
            if (fighter->hp <= 0 || collision_limit <= 0) {
                StoryStarChild(*this, 4);
                --lifetime;
                return;
            }
            if (sequence_time % 20 == 0) {
                StoryStarChild(*this, 10);
            }
            rotation.z += 2;
            StartMotion(*this);
            if (OutsideHigh(*this)) {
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
        case 0:
            if (!Arc(*this)) {
                return;
            }
            break;
        case 1:
            if (!ArcParticle(*this, false)) {
                return;
            }
            break;
        case 2:
            if (!ArcParticle(*this, true)) {
                return;
            }
            break;
        case 3:
        case 4:
            scale.y = scale.x += parameters[1];
            Damp(*this, 0.92f, 0.05f);
            if (!FadeRing(*this)) {
                return;
            }
            break;
        case 5:
            CheckGraze(0);
            CheckCancel(0);
            if (fighter->IsHit()) {
                collision_limit = 0;
            }
            if (sequence_time < 16 && collision_limit) {
                break;
            }
            collision_limit = 0;
            // Fall through to the fading flash.
        case 9:
            if (!ArcFlash(*this)) {
                return;
            }
            break;
        case 6:
            CheckGraze(0);
            CheckCancel(0);
            if (fighter->IsHit()) {
                collision_limit = 0;
            }
            break;
        case 7:
            CheckGraze(0);
            CheckCancel(0);
            if (fighter->IsHit()) {
                collision_limit = 0;
                NextSequence();
                return;
            }
            break;
        case 8:
            collision_limit = 0;
            scale.x *= 0.92f;
            if (!DrainAlpha(*this, 15)) {
                return;
            }
            channels.red -= 15;
            channels.green -= 15;
            break;
        }
        Move(*this);
        FinishAt(*this, 7);
        return;

    case 920:
        switch (sequence) {
        case 1:
            rotation.z += 2;
            scale.y = scale.x *= 0.92f;
            if (!DrainAlpha(*this, 15)) {
                return;
            }
            channels.red -= 15;
            channels.green -= 15;
            StartMotion(*this);
            Move(*this);
            break;
        case 2:
            rotation.z += 2;
            if (!action_data[0]) {
                if (collision || sequence_time >= static_cast<int>(parameters[3]) || fighter->IsHit()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                    return;
                }
                Damp(*this, 0.98f, 1);
            } else {
                scale.y = scale.x *= 0.92f;
                if (!DrainAlpha(*this, 20)) {
                    return;
                }
                channels.red -= 20;
                channels.green -= 20;
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 3:
            if (linked_parent) {
                FollowParent(*this);
                rotation.z = linked_parent->rotation.z;
            }
            scale.y = scale.x += 0.3f;
            if (!DrainAlpha(*this, 20)) {
                return;
            }
            break;
        case 4:
            if (sequence_time % 8) {
                float args[] = {0, 0, 5};
                SpawnChild(920, position.x, position.y, direction, 1, args, 3);
            }
            // The charge sprite uses the reversed bounds in the original.
            if (fighter->action > 730 || fighter->action < 732) {
                --lifetime;
                return;
            }
            if (fighter->action == 730 || fighter->action == 731) {
                if (fighter->sequence >= 4) {
                    --lifetime;
                    return;
                }
                AtEffectPoint(*this);
            }
            scale.y = scale.x = sequence_time % 2 * 0.2f + 0.9f;
            break;
        case 5:
            if (linked_parent) {
                FollowParent(*this);
            }
            scale.y = scale.x += 0.4f;
            if (!DrainAlpha(*this, 30)) {
                return;
            }
            break;
        case 6:
            if (!action_data[0]) {
                if (channels.alpha <= 205) {
                    channels.alpha += 50;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else {
                if (!DrainAlpha(*this, 10)) {
                    return;
                }
                channels.blue -= 10;
                channels.red -= 10;
            }
            scale.y = scale.x += 0.02f;
            break;
        case 9:
            rotation.z = static_cast<float>(RandomRange(360));
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            if (linked_parent) {
                FollowParent(*this);
                if (linked_parent->action_data[0]) {
                    if (!DimSource(*this)) {
                        return;
                    }
                } else if (sequence_time % 6 == 0) {
                    float args[] = {0, 0, 3};
                    SpawnChild(920, position.x, position.y, direction, 1, args, 3);
                }
            } else if (!DimSource(*this)) {
                return;
            }
            break;
        case 10:
            if (!StoryBeam(*this)) {
                return;
            }
            break;
        case 11:
            if (!BeamTip(*this)) {
                return;
            }
            break;
        case 12:
            if (!AirBeam(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 10 || sequence == 12) {
            SetRect(action_values[0], 0, action_values[1], 256);
        }
        return;

    case 970:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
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
                if (!Fade(*this, 5)) {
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
            position.x = fighter->position.x + parameters[0] * direction;
            position.y = fighter->position.y + parameters[1];
            Grow(*this, 0.001f);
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
                FollowParent(*this);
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
            Grow(*this, 0.1f);
            channels.alpha -= 5;
            channels.green -= 5;
            channels.red -= 5;
        }
        AdvanceLifetime(*this);
        return;

    case 990:
        position.x = fighter->position.x - direction * 82;
        position.y = fighter->position.y + 132;
        if (HasFlare(*this)) {
            AdvanceLifetime(*this);
        } else {
            --lifetime;
        }
        return;

    case 998:
        rotation.z += 5;
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                FollowFighter(*this, 57, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                FollowFighter(*this, 57, 94);
            }
            if (fighter->action == 158) {
                FollowFighter(*this, 57, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1 && !DrainAlpha(*this, 10)) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 999:
        switch (sequence) {
        case 0:
        case 1:
            fighter->position.x = position.x;
            if (position.x > kStageWidth + 200 || position.x < -200) {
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
        if (Entered(*this, 1)) {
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

#pragma inline_depth()
