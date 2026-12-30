#include "fighters/suika_object_motion.h"
#include "fighters/suika_object_skills.h"
#include "fighters/suika_object_fire.h"
#include "fighters/suika_object_layers.h"
#include "fighters/suika_object_spells.h"
#include "fighters/suika_object_story.h"
#include "fighters/suika_object_storm.h"

void SuikaObject::Update() {
    using namespace suika_objects;
    using ObjectMotion::Move;
    using ObjectMotion::AdvanceLifetime;
    using ObjectSetup::StartMotion;
    using ObjectSetup::RandomStep;

    const int& weather = fighter->weather;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 0, 5)) {
                --lifetime;
                return;
            }
            Bounce(*this);
            if (collision != kNoContact) {
                ShotHit(*this);
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            scale.y = scale.x -= 0.01f;
            if (!FadeBlue(*this, 8)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x += 0.06f;
            if (!FadeBlue(*this, 12)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (SpawnOnHit(0, 2, 3)) {
                --lifetime;
                return;
            }
            if (collision != kNoContact) {
                ScatterShot(*this);
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            scale.y = scale.x *= 0.95f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 5) {
            scale.y = scale.x += 0.01f;
            rotation.z += action_values[0];
            SlowTo(*this, 0.5f, 1);
            if (!FadeRed(*this, 8)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 6) {
            scale.y = scale.x += 0.15f;
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 7) {
            scale.y = scale.x += 0.15f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 801:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(1, 3, 5)) {
                --lifetime;
                return;
            }
            if (speed.x > 2.5f) {
                speed.x -= 1;
            } else {
                speed.x = 2.5f;
            }
            speed.y -= 0.6f;
            float args[] = {static_cast<float>(RandomRange(360)), 10, 4};
            Spawn(801, position.x, position.y, direction, 1, args, 3);
            if (sequence_time >= 30) {
                RingShot(*this);
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            if (SpawnOnHit(0, 1, 0)) {
                --lifetime;
                return;
            }
            if (parameters[1] > 2) {
                parameters[1] -= 1;
            }
            StartMotion(*this);
            if (collision_limit <= 0 || sequence_time >= 60) {
                collision_limit = 0;
                scale.y = scale.x *= 0.85f;
                if (scale.x <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 3) {
            scale.y = scale.x += 0.3f;
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 2) {
            --lifetime;
        }
        return;
    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (!UpdateSparks(*this)) {
            --lifetime;
            return;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 811:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            ChainFlame(*this, 3);
        }
        if (sequence == 1) {
            parameters[1] *= 0.9f;
            StartMotion(*this);
            if (channels.alpha < 10) {
                --lifetime;
                return;
            }
            channels.alpha -= 10;
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
        }
        if (sequence == 2) {
            scale.y = scale.x += 0.4f;
            if (!FadeRed(*this, 30)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            ChainFlame(*this, 4);
        }
        if (sequence == 4) {
            RestoreHits(*this);
        }
        if (Advance()) {
            --lifetime;
        }
        if (Beginning(*this, 1)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 4)) {
            --lifetime;
            return;
        }
        if (Beginning(*this, 5)) {
            --lifetime;
        }
        return;
    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0 || sequence == 1) {
            if (SpawnOnHit(0, 2, 0)) {
                --lifetime;
                return;
            }
            if (speed.y > 3) {
                action_values[0] = -0.1f;
            }
            if (speed.y < -3) {
                action_values[0] = 0.1f;
            }
            speed.y += action_values[0];
            if (hp < 0 || collision != kNoContact) {
                KnockBack(*this);
                return;
            }
        }
        if (sequence == 2 || sequence == 3) {
            if (fighter->action > 49 && fighter->action < 150) {
                for (int i = 0; i < 2; ++i) {
                    CreateEffect(201, position.x, position.y, direction, 1);
                }
                --lifetime;
                return;
            }
            if (hp < 0 || collision != kNoContact) {
                KnockBack(*this);
                return;
            }
            if (sequence == 2) {
                speed.y -= 0.3f;
                if (position.y + speed.y <= GroundHeight()) {
                    position.y = GroundHeight();
                    NextSequence();
                    speed.y = 0;
                    speed.x = RandomRange(4) + 6.0f;
                    return;
                }
            }
            if (sequence == 3) {
                if (position.y < GroundHeight() || hp < 0 || collision != kNoContact) {
                    KnockBack(*this);
                    return;
                }
                if (position.y > GroundHeight()) {
                    SetSequence(2);
                    return;
                }
            }
        }
        if (sequence == 4 || sequence == 5) {
            speed.y -= 0.5f;
            if (speed.y < 0 && position.y + speed.y <= GroundHeight()) {
                position.y = GroundHeight();
                speed.x = 0;
                speed.y = 0;
                SetSequence(6);
                return;
            }
        }
        if (sequence == 7 && !FadeRed(*this, 30)) {
            --lifetime;
            return;
        }
        Move(*this);
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 813:
        if (sequence == 0) {
            if (SpawnOnHit(0, 2, 3) || NewVortex(*this)) {
                --lifetime;
                return;
            }
            StartVortex(*this, true);
        }
        if (sequence == 1) {
            if (NewVortex(*this)) {
                sequence_time = action_data[1] + 1;
                return;
            }
            rotation.z += 40;
            if (sequence_time <= action_data[1]) {
                PullVortex(*this, false, 813);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 2) {
            rotation.z += 40;
            scale.y = scale.x -= 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            StartVortex(*this, false);
        }
        if (sequence == 4) {
            rotation.z += 40;
            if (sequence_time <= 120 && collision_limit > 0) {
                PullVortex(*this, true, 813);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 5) {
            rotation.z += 40;
            scale.y = scale.x -= 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 815:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z += 40;
            if (SpawnOnHit(1, 2, 2)) {
                --lifetime;
                return;
            }
            FireTrail(*this, 50, 1);
            CheckGraze(5);
            if (collision != kNoContact || position.y <= GroundHeight()) {
                FireBurst(*this, 1, 6, 60, 20);
                --lifetime;
                return;
            }
            break;
        case 1:
            rotation.z += 40;
            if (SpawnOnHit(1, 2, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(10);
            CheckCancel(3);
            FireTrail(*this, 75, 1.5f);
            if (collision != kNoContact || position.y <= GroundHeight()) {
                FireBurst(*this, 1.5f, 8, 45, 25);
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += 40;
            if (SpawnOnHit(1, 3, 5)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            CheckCancel(10);
            FireTrail(*this, 100, 2);
            if (collision != kNoContact || position.y <= GroundHeight()) {
                FireBurst(*this, 2, 10, 36, 30);
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.4f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!SpinFragment(*this, 0.85f)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            break;
        case 5:
            if (!SpinFragment(*this, 0.85f)) {
                --lifetime;
                return;
            }
            speed.y -= 0.1f;
            break;
        case 6:
            parameters[1] -= 0.25f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            if (parameters[1] <= 6 && !BurnOut(*this, 15, 15, true)) {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (SpawnOnHit(0, 2, 5) || !FireActive(*this)) {
                --lifetime;
                return;
            }
            ChargeFire(*this, 50, 8, 15, false);
            if (sequence_time >= (3 - (fighter->skill_levels[4] >= 4)) * 15) {
                BoostFire(*this);
                return;
            }
            if (fighter->action_data[1] == 1) {
                ReleaseFire(*this, 0);
                --lifetime;
                return;
            }
            break;
        case 8:
            if (SpawnOnHit(0, 2, 5) || !FireActive(*this)) {
                --lifetime;
                return;
            }
            ChargeFire(*this, 75, 4, 17, false);
            if (sequence_time >= (3 - (fighter->skill_levels[4] >= 4)) * 20) {
                BoostFire(*this);
                return;
            }
            if (fighter->action_data[1] == 1) {
                ReleaseFire(*this, 1);
                --lifetime;
                return;
            }
            break;
        case 9:
            if (SpawnOnHit(0, 2, 5) || !FireActive(*this)) {
                --lifetime;
                return;
            }
            ChargeFire(*this, 100, 2, 19, true);
            if (fighter->action_data[1] == 1) {
                ReleaseFire(*this, 2);
                --lifetime;
                return;
            }
            break;
        case 10:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            OrbitFire(*this);
            // Keep the color and alpha exits here. VC8 shares this tail
            // with the next linked particle.
            if (channels.green >= 20) {
                channels.green -= 20;
                channels.blue -= 20;
            } else if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 11:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            ScatterFire(*this);
            if (channels.green >= 30) {
                channels.green -= 30;
                channels.blue -= 30;
            } else if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 12:
            scale.y = scale.x -= 0.05f;
            if (!BurnOut(*this, 128, 80, true)) {
                --lifetime;
                return;
            }
            break;
        case 13:
            scale.y = scale.x += 0.5f;
            if (!BurnOut(*this, 30, 30, true)) {
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1460 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 816:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            CheckCancel(3);
            if (action_data[0] == 0 && !DriftPhase(*this)) {
                return;
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.9f;
                if (!FadeAlpha(*this, 15)) {
                    --lifetime;
                    return;
                }
            }
            StartMotion(*this);
            parameters[1] *= 0.96f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            Move(*this);
        }
        if (sequence == 1) {
            if (!FadeAlpha(*this, 13)) {
                --lifetime;
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y -= 0.1f;
            Move(*this);
        }
        if (sequence == 2) {
            parameters[1] *= 0.9f;
            StartMotion(*this);
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
        }
        if (sequence == 3) {
            scale.y = scale.x += 0.4f;
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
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
            OrbitRing(*this);
            if (fighter->action_values[0] <= 0) {
                --lifetime;
                return;
            }
            break;
        case 1:
        case 2:
            DriftRing(*this, true, true);
            if (sequence_time >= 2 && !FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            if (sequence_time >= 60 || collision_limit <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time % 2 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), RandomRange(5) + 2.0f, 4};
                Spawn(817, position.x, position.y, direction, 1, args, 3);
            }
            Move(*this);
            break;
        case 4:
            DriftRing(*this, false, true);
            if (sequence_time >= 0 && !FadeAlpha(*this, 8)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            DriftRing(*this, false, false);
            if (sequence_time <= 10) {
                if (channels.alpha <= 220) {
                    channels.alpha += 30;
                } else {
                    channels.alpha = 255;
                }
            } else if (!FadeAlpha(*this, 5)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 818:
        if (sequence == 0 || sequence == 3) {
            if (SpawnOnHit(0, 2, 3) || NewMist(*this)) {
                --lifetime;
                return;
            }
            LaunchMist(*this);
        }
        if (sequence == 1) {
            rotation.z += 40;
            if (sequence_time <= action_data[1]) {
                if (NewMist(*this)) {
                    sequence_time = action_data[1] + 1;
                    return;
                }
                if (SpawnOnHit(0, 2, 3)) {
                    --lifetime;
                    return;
                }
                MistCloud(*this);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 2) {
            rotation.z -= 40;
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 4) {
            rotation.z += 40;
            if (sequence_time <= 120 && collision_limit > 0) {
                PullVortex(*this, true, 818);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
        }
        if (sequence == 5) {
            rotation.z += 40;
            scale.y = scale.x -= 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 7) {
            if (collision_limit <= 0 || sequence_time >= 15) {
                NextSequence();
                return;
            }
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 8) {
            scale.y = scale.x *= 0.9f;
            speed.x = 0;
            speed.y = 0;
            collision_limit = 0;
            if (!FadeBlue(*this, 20)) {
                --lifetime;
                return;
            }
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 820: {
        // Binding the source scale before dispatch keeps the x87 operand
        // order here and in the later layer expansions.
        const Vec2& size = scale;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            scale.y *= 0.98f;
            scale.x += 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            DriftFlake(*this);
            if (!FadeAlpha(*this, 5)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x = size.x + parameters[1];
            parameters[1] *= 0.92f;
            if (parameters[1] < 0.01f) {
                parameters[1] = 0.01f;
            }
            if (!FadeAlpha(*this, 5)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            speed.y -= 0.75f;
            if (speed.y < 0 && position.y < GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }
    case 821: {
        const Vec2& size = scale;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z -= 2;
            if (SpawnOnHit(1, 4, 4)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            CheckCancel(1);
            LayerTrail(*this, 821, 5, false);
            speed.y -= 0.8f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                LayerImpact(*this, 821, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            scale.y = scale.x += 0.2f;
            if (sequence_time >= 3 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 7:
            RisingLayer(*this, 0.1f);
            if (sequence_time >= 30 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            RisingLayer(*this, 0.2f);
            if (sequence_time >= 5 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            SpinLayer(*this);
            if (sequence_time >= 0 && !FadeAlpha(*this, 8)) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            break;
        case 5:
        case 8:
            SpreadLayer(*this, size);
            if (sequence_time >= 10 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            CheckGraze(3);
            CheckCancel(1);
            if (collision_limit <= 0) {
                SmallImpact(*this, 821, false);
                --lifetime;
                return;
            }
            LayerTrail(*this, 821, 10, true);
            speed.y -= 0.4f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                SmallImpact(*this, 821, true);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    }
    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            scale.x += 0.1f;
            if (scale.x > 2) {
                scale.x = 2;
            }
            scale.y = scale.x;
            CheckGraze(2);
            if (collision != kNoContact) {
                MistHit(*this);
                --lifetime;
                return;
            }
            SeekMist(*this);
            break;
        case 1:
            scale.x += 0.01f;
            scale.y += 0.0f;
            speed.x *= 0.9f;
            speed.y += 0.15f;
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Beginning(*this, 2)) {
            --lifetime;
        }
        return;
    case 823:
        switch (sequence) {
        case 0:
            rotation.z += 40;
            if (fighter->action == 570 || fighter->action == 571) {
                if (fighter->sequence != 1) {
                    action_data[0] = 1;
                }
            } else {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                DrawMist(*this);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            rotation.z += 40;
            scale.y = scale.x -= 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (action_data[0] == 0) {
                if (channels.alpha <= 225) {
                    channels.alpha += 30;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (!FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            OrbitMist(*this);
            if (fighter->action != 570 && fighter->action != 571) {
                --lifetime;
                return;
            }
            parameters[1] *= 0.92f;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 848:
        switch (sequence) {
        case 0:
            if (frame <= 15) {
                FollowSource(0, 0);
            }
            if ((fighter->action != 302 || fighter->sequence != 0 || fighter->frame >= 8) && frame < 16) {
                SetFrame(16);
                return;
            }
            break;
        case 1:
            scale.y = scale.x *= 0.95f;
            if (sequence_time >= 12 && !FadeTrail(*this, 12)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.y = scale.x += 0.1f;
            if (sequence_time >= 12 && !FadeTrail(*this, 12)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (frame <= 15) {
                FollowSource(0, 0);
            }
            if ((fighter->action != 302 || fighter->sequence != 1) && frame < 16) {
                SetFrame(16);
                return;
            }
            break;
        case 4:
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 0 && !FadeTrail(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            FollowSource(0, 0);
            if (fighter->action != 321 && fighter->action != 322) {
                --lifetime;
                return;
            }
            break;
        case 6:
            FollowSource(0, 0);
            if (fighter->action != 304 && fighter->action != 418) {
                --lifetime;
                return;
            }
            break;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (frame == 0 && frame_time == 0 && sequence_time == 0) {
            --lifetime;
        }
        return;
    case 850:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (action_data[0] == 0) {
                if (fighter->action == 600) {
                    if (fighter->sequence == 2) {
                        GatherOrb(*this);
                    }
                    if (fighter->sequence == 3) {
                        LiftOrb(*this, true);
                    }
                } else {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 1) {
                StartMotion(*this);
                Move(*this);
                if (position.y <= GroundHeight() || collision_limit <= 0) {
                    OrbImpact(*this);
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 2) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (linked_parent) {
                if (action_data[0] == 0) {
                    GatherParticle(*this, 5625);
                    if (sequence_time >= 60 && !FadeAlpha(*this, 10)) {
                        --lifetime;
                        return;
                    }
                    Move(*this);
                }
                if (action_data[0] == 1) {
                    position.x = linked_parent->position.x + action_values[0];
                    position.y = linked_parent->position.y + action_values[1];
                }
            } else {
                ReleaseParticle(*this);
                if (!FadeAlpha(*this, 5)) {
                    --lifetime;
                    return;
                }
                Move(*this);
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 851:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            if (fighter->action != 601 || fighter->sequence != 3 || fighter->frame != 2) {
                --lifetime;
                return;
            }
            SpellFlash(*this, true);
        }
        AdvanceLifetime(*this);
        return;
    case 852:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            scale.y = scale.x += 0.4f;
            if (!FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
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
            if (action_data[0] == 0) {
                ProtectOpponent(*this);
                if (fighter->action == 603) {
                    if (fighter->sequence == 4) {
                        GatherThrow(*this);
                    }
                    if (fighter->sequence == 5) {
                        LiftOrb(*this, false);
                    }
                } else {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 1) {
                ProtectOpponent(*this);
                position.x = opponent->position.x;
                position.y = opponent->position.y + 100;
                if (opponent->action != 88) {
                    if (weather == Character::kShortenOnCardUse && !fighter->weather_immunity) {
                        ApplyDamage(6250, 700, 1, true);
                    } else {
                        ApplyDamage(5000, 700, 1, true);
                    }
                    OrbImpact(*this);
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] == 2) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (linked_parent) {
                if (action_data[0] == 0) {
                    GatherParticle(*this, 10000);
                    if (sequence_time >= 60 && !FadeAlpha(*this, 10)) {
                        --lifetime;
                        return;
                    }
                    Move(*this);
                }
                if (action_data[0] == 1) {
                    position.x = linked_parent->position.x + action_values[0];
                    position.y = linked_parent->position.y + action_values[1];
                }
            } else {
                ReleaseParticle(*this);
                if (!FadeAlpha(*this, 5)) {
                    --lifetime;
                    return;
                }
                Move(*this);
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 854:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action != 604 || fighter->sequence != 3 || fighter->frame != 2) {
                --lifetime;
                return;
            }
            SpellFlash(*this, false);
            break;
        case 1:
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 855:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.6f;
            if (!FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            speed.y -= 0.5f;
            rotation.z += action_values[0];
            if (speed.y < 0 && position.y + speed.y <= GroundHeight()) {
                speed.y *= -0.75f;
            }
            if (sequence_time >= action_data[0] && !FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (!FadeAlpha(*this, 4)) {
                --lifetime;
                return;
            }
            rotation.z += action_values[0];
            action_values[0] *= 0.9f;
            scale.y = scale.x += 0.005f;
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        case 3:
            if (frame_time == 0) {
                FlameWave(*this);
            }
            if (position.x > 1480 || position.x < -200 || position.y != GroundHeight()) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            scale.x += 0.025f;
            scale.y *= 0.99f;
            if (!FadeAlpha(*this, 6)) {
                --lifetime;
                return;
            }
            break;
        case 5:
            StartMotion(*this);
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time % 5 == 0) {
                FlameTrail(*this);
            }
            if (sequence_time >= parameters[3]) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 6:
            scale.y = scale.x -= 0.05f;
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 7:
            scale.y = scale.x += 0.4f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (!SpinFragment(*this, 0.95f)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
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
            CheckGraze(0);
            if (collision != kNoContact) {
                collision = kNoContact;
            }
            scale.y = scale.x += 0.3f;
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 1:
            CheckCancel(0);
            TurnTowardOpponent(0, 360, 100);
            StartMotion(*this);
            if (sequence_time >= 300) {
                --lifetime;
                return;
            }
            if (sequence_time % 2 == 0) {
                FormCloud(*this);
            }
            Move(*this);
            break;
        case 2:
            StartMotion(*this);
            parameters[1] -= 0.1f;
            if (parameters[1] <= 0) {
                parameters[1] = 0;
            }
            if (action_data[0] == 0) {
                if (channels.alpha <= 126) {
                    channels.alpha += 2;
                } else {
                    channels.alpha = 128;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1 && !FadeAlpha(*this, 5)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            parameters[1] *= 0.9f;
            StartMotion(*this);
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x * 0.25f;
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 857: {
        const Vec2& size = scale;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z -= 2;
            CheckGraze(0);
            CheckCancel(5);
            LayerTrail(*this, 857, 5, false);
            speed.y -= 0.8f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                LayerImpact(*this, 857, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            scale.y = scale.x += 0.2f;
            if (sequence_time >= 3 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 7:
            RisingLayer(*this, 0.1f);
            if (sequence_time >= 30 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            RisingLayer(*this, 0.2f);
            if (sequence_time >= 30 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            SpinLayer(*this);
            if (sequence_time >= 0 && !FadeAlpha(*this, 8)) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            break;
        case 5:
        case 8:
        case 10:
            SpreadLayer(*this, size);
            if (sequence_time >= 10 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            CheckGraze(3);
            CheckCancel(1);
            if (collision_limit <= 0) {
                SmallImpact(*this, 857, false);
                --lifetime;
                return;
            }
            LayerTrail(*this, 857, 10, true);
            speed.y -= 0.15f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                SmallImpact(*this, 857, true);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 9:
            rotation.z -= 2;
            CheckGraze(0);
            CheckCancel(5);
            LayerTrail(*this, 857, 5, false);
            speed.y -= 0.35f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                LayerImpact(*this, 857, true);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    }
    case 858:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            parameters[1] *= 0.9f;
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            StartMotion(*this);
            if (!FadeTrail(*this, 5)) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        case 1:
            scale.y = scale.x *= 0.85f;
            if (scale.x < 0.5f && !FadeTrail(*this, 50)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.y = scale.x += 0.4f;
            if (scale.x > 2 && !FadeTrail(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (sequence_time % 3 == 0) {
                float args[] = {static_cast<float>(RandomRange(360)), static_cast<float>(RandomRange(5)), 0};
                Spawn(858, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time >= 36) {
                --lifetime;
                return;
            }
            parameters[1] *= 0.9f;
            StartMotion(*this);
            Move(*this);
            break;
        case 4:
            if (!FadeTrail(*this, 20)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 862:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (!UpdateSparks(*this)) {
            --lifetime;
            return;
        }
        if (sequence == 6) {
            DriftFlake(*this);
            if (!FadeAlpha(*this, 5)) {
                --lifetime;
                return;
            }
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 900:
        switch (sequence) {
        case 0:
            rotation.z += 40;
            if (fighter->hp <= 0 || fighter->action != 710 || fighter->sequence >= 2) {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                StoryVortex(*this, 900, 0.05f, 8);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            rotation.z += 40;
            scale.y = scale.x -= 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            // The retail trail check also tests for sequence zero.
            if (Beginning(*this, 0)) {
                SetTrail(990, 15, 5, 1, kBlendAdd);
            }
            if (sequence_time >= 60 || collision != kNoContact || fighter->hp <= 0) {
                StopVortexShot(*this);
                return;
            }
            if (fighter->action == 710 && fighter->sequence >= 2) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                parameters[1] *= 0.98f;
                StartMotion(*this);
                if (parameters[1] <= 0.1f) {
                    StopVortexShot(*this);
                    return;
                }
            }
            break;
        case 3:
            scale.y = scale.x *= 0.95f;
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 901:
        switch (sequence) {
        case 0:
            rotation.z -= 40;
            if (fighter->hp <= 0 || fighter->action != 711 || fighter->sequence >= 2) {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                StoryVortex(*this, 901, 0.25f, 5);
            } else {
                scale.y = scale.x -= 0.1f;
                if (scale.x <= 0) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            rotation.z -= 40;
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 20)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            // The retail trail check also tests for sequence zero.
            if (Beginning(*this, 0)) {
                SetTrail(990, 15, 5, 1, kBlendAdd);
            }
            if (collision != kNoContact || fighter->hp <= 0) {
                StopVortexShot(*this);
                return;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            break;
        case 3:
            scale.y = scale.x *= 0.95f;
            if (!FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 910: {
        const Vec2& size = scale;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            rotation.z -= 2;
            if (fighter->hp <= 0) {
                float args[3];
                for (int i = 0; i < 5; ++i) {
                    ScatterLayer(*this, 910, args);
                }
                --lifetime;
                return;
            }
            CheckGraze(0);
            CheckCancel(0);
            LayerTrail(*this, 910, 10, false);
            speed.y -= 0.8f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                LayerImpact(*this, 910, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            scale.y = scale.x += 0.2f;
            if (sequence_time >= 3 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 2:
        case 7:
            RisingLayer(*this, 0.1f);
            if (sequence_time >= 30 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            RisingLayer(*this, 0.2f);
            if (sequence_time >= 10 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            SpinLayer(*this);
            if (sequence_time >= 0 && !FadeAlpha(*this, 8)) {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            break;
        case 5:
        case 8:
            SpreadLayer(*this, size);
            if (sequence_time >= 10 && !FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (fighter->hp <= 0) {
                SmallImpact(*this, 910, false);
                --lifetime;
                return;
            }
            CheckGraze(5);
            CheckCancel(1);
            if (collision_limit <= 0) {
                SmallImpact(*this, 910, false);
                --lifetime;
                return;
            }
            LayerTrail(*this, 910, 10, true);
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight() && sequence_time >= 2) {
                SmallImpact(*this, 910, true);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 9:
            if (fighter->hp <= 0 || position.x < -100 || position.x > 1380) {
                --lifetime;
                return;
            }
            SetVelocity(0, parameters[1]);
            if (sequence_time % 20 == 0) {
                LayerRain(*this);
            }
            position.x += direction * speed.x;
            break;
        }
        AdvanceLifetime(*this);
        return;
    }
    case 920:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.6f;
            if (!FadeAlpha(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 2:
            parameters[1] *= 0.95f;
            StartMotion(*this);
            if (!FadeAlpha(*this, 4)) {
                --lifetime;
                return;
            }
            rotation.z += action_values[0];
            action_values[0] *= 0.9f;
            scale.y = scale.x += 0.005f;
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 921:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence == 0) {
            switch (g_Difficulty) {
            case 3: TurnTowardOpponent(0, 1, 100); break;
            case 2: TurnTowardOpponent(0, 0.6f, 100); break;
            case 1: TurnTowardOpponent(0, 0.3f, 100); break;
            }
            if (fighter->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time % 5 == 0) {
                StoryFlame(*this);
            }
            if (sequence_time >= parameters[3]) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            scale.y = scale.x -= 0.05f;
            if (!FadeRed(*this, 20)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            scale.y = scale.x += 0.4f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
        }
        if (sequence == 3) {
            if (!SpinFragment(*this, 0.95f)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
        }
        if (sequence == 4) {
            CheckGraze(5);
            if (collision != kNoContact) {
                NextSequence();
                speed.x = 0;
                speed.y = 1;
            }
        }
        if (sequence == 5) {
            scale.y = scale.x *= 0.92f;
            if (!FadeRed(*this, 10)) {
                --lifetime;
                return;
            }
        }
        if (position.x > 1380 || position.x < -100 || position.y > 1060 || position.y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 930:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            RisingMist(*this, 1);
            if (sequence_time >= 5 && !FadeAlpha(*this, 3)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            if (action_data[0] == 0) {
                if (channels.alpha <= 220) {
                    channels.alpha += 35;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] >= 1 && !FadeAlpha(*this, 4)) {
                --lifetime;
                return;
            }
            scale.y = scale.x -= 0.005f;
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            scale.y = scale.x += 0.005f;
            break;
        case 2:
            RisingMist(*this, 1);
            if (sequence_time >= 5 && !FadeAlpha(*this, 3)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (sequence_time % 3 == 0) {
                EmitMist(*this);
            }
            StartMotion(*this);
            parameters[1] *= 0.96f;
            if (sequence_time >= 45) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            MistCore(*this);
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.9f;
                if (!FadeAlpha(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    case 940:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (position.x > 1380 || position.x < -100 || position.y > 1460 || position.y < -100) {
                --lifetime;
                return;
            }
            rotation.z += 40;
            if (action_data[0] == 0) {
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                    return;
                }
                StormTrail(*this, 50);
                if (position.y <= GroundHeight() || position.x < 0 || position.x > 1280) {
                    StormImpact(*this, 90);
                    --lifetime;
                    return;
                }
            } else {
                collision_limit = 0;
                if (channels.alpha >= 6) {
                    scale.y = scale.x *= 0.99f;
                    channels.alpha -= 6;
                    channels.green -= 5;
                    channels.blue -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (position.x > 1380 || position.x < -100 || position.y > 1460 || position.y < -100) {
                --lifetime;
                return;
            }
            rotation.z += 40;
            if (action_data[0] == 0) {
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                    return;
                }
                StormTrail(*this, 100);
                if (position.y <= GroundHeight() || position.x < 0 || position.x > 1280) {
                    StormImpact(*this, 180);
                    --lifetime;
                    return;
                }
            } else {
                collision_limit = 0;
                if (channels.alpha >= 6) {
                    scale.y = scale.x *= 0.99f;
                    channels.alpha -= 6;
                    channels.green -= 5;
                    channels.blue -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (position.x > 1380 || position.x < -100 || position.y > 1460 || position.y < -100) {
                --lifetime;
                return;
            }
            rotation.z += 40;
            if (action_data[0] == 0) {
                if (fighter->hp <= 0) {
                    action_data[0] = 1;
                    return;
                }
                StormTrail(*this, 150);
                if (position.y <= GroundHeight() || position.x < 0 || position.x > 1280) {
                    StormImpact(*this, 210);
                    --lifetime;
                    return;
                }
            } else {
                collision_limit = 0;
                if (channels.alpha >= 6) {
                    scale.y = scale.x *= 0.99f;
                    channels.alpha -= 6;
                    channels.green -= 5;
                    channels.blue -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            scale.y = scale.x += 0.4f;
            if (!FadeRed(*this, 15)) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!SpinFragment(*this, 0.85f)) {
                --lifetime;
                return;
            }
            StartMotion(*this);
            break;
        case 5:
            if (!SpinFragment(*this, 0.85f)) {
                --lifetime;
                return;
            }
            speed.y -= 0.1f;
            break;
        case 6:
            parameters[1] -= 0.25f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            if (parameters[1] <= 6 && !BurnOut(*this, 15, 15, true)) {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (fighter->hp <= 0 || fighter->action != 751) {
                --lifetime;
                return;
            }
            ChargeStorm(*this, 200, 50);
            switch (g_Difficulty) {
            case 1: StormRays(*this, 4, 90); break;
            case 0: StormRays(*this, 3, 120); break;
            }
            StormSpark(*this);
            if (fighter->sequence == 2 && fighter->frame >= 1) {
                ReleaseStorm(*this, 7, 0);
                --lifetime;
                return;
            }
            break;
        case 8:
            if (fighter->hp <= 0 || fighter->action != 751) {
                --lifetime;
                return;
            }
            ChargeStorm(*this, 300, 200);
            StormRays(*this, 5, 72);
            StormSpark(*this);
            if (fighter->sequence == 2 && fighter->frame >= 1) {
                ReleaseStorm(*this, 8.5f, 1);
                --lifetime;
                return;
            }
            break;
        case 9:
            if (fighter->hp <= 0 || fighter->action != 751) {
                --lifetime;
                return;
            }
            ChargeStorm(*this, 200, 50);
            StormRays(*this, 6, 60);
            StormSpark(*this);
            if (fighter->sequence == 2 && fighter->frame >= 1) {
                ReleaseStorm(*this, 10, 2);
                --lifetime;
                return;
            }
            break;
        case 10:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            OrbitFire(*this);
            if (!BurnOut(*this, 20, 20, false)) {
                --lifetime;
                return;
            }
            break;
        case 11:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            ScatterFire(*this);
            if (!BurnOut(*this, 30, 20, false)) {
                --lifetime;
                return;
            }
            break;
        case 12:
            scale.y = scale.x -= 0.05f;
            if (!BurnOut(*this, 128, 80, true)) {
                --lifetime;
                return;
            }
            break;
        case 13:
            scale.y = scale.x += 0.5f;
            if (!BurnOut(*this, 30, 30, true)) {
                --lifetime;
                return;
            }
            break;
        case 14:
            if (fighter->hp <= 0) {
                action_data[0] = 1;
            }
            if (action_data[0] == 0) {
                StormCore(*this);
            } else {
                collision_limit = 0;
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
        case 15:
            scale.y = scale.x += 0.75f;
            if (!FadeTrail(*this, 10)) {
                --lifetime;
                return;
            }
            break;
        case 16:
            if (action_data[0] == 0) {
                scale.y = scale.x += action_values[0];
                action_values[0] *= 0.9f;
                // High alpha values can wrap before the transition to fading.
                if (channels.alpha >= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else {
                scale.y = scale.x += 0.005f;
                if (!FadeAlpha(*this, 5)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 17:
            if (action_data[0] == 0) {
                if (collision != kNoContact || fighter->hp <= 0 || !linked_parent || sequence_time >= 55) {
                    action_data[0] = 1;
                    scale.y = scale.x *= 2;
                    speed.x = 0;
                    speed.y = 0;
                    collision_limit = 0;
                }
            } else {
                scale.y = scale.x *= 0.9f;
                if (!FadeTrail(*this, 10)) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 18:
            rotation.z -= 20;
            if (action_data[0] == 0) {
                if (fighter->hp <= 0 || fighter->action != 751) {
                    action_data[0] = 2;
                }
                scale.x += 0.1f;
                if (scale.x >= 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                AttachStorm(*this);
                if (fighter->sequence == 2 && fighter->frame >= 1) {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1 && !FadeAlpha(*this, 10)) {
                --lifetime;
                return;
            }
            if (action_data[0] == 2) {
                scale.y = scale.x += 0.1f;
                if (!FadeAlpha(*this, 5)) {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;
    case 998:
        rotation.z += 5;
        if (sequence == 0) {
            if (fighter->action > 153 && fighter->action < 158) {
                position.x = fighter->position.x + direction * 57;
                position.y = fighter->position.y + 60;
            }
            if (fighter->action > 149 && fighter->action < 154) {
                position.x = fighter->position.x + direction * 57;
                position.y = fighter->position.y + 94;
            }
            if (fighter->action == 158) {
                position.x = fighter->position.x + direction * 57;
                position.y = fighter->position.y + 100;
            }
            if (fighter->action < 150 || fighter->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1 && !FadeAlpha(*this, 10)) {
            --lifetime;
            return;
        }
        AdvanceLifetime(*this);
        return;
    case 999:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            RisingMist(*this, 1);
            if (sequence_time >= 5 && !FadeAlpha(*this, 3)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            RisingMist(*this, 0);
            if (sequence_time >= 2 && !FadeAlpha(*this, 12)) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;
    default:
        UpdateCommonAction();
    }
}
