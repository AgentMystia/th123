#include "fighters/yuyuko_object_skills.h"
#include "fighters/yuyuko_object_spells.h"
#include "fighters/yuyuko_object_story.h"

void YuyukoObject::Update() {
    using namespace yuyuko_objects;
    using ObjectMotion::Move;
    using ObjectMotion::AdvanceLifetime;
    using ObjectSetup::StartMotion;

    // The two expanding sprites (816 and 857) share VC8's float rounding slot.
    float* burst_params;
    switch (action) {
    // Normal shots and their overlays.
    case 800:
        if (collision == kClashCanceled) {
            ObjectMotion::Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (SpawnOnHit(0, 0, 4)) {
                ObjectMotion::Retire(*this);
                return;
            }
            if (collision != kNoContact || sequence_time >= 120) {
                ObjectMotion::Retire(*this);
                Scatter(*this, 800, 4, 4);
                return;
            }
            GrowRock(*this, 0.2f);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                ObjectMotion::Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            speed.y = speed.x = 0;
            if (!linked_parent) {
                ObjectMotion::Retire(*this);
                return;
            }
            RockOverlay(*this);
            break;
        case 12:
        case 13:
        case 14:
        case 15:
            if (SpawnOnHit(0, 0, 4)) {
                ObjectMotion::Retire(*this);
                return;
            }
            if (collision != kNoContact || sequence_time >= 60) {
                ObjectMotion::Retire(*this);
                Scatter(*this, 800, 3, -8);
                return;
            }
            parameters[1] *= 0.92f;
            StartMotion(*this);
            rotation.z = parameters[0];
            break;
        case 16:
        case 17:
        case 18:
        case 19:
            scale.y = scale.x *= 0.98f;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                ObjectMotion::Retire(*this);
                return;
            }
            break;
        }
        if (OutsideStage(*this)) {
            ObjectMotion::Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 801:
        switch (sequence) {
        case 0:
            scale.y = scale.x -= 0.03f;
            if (!Fade(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            TrailPulse(*this);
            SteerShot(*this, 0.2f, 6);
            CheckGraze(5);
            if (collision != kNoContact) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            Drift(*this, action_values[0]);
            break;
        case 3:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            HomingShot(*this);
            if (action_data[0] == 2) {
                collision_limit = 0;
                speed.y = speed.x = 0;
                scale.y = scale.x *= 0.9f;
                if (!Fade(*this, 15)) {
                    --lifetime;
                    return;
                }
            }
            StartMotion(*this);
            break;
        case 4:
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.97f;
            speed.y += 0.5f;
            break;
        case 5:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            TrailPulse(*this);
            CheckGraze(5);
            if (collision != kNoContact) {
                --lifetime;
                return;
            }
            parameters[1] *= 0.98f;
            StartMotion(*this);
            action_values[0] += 0.1f;
            ObjectMotion::Accumulate(speed.y, action_values[0]);
            break;
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 3) {
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            if (collision != kNoContact || sequence_time >= 180) {
                --lifetime;
                Scatter(*this, 810, 3, 4);
                return;
            }
            parameters[1] += 0.2f;
            StartMotion(*this);
            rotation.z = parameters[0];
        }
        if (sequence >= 4 && sequence <= 7) {
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence >= 8 && sequence <= 11) {
            speed.y = speed.x = 0;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            RockOverlay(*this);
        }
        if (sequence == 12) {
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            if (sequence_time % 3 == 0) {
                SpawnMote(*this, 810, 13, 50);
            }
            if (position.x >= g_Camera.right || position.x <= g_Camera.left ||
                position.y >= g_Camera.top) {
                --lifetime;
                SplitRock(*this, 810, true);
                return;
            }
            StartMotion(*this);
        }
        if (sequence == 13) {
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            RisingMote(*this);
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // The linked fan reports each stopped projectile to its root once.
    case 811:
        UpdateFan(*this);
        return;
    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 0)) {
                --lifetime;
                return;
            }
            parameters[1] *= 0.97f;
            StartMotion(*this);
            speed.y *= 0.25f;
            if (sequence_time >= 90) {
                BurstMine(*this, 3);
                --lifetime;
                return;
            }
            break;
        case 1:
            CheckGraze(0);
            if (sequence_time >= 2) {
                collision_limit = 0;
            }
            scale.y = scale.x *= 0.8f;
            if (sequence_time >= 10 && !Fade(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            parameters[1] *= 0.9f;
            StartMotion(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            CheckGraze(0);
            if (sequence_time >= 3) {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
            }
            if (sequence_time >= 30 && !Fade(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            CheckGraze(0);
            if (sequence_time >= 5) {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
            }
            if (sequence_time >= 30 && !Fade(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (SpawnOnHit(0, 1, 0)) {
                --lifetime;
                return;
            }
            parameters[1] *= 0.97f;
            StartMotion(*this);
            speed.y *= 0.75f;
            action_values[0] -= 0.035f;
            speed.y += action_values[0];
            if (sequence_time >= 90) {
                BurstMine(*this, 3);
                --lifetime;
                return;
            }
            break;
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // The glow and the sweeping beam follow the same launch point.
    case 815:
        skill_index = 1;
        if (sequence == 0) {
            if (Interrupted(*this)) {
                --lifetime;
                return;
            }
            if (!BeamActive(*this)) {
                action_data[0] = 1;
                if (action_data[1] < 10) {
                    scale.y = scale.x *= 0.9f;
                    ++action_data[1];
                } else {
                    scale.y = scale.x += 0.01f;
                    if (channels.alpha > 15) {
                        channels.alpha -= 15;
                        channels.blue -= 15;
                        channels.green -= 15;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else {
                if (fighter->frame >= 1 && fighter->frame <= 16 && action_data[0] == 0) {
                    BeamOrigin(*this);
                } else {
                    if (!BeamFade(*this)) {
                        --lifetime;
                        return;
                    }
                }
            }
        }
        if (sequence >= 1 && sequence <= 3) {
            if (frame <= 1) {
                if (Interrupted(*this)) {
                    for (float i = 0; i < 12; ++i) {
                        CreateEffect(201, position.x + direction * (i * 130 * Cos(rotation.z)),
                                     position.y + 130 * Sin(rotation.z), direction, 1);
                    }
                    --lifetime;
                    return;
                }
                if (!BeamActive(*this)) {
                    sequence_time = 0;
                    SetFrame(2);
                    return;
                }
                BeamOrigin(*this);
                if (fighter->frame >= 15 || fighter->frame == 0) {
                    sequence_time = 0;
                    SetFrame(2);
                    return;
                }
                SweepBeam(*this);
            } else {
                scale.y *= 0.85f;
                if (sequence_time >= 20) {
                    --lifetime;
                    return;
                }
            }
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
        case 1:
        case 2:
        case 3:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (collision != kNoContact || sequence_time >= 180) {
                --lifetime;
                Scatter(*this, 816, 3, 4);
                return;
            }
            SlowBurstRock(*this);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            speed.y = speed.x = 0;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            RockOverlay(*this);
            channels.alpha = linked_parent->channels.alpha;
            break;
        case 12:
            if (SpawnOnHit(0, 3, 4)) {
                --lifetime;
                return;
            }
            GrowBurst(*this);
            if (collision_limit < 0) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            } else {
                BurstWaves(*this);
            }
            SetExtraBox(0, static_cast<int>(scale.y * 14 + 10), static_cast<int>(scale.x * 100),
                        static_cast<int>(scale.y * -14 - 10), static_cast<short>(rotation.z), 0, 0);
            break;
        case 13:
            scale.y = scale.x *= 0.9f;
            if (scale.x <= 0.2f && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 14:
            ExpandBurst(*this, burst_params);
            if (sequence_time >= 10 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 15:
            scale.x += 0.15f;
            scale.y *= 0.9f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 16:
            if (action_data[0] == 0) {
                if (SpawnOnHit(0, 0, 2)) {
                    --lifetime;
                    return;
                }
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    collision_limit = 1;
                }
            }
            if (action_data[0] >= 1) {
                ++action_data[0];
                parameters[1] *= 0.9f;
                if (collision_limit <= 0 || action_data[0] >= 10) {
                    collision_limit = 0;
                    if (!Fade(*this, 10)) {
                        --lifetime;
                        return;
                    }
                } else if (SpawnOnHit(0, 0, 2)) {
                    --lifetime;
                    return;
                }
            }
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            break;
        }
        if (position.x > 1880 || position.x < -600 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // A landing can consume a reserve leap before this object fades.
    case 817:
        switch (sequence) {
        case 0:
            scale.y = scale.x -= 0.03f;
            if (!Fade(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            LeapGraze(*this);
            if (collision != kNoContact || RestartedLeap(*this)) {
                BreakLeap(*this);
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                scale.x += 0.2f;
                if (scale.x > 1) {
                    scale.x = 1;
                    action_data[0] = 1;
                    speed.x = RandomRange(40) * 0.1f + 10;
                    speed.y = RandomRange(60) * 0.1f + 10;
                    collision_limit = 1;
                }
                scale.y = scale.x;
            }
            if (action_data[0] == 1) {
                LeapArc(*this);
            }
            if (action_data[0] == 2) {
                scale.x -= 0.2f;
                if (scale.x < 0) {
                    if (parameters[3] > 0) {
                        parameters[3] -= 1;
                        scale.y = scale.x = 0;
                        SetSequence(5);
                        return;
                    }
                    --lifetime;
                    return;
                }
                scale.y = scale.x;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.99f;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            DriftPuff(*this);
            break;
        case 3:
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.97f;
            speed.y += 0.5f;
            break;
        case 5:
            if (SpawnOnHit(0, 0, 0) || RestartedLeap(*this)) {
                --lifetime;
                return;
            }
            speed.x = -6;
            if (sequence_time >= 20) {
                SetSequence(1);
                scale.y = scale.x = 0;
                collision_limit = 1;
                speed.y = speed.x = 0;
                action_data[0] = 0;
                return;
            }
            break;
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 820:
        skill_index = 2;
        if (sequence == 0) {
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            Orbit(*this, true);
            if (sequence_time >= 10) {
                NextSequence();
                return;
            }
        }
        if (sequence == 1) {
            if (Interrupted(*this)) {
                InterruptOrbit(*this);
                --lifetime;
                return;
            }
            action_values[2] *= 0.94f;
            action_values[0] += direction * (action_values[2] * 7.5f);
            action_values[1] += action_values[2] * 15;
            Orbit(*this, false);
            if (sequence_time % 3 == 0) {
                SpawnMote(*this, 820, 3, 50);
            }
            CheckGraze(0);
            if (collision == kGrazed || collision == kClashLost ||
                collision == kClashWon) {
                NextSequence();
                return;
            }
            if (collision != kNoContact) {
                ++action_data[0];
                if (action_data[0] >= 20) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            int duration = 45;
            if (fighter->skill_levels[2] >= 2) {
                duration = 70;
            }
            if (fighter->skill_levels[2] >= 4) {
                duration = 90;
            }
            if (sequence_time >= duration) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.94f;
        }
        if (sequence == 3) {
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y += 0.1f;
        }
        if (sequence == 4) {
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            Orbit(*this, true);
            if (sequence_time >= 10) {
                NextSequence();
                return;
            }
        }
        if (sequence == 5) {
            if (Interrupted(*this)) {
                InterruptOrbit(*this);
                --lifetime;
                return;
            }
            Orbit(*this, false);
            if (sequence_time % 3 == 0) {
                SpawnMote(*this, 820, 3, 50);
            }
            CheckGraze(0);
            if (collision == kGrazed || collision == kClashLost ||
                collision == kClashWon) {
                SetSequence(2);
                return;
            }
            if (collision != kNoContact) {
                ++action_data[0];
                if (action_data[0] >= 20) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            if ((fighter->action != 540 && fighter->action != 542) ||
                fighter->sequence == 0 || fighter->sequence == 3) {
                SetSequence(2);
                return;
            }
            if (fighter->skill_levels[2] >= 4) {
                if (sequence_time >= 90) {
                    SetSequence(2);
                    return;
                }
            } else if (sequence_time >= 60) {
                SetSequence(2);
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // The player steers the core. Detached satellites keep a separate timer.
    case 821:
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (action_data[0] == 0 &&
                (fighter->action == 545 || fighter->action == 546 ||
                 fighter->action == 547 || fighter->action == 548) && fighter->sequence < 3) {
                OrbChildren(*this);
                SteerOrb(*this);
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.2f + 0.8f;
            } else {
                action_data[0] = 1;
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.2f + 0.8f;
                ++action_data[1];
                int duration = 30;
                if (fighter->skill_levels[6] >= 2) {
                    duration = 45;
                }
                if (fighter->skill_levels[6] >= 4) {
                    duration = 60;
                }
                if (action_data[1] > duration) {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.9f;
                if (!Fade(*this, 25)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            if (sequence_time == 0) {
                SetTrail(990, 15, 60, 1, kBlendAdd);
            }
            CheckGraze(5);
            if (collision_limit <= 0) {
                speed.x *= 0.9f;
                speed.y *= 0.9f;
                scale.y = scale.x *= 0.99f;
                speed.x *= 0.98f;
                speed.y *= 0.98f;
                action_values[0] -= 25;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    if (!Fade(*this, 10)) {
                        --lifetime;
                        return;
                    }
                }
                SetTrailAlpha(static_cast<unsigned char>(action_values[0]));
                break;
            }
            // The original tests the skill range before narrowing it to 545-549.
            if (fighter->action >= 500 && fighter->action >= 545 && fighter->action <= 549 &&
                fighter->sequence == 0 && fighter->frame == 0) {
                collision_limit = 0;
            }
            if (linked_parent) {
                action_values[3] = linked_parent->position.x;
                action_values[4] = linked_parent->position.y;
                SeekOrb(*this, 0.15f, 8);
            } else {
                ++action_data[0];
                int duration = 30;
                if (fighter->skill_levels[6] >= 2) {
                    duration = 45;
                }
                if (fighter->skill_levels[6] >= 3) {
                    duration = 60;
                }
                if (fighter->skill_levels[6] >= 4) {
                    duration = 70;
                }
                if (action_data[0] >= duration) {
                    collision_limit = 0;
                }
                SeekOrb(*this, 0.2f, 6);
            }
            break;
        case 3:
            if (linked_parent) {
                position.x = Cos(parameters[0]) * parameters[1] + linked_parent->position.x;
                position.y = Sin(parameters[0]) * parameters[1] + linked_parent->position.y;
                parameters[1] *= 0.95f;
                if (!Fade(*this, 5)) {
                    --lifetime;
                    return;
                }
            } else if (!Fade(*this, 35)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // Only the final fade releases a capture slot. Switching the hitbox
    // on or off keeps the same orbiting object.
    case 822:
        skill_index = 10;
        switch (sequence) {
        case 0:
            if (action_data[0] <= 1) {
                if (fighter->action == 550 || fighter->action == 551) {
                    if (fighter->sequence == 3) {
                        if (sequence_time % 3 == 0) {
                            CaptureSpark(*this, 75, 7.5f);
                        }
                        position.x = fighter->position.x + direction * 67;
                        position.y = fighter->position.y + 150;
                        if (action_data[0] == 0) {
                            if (channels.alpha <= 245) {
                                channels.alpha += 10;
                            } else {
                                channels.alpha = 255;
                                action_data[0] = 1;
                            }
                        }
                    } else {
                        action_data[0] = 2;
                    }
                } else {
                    action_data[0] = 2;
                }
            } else {
                scale.y = scale.x *= 0.99f;
                if (!Fade(*this, 8)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (action_data[0] == 0) {
                if (fighter->action == 550 || fighter->action == 551) {
                    if (fighter->sequence == 1) {
                        if (sequence_time % 4 == 0) {
                            CaptureSpark(*this, 25, 2.5f);
                        }
                        position.x = fighter->position.x + direction * 51;
                        position.y = fighter->position.y + 157;
                    } else {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = scale.x *= 0.98f;
                if (!Fade(*this, 15)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            rotation.z += 1;
            if (sequence_time == 0) {
                SetTrail(990, 6, 30, 1, kBlendAdd);
            }
            if (action_data[0] == 1) {
                speed.x *= 0.9f;
                speed.y *= 0.9f;
                scale.y = scale.x *= 0.99f;
                speed.x *= 0.98f;
                speed.y *= 0.98f;
                action_values[0] -= 25;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    if (!Fade(*this, 10)) {
                        ReleaseCapture(*this);
                        --lifetime;
                        return;
                    }
                }
                SetTrailAlpha(static_cast<unsigned char>(action_values[0]));
            } else {
                if (fighter->state[Yuyuko::kCaptureTimer] > 0) {
                    collision_limit = 1;
                    collision = kNoContact;
                    NextSequence();
                    CaptureFlash(*this);
                    return;
                }
                CaptureOrbit(*this);
            }
            break;
        case 4:
        case 6:
            rotation.z += 2;
            if (action_data[0] == 1) {
                speed.x *= 0.9f;
                speed.y *= 0.9f;
                scale.y = scale.x *= 0.99f;
                speed.x *= 0.98f;
                speed.y *= 0.98f;
                action_values[0] -= 25;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    if (!Fade(*this, 10)) {
                        ReleaseCapture(*this);
                        --lifetime;
                        return;
                    }
                }
                SetTrailAlpha(static_cast<unsigned char>(action_values[0]));
            } else {
                if (fighter->state[Yuyuko::kCaptureTimer] <= 0) {
                    collision_limit = 0;
                    CaptureFlash(*this);
                    SetSequence(3);
                    return;
                }
                if (sequence == 4 && collision_limit <= 0) {
                    SetSequence(6);
                    return;
                }
                CaptureOrbit(*this);
            }
            break;
        case 5:
            scale.y = scale.x *= 0.92f;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            channels.green -= 10;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 825:
        skill_index = 3;
        switch (sequence) {
        case 0:
            rotation.z += 2;
            scale.y = scale.x += 0.025f;
            break;
        case 1:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += action_values[0];
            speed.x *= 0.97f;
            speed.y -= 0.1f;
            if (sequence_time >= 15) {
                if (channels.alpha < action_data[0]) {
                    --lifetime;
                    return;
                }
                channels.alpha -= action_data[0];
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence_time == 0 && frame_time == 0 && frame == 0 && sequence == 1) {
            --lifetime;
            return;
        }
        return;
    case 826:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x *= 0.6f;
            if (sequence_time >= 10) {
                --lifetime;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.92f;
            if (sequence_time >= 10) {
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
            }
            break;
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 827:
        skill_index = 11;
        switch (sequence) {
        case 0:
        case 2:
        case 3:
            if (action_data[0] == 0) {
                if (fighter->action != 570 && fighter->action != 571) {
                    action_data[0] = 1;
                    return;
                }
                position.x = fighter->position.x;
                position.y = fighter->position.y;
            }
            break;
        case 1:
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (sequence_time == 0 && frame_time == 0 && frame == 0 && sequence == 1) {
            --lifetime;
            return;
        }
        if (sequence_time == 0 && frame_time == 0 && frame == 0 && sequence == 3) {
            --lifetime;
            return;
        }
        return;
    // Impact effects follow the active frame of the corresponding attack.
    case 848:
        switch (sequence) {
        case 1:
            FollowSource(0, 0);
            if (fighter->action != 300 && fighter->action != 330) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 2:
            FollowSource(0, 0);
            if (fighter->action != 303) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 3:
            FollowSource(30, 120);
            if (fighter->action != 301 && fighter->action != 320) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 4:
            FollowSource(20, 100);
            if (fighter->action != 302 && fighter->action != 408 && fighter->action != 696) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 5:
            FollowSource(0, 0);
            if (fighter->action != 304) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 6:
            FollowSource(0, 0);
            if (fighter->action != 306) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 7:
            FollowSource(0, 0);
            if (fighter->action != 307 && fighter->action != 418) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 8:
            FollowSource(0, 0);
            if (fighter->action != 308) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        case 10:
            if (action_data[0] == 0) {
                if (sequence_time % 2 == 0) {
                    float args[] = {0, 0, 11};
                    Spawn(848, position.x + RandomRange(60) - 30,
                          position.y + RandomRange(60) - 30, direction, 1, args, 3);
                }
                direction = fighter->direction;
                speed.x -= 2;
                speed.y += 0.2f;
                if (speed.x < 0) {
                    speed.x = 0;
                }
                if (speed.y > 0) {
                    speed.y = 0;
                }
                action_values[0] += speed.x * direction;
                action_values[1] += speed.y;
                position.x = fighter->position.x + action_values[0];
                position.y = fighter->position.y + action_values[1];
                if (fighter->action != 305) {
                    action_data[0] = 1;
                }
            } else {
                scale.y = scale.x *= 0.9f;
                ++action_data[0];
                if (action_data[0] > 15) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 11:
            speed.y += 0.35f;
            scale.y = scale.x *= 0.98f;
            if (!Fade(*this, 12)) {
                --lifetime;
                return;
            }
            position.y += speed.y;
            break;
        case 12:
            FollowSource(30, 120);
            if (fighter->action != 321) {
                --lifetime;
                return;
            }
            if (fighter->frame == 0) {
                --lifetime;
                return;
            }
            break;
        }
        if (fighter->hit_stop != 0) {
            return;
        }
        if (Advance() ||
            (sequence_time == 0 && frame_time == 0 && frame == 0 && sequence == 12)) {
            --lifetime;
            return;
        }
        if (sequence <= 9 && frame == 0 && frame_time == 0) {
            --lifetime;
            return;
        }
        return;
    case 850:
        UpdateRoll(*this);
        return;
    case 851:
        UpdateEmitter(*this, true);
        return;
    case 852:
        UpdateDrain(*this, 4, 299);
        return;
    case 853:
        UpdateCloudRock(*this);
        return;
    case 854:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (position.y > 1000) {
                --lifetime;
                return;
            }
            if (collision_limit > 0) {
                speed.y += 0.05f;
                speed.x = direction * (Cos(-parameters[0]) * 5 +
                          Sin(static_cast<float>(sequence_time * 3)) * action_values[1]);
                action_values[1] += 0.1f;
            }
            CheckGraze(10);
            break;
        case 2:
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            Drift(*this, action_values[0]);
            break;
        case 3:
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            speed.y *= 0.2f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0) {
                if (channels.alpha <= 5) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 5;
            }
            break;
        case 4:
            GrowColumn(*this);
            if (action_data[0] <= 1) {
                ++action_data[1];
                if (action_data[1] >= 210 || SpawnOnHit(0, 0, 0)) {
                    action_data[0] = 2;
                    return;
                }
                if (fighter->hp <= 0 || opponent->hp <= 0) {
                    action_data[0] = 2;
                }
                if (sequence_time % 3 == 0 && sequence_time >= 20) {
                    SpawnColumn(*this);
                }
            }
            TrackColumn(*this);
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 855:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (position.x > 1480 || position.x < -200) {
                --lifetime;
                return;
            }
            CloudTrail(*this, 855);
            if (collision == kHitContact || collision == kArmoredHit) {
                CatchTarget(*this);
                CloudRing(*this);
                return;
            }
            if (collision_limit <= 0) {
                SpawnPuff(*this, 855);
                --lifetime;
                return;
            }
            StartMotion(*this);
            break;
        case 1:
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            action_values[0] += 0.2f;
            speed.y += action_values[1];
            break;
        case 2:
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            Drift(*this, action_values[0]);
            break;
        case 3:
            parameters[0] += 3;
            scale.y = scale.x = Sin(sequence_time * 8.0f + action_values[3]) * 0.25f + 1;
            if (linked_parent) {
                action_values[2] *= 0.95f;
                float radius = (1 - sequence_time / 360.0f) * 400;
                if (radius < 0) {
                    radius = 0;
                }
                action_values[1] = radius - action_values[2];
                position.x = opponent->position.x + Cos(-parameters[0]) * action_values[1] * direction * 0.75f;
                position.y = opponent->position.y + Sin(-parameters[0]) * action_values[1] * 0.2f + 100;
                CloudLayer(*this, parameters[0]);
                if (sequence_time >= parameters[1] || linked_parent->action_data[0] == 1) {
                    CloudDebris(*this);
                    --lifetime;
                    return;
                }
                Brighten(*this, 10);
            } else if (!Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            CloudPulse(*this);
            if (action_data[0] == 0) {
                Brighten(*this, 20);
                if (sequence_time >= 360) {
                    BurstCloud(*this);
                    --lifetime;
                    return;
                }
                if (opponent->hp <= 0 || SpawnOnHit(0, 0, 0)) {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                scale.x *= 0.98f;
                scale.x = scale.y;
                if (!Fade(*this, 5)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            SpinDown(*this, action_values[0], 0.95f);
            speed.x *= 0.97f;
            speed.y -= 0.15f;
            if (sequence_time >= 15 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (sequence_time >= 15) {
                scale.y = scale.x *= 0.98f;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            if (sequence_time >= 2) {
                collision_limit = 0;
            }
            scale.y = scale.x -= 0.005f;
            if (sequence_time >= 20 && !Fade(*this, 2)) {
                --lifetime;
                return;
            }
            break;
        case 8:
            scale.y = scale.x += 0.2f;
            if (!Fade(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 9:
            SpinDown(*this, action_values[0], 0.95f);
            parameters[1] *= 0.8f;
            speed.y += action_values[1];
            if (sequence_time >= 60) {
                action_values[1] -= 0.01f;
                if (!Fade(*this, 2)) {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 856:
        UpdateSpellRock(*this);
        return;
    case 857:
        UpdateSpellBurst(*this, burst_params);
        return;
    case 858:
        UpdateCloud(*this);
        return;
    // A change of sequence can start the second spray in this same frame.
    case 859:
        switch (sequence) {
        case 0:
            if (action_data[0] == 0) {
                if (fighter->action == 609) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y;
                } else {
                    action_data[0] = 1;
                    return;
                }
            }
            break;
        case 1:
            speed.y += 0.1f;
            speed.x += action_values[0];
            action_values[0] *= 0.98f;
            if (sequence_time >= 15) {
                if (!Fade(*this, 4)) {
                    --lifetime;
                    return;
                }
            } else {
                Brighten(*this, 20);
            }
            break;
        case 2:
            if (action_data[0] == 0) {
                Brighten(*this, 10);
                scale.y = scale.x += 0.02f;
                if (fighter->action == 609) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y;
                    if (fighter->sequence == 2) {
                        action_data[0] = 1;
                    }
                    if (sequence_time % 20 == 0) {
                        ScatterPetals(*this, 3, 2, 400);
                    }
                } else {
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 1) {
                if (sequence_time % 2 == 0) {
                    ScatterPetals(*this, 7, 15, 600);
                }
                scale.x += 0.1f;
                if (scale.x >= 6) {
                    scale.x = 6;
                }
                scale.y = scale.x;
                if (fighter->action == 609) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y;
                    if (fighter->frame >= 7) {
                        action_data[0] = 2;
                    }
                } else {
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.99f;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        if (sequence != 0 || !fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (sequence_time == 0 && frame_time == 0 && frame == 0 && sequence == 1) {
            --lifetime;
            return;
        }
        return;
    // Each blade drives a linked light on its own drawing layer.
    case 869:
        switch (sequence) {
        case 1:
            if (!OrbitLight(*this)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (!OrbitBlade(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!OrbitLight(*this)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!OrbitBlade(*this)) {
                --lifetime;
                return;
            }
            break;
        case 5:
        case 8:
            scale.y = scale.x *= 0.92f;
            if (channels.alpha >= 30) {
                channels.alpha -= 30;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
        case 9:
            if (collision != kNoContact || sequence_time >= 120) {
                --lifetime;
                OrbitDust(*this);
                return;
            }
            GrowRock(*this, 0.25f);
            break;
        case 7:
        case 10:
            speed.y = speed.x = 0;
            channels.alpha = 112 - static_cast<int>(
                Cos(-static_cast<float>(sequence_time) * 6.0f) * -80);
            if (linked_parent) {
                RockOverlay(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // Only the higher difficulties keep the orbit after it contracts.
    case 900:
        switch (sequence) {
        case 0:
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                    collision_limit = 1;
                }
            }
            CheckGraze(0);
            CheckCancel(0);
            if (fighter->hp <= 0) {
                SetSequence(2);
                return;
            }
            parameters[0] -= 2;
            parameters[1] -= 3;
            if (parameters[1] <= 150) {
                if (g_Difficulty == 0) {
                    SetSequence(2);
                    action_data[0] = 0;
                    return;
                }
                parameters[1] = 150;
                collision_limit = 1;
                NextSequence();
                AimOrbit(*this);
            }
            StoryOrbit(*this);
            if (sequence_time % 6 == 0) {
                SpawnMote(*this, 900, 3, 50);
            }
            break;
        case 1:
            CheckGraze(0);
            CheckCancel(0);
            if (collision != kNoContact) {
                ++action_data[0];
                if (action_data[0] >= 10) {
                    collision_limit = 1;
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            if (fighter->hp <= 0) {
                SetSequence(2);
                return;
            }
            FollowOrbit(*this);
            if (sequence_time >= 300) {
                SetSequence(2);
                return;
            }
            if (sequence_time % 6 == 0) {
                SpawnMote(*this, 900, 3, 50);
            }
            break;
        case 2:
            speed.y = speed.x = 0;
            if (channels.alpha >= 13) {
                channels.alpha -= 13;
            } else {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.96f;
            break;
        case 3:
            if (channels.alpha >= 13) {
                channels.alpha -= 13;
            } else {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y += 0.1f;
            break;
        case 4:
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1 && (fighter->action != 710 || fighter->sequence >= 2)) {
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 13)) {
                    --lifetime;
                    return;
                }
            } else {
                FollowSource(50, 170);
            }
            break;
        case 5:
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.2f;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    // A rebound replaces this shot with a fan and two flashes.
    case 901:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0 || hp <= -700) {
                float args[] = {0, 0, 5};
                Spawn(901, position.x, position.y, direction, 1, args, 3);
                --lifetime;
                return;
            }
            if (sequence_time % 7 == 0) {
                SpawnMote(*this, 901, 3, 50);
            }
            if (position.x >= g_Camera.right || position.x <= g_Camera.left ||
                position.y >= g_Camera.top || position.y <= 0) {
                BreakStoryShot(*this);
                --lifetime;
                return;
            }
            StartMotion(*this);
            parameters[1] += 0.05f;
            break;
        case 2:
            speed.y = speed.x = 0;
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.96f;
            break;
        case 3:
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y -= 0.1f;
            break;
        case 4:
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.98f;
            break;
        case 5:
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.3f;
            break;
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 902:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 3) {
            if (fighter->hp <= 0) {
                Scatter(*this, 902, 3, 4);
                --lifetime;
                return;
            }
            if (collision != kNoContact) {
                --lifetime;
                Scatter(*this, 902, 3, 4);
                return;
            }
            parameters[1] += 0.05f;
            StartMotion(*this);
            rotation.z = parameters[0];
        }
        if (sequence >= 4 && sequence <= 7) {
            SpinDust(*this);
            if (!ShrinkDust(*this)) {
                --lifetime;
                return;
            }
        }
        if (sequence >= 8 && sequence <= 11) {
            speed.y = speed.x = 0;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            RockOverlay(*this);
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 920:
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0) {
                SetSequence(2);
                speed.y = speed.x = 0;
                return;
            }
            TightenOrbit(*this);
            if (channels.alpha <= 251) {
                channels.alpha += 4;
            } else {
                channels.alpha = 255;
                collision_limit = 1;
                NextSequence();
                return;
            }
            break;
        case 1:
            if (fighter->hp <= 0) {
                SetSequence(2);
                speed.y = speed.x = 0;
                return;
            }
            if (sequence_time % 10 == 0) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(50) * 0.1f + 5;
                args[2] = 4;
                Spawn(800, position.x, position.y, direction, 1, args, 3);
            }
            CheckGraze(0);
            CheckCancel(0);
            TightenOrbit(*this);
            if (sequence_time >= 120) {
                NextSequence();
                return;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.99f;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 922:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action != 731) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (action_data[0] == 0) {
                OpenPortal(*this);
            }
            if (sequence_time % 120 == 60) {
                action_values[1] = 0;
                float args[] = {0, 0, 1};
                Spawn(922, position.x, position.y, direction, -1, args, 3);
            }
            break;
        case 1:
            if (fighter->action != 731) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.95f;
            if (!Fade(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (fighter->action != 731 || fighter->sequence != 0) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.01f;
            break;
        case 3:
            position.x = Cos(-parameters[0]) * parameters[1] * direction;
            position.y = Sin(-parameters[0]) * parameters[1] + 100;
            parameters[1] *= 0.97f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 20 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.95f;
            if (sequence_time >= 20 && !Fade(*this, 10)) {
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
    // Guard effect.
    case 998:
        rotation.z += 5;
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                GuardPosition(*this, 60);
            }
            if (fighter->action > 149 && fighter->action < 154) {
                GuardPosition(*this, 94);
            }
            if (fighter->action == 158) {
                GuardPosition(*this, 100);
            }
            if (fighter->action < 150 || fighter->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1 && !Fade(*this, 10)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    default:
        UpdateCommonAction();
        return;
    }
}
