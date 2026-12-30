#include "fighters/namazu_object_skills.h"
#include "fighters/namazu_object_spells.h"
#include "fighters/namazu_object_story.h"

void NamazuObject::Update() {
    using namespace namazu_objects;
    using ObjectMotion::Move;
    using ObjectMotion::AdvanceLifetime;
    using ObjectSetup::StartMotion;

    // Actions 816 and 857 use the same expansion step. A shared local keeps
    // the single-precision rounding slots common to both paths in VC8.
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
            if (scale.x < 1) {
                scale.x += 0.02f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
            } else {
                scale.y = scale.x += 0.01f;
            }
            parameters[1] += 0.2f;
            StartMotion(*this);
            rotation.z = parameters[0];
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
            SteerShot(*this);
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
                SplitRock(*this, 810);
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

    // Each stopped rock notifies the fan once and then fades.
    case 811:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 0) {
                if (position.y <= GroundHeight()) {
                    action_data[0] = 1;
                    parameters[1] = 0;
                }
                if (sequence_time % 5 == 0) {
                    Scatter(*this, 811, 1, 4);
                }
                if (OutsideStage(*this)) {
                    action_data[0] = 1;
                    parameters[1] = 0;
                }
                StartMotion(*this);
            } else {
                if (action_data[1] == 0) {
                    action_data[1] = 1;
#ifndef TH123_MATCH_RETAIL_LAYOUT
                    if (!linked_parent) {
                        --lifetime;
                        return;
                    }
#endif
                    ++linked_parent->action_data[1];
                    Scatter(*this, 811, 8, 4);
                }
                speed.y = speed.x = 0;
                scale.y = scale.x *= 0.95f;
                if (scale.x <= 0.3f && !Fade(*this, 12)) {
                    --lifetime;
                    return;
                }
            }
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
            SetExtraBox(static_cast<int>(-32 * scale.x), 10, 0, -10,
                        static_cast<short>(rotation.z), 0, 0);
            if (!linked_parent) {
                --lifetime;
                return;
            }
            UpdateLink(*this);
            if (linked_parent->action_data[0] == 1) {
                collision_limit = 0;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 12:
            if (Interrupted(*this)) {
                for (int i = 0; i < 4; ++i) {
                    CreateEffect(201, position.x, position.y, direction, 1);
                }
                --lifetime;
                return;
            }
            if (sequence_time % 3 == 0) {
                SpawnMote(*this, 811, 13, 50);
            }
            if (position.x >= g_Camera.right || position.x <= g_Camera.left ||
                position.y >= g_Camera.top) {
                --lifetime;
                fighter->PlayCharacterSound(15);
                float args[] = {parameters[0], 0, 14};
                Spawn(811, position.x, position.y, direction, 1, args, 3);
                return;
            }
            StartMotion(*this);
            break;
        case 13:
            if (!Fade(*this, 13)) {
                --lifetime;
                return;
            }
            RisingMote(*this);
            break;
        case 14:
            if (action_data[0] == 0 &&
                ((fighter->action >= 50 && fighter->action <= 149) ||
                 action_data[1] >= action_data[4])) {
                action_data[0] = 1;
            }
            if (action_data[0] >= 1) {
                ++action_data[0];
                scale.y = scale.x *= 0.98f;
                if (action_data[0] >= 15 && !Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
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
                BurstMine(*this);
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
            if (sequence_time >= 4) {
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
            if (sequence_time >= 10) {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
            }
            if (sequence_time >= 30 && !Fade(*this, 6)) {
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
        if (sequence == 1) {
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
            SetExtraBox(0, static_cast<int>(scale.y * 5), static_cast<int>(scale.x * 100),
                        static_cast<int>(scale.y * -5), static_cast<short>(rotation.z), 0, 0);
            break;
        case 13:
            scale.y = scale.x *= 0.9f;
            if (scale.x <= 0.2f && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 14:
            burst_params = parameters;
            scale.y = scale.x += burst_params[1];
            burst_params[1] *= 0.85f;
            if (burst_params[1] <= 0.05f) {
                burst_params[1] = 0.05f;
            }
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
            OrbitTrail(*this);
            if (fighter->skill_levels[2] >= 4) {
                if (sequence_time >= 90) {
                    NextSequence();
                    return;
                }
            } else if (sequence_time >= 60) {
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
            OrbitTrail(*this);
            if (fighter->action != 540 || fighter->sequence == 0 || fighter->sequence == 3) {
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

    // The orb and its linked satellites.
    case 821:
        switch (sequence) {
        case 0:
            if ((fighter->action == 545 || fighter->action == 546 ||
                 fighter->action == 547 || fighter->action == 548) && fighter->sequence < 3) {
                OrbChildren(*this);
                SteerOrb(*this);
            } else {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.2f + 0.8f;
            } else {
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
            CheckGraze(20);
            if (collision_limit <= 0) {
                speed.x *= 0.95f;
                speed.y *= 0.95f;
                scale.y = scale.x *= 0.95f;
                if (scale.x < 0.1f) {
                    --lifetime;
                    return;
                }
                speed.x *= 0.98f;
                speed.y *= 0.98f;
                action_values[0] -= 25;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                }
                SetTrailAlpha(static_cast<unsigned char>(action_values[0]));
            } else if (linked_parent) {
                SeekOrb(*this);
            } else {
                ++action_data[0];
                if (action_data[0] >= 10) {
                    collision_limit = 0;
                }
                speed.x *= 0.98f;
                speed.y *= 0.98f;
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
    case 825:
        skill_index = 3;
        switch (sequence) {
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
        }
        if (OutsideStage(*this)) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    // Impact effects follow the active frame of the corresponding attack.
    case 848:
        switch (sequence) {
        case 1:
            FollowSource(0, 0);
            if (fighter->action != 300) {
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
                FollowDash(speed.x, *this);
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
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (sequence_time >= 90) {
                --lifetime;
                Scatter(*this, 850, 3, 4);
                return;
            }
            RollRock(*this);
            StartMotion(*this);
            rotation.z = parameters[0];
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
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 851:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (position.x > 1480 || position.x < -200) {
                --lifetime;
                return;
            }
            if (collision_limit > 0) {
                speed.x += 0.05f;
                speed.y = Sin(-parameters[0]) * 5 +
                          Sin(static_cast<float>(sequence_time * 3)) * action_values[1];
            }
            CheckGraze(10);
            if (collision_limit <= 0) {
                SpawnPuff(*this, 851);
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
        case 4:
            GrowEmitter(*this);
            if (action_data[0] <= 1) {
                FollowEmitter(*this);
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
            if (position.x > 1480 || position.x < -200) {
                --lifetime;
                return;
            }
            CloudTrail(*this, 852);
            if (collision == kHitContact || collision == kArmoredHit) {
                CatchTarget(*this);
                return;
            }
            if (collision_limit <= 0) {
                SpawnPuff(*this, 852);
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
            action_values[0] += action_values[1];
            if (linked_parent) {
                position.x = opponent->position.x + Cos(-action_values[0]) * parameters[0] * direction;
                position.y = opponent->position.y + Sin(-action_values[0]) * parameters[0] * 0.2f +
                             parameters[1];
                CloudLayer(*this, action_values[0]);
                if (sequence_time >= action_data[0] || linked_parent->action_data[0] == 1) {
                    if (!Fade(*this, 5)) {
                        --lifetime;
                        return;
                    }
                } else {
                    Brighten(*this, 10);
                }
            } else if (!Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            CloudPulse(*this);
            if (action_data[0] == 0) {
                DrainTarget(*this);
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
        case 1:
        case 2:
        case 3:
            if (sequence_time >= 90) {
                parameters[1] += 0.3f;
                if (collision_limit <= 0) {
                    --lifetime;
                    Scatter(*this, 853, 3, 4);
                    return;
                }
                if (OutsideStage(*this)) {
                    --lifetime;
                    return;
                }
            } else {
                RollRock(*this);
            }
            StartMotion(*this);
            rotation.z = parameters[0];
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
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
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
            GrowEmitter(*this);
            if (action_data[0] <= 1) {
                ++action_data[1];
                if (action_data[1] >= 210 || SpawnOnHit(0, 0, 0)) {
                    action_data[0] = 2;
                    return;
                }
                if (fighter->hp <= 0 || opponent->hp <= 0) {
                    action_data[0] = 2;
                }
                if (sequence_time % 4 == 0 && sequence_time >= 20) {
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
            parameters[0] += 2;
            if (linked_parent) {
                action_values[2] *= 0.95f;
                action_values[1] = 200 - action_values[2];
                position.x = opponent->position.x + Cos(-parameters[0]) * action_values[1] * direction;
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
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 3) {
            if (fighter->hp <= 0) {
                --lifetime;
                Scatter(*this, 856, 3, 4);
                return;
            }
            if (collision != kNoContact || sequence_time >= 180) {
                --lifetime;
                Scatter(*this, 856, 3, 4);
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
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time % 3 == 0) {
                SpawnMote(*this, 856, 13, 50);
            }
            if (position.x >= g_Camera.right || position.x <= g_Camera.left ||
                position.y >= g_Camera.top) {
                --lifetime;
                SplitRock(*this, 856);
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
    case 857:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (collision != kNoContact || sequence_time >= 180) {
                --lifetime;
                Scatter(*this, 857, 3, 4);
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
            break;
        case 12:
            if (action_data[0] == 0) {
                if (fighter->hp <= 0) {
                    collision_limit = 0;
                    action_data[0] = 1;
                }
                scale.x += 0.5f;
                if (scale.x >= 10) {
                    scale.x = 10;
                }
                scale.y = scale.x;
                CheckGraze(0);
                CheckCancel(3);
                SetExtraBox(0, static_cast<int>(scale.y * 5), static_cast<int>(scale.x * 100),
                            static_cast<int>(scale.y * -5), static_cast<short>(rotation.z), 0, 0);
            }
            if (action_data[0] == 1) {
                scale.x *= 0.98f;
                scale.y *= 0.85f;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 13:
            scale.y = scale.x *= 0.98f;
            if (scale.x <= 0.55f && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 14:
            ChargeBurst(*this);
            if (action_data[0] == 2) {
                scale.x *= 0.9f;
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 15:
            burst_params = parameters;
            scale.y = scale.x += burst_params[1];
            burst_params[1] *= 0.85f;
            if (burst_params[1] <= 0.05f) {
                burst_params[1] = 0.05f;
            }
            if (sequence_time >= 10 && !Fade(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1880 || position.x < -600 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 858:
        if (sequence == 1) {
            if (action_data[0] == 0) {
                if (channels.alpha <= 250) {
                    channels.alpha += 5;
                } else {
                    channels.alpha = 255;
                    collision_limit = 1;
                    action_data[0] = 1;
                }
            } else {
                CheckGraze(0);
                if (sequence_time % 3 == 0) {
                    SpawnMote(*this, 858, 3, 50);
                }
                if (collision != kNoContact) {
                    ++action_data[1];
                    if (action_data[1] >= 10) {
                        action_data[1] = 0;
                        collision = kNoContact;
                        collision_limit = 1;
                    }
                }
            }
            parameters[1] -= 2;
            if (fighter->hp <= 0 || opponent->hp <= 0) {
                NextSequence();
                return;
            }
            ++action_data[4];
            position.x = Cos(parameters[0] + action_data[4] * 6) * parameters[1] * direction +
                         action_values[0];
            position.y = Sin(parameters[0] + action_data[4] * 6) * parameters[1] + action_values[1];
            if (parameters[1] <= 100) {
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
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 900:
        switch (sequence) {
        case 0:
            Widen(*this);
            scale.y *= 0.98f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.y = scale.x += parameters[1];
            if (channels.alpha >= 3) {
                channels.alpha -= 3;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            BounceShard(*this, 0.25f);
            break;
        case 4:
        case 5:
            if (action_data[0] == 0) {
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                if (channels.alpha >= 13) {
                    channels.alpha -= 13;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (speed.y < 0 && position.y <= GroundHeight()) {
                action_data[0] = 1;
                speed.y *= -0.75f;
            }
            rotation.z += action_values[0];
            speed.y -= 0.25f;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 910:
        switch (sequence) {
        case 3:
            speed.y -= 0.2f;
            scale.y = scale.x += 0.01f;
            if (!Fade(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (fighter->IsHit() || collision_limit <= 0) {
                ScatterQuake(*this);
                --lifetime;
                return;
            }
            if (speed.y < 0 && position.y <= GroundHeight()) {
                ScatterQuake(*this);
                --lifetime;
                return;
            }
            speed.x *= 0.995f;
            speed.y -= 0.2f;
            break;
        case 5:
            if (action_data[0] == 0) {
                scale.x += 0.05f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                if (fighter->action == 720) {
                    if (fighter->sequence == 5 || fighter->sequence == 6) {
                        direction = fighter->direction;
                        position.x = fighter->position.x;
                        position.y = fighter->GroundHeight();
                    } else {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.x *= 0.99f;
                scale.y *= 0.98f;
                if (!Fade(*this, 15)) {
                    --lifetime;
                    return;
                }
                channels.green -= 15;
                channels.red -= 15;
            }
            break;
        }
        AdvanceStory(*this, 3);
        return;
    case 920:
        switch (sequence) {
        case 0:
            if (fighter->IsHit() || collision_limit <= 0) {
                speed.y = speed.x = 0;
                NextSequence();
                return;
            }
            if (position.x >= 1380 || position.x < -100 || position.y > 1000 ||
                position.y <= GroundHeight()) {
                NextSequence();
                speed.y = speed.x = 0;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        return;

    // The main rock reflects before checking its timer.
    case 930:
        switch (sequence) {
        case 0:
            CheckGraze(action_data[2]);
            if (collision_limit <= 0) {
                speed.y = speed.x = 0;
                NextSequence();
                return;
            }
            if (hp < 0) {
                NextSequence();
                return;
            }
            Ricochet(*this, speed.x);
            if (sequence_time >= static_cast<int>(parameters[3]) || fighter->IsHit()) {
                speed.y = speed.x = 0;
                collision_limit = 0;
                NextSequence();
                return;
            }
            parameters[0] = -Atan2(speed.y, speed.x);
            if (action_data[1] != 0 && sequence_time % 5 == 0) {
                float args[] = {parameters[0], 0, 3, parameters[3] * 0.2f};
                SpawnChild(930, position.x, position.y, direction, 1, args, 4);
            }
            if (sequence_time % 30 == 0) {
                SpawnRing(*this);
            }
            break;
        case 2:
            ExpandRing(*this);
            break;
        case 3:
            if (action_data[0] == 0) {
                if (!linked_parent) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
                if (collision_limit <= 0 || sequence_time >= parameters[3] || fighter->IsHit()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                if (!Fade(*this, 10)) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.red -= 10;
            }
            break;
        case 4:
            CheckGraze(5);
            TurnTowardOpponent(0, 2, 180);
            parameters[1] *= 0.98f;
            if (parameters[1] <= 3) {
                parameters[1] = 3;
            }
            StartMotion(*this);
            if (collision_limit <= 0) {
                speed.y = speed.x = 0;
                SetSequence(1);
                return;
            }
            if (sequence_time % 20 == 0) {
                float args[] = {0, 0, 5};
                SpawnChild(930, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time >= static_cast<int>(parameters[3]) || fighter->IsHit()) {
                speed.y = speed.x = 0;
                collision_limit = 0;
                SetSequence(1);
                return;
            }
            if (sequence_time % 30 == 0) {
                SpawnRing(*this);
            }
            break;
        case 5:
            scale.y = scale.x += 0.025f;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            break;
        case 6:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x + direction * (Cos(-parameters[0]) * 300);
            position.y = fighter->position.y + 100 + Sin(-parameters[0]) * 200;
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 60) {
                LaunchRock(*this);
                --lifetime;
                return;
            }
            break;
        }
        AdvanceStory(*this, 6);
        return;

    // The first three variants land and rebound. The fourth rises.
    case 940:
        RainShard(*this, 0.1f, 50, 3, 0.2f);
        return;
    case 941:
        RainShard(*this, 0.075f, 30, 2, 0.1f);
        return;
    case 942:
        RainShard(*this, 0.05f, 20, 2, 0.075f);
        return;
    case 943:
        RainShard(*this, 0, 0, 0, 0);
        return;
    case 944:
        scale.y = scale.x += 0.2f;
        if (!Fade(*this, 15)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 949:
        Countdown(*this);
        return;
    case 970:
        switch (sequence) {
        case 0:
        case 1:
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.98f;
            ObjectMotion::Accumulate(rotation.z, action_values[0]);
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
                ShardPosition(*this);
            }
            if (action_data[0] == 1) {
                ++action_data[1];
                ShardPosition(*this);
                action_data[0] = 2;
            }
            if (action_data[0] == 2) {
                ShardPosition(*this);
                if (channels.alpha <= 5) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 5;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 971:
        if (sequence == 0) {
            StartMotion(*this);
            parameters[1] *= 0.97f;
            speed.y *= 0.2f;
            SpinDown(*this, action_values[0], 0.98f);
            scale.y = scale.x += 0.01f;
            if (!Fade(*this, 5)) {
                --lifetime;
                return;
            }
            Move(*this);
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
            Widen(*this);
            scale.y *= 0.98f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.y = scale.x += parameters[1];
            if (channels.alpha >= 3) {
                channels.alpha -= 3;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
            } else {
                --lifetime;
                return;
            }
            BounceShard(*this, 0.25f);
            break;
        case 4:
        case 5:
            if (action_data[0] == 0) {
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                if (channels.alpha >= 13) {
                    channels.alpha -= 13;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (speed.y < 0 && position.y <= GroundHeight()) {
                action_data[0] = 1;
                speed.y *= -0.75f;
            }
            rotation.z += action_values[0];
            speed.y -= 0.25f;
            break;
        }
        AdvanceStory(*this, 3);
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
