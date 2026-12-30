#include "fighters/sakuya.h"
#include "fighters/sakuya_object_motion.h"
#include "fighters/sakuya_object_skills.h"
#include "fighters/sakuya_object_spells.h"
#include "fighters/sakuya_object_story.h"

void SakuyaObject::Update() {
    using namespace sakuya_objects;
    // Keep a common reference to the ring arguments for 816 and 862.
    // The reference order also controls x87 evaluation of position updates.
    const float& lateral = speed.x;
    float* const& ring_params = parameters;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 2) {
            if (frame == 0 && SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (frame <= 1) {
                StartMotion(*this);
            } else {
                speed.y -= 0.5f;
            }
            parameters[1] += 0.5f;
            if (frame == 0) {
                if (collision == kGrazed || collision == kBlocked ||
                    collision == kClashLost || collision == kClashWon) {
                    fighter->PlayCharacterSound(3);
                    SetFrame(2);
                    Rebound(*this, 0.1f, 5);
                    return;
                }
                if (collision) {
                    NextFrame();
                    return;
                }
            }
            if (frame == 1) {
                if (!Fade(*this, 15)) {
                    return;
                }
            }
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3 || sequence == 7) {
            if (!FollowFrame(*this, 0)) {
                --lifetime;
                return;
            }
        }
        if (sequence >= 4 && sequence <= 6) {
            if (frame < 2 && SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            StartTrail(*this, 5);
            if (frame < 2) {
                if (collision == kBlocked || collision == kClashLost || collision == kClashWon) {
                    fighter->PlayCharacterSound(3);
                    SetFrame(2);
                    ClearTrail();
                    Rebound(*this, 0.1f, 5);
                }
            }
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
        }
        MoveAndFinish(*this, 2);
        return;

    case 801:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            if (frame < 2 && SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            StartTrail(*this, 10);
            if (frame < 2) {
                CheckGraze(10);
                if (Deflected(*this)) {
                    collision_limit = 0;
                    SetFrame(2);
                    fighter->PlayCharacterSound(3);
                    sequence_time = 0;
                    ClearTrail();
                    speed.x = -speed.x * 0.5f;
                    speed.y = RandomStep(30, 0.1f) + 5;
                    return;
                }
            }
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!FollowFrame(*this, 0)) {
                --lifetime;
                return;
            }
            break;
        }
        MoveAndFinish(*this, 2);
        return;

    case 802:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            StartTrail(*this, 10);
            if (frame <= 2 && SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (frame < 3) {
                CheckGraze(5);
                if (Deflected(*this)) {
                    collision_limit = 0;
                    SetFrame(4);
                    fighter->PlayCharacterSound(3);
                    ClearTrail();
                    Rebound(*this, 0.05f, 5);
                }
                if (frame == 0 || frame == 2) {
                    StartMotion(*this);
                }
                if (frame == 1) {
                    SetVelocity(parameters[0], parameters[1] * 0.05f);
                }
            }
            if (frame == 4 && !Fall(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!FollowFrame(*this, 2)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this, lateral);
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredFrame(*this, 3)) {
            --lifetime;
        }
        if (sequence <= 2 && EnteredFrame(*this, 2)) {
            SetTrail(994, 4, 10, 2, kBlendAdd);
            AddLayer(*this, 802, 3);
        }
        return;

    case 803:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
            if (frame == 0 && SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            StartTrail(*this, 10);
            if (frame == 0) {
                if (!Reflected(*this)) {
                    if (collision_limit <= 0) {
                        if (!FadeTrail(*this)) {
                            --lifetime;
                            return;
                        }
                    } else if (sequence == 0 && speed.y < 0 && position.y <= GroundHeight()) {
                        Bounce(*this, false);
                    }
                } else {
                    ReverseFlight(*this, false);
                    return;
                }
            }
            if (!BounceDown(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            direction = linked_parent->direction;
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            rotation.z = linked_parent->rotation.z;
            if (linked_parent->frame > 0 || linked_parent->collision_limit <= 0) {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
        case 4:
            if (frame == 0 && SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            StartTrail(*this, 10);
            if (frame == 0) {
                if (!Reflected(*this)) {
                    if (collision_limit <= 0) {
                        if (!FadeTrail(*this)) {
                            --lifetime;
                            return;
                        }
                    } else if (sequence == 3) {
                        if (direction * speed.x > 0 && position.x >= g_Camera.right) {
                            Bounce(*this, true);
                        }
                        if (direction * speed.x < 0 && position.x <= g_Camera.left) {
                            Bounce(*this, true);
                        }
                    }
                } else {
                    ReverseFlight(*this, true);
                    return;
                }
            }
            if (!BounceDown(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 804:
        if (collision == kClashCanceled || (OwnerHit(*this) && sequence == 0)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 0)) {
            collision_limit = 1;
            action_data[0] = 0;
        }
        if (sequence == 0) {
            if (frame == 0) {
                rotation.z -= 30;
                parameters[1] -= 2.5f;
                if (parameters[1] < 0) {
                    parameters[1] = 0;
                }
            }
            if (frame == 1) {
                if (!frame_time) {
                    SetTrail(994, 6, 20, 1, kBlendAdd);
                    TurnTowardOpponent(0, 180, 100);
                }
                parameters[1] += 2.5f;
                rotation.z = parameters[0];
                StartMotion(*this);
                FinishHit(*this, true);
            }
            StartMotion(*this);
            Move(*this, lateral);
            if (frame == 1) {
                NewTrail(*this, 804, 2);
            }
        }
        if (sequence == 1) {
            scale.x += 0.1f;
            scale.y *= 0.65f;
            StartMotion(*this);
            Move(*this);
        }
        if (position.x > kStageWidth + 400 || position.x < -400 ||
            position.y > 960 || position.y < -120) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 805:
        if (collision == kClashCanceled || (OwnerHit(*this) && frame < 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 0)) {
            collision_limit = 1;
            action_data[0] = 25;
            action_data[1] = 0;
        }
        if (sequence == 0) {
            action_data[1] += action_data[0];
            action_data[0] -= 5;
            if (action_data[0] < 0) {
                action_data[0] = 0;
            }
            position.x = fighter->position.x + Cos(parameters[0]) * action_data[1] * direction;
            position.y = fighter->position.y - action_data[1] * Sin(parameters[0]) + 130;
            if (fighter->action == 540 && fighter->sequence == 2) {
                NextSequence();
                SetTrail(994, 6, 10, 1, kBlendAdd);
            }
            if (fighter->action != 540) {
                SetSequence(2);
            }
            NewTrail(*this, 805, 3);
        }
        if (sequence == 1) {
            StartMotion(*this);
            parameters[1] += 1;
            Move(*this, lateral);
            NewTrail(*this, 805, 3);
            FinishHit(*this, false);
        }
        if (sequence == 2) {
            ClearTrail();
            if (channels.alpha <= 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
        }
        if (OffStage(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 810:
        if (sequence <= 1) {
            // The inner test here also uses this object's sequence. The two
            // orbiting layers below test the owner's sequence instead.
            if (fighter->action >= 500 && fighter->action <= 503 && sequence <= 2) {
                position.x = fighter->position.x + direction * fighter->speed.x;
                position.y = fighter->position.y + fighter->speed.y;
            } else if (!Fade(*this, 20)) {
                return;
            }
            rotation.z += 10;
        }
        if (sequence == 2 && !OrbitLayer(*this, 40)) {
            --lifetime;
            return;
        }
        if (sequence == 3 && !OrbitLayer(*this, 20)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 811: {
        const Vec2& location = position;
        if (collision == kClashCanceled || OutsideWide(*this)) {
            --lifetime;
            return;
        }
        if (sequence <= 2 && frame < 2 && SpawnOnHit(0, 0, 3)) {
            --lifetime;
            return;
        }
        if (sequence == 0 || sequence == 1 || sequence == 2) {
            if (frame == 0) {
                if (!Reflected(*this)) {
                    if (collision_limit <= 0) {
                        action_values[1] -= 20;
                        channels.alpha = static_cast<unsigned char>(static_cast<int>(action_values[1]));
                        if (action_values[1] < 0) {
                            --lifetime;
                            return;
                        }
                    } else if (sequence < 2) {
                        if (direction * speed.x > 0 && position.x >= g_Camera.right) {
                            Ricochet(*this, true);
                        }
                        if (direction * speed.x < 0 && position.x <= g_Camera.left) {
                            Ricochet(*this, true);
                        }
                        if (speed.y > 0 && position.y >= g_Camera.top) {
                            Ricochet(*this, false);
                        }
                    }
                } else {
                    DeflectSkill(*this, 0.5f);
                    return;
                }
            }
            if (!BounceDown(*this, location)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowAngle(*this);
            if (linked_parent->collision_limit <= 0) {
                if (channels.alpha < 20) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 20;
            }
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }

    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (Entered(*this, 0)) {
            SetTrail(994, 6, 30, 2, kBlendAdd);
        }
        if (sequence == 0) {
            if (frame == 0) {
                if (SpawnOnHit(0, 2, 2)) {
                    --lifetime;
                    return;
                }
                StartMotion(*this);
                CheckGraze(10);
                if (Blocked(*this)) {
                    ClearTrail();
                    DeflectSkill(*this, 0.25f);
                    return;
                }
            } else {
                speed.y -= 0.35f;
                rotation.z -= 30;
                if (!Dim(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 1) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowAngle(*this);
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 813:
        if (sequence <= 5) {
            speed.y -= 0.1f;
            MoveVerticalFirst(*this);
            Tumble(*this);
            if (!Dim(*this, 8)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 6 || sequence == 7) {
            speed.x *= 0.9f;
            MoveVerticalFirst(*this);
            if (frame > 0 && !Fade(*this, 10)) {
                return;
            }
        }
        if (sequence == 8) {
            action_values[0] -= 0.2f;
            if (action_values[0] < 0.001f) {
                action_values[0] = 0.01f;
            }
            scale.y = scale.x += action_values[0];
            if (sequence_time >= 5 && !Fade(*this, 10)) {
                return;
            }
        }
        if (sequence == 9 || sequence == 10) {
            speed.x *= 0.9f;
            MoveVerticalFirst(*this);
            if (!Dim(*this, 20)) {
                --lifetime;
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 815: {
        float& vertical = speed.y;
        float& height = position.y;

        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            rotation.z -= 27;
            if (frame <= 1) {
                AdvanceClockHand(*this);
            }
            if (frame == 1 && !HoldClock(*this)) {
                return;
            }
            if (frame == 2 || frame == 3) {
                if (EnteredFrame(*this, 2)) {
                    ScatterHand(*this);
                }
                vertical -= 0.35f;
                rotation.z += 10;
                position.x += direction * speed.x;
                height += vertical;
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            rotation.z -= 30;
            action_values[0] += 15;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            ClockSpark(*this);
            if (linked_parent->frame != 1) {
                --lifetime;
                return;
            }
            break;
        case 2:
            StretchClock(*this);
            if (sequence_time <= 3) {
                scale.y += 0.5f;
            } else {
                scale.y *= 0.9f;
            }
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
        case 4:
            StretchClock(*this);
            scale.y = scale.x;
            ObjectMotion::Accumulate(rotation.z, parameters[1]);
            parameters[1] *= 0.95f;
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            rotation.z -= 30;
            scale.y = scale.x += 0.25f;
            if (channels.alpha >= 45) {
                channels.alpha -= 45;
                channels.blue -= 45;
                channels.green -= 45;
                break;
            }
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;
    }

    case 816:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 2 && frame < 2 && SpawnOnHit(1, 3, 5)) {
            --lifetime;
            return;
        }
        if (sequence == 0 || sequence == 1 || sequence == 2) {
            if (EnteredFrame(*this, 0)) {
                SetTrail(994, 6, 40, 2, kBlendAdd);
            }
            if (frame == 0) {
                if (CheckGraze(15)) {
                    collision_limit = 0;
                }
                if (fighter->skill_levels[5] <= 1 && collision) {
                    collision_limit = 0;
                }
                if (Reflected(*this) && collision_limit <= 0) {
                    EndRicochet(*this, false);
                    return;
                }
                if (collision_limit <= 0 || LeftTable(*this, -200)) {
                    if (!FadeTrail(*this)) {
                        --lifetime;
                        return;
                    }
                } else if (sequence <= 2 && collision_limit > 1) {
                    CheckEdges(*this);
                }
            }
            if (!BounceDown(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3 || sequence == 7) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowMovingParent(*this);
            rotation.z = linked_parent->rotation.z;
            if (linked_parent->collision_limit <= 0) {
                if (channels.alpha < 20) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 20;
            }
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
            if (sequence == 3 && linked_parent->sequence == 6) {
                SetSequence(7);
                return;
            }
        }
        if (sequence == 4 || sequence == 5 || sequence == 6) {
            if (frame < 2 && SpawnOnHit(1, 3, 5)) {
                --lifetime;
                return;
            }
            if (frame == 0) {
                if (CheckGraze(15)) {
                    collision_limit = 0;
                }
                if (Reflected(*this)) {
                    if (collision == kGrazed || collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (collision == kClashWon) {
                        collision = kNoContact;
                    }
                    if (collision && ++action_data[4] >= 0) {
                        action_data[4] = 0;
                        collision = kNoContact;
                    }
                    if (collision_limit <= 0) {
                        EndRicochet(*this, true);
                        return;
                    }
                }
                if (collision == kHitContact && ++action_data[4] >= 1) {
                    action_data[4] = 0;
                    collision = kNoContact;
                }
                if (collision_limit <= 0 || LeftTable(*this, -600)) {
                    if (!FadeTrail(*this)) {
                        --lifetime;
                        return;
                    }
                } else if (sequence == 4 || sequence == 5) {
                    if (direction * speed.x > 0 && position.x >= g_Camera.right) {
                        Redirect(*this, true);
                        return;
                    }
                    if (direction * speed.x < 0 && position.x <= g_Camera.left) {
                        Redirect(*this, true);
                        return;
                    }
                    if (speed.y > 0 && position.y >= g_Camera.top) {
                        Redirect(*this, false);
                        return;
                    }
                    if (speed.y < 0 && position.y <= g_Camera.bottom) {
                        Redirect(*this, false);
                        return;
                    }
                } else if (sequence_time % 3 == 0) {
                    RicochetSpark(*this);
                }
            }
            if (!BounceDown(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 8) {
            scale.y = scale.x += ring_params[1];
            ring_params[1] *= 0.95f;
            if (!Dim(*this, 8)) {
                --lifetime;
                return;
            }
            channels.green -= 8;
            channels.red -= 8;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            if (frame < 2 && SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (EnteredFrame(*this, 2)) {
                SetTrail(994, 4, 10, 2, kBlendAdd);
                AddLayer(*this, 817, 3);
            }
            if (frame < 3) {
                if (Deflected(*this)) {
                    collision_limit = 0;
                    fighter->PlayCharacterSound(3);
                    SetFrame(4);
                    ClearTrail();
                    Rebound(*this, 0.05f, 5);
                }
                if (frame == 0 || frame == 2) {
                    StartMotion(*this);
                }
                if (frame == 1) {
                    render_mode = kGrayscale;
                    speed.y = speed.x = 0;
                    if (ReleaseAtFrame(*this, 545) || ReleaseAtFrame(*this, 546) ||
                        ReleaseAtFrame(*this, 547) || ReleaseAtFrame(*this, 548)) {
                        if (render_mode == kGrayscale) {
                            render_mode = kNormal;
                        }
                        NextFrame();
                        return;
                    }
                }
            }
            if (frame == 4 && !Fall(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!FollowFlight(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        MoveAndFinish(*this, 3);
        return;

    case 818:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (frame < 2 && SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            if (frame == 0) {
                StartMotion(*this);
            }
            if (frame == 1) {
                if (fighter->time_stop <= 0) {
                    NextFrame();
                    ignore_time_stop = 0;
                    SetTrail(994, 4, 10, 2, kBlendAdd);
                    AddLayer(*this, 818, 1);
                    return;
                }
                SetVelocity(parameters[0], 0);
            }
            if (frame == 2) {
                if (!Deflected(*this)) {
                    if (collision) {
                        NextFrame();
                        ClearTrail();
                        return;
                    }
                    StartMotion(*this);
                } else {
                    collision_limit = 0;
                    SetFrame(4);
                    fighter->PlayCharacterSound(3);
                    ClearTrail();
                    Rebound(*this, 0.05f, 5);
                    return;
                }
            }
            if (frame == 3) {
                speed.y = speed.x = 0;
                if (sequence_time >= 20) {
                    --lifetime;
                    return;
                }
            }
            if (frame == 4) {
                rotation.z -= 5;
                speed.y -= 0.5f;
                if (!Dim(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (!FollowFlight(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x -= 0.15f;
            if (scale.x < 1) {
                scale.x = 1;
            }
            scale.y = scale.x;
            if (sequence_time >= 20) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (position.x > kStageWidth + 300 || position.x < -300 ||
            position.y > 1200 || position.y < -300) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
            --lifetime;
            return;
        }
        if (EnteredFrame(*this, 3)) {
            --lifetime;
        }
        return;

    case 820:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z -= 30;
            if (frame == 0) {
                if (SpawnOnHit(0, 0, 5)) {
                    --fighter->orbit_count;
                    --lifetime;
                    return;
                }
                FollowOrbit(*this);
                if (fighter->attack_frame->unknown_a0[0] == 4) {
                    LaunchOrbit(*this, 7, 30);
                    return;
                }
                if (parameters[3] == fighter->orbit_count && fighter->release_orbit) {
                    if (fighter->attack_frame->unknown_a0[0] == 1) {
                        LaunchOrbit(*this, 1, 15);
                        return;
                    }
                    if (fighter->attack_frame->unknown_a0[0] == 2) {
                        LaunchOrbit(*this, 5, 20);
                        return;
                    }
                    if (fighter->attack_frame->unknown_a0[0] == 3) {
                        LaunchOrbit(*this, 6, 25);
                        return;
                    }
                }
                if (CancelOrbit(*this)) {
                    --fighter->orbit_count;
                    NextFrame();
                    return;
                }
            } else if (!Drop(*this)) {
                --lifetime;
                return;
            }
            break;
        case 1:
        case 5:
        case 6:
        case 7:
            if (frame == 0) {
                StartMotion(*this);
                if (SpawnOnHit(0, 0, 4)) {
                    --lifetime;
                    return;
                }
                if (collision == kGrazed || Blocked(*this)) {
                    DeflectFlight(*this);
                    return;
                }
                if (collision_limit <= 0) {
                    ClearTrail();
                    scale.x += 0.1f;
                    scale.y *= 0.98f;
                    if (!Dim(*this, 10)) {
                        --lifetime;
                        return;
                    }
                }
            } else {
                rotation.z -= 30;
                if (!Drop(*this)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowAngle(*this);
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            direction = linked_parent->direction;
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            rotation.z -= 10;
            if (linked_parent->sequence != 0 || linked_parent->frame != 0) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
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
            rotation.z -= 30;
            if (frame == 0) {
                if (SpawnOnHit(0, 2, 2)) {
                    --lifetime;
                    return;
                }
                if (!Blocked(*this)) {
                    parameters[1] -= 0.5f;
                    if (parameters[1] < 0) {
                        parameters[1] = 0;
                    }
                    StartMotion(*this);
                    if (sequence_time == 60 || sequence_time == 80) {
                        Fan(*this);
                        if (sequence_time == 60 && parameters[3] == 0) {
                            --lifetime;
                            return;
                        }
                        if (sequence_time >= 80) {
                            --lifetime;
                            return;
                        }
                    }
                } else {
                    NextFrame();
                    fighter->PlayCharacterSound(3);
                    sequence_time = 0;
                    speed.x = -3;
                    speed.y = RandomRange(40) * 0.1f + 6;
                    return;
                }
            } else if (!Drop(*this)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (frame == 0) {
                if (SpawnOnHit(0, 0, 4)) {
                    --lifetime;
                    return;
                }
                if (position.y <= GroundHeight() || Blocked(*this)) {
                    DeflectFlight(*this);
                    return;
                }
            } else {
                rotation.z -= 30;
                if (!Drop(*this)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowAngle(*this);
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (frame == 0) {
                if (SpawnOnHit(0, 1, 2)) {
                    --lifetime;
                    return;
                }
                rotation.z = parameters[0] += parameters[3];
                parameters[1] += 0.25f;
                StartMotion(*this);
                if (fighter->action < 550 || fighter->action > 554 ||
                    (!fighter->sequence && !fighter->frame)) {
                    --lifetime;
                    return;
                }
                Spiral(*this);
            }
            if (frame == 1) {
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
            }
            if (frame == 2) {
                speed.y -= 0.35f;
                rotation.z -= 30;
                if (!Dim(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 2) {
            if (frame == 0 && SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (frame <= 1) {
                StartMotion(*this);
            } else {
                speed.y -= 0.5f;
            }
            if (action_data[0] == 1) {
                parameters[1] += 0.5f;
            }
            if (frame == 0) {
                if (!action_data[0]) {
                    ArmSpiral(*this);
                }
                if (collision == kGrazed || collision == kBlocked ||
                    collision == kClashLost || collision == kClashWon) {
                    ClearTrail();
                    fighter->PlayCharacterSound(3);
                    SetFrame(2);
                    Rebound(*this, 0.1f, 5);
                    return;
                }
                if (collision) {
                    ClearTrail();
                    NextFrame();
                    return;
                }
            }
            if (frame == 1 && !Dim(*this, 15)) {
                --lifetime;
                return;
            }
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowAngle(*this);
            if (linked_parent->channels.alpha >= 255) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
            }
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowMovingParent(*this);
            rotation.z = linked_parent->rotation.z;
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        if (OutsideWide(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 823:
        // The two attacks have separate approach and braking sequences.
        // VC8 folds 3 with 7 and 4 with 8, but keeps both fading tails.
        if (collision == kClashCanceled || (sequence <= 5 && fighter->action != 570) ||
            (sequence >= 6 && sequence <= 8 && fighter->action != 571)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (fighter->action == 570) {
                if (!action_data[0]) {
                    if (fighter->sequence == 2 && fighter->action_data[0] == 1) {
                        NextSequence();
                        return;
                    }
                    if (fighter->sequence == 2 && fighter->frame >= 6) {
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
            }
            break;
        case 3: {
            if (sequence_time >= 15) {
                NextSequence();
                return;
            }
            const Vec2& location = position;
            if (location.x > opponent->position.x && direction == -1 &&
                location.x - opponent->position.x <= 200) {
                NextSequence();
                return;
            }
            if (location.x < opponent->position.x && direction == 1 &&
                opponent->position.x - location.x <= 200) {
                NextSequence();
                return;
            }
            break;
        }
        case 4:
            Brake(*this);
            break;
        case 5:
            Brake(*this);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (sequence_time >= 15) {
                NextSequence();
                return;
            }
            if (position.x > opponent->position.x && direction == -1 &&
                position.x - opponent->position.x <= 200) {
                NextSequence();
                return;
            }
            if (position.x < opponent->position.x && direction == 1 &&
                opponent->position.x - position.x <= 200) {
                NextSequence();
                return;
            }
            break;
        case 8:
            Brake(*this);
            break;
        case 9:
            Brake(*this);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            speed.x = 17.5f;
        }
        if (sequence == 4 && EnteredFrame(*this, 4)) {
            fighter->PlayCharacterSound(55);
        }
        if (sequence == 6 && EnteredFrame(*this, 2)) {
            speed.x = 17.5f;
        }
        if (sequence == 8) {
            if (collision && collision != kGrazed && fighter->action == 571 && fighter->sequence == 1) {
                fighter->NextSequence();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                fighter->PlayCharacterSound(55);
            }
        }
        return;

    case 849:
        switch (sequence) {
        case 0:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 308) {
                --lifetime;
                return;
            }
            break;
        case 1:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 304 && fighter->action != 309) {
                --lifetime;
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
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
        return;

    case 850:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            parameters[1] -= 2;
            if (parameters[1] < 1) {
                parameters[1] = 1;
                NextSequence();
            }
            StartMotion(*this);
        }
        if (sequence == 1) {
            rotation.z += 40;
            StartMotion(*this);
            if (sequence_time >= parameters[3]) {
                TwoLayers(*this);
                return;
            }
        }
        if (sequence == 2) {
            parameters[1] += 0.2f;
            StartMotion(*this);
            if (position.x > kStageWidth + 400 || position.x < -400 ||
                position.y > 1300 || position.y < -360) {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Predict(*this);
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Predict(*this);
            scale.x += 0.1f;
            scale.y *= 0.95f;
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 851:
        rotation.z += 0.25f;
        if (!TimerFace(*this, fighter->slow_time)) {
            --lifetime;
        }
        return;

    case 852:
        if (sequence == 0) {
            scale.x += 0.1f;
            scale.y += 0.02f;
        }
        if (sequence == 1 && (OwnerHit(*this) || fighter->action != 602 || sequence_time >= 15)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 853:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += 40;
            parameters[1] -= 1;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            StartMotion(*this);
            if (sequence_time >= parameters[3]) {
                SplitKnives(*this);
            }
            break;
        case 1:
            StartMotion(*this);
            if (sequence_time >= parameters[3]) {
                NextSequence();
                parameters[0] = -Atan2(opponent->position.y + 100 - position.y,
                                       direction * (opponent->position.x - position.x));
                parameters[1] = 80;
                rotation.z = parameters[0];
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            if (sequence_time >= 180) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Predict(*this);
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Predict(*this);
            scale.x += 0.1f;
            scale.y *= 0.95f;
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
            break;
        case 6:
            scale.y = scale.x -= 0.01f;
            if (!Dim(*this, 20)) {
                --lifetime;
                return;
            }
            channels.blue -= 20;
            channels.green -= 20;
            break;
        case 7:
            scale.y = scale.x += 0.2f;
            if (!Dim(*this, 30)) {
                --lifetime;
                return;
            }
            channels.blue -= 30;
            channels.green -= 30;
            break;
        case 8:
            rotation.z += 33;
            StartMotion(*this);
            if (sequence_time >= 30) {
                StartBurst(*this);
                return;
            }
            break;
        case 9:
            scale.x += 0.025f;
            StartMotion(*this);
            if (sequence_time >= 10) {
                ReleaseBurst(*this);
                return;
            }
            if (Entered(*this, 9)) {
                SetTrail(990, 1, 5, 20, 1, kBlendAdd);
            }
            break;
        case 10:
            scale.x += 0.025f;
            parameters[1] += 2;
            StartMotion(*this);
            if (sequence_time >= 120) {
                if (position.x > kStageWidth + 300 || position.x < -300 ||
                    position.y < -500 || position.y > 1000) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 11:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            Predict(*this);
            if (linked_parent->sequence != 9) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 854:
        if (!TimerFace(*this, fighter->freeze_time)) {
            --lifetime;
        }
        return;

    case 855:
        if (sequence == 0) {
            scale.x += 0.5f;
            scale.y += 0.02f;
        }
        if (sequence == 1) {
            scale.x += 0.5f;
            scale.y *= 0.98f;
            parameters[1] += 1;
            StartMotion(*this);
            if (sequence_time >= 120 || scale.y <= 0.1f) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2 && (OwnerHit(*this) || fighter->action != 605 || sequence_time >= 40)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        return;

    case 856: {
        const Vec2& location = position;
        if (collision == kClashCanceled || OutsideWide(*this)) {
            --lifetime;
            return;
        }
        if (sequence <= 2) {
            if (frame == 0) {
                if (!Reflected(*this)) {
                    if (collision_limit <= 0) {
                        action_values[1] -= 20;
                        channels.alpha = static_cast<unsigned char>(static_cast<int>(action_values[1]));
                        if (action_values[1] < 0) {
                            --lifetime;
                            return;
                        }
                    } else if (sequence < 1) {
                        CheckSpellEdges(*this);
                    }
                } else {
                    DeflectSkill(*this, 0.5f);
                    return;
                }
            }
            if (!BounceDown(*this, location)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3 || sequence == 4) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if (sequence == 3 && linked_parent->sequence >= 1) {
                SetSequence(4);
            }
            FollowAngle(*this);
            if (linked_parent->collision_limit <= 0) {
                if (channels.alpha < 20) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 20;
            }
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }

    case 857:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            Accelerate(*this, false);
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            Accelerate(*this, true);
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2 || sequence == 3) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            direction = linked_parent->direction;
            if (linked_parent->frame != 0) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x + direction * linked_parent->speed.x;
            position.y = linked_parent->position.y + linked_parent->speed.y;
            direction = linked_parent->direction;
        }
        Move(*this);
        if (position.x > kStageWidth + 100 || position.x < -100 ||
           position.y > 1000 || position.y < -160) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 858:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (!sequence_time && !frame_time && !frame) {
                SetTrail(994, 4, 10, 2, kBlendAdd);
            }
            if (frame == 0) {
                if (direction * speed.x > 0 && position.x >= g_Camera.right && sequence_time <= 150) {
                    SpellBounce(*this, true, false);
                }
                if (direction * speed.x < 0 && position.x <= g_Camera.left && sequence_time <= 150) {
                    SpellBounce(*this, true, false);
                }
                if (speed.y > 0 && position.y >= g_Camera.top && sequence_time <= 150) {
                    SpellBounce(*this, false, false);
                }
                if (speed.y < 0 && position.y <= 0 && sequence_time <= 150) {
                    SpellBounce(*this, false, true);
                }
                if (Outside(*this)) {
                    --lifetime;
                    return;
                }
            }
            if (!BounceDown(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowMovingParent(*this);
            rotation.z = linked_parent->rotation.z;
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x -= 0.01f;
            if (!Dim(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            scale.y = scale.x += 0.1f;
            if (!Dim(*this, 30)) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 859:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += 1;
            if (action_data[0] <= 1 && fighter->action >= 600 && fighter->action <= 699 &&
                (fighter->action != 609 || fighter->sequence == 0)) {
                action_data[0] = 2;
            }
            if (action_data[0] == 0) {
                GrowHalo(*this);
            }
            if (action_data[0] == 1) {
                HoldHalo(*this);
            }
            if (action_data[0] == 2) {
                scale.y = scale.x -= 0.025f;
                if (!Dim(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            MoveHalo(*this);
            if (HaloOutside(*this)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            rotation.z -= 2;
            if (!HaloLayer(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += 6;
            if (!HaloLayer(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            rotation.z += 1;
            if (!HaloLayer(*this)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            HaloWave(*this);
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
        case 6:
            HaloRing(*this);
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 860:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 && fighter->hp > 0) {
            if (direction * speed.x > 0 && position.x >= g_Camera.right) {
                if (sequence_time >= 60 && parameters[3] != 0) {
                    FireRay(*this, 8);
                    --lifetime;
                    return;
                }
                if (sequence_time >= 240) {
                    FireRay(*this, 4);
                    --lifetime;
                    return;
                }
                ReflectRay(*this, kRightEdge);
            }
            if (direction * speed.x < 0 && position.x <= g_Camera.left) {
                if (sequence_time >= 60 && parameters[3] != 0) {
                    FireRay(*this, 8);
                    --lifetime;
                    return;
                }
                if (sequence_time >= 240) {
                    FireRay(*this, 4);
                    --lifetime;
                    return;
                }
                ReflectRay(*this, kLeftEdge);
            }
            if (speed.y > 0 && position.y >= g_Camera.top) {
                if (sequence_time >= 60 && parameters[3] != 0) {
                    FireRay(*this, 8);
                    --lifetime;
                    return;
                }
                if (sequence_time >= 240) {
                    FireRay(*this, 4);
                    --lifetime;
                    return;
                }
                ReflectRay(*this, kTopEdge);
            }
            if (speed.y < 0 && position.y <= 0) {
                if (sequence_time >= 60 && parameters[3] != 0) {
                    FireRay(*this, 8);
                    --lifetime;
                    return;
                }
                if (sequence_time >= 240) {
                    FireRay(*this, 4);
                    --lifetime;
                    return;
                }
                ReflectRay(*this, kFloor);
            }
            if (position.x > kStageWidth + 300 || position.x < -300 ||
                position.y > 1260 || position.y < -300) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowMovingParent(*this);
            rotation.z = linked_parent->rotation.z;
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x -= 0.01f;
            if (!Dim(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            RayFlash(*this);
            if (!Fade(*this, 5)) {
                return;
            }
        }
        if (sequence == 4 || sequence == 8) {
            MoveRay(*this);
            if (position.x > kStageWidth + 400 || position.x < -300 ||
                position.y > 1200 || position.y < -300) {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            scale.y = scale.x *= 0.99f;
            if (!Fade(*this, 6)) {
                return;
            }
        }
        if (sequence == 6) {
            RayFlash(*this);
            if (!Fade(*this, 5)) {
                return;
            }
        }
        if (sequence == 7) {
            RayFlash(*this);
            if (!Dim(*this, 10)) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 861:
        switch (sequence) {
        case 0:
            if (!TimerFace(*this, fighter->freeze_time)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            RestoreStop(*this);
            if (frame > 1) {
                speed.y -= 0.5f;
            }
            if (frame == 0) {
                if (action_data[0] == 0) {
                    ArmFrozen(*this);
                } else {
                    parameters[1] += 0.25f;
                    StartMotion(*this);
                }
                if (collision == kGrazed || collision == kBlocked ||
                    collision == kClashLost || collision == kClashWon) {
                    ClearTrail();
                    fighter->PlayCharacterSound(3);
                    SetFrame(2);
                    Rebound(*this, 0.1f, 5);
                    return;
                }
                if (collision) {
                    ClearTrail();
                    NextFrame();
                    return;
                }
            }
            if (frame == 1 && !Dim(*this, 15)) {
                --lifetime;
                return;
            }
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            RestoreStop(*this);
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowMovingParent(*this);
            rotation.z = linked_parent->rotation.z;
            if (linked_parent->channels.alpha >= 255) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
            }
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
            break;
        case 3:
            RestoreStop(*this);
            if (frame == 0) {
                if (fighter->hp <= 0) {
                    --lifetime;
                    return;
                }
                rotation.z = parameters[0] += parameters[3];
                parameters[1] += 0.25f;
                StartMotion(*this);
                if (sequence_time % 5 == 0) {
                    SpawnFrozen(*this);
                }
            }
            if (frame == 1) {
                if (channels.alpha < 10) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 10;
            }
            if (frame == 2) {
                speed.y -= 0.35f;
                rotation.z -= 30;
                if (!Dim(*this, 10)) {
                    --lifetime;
                    return;
                }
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

    case 862: {
        float& spin = action_values[1];
        float& angle = rotation.y;

        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            CenterOnOpponent(*this);
            if (!action_data[1]) {
                if (opponent->hp <= 0 || fighter->IsHit()) {
                    --lifetime;
                    return;
                }
                if (fighter->action >= 600 && fighter->action <= 699 && fighter->action != 612) {
                    --lifetime;
                    return;
                }
                if (fighter->action == 612 && fighter->frame == 0) {
                    --lifetime;
                    return;
                }
                WindClock(*this);
            } else {
                scale.y = scale.x += 0.15f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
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
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (!linked_parent->action_data[1]) {
                PlaceClockHand(*this);
            } else {
                CopyScale(*this);
                rotation.z += 33;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (!linked_parent->action_data[1]) {
                rotation.z = 0;
                CopyScale(*this);
            } else {
                CopyScale(*this);
                rotation.z -= 23;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            HaloWave(*this);
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
        case 6:
            HaloRing(*this);
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 7:
            if ((collision == kHitContact || collision == kArmoredHit) && !action_data[0]) {
                StartClock(*this);
            }
            break;
        case 8:
            scale.y = scale.x += ring_params[1];
            ring_params[1] *= 0.95f;
            if (channels.alpha < 8) {
                --lifetime;
                return;
            }
            channels.alpha -= 8;
            break;
        case 9:
            rotation.z += action_values[0];
            angle += spin;
            ObjectMotion::Accumulate(rotation.x, action_values[2]);
            scale.y = scale.x += ring_params[1];
            CenterOnOpponent(*this);
            spin *= 0.9f;
            action_values[2] *= 0.9f;
            ring_params[1] *= 0.97f;
            if (sequence_time >= 40) {
                if (channels.alpha < 12) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 12;
            }
            break;
        case 10:
            if (!fighter->opponent_freeze_time) {
                --lifetime;
                return;
            }
            ClockWaves(*this);
            break;
        }
        Move(*this, lateral);
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredFrame(*this, 3)) {
            --lifetime;
        }
        if (sequence <= 2 && EnteredFrame(*this, 2)) {
            SetTrail(994, 4, 10, 2, kBlendAdd);
            AddLayer(*this, 802, 3);
        }
        return;
    }

    case 900: {
        const Vec2& location = position;
        if (collision == kClashCanceled || OutsideWide(*this)) {
            --lifetime;
            return;
        }
        if (sequence <= 2) {
            if (frame == 0) {
                CheckGraze(3);
                if (fighter->hp <= 0 || Reflected(*this)) {
                    DeflectSkill(*this, 0.5f);
                    return;
                }
                if (collision_limit <= 0) {
                    action_values[1] -= 20;
                    channels.alpha = static_cast<unsigned char>(static_cast<int>(action_values[1]));
                    if (action_values[1] < 0) {
                        --lifetime;
                        return;
                    }
                } else if (sequence == 0 || (sequence == 1 && (g_Difficulty == 3 || g_Difficulty == 2))) {
                    StoryEdges(*this);
                }
            }
            if (!BounceDown(*this, location)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowAngle(*this);
            if (linked_parent->collision_limit <= 0) {
                if (channels.alpha < 20) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 20;
            }
            if (linked_parent->frame > 0) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }

    case 901:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += 1;
            if (action_data[0] == 0) {
                GrowHalo(*this);
            }
            if (action_data[0] == 1) {
                HoldStoryHalo(*this);
            }
            if (action_data[0] == 2) {
                scale.y = scale.x -= 0.025f;
                if (!Dim(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 1.5f) {
                parameters[1] = 1.5f;
            }
            Move(*this);
            if (HaloOutside(*this)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            rotation.z -= 2;
            if (!HaloLayer(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += 6;
            if (!HaloLayer(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            rotation.z += 1;
            if (!HaloLayer(*this)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            HaloWave(*this);
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
        case 6:
            HaloRing(*this);
            if (!DimClock(*this)) {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (frame < 2) {
                CheckGraze(10);
                if (fighter->hp <= 0 || Deflected(*this)) {
                    collision_limit = 0;
                    SetFrame(2);
                    fighter->PlayCharacterSound(3);
                    sequence_time = 0;
                    Rebound(*this, 0.1f, 5);
                    return;
                }
            }
            if (frame == 2 && !Fall(*this)) {
                --lifetime;
                return;
            }
            Move(*this);
            if (HaloOutside(*this)) {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (!FollowFrame(*this, 0)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 920:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            if (frame < 2) {
                CheckStoryGraze(*this);
                DeflectStory(*this);
                if (sequence == 0 || sequence == 1) {
                    if (frame == 0) {
                        if (fighter->freeze_time > 0) {
                            speed.y = speed.x = 0;
                            if (fighter->freeze_time > 30) {
                                rotation.z += action_values[0];
                                collision_limit = 0;
                            }
                            if (fighter->freeze_time == 30) {
                                AimStory(*this);
                                return;
                            }
                        } else {
                            SetVelocity(parameters[0], parameters[1] + action_values[1]);
                            action_values[1] *= 0.85f;
                            rotation.z = parameters[0];
                        }
                    } else {
                        ignore_time_stop = 0;
                    }
                }
                if (sequence == 2) {
                    ignore_time_stop = 0;
                    StartMotion(*this);
                    rotation.z = parameters[0];
                }
            }
            if (frame == 2) {
                ignore_time_stop = 0;
                if (!Fall(*this)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!StoryTrail(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        if (StoryOutside(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredFrame(*this, 3)) {
            --lifetime;
        }
        return;

    case 930:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            if (frame < 2) {
                switch (sequence) {
                case 0:
                    CheckGraze(0);
                    break;
                case 1:
                    CheckGraze(0);
                    break;
                case 2:
                    CheckGraze(1);
                    break;
                }
                DeflectStory(*this);
                if (sequence == 0 || sequence == 1) {
                    if (frame == 0) {
                        if (fighter->freeze_time > 0) {
                            collision_limit = 0;
                            if (fighter->freeze_time == 60) {
                                NextSequence();
                                return;
                            }
                            if (fighter->freeze_time == 1) {
                                collision_limit = 1;
                                collision = kNoContact;
                            }
                        }
                    } else {
                        ignore_time_stop = 0;
                    }
                }
                if (sequence == 2) {
                    ignore_time_stop = 0;
                    StartMotion(*this);
                    rotation.z = parameters[0];
                }
            }
            if (frame == 2) {
                ignore_time_stop = 0;
                if (!Fall(*this)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!StoryTrail(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        if (!fighter->freeze_time) {
            Move(*this);
        }
        if (StoryOutside(*this)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (EnteredFrame(*this, 3)) {
            --lifetime;
        }
        return;

    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;

    case 998:
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                FollowGuard(*this, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                FollowGuard(*this, 94);
            }
            if (fighter->action == 158) {
                FollowGuard(*this, 100);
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

    case 999: {
        float& vertical = speed.y;

        switch (sequence) {
        case 0:
        case 1:
        case 2:
            fighter->position.x = position.x;
            if (position.x > kStageWidth + 200 || position.x < -200) {
                --lifetime;
                return;
            }
            if (sequence >= 1) {
                vertical -= gravity.y;
            }
            break;
        case 4:
            vertical -= 0.35f;
            if (position.y + vertical <= GroundHeight()) {
                fighter->unknown_86c[0] = 1;
                position.y = GroundHeight();
                speed.x = 0;
                vertical = 0;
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
                vertical -= gravity.y;
            }
            break;
        }
        position.x += direction * speed.x;
        position.y += vertical;
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            EntranceJump(*this);
        }
        if (Entered(*this, 8)) {
            EntranceJump(*this);
        }
        return;
    }
    default:
        UpdateCommonAction();
        return;
    }
}
