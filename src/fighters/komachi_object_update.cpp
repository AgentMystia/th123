#include "fighters/komachi.h"

#include "core/math.h"
#include "fighters/komachi_object_motion.h"
#include "fighters/komachi_object_skills.h"
#include "fighters/komachi_object_spells.h"
#include "fighters/komachi_object_story.h"

#include <cmath>

// A spirit can be collected by the opening frames of action 412 or detonated
// during the short window set by the fighter. Its replacement depends on its type.
bool KomachiObject::TriggerSpirit() {
    float args[3];
    if (fighter->action == 412 && fighter->sequence <= 1 && action == 826) {
        args[0] = 0;
        args[1] = 1;
        args[2] = 3;
        Spawn(826, position.x, position.y, direction, 1, args, 3);
        return true;
    }
    if (fighter->spirit_trigger_time) {
        args[0] = 0;
        args[1] = 1;
        if (action == 830) {
            args[2] = 6;
            Spawn(830, position.x, position.y, direction, 1, args, 3);
            args[1] = 0.2f;
            args[2] = 7;
            Spawn(830, position.x, position.y, direction, 1, args, 3);
            return true;
        }
        if (action == 855) {
            args[2] = 2;
            Spawn(855, position.x, position.y, direction, 1, args, 3);
            args[1] = 0.2f;
            args[2] = 2;
            Spawn(826, position.x, position.y, direction, 1, args, 3);
            return true;
        }
        args[1] = 0.2f;
        args[2] = 2;
        Spawn(826, position.x, position.y, direction, 1, args, 3);
        args[2] = 1;
        Spawn(826, position.x, position.y, direction, 1, args, 3);
        return true;
    }
    return false;
}

void KomachiObject::Update() {
    using namespace komachi_objects;

    float& y = position.y;
    switch (action) {
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (sequence <= 2 && SpawnOnHit(0, 0, 4)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            rotation.z += 2;
            if (!frame) {
                parameters[1] += 0.05f;
                ObjectSetup::StartMotion(*this);
                if (collision) {
                    DeflectCoin(*this);
                    return;
                }
            }
            if (frame == 1) {
                speed.y -= 0.3f;
                if (sequence_time >= 30 && !Fade(*this, 5)) {
                    return;
                }
            }
            Move(*this);
            break;
        }
        if (Outside(*this, 100)) {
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
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 801: {
        float& width = scale.x;
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            scale.y = width = Sin(static_cast<float>(sequence_time * 3)) * 0.2f + 1;
            SpiritWave(*this);
            CheckGraze(10);
            if (collision || ((fighter->action == 410 || fighter->action == 414) &&
                              !fighter->sequence && !fighter->frame)) {
                ScatterSpirit(*this);
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!SpiritSpark(*this)) {
                return;
            }
            break;
        case 2:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            rotation.z -= 40;
            CheckCancel(3);
            if (!frame) {
                parameters[1] -= 0.1f;
                if (parameters[1] < 10) {
                    parameters[1] = 10;
                }
                if (collision) {
                    NextFrame();
                    return;
                }
                if (sequence_time % 6 == 1) {
                    float args[] = {rotation.z, 0, 3};
                    Spawn(801, position.x, y, direction, 1, args, 3);
                }
            }
            if (frame == 1) {
                parameters[1] -= 0.75f;
                if (parameters[1] < 0.5f) {
                    parameters[1] = 0.5f;
                }
                scale.y = scale.x += 0.1f;
                if (!FadeBeforeZero(*this, 15)) {
                    return;
                }
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 3:
            rotation.z -= 10;
            if (!FadeBeforeZero(*this, 15)) {
                return;
            }
            break;
        case 4:
            scale.y = scale.x += 0.5f;
            if (!FadeBeforeZero(*this, 8)) {
                return;
            }
            goto finishSpirit;
        }
        if (Outside(*this, 400)) {
            --lifetime;
            return;
        }
        if (Advance()) {
            --lifetime;
        } else {
            if (Entered(*this, 1)) {
                --lifetime;
                return;
            }
            if (Entered(*this, 2)) {
                --lifetime;
            }
        }
        return;
    }

    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            TrailWisp(*this, false);
            CheckGraze(0);
            if (collision) {
                BurstWisp(*this);
                --lifetime;
                return;
            }
            if ((std::fabs(position.x - opponent->position.x) < 60 && opponent->position.y > y) ||
                y != GroundHeight()) {
                RaiseWisps(*this);
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            break;
        case 1:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            if (!Rise(*this, false)) {
                return;
            }
            break;
        case 2:
            parameters[1] *= 0.995f;
            ObjectSetup::StartMotion(*this);
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 3:
            if (!WispGlow(*this)) {
                return;
            }
            break;
        case 4:
            if (SpawnOnHit(0, 1, 5)) {
                --lifetime;
                return;
            }
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            if (!Rise(*this, true)) {
                return;
            }
            break;
        case 5:
            if (SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            if (!Rise(*this, true)) {
                return;
            }
            break;
        }
        if (Outside(*this, 400)) {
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
        switch (sequence) {
        case 0:
            CheckGraze(0);
            break;
        case 1:
            CheckGraze(0);
            break;
        case 2:
            CheckGraze(0);
            break;
        case 3:
            CheckGraze(0);
            break;
        case 4:
            CheckGraze(0);
            break;
        }
        if (Advance()) {
            --lifetime;
            return;
        }
        if (Entered(*this, 1)) {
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
            return;
        }
        return;

    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            TrailWisp(*this, false);
            CheckGraze(0);
            if (collision || y != GroundHeight()) {
                BurstWisp(*this, 812, 1);
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            break;
        case 1:
            if (!WispGlow(*this)) {
                return;
            }
            break;
        case 2:
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            TrailShade(*this);
            CheckGraze(0);
            CheckCancel(3);
            if (collision || y != GroundHeight()) {
                BurstWisp(*this, 812, 1);
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            break;
        case 3:
            if (!Fade(*this, 6)) {
                return;
            }
            speed.y += action_values[0];
            break;
        }
        if (Outside(*this, 400)) {
            --lifetime;
            return;
        }
        Move(*this);
        break;

    case 815:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!SpiritGravity(*this, -4)) {
                return;
            }
            if (collision || sequence_time >= 120 || y <= GroundHeight()) {
                DropSpirit(*this);
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!FadeBeforeZero(*this, 15)) {
                return;
            }
            break;
        case 2:
            if (!SpiritSpark(*this)) {
                return;
            }
            break;
        case 3:
            if (!SpiritGravity(*this, -6)) {
                return;
            }
            if (speed.y <= 0) {
                SetSequence(0);
                return;
            }
            if (collision || sequence_time >= 120) {
                DropSpirit(*this);
                --lifetime;
                return;
            }
            break;
        }
        if (position.x > kStageWidth + 100 || position.x < -100 ||
            y > 1360 || y < -100) {
            --lifetime;
            return;
        }
        Move(*this);
        break;

    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.015f;
            rotation.z -= 34;
            if (!Fade(*this, 10)) {
                return;
            }
            parameters[1] *= 0.85f;
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            // The spark moves twice on surviving ticks, once on its final tick.
            DriftSpark(*this);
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
            DriftSpark(*this);
            break;
        }
        break;

    case 820:
        switch (sequence) {
        case 0:
            rotation.z += 2;
            if (!action_data[0]) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] <= 1) {
                scale.y = scale.x += 0.005f;
                if (fighter->action <= 539 || (fighter->action >= 545 && fighter->action != 731) ||
                    fighter->action_data[4] == 1) {
                    action_data[0] = 2;
                    return;
                }
                if (parameters[1] == 0) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y + 100;
                }
                if (parameters[1] == 1) {
                    position.x = opponent->position.x;
                    position.y = opponent->position.y + 100;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x += 0.05f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 1:
            if (!frame) {
                scale.y = scale.x += 0.2f;
            } else {
                scale.x += 0.02f;
                scale.y *= 0.95f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            goto finishEffect;
        case 2:
            scale.y = scale.x += 0.3f;
            if (channels.alpha > 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!RingSpark(*this)) {
                return;
            }
            break;
        case 4:
            if (!RingSpirit(*this)) {
                return;
            }
            break;
        case 5:
            if (!Fade(*this, 13)) {
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y -= 0.1f;
            Move(*this);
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
        case 0:
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 25) {
                if (sequence_time == 25) {
                    StartBarrier(*this);
                }
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 1:
            CheckGraze(0);
            if (sequence_time >= 4) {
                collision_limit = 0;
            }
            if (action_values[0]) {
                scale.x = (1 - action_values[0]) * parameters[0];
                action_values[0] *= 0.75f;
                if (action_values[0] <= 0.01f) {
                    action_values[0] = 0;
                    BarrierLayers(*this, 821, parameters[0]);
                }
            } else {
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 2:
            if (!Barrier(*this, false)) {
                return;
            }
            break;
        case 3:
            if (!Barrier(*this, true)) {
                return;
            }
            break;
        case 4:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.85f;
            if (sequence_time >= 0) {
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

    case 822:
        if (!sequence) {
            if (Sin(parameters[0]) > 0) {
                layer = -1;
            } else {
                layer = 1;
            }
            parameters[0] += action_values[0];
            parameters[1] *= 0.95f;
            action_values[1] += action_values[2];
            action_values[2] += 0.1f;
            position.x = fighter->position.x + direction * ((parameters[1] + 50) * Cos(parameters[0]));
            y = fighter->position.y + (parameters[1] + 50) * Sin(parameters[0]) * 0.25f +
                         action_values[1];
            if (!action_data[0]) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            } else if (!Fade(*this, 7)) {
                return;
            }
        }
        break;

    case 825:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 3, 5)) {
                ReleaseSpirit(*this, 825, false);
                --lifetime;
                return;
            }
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            WaveTrail(*this);
            CheckGraze(9);
            if (collision || (fighter->action >= 560 && fighter->action <= 564 &&
                              !fighter->sequence && !fighter->frame)) {
                ReleaseSpirit(*this, 825, true);
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!SpiritSpark(*this)) {
                return;
            }
            break;
        }
        if (position.x > kStageWidth + 200 || position.x < -200 ||
            y > 1860 || y < -600) {
            --lifetime;
            return;
        }
        Move(*this);
        break;

    case 826:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!DriftSpirit(*this, 90)) {
                return;
            }
            break;
        case 1:
            if (!SpiritField(*this, 15)) {
                return;
            }
            break;
        case 2: {
            parameters[1] *= 0.8f;
            if (parameters[1] <= 0.001f) {
                parameters[1] = 0.001f;
            }
            scale.y = scale.x += parameters[1];
            if (!Fade(*this, 6)) {
                return;
            }
            break;
        }
        case 3:
            if (fighter->IsHit() || fighter->action != 412) {
                ReleaseSpirit(*this, 801, false);
                --lifetime;
                return;
            }
            if (fighter->spirit_trigger_time) {
                float args[] = {0, 1, 1};
                Spawn(826, position.x, y, direction, 1, args, 3);
                args[1] = 0.2f;
                args[2] = 2;
                Spawn(826, position.x, y, direction, 1, args, 3);
                --lifetime;
                return;
            }
            GatherSpirit(*this);
            break;
        case 4:
            if (!DriftSpirit(*this, 180)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 827:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->spirit_trigger_time) {
                float args[] = {0, 1, 2};
                if (fighter->skill_levels[7] >= 2) {
                    args[2] = 3;
                }
                Spawn(827, position.x, y, direction, 1, args, 3);
                args[1] = 0.4f;
                args[2] = 2;
                Spawn(826, position.x, y, direction, 1, args, 3);
                --lifetime;
                return;
            }
            FollowOpponent(*this);
            if (sequence_time >= (fighter->skill_levels[7] + 6) * 60 ||
                ((fighter->action == 565 || fighter->action == 566) && !fighter->sequence && !fighter->frame)) {
                ReleaseSpirit(*this, 827, true);
                --lifetime;
                return;
            }
            if (opponent->hp <= 0 || fighter->hp <= 0) {
                ReleaseSpirit(*this, 827, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            if (!SpiritSpark(*this)) {
                return;
            }
            break;
        case 2:
            if (!SpiritField(*this, 15)) {
                return;
            }
            break;
        case 3: {
            float duration = 25;
            if (fighter->skill_levels[7] >= 3) {
                duration = 40;
            }
            if (sequence_time < duration) {
                CheckGraze(0);
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        }
        }
    // Spirits 801 and 827 also retire on entry to sequence 1 or 2.
    finishSpirit:
        if (Outside(*this, 400)) {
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
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 830:
        switch (sequence) {
        case 0:
        case 4:
        case 5:
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            StealSpirit(*this, 830);
            break;
        case 1:
            if (!HealingSpirit(*this, false)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.97f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 3:
            if (!HealingSpark(*this)) {
                return;
            }
            break;
        case 6:
            if (sequence_time >= 30) {
                collision_limit = 0;
                scale.y = scale.x *= 0.95f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 7:
            if (!FieldGlow(*this)) {
                return;
            }
            break;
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
        if (Entered(*this, 2)) {
            --lifetime;
        }
        if (Entered(*this, 4)) {
            --lifetime;
        }
        if (Entered(*this, 6)) {
            --lifetime;
        }
        return;

    case 850:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            if (!FallingSpirit(*this)) {
                return;
            }
            Move(*this);
            break;
        }
        break;

    case 851:
        switch (sequence) {
        case 1:
            if (!action_data[0] && !RaiseCoin(*this)) {
                return;
            }
            break;
        case 2: {
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.98f;
            if (parameters[1] <= 0.01f) {
                parameters[1] = 0.01f;
            }
            if (sequence_time >= 20 && !Fade(*this, 6)) {
                return;
            }
            break;
        }
        case 3:
            speed.x *= 0.98f;
            speed.y += 0.2f;
            if (sequence_time >= 30) {
                scale.y = scale.x *= 0.995f;
                if (!Fade(*this, 6)) {
                    return;
                }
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

    case 852:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            WaveTrail(*this);
            CheckGraze(0);
            CheckCancel(2);
            if (collision) {
                ReleaseSpirit(*this, 852, true);
                --lifetime;
                return;
            }
            break;
        case 1:
            if (!SpiritSpark(*this)) {
                return;
            }
            break;
        }
        if (Outside(*this, 400)) {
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
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 853:
        switch (sequence) {
        case 0:
            speed.x += 0.1f;
            speed.y = Sin(static_cast<float>(sequence_time * 3)) * parameters[1];
            CheckGraze(0);
            if (sequence_time % 3 == 0) {
                float args[] = {0, 0, 1};
                Spawn(853, position.x + (RandomRange(50) - 25.0f),
                      y + (RandomRange(50) - 25.0f), direction, -1, args, 3);
            }
            break;
        case 1:
            if (!Fade(*this, 13)) {
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y -= 0.1f;
            break;
        case 3:
            if (!FallingSpirit(*this)) {
                return;
            }
            break;
        }
        if (position.x > kStageWidth + 200 || position.x < -200 ||
            y > 1860 || y < -600) {
            --lifetime;
            return;
        }
        Move(*this);
        break;

    case 854:
        switch (sequence) {
        case 0:
            if (!Exchange(*this, false)) {
                return;
            }
            break;
        case 1:
            if (!Exchange(*this, true)) {
                return;
            }
            break;
        case 2:
        case 3:
            if (!Fade(*this, 13)) {
                return;
            }
            scale.y = scale.x *= 0.94f;
            speed.y -= 0.1f;
            Move(*this);
            break;
        case 4:
            scale.y = scale.x *= 0.98f;
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            if (sequence_time >= 30 && !Fade(*this, 15)) {
                return;
            }
            Move(*this);
            break;
        case 5:
            scale.y = scale.x += 0.2f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        }
        break;

    case 855:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (TriggerSpirit()) {
                --lifetime;
                return;
            }
            FollowOpponent(*this);
            if (sequence_time >= 900) {
                ReleaseSpirit(*this, 855, true);
                --lifetime;
                return;
            }
            if (opponent->hp <= 0 || fighter->hp <= 0) {
                ReleaseSpirit(*this, 855, false);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 1:
            if (!SpiritSpark(*this)) {
                return;
            }
            break;
        case 2:
            if (!SpiritField(*this, 15)) {
                return;
            }
            break;
        }
        if (Outside(*this, 400)) {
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
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 856:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            DropTrail(*this);
            if (IsLanding()) {
                DropImpact(*this, false);
                --lifetime;
                return;
            }
            y += speed.y;
            break;
        case 1:
            if (!DropSpark(*this, 0.95f)) {
                return;
            }
            break;
        case 2:
        case 4:
            goto fadeDrop;
        case 3:
            if (!DropSpin(*this)) {
                return;
            }
            break;
        }
        break;

    case 857:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            StealSpirit(*this, 857);
            break;
        case 1:
            if (!HealingSpirit(*this, true)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x *= 0.97f;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 3:
            if (!HealingSpark(*this)) {
                return;
            }
            break;
        }
        Move(*this);
        if (Advance()) {
            --lifetime;
            return;
        }
        if (!sequence && !frame_time && frame == 6 &&
            ((direction == 1 && position.x < kStageWidth) ||
             (direction == -1 && position.x > 0))) {
            ExtendWave(*this);
        }
        if (Entered(*this, 1)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;

    case 861:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!BarrierStart(*this, false)) {
                return;
            }
            break;
        case 1:
            CheckGraze(0);
            if (sequence_time >= 30) {
                collision_limit = 0;
            }
            if (collision && ++action_data[4] >= 3) {
                action_data[4] = 0;
                collision = kNoContact;
            }
            if (action_values[0]) {
                scale.x = (1 - action_values[0]) * 1;
                action_values[0] *= 0.75f;
                if (action_values[0] <= 0.01f) {
                    action_values[0] = 0;
                    BarrierLayers(*this, 861, 0);
                }
            } else {
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 2:
            BarrierSlide(*this, 1, false);
            if (sequence_time >= 360 || opponent->hp <= 0) {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                const float delta = position.x - opponent->position.x;
                if (static_cast<float>(std::fabs(static_cast<double>(delta))) <= 100) {
                    opponent->movement_scale.x = 0.1f;
                }
            } else if (!EndBarrier(*this)) {
                return;
            }
            break;
        case 3:
            BarrierSlide(*this, 1, true);
            if (sequence_time >= 180 && !EndBarrier(*this)) {
                return;
            }
            break;
        case 4:
        fadeDrop:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.85f;
            if (sequence_time >= 0) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        break;

    case 900:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!StoryGhost(*this)) {
                return;
            }
            break;
        case 1:
            if (!GhostSpark(*this)) {
                return;
            }
            break;
        case 2:
            if (!SpiritField(*this, 60)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.3f;
            if (!Fade(*this, 20)) {
                return;
            }
            break;
        case 4:
            if (!Chase(*this)) {
                return;
            }
            break;
        case 5:
            if (!GhostSpark(*this)) {
                return;
            }
            break;
        case 6:
            scale.y = scale.x += 0.5f;
            if (!FadeBeforeZero(*this, 8)) {
                return;
            }
            break;
        }
        break;

    case 901:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!BarrierStart(*this, true)) {
                return;
            }
            break;
        case 1:
            CheckGraze(0);
            if (sequence_time >= 4) {
                collision_limit = 0;
            }
            if (action_values[0]) {
                scale.x = (1 - action_values[0]) * 2;
                action_values[0] *= 0.75f;
                if (action_values[0] <= 0.01f) {
                    action_values[0] = 0;
                    BarrierLayers(*this, 901, 0);
                }
            } else {
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 2:
            if (!StoryBarrier(*this, false)) {
                return;
            }
            break;
        case 3:
            if (!StoryBarrier(*this, true)) {
                return;
            }
            break;
        case 4:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.85f;
            if (sequence_time >= 0) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            if (!DropSpin(*this)) {
                return;
            }
            break;
        case 7:
            if (!DropSpark(*this, 0.95f)) {
                return;
            }
            break;
        case 8:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.85f;
            if (sequence_time >= 6) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 9:
            scale.y = scale.x *= 0.98f;
            if (sequence_time >= 6) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 10:
            if (!StoryDrop(*this)) {
                return;
            }
            break;
        case 11:
            if (!StoryDrop(*this)) {
                return;
            }
            break;
        case 12:
            if (!StoryDrop(*this)) {
                return;
            }
            break;
        case 13:
            if (!StoryDrop(*this)) {
                return;
            }
            break;
        }
        break;

    case 902:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            CheckGraze(0);
            CheckCancel(1);
            if (collision_limit <= 0 || fighter->hp <= 0 || sequence_time >= action_data[0]) {
                StoryShards(*this);
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 1:
            if (!DropSpark(*this, 0.9f)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x += 0.15f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x *= 0.95f;
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        }
        break;

    case 930:
        switch (sequence) {
        case 0:
            rotation.z += 2;
            if (!action_data[0]) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] <= 1) {
                scale.y = scale.x += 0.005f;
                if (fighter->action != 732 || fighter->action_data[4] == 1) {
                    action_data[0] = 2;
                    return;
                }
                if (parameters[1] == 0) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y + 100;
                }
                if (parameters[1] == 1) {
                    position.x = opponent->position.x;
                    position.y = opponent->position.y + 100;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x += 0.05f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 1:
            if (!frame) {
                scale.y = scale.x += 0.2f;
            } else {
                scale.x += 0.02f;
                scale.y *= 0.95f;
                if (!Fade(*this, 10)) {
                    return;
                }
            }
            break;
        case 2:
            scale.y = scale.x += 0.3f;
            if (channels.alpha > 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!RingSpark(*this)) {
                return;
            }
            break;
        }
        break;

    case 980:
        UpdateParticles();
        break;

    case 990:
        position.x = fighter->position.x - direction * 82;
        y = fighter->position.y + 132;
        if (fighter->action != 600 || fighter->sequence != 1) {
            --lifetime;
            return;
        }
        break;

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
        case 2:
            speed.y -= 0.35f;
            if (y + speed.y <= GroundHeight()) {
                fighter->unknown_86c[0] = 1;
                y = GroundHeight();
                gravity.y = speed.y = speed.x = 0;
                SetSequence(3);
                return;
            }
            break;
        case 4:
            if (fighter->unknown_86c[1] == 1) {
                NextSequence();
                direction = 1;
                return;
            }
            break;
        case 5:
        case 6:
            if (sequence >= 6) {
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
        if (Entered(*this, 6)) {
            speed.x = 15;
            speed.y = 15;
            gravity.y = 0.2f;
        }
        return;

    default:
        UpdateCommonAction();
        return;
    }
finishEffect:
    AdvanceLifetime(*this);
}
