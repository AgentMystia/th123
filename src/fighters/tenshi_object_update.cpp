#include "fighters/tenshi.h"
#include "core/math.h"
#include <cmath>
// Match VC8's out-of-line fabs(float) calls within the inlined pillar logic.
#pragma inline_depth(0)
#include "fighters/tenshi_object_skills.h"
#include "fighters/tenshi_object_pillar.h"
#include "fighters/tenshi_object_beam.h"
#include "fighters/tenshi_object_spells.h"
#include "fighters/tenshi_object_story.h"
#include "fighters/tenshi_object_storm.h"
#include "fighters/tenshi_object_columns.h"

void TenshiObject::Update() {
    using namespace tenshi_objects;
    using ObjectMotion::Move;
    using ObjectMotion::AdvanceLifetime;
    using ObjectSetup::StartMotion;
    using ObjectSetup::RandomStep;

    switch (action) {
    case 800:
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
            StartMotion(*this);
            rotation.z = parameters[0];
            if (collision != kNoContact) {
                NextSequence();
                float rebound = RandomStep(50, 0.1f);
                speed.x = -rebound - 2;
                speed.y = RandomStep(50, 0.1f) + 4;
                return;
            }
            Move(*this);
            break;
        case 1:
            speed.y -= 0.4f;
            rotation.z += 12;
            if (!Fade(*this, 10)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            scale.y = scale.x -= 0.005f;
            if (frame >= 1 && !FadeBlue(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            action_values[0] += 6;
            if (action_values[0] > 90) {
                action_values[0] = 90;
            }
            scale.y = scale.x += Cos(action_values[0]) * 0.2f + 0.01f;
            if (!FadeBlue(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            Accelerate(*this);
            if (collision != kNoContact) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                CheckGraze(15);
                if (collision_limit > 0) {
                    parameters[1] = 3;
                    if (action_data[0] >= 5 || collision == kGrazed) {
                        action_data[0] = 0;
                        collision = kNoContact;
                        if (collision_limit <= 3) {
                            short current = frame;
                            NextSequence();
                            SetFrame(current);
                            return;
                        }
                    }
                    ++action_data[0];
                } else {
                    SetSequence(7);
                    Fragments(*this, 6);
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 5:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            Accelerate(*this);
            if (collision != kNoContact) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                CheckGraze(15);
                if (collision_limit > 0) {
                    parameters[1] = 3;
                    if (action_data[0] >= 5) {
                        action_data[0] = 0;
                        collision = kNoContact;
                    }
                    ++action_data[0];
                } else {
                    SetSequence(7);
                    Fragments(*this, 6);
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 6:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            if (collision != kNoContact) {
                NextSequence();
                Fragments(*this, 4);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 8:
            speed.y -= 0.35f;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1260 || position.y < -200) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 801:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            if (collision_limit <= 0) {
                float args[] = {0, 0, 1};
                Spawn(801, position.x, position.y, direction, 1, args, 3);
                args[2] = 2;
                Spawn(801, position.x, position.y, direction, 1, args, 3);
                args[2] = 3;
                for (int i = 0; i < 6; ++i) {
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(10) + 5.0f;
                    Spawn(801, position.x, position.y, direction, 1, args, 3);
                }
                --lifetime;
                return;
            }
            if (position.x < -100 || position.x > 1380 || position.y > 960 || position.y < -200) {
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.y = scale.x += 0.1f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.85f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (sequence_time >= 20 && !FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (action_data[0] == 0) {
                if (!HoldingRing(*this)) {
                    action_data[0] = 2;
                    return;
                }
                StartMotion(*this);
                parameters[1] -= 3;
                if (parameters[1] < 0) {
                    parameters[1] = 0;
                    action_data[0] = 1;
                    ReleaseRing(*this);
                    return;
                }
                action_values[0] += direction * speed.x;
                action_values[1] += speed.y;
                FollowOffset(*this);
            }
            if (action_data[0] == 1) {
                if (!HoldingRing(*this)) {
                    action_data[0] = 2;
                    return;
                }
                FollowOffset(*this);
                speed.x = 0;
                speed.y = 0;
                if (HoldingRing(*this) && fighter->sequence == 3) {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 2) {
                speed.x = 0;
                speed.y = 0;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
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
    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0: {
            StartMotion(*this);
            int limit = 20;
            if (fighter->skill_levels[0] >= 2) {
                limit = 25;
            }
            if (fighter->skill_levels[0] >= 4) {
                limit = 35;
            }
            if (sequence_time >= limit) {
                --lifetime;
                return;
            }
            if (sequence_time % 5 == 0) {
                GroundWave(*this, 810);
            }
            Move(*this);
            break;
        }
        case 1:
            AtGround(*this);
            speed.y -= 3;
            speed.x -= 0.5f;
            if (speed.x < 0.25f) {
                speed.x = 0.25f;
            }
            if (speed.y < -0.25f) {
                speed.y = -0.25f;
            }
            if (sequence_time >= 20) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                }
            }
            Move(*this);
            break;
        case 2:
        case 3:
        case 4:
            rotation.z += action_values[1];
            speed.y -= 0.25f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (sequence_time >= 3) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 811:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 2:
        case 3:
        case 4:
            rotation.z += action_values[1];
            speed.y -= 0.25f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            FloatDust(*this);
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (sequence_time >= 3) {
                --lifetime;
                return;
            }
            break;
        case 7:
            if ((fighter->action >= 500 && fighter->action <= 699 && fighter->sequence == 0 &&
                 fighter->frame == 0) || fighter->IsHit()) {
                --lifetime;
                return;
            }
            if (sequence_time == 60) {
                Quake(*this);
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 812:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 4, 5) || fighter->attack_frame->unknown_a0[0] >= 1) {
                --lifetime;
                return;
            }
            rotation.z = Sin(sequence_time * 8.0f) * 20;
            if (collision_limit >= 1 && sequence_time % 3 == 0) {
                float args[] = {rotation.z, 0, 2};
                Spawn(812, position.x, position.y, direction, 1, args, 3);
            }
            if (action_data[0] == 0) {
                CheckGraze(0);
                RearmKeystone(*this);
                parameters[1] -= 0.4f;
                if (parameters[1] <= 0) {
                    SendBack(*this);
                }
            } else {
                parameters[0] = -Atan2(fighter->position.y + 100 - position.y,
                                       direction * (fighter->position.x - position.x));
                parameters[1] += 0.75f;
                if (parameters[1] >= 25) {
                    parameters[1] = 25;
                }
                if (CatchKeystone(*this)) {
                    if (fighter->IsGrounded()) {
                        fighter->SetAction(514);
                    } else {
                        fighter->SetAction(514, 1);
                    }
                    --lifetime;
                    return;
                }
                RearmKeystone(*this);
            }
            StartMotion(*this);
            Move(*this);
            break;
        case 1:
            scale.y = scale.x += 0.02f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            StartMotion(*this);
            speed.x *= 0.2f;
            Move(*this);
            break;
        case 2:
            scale.y = scale.x += 0.02f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 815:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            AtGround(*this);
            speed.y -= 0.5f;
            if (position.y <= GroundHeight()) {
                LandStone(*this, 5);
                return;
            }
            Move(*this);
            break;
        case 1:
        case 2:
        case 3:
            rotation.z += action_values[1];
            speed.y -= 0.5f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 4:
            FloatDust(*this);
            if (sequence_time >= 0) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
        case 6:
            AtGround(*this);
            if (!StoneExpired(*this, 60)) {
                Move(*this);
            } else {
                SetSequence(7);
                return;
            }
            break;
        case 7:
            if (SinkStone(*this)) {
                Move(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            AtGround(*this);
            speed.y -= 0.5f;
            if (position.y <= GroundHeight()) {
                LandStone(*this, 9);
                return;
            }
            Move(*this);
            break;
        case 9:
        case 10:
            AtGround(*this);
            if (!StoneExpired(*this, 30)) {
                Move(*this);
            } else {
                SetSequence(11);
                return;
            }
            break;
        case 11:
            if (SinkStone(*this)) {
                Move(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100) {
            --lifetime;
            return;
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
            if (fighter->unknown_91a <= 0 || opponent->hp <= 0 || SpawnOnHit(0, 0, 0)) {
                action_data[0] = 1;
            }
            parameters[0] -= 3;
            if (action_data[0] == 0) {
                OrbitFighter(*this);
                if (fighter->unknown_91c == 1) {
                    AimStone(*this);
                    return;
                }
                if (fighter->unknown_91c == 2) {
                    LaunchOrbit(*this);
                    return;
                }
            } else {
                fighter->unknown_920[0] = 0;
                BreakOrbit(*this);
                --lifetime;
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (collision != kNoContact) {
                BreakOrbit(*this);
                --lifetime;
                return;
            }
            StartMotion(*this);
            Move(*this);
            if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            parameters[0] -= 10;
            CheckGraze(5);
            ++action_data[4];
            if (collision != kNoContact || action_data[4] >= (fighter->skill_levels[5] + 1) * 30) {
                BreakOrbit(*this);
                --lifetime;
                return;
            }
            OrbitForward(*this);
            if (position.x > 1580 || position.x < -300 ||
                position.y > 1200 || position.y < -300) {
                --lifetime;
                return;
            }
            break;
        case 3:
        case 4:
            rotation.z += action_values[1];
            speed.y -= 0.25f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 817: {
        // VC8 loads velocity.x after converting the direction in both stages.
        // The landing check uses a different spill slot when speed.y is read directly.
        const Vec2& velocity = speed;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (fighter->action != 530 && fighter->action != 531) {
                ShatterPillar(*this);
                --lifetime;
                return;
            }
            if (fighter->frame <= 9) {
                FollowHand(*this);
            } else {
                ThrowPillar(*this);
                return;
            }
            position.x += direction * velocity.x;
            position.y += velocity.y;
            break;
        case 2:
            scale.y = scale.x -= 0.005f;
            if (frame >= 1 && !FadeBlue(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            action_values[0] += 6;
            if (action_values[0] > 90) {
                action_values[0] = 90;
            }
            scale.y = scale.x += Cos(action_values[0]) * 0.2f + 0.01f;
            if (!FadeBlue(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (NewPillar(*this)) {
                ShatterPillar(*this);
                --lifetime;
                return;
            }
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            mask->position.x = position.x;
            position.x += direction * velocity.x;
            position.y += speed.y;
            if (position.y <= GroundHeight()) {
                LandPillar(*this);
                return;
            }
            if (position.x > 1340 || position.x < -60) {
                --lifetime;
                return;
            }
            break;
        case 5: {
            if (NewPillar(*this)) {
                ShatterPillar(*this);
                --lifetime;
                return;
            }
            if (SpawnOnHit(1, 2, 5)) {
                --lifetime;
                return;
            }
            if (opponent->hp <= 0) {
                ShatterPillar(*this);
                --lifetime;
                return;
            }
            const int level = fighter->skill_levels[9];
            const int first = (12 - level) * 10;
            const int second = (16 - level) * 15;
            const int third = (21 - level) * 20;
            const int last = (level + 8) * 60;
            if (action_data[0] == 0) {
                if (PillarStruck(*this)) {
                    BreakPillar(*this, 0);
                    --lifetime;
                    return;
                }
                if (sequence_time >= first) {
                    action_data[0] = 1;
                    PillarPulse(*this, false);
                }
            }
            if (action_data[0] == 1) {
                if (sequence_time >= second) {
                    action_data[0] = 2;
                    PillarPulse(*this, false);
                }
                if (PillarStruck(*this)) {
                    BreakPillar(*this, 1);
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 2) {
                GrowTo(*this, 0.05f, 1.25f);
                if (sequence_time >= third) {
                    action_data[0] = 3;
                    PillarPulse(*this, false);
                }
                if (PillarStruck(*this)) {
                    BreakPillar(*this, 2);
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 3) {
                GrowTo(*this, 0.05f, 1.5f);
                if (sequence_time >= last) {
                    PillarPulse(*this, true);
                    --lifetime;
                    return;
                }
                if (PillarStruck(*this)) {
                    BreakPillar(*this, 4);
                    --lifetime;
                    return;
                }
            }
            break;
        }
        case 6:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            PillarAura(*this);
            break;
        case 7:
        case 8:
            speed.y -= 0.35f;
            rotation.z = action_values[0];
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 9:
            if (parameters[1] > 0) {
                if (sequence_time % 7 == 0) {
                    PillarQuake(*this);
                }
            } else {
                --lifetime;
                return;
            }
            break;
        case 10:
            scale.y = scale.x += 0.02f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            StartMotion(*this);
            speed.y *= 0.1f;
            Move(*this);
            break;
        case 11:
        case 12:
            CheckGraze(0);
            if (sequence_time >= 2) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        if (sequence_time == 0 && frame_time == 0 && frame == 0 && sequence == 12) {
            --lifetime;
        }
        return;
    }
    case 820:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 4:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->frame >= 2) {
                    scale.y = scale.x *= 0.98f;
                    if (scale.x <= 0.5f) {
                        if (channels.alpha < 15) {
                            --lifetime;
                            return;
                        }
                        channels.green -= 15;
                        channels.blue -= 15;
                        channels.alpha -= 15;
                    }
                } else if (sequence_time % 20 == 0) {
                    float args[] = {rotation.z, 0, 2};
                    SpawnChild(820, position.x, position.y, direction, layer, args, 3);
                }
            } else {
                scale.y = scale.x *= 0.9f;
                if (scale.x <= 0.1f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
        case 5:
            if (linked_parent) {
                position.x = linked_parent->position.x + action_values[0];
                position.y = linked_parent->position.y + action_values[1];
                if (frame == 0) {
                    action_values[2] += 0.1f;
                    scale.y = action_values[2] * action_values[3];
                    if (action_values[2] >= 1) {
                        action_values[2] = 1;
                        scale.y = action_values[3];
                        NextFrame();
                        collision_limit = 1;
                        return;
                    }
                }
                if (frame == 1) {
                    CheckGraze(0);
                }
            } else if (frame < 2) {
                SetFrame(2);
                collision_limit = 0;
            }
            if (frame == 2) {
                if (!FadeBeam(*this)) {
                    --lifetime;
                    return;
                }
                scale.y *= 0.95f;
                if (scale.y <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            scale.y = scale.x += 0.1f;
            if (!FadeBeam(*this)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (action_data[0] == 0) {
                if (HoldingBeam(*this)) {
                    if (fighter->sequence >= 4) {
                        action_data[0] = 2;
                        return;
                    }
                    StartMotion(*this);
                    parameters[1] -= 3;
                    if (parameters[1] < 0) {
                        parameters[1] = 0;
                        action_data[0] = 1;
                        return;
                    }
                    action_values[0] += direction * speed.x;
                    action_values[1] += speed.y;
                    FollowOffset(*this);
                } else {
                    SpawnOnHit(0, 3, 5);
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 1) {
                if (HoldingBeam(*this)) {
                    if (fighter->sequence >= 4) {
                        action_data[0] = 2;
                        return;
                    }
                    FollowOffset(*this);
                    if (sequence_time % 2 == 0 && action_values[2] < 180) {
                        BeamPair(*this);
                    }
                } else {
                    SpawnOnHit(0, 3, 5);
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 2) {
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
        return;
    case 821:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
        case 9:
            if (fighter->action < 545 || fighter->action > 549) {
                SpawnOnHit(0, 2, 5);
                SplitRing(*this);
                --lifetime;
                return;
            }
            if (channels.alpha <= 235) {
                channels.alpha += 20;
            } else {
                channels.alpha = 255;
            }
            if (fighter->sequence <= 1) {
                SpreadRing(*this);
            }
            if (fighter->sequence == 2) {
                WindRing(*this);
                return;
            }
            break;
        case 2:
        case 3:
        case 10:
        case 11:
            if (SpawnOnHit(0, 2, 5)) {
                SplitRing(*this);
                --lifetime;
                return;
            }
            SpinRing(*this);
            if (std::fabs(fighter->position.y + 100 - position.y) <= 50) {
                CloseRing(*this);
                --lifetime;
                return;
            }
            CheckGraze(0);
            action_values[2] *= 0.75f;
            break;
        case 4:
        case 5:
        case 6:
            rotation.z += action_values[1];
            speed.y -= 0.25f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 7:
        case 12:
            scale.y = scale.x += 0.4f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            StartMotion(*this);
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            scale.y *= 0.9f;
            scale.x += 0.1f;
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 822:
        switch (sequence) {
        case 0:
        case 4:
            if (frame <= 8) {
                CheckGraze(0);
                CheckCancel(0);
                if (SpawnOnHit(0, 2, 5)) {
                    SetFrame(9);
                    collision_limit = 0;
                    return;
                }
            }
            break;
        case 1:
        case 2:
        case 5:
        case 6:
            CheckGraze(0);
            CheckCancel(2);
            parameters[1] -= 0.25f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            if (SpawnOnHit(0, 2, 5)) {
                SetSequence(3);
                collision_limit = 0;
                return;
            }
            if ((sequence == 2 || sequence == 6) &&
                sequence_time >= static_cast<int>(parameters[3])) {
                NextSequence();
                return;
            }
            break;
        case 9:
        case 10:
        case 11:
            if (action_data[0] == 0) {
                CheckGraze(0);
                CheckCancel(2);
                if (SpawnOnHit(0, 2, 5)) {
                    --lifetime;
                    return;
                }
                if (sequence_time >= static_cast<int>(parameters[3]) || collision_limit <= 0) {
                    EndWind(*this);
                }
                if (RandomRange(100) <= 20) {
                    float args[4];
                    args[1] = RandomRange(3) + 6.0f;
                    args[2] = 3;
                    args[3] = 0;
                    args[0] = static_cast<float>(RandomRange(360));
                    if (args[0] >= 0 && args[0] <= 180) {
                        Spawn(848, position.x, GroundHeight(), direction, 1, args, 3);
                    } else {
                        Spawn(848, position.x, GroundHeight(), direction, -1, args, 3);
                    }
                }
            } else {
                parameters[1] *= 0.92f;
                scale.y = scale.x *= 0.97f;
                if (channels.alpha < 15) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 15;
            }
            StartMotion(*this);
            break;
        case 12:
        case 13:
            if (action_data[0] == 0) {
                CheckGraze(10);
                if (SpawnOnHit(0, 2, 5)) {
                    --lifetime;
                    return;
                }
                if (sequence_time >= static_cast<int>(parameters[3]) || collision_limit <= 0) {
                    EndWind(*this);
                }
                CheckCancel(3);
                if (collision == kGrazed || collision == kClashWon || collision == kClashLost) {
                    EndWind(*this);
                }
                if (collision != kNoContact) {
                    ++action_data[1];
                    if (action_data[1] >= 6) {
                        action_data[1] = 0;
                        collision = kNoContact;
                    }
                }
                WindDust(*this);
            } else {
                parameters[1] *= 0.92f;
                scale.y = scale.x *= 0.97f;
                if (channels.alpha < 15) {
                    --lifetime;
                    return;
                }
                channels.alpha -= 15;
            }
            StartMotion(*this);
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
        }
        if (Beginning(*this, 4)) {
            --lifetime;
        }
        if (Beginning(*this, 5)) {
            --lifetime;
        }
        if (Beginning(*this, 8)) {
            --lifetime;
        }
        if (Beginning(*this, 9)) {
            --lifetime;
        }
        return;
    case 825:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            parameters[1] *= 0.98f;
            StartMotion(*this);
            scale.y = scale.x += 0.005f;
            if (channels.alpha >= 8) {
                channels.alpha -= 8;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 827:
        if (sequence == 0) {
            scale.y = scale.x += 0.02f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            StartMotion(*this);
            speed.y *= 0.2f;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 848:
        switch (sequence) {
        case 0:
            if (fighter->action != 307) {
                --lifetime;
                return;
            }
            OrbitDash(*this);
            if (fighter->frame >= 7) {
                scale.x *= 0.85f;
                scale.y += 0.1f;
                if (scale.x < 0.05f) {
                    --lifetime;
                    return;
                }
            } else {
                position.x = fighter->position.x + direction * (Cos(action_values[0]) * parameters[1]);
                position.y = fighter->position.y + 100 + Sin(action_values[0]) * (parameters[1] * 0.5f) +
                             Cos(action_values[0]) * parameters[1] * 0.25f;
            }
            break;
        case 1:
        case 3:
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (action_data[0] == 0) {
                if (action_values[0] != 0) {
                    action_values[0] *= 0.85f;
                    if (action_values[0] <= 0.01f) {
                        action_values[0] = 0;
                    }
                }
                scale.y = scale.x = 1 - action_values[0];
                if (fighter->action == 522 || fighter->action == 523) {
                    FollowSource(0, 0);
                    if (fighter->sequence == 0 && fighter->frame >= 13) {
                        action_data[0] = 1;
                    }
                } else if (fighter->action == 547 || fighter->action == 548) {
                    FollowSource(0, 0);
                    if (fighter->sequence == 3 && fighter->frame >= 2) {
                        action_data[0] = 1;
                    }
                } else if (fighter->action == 528 || fighter->action == 529) {
                    FollowSource(0, 0);
                    if (fighter->sequence == 0 && fighter->frame >= 13) {
                        action_data[0] = 1;
                    }
                    if (fighter->sequence != 0) {
                        action_data[0] = 1;
                    }
                } else if (fighter->action == 502 || fighter->action == 503) {
                    FollowSource(0, 0);
                    if (fighter->sequence == 0 && fighter->frame >= 14) {
                        action_data[0] = 1;
                    }
                    if (fighter->sequence != 0) {
                        action_data[0] = 1;
                    }
                } else if (fighter->action == 414 || fighter->action == 415) {
                    FollowSource(0, 0);
                    if (fighter->sequence == 3 && fighter->frame >= 2) {
                        action_data[0] = 1;
                    }
                } else if (fighter->action == 404 || fighter->action == 405 || fighter->action == 406) {
                    FollowSource(0, 0);
                    if (fighter->sequence == 0 && fighter->frame >= 15) {
                        action_data[0] = 1;
                    }
                    if (fighter->sequence == 1 && fighter->frame >= 13) {
                        action_data[0] = 1;
                    }
                } else if (fighter->action == 542 || fighter->action == 543) {
                    FollowSource(0, 0);
                    if (fighter->sequence >= 4) {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.x += 0.1f;
                scale.y *= 0.95f;
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
            if (Beginning(*this, 1)) {
                --lifetime;
            }
        }
        return;
    case 850:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            StartMotion(*this);
            if (sequence_time >= 80) {
                --lifetime;
                return;
            }
            if (sequence_time % 20 == 0) {
                GroundWave(*this, 850);
            }
            Move(*this);
            if (sequence_time <= 20) {
                if (position.x > 1240) {
                    position.x = 1240;
                }
                if (position.x < 40) {
                    position.x = 40;
                }
            }
            break;
        case 1:
            AtGround(*this);
            speed.y -= 3;
            speed.x -= 0.5f;
            if (speed.x < 0.25f) {
                speed.x = 0.25f;
            }
            if (speed.y < -0.25f) {
                speed.y = -0.25f;
            }
            if (sequence_time >= 20) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                }
            }
            Move(*this);
            break;
        case 2:
        case 3:
        case 4:
            rotation.z += action_values[1];
            speed.y -= 0.25f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (sequence_time >= 3) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 851:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x -= 0.005f;
            parameters[1] *= 0.85f;
            if (!FadeRed(*this, 5)) {
                --lifetime;
                return;
            }
            if (parameters[1] <= 0.1f) {
                parameters[1] = 0;
            }
            if (sequence_time == 5) {
                if (parameters[1] != 0) {
                    float args[] = {0, parameters[1], 0};
                    Spawn(851, position.x, position.y, 1, 1, args, 3);
                } else {
                    BurstFlare(*this);
                }
            }
            break;
        case 1:
            scale.y = scale.x += 0.1f;
            if (!FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.y = scale.x += 0.005f;
            if (sequence_time >= 30 && !FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x *= 0.99f;
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            scale.y = scale.x += 0.2f;
            if (!FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (sequence_time >= 20 && !FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 852:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            FloatDust(*this);
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            StartMotion(*this);
            parameters[1] *= 0.98f;
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            scale.y = scale.x += 0.02f;
            if (!Fade(*this, 4)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.92f;
            if (parameters[1] < 0.05f) {
                parameters[1] = 0.05f;
            }
            if (!Fade(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (fighter->action != 602 || fighter->sequence > 1) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 853:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0 || opponent->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time == 120) {
                fighter->ShakeCamera(3);
            }
            if (sequence_time == 240) {
                fighter->ShakeCamera(7);
                fighter->PlayCharacterSound(18);
            }
            if (sequence_time == 420) {
                fighter->ShakeCamera(10);
                fighter->PlayCharacterSound(54);
            }
            for (int i = 0; i < 10; ++i) {
                if (sequence_time == 420 + i * 10) {
                    QuakeImpact(*this, 6);
                    if (sequence_time == 420 + i * 10 && i % 2 == 0) {
                        QuakeWave(*this, false);
                    }
                }
            }
            if (sequence_time == 520) {
                QuakeImpact(*this, 7);
                QuakeWave(*this, true);
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
        case 4:
            rotation.z += action_values[1];
            speed.y -= 0.25f;
            if (speed.y < 0 && position.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            FloatDust(*this);
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 6:
        case 7:
            if (sequence_time >= 3) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 854: {
        const Vec2& size = scale;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            BeamTrail(*this, 0.1f, 10, 5);
            if (sequence_time % 3 == 0) {
                BeamSpark(*this, false);
            }
            position.x += direction * speed.x * action_values[0];
            position.y += speed.y;
            break;
        case 1:
            scale.y *= 0.95f;
            scale.x += action_values[0];
            action_values[0] *= 0.95f;
            if (sequence_time >= 10 && !FadeSpark(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x = scale.y = size.y + action_values[0];
            action_values[0] *= 0.9f;
            if (sequence_time >= 10 && !FadeSpark(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            rotation.z += action_values[1];
            action_values[1] *= 0.99f;
            position.x = fighter->position.x + direction * (Cos(-parameters[0]) * parameters[1]);
            position.y = fighter->position.y + 100 + Sin(-parameters[0]) * parameters[1];
            parameters[1] *= 0.95f;
            if (action_data[0] == 0) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (parameters[1] <= 75 && !FadeSpark(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            Decelerate(*this, 0.9f, 0.1f);
            Move(*this);
            if (sequence_time >= 10) {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            Decelerate(*this, 0.9f, 0.5f);
            position.x += direction * speed.x * 0.15f;
            position.y += speed.y;
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 15 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            BeamTrail(*this, 0.01f, 0, 2);
            BeamSpark(*this, true);
            position.x += direction * speed.x * action_values[0];
            position.y += speed.y;
            break;
        case 7:
            Decelerate(*this, 0.9f, 0.1f);
            scale.x -= 0.01f;
            Move(*this);
            if (sequence_time >= 2) {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 8:
            Decelerate(*this, 0.8f, 0.5f);
            Move(*this);
            rotation.z += action_values[1];
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 5 && !Fade(*this, 8)) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    }
    case 855:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action != 605) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            if (fighter->sequence == 4) {
                NextSequence();
                return;
            }
            break;
        case 1:
            if (fighter->action != 605) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            if (fighter->sequence == 4 && fighter->frame >= 3) {
                RockShower(*this);
                --lifetime;
                return;
            }
            break;
        case 2:
        case 3:
        case 4:
            rotation.z += action_values[1];
            speed.y -= 0.2f;
            if (sequence_time >= 30) {
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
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
    case 856:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->unknown_920[1] <= 0) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            break;
        case 1:
            FloatDust(*this);
            if (sequence_time >= 0 && !Fade(*this, 5)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.98f;
            if (!FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.2f;
            if (!FadeRed(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 857:
        switch (sequence) {
        case 1:
            rotation.z += action_values[1];
            action_values[1] *= 0.99f;
            StartMotion(*this);
            parameters[1] *= 0.98f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (position.x > 1380 || position.x < -100 ||
                position.y > 1080 || position.y < -280) {
                --lifetime;
                return;
            }
            break;
        case 3:
        case 4:
            if (action_data[0] == 0) {
                rotation.z = parameters[0];
                position.x = fighter->position.x + direction * 90;
                position.y = fighter->position.y + 130;
                if ((fighter->action != 607 && fighter->action != 657) || fighter->sequence >= 2) {
                    action_data[0] = 1;
                    return;
                }
                BeamContact(*this);
            }
            if (action_data[0] == 1) {
                collision_limit = 0;
                scale.y *= 0.97f;
                if (!FadeSpark(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (linked_parent) {
                parameters[0] = linked_parent->parameters[0];
                if (linked_parent->action_data[0] == 0) {
                    if (sequence_time % 10 == 0) {
                        float args[] = {parameters[0], 0, 6};
                        Spawn(857, position.x, position.y, direction, 1, args, 3);
                    }
                } else {
                    action_data[0] = 1;
                }
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (action_data[0] == 0 && linked_parent->action_data[0] == 1) {
                    action_data[0] = 1;
                    return;
                }
            } else {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.98f;
                if (!FadeSpark(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            scale.y = scale.x += 0.4f;
            if (!FadeSpark(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 858:
        switch (sequence) {
        case 0:
        case 1:
            if (fighter->action == 608 && fighter->sequence == 1) {
                position.x = fighter->position.x;
                position.y = fighter->position.y;
            }
            break;
        case 2:
            if (fighter->action == 608 && fighter->sequence == 2) {
                position.x = fighter->position.x;
                position.y = fighter->position.y;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Beginning(*this, 1)) {
            --lifetime;
        }
        if (Beginning(*this, 2)) {
            --lifetime;
        }
        return;
    case 859:
        switch (sequence) {
        case 0:
            if (action_data[0] == 0) {
                speed.y += 0.1f;
                if (sequence_time % 4 == 0) {
                    HaloSpark(*this, 1, 5);
                }
                if (collision == kHitContact) {
                    CreateEffect(200, position.x, position.y, direction, 1);
                    CreateEffect(201, position.x, position.y, direction, 1);
                    CreateEffect(201, position.x, position.y, direction, 1);
                }
                if (collision == kBlocked) {
                    CreateEffect(201, position.x, position.y, direction, 1);
                }
                if (collision != kNoContact) {
                    HaloSpark(*this, 2, 15);
                    action_data[0] = 1;
                    return;
                }
            }
            if (action_data[0] == 1) {
                scale.y = scale.x += 0.05f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.01f;
            parameters[1] *= 0.99f;
            StartMotion(*this);
            break;
        }
        Move(*this);
        if (position.x > 1380 || position.x < -100 || position.y > 1000 || position.y < -400) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 900:
        switch (sequence) {
        case 0:
            if (action_data[2] < 3 && fighter->hp <= 0) {
                action_data[0] = 3;
            }
            if (action_data[0] == 0) {
                LaunchOrb(*this);
            }
            if (action_data[0] == 1) {
                FloatOrb(*this);
            }
            if (action_data[0] == 2) {
                ReleaseOrb(*this);
            }
            if (action_data[0] == 3) {
                scale.x *= 0.95f;
                scale.y += 0.1f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (action_data[0] == 0) {
                if (position.x > 1380 || position.x < -100 ||
                    position.y > 1000 || position.y < -200) {
                    --lifetime;
                    return;
                }
                if (collision != kNoContact || fighter->hp <= 0) {
                    action_data[0] = 1;
                    scale.x = 2;
                    scale.y = 2;
                }
                Move(*this);
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            scale.y = scale.x *= 0.95f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            rotation.z += action_values[0];
            action_values[0] *= 0.96f;
            speed.x *= 0.95f;
            speed.y += 0.1f;
            scale.y = scale.x += 0.01f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 920:
        switch (sequence) {
        case 0:
            position.y = GroundHeight() - action_values[0];
            action_values[0] *= 0.9f;
            if (action_values[0] <= 0.05f && action_values[0] > 0) {
                action_values[0] = 0;
                sequence_time = 0;
            }
            if (action_values[0] == 0 && sequence_time >= 30) {
                NextSequence();
                speed.y = RandomRange(70) + 10.0f;
                sequence_time = 0;
                return;
            }
            break;
        case 1:
            if (sequence_time >= 20) {
                collision_limit = 0;
            }
            speed.y *= 0.9f;
            if (speed.y <= 0.05f) {
                NextSequence();
                collision_limit = 0;
                speed.y = 0;
                return;
            }
            TrackSword(*this);
            break;
        case 2:
            TrackSword(*this);
            if ((fighter->action == 730 && fighter->sequence == 0) ||
                fighter->hp <= 0 || sequence_time >= 150) {
                NextSequence();
                fighter->unknown_8b0[action_data[0]] = -1;
                fighter->unknown_8e0[action_data[0]] = -1;
                return;
            }
            break;
        case 3:
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            if (SwordNearby(position, fighter)) {
                SwordBurst(*this);
                --lifetime;
                return;
            }
            if (collision_limit <= 0 || position.y <= GroundHeight()) {
                SwordBurst(*this);
                --lifetime;
                return;
            }
            if (position.x < -100 || position.x > 1380 || position.y > 960) {
                --lifetime;
                return;
            }
            break;
        case 5:
            scale.y = scale.x += 0.05f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.green -= 10;
                channels.blue -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (sequence_time >= 5) {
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
        case 7:
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (frame == 0) {
                if (SwordActive(*this)) {
                    StartMotion(*this);
                    parameters[1] -= 3;
                    if (parameters[1] < 0) {
                        parameters[1] = 0;
                        NextFrame();
                        return;
                    }
                    action_values[0] += direction * speed.x;
                    action_values[1] += speed.y;
                    FollowOffset(*this);
                } else {
                    SetFrame(2);
                    return;
                }
            }
            if (frame == 1) {
                if (SwordActive(*this)) {
                    FollowOffset(*this);
                    SwordCircle(*this);
                } else {
                    SetFrame(2);
                    return;
                }
            }
            if (frame == 2) {
                speed.x = 0;
                speed.y = 0;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 9:
            if (action_data[0] != 2 && fighter->hp <= 0) {
                action_data[0] = 2;
            }
            if (action_data[0] == 0) {
                speed.x *= 0.99f;
                mask->position.x = position.x;
                if (position.y + speed.y <= GroundHeight()) {
                    LandSword(*this);
                    return;
                }
            }
            if (action_data[0] == 2) {
                speed.x *= 0.98f;
                speed.y *= 0.98f;
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 10:
            if (action_data[0] == 0) {
                if (linked_parent) {
                    position.x = linked_parent->position.x;
                    position.y = GroundHeight();
                    if (linked_parent->position.y >= 255) {
                        channels.alpha = 0;
                    } else {
                        channels.alpha = static_cast<unsigned char>(255 - linked_parent->position.y);
                        scale.y = scale.x = (255 - linked_parent->position.y) * 0.5f / 255 + 1;
                        if (linked_parent->action_data[0] == 2) {
                            action_data[0] = 1;
                        }
                    }
                }
            } else {
                scale.x += 0.1f;
                scale.y += 0.1f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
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
    case 930:
        switch (sequence) {
        case 0:
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            speed.y -= 0.075f;
            if (collision_limit <= 0 || position.y <= GroundHeight()) {
                StormBurst(*this, 930, 1, 9);
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.y = scale.x += 0.05f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
                channels.green -= 5;
                channels.blue -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (sequence_time >= 20) {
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
        case 3:
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 940:
        switch (sequence) {
        case 0:
            if (fighter->action != 750) {
                --lifetime;
                return;
            }
            StormSource(*this);
            break;
        case 1:
            rotation.z += action_values[1];
            action_values[1] *= 0.99f;
            if (linked_parent) {
                position.x = linked_parent->position.x + direction * (Cos(-parameters[0]) * parameters[1]);
                position.y = linked_parent->position.y + Sin(-parameters[0]) * parameters[1];
                parameters[1] *= 0.95f;
                if (action_data[0] == 0) {
                    if (channels.alpha <= 245) {
                        channels.alpha += 10;
                    } else {
                        channels.alpha = 255;
                        action_data[0] = 1;
                    }
                } else if (parameters[1] <= 75 && !FadeSpark(*this, 15)) {
                    --lifetime;
                    return;
                }
            } else {
                if (!FadeSpark(*this, 30)) {
                    --lifetime;
                }
                return;
            }
            break;
        case 2:
            CheckGraze(2);
            if (collision != kNoContact || position.y <= GroundHeight() || StormOver(*this)) {
                StormBurst(*this, 940, 3, 2);
                --lifetime;
                return;
            }
            if (position.x < -100 || position.x > 1380 || position.y > 960) {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.05f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
                channels.green -= 5;
                channels.blue -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (sequence_time >= 20) {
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
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (linked_parent->frame >= 2) {
                scale.y = scale.x *= 0.98f;
            }
            break;
        case 7:
            if (frame <= 1 && StormOver(*this)) {
                collision_limit = 0;
                SetFrame(2);
                return;
            }
            if (linked_parent) {
                if (frame == 0) {
                    scale.y += 0.05f;
                    if (scale.y >= 1.5f) {
                        scale.y = 1.5f;
                        NextFrame();
                        collision_limit = 1;
                        return;
                    }
                }
                if (frame == 1) {
                    CheckGraze(0);
                }
            }
            if (frame == 2) {
                if (channels.green < 10) {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.blue -= 10;
                channels.alpha -= 10;
                scale.y *= 0.9f;
            }
            break;
        case 8:
            rotation.z += action_values[1];
            action_values[1] *= 0.99f;
            StartMotion(*this);
            parameters[1] *= 0.98f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1080 || position.y < -280) {
                --lifetime;
                return;
            }
            break;
        case 9:
        case 10:
            if (linked_parent) {
                rotation.z = parameters[0];
                position.x = linked_parent->position.x + direction * (Cos(-parameters[0]) * 100);
                position.y = linked_parent->position.y + Sin(-parameters[0]) * 100;
            }
            if (action_data[0] == 0) {
                if (StormOver(*this) || sequence_time > parameters[1]) {
                    action_data[0] = 1;
                    return;
                }
                if (sequence_time % 2 == 0) {
                    float args[3];
                    args[0] = parameters[0] + 20 - RandomRange(40);
                    args[1] = RandomRange(40) + 30.0f;
                    args[2] = 8;
                    Spawn(940, position.x, position.y, direction, 1, args, 3);
                }
                CheckGraze(0);
                CheckCancel(0);
                if (collision != kNoContact && ++action_data[1] >= 4) {
                    action_data[1] = 0;
                    collision = kNoContact;
                    collision_limit = 1;
                }
            }
            if (action_data[0] == 1) {
                collision_limit = 0;
                scale.y *= 0.97f;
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
        case 11:
            if (linked_parent) {
                parameters[0] = linked_parent->parameters[0];
                if (linked_parent->action_data[0] == 0 && sequence_time % 10 == 0) {
                    float args[] = {parameters[0], 0, 12};
                    Spawn(940, position.x, position.y, direction, 1, args, 3);
                }
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (action_data[0] == 0 && linked_parent->action_data[0] == 1) {
                    action_data[0] = 1;
                    return;
                }
            } else {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.95f;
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
        case 12:
            scale.y = scale.x += 0.4f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 13:
            TurnTowardOpponent(0, 0.2f, 100);
            if (sequence_time >= 240) {
                --lifetime;
                return;
            }
            break;
        case 14:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (sequence_time % 10 == 0) {
                if (action_values[0] <= parameters[3]) {
                    StormCircle(*this);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 15:
            if (fighter->hp <= 0 || sequence_time >= parameters[4] || !linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            StormSpiral(*this);
            break;
        case 18:
            scale.y = scale.x += 0.35f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 960:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            ColumnTint(*this, false);
            if (action_data[4] == 0) {
                if (!fighter->unknown_918) {
                    DropColumn(*this);
                    if (position.y <= 0) {
                        SetColumnHeight(*this, 0);
                        position.y = 0;
                        speed.y = 0;
                        if (fighter->cards == 1) {
                            if (fighter->hand[0].id >= 16 && fighter->hand[0].id <= 19 && g_StageId == 5) {
                                action_data[4] = 1;
                                return;
                            }
                            --lifetime;
                            return;
                        }
                    }
                    SetColumnHeight(*this, position.y);
                    fighter->unknown_890[sequence] = position.y;
                } else {
                    mask->position.y = -fighter->unknown_914;
                    FollowColumn(*this, false);
                }
            }
            if (action_data[4] == 1) {
                speed.x = 0;
                if (fighter->action == 99 && fighter->sequence >= 5) {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        position.y += speed.y;
        AdvanceLifetime(*this);
        return;
    case 961:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            ColumnTint(*this, false);
            if (!fighter->unknown_918) {
                DropColumn(*this);
                if (position.y <= 0) {
                    SetColumnHeight(*this, 0);
                    --lifetime;
                    return;
                }
                SetColumnHeight(*this, position.y);
                fighter->unknown_890[sequence] = position.y;
            } else {
                FollowColumn(*this, true);
            }
            break;
        }
        position.y += speed.y;
        AdvanceLifetime(*this);
        return;
    case 962:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            ColumnTint(*this, true);
            position.y = fighter->unknown_890[sequence];
            position.x = sequence * 160 + 80.0f;
            SetColumnHeight(*this, position.y);
            if (action_data[1] == 0) {
                if (fighter->action == 99 && fighter->action_data[0] == 0) {
                    ColumnDust(*this);
                }
                if (fighter->action != 99) {
                    action_data[1] = 1;
                    ClearMask();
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
    case 997:
        switch (sequence) {
        case 0:
            if (position.x > g_Camera.right && direction * speed.x > 0) {
                speed.x *= -1;
            }
            if (position.x < g_Camera.left && direction * speed.x < 0) {
                speed.x *= -1;
            }
            speed.y -= 0.25f;
            center.x = 3;
            center.y = 45;
            rotation.z -= 48;
            if (position.y <= 0) {
                speed.x = 0;
                speed.y = 0;
                position.y = 0;
                rotation.z = 0;
                NextSequence();
                fighter->unknown_92e = 2;
            }
            Move(*this);
            break;
        case 2:
            position.y = GroundHeight();
            if (fighter->action == 750) {
                --lifetime;
                return;
            }
            if (fighter->action_data[1] == 3 && action_data[0] == 0) {
                float args[] = {-90, 0, 4};
                SpawnChild(997, position.x, position.y, direction, 1, args, 3);
            }
            if (fighter->action_data[1] == 2 && sequence_time % 2 == 0) {
                float args[3];
                args[0] = -75.0f - RandomRange(30);
                args[1] = RandomRange(30) + 20.0f;
                args[2] = 3;
                Spawn(997, position.x, position.y, direction, 1, args, 3);
            }
            break;
        case 3:
            rotation.z += action_values[1];
            action_values[1] *= 0.99f;
            StartMotion(*this);
            parameters[1] *= 0.98f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            if (position.x > 1380 || position.x < -100 || position.y > 1080 || position.y < -280) {
                --lifetime;
                return;
            }
            break;
        case 4:
        case 5:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (fighter->action == 750) {
                --lifetime;
                return;
            }
            break;
        }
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
    default:
        UpdateCommonAction();
        return;
    }
}

#pragma inline_depth()
