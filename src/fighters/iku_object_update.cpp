#include "fighters/iku.h"

#include "fighters/iku_object_motion.h"
#include "fighters/iku_object_spells.h"
#include "fighters/iku_object_story.h"

namespace {

using namespace iku_objects;

__forceinline void UpdateEvasionRing(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        --object.lifetime;
        return;
    }
    switch (object.sequence) {
    case 0:
        object.scale.y = ObjectMotion::Accumulate(object.scale.x, object.parameters[1]);
        object.parameters[1] *= 0.96f;
        break;
    case 1:
        if (!EvasionFlash(object)) {
            return;
        }
        break;
    }
    AdvanceLifetime(object);
}

} // namespace

void IkuObject::Update() {
    using namespace iku_objects;

    switch (action) {
    // Normal shots and the disc.
    case 800:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            if (frame_time > 180 || collision || position.y <= 0) {
                rotation.z = static_cast<float>(RandomRange(360));
                NextSequence();
                speed.x = 0;
                speed.y = 0;
                return;
            }
            break;
        case 1:
            scale.y = scale.x += 0.05f;
            break;
        }
        Move(*this);
        FinishAt(*this, 2);
        return;

    case 801:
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
            parameters[1] -= 0.5f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            ObjectSetup::StartMotion(*this);
            if (CheckGraze(15)) {
                rotation.z = static_cast<float>(RandomRange(360));
                SetSequence(2);
                speed.x = 0;
                speed.y = 0;
                return;
            }
            if (collision) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                if (collision_limit > 0 && ++action_data[0] >= 15) {
                    collision = kNoContact;
                    action_data[0] = 0;
                }
            }
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            if (sequence_time >= 60) {
                fighter->PlayCharacterSound(2);
                float shot[3];
                shot[1] = 15;
                shot[2] = 1;
                for (int angle = 0; angle < 360; angle += 90) {
                    shot[0] = angle + 45.0f;
                    Spawn(801, position.x, position.y, direction, 1, shot, 3);
                }
                --lifetime;
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            parameters[1] -= 0.7f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            ObjectSetup::StartMotion(*this);
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            if (sequence_time >= 60 || collision_limit <= 0) {
                rotation.z = static_cast<float>(RandomRange(360));
                SetSequence(2);
                speed.x = 0;
                speed.y = 0;
                return;
            }
            break;
        case 2:
            scale.y = scale.x += 0.05f;
            break;
        case 3:
            if (sequence_time % 10 == 0) {
                parameters[0] = -parameters[0];
            }
            CheckGraze(0);
            CheckCancel(1);
            if (collision == kClashLost || collision == kClashWon) {
                ContactSpark(*this);
                --lifetime;
                return;
            }
            if (collision) {
                ContactSpark(*this);
                collision_limit = 0;
            }
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (linked_parent) {
                position.x = linked_parent->position.x + RandomRange(40) - 20;
                position.y = linked_parent->position.y + RandomRange(40) - 20;
            } else if (!FadeTrail(*this)) {
                return;
            }
            break;
        case 5:
            if (SpawnOnHit(0, 2, 4)) {
                --lifetime;
                return;
            }
            CheckGraze(5);
            if (CheckCancel(5)) {
                --lifetime;
                return;
            }
            if (collision) {
                if (collision_limit <= 0) {
                    --lifetime;
                    return;
                }
                if (++action_data[0] >= 4) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            if (sequence_time % 5 == 0) {
                float spark[3];
                spark[0] = -Atan2(speed.y, speed.x);
                spark[1] = 0;
                spark[2] = 6;
                Spawn(801, position.x, position.y, direction, 1, spark, 3);
            }
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                speed.y *= -1;
            }
            if (position.x > 1380 || position.x < -100 || position.y > 1280) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (sequence_time >= 10) {
                collision_limit = 0;
                if (channels.green >= 10) {
                    channels.green -= 10;
                    channels.red -= 10;
                } else {
                    channels.green = 0;
                    channels.red = 0;
                    if (channels.alpha >= 10) {
                        channels.alpha -= 10;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        }
        Move(*this);
        FinishAt(*this, 3);
        return;

    case 802:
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
            if (position.y < GroundHeight()) {
                NextSequence();
                return;
            }
            rotation.z += 38;
            CheckGraze(0);
            if (sequence_time >= 90) {
                collision_limit = 0;
                NextSequence();
                return;
            }
            if (collision) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                }
                if (collision_limit <= 0) {
                    NextSequence();
                    return;
                }
                if (++action_data[1] > 5) {
                    collision = kNoContact;
                    action_data[1] = 0;
                }
            }
            if (sequence_time % 20 == 0 && position.y - GroundHeight() <= 200) {
                GroundSpray(*this, 802, 2);
            }
            parameters[1] -= 0.5f;
            if (parameters[1] <= 3) {
                parameters[1] = 3;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 1:
            rotation.z += 38;
            scale.y = scale.x *= 0.85f;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            if (!DriftingSpark(*this)) {
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        case 3:
            rotation.z -= 25;
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence) {
                    scale.y = scale.x -= 0.02f;
                    if (channels.alpha > 10) {
                        channels.alpha -= 10;
                    } else {
                        --lifetime;
                        return;
                    }
                } else if (sequence_time % 10 == 0) {
                    float ring[3];
                    ring[0] = rotation.x;
                    ring[1] = 0;
                    ring[2] = 4;
                    Spawn(802, position.x, position.y, direction, 1, ring, 3);
                }
            } else {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            rotation.z -= 25;
            scale.y = scale.x += 0.05f;
            speed.x *= 0.95f;
            if (channels.alpha > 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            if (!DriftingSpark(*this)) {
                return;
            }
            position.x += direction * speed.x * 0.25f;
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        return;

    // Skill effects attached to the player.
    case 810:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (fighter->action != 500 && fighter->action != 501) {
            --lifetime;
            return;
        }
        FollowSource(130, 125);
        if (sequence == 1 && fighter->frame >= 13) {
            SetSequence(2);
            return;
        }
        if (fighter->hit_stop > 0 && sequence <= 1) {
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
        case 0:
            action_values[0] += 3;
            if (action_values[0] >= 90) {
                action_values[0] = 90;
            }
            scale.y = scale.x = 2 * Sin(action_values[0]);
            if (sequence_time >= 5) {
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
        case 2:
        case 3:
            if (fighter->action != 520 && fighter->action != 521) {
                --lifetime;
                return;
            }
            FollowSource(0, 0);
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        if (Entered(*this, 4)) {
            --lifetime;
        }
        return;

    case 812:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->action > 49 && fighter->action < 150) {
                // Subtraction is unsigned before the horizontal offset becomes a float.
                for (int i = 0; i < 30; ++i) {
                    CreateEffect(201, position.x + (RandomRange(30) - 15),
                                 position.y + direction * i * 30 + RandomRange(15), direction, 1);
                }
                --lifetime;
                return;
            }
            position.y -= 160;
            if (position.y < GroundHeight()) {
                position.y = GroundHeight();
            }
            CheckGraze(0);
            RepeatContact(*this, 10);
            if (sequence_time >= 30) {
                scale.x *= 0.95f;
                if (sequence_time >= 25) {
                    if (channels.alpha >= 15) {
                        channels.alpha -= 15;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 1:
            if (fighter->action != 540) {
                --lifetime;
                return;
            }
            FollowColumn(*this);
            RepeatContact(*this, 10);
            if (sequence_time >= 20) {
                scale.x *= 0.95f;
                if (sequence_time >= 25) {
                    collision_limit = 0;
                    if (channels.alpha >= 15) {
                        channels.alpha -= 15;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 2:
            if (fighter->action != 540) {
                --lifetime;
                return;
            }
            position.y = fighter->position.y;
            position.x = fighter->position.x;
            CheckGraze(0);
            CheckCancel(5);
            if (sequence_time >= 20) {
                if (channels.alpha >= 15) {
                    DimColumn(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
                if (fighter->skill_levels[2] == 0 && channels.alpha <= 128) {
                    collision_limit = 0;
                }
            }
            break;
        case 3:
            if (fighter->action != 540) {
                --lifetime;
                return;
            }
            position.y = fighter->position.y;
            position.x = fighter->position.x;
            if (sequence_time >= 20) {
                if (channels.alpha >= 15) {
                    DimColumn(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 12) {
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

    // Both forms stop before the follow-up shot.
    case 813:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!ChargeDischarge(*this, false)) {
                return;
            }
            if (sequence_time >= 25 && fighter->charging && !action_data[0]) {
                collision_limit = 0;
                collision = kNoContact;
                SetSequence(3);
                speed.x = 0;
                speed.y = 0;
                return;
            }
            if (sequence_time >= 180) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 1:
            scale.y = scale.x += 0.01f;
            break;
        case 2:
            if (sequence_time >= 20 && !CoolDischarge(*this)) {
                return;
            }
            break;
        case 3:
            if (collision_limit <= 0 && sequence_time > 10) {
                speed.x = 0;
                speed.y = 0;
                scale.y = scale.x *= 0.93f;
                if (channels.alpha >= 15) {
                    DimSpark(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            } else {
                if (SpawnOnHit(0, 3, 5) || sequence_time >= 180) {
                    --lifetime;
                    return;
                }
                CheckGraze(0);
                CheckCancel(3);
                if (sequence_time <= 10) {
                    collision_limit = 0;
                    if (fighter->skill_levels[3] >= 4) {
                        sequence_time = 10;
                    }
                    if (sequence_time == 10) {
                        AimDischarge(*this);
                    }
                } else {
                    ObjectSetup::StartMotion(*this);
                    SparkTrail(*this);
                    if (sequence_time % 2 == 0) {
                        ScatterSpark(*this);
                    }
                }
            }
            Move(*this);
            break;
        case 4:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            scale.x += 0.1f;
            scale.y *= 0.9f;
            if (sequence_time >= 5) {
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 5:
            if (collision_limit > 0) {
                if (SpawnOnHit(0, 1, 2) || sequence_time >= 180) {
                    --lifetime;
                    return;
                }
                CheckGraze(0);
                CheckCancel(1);
                ObjectSetup::StartMotion(*this);
                SparkTrail(*this);
                if (sequence_time % 10 == 0) {
                    ScatterSpark(*this);
                }
            } else {
                speed.x = 0;
                speed.y = 0;
                scale.y = scale.x *= 0.96f;
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 6:
            if (!ChargeDischarge(*this, true)) {
                return;
            }
            if (sequence_time >= 25 && fighter->charging && !action_data[0]) {
                collision_limit = 0;
                collision = kNoContact;
                SetSequence(3);
                speed.x = 0;
                speed.y = 0;
                return;
            }
            if (sequence_time >= 180) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 7:
            if (channels.alpha >= 20) {
                DarkenArc(*this, 20);
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    // The free spark skips the fade shared by the four attached arcs.
    case 815:
        switch (sequence) {
        case 0:
            if (!TrackArc(*this, 505, 0, 120)) {
                return;
            }
            break;
        case 1:
            if (!TrackArc(*this, 505, 1, 120)) {
                return;
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] -= 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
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
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
            goto advanceArc;
        case 3:
            if (!TrackArc(*this, 506, 0, 195)) {
                return;
            }
            break;
        case 4:
            if (!TrackArc(*this, 506, 1, 195)) {
                return;
            }
            break;
        default:
            goto advanceArc;
        }
        if (action_data[1] == 1) {
            scale.y = scale.x *= 0.85f;
            if (channels.alpha >= 20) {
                DarkenArc(*this, 20);
            } else {
                --lifetime;
                return;
            }
        }
    advanceArc:
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 816:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
        case 6:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            if (position.y < GroundHeight()) {
                SetSequence(1);
                return;
            }
            rotation.z += 38;
            if (sequence_time >= ArcDuration(*this) ||
                (fighter->action >= 525 && fighter->action <= 528 &&
                 !fighter->sequence && !fighter->frame)) {
                ArcSpray(*this);
                SetSequence(1);
                return;
            }
            if (sequence_time % 20 == 0 && position.y - GroundHeight() <= 200) {
                GroundSpray(*this, 816, 2);
            }
            parameters[1] -= 0.5f;
            if (parameters[1] <= 1.5f) {
                parameters[1] = 1.5f;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 1:
            rotation.z += 38;
            scale.y = scale.x *= 0.85f;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            if (!DriftingSpark(*this)) {
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        case 3:
            rotation.z -= 25;
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence && linked_parent->sequence != 6) {
                    scale.y = scale.x -= 0.02f;
                    if (channels.alpha > 10) {
                        channels.alpha -= 10;
                    } else {
                        --lifetime;
                        return;
                    }
                } else if (sequence_time % 10 == 0) {
                    float ring[3];
                    ring[0] = rotation.z;
                    ring[1] = 0;
                    ring[2] = 4;
                    Spawn(816, position.x, position.y, direction, 1, ring, 3);
                }
            } else {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            rotation.z -= 25;
            scale.y = scale.x += 0.05f;
            speed.x *= 0.95f;
            if (channels.alpha > 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 5:
            if (!DriftingSpark(*this)) {
                return;
            }
            position.x += direction * speed.x * 0.25f;
            position.y += speed.y;
            break;
        }
        AdvanceLifetime(*this);
        return;

    // The marker selects a strike over the opponent or the player on release.
    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 10) {
                if (!DimBolt(*this, 15)) {
                    return;
                }
            }
            break;
        case 1:
        case 2:
            scale.x *= 0.99f;
            scale.y -= 0.001f;
            CheckGraze(0);
            CheckCancel(0);
            DecayBolt(*this, 0.95f);
            if (sequence_time >= 10) {
                if (!DimBolt(*this, 15)) {
                    return;
                }
            }
            break;
        case 3:
            scale.y = scale.x += action_values[0];
            DecayBolt(*this, 0.85f);
            if (sequence_time >= 3) {
                if (!DimBolt(*this, 25)) {
                    return;
                }
            }
            break;
        case 4:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 12) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            speed.y = 6;
            position.y += speed.y;
            if (!action_data[0] && Released(*this)) {
                action_data[0] = 2;
            }
            if (fighter->IsHit()) {
                action_data[0] = 1;
            }
            scale.x *= 0.95f;
            scale.y += 0.5f;
            if (scale.x <= 0.01f) {
                if (!action_data[0]) {
                    float marker[3];
                    marker[0] = 0;
                    marker[1] = parameters[1];
                    marker[2] = 8;
                    Spawn(817, position.x, position.y, direction, 1, marker, 3);
                    --lifetime;
                    return;
                }
                if (action_data[0] == 1) {
                    --lifetime;
                    return;
                }
                if (action_data[0] == 2) {
                    Strike(*this);
                    return;
                }
            }
            break;
        case 6:
            if (!action_data[0]) {
                if (fighter->IsHit()) {
                    action_data[0] = 1;
                    return;
                }
                ApproachFloor(*this);
                if (sequence_time >= 45) {
                    TouchDown(*this);
                    return;
                }
            } else {
                ApproachFloor(*this);
                if (!DimBolt(*this, 20)) {
                    return;
                }
            }
            break;
        case 7:
            if (sequence_time % 4 == 0) {
                rotation.z = static_cast<float>(RandomRange(360));
            }
            scale.y = scale.x *= 0.95f;
            DecayBolt(*this, 0.95f);
            if (sequence_time >= 10) {
                if (!DimBolt(*this, 15)) {
                    return;
                }
            }
            break;
        case 8:
            if (SpawnOnHit(0, 0, 0) || opponent->hp <= 0) {
                --lifetime;
                return;
            }
            if (sequence_time >= fighter->skill_levels[6] * 40 + 180 || Released(*this)) {
                Strike(*this);
                return;
            }
            break;
        case 9:
            if (channels.alpha <= 245) {
                channels.alpha += 10;
            } else {
                channels.alpha = 255;
            }
            if (!linked_parent) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.02f;
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 818:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (sequence_time == 12) {
                AimBolt(*this);
            }
            if (sequence_time >= 12 && fighter->skill_levels[7] >= 4 &&
                speed.y < 0 && position.y <= 0) {
                speed.y = -speed.y;
                speed.x *= 0.5f;
            }
            CheckGraze(fighter->skill_levels[7] + 1);
            CheckCancel(1);
            if (collision == kClashLost || collision == kClashWon || collision == kGrazed) {
                ContactSpark(*this);
                --lifetime;
                return;
            }
            if (collision) {
                ContactSpark(*this);
                collision_limit = 0;
            }
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            if (position.x > 1480 || position.x < -200 || position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            break;
        case 1:
            if (linked_parent) {
                position.x = linked_parent->position.x + RandomRange(60) - 30;
                position.y = linked_parent->position.y + RandomRange(60) - 30;
                if (sequence_time % 3 == 0 && linked_parent->sequence_time >= 12) {
                    float spark[3];
                    spark[0] = static_cast<float>(RandomRange(360));
                    spark[1] = RandomRange(7) + 4.0f;
                    spark[2] = 2;
                    Spawn(818, position.x, position.y, direction, 1, spark, 3);
                }
            } else if (!FadeTrail(*this)) {
                return;
            }
            break;
        case 2:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time >= 25) {
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            scale.y = scale.x *= 0.7f;
            if (scale.x < 0.1f) {
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.95f;
            if (sequence_time >= 12) {
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        FinishAt(*this, 3);
        return;

    case 820:
        if (!sequence) {
            scale.y = scale.x += 0.05f;
            if (fighter->action == 510 || fighter->action == 511) {
                position.x = fighter->position.x;
                position.y = fighter->GroundHeight();
            }
        }
        FinishAt(*this, 1);
        return;

    case 821:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 1:
            scale.y = scale.x += 0.1f;
            RotateRing(*this);
            if (channels.alpha >= 20) {
                DarkenArc(*this, 20);
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            parameters[1] *= 0.92f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time >= 10) {
                RotateRing(*this);
                if (channels.alpha >= 20) {
                    DarkenArc(*this, 20);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if ((fighter->action != 530 && fighter->action != 531) || fighter->sequence != 2) {
                --lifetime;
                return;
            }
            position.x = direction * fighter->attack_frame->effect_x + fighter->position.x;
            position.y = fighter->position.y - fighter->attack_frame->effect_y - 75;
            break;
        case 4:
            if (fighter->action < 530 || fighter->action > 534) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            if (channels.alpha >= 20) {
                DarkenArc(*this, 20);
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            scale.y = scale.x *= 0.85f;
            if (sequence_time >= 6) {
                --lifetime;
                return;
            }
            break;
        case 6:
            scale.y = scale.x += 0.3f;
            if (channels.alpha >= 20) {
                DarkenArc(*this, 20);
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        FinishAt(*this, 1);
        return;

    // The secondary beam adds its offset to the angle stored on the primary beam.
    case 822:
        switch (sequence) {
        case 1:
            action_values[0] -= 20;
            action_values[1] += 35;
            rotation.z = parameters[0];
            if (!action_data[0]) {
                scale.x = scale.y += parameters[1];
                parameters[1] *= 0.9f;
                if (HoldingBeam(*this)) {
                    TiltBeam(*this);
                } else {
                    action_data[0] = 1;
                    return;
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.85f;
                if (scale.y <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            RotateRing(*this);
            if (!action_data[0]) {
                if (SpawnOnHit(0, 4, 5)) {
                    --lifetime;
                    return;
                }
                if (HoldingBeam(*this)) {
                    FollowEffectPoint(*this);
                    if (sequence_time % 3 == 0) {
                        float spark[3];
                        spark[0] = static_cast<float>(RandomRange(360));
                        spark[1] = RandomRange(15) + 10.0f;
                        spark[2] = 3;
                        Spawn(822, position.x, position.y, direction, 1, spark, 3);
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = scale.x *= 0.85f;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            scale.x *= 1.02f;
            scale.y *= 0.925f;
            if (channels.alpha >= 7) {
                DimSpark(*this, 7);
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 1) {
            SetRect(action_values[0], 0, 1680, 128);
        }
        return;

    case 823:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 2, 3)) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.005f;
            if (linked_parent) {
                PairOrbit(*this, 823);
                if (linked_parent->collision_limit > 0) {
                    if (sequence_time % 5 == 0) {
                        float spark[3];
                        spark[0] = static_cast<float>(RandomRange(360));
                        spark[1] = RandomRange(7) + 4.0f;
                        spark[2] = 3;
                        Spawn(823, position.x, position.y, direction, 1, spark, 3);
                    }
                    break;
                }
            }
            scale.y = scale.x *= 0.9f;
            if (scale.x <= 0.5f) {
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                scale.y = scale.x += 0.02f;
                if (sequence_time >= 15) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (!PairContact(*this)) {
                return;
            }
            if (!collision_limit) {
                scale.y *= 0.9f;
                if (scale.y <= 0.5f) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else {
                rotation.z += parameters[0];
                scale.x += 0.05f;
                if (scale.x >= 5) {
                    scale.x = 5;
                }
                SetExtraBox(static_cast<int>(-50 * scale.x), 10, static_cast<int>(50 * scale.x),
                            -10, static_cast<short>(rotation.z), 0, 0);
                position.x += direction * 4;
            }
            break;
        case 3:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 25) {
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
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

    // Spell effects.
    case 850:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            parameters[1] -= 1;
            if (parameters[1] < 1) {
                parameters[1] = 1;
                OpenRing(*this);
                return;
            }
            ObjectSetup::StartMotion(*this);
            if (sequence_time % 5 == 0) {
                float trail[3] = {0, 0, 5};
                Spawn(850, position.x, position.y, direction, 1, trail, 3);
            }
            if (CheckGraze(15)) {
                rotation.z = static_cast<float>(RandomRange(360));
                SetSequence(2);
                speed.x = 0;
                speed.y = 0;
                return;
            }
            if (collision && collision_limit > 0 && ++action_data[0] >= 15) {
                collision = kNoContact;
                action_data[0] = 0;
            }
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            break;
        case 1:
            OrbitRing(*this);
            break;
        case 2:
            scale.y = scale.x += 0.05f;
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            if (sequence_time >= 15) {
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            scale.y = scale.x += action_values[0];
            action_values[0] *= 0.9f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (sequence_time >= 6) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        Move(*this);
        FinishAt(*this, 3);
        return;

    case 851:
        if (collision == kClashCanceled || fighter->action != 601) {
            --lifetime;
            return;
        }
        FollowSource(130, 125);
        if (sequence == 1 && fighter->frame >= 12) {
            SetSequence(2);
            return;
        }
        if (fighter->hit_stop > 0 && sequence <= 1) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    // The outer glow disappears at alpha 15. The inner layers can still draw at zero.
    case 852:
        switch (sequence) {
        case 0:
            position.y -= 160;
            if (position.y < GroundHeight()) {
                position.y = GroundHeight();
            }
            CheckGraze(0);
            RepeatContact(*this, 10);
            if (sequence_time >= 30) {
                scale.x *= 0.95f;
                if (sequence_time >= 25) {
                    if (channels.alpha >= 15) {
                        channels.alpha -= 15;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 1:
            if (fighter->action != 602) {
                --lifetime;
                return;
            }
            FollowColumn(*this);
            if (sequence_time >= 20) {
                scale.x *= 0.95f;
                if (sequence_time >= 25) {
                    if (channels.alpha >= 15) {
                        channels.alpha -= 15;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 2:
            if (fighter->action != 602) {
                --lifetime;
                return;
            }
            if (fighter->sequence > 1) {
                if (channels.alpha >= 15) {
                    DimColumn(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            } else {
                CheckGraze(0);
                CheckCancel(0);
                position.y = fighter->position.y;
                position.x = fighter->position.x;
                if (collision && ++action_data[0] >= 5) {
                    action_data[0] = 0;
                    collision_limit = 1;
                    collision = kNoContact;
                }
            }
            break;
        case 3:
            if (fighter->action != 602) {
                --lifetime;
                return;
            }
            if (fighter->sequence > 1) {
                if (channels.alpha >= 15) {
                    DimColumn(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            } else {
                position.y = fighter->position.y;
                position.x = fighter->position.x;
            }
            break;
        case 4:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 12) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 5) {
                if (channels.alpha > 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            scale.y = scale.x += 0.15f;
            if (channels.alpha > 15) {
                DarkenArc(*this, 15);
            } else {
                --lifetime;
                return;
            }
            break;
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
            if (!StormCore(*this)) {
                return;
            }
            break;
        case 1:
            scale.x *= 0.99f;
            if (fighter->action != 603) {
                --lifetime;
                return;
            }
            if (fighter->sequence <= 1) {
                position.x = fighter->position.x;
                position.y = fighter->position.y + 360;
            }
            if (frame == 4) {
                if (channels.alpha >= 15) {
                    DarkenArc(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->action_data[0] == 2) {
                    action_data[0] = 1;
                }
            } else {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                StormField(*this);
            }
            if (action_data[0] == 1) {
                collision_limit = 0;
                scale.y = scale.x *= 0.98f;
                if (channels.alpha >= 15) {
                    DimColumn(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            scale.y = scale.x += 0.3f;
            if (channels.alpha >= 20) {
                DimColumn(*this, 20);
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 12) {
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

    // The bolt can stop twice after the initial turn, then keeps moving until tick 180.
    case 856:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            CheckGraze(0);
            CheckCancel(3);
            TrailAndSpark(*this);
            RandomFlash(*this);
            if (sequence_time >= 30) {
                PauseForAim(*this);
                return;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 1:
            scale.y = scale.x += 0.01f;
            break;
        case 2:
            if (sequence_time >= 20 && !CoolDischarge(*this)) {
                return;
            }
            break;
        case 3:
            if (sequence_time >= 180) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            CheckCancel(3);
            RandomFlash(*this);
            if (sequence_time <= 5) {
                collision_limit = 0;
                if (sequence_time == 5) {
                    AimAgain(*this);
                }
            } else {
                ObjectSetup::StartMotion(*this);
                TrailAndSpark(*this);
                if (sequence_time >= 30 && action_data[0] < 2) {
                    ++action_data[0];
                    PauseForAim(*this);
                    return;
                }
            }
            Move(*this);
            break;
        case 4:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            scale.x += 0.1f;
            scale.y *= 0.9f;
            if (sequence_time >= 25) {
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 5:
            if (sequence_time >= 6) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 2)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 857:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            position.y = fighter->position.y;
            position.x = fighter->position.x;
            if (fighter->evasion_time <= 0) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                if (channels.alpha > 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            } else {
                GroundAura(*this);
            }
            break;
        case 1:
            if (!EvasionFlash(*this)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 858:
        UpdateEvasionRing(*this);
        return;

    // The normal veil has a 40-tick recovery and a separate 300-tick lifetime.
    case 859:
        if (fighter->hp <= 0 && !action_data[0]) {
            action_data[0] = 1;
        }
        switch (sequence) {
        case 1:
            if (fighter->action != 609 && !action_data[0]) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
                break;
            }
            FollowSource(0, 275);
            scale.y = scale.x *= 0.9f;
            break;
        case 2:
            FollowSource(0, 100);
            ++action_data[2];
            if (action_data[0] < 2 &&
                (action_data[2] >= 300 || fighter->hp <= 0 || opponent->hp <= 0 ||
                 (fighter->action >= 600 && fighter->action <= 689 &&
                  (fighter->action != 609 || fighter->sequence < 1)))) {
                action_data[0] = 2;
                collision_limit = 0;
            }
            if (!action_data[0]) {
                VeilSpark(*this, 859);
                if (collision == kGrazed) {
                    collision_limit = 1;
                    collision = kNoContact;
                    ++action_data[1];
                }
                if (collision) {
                    action_data[1] += 15;
                }
                if (action_data[1] >= 15) {
                    action_data[1] = 0;
                    collision_limit = 0;
                    action_data[0] = 1;
                    action_data[3] = 0;
                    return;
                }
            }
            if (action_data[0] == 1) {
                scale.x -= 0.1f;
                if (scale.x < 0.5f) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                collision_limit = 0;
                if (++action_data[3] >= 40) {
                    RestartVeil(*this);
                    return;
                }
            }
            if (action_data[0] == 2) {
                collision_limit = 0;
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (action_data[0] <= 1 && linked_parent) {
                if (linked_parent->action_data[0] == 2) {
                    action_data[0] = 2;
                    return;
                }
                VeilShadow(*this);
            }
            if (action_data[0] == 2) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            if (!VeilFragment(*this)) {
                return;
            }
            break;
        case 5:
            if (!VeilPulse(*this)) {
                return;
            }
            break;
        case 6:
            scale.y = scale.x += 0.35f;
            if (sequence_time >= 10) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            ObjectSetup::StartMotion(*this);
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            if (collision || position.y <= 0 || action_data[0] == 1) {
                rotation.z = static_cast<float>(RandomRange(360));
                NextSequence();
                speed.x = 0;
                speed.y = 0;
                return;
            }
            Move(*this);
            break;
        case 8:
            scale.y = scale.x += 0.05f;
            break;
        case 9:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->action_data[0]) {
                    action_data[0] = 1;
                }
            } else {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                if (channels.alpha <= 250) {
                    channels.alpha += 5;
                } else {
                    channels.alpha = 255;
                }
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.3f + 1.2f;
            } else {
                scale.y = scale.x *= 0.995f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        if (Entered(*this, 9)) {
            --lifetime;
        }
        return;

    // The spiral uses velocity in world space.
    case 860:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (sequence_time >= 2) {
                    SpiralSpeed(*this);
                }
                CheckGraze(0);
                CheckCancel(3);
                if (sequence_time >= 8 && sequence_time % 8 == 0) {
                    float trail[3];
                    trail[0] = parameters[0];
                    trail[1] = 0;
                    trail[2] = 2;
                    Spawn(860, position.x, position.y, direction, 1, trail, 3);
                }
                if (sequence_time >= 450) {
                    action_data[0] = 1;
                    return;
                }
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.99f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            position.x += speed.x;
            position.y += speed.y;
            break;
        case 1:
            scale.y = scale.x += 0.01f;
            break;
        case 2:
            CheckGraze(0);
            CheckCancel(3);
            if (sequence_time >= 0 && !CoolDischarge(*this)) {
                return;
            }
            break;
        case 3:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time >= 10) {
                scale.y = scale.x *= 0.98f;
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            position.x += speed.x;
            position.y += speed.y;
            break;
        case 4:
            if (!action_data[0]) {
                scale.y = scale.x += 0.1f;
                if (scale.x >= 1) {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1 && sequence_time % 2 == 0) {
                rotation.z = static_cast<float>(RandomRange(360));
                scale.y = scale.x = ObjectSetup::RandomStep(10, 0.1f) + 2;
            }
            if (action_data[0] <= 1) {
                if ((fighter->action == 610 || fighter->action == 660) &&
                    fighter->sequence <= 1) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y + 275;
                } else {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 15) {
                    DimColumn(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            scale.y = scale.x += 0.5f;
            if (channels.alpha >= 15) {
                DimColumn(*this, 15);
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            CheckGraze(0);
            CheckCancel(0);
            if (sequence_time >= 4) {
                collision_limit = 0;
            }
            scale.y = scale.x *= 0.95f;
            if (channels.alpha >= 15) {
                DimColumn(*this, 15);
            } else {
                --lifetime;
                return;
            }
            break;
        }
        FinishAt(*this, 2);
        return;

    // Each point owns one edge. The center signals the points to release after moving.
    case 861:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.005f;
            if (!action_data[0]) {
                if (linked_parent) {
                    if (!StarPoint(*this)) {
                        return;
                    }
                } else {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                scale.y = scale.x *= 0.9f;
                if (scale.x <= 0.5f) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 1:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                scale.y = scale.x += 0.02f;
                if (sequence_time >= 15) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            if (action_data[0]) {
                scale.y *= 0.9f;
                if (scale.y <= 0.5f) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else if (!StarEdge(*this)) {
                return;
            }
            break;
        case 3:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 25) {
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 4:
            if (action_data[0]) {
                --lifetime;
                return;
            }
            TurnTowardOpponent(0, 1, 100);
            ObjectSetup::StartMotion(*this);
            parameters[1] += 0.01f;
            if (sequence_time >= 240) {
                action_data[0] = 1;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    // Effects attached to strikes.
    case 898:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (frame == 4) {
                scale.x *= 0.995f;
                scale.y *= 0.9995f;
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            if (sequence_time == 2) {
                scale.y = scale.x = 1;
            }
            if (sequence_time > 30 && !StrikeFade(*this, 15)) {
                return;
            }
            scale.y = scale.x *= 0.95f;
            break;
        case 2:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 100;
            if (sequence_time > 10 && !StrikeFade(*this, 5)) {
                return;
            }
            scale.y = scale.x += 0.01f;
            break;
        }
        AdvanceLifetime(*this);
        return;

    // Sequence 6 tracks the strike while its flag is set, unlike the adjacent sequences.
    case 899:
        switch (sequence) {
        case 4:
            if (!action_data[0]) {
                StrikeOffset(*this, 166, 137);
                if (fighter->action != 408) {
                    --lifetime;
                    return;
                }
                if (fighter->frame >= 8) {
                    action_data[0] = 1;
                    scale.y = scale.x = 1.5f;
                    return;
                }
            }
            if (action_data[0] > 0) {
                scale.y = scale.x *= 0.85f;
                if (scale.x <= 0.01) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            StrikeOffset(*this, 166, 137);
            if (sequence_time >= 6) {
                scale.y = scale.x *= 0.85f;
                if (scale.x <= 0.01) {
                    --lifetime;
                    return;
                }
            }
            if (fighter->action != 408 && fighter->action != 323 && fighter->action != 302) {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (action_data[0] == 1) {
                StrikeOffset(*this, 96, 129);
                if (fighter->action != 300 || fighter->frame >= 6) {
                    action_data[0] = 1;
                }
            } else {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 15) {
                    DarkenArc(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            if (fighter->action == 307) {
                MatchFighter(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            if (fighter->action != 308 && fighter->action != 418) {
                --lifetime;
                return;
            }
            MatchFighter(*this);
            break;
        case 9:
            if ((fighter->action != 301 && fighter->action != 305 && fighter->action != 306) ||
                (!fighter->sequence && !fighter->frame)) {
                --lifetime;
                return;
            }
            MatchFighter(*this);
            break;
        case 10:
            if (fighter->action == 304) {
                MatchFighter(*this);
            } else {
                --lifetime;
                return;
            }
            break;
        case 11:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 408 && fighter->action != 323 && fighter->action != 302 &&
                fighter->action != 608) {
                --lifetime;
                return;
            }
            break;
        }
        if (sequence == 7 || sequence == 8 || sequence == 9 || sequence == 10 || sequence == 11) {
            if (!fighter->hit_stop) {
                AdvanceLifetime(*this);
            }
        } else {
            AdvanceLifetime(*this);
        }
        if (Entered(*this, 8)) {
            --lifetime;
            return;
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
            return;
        }
        if (Entered(*this, 12)) {
            --lifetime;
        }
        return;

    // Story attacks.
    case 900:
        if (fighter->hp <= 0 && !action_data[0]) {
            action_data[0] = 1;
        }
        switch (sequence) {
        case 0:
            scale.y = scale.x += 0.005f;
            if (linked_parent) {
                PairOrbit(*this, 900);
                if (!linked_parent->collision_limit) {
                    scale.y = scale.x *= 0.9f;
                    if (scale.x <= 0.5f) {
                        if (channels.alpha >= 10) {
                            DimSpark(*this, 10);
                        } else {
                            --lifetime;
                            return;
                        }
                    }
                } else {
                    if (sequence_time % 5 == 0) {
                        float spark[3];
                        spark[0] = static_cast<float>(RandomRange(360));
                        spark[1] = RandomRange(7) + 4.0f;
                        spark[2] = 3;
                        Spawn(900, position.x, position.y, direction, 1, spark, 3);
                    }
                    if (sequence_time % 10 == 0 && g_Difficulty == 3) {
                        float shot[3];
                        shot[0] = linked_parent->rotation.z + 90;
                        shot[1] = 0;
                        shot[2] = 7;
                        Spawn(900, position.x, position.y, direction, 1, shot, 3);
                    }
                }
            } else {
                scale.y = scale.x *= 0.9f;
                if (scale.x <= 0.5f) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.y = scale.x += 0.02f;
            if (sequence_time >= 15) {
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            ExtendPair(*this);
            if (!collision_limit || sequence_time >= 300) {
                collision_limit = 0;
                scale.y *= 0.9f;
                if (scale.y <= 0.1f) {
                    if (channels.alpha >= 10) {
                        DimSpark(*this, 10);
                    } else {
                        --lifetime;
                        return;
                    }
                }
            }
            position.x += Cos(-parameters[1]) * (direction * 3);
            position.y += Sin(-parameters[1]) * 3;
            break;
        case 3:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x *= 0.9f;
            if (sequence_time >= 25) {
                if (channels.alpha >= 5) {
                    DimSpark(*this, 5);
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        case 4:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.x *= 0.95f;
            break;
        case 5:
            if (fighter->action != 710 && !action_data[0]) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            } else {
                FollowSource(100, 145);
                scale.y = scale.x *= 0.9f;
            }
            break;
        case 6:
            scale.y = scale.x += 0.3f;
            if (channels.alpha >= 10) {
                DimSpark(*this, 10);
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (collision || sequence_time >= 60) {
                collision_limit = 0;
                if (channels.alpha >= 15) {
                    DimSpark(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        FinishAt(*this, 5);
        if (sequence == 4 && !frame_time && frame == 3) {
            LaunchPair(*this);
        }
        return;

    case 910:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!StrikePattern(*this)) {
                return;
            }
            break;
        case 1:
            scale.x *= 0.98f;
            scale.y -= 0.001f;
            CheckGraze(0);
            CheckCancel(0);
            DecayBolt(*this, 0.95f);
            if (sequence_time >= 10) {
                if (channels.alpha >= 15) {
                    DarkenArc(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            scale.y = scale.x += action_values[0];
            DecayBolt(*this, 0.85f);
            if (sequence_time >= 3) {
                if (channels.alpha >= 20) {
                    DarkenArc(*this, 20);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 12) {
                if (channels.alpha > 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            position.y *= 0.85f;
            scale.x *= 0.99f;
            scale.y *= 0.95f;
            if (sequence_time >= parameters[1]) {
                EndStrike(*this);
                return;
            }
            break;
        case 5:
            RotateRing(*this);
            scale.y = scale.x *= 0.95f;
            DecayBolt(*this, 0.95f);
            if (sequence_time >= 10) {
                if (channels.alpha >= 15) {
                    DarkenArc(*this, 15);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            if (channels.alpha <= 245) {
                channels.alpha += 10;
            } else {
                channels.alpha = 255;
            }
            if (!linked_parent) {
                --lifetime;
                return;
            }
            scale.y = scale.x += 0.02f;
            break;
        case 7:
            if (fighter->hp <= 0 && !action_data[0]) {
                action_data[0] = 1;
            }
            if (sequence_time >= 60) {
                action_data[0] = 1;
            }
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.9f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            if (collision || action_data[0] == 1) {
                rotation.z = static_cast<float>(RandomRange(360));
                NextSequence();
                speed.x = 0;
                speed.y = 0;
                return;
            }
            Move(*this);
            break;
        case 8:
            scale.y = scale.x += 0.05f;
            break;
        }
        FinishAt(*this, 2);
        return;

    // Contact shortens the active time instead of restarting the veil.
    case 920:
        if (fighter->hp <= 0 && !action_data[0]) {
            action_data[0] = 1;
        }
        switch (sequence) {
        case 1:
            if (fighter->action != 730 && !action_data[0]) {
                action_data[0] = 1;
            }
            if (action_data[0] == 1) {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 10) {
                    DimSpark(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
                break;
            }
            FollowSource(0, 275);
            scale.y = scale.x *= 0.9f;
            break;
        case 2:
            if (fighter->action == 730) {
                FollowSource(0, 100);
            } else {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                VeilSpark(*this, 920);
                if (collision == kGrazed) {
                    collision_limit = 1;
                    collision = kNoContact;
                    ++action_data[1];
                }
                if (collision == kClashLost) {
                    collision_limit = 1;
                    collision = kNoContact;
                    action_data[1] += 2;
                }
                if (collision == kClashWon) {
                    collision_limit = 1;
                    collision = kNoContact;
                    action_data[1] += 20;
                }
                if (collision && ++action_data[1] >= 10) {
                    action_data[1] = 0;
                    collision = kNoContact;
                    collision_limit = 1;
                }
                float duration;
                switch (g_Difficulty) {
                case 3: duration = 600; break;
                case 2: duration = 540; break;
                case 1: duration = 480; break;
                case 0: duration = 360; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
                default: duration = 360; break;
#endif
                }
                if (action_data[1] + sequence_time >= duration || fighter->action != 730) {
                    action_data[0] = 1;
                }
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!action_data[0]) {
                if (linked_parent) {
                    if (linked_parent->action_data[0] == 1) {
                        action_data[0] = 1;
                        return;
                    }
                    VeilShadow(*this);
                }
            } else {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            if (!VeilFragment(*this)) {
                return;
            }
            break;
        case 5:
            if (!VeilPulse(*this)) {
                return;
            }
            break;
        case 6:
            scale.y = scale.x += 0.35f;
            if (sequence_time >= 10) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            ObjectSetup::StartMotion(*this);
            if (position.x > kStageWidth + 100 || position.x < -100 ||
                position.y > 1060 || position.y < -100) {
                --lifetime;
                return;
            }
            if (collision || position.y <= 0 || action_data[0] == 1) {
                rotation.z = static_cast<float>(RandomRange(360));
                NextSequence();
                speed.x = 0;
                speed.y = 0;
                return;
            }
            Move(*this);
            break;
        case 8:
            scale.y = scale.x += 0.05f;
            break;
        case 9:
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                action_data[0] = linked_parent->action_data[0];
            } else {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                if (channels.alpha <= 250) {
                    channels.alpha += 5;
                } else {
                    channels.alpha = 255;
                }
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.3f + 1.2f;
            } else {
                scale.y = scale.x *= 0.995f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 1)) {
            --lifetime;
        }
        if (Entered(*this, 9)) {
            --lifetime;
        }
        return;

    case 930:
        if (fighter->hp <= 0 && !action_data[0]) {
            action_data[0] = 1;
        }
        switch (sequence) {
        case 0:
            if (!VeilShot(*this)) {
                return;
            }
            break;
        case 1:
            scale.y = scale.x += 0.05f;
            break;
        case 2:
            if (!action_data[0]) {
                scale.y += 0.01f;
                if (scale.y > 0.25f) {
                    scale.y = 0.25f;
                }
                if (sequence_time >= 60) {
                    fighter->PlayCharacterSound(1);
                    NextSequence();
                    collision_limit = 1;
                    scale.y = 2;
                    return;
                }
            } else {
                scale.y *= 0.98f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!action_data[0]) {
                CheckGraze(0);
                CheckCancel(0);
                if (sequence_time >= 30) {
                    action_data[0] = 1;
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.98f;
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            scale.y = scale.x += 0.5f;
            if (sequence_time >= 10) {
                if (channels.alpha >= 10) {
                    DarkenArc(*this, 10);
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        FinishAt(*this, 2);
        return;

    // Shared particles, entrance and guard effects.
    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;

    case 995:
        switch (sequence) {
        case 0:
            action_values[0] -= 15;
            channels.green = static_cast<unsigned char>(fighter->entrance_tint);
            channels.blue = static_cast<unsigned char>(fighter->entrance_tint);
            SetUV(0, action_values[0]);
            if (fighter->unknown_86c[0] > 0) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
        case 2:
            channels.green = static_cast<unsigned char>(fighter->entrance_tint);
            channels.blue = static_cast<unsigned char>(fighter->entrance_tint);
            if (fighter->unknown_86c[0] > 0) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            position.y += 30;
            if (position.y > 800) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 998:
        rotation.z += 20;
        scale.y = scale.x += 0.05f;
        if (fighter->action > 153 && fighter->action < 158) {
            StrikeOffset(*this, 58, 87);
        }
        if (fighter->action > 149 && fighter->action < 154) {
            StrikeOffset(*this, 71, 137);
        }
        if (fighter->action == 158) {
            StrikeOffset(*this, 43, 136);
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
        if (Entered(*this, 1)) {
            fighter->guard_effect_active = 0;
        }
        return;

    default:
        UpdateCommonAction();
        return;
    }
}
