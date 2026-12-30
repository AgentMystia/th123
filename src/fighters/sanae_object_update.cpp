#include "fighters/sanae.h"

#include "core/math.h"
#include <cmath>
#include <cstdlib>
#pragma inline_depth(0)
#include "fighters/sanae_object_skills.h"
#include "fighters/sanae_object_spells.h"
#include "fighters/sanae_object_story.h"

void SanaeObject::Update() {
    using namespace sanae_objects;

    // Keep the same x87 operands on the movement and fade paths.
    float& altitude = position.y;
    float& vertical_speed = speed.y;
    float& width = scale.x;
    const float& spin = action_values[0];
    switch (action) {
    case 800:
        if (collision == kClashCanceled || position.x > kStageWidth + 700 ||
            position.x < -700 || position.y > 1400 || position.y < -100) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                if (fighter->action > 399 && fighter->action < 408) {
                    if (fighter->assist_active[0] == true) {
                        SetTrail(991, 10, 10, 1, kBlendAdd);
                        action_data[0] = 1;
                        collision_limit = 1;
                        parameters[1] = 15;
                        ObjectSetup::StartMotion(*this);
                    }
                } else {
                    Burst(*this, 800);
                    return;
                }
            } else if (sequence_time > 180 || collision) {
                Burst(*this, 800);
                return;
            }
            Move(*this);
            Wind(*this);
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Follow(*this);
            if (linked_parent->sequence) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x += 0.2f;
            scale.y *= 0.9f;
            if (channels.alpha < 20) {
                --lifetime;
                return;
            }
            channels.alpha -= 20;
            break;
        case 3:
            scale.y = scale.x += 0.05f;
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            break;
        }
        AdvanceLifetime(*this);
        return;

    // At the stage boundary (817) and at the end of the cast (849), skip
    // the animation tick. VC8 keeps the two expiry branches short when
    // each has its own return site.
    endGroundWave:
        return;
    endCast:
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
            vertical_speed -= 0.85f;
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            if (collision || altitude <= GroundHeight()) {
                ScatterComet(*this);
                return;
            }
            break;
        case 1:
            if (frame > 0) {
                scale.x *= 0.85f;
                scale.y *= 0.85f;
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                if (sequence_time > 10) {
                    channels.alpha -= 10;
                }
            } else {
                RecoverGraze(*this);
                if (collision && ++action_data[2] > 5) {
                    action_data[2] = 0;
                    collision = kNoContact;
                }
                scale.x = sequence_time % 2 * 0.1f + 1;
                scale.y = sequence_time % 2 * 0.1f + 1;
                if (!collision_limit) {
                    frame_time = 0;
                    frame = 1;
                }
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.75f;
            if (parameters[1] < 0.25f) {
                parameters[1] = 0.25f;
            }
            action_values[0] *= 0.995f;
            rotation.z += action_values[0];
            scale.y = scale.x *= 1.005f;
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            if (channels.red >= 10) {
                channels.red -= 10;
                channels.green -= 10;
            }
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.25f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            action_values[0] *= 0.995f;
            rotation.z += action_values[0];
            scale.y = scale.x *= 0.97f;
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            if (channels.red >= 10) {
                channels.red -= 10;
                channels.green -= 10;
            }
            break;
        case 4:
            scale.x += 0.5f;
            scale.y += 0.5f;
            if (channels.alpha >= 25) {
                channels.alpha -= 25;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        position.x += direction * speed.x;
        altitude += vertical_speed;
        goto advanceProjectile;

    case 803:
        if (sequence == 0 || sequence == 1) {
            if (action_data[0] % 3 == 0) {
                collision = kNoContact;
            }
            if (fighter->action > 49 && fighter->action < 150) {
                for (int i = 0; i < 40; ++i) {
                    CreateEffect(201, position.x + direction * i * 30 + RandomRange(15),
                                 position.y, direction, 1);
                }
                --lifetime;
                return;
            }
            if (fighter->action == 411 && fighter->sequence < 5) {
                position.x = fighter->position.x + direction * 44;
                position.y = fighter->position.y + 85;
            } else if (fighter->action == 415 && fighter->sequence < 5) {
                position.x = fighter->position.x + direction * 48;
                position.y = fighter->position.y + 104;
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
    // Projectiles that have already moved only need the animation tick.
    advanceProjectile:
        AdvanceLifetime(*this);
        return;

    case 804:
        if (!sequence) {
            ObjectSetup::StartMotion(*this);
            Move(*this);
            scale.y = scale.x = RandomRange(60) * 0.01f + 0.7f;
            RecoverGraze(*this);
            if (collision || position.y + speed.y <= GroundHeight()) {
                NextSequence();
                scale.y = scale.x = 2;
                return;
            }
        }
        if (sequence == 1) {
            ++action_data[0];
            scale.y = scale.x *= 0.85f;
            if (!Fade(*this, 10)) {
                return;
            }
        }
        if (!Outside(*this)) {
            AdvanceLifetime(*this);
        } else {
            --lifetime;
        }
        return;

    case 805:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!ReleasePulse(*this, false)) {
                return;
            }
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            ParentLayer(*this);
            break;
        case 2:
            if (!LayerFlash(*this)) {
                return;
            }
            break;
        case 3:
            if (channels.alpha > 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!ExpandPulse(*this, false)) {
                return;
            }
            break;
        case 5:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!ReleasePulse(*this, true)) {
                return;
            }
            break;
        case 6:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!ExpandPulse(*this, true)) {
                return;
            }
            break;
        }
        if (Outside(*this) || Advance()) {
            --lifetime;
        }
        return;

    case 806:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!Fan(*this)) {
                return;
            }
            break;
        case 1:
        case 5:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            ParentLayer(*this);
            break;
        case 2:
            if (!LayerFlash(*this)) {
                return;
            }
            break;
        case 3:
            if (!FadeBeforeZero(*this, 6)) {
                return;
            }
            break;
        case 4:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x += 0.02f;
            if (!action_data[0]) {
                PulseBox(*this, 35);
                if (SpawnOnHit(0, 1, 2)) {
                    --lifetime;
                    return;
                }
                rotation.z += 8;
                if (altitude < GroundHeight()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
                CheckGraze(5);
                if (collision_limit <= 0) {
                    action_data[0] = 1;
                }
            } else {
                parameters[1] *= 0.75f;
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            position.x += direction * speed.x;
            altitude += vertical_speed;
            break;
        case 6:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                if (fighter->action == 412 || fighter->action == 416) {
                    if (fighter->action == 416 && fighter->sequence == 3) {
                        action_data[0] = 1;
                        return;
                    }
                    Anchor(*this);
                    if ((fighter->action == 412 || fighter->action == 416) &&
                        fighter->assist_active[1]) {
                        FireFan(*this, true);
                        return;
                    }
                } else {
                    action_data[0] = 1;
                }
                if (SpawnOnHit(0, 3, 5)) {
                    --lifetime;
                    return;
                }
                if (sequence_time % 6 == 0) {
                    LayerPulse(*this, 806);
                }
            } else if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        if (Outside(*this) || Advance()) {
            --lifetime;
        }
        return;

    case 807:
        switch (sequence) {
        case 0:
            if (!FlyingPillar(*this)) {
                return;
            }
            break;
        case 1:
            if (!PillarOrbit(*this)) {
                return;
            }
            break;
        case 2:
            rotation.z += parameters[1];
            speed.y -= 0.35f;
            if (!Fade(*this, 15)) {
                return;
            }
            Move(*this);
            break;
        case 3:
            if (SpawnOnHit(0, 0, 0)) {
                SetSequence(6);
                HoldPillar(*this);
                return;
            }
            Materialize(*this);
            RefreshAssist(*this, 0);
            break;
        case 4:
            HoldPillar(*this);
            if (SpawnOnHit(0, 0, 0)) {
                SetSequence(6);
                return;
            }
            RefreshAssist(*this, 0);
            break;
        case 5:
            if (SpawnOnHit(0, 0, 0)) {
                SetSequence(6);
                return;
            }
            if (sequence_time >= 30) {
                NextSequence();
                return;
            }
            RefreshAssist(*this, 0);
            break;
        case 6:
            Disperse(*this);
            RefreshAssist(*this, 0);
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (!sequence_time && !frame_time && !frame) {
            if (sequence != 4) {
                return;
            }
            float args[] = {0, 0, 0};
            SpawnChild(807, position.x, position.y + 100, direction, 1, args, 3);
        }
        if (EnteredFrame(*this, 4, 2) && position.y - GroundHeight() <= 100) {
            GroundSpray(*this);
        }
        return;

    case 808:
        switch (sequence) {
        case 0:
        case 1:
            PinMask(*this);
            if (sequence == 1 && sequence_time % 8 == 0) {
                fighter->PlayCharacterSound(4);
            }
            if (fighter->IsHit() || hp < 0) {
                Stop(*this, 2);
                return;
            }
            RefreshAssist(*this, 1);
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            if (parameters[1] <= 1 && ++action_data[0] >= 30) {
                SetSequence(2);
                return;
            }
            break;
        case 2:
            scale.x *= 0.92f;
            scale.y += 0.1f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 3:
        case 4:
            if (sequence == 4) {
                rotation.z += 22.5f;
            }
            Rehit(*this, 9);
            if (!linked_parent || linked_parent->sequence > 2) {
                --lifetime;
                return;
            }
            if (linked_parent->sequence == 2 && !action_data[0]) {
                action_data[0] = 1;
                collision_limit = 0;
            }
            ParentAnchor(*this);
            if (action_data[0] == 1 && !Fade(*this, 15)) {
                return;
            }
            break;
        case 5:
        case 6:
            Bounce(*this);
            if (!Fade(*this, 7)) {
                return;
            }
            break;
        case 7:
            ObjectSetup::StartMotion(*this);
            speed.y *= 0.15f;
            parameters[1] *= 0.92f;
            scale.y = scale.x += 0.0025f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            SplashLayer(*this, 808);
        }
        return;

    case 810:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            if (CancelField(*this)) {
                FinishField(*this);
                return;
            }
            if (!action_data[0]) {
                ExpandField(*this, 3);
            }
            if (action_data[0] == 1) {
                FieldBox(*this);
                if (collision == kGrazed) {
                    SetSequence(1);
                    collision_limit = 0;
                    return;
                }
                if (collision) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    ResetFieldHit(*this);
                }
                if (collision_limit <= 0) {
                    SetSequence(1);
                    collision_limit = 0;
                    return;
                }
                if (sequence_time >= FieldTime(*this)) {
                    SetSequence(1);
                    collision_limit = 0;
                    return;
                }
                FieldDust(*this);
            }
            MoveField(*this);
            break;
        case 1:
            Move(*this);
            Wind(*this, true);
            break;
        case 2:
            rotation.z += spin;
            action_values[0] *= 0.95f;
            scale.y = scale.x += 0.0005f;
            if (!Fade(*this, 4)) {
                return;
            }
            parameters[1] *= 0.98f;
            ObjectSetup::StartMotion(*this);
            speed.y *= 0.2f;
            Move(*this);
            break;
        case 3:
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            if (CancelField(*this)) {
                FinishField(*this);
                return;
            }
            if (!action_data[0]) {
                ExpandField(*this, 2);
            }
            if (action_data[0] == 1) {
                FieldBox(*this);
                if (collision) {
                    if (collision == kGrazed) {
                        FinishField(*this);
                    }
                    ResetFieldHit(*this);
                }
                if (collision_limit <= 0) {
                    FinishField(*this);
                }
                if (sequence_time >= SmallFieldTime(*this)) {
                    FinishField(*this);
                }
                FieldDust(*this);
            }
            MoveField(*this);
            break;
        case 4:
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            if (fighter->action >= 500 && fighter->action <= 699) {
                if (fighter->action <= 504) {
                    if (!fighter->sequence && !fighter->frame) {
                        FinishField(*this);
                        return;
                    }
                } else {
                    FinishField(*this);
                    return;
                }
            }
            if (!action_data[0]) {
                ExpandField(*this, 3, true);
            }
            if (action_data[0] == 1) {
                CheckGraze(10);
                scale.x -= action_values[0];
                if (scale.x < action_values[1] * 0.5f) {
                    scale.x = action_values[1] * 0.5f;
                }
                scale.y = scale.x;
                if (fighter->wind_speed > 3 || fighter->wind_speed < -3) {
                    action_data[0] = 2;
                    sequence_time = 0;
                }
                if (collision) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (collision == kGrazed) {
                        FinishField(*this);
                        return;
                    }
                    ResetFieldHit(*this);
                }
                if (collision_limit <= 0) {
                    FinishField(*this);
                    return;
                }
                if (sequence_time >= FieldTime(*this)) {
                    FinishField(*this);
                    return;
                }
            }
            if (action_data[0] == 2) {
                FieldBox(*this);
                if (fighter->wind_speed <= 3 && fighter->wind_speed >= -3) {
                    NextSequence();
                    return;
                }
                scale.x += action_values[0];
                if (scale.x > action_values[1]) {
                    scale.x = action_values[1];
                }
                scale.y = scale.x;
                if (collision) {
                    if (collision == kGrazed) {
                        FinishField(*this);
                        return;
                    }
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    ResetFieldHit(*this);
                }
                if (collision_limit <= 0) {
                    FinishField(*this);
                }
                if (sequence_time >= FieldTime(*this, true)) {
                    FinishField(*this);
                }
                FieldDust(*this);
            }
            MoveField(*this);
            break;
        case 5:
            Move(*this);
            Wind(*this, true);
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 6)) {
            --lifetime;
            return;
        }
        return;

    case 811:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (frame <= 7 && SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            if (!frame_time && frame == 2) {
                SetExtraBox(static_cast<int>(-40 * scale.x), static_cast<int>(-90 * scale.y),
                            static_cast<int>(40 * scale.x), 0, 0, 0, 0);
            }
            if (!frame_time && frame == 5) {
                ChainWave(*this);
            }
            CheckGraze(0);
            break;
        case 1:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.25f;
            scale.y = scale.x += 0.025f;
            if (!Fade(*this, 10)) {
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 812:
        switch (sequence) {
        case 0:
        case 1:
            rotation.z += action_values[0];
            if (sequence_time % 40 == 0) {
                float args[] = {0, 0, 3};
                SpawnChild(812, position.x, position.y, direction, 1, args, 3);
            }
            if (!action_data[0]) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
                if (SpawnOnHit(0, 0, 2)) {
                    --lifetime;
                    return;
                }
                if (FollowingOwner(*this)) {
                    if (fighter->sequence == 3) {
                        SetSequence(2);
                        return;
                    }
                    if (fighter->attack_frame->unknown_a0[2] == 1) {
                        LaunchOrb(*this);
                    }
                } else {
                    collision_limit = 0;
                    SetSequence(2);
                    channels.alpha = 255;
                    return;
                }
            }
            if (action_data[0] == 1) {
                ScaleBox(*this, 30);
                parameters[1] += 0.25f;
                ObjectSetup::StartMotion(*this);
                if (collision) {
                    ClearTrail();
                    collision_limit = 0;
                    SetSequence(2);
                    channels.alpha = 255;
                    return;
                }
                if (FollowingOwner(*this) && !fighter->sequence && !fighter->frame) {
                    collision_limit = 0;
                    ClearTrail();
                    SetSequence(2);
                    channels.alpha = 255;
                    return;
                }
            }
            break;
        case 2:
            collision_limit = 0;
            speed.x = 0;
            speed.y = 0;
            scale.y = scale.x *= 0.98f;
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            break;
        case 3:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                scale.y = scale.x += 0.0125f;
                if (sequence_time >= 10) {
                    if (channels.alpha < 10) {
                        --lifetime;
                        return;
                    }
                    channels.alpha -= 10;
                } else {
                    channels.alpha += 25;
                }
            } else {
                --lifetime;
                return;
            }
            break;
        }
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        goto advanceProjectile;

    case 815:
        // Sequence 7 scales with the skill level. The spell in 853 uses
        // the same splash for a fixed sixty ticks.
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 4, 3) || RecastFrog(*this)) {
                --lifetime;
                return;
            }
            rotation.z += 16;
            vertical_speed -= 0.5f;
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            altitude += vertical_speed;
            Wind(*this);
            if (altitude <= GroundHeight() || collision) {
                FrogImpact(*this, 815, true);
                return;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            scale.x += 0.005f;
            scale.y += 0.005f;
            if (sequence_time >= 30 && !Fade(*this, 10)) {
                return;
            }
            altitude += 3;
            break;
        case 5:
            if (!action_data[0]) {
                FrogExpand(*this);
                if (collision && ++action_data[1] >= 4) {
                    collision = kNoContact;
                    action_data[1] = 0;
                }
                if (RecastFrog(*this)) {
                    FrogWithdraw(*this);
                }
                if (sequence_time >= fighter->skill_levels[1] * 4 + 40 ||
                    collision_limit <= 0) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 12) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 6:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                if (sequence_time >= 2) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 4) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
            }
            break;
        case 7:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                if (sequence_time >= FrogDuration(*this)) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 12) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
                if (channels.green >= 20) {
                    channels.green -= 20;
                    channels.red -= 20;
                }
            }
            goto advanceFrog;
        case 17:
        case 8:
        case 16:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                CheckCancel(0);
                if (sequence_time >= 6) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 12) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
                if (channels.green >= 20) {
                    channels.green -= 20;
                    channels.red -= 20;
                }
            }
            goto advanceFrog;
        case 9:
        case 12:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.9f;
            if (!Fade(*this, 30)) {
                return;
            }
            channels.red -= 30;
            channels.green -= 30;
            break;
        case 10:
        case 13:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            rotation.z += spin;
            action_values[0] *= 0.95f;
            action_values[1] += 0.1f;
            position.x += direction * speed.x;
            altitude += vertical_speed * 0.25f + action_values[1];
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (!Fade(*this, 6)) {
                return;
            }
            channels.green -= 6;
            channels.blue -= 6;
            break;
        case 11:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.85f;
            if (sequence_time >= 30) {
                if (channels.alpha >= 8) {
                    channels.alpha -= 8;
                    break;
                }
                --lifetime;
                return;
            }
            break;
        case 14:
            if (!FrogHoming(*this, 815)) {
                return;
            }
            break;
        case 15:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            rotation.z += spin;
            action_values[0] *= 0.95f;
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (!Fade(*this, 6)) {
                return;
            }
            position.x += direction * speed.x;
            altitude += vertical_speed;
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 816:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            rotation.z += 16;
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            if ((fighter->action == 525 || fighter->action == 526) &&
                !fighter->sequence && !fighter->frame) {
                --lifetime;
                return;
            }
            Wind(*this);
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time >= 20) {
                SplitSnake(*this);
                return;
            }
            position.x += direction * speed.x;
            altitude += vertical_speed;
            goto advanceProjectile;
        case 1:
            if (SpawnOnHit(0, 1, 3)) {
                --lifetime;
                return;
            }
            CheckGraze(SnakeGraze(*this));
            if (collision) {
                action_data[4] = 255;
                speed.x = 0;
                vertical_speed = 0;
                SetSequence(5);
                return;
            }
            parameters[1] += 0.75f;
            if (parameters[1] >= 40) {
                parameters[1] = 40;
            }
            if (((direction == 1 && position.x > opponent->position.x) ||
                 (direction == -1 && position.x < opponent->position.x)) && parameters[0] == 0) {
                if (parameters[3] == 1 && altitude < opponent->position.y + 100) {
                    TurnSnake(*this, -90);
                }
                if (parameters[3] == -1 && altitude > opponent->position.y + 100) {
                    TurnSnake(*this, 90);
                }
            }
            if (position.x > kStageWidth + 500 || position.x < -500 ||
                altitude > 1480 || altitude < -600) {
                --lifetime;
                return;
            }
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            position.x += direction * speed.x;
            altitude += vertical_speed;
            break;
        case 2:
            if (linked_parent) {
                if (linked_parent->sequence == 5) {
                    SetTrailAlpha(static_cast<unsigned char>(action_data[4]));
                    action_data[4] -= 20;
                    if (action_data[4] <= 0) {
                        action_data[4] = 0;
                    }
                    return;
                }
                SnakeTrail(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                return;
            }
            break;
        case 4:
            scale.x += action_values[0];
            action_values[0] -= 0.025f;
            if (action_values[0] <= 0.025f) {
                action_values[0] = 0.025f;
            }
            scale.y = scale.x;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.995f;
            if (sequence_time >= 10 && !Fade(*this, 10)) {
                return;
            }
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
            if (SpawnOnHit(0, 4, 3)) {
                --lifetime;
                return;
            }
            rotation.z += 16;
            speed.y -= 0.75f;
            if (position.x > kStageWidth + 100 || position.x < -100 || RecastEarth(*this)) {
                --lifetime;
                return;
            }
            Wind(*this);
            if (position.y <= GroundHeight()) {
                float args[] = {0, 0, 1, parameters[3]};
                Spawn(817, position.x, GroundHeight(), direction, 1, args, 4);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            position.y = GroundHeight();
            position.x += direction * (fighter->skill_levels[9] * 2.5f + 7.5f);
            if (RecastEarth(*this)) {
                --lifetime;
                return;
            }
            if (!sequence_time) {
                fighter->PlayCharacterSound(37);
            }
            if (sequence_time % 3 == 0) {
                RockSpray(*this);
            }
            if (direction == 1) {
                if (position.x <= opponent->position.x &&
                    opponent->position.x - position.x <= 200 + 150 * (parameters[3] > 0)) {
                    Erupt(*this);
                    return;
                }
            } else if (position.x >= opponent->position.x &&
                       opponent->position.x - position.x >= -200 - 150 * (parameters[3] > 0)) {
                Erupt(*this);
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                goto endGroundWave;
            }
            break;
        case 2:
            if (!Rock(*this, false)) {
                return;
            }
            break;
        case 4:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.5f;
            scale.y = scale.x += 0.025f;
            if (!Fade(*this, 10)) {
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 5:
        case 6:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.75f;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 7:
            if (!Rock(*this, true)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 4)) {
            --lifetime;
        }
        return;

    case 820:
        switch (sequence) {
        case 0:
        case 4:
            if (ShieldOwner(*this)) {
                MirrorAnchor(*this);
                if (fighter->attack_frame->unknown_a0[0] == 1) {
                    HoldPillar(*this);
                    NextSequence();
                    return;
                }
                Materialize(*this);
                ShieldTime(*this, false);
            } else {
                SetSequence(sequence + 3);
                HoldPillar(*this);
                return;
            }
            break;
        case 1:
        case 5:
            if (ShieldOwner(*this)) {
                MirrorAnchor(*this);
                ShieldTime(*this, false);
            } else {
                SetSequence(sequence + 2);
                return;
            }
            break;
        case 2:
        case 6:
            if (ShieldOwner(*this)) {
                MirrorAnchor(*this);
                if (fighter->sequence >= 2) {
                    NextSequence();
                    return;
                }
                ShieldTime(*this, false);
            } else {
                NextSequence();
                return;
            }
            break;
        case 3:
        case 7:
            Disperse(*this);
            ShieldTime(*this, true);
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 821:
        switch (sequence) {
        case 0:
            if (!Beam(*this)) {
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
            scale.y = linked_parent->scale.y;
            channels.alpha = linked_parent->channels.alpha;
            break;
        case 2:
            rotation.z += spin;
            action_values[0] *= 0.95f;
            scale.y = scale.x += 0.0005f;
            if (!Fade(*this, 4)) {
                return;
            }
            speed.x *= 0.995f;
            Move(*this);
            break;
        case 3:
            if (SpawnOnHit(0, 0, 0)) {
                SetSequence(6);
                HoldPillar(*this);
                return;
            }
            Materialize(*this);
            BeamTime(*this);
            break;
        case 4:
            HoldPillar(*this);
            if (SpawnOnHit(0, 0, 0)) {
                SetSequence(6);
                return;
            }
            BeamTime(*this);
            break;
        case 5:
            if (SpawnOnHit(0, 0, 0)) {
                SetSequence(6);
                return;
            }
            if (sequence_time >= 120) {
                NextSequence();
                return;
            }
            BeamTime(*this);
            break;
        case 6:
            Disperse(*this);
            BeamTime(*this);
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (!sequence) {
            SetRect(action_values[0], 0, 1280, 128);
        }
        if (Entered(*this, 5)) {
            fighter->PlayCharacterSound(42);
            float args[] = {0, 0, 0};
            Spawn(821, 640 - direction * 640, position.y + 100, direction, 1, args, 3);
        }
        return;

    case 822:
        switch (sequence) {
        case 0:
            if (DropOwner(*this)) {
                MirrorAnchor(*this);
                if (fighter->attack_frame->unknown_a0[0] == 1) {
                    HoldPillar(*this);
                    NextSequence();
                    return;
                }
                Materialize(*this);
                action_values[0] = 1;
                if (fighter->skill_levels[10] >= 2) {
                    action_values[0] = 2;
                }
                if (fighter->skill_levels[10] >= 4) {
                    action_values[0] = 3;
                }
                DropTime(*this);
            } else {
                SetSequence(3);
                HoldPillar(*this);
                return;
            }
            break;
        case 1:
            if (DropOwner(*this)) {
                MirrorAnchor(*this);
                ++action_data[1];
                DropTime(*this);
            } else {
                SetSequence(3);
                return;
            }
            break;
        case 2:
            DropTime(*this);
            if (!DropOwner(*this) || sequence_time >= 40) {
                SetSequence(3);
                return;
            }
            ++action_data[1];
            if (sequence_time >= 60) {
                SetSequence(3);
                return;
            }
            break;
        case 3:
            Disperse(*this);
            DropTime(*this);
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 4:
            speed.y -= gravity.y;
            CheckGraze(0);
            CheckCancel(0);
            if (!action_data[0]) {
                if (position.y <= GroundHeight() - parameters[1]) {
                    DropImpact(*this);
                }
            } else if (sequence_time >= 30 && !Fade(*this, 10)) {
                return;
            }
            Move(*this);
            break;
        case 5:
            parameters[1] *= 0.98f;
            ObjectSetup::StartMotion(*this);
            speed.y *= 0.25f;
            scale.y = scale.x += 0.025f;
            rotation.z += spin;
            action_values[0] *= 0.95f;
            if (!Fade(*this, 10)) {
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (EnteredFrame(*this, 1, 1)) {
            fighter->PlayCharacterSound(43);
            float args[] = {0, 0, 4, 1};
            Spawn(822, position.x + direction * 100, position.y + 600, direction, 1, args, 4);
        }
        return;

    case 825:
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                EndBubble(*this);
                return;
            }
            Materialize(*this);
            BubbleTime(*this);
            break;
        case 1:
            HalfWind(*this, true);
            HoldPillar(*this);
            if (fighter->IsHit()) {
                EndBubble(*this);
                return;
            }
            if (action_data[0]) {
                SetSequence(2);
                return;
            }
            BubbleTime(*this);
            break;
        case 2:
            scale.x *= 0.9f;
            scale.y += action_values[0];
            action_values[0] += 0.05f;
            BubbleTime(*this);
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 3:
        case 4:
        case 5:
            if (!Bubble(*this)) {
                return;
            }
            break;
        case 6:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.5f;
            scale.y = scale.x += 0.025f;
            if (!Fade(*this, 10)) {
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 7:
            if (sequence_time >= 2) {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            speed.y -= 0.5f;
            if (collision) {
                float args[3];
                BubbleFragments(*this, args, 4, 4, 3);
                --lifetime;
                return;
            }
            if (speed.y < 0 && position.y <= GroundHeight()) {
                position.y = GroundHeight();
                speed.x = 0;
                speed.y = 0;
                NextSequence();
                return;
            }
            HalfWind(*this, false);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            CreateBubble(*this);
        }
        if (sequence >= 3 && sequence <= 5 && !frame_time && frame == 1) {
            if (!BubbleRing(*this)) {
                return;
            }
        }
        if (Entered(*this, 10)) {
            --lifetime;
        }
        return;

    case 826:
        if (!action_data[0]) {
            switch (sequence) {
            case 0:
                if (!fighter->IsHit() && hp >= 0) {
                    Materialize(*this);
                    AssistTime(*this);
                } else {
                    action_data[0] = 1;
                    HoldPillar(*this);
                    return;
                }
                break;
            case 1:
                HoldPillar(*this);
                if (!fighter->IsHit() && hp >= 0) {
                    AssistTime(*this);
                } else {
                    action_data[0] = 1;
                    HoldPillar(*this);
                    return;
                }
                break;
            case 2:
                if (sequence_time % 8 == 0) {
                    fighter->PlayCharacterSound(53);
                }
                if (fighter->IsHit() || hp < 0) {
                    action_data[0] = 1;
                    HoldPillar(*this);
                    return;
                }
                speed.x -= 0.75f;
                if (speed.x < 1) {
                    speed.x = 1;
                }
                if (collision && ++action_data[1] >= 8) {
                    action_data[1] = 0;
                    collision = kNoContact;
                }
                if (sequence_time >= fighter->skill_levels[7] * 8 + 32) {
                    NextSequence();
                    return;
                }
                AssistTime(*this);
                break;
            case 3:
                speed.x = 0;
                if (frame == 2) {
                    width *= 0.9f;
                    scale.y += action_values[0];
                    action_values[0] += 0.05f;
                    if (!Fade(*this, 10)) {
                        return;
                    }
                }
                fighter->assist_durations[1] = 230 - fighter->skill_levels[7] * 20;
                fighter->assist_cooldowns[1] = fighter->assist_durations[1];
                break;
            case 4:
            case 5:
                if (sequence == 5) {
                    rotation.z += 22.5f;
                }
                if (!linked_parent) {
                    --lifetime;
                    return;
                }
                if (linked_parent->sequence <= 2) {
                    position.x = linked_parent->position.x +
                                 direction * linked_parent->attack_frame->effect_x;
                    position.y = linked_parent->position.y - linked_parent->attack_frame->effect_y;
                    break;
                }
                if (!Fade(*this, 30)) {
                    return;
                }
                break;
            }
            Move(*this);
            AdvanceLifetime(*this);
            if (EnteredFrame(*this, 1, 1)) {
                float args[] = {0, 0, 4};
                SpawnChild(826, position.x + direction * attack_frame->effect_x,
                           position.y - attack_frame->effect_y, direction, 1, args, 3);
            }
            if (Entered(*this, 1)) {
                speed.x = parameters[1];
                GroundSpray(*this);
            }
            if (Entered(*this, 2)) {
                speed.x *= 0.25f;
                if (speed.x < 1) {
                    speed.x = 1;
                }
            }
        } else {
            WithdrawAssist(*this);
        }
        return;

    case 827:
        if (!action_data[0]) {
            switch (sequence) {
            case 0:
            case 1:
                PinMask(*this);
                if (fighter->IsHit() || hp < 0) {
                    StopBurrow(*this);
                    return;
                }
                Materialize(*this);
                BurrowTime(*this);
                speed.y -= 1;
                if (speed.y < 0 && position.y <= GroundHeight()) {
                    fighter->PlayCharacterSound(54);
                    SetSequence(2);
                    return;
                }
                break;
            case 2:
                PinMask(*this);
                if (fighter->IsHit()) {
                    StopBurrow(*this);
                    return;
                }
                BurrowTime(*this);
                speed.y -= 1;
                if (position.y <= GroundHeight() - 200) {
                    SetSequence(3);
                    speed.y = 0;
                    position.y = GroundHeight() - 200;
                    return;
                }
                break;
            case 3:
                PinMask(*this);
                if (fighter->IsHit()) {
                    --lifetime;
                    return;
                }
                position.y = GroundHeight() - 200;
                BurrowTime(*this);
                if ((sequence_time >= parameters[0] ||
                     std::fabs(position.x - opponent->position.x) <= 100) && CanEmerge(*this)) {
                    Emerge(*this);
                    return;
                }
                if (sequence_time % 20 == 0) {
                    float args[] = {static_cast<float>(sequence_time), 0, 6};
                    Spawn(827, position.x, GroundHeight(), direction, -1, args, 3);
                }
                break;
            case 4:
            case 5:
            case 10:
                if (sequence == 5) {
                    BurrowTime(*this, true);
                } else {
                    BurrowTime(*this);
                }
                PinMask(*this);
                if ((sequence == 4 || sequence == 10) && !frame && speed.y < 0) {
                    NextFrame();
                }
                if (!action_data[1] && position.y > GroundHeight()) {
                    collision_limit = 3;
                    action_data[1] = 1;
                }
                CheckGraze(0);
                if (collision && ++action_data[4] >= 2) {
                    collision = AttackObject::kNoContact;
                    action_data[4] = 0;
                }
                if (action_data[1] >= 1) {
                    if (speed.y > 0) {
                        speed.y -= 1;
                    } else {
                        speed.y -= 0.35f;
                    }
                }
                if (speed.y < 0 && position.y < GroundHeight() - 200) {
                    --lifetime;
                    return;
                }
                if (sequence == 5) {
                    if (channels.alpha >= 10) {
                        channels.alpha -= 10;
                    } else {
                        --lifetime;
                        return;
                    }
                }
                break;
            case 6:
                SetHue(sequence_time * 12);
                scale.y = scale.x += 0.05f;
                rotation.z += 2;
                if (!action_data[1]) {
                    if (channels.alpha <= 245) {
                        channels.alpha += 10;
                    } else {
                        channels.alpha = 255;
                        action_data[1] = 1;
                    }
                } else if (!Fade(*this, 10)) {
                    return;
                }
                break;
            case 7:
                parameters[1] *= 0.95f;
                action_values[1] += 0.25f;
                ObjectSetup::StartMotion(*this);
                speed.y *= 0.2f;
                speed.y += action_values[1];
                rotation.z += spin;
                action_values[0] *= 0.995f;
                scale.y = scale.x += 0.02f;
                if (!Fade(*this, 6)) {
                    return;
                }
                break;
            case 8:
            case 9:
                rotation.z += action_values[0];
                speed.y -= 0.5f;
                if (speed.y < 0 && position.y <= GroundHeight()) {
                    speed.y *= -0.75f;
                }
                if (!Fade(*this, 6)) {
                    return;
                }
                break;
            case 11:
                if (linked_parent) {
                    if (linked_parent->sequence == 10 && !linked_parent->frame) {
                        parameters[0] += 10;
                        position.x = linked_parent->position.x +
                            direction * (Cos(-parameters[0]) * parameters[1]);
                        position.y = linked_parent->position.y +
                            Sin(-parameters[0]) * (parameters[1] * 0.25f) + 100;
                    } else if (!action_data[1]) {
                        speed.y = linked_parent->speed.y;
                        action_data[1] = 1;
                    }
                    if (action_data[1] == 1) {
                        speed.y -= 0.5f;
                        if (channels.alpha >= 10) {
                            channels.alpha -= 10;
                        } else {
                            --lifetime;
                            return;
                        }
                    }
                    if (Sin(-parameters[0]) > 0) {
                        layer = -1;
                    } else {
                        layer = 1;
                    }
                    // This sequence moves here and again at the shared end of the action.
                    Move(*this);
                } else {
                    --lifetime;
                    return;
                }
                break;
            }
            Move(*this);
            AdvanceLifetime(*this);
            if (Entered(*this, 11)) {
                SetSequence(5);
            }
        } else {
            WithdrawAssist(*this);
        }
        return;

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
            ObjectSetup::StartMotion(*this);
            speed.y *= 0.2f;
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0 && !FadeBeforeZero(*this, 5)) {
                return;
            }
            Move(*this);
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
            if (Entered(*this, 1)) {
                --lifetime;
            }
            if (Entered(*this, 2)) {
                --lifetime;
            }
            if (EnteredFrame(*this, 1, 3)) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = ObjectSetup::RandomStep(10, 0.1f) + 1;
                args[2] = 2;
                Spawn(848, position.x, position.y, direction, 1, args, 3);
            }
        }
        return;

    case 849:
        if (!sequence) {
            FollowOffset(*this, 109, 84);
            if (fighter->action != 500 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            FollowOffset(*this, 61, 232);
            if ((fighter->action != 520 && fighter->action != 521) || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            FollowOffset(*this, 61, 232);
            if (fighter->action != 606 || fighter->sequence != 1) {
                --lifetime;
                goto endCast;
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
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 850:
        if (collision == kClashCanceled || position.x > kStageWidth + 400 ||
            position.x < -400 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (sequence_time >= 15) {
                    SetTrail(991, 10, 10, 1, kBlendAdd);
                    action_data[0] = 1;
                    collision_limit = 1;
                    parameters[1] = 35;
                    ObjectSetup::StartMotion(*this);
                }
            } else if (sequence_time > 180 || collision) {
                Burst(*this, 850);
                return;
            }
            Move(*this);
            Wind(*this);
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Follow(*this);
            if (linked_parent->sequence) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x += 0.2f;
            scale.y *= 0.9f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.05f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 851:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action != 601 && fighter->action != 651) {
                SetSequence(2);
                channels.alpha = 255;
                return;
            }
            position.x = fighter->position.x + direction *
                (Cos(-parameters[0]) * parameters[1] + fighter->attack_frame->effect_x);
            position.y = fighter->position.y - fighter->attack_frame->effect_y +
                Sin(-parameters[0]) * parameters[1];
            rotation.z += action_values[0];
            if (!action_data[0]) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (++action_data[0] >= 10) {
                BurstWind(*this);
                return;
            }
            break;
        case 2:
            speed.x = 0;
            speed.y = 0;
            scale.y = scale.x *= 0.98f;
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += parameters[1];
            parameters[1] -= 0.05f;
            if (parameters[1] <= 0.01f) {
                parameters[1] = 0.01f;
            }
            if (sequence_time >= 2) {
                if (!Fade(*this, 15)) {
                    return;
                }
            } else {
                channels.alpha += 25;
            }
            break;
        case 4:
            if (!WindBlade(*this)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.85f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 6:
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 7:
            if (!WindMote(*this, 20)) {
                return;
            }
            break;
        }
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 852:
        switch (sequence) {
        case 0:
        case 1:
            RandomSpin(*this);
            if (!action_data[0]) {
                if (fighter->action != 602 || fighter->sequence > 2) {
                    action_data[0] = 1;
                    channels.alpha = 255;
                    return;
                }
                position.x = fighter->position.x + direction *
                    (Cos(-parameters[0]) * fighter->action_values[0] +
                     fighter->attack_frame->effect_x);
                position.y = fighter->position.y - fighter->attack_frame->effect_y +
                    Sin(-parameters[0]) * fighter->action_values[0];
                if (sequence_time % 5 == 0) {
                    float args[3];
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(10) + 10.0f;
                    args[2] = 3;
                    Spawn(852, position.x, position.y, direction, 1, args, 3);
                }
            } else {
                scale.y = scale.x *= 0.92f;
                if (!Fade(*this, 5)) {
                    return;
                }
            }
            break;
        case 2:
            WindLink(*this);
            if (action_data[0] >= 2) {
                collision_limit = 0;
                scale.y *= 0.95f;
                if (++action_data[0] >= 12 && !Fade(*this, 15)) {
                    return;
                }
            }
            break;
        case 3:
            if (!WindMote(*this, 10)) {
                return;
            }
            break;
        case 4:
            RandomSpin(*this);
            scale.y = scale.x *= 0.9f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence == 2) {
            SetRect(action_values[1], 0, action_values[0], 128);
        }
        return;

    case 853:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += 16;
            vertical_speed -= 0.5f;
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            altitude += vertical_speed;
            Wind(*this);
            if (altitude <= GroundHeight() || collision) {
                FrogImpact(*this, 853, false);
                return;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            scale.x += 0.005f;
            scale.y += 0.005f;
            if (sequence_time >= 30 && !Fade(*this, 10)) {
                return;
            }
            altitude += 1;
            break;
        case 5:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                if (collision && ++action_data[1] >= 4) {
                    collision = kNoContact;
                    action_data[1] = 0;
                }
                if (sequence_time >= 56 ||
                    collision_limit <= 0) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 12) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 6:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                if (sequence_time >= 2) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 4) {
                    action_data[0] = 2;
                    break;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
            }
            break;
        case 7:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                if (sequence_time >= 60) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 12) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
                if (channels.green >= 20) {
                    channels.green -= 20;
                    channels.red -= 20;
                }
            }
            break;
        case 8:
        case 16:
            if (!action_data[0]) {
                FrogExpand(*this);
                CheckGraze(0);
                CheckCancel(0);
                if (sequence_time >= 6) {
                    FrogWithdraw(*this);
                }
            } else if (action_data[0] == 1) {
                scale.y = scale.x -= 0.005f;
                if (sequence_time >= 12) {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
                if (channels.green >= 20) {
                    channels.green -= 20;
                    channels.red -= 20;
                }
            }
            break;
        case 9:
        case 12:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.9f;
            if (!Fade(*this, 30)) {
                return;
            }
            channels.red -= 30;
            channels.green -= 30;
            break;
        case 10:
        case 13:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            rotation.z += spin;
            action_values[0] *= 0.95f;
            action_values[1] += 0.1f;
            position.x += direction * speed.x;
            altitude += vertical_speed * 0.25f + action_values[1];
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (!Fade(*this, 6)) {
                return;
            }
            channels.green -= 6;
            channels.blue -= 6;
            break;
        case 11:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.85f;
            if (sequence_time >= 30) {
                if (channels.alpha >= 8) {
                    channels.alpha -= 8;
                    break;
                }
                --lifetime;
                return;
            }
            break;
        case 14:
            if (!FrogHoming(*this, 853)) {
                return;
            }
            break;
        case 15:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            rotation.z += spin;
            action_values[0] *= 0.95f;
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (!Fade(*this, 6)) {
                return;
            }
            position.x += direction * speed.x;
            altitude += vertical_speed;
            break;
        }
    // The two frog variants share the tick after the splash.
    advanceFrog:
        AdvanceLifetime(*this);
        return;

    case 854:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled) {
                --lifetime;
                return;
            }
            if (!frame_time && frame == 2) {
                PillarBox(*this);
            }
            if (!frame_time && frame == 6) {
                collision_limit = 0;
            }
            CheckGraze(0);
            break;
        case 1:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.25f;
            scale.y = scale.x += 0.025f;
            if (!Fade(*this, 10)) {
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 2:
            if (!PillarWave(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 855:
        switch (sequence) {
        case 0:
            if (!MovingPillar(*this)) {
                return;
            }
            break;
        case 1:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.5f;
            scale.y = scale.x += 0.025f;
            if (channels.alpha < 5) {
                --lifetime;
                return;
            }
            channels.alpha -= 5;
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 2:
            if (!MovingPillar(*this)) {
                return;
            }
            break;
        case 3:
            CheckGraze(0);
            ObjectSetup::StartMotion(*this);
            speed.y *= 0.1f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                position.y += speed.y;
                position.x += direction * speed.x;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        if (Entered(*this, 5)) {
            --lifetime;
        }
        return;

    case 856:
        switch (sequence) {
        case 0:
        case 1:
            RandomSpin(*this);
            if (!action_data[0]) {
                if (fighter->action == 606) {
                    if (fighter->sequence >= 3) {
                        SetSequence(2);
                        collision_limit = 0;
                        scale.y = scale.x += 0.5f;
                    }
                    scale.y = scale.x += 0.05f;
                    ScaleBox(*this, 35);
                    CheckGraze(0);
                    if (collision && ++action_data[1] >= 7) {
                        action_data[1] = 0;
                        collision = kNoContact;
                        collision_limit = 1;
                    }
                    if (sequence_time % 20 == 0) {
                        WindRipple(*this);
                    }
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    return;
                }
            } else {
                scale.y = scale.x *= 0.9f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 2:
            RandomSpin(*this);
            if (!action_data[0]) {
                WindRain(*this);
            } else {
                scale.y = scale.x *= 0.9f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 3:
            scale.y = scale.x += parameters[1];
            parameters[1] -= 0.05f;
            if (parameters[1] <= 0.01f) {
                parameters[1] = 0.01f;
            }
            if (sequence_time >= 2) {
                if (!Fade(*this, 15)) {
                    return;
                }
            } else {
                channels.alpha += 25;
            }
            break;
        case 4:
            if (!RainBlade(*this)) {
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.85f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 6:
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 7:
            if (!WindMote(*this, 20)) {
                return;
            }
            break;
        }
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 857:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                rotation.z += spin;
                action_values[0] += 0.5f;
                speed.y += 0.75f;
                scale.y = scale.x += 0.15f;
                if (sequence_time % 2 == 0) {
                    float args[3];
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(7) + 3.0f;
                    args[2] = 1;
                    Spawn(857, position.x, position.y, direction, 1, args, 3);
                }
                if (position.y >= 960) {
                    float args[] = {0, 0, 2};
                    Spawn(857, 640, 900, direction, 1, args, 3);
                    fighter->PlayCharacterSound(112);
                    --lifetime;
                    return;
                }
            } else {
                scale.x *= 0.95f;
                scale.y *= 0.95f;
                speed.y *= 0.95f;
                if (!Fade(*this, 8)) {
                    return;
                }
            }
            break;
        case 1:
            if (!WindMote(*this, 10)) {
                return;
            }
            break;
        case 2:
            if (!action_data[0]) {
                if (fighter->action != 607) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->sequence >= 3) {
                    fighter->PlayCharacterSound(113);
                    collision = kNoContact;
                    collision_limit = 1;
                    action_data[0] = 1;
                    NextSequence();
                    return;
                }
                if (channels.alpha >= 225) {
                    channels.alpha = 255;
                    collision_limit = 99;
                    sequence_time = 0;
                } else {
                    channels.alpha += 30;
                }
                scale.x += 0.01f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                if (collision_limit > 0) {
                    CheckGraze(0);
                    CheckCancel(0);
                    if (collision && ++action_data[1] >= 4) {
                        action_data[1] = 0;
                        collision = kNoContact;
                    }
                    if (sequence_time % 90 == 0) {
                        SkyLayer(*this, 6);
                    }
                    if (sequence_time % 120 == 0) {
                        SkyLayer(*this, 7);
                    }
                }
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.98f;
                if (!Fade(*this, 12)) {
                    return;
                }
            }
            break;
        case 3:
            if (sequence_time >= 4) {
                collision_limit = 0;
            }
            scale.y = scale.x *= 0.98f;
            if (!Fade(*this, 12)) {
                return;
            }
            break;
        case 4:
            if (!SkyPulse(*this, false)) {
                return;
            }
            break;
        case 5:
            if (!SkyPulse(*this, true)) {
                return;
            }
            break;
        case 6:
        case 7:
            if (linked_parent) {
                if (linked_parent->action_data[0]) {
                    action_data[0] = 1;
                }
            } else {
                action_data[0] = 10;
            }
            scale.y = scale.x += 0.005f;
            rotation.z -= parameters[1];
            if (!action_data[0]) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (++action_data[0] >= 10) {
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 860:
        switch (sequence) {
        case 0:
            action_values[0] += parameters[1];
            SetHue(sequence_time * 2);
            if (!action_data[0]) {
                RayHead(*this);
            }
            if (action_data[0] <= 1) {
                if (fighter->action != 610) {
                    action_data[0] = 2;
                } else if (fighter->sequence == 3 && fighter->frame >= 10) {
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.92f;
                if (!Fade(*this, 5)) {
                    return;
                }
            }
            break;
        case 1:
            SetHue(static_cast<int>(parameters[3]) + sequence_time * 2);
            if (!WindMote(*this, 10)) {
                return;
            }
            break;
        case 2:
            SetHue(sequence_time * 2);
            if (action_data[0] <= 1 && ReleasedRay(*this)) {
                float args[] = {parameters[0], 0, 3, static_cast<float>(sequence_time * 2)};
                Spawn(860, position.x, position.y, direction, 1, args, 4);
                --lifetime;
                return;
            }
            if (linked_parent) {
                action_values[0] = linked_parent->action_values[0];
                if (linked_parent->action_data[0] == 2 && action_data[0] <= 1) {
                    action_data[0] = 2;
                }
            } else {
                action_data[0] = 2;
                collision_limit = 0;
            }
            if (action_data[0] >= 2) {
                collision_limit = 0;
                scale.y *= 0.95f;
                ++action_data[0];
                if (!Fade(*this, 15)) {
                    return;
                }
            }
            break;
        case 3:
            if (!RayBody(*this, false)) {
                return;
            }
            break;
        case 4:
            SetHue(static_cast<int>(parameters[3] + action_data[2]));
            action_data[2] += 2;
            if (!RayBody(*this, true)) {
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence == 2) {
            SetRect(action_values[1], 0, action_values[0], 32);
        }
        if (sequence == 3 || sequence == 4) {
            SetRect(action_values[1], 0, action_values[0], 128);
        }
        return;

    case 861:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (!frame && sequence < 4) {
            if (!action_data[0]) {
                rotation.z += 12;
                parameters[1] -= 0.1f;
                if (parameters[1] <= 0) {
                    action_data[0] = 1;
                    parameters[1] = 0;
                }
                parameters[0] += 1;
                ObjectSetup::StartMotion(*this);
            }
            if (action_data[0] == 1) {
                rotation.z += 12;
                parameters[1] += 0.5f;
                parameters[0] += 1;
                ObjectSetup::StartMotion(*this);
            }
            if (Outside(*this)) {
                --lifetime;
                return;
            }
            if (frame_time > 240 || collision) {
                --lifetime;
            }
            Move(*this);
        }
        if (frame == 1 && sequence < 4) {
            if (channels.alpha <= 20) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.98f;
            channels.alpha -= 20;
        }
        if (sequence == 4) {
            if (fighter->action == 610 && fighter->sequence <= 1) {
                FollowOffset(*this, 28, 185);
                scale.y = scale.x = ObjectSetup::RandomStep(20, 0.01f) + 0.9f;
            } else {
                if (channels.alpha <= 20) {
                    --lifetime;
                    return;
                }
                scale.y = scale.x *= 0.85f;
                channels.alpha -= 20;
            }
        }
        if (sequence == 5) {
            if (fighter->action == 610 && fighter->sequence <= 1 && sequence_time < 40) {
                FollowOffset(*this, 28, 185);
                ExtendGlow(*this);
                if (channels.alpha > 192) {
                    channels.alpha -= 10;
                    channels.red -= 10;
                    channels.green -= 10;
                }
            } else {
                ExtendGlow(*this);
                if (!FadeBeforeZero(*this, 10)) {
                    return;
                }
            }
        }
        AdvanceLifetime(*this);
        return;

    case 863:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 1) {
            rotation.z += 8;
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            if (sequence_time % 5 == 0) {
                float args[] = {0, 0, 6, 0};
                SpawnChild(863, position.x, position.y, direction, -1, args, 4);
            }
            if (!sequence) {
                speed.y -= 0.5f;
            }
            if (position.y <= GroundHeight()) {
                SetSequence(2);
                speed.x = 0;
                speed.y = 0;
                position.y = 0;
                CreateEffect(127, position.x, position.y, direction, -1);
                CreateEffect(127, position.x, position.y, -direction, -1);
                float args[] = {0, 0, 4, 0};
                Spawn(863, position.x, position.y, direction, 1, args, 3);
                fighter->PlayCharacterSound(8);
                return;
            }
            Move(*this);
        }
        if (sequence == 2) {
            GroundColumns(*this);
            if (sequence_time >= 60) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (!frame) {
                RecoverGraze(*this);
                if (collision && ++action_data[2] > 10) {
                    action_data[2] = 0;
                    collision = kNoContact;
                }
                scale.x = 1 + sequence_time % 2 * 0.1f;
                scale.y = 1 + sequence_time % 2 * 0.1f;
            }
            if (frame == 1) {
                scale.x *= 1.05f;
                scale.y *= 1.05f;
                if (channels.alpha < 30) {
                    --lifetime;
                    return;
                }
                if (sequence_time > 10) {
                    channels.alpha -= 30;
                }
            }
        }
        if (sequence == 4) {
            scale.y = scale.x += action_values[0];
            action_values[0] -= 0.15f;
            if (action_values[0] <= 0.05f) {
                action_values[0] = 0.05f;
            }
            if (!Fade(*this, 5)) {
                return;
            }
            channels.red -= 5;
            channels.green -= 5;
        }
        if (sequence == 5) {
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 1.25f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            Move(*this);
            scale.x += 0.01f;
            scale.y += 0.01f;
            if (channels.alpha < 10) {
                --lifetime;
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
            scale.x += 0.3f;
            scale.y += 0.3f;
            if (!Fade(*this, 30)) {
                return;
            }
            channels.red -= 30;
            channels.green -= 30;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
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
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            rotation.z += 16;
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y < -400 || position.y > 960) {
                --lifetime;
                return;
            }
            if (SplitStorySnake(*this)) {
                return;
            }
            Move(*this);
            break;
        case 1:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            parameters[1] += 0.75f;
            if (parameters[1] >= 40) {
                parameters[1] = 40;
            }
            TurnTowardOpponent(0, action_values[0], 100);
            if (position.x > kStageWidth + 500 || position.x < -500 ||
                position.y > 1480 || position.y < -600) {
                --lifetime;
                return;
            }
            rotation.z = parameters[0];
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 2:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            SnakeTrail(*this);
            break;
        case 3:
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                return;
            }
            break;
        case 4:
            scale.x += action_values[0];
            action_values[0] -= 0.025f;
            if (action_values[0] <= 0.025f) {
                action_values[0] = 0.025f;
            }
            scale.y = scale.x;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                return;
            }
            break;
        }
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
            if (fighter->IsHit() || hp < 0) {
                --lifetime;
                return;
            }
            rotation.z += 16;
            if (direction * speed.x > 0 && position.x > kStageWidth) {
                speed.x = -speed.x;
            }
            if (direction * speed.x < 0 && position.x < 0) {
                speed.x = -speed.x;
            }
            speed.y -= 0.1f;
            if (speed.y < 0 && position.y + speed.y <= GroundHeight()) {
                GroundBurst(*this, false);
                return;
            }
            Move(*this);
            break;
        case 2:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            speed.y -= 0.75f;
            if (collision) {
                ScatterStones(*this, false);
                return;
            }
            if (speed.y < 0 && position.y + speed.y <= GroundHeight()) {
                ScatterStones(*this, true);
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 4:
            rotation.z += spin;
            action_values[0] *= 0.995f;
            speed.y -= 0.5f;
            scale.y = scale.x += 0.025f;
            if (!Fade(*this, 10)) {
                return;
            }
            position.y += speed.y;
            position.x += direction * speed.x;
            break;
        case 5:
            if (fighter->IsHit() || hp < 0) {
                --lifetime;
                return;
            }
            if (std::fabs(opponent->position.y - position.y) <= 100 &&
                std::fabs(opponent->position.x - position.x) <= 75) {
                GroundBurst(*this, true);
                return;
            }
            if (sequence_time >= action_data[0]) {
                LaunchStone(*this);
                return;
            }
            break;
        case 6: {
            if (fighter->IsHit() || hp < 0) {
                --lifetime;
                return;
            }
            speed.y -= 0.35f;
            if (speed.y < 0 && position.y + speed.y <= GroundHeight()) {
                speed.x = 0;
                speed.y = 0;
                position.y = GroundHeight();
                SetSequence(5);
                action_data[0] = static_cast<short>(RandomRange(20) + 20);
                return;
            }
            const float& vx = speed.x;
            if (direction * vx > 0 && position.x > kStageWidth) {
                direction = -direction;
            }
            if (direction * vx < 0 && position.x < 0) {
                direction = -direction;
            }
            Move(*this);
            break;
        }
        case 7:
            CheckGraze(0);
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 4)) {
            --lifetime;
        }
        if (Entered(*this, 8)) {
            --lifetime;
        }
        return;

    case 950:
        if (!fighter->grayscale_time) {
            ignore_time_stop = 0;
        }
        if (!action_data[0]) {
            rotation.z = -fighter->wind_angle;
            channels.alpha = static_cast<unsigned char>(fighter->wind_speed / 12.5f * 255);
            if ((fighter->action == 214 || fighter->action == 200 || fighter->action == 201) &&
                !fighter->sequence) {
                action_data[0] = 1;
                return;
            }
        } else if (!Fade(*this, 10)) {
            return;
        }
        AdvanceLifetime(*this);
        action_values[0] -= 10;
        SetUV(action_values[0], 0);
        return;

    case 970:
        switch (sequence) {
        case 0:
        case 1:
            if (!StoryDust(*this)) {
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
        switch (sequence) {
        case 0:
            if (position.y < 1300) {
                fighter->unknown_86c[1] = 1;
            }
            if (position.y <= 0) {
                scale.y = scale.x += 0.2f;
                fighter->unknown_86c[2] = 1;
                if (++action_data[0] >= 10) {
                    --lifetime;
                    return;
                }
            } else {
                position.y -= 30;
            }
            break;
        case 1:
            if (channels.alpha <= 250) {
                channels.alpha += 5;
            } else {
                channels.alpha = 255;
            }
            if (fighter->unknown_86c[2]) {
                --lifetime;
                return;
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

    case 989:
        if (fighter->action < 300) {
            --lifetime;
            return;
        }
        if (fighter->hit_stop > 0) {
            return;
        }
        if (sequence == 0 && !ChargeGlow(*this)) {
            return;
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
        switch (sequence) {
        case 1:
            if (!fighter->unknown_8ae) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                if (channels.alpha >= 8) {
                    channels.alpha -= 8;
                    break;
                }
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 996: {
        // The two assist gauges alternate between ready and charging.
        float bar_width;
        switch (sequence) {
        case 1:
            render_mode = fighter->assist_cooldowns[0] > 0 ? kGrayscale : kNormal;
            PlaceHud(*this, 56, 376);
            HideWhileSliding(*this);
            break;
        case 2:
            render_mode = fighter->assist_cooldowns[1] > 0 ? kGrayscale : kNormal;
            PlaceHud(*this, 152, 375);
            HideWhileSliding(*this);
            break;
        case 3:
            if (!AssistBar(*this, 0, 3, false, bar_width)) {
                return;
            }
            break;
        case 4:
            if (!AssistBar(*this, 0, 3, true, bar_width)) {
                return;
            }
            break;
        case 5:
            if (!AssistBar(*this, 1, 5, false, bar_width)) {
                return;
            }
            break;
        case 6:
            if (!AssistBar(*this, 1, 5, true, bar_width)) {
                return;
            }
            break;
        case 7:
            if (g_InfoManager->slide_time) {
                channels.alpha = 0;
            } else {
                channels.alpha = fighter->assist_cooldowns[0] > 0 ? 255 : 0;
            }
            PlaceHud(*this, 82, 422);
            break;
        case 8:
            channels.alpha = fighter->assist_cooldowns[1] > 0 ? 255 : 0;
            PlaceHud(*this, 177, 422);
            break;
        }
        AdvanceLifetime(*this);
        switch (sequence) {
        case 3:
        case 4:
        case 5:
        case 6:
            SetRect(0, 0, action_values[1], 4);
            break;
        }
        return;
    }

    case 998:
        if (!sequence) {
            rotation.z += 5;
        } else {
            rotation.z -= 5;
        }
        if (!action_data[0]) {
            if (fighter->action > 153 && fighter->action < 158) {
                FollowOffset(*this, 57, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                FollowOffset(*this, 57, 94);
            }
            if (fighter->action == 158) {
                FollowOffset(*this, 57, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                action_data[0] = 1;
                if (!sequence) {
                    fighter->guard_effect_active = 0;
                }
            }
        } else if (!Fade(*this, 10)) {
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
