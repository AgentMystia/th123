#include "fighters/utsuho.h"

#include "core/math.h"
#include <cmath>
#pragma inline_depth(0)
#include "fighters/utsuho_object_skills.h"
#include "fighters/utsuho_object_spells.h"
#include "fighters/utsuho_object_story.h"

void UtsuhoObject::SetOrbitPosition(float radius, float angle, float rotation,
                                    float center_x, float center_y, float scale_x, float scale_y) {
    float x = Cos(angle) * radius * scale_x;
    float y = Sin(angle) * radius * scale_y;
    if (rotation != 0) {
        const float dx = Cos(rotation) * x - Sin(rotation) * y;
        const float dy = Cos(rotation) * y + Sin(rotation) * x;
        x = dx;
        y = dy;
    }
    position.x = center_x + direction * x;
    position.y = center_y + y;
}

void UtsuhoObject::Update() {
    using namespace utsuho_objects;

    // The named references and separate scale writes keep VC8's x87
    // operand order for growth, rotation and the pillar's ground offset.
    float& horizontal_speed = speed.x;
    float& growth = action_values[0];
    switch (action) {
    case 800:
        if (collision == kClashCanceled || Outside(*this)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 1.03f;
            CheckGraze(5);
            if (sequence_time > 180 || collision) {
                Burst(*this);
                return;
            }
            break;
        case 1:
            scale.x *= 0.98f;
            scale.y = scale.x;
            if (sequence_time >= 4) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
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
            rotation.x = rotation.x + 3;
            rotation.y = rotation.y - 7;
            FollowParent(*this);
            ExpandFlare(*this, 0.94f);
            if (linked_parent->sequence == 1) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            rotation.x = rotation.x - 3;
            rotation.y = rotation.y + 7;
            FollowParent(*this);
            ExpandFlare(*this, 0.96f);
            if (linked_parent->sequence == 1) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            ShotBox(*this);
            CheckGraze(5);
            if (!collision_limit) {
                if (!action_data[0]) {
                    fighter->PlayCharacterSound(1);
                    action_data[0] = 1;
                }
                scale.x = scale.x * 0.9f;
                scale.y = scale.y * 0.9f;
                parameters[1] = parameters[1] * 0.98f;
                ObjectSetup::StartMotion(*this);
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            } else if (RandomRange(100) <= 25) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(7) + 3.0f;
                args[2] = 7;
                Spawn(800, position.x, position.y, direction, 1, args, 3);
            }
            if (position.x > kStageWidth + 200 || position.x < -200 ||
                position.y > 1280 || position.y < -300) {
                --lifetime;
                return;
            }
            break;
        case 5:
            if (!action_data[0]) {
                if (!ShotOwner(*this)) {
                    action_data[0] = 1;
                    ClearTrail();
                    return;
                }
                if (fighter->sequence <= 2) {
                    AimShot(*this);
                    Move(*this);
                } else {
                    action_data[0] = 1;
                }
                if (fighter->release_light_shot) {
                    if (fighter->sequence == 2) {
                        action_data[1] = 1;
                    }
                    NextSequence();
                    return;
                }
            } else {
                horizontal_speed = 0;
                speed.y = 0;
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            if (!action_data[0]) {
                if (!ShotOwner(*this)) {
                    action_data[0] = 1;
                    ClearTrail();
                    return;
                }
                if (fighter->sequence == 3) {
                    action_data[0] = 1;
                } else {
                    AimShot(*this);
                }
                if (!action_data[1]) {
                    FireSpread(*this, 20, 5);
                } else {
                    FireSpread(*this, 40, 9);
                }
            } else {
                speed.x = 0;
                speed.y = 0;
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            parameters[1] = parameters[1] * 0.92f;
            scale.x *= 0.92f;
            scale.y = scale.x;
            if (parameters[1] <= 0.5f) {
                parameters[1] = 0.5f;
            }
            ObjectSetup::StartMotion(*this);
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
        return;

    case 801:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 4)) {
                --lifetime;
                return;
            }
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            rotation.z = static_cast<float>(RandomRange(360));
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.92f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            CheckGraze(15);
            CheckCancel(5);
            if (sequence_time > 240 || collision ||
                (!fighter->sequence && !fighter->frame && !fighter->frame_time &&
                 (fighter->action == 401 || fighter->action == 405))) {
                Burst(*this);
                return;
            }
            break;
        case 1:
            scale.x *= 0.9f;
            scale.y = scale.x;
            if (sequence_time >= 4) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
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
            FollowParent(*this);
            ExpandFlare(*this, 0.94f);
            if (linked_parent->sequence == 1) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            rotation.x = rotation.x - 3;
            rotation.y = rotation.y + 7;
            FollowParent(*this);
            ExpandFlare(*this, 0.96f);
            if (linked_parent->sequence == 1) {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!linked_parent || linked_parent->sequence) {
                --lifetime;
                return;
            }
            OrbitShot(*this, 6);
            break;
        case 5:
            if (!linked_parent || linked_parent->sequence) {
                --lifetime;
                return;
            }
            OrbitShot(*this, -6);
            break;
        }
        Move(*this);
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
            AccelerateCore(*this, 802);
            if (position.x > kStageWidth + 600 || position.x < -600) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            scale.x += growth;
            scale.y = scale.x;
            action_values[0] = action_values[0] * 0.9f;
            if (action_values[0] <= 0.005) {
                action_values[0] = 0.005f;
            }
            if (sequence_time >= 10) {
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
        case 3:
            SetVelocity(parameters[0], action_values[0]);
            action_values[0] = action_values[0] * 0.9f;
            if (action_values[0] < 0.25f) {
                action_values[0] = 0.25f;
            }
            scale.x *= 0.995f;
            scale.y = scale.x;
            if (sequence_time >= 5) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.blue -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            position.x = position.x +
                         (direction * speed.x * (Cos(90 - parameters[1]) * 0.25f + 0.75f));
            position.y = position.y + (speed.y - (Sin(90 - parameters[1]) * 0.25f + 0.75f));
            break;
        case 4:
            action_values[0] = action_values[0] * 0.9f;
            if (action_values[0] < 0.005f) {
                action_values[0] = 0.005f;
            }
            scale.x += growth;
            scale.y = scale.x;
            if (sequence_time >= 5) {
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
        case 5:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            if (linked_parent->collision_limit <= 0) {
                if (channels.alpha >= 40) {
                    channels.alpha -= 40;
                } else {
                    --lifetime;
                    return;
                }
                scale.x *= 0.85f;
                scale.y = scale.x;
            } else {
                channels.alpha = static_cast<unsigned char>(Sin(sequence_time * 15.0f) * 55 + 200);
            }
            break;
        case 6:
            if (SpawnOnHit(0, 0, 1) || !linked_parent) {
                --lifetime;
                return;
            }
            action_values[0] = action_values[0] + 5;
            SetOrbitPosition(action_values[0] + 100, parameters[1] - sequence_time * 6.0f,
                             parameters[0], linked_parent->position.x, linked_parent->position.y,
                             0.25f, 1);
            if (Cos(parameters[1] - sequence_time * 6.0f) >= 0) {
                layer = -1;
            } else {
                layer = 1;
            }
            scale.y = scale.x = 1 - Cos(parameters[1] - sequence_time * 6.0f) * 0.25f;
            if (linked_parent->collision_limit <= 0) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 803:
        switch (sequence) {
        case 0:
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            if (linked_parent) {
                FollowParent(*this);
                if (linked_parent->action_data[0]) {
                    scale.x *= 0.85f;
                    scale.y = scale.x;
                    if (scale.x < 0.01f) {
                        --lifetime;
                        return;
                    }
                } else {
                    BeamSparks(*this, false);
                }
            } else {
                scale.x *= 0.85f;
                scale.y = scale.x;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            action_values[0] = action_values[0] - 20;
            action_values[1] = action_values[1] + 35;
            if (!action_data[0]) {
                SetExtraBox(0, static_cast<int>(scale.y * 60), static_cast<int>(action_values[1]),
                            static_cast<int>(scale.y * -60), static_cast<short>(parameters[0]),
                            0, 0);
                CheckGraze(0);
                if (collision) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (++action_data[1] >= 3) {
                        collision = kNoContact;
                        action_data[1] = 0;
                    }
                }
                if (collision_limit <= 0) {
                    action_data[0] = 1;
                    return;
                }
                if (!AimBeam(*this)) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->action > 49 && fighter->action < 150) {
                    BeamBreak(*this, false);
                    return;
                }
            } else {
                collision_limit = 0;
                scale.y = scale.y * 0.85f;
                if (scale.y <= 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            {
                rotation.z = static_cast<float>(RandomRange(360));
                if (!linked_parent) {
                    --lifetime;
                    return;
                }
                const float length = linked_parent->action_values[1];
                position.x = linked_parent->position.x +
                    linked_parent->direction * (Cos(-linked_parent->rotation.z) * length);
                position.y = linked_parent->position.y +
                    Sin(-linked_parent->rotation.z) * length;
                if (linked_parent->action_data[0]) {
                    scale.x = scale.y *= 0.8f;
                    if (scale.y <= 0.01f) {
                        --lifetime;
                        return;
                    }
                } else {
                    BeamSparks(*this, true);
                }
            }
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.9f;
            scale.x = scale.x * 1.02f;
            scale.y = scale.y * 0.925f;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
                channels.blue -= 7;
                channels.green -= 7;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 1) {
            SetRect(action_values[0], 0, action_values[1], 256);
        }
        return;

    case 804:
        if (!sequence) {
            ObjectSetup::StartMotion(*this);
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
            scale.x *= 0.85f;
            scale.y = scale.x;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
        }
        if (!Outside(*this)) {
            AdvanceLifetime(*this);
            return;
        }
        --lifetime;
        return;

    case 809:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            AccelerateCore(*this, 809);
            if (position.y <= GroundHeight()) {
                fighter->PlayCharacterSound(11);
                ShakeCamera(10);
                GroundBurst(*this);
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 2:
            scale.x += growth;
            scale.y = scale.x;
            action_values[0] = action_values[0] * 0.9f;
            if (action_values[0] <= 0.005) {
                action_values[0] = 0.005f;
            }
            if (sequence_time >= 10) {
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
        case 3:
            SetVelocity(parameters[0], action_values[0]);
            action_values[0] = action_values[0] * 0.9f;
            if (action_values[0] < 0.25f) {
                action_values[0] = 0.25f;
            }
            scale.x *= 0.995f;
            scale.y = scale.x;
            if (sequence_time >= 5) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.blue -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            position.x = position.x +
                         (direction * speed.x * (Cos(90 - parameters[1]) * 0.25f + 0.75f));
            position.y = position.y + (speed.y - (Sin(90 - parameters[1]) * 0.25f + 0.75f));
            break;
        case 4:
            action_values[0] = action_values[0] * 0.9f;
            if (action_values[0] < 0.005f) {
                action_values[0] = 0.005f;
            }
            scale.x += growth;
            scale.y = scale.x;
            if (sequence_time >= 5) {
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
        case 5:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            if (linked_parent->collision_limit <= 0) {
                if (channels.alpha >= 40) {
                    channels.alpha -= 40;
                } else {
                    --lifetime;
                    return;
                }
                scale.x *= 0.85f;
                scale.y = scale.x;
            } else {
                channels.alpha = static_cast<unsigned char>(Sin(sequence_time * 15.0f) * 55 + 200);
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 810: {
        float& angle = rotation.z;
        switch (sequence) {
        case 0:
        case 4:
        case 5:
            if (!action_data[1]) {
                if (channels.alpha != 255) {
                    if (channels.alpha >= 225) {
                        channels.alpha = 255;
                        collision_limit = 99;
                    } else {
                        channels.alpha += 30;
                    }
                }
                parameters[0] = parameters[0] + ((2 - parameters[1] / 240) * 6);
                parameters[1] = parameters[1] * 0.96f;
                action_values[0] = action_values[0] + 0.45f;
                action_values[1] = action_values[1] + action_values[0];
                position.x = fighter->position.x +
                             direction * ((parameters[1] + action_values[2]) * Cos(-parameters[0]));
                position.y = fighter->position.y + 100 + action_values[1];
                if (Sin(parameters[0]) > 0) {
                    layer = -1;
                } else {
                    layer = 1;
                }
                scale.y = scale.x = Sin(-parameters[0]) * 0.2f + 1;
                CheckGraze(0);
                if (collision && ++action_data[0] >= 10) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
                if (sequence_time % 3 == 0) {
                    float args[] = {0, 0, 2};
                    Spawn(810, position.x + RandomRange(20) - 10, position.y + RandomRange(20) - 10,
                          direction, layer, args, 3);
                }
                if (!IsErupting(*this) || sequence_time >= static_cast<int>(parameters[3])) {
                    action_data[1] = 1;
                    collision_limit = 0;
                    return;
                }
            } else {
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            rotation.z = rotation.z + 2;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            layer = linked_parent->layer;
            channels.alpha = linked_parent->channels.alpha;
            FollowParent(*this);
            if (linked_parent->action_data[1]) {
                --lifetime;
                return;
            }
            scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.3f + 1;
            break;
        case 2:
            angle = angle + growth;
            scale.y = ObjectMotion::Accumulate(scale.x, action_values[1]);
            break;
        case 3:
            if (!action_data[1]) {
                if (!IsErupting(*this)) {
                    action_data[1] = 1;
                    return;
                }
                if (fighter->sequence > 1) {
                    action_data[1] = 1;
                }
                position.x = fighter->position.x;
                position.y = GroundHeight();
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
            } else {
                scale.x *= 0.99f;
                scale.y = scale.x;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            if (sequence_time % 4 == 3) {
                rotation.z = static_cast<float>(RandomRange(360));
            }
            if (!action_data[0]) {
                if (channels.alpha <= 230) {
                    channels.alpha += 25;
                } else {
                    channels.alpha = 255;
                }
                CheckGraze(0);
                if (collision && ++action_data[1] >= 10) {
                    action_data[1] = 0;
                    collision = kNoContact;
                    collision_limit = 1;
                }
                if (!IsErupting(*this)) {
                    --lifetime;
                    return;
                }
                if (fighter->sequence <= 1) {
                    FollowAnchor(*this);
                } else {
                    action_data[0] = 1;
                    collision_limit = 0;
                }
            } else {
                scale.x *= 0.95f;
                scale.y = scale.x;
                if (channels.alpha >= 13) {
                    channels.alpha -= 13;
                } else {
                    --lifetime;
                    return;
                }
                channels.red -= 13;
                channels.green -= 13;
            }
            break;
        }
        FinishAt(*this, 3);
        return;
    }

    case 811: {
        switch (sequence) {
        case 0: {
            if (collision == kClashCanceled || !IsRushing(*this, 1)) {
                --lifetime;
                return;
            }
            rotation.z = static_cast<float>(RandomRange(360));
            const float x = fighter->position.x + direction * 50;
            position.y = fighter->position.y + 115;
            position.x = x;
            break;
        }
        case 1:
            if (collision == kClashCanceled || !IsRushing(*this, 1)) {
                --lifetime;
                return;
            }
            RushRing(*this, action_values[0]);
            break;
        case 2: {
            if (collision == kClashCanceled || !IsRushing(*this, 0)) {
                --lifetime;
                return;
            }
            rotation.z = static_cast<float>(RandomRange(360));
            const float x = fighter->position.x;
            float y = fighter->position.y + 120;
            if (fighter->action >= 507) {
                y = fighter->position.y + 125;
            }
            position.y = y;
            position.x = x;
            scale.x = scale.x + 0.2f;
            if (scale.x > 2.5f) {
                scale.x = 2.5f;
            }
            scale.y = scale.x;
            SetExtraBox(static_cast<int>(-50 * scale.x), static_cast<int>(50 * scale.y),
                        static_cast<int>(50 * scale.x), static_cast<int>(-50 * scale.y),
                        static_cast<short>(parameters[0]), 0, 0);
            break;
        }
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (Entered(*this, 2)) {
            --lifetime;
        }
        return;
    }

    case 812:
        switch (sequence) {
        case 0:
            DrawInSparks(*this);
            if ((fighter->action != 510 && fighter->action != 511) ||
                (!fighter->sequence && fighter->frame >= 5)) {
                --lifetime;
                return;
            }
            if (fighter->sequence == 3) {
                ThrowSparks(*this);
            }
            if (fighter->sequence == 4) {
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.x += 0.02f;
            scale.y = scale.x;
            break;
        case 2:
            scale.x += 0.05f;
            scale.y = scale.x;
            speed.y = speed.y + 0.75f;
            if (speed.y > 12.5f) {
                speed.y = 12.5f;
            }
            if (channels.alpha >= 12) {
                channels.alpha -= 12;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 12;
            channels.blue -= 12;
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.8f;
            scale.x += 0.03f;
            scale.y = scale.x;
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (Entered(*this, 2) || Entered(*this, 4)) {
            --lifetime;
        }
        return;

    case 815:
        skill_index = 1;
        switch (sequence) {
        case 0:
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 1, 4)) {
                --lifetime;
                return;
            }
            if (linked_parent) {
                FollowParent(*this);
                if (linked_parent->action_data[0]) {
                    scale.x *= 0.85f;
                    scale.y = scale.x;
                    if (scale.x < 0.01f) {
                        --lifetime;
                        return;
                    }
                } else {
                    BeamSparks(*this, false);
                }
            } else {
                scale.x *= 0.85f;
                scale.y = scale.x;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            action_values[0] = action_values[0] - 20;
            action_values[1] = action_values[1] + 45;
            if (!action_data[0]) {
                SetExtraBox(-100, 80, static_cast<int>(action_values[1]), -80,
                            static_cast<short>(parameters[0]), 0, 0);
                CheckGraze(0);
                if (collision && ++action_data[1] >= 3) {
                    collision = kNoContact;
                    action_data[1] = 0;
                }
                if (collision_limit <= 0) {
                    action_data[0] = 1;
                    return;
                }
                if (!AimPillar(*this, false)) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->IsHit()) {
                    BeamBreak(*this, true);
                    return;
                }
            } else if (!CollapseColumn(*this)) {
                return;
            }
            break;
        case 2:
            {
                rotation.z = static_cast<float>(RandomRange(360));
                if (!linked_parent) {
                    --lifetime;
                    return;
                }
                const float length = linked_parent->action_values[1];
                position.x = linked_parent->position.x +
                    linked_parent->direction * (Cos(-linked_parent->rotation.z) * length);
                position.y = linked_parent->position.y +
                    Sin(-linked_parent->rotation.z) * length;
                if (linked_parent->action_data[0]) {
                    scale.x = scale.y *= 0.8f;
                    if (scale.y <= 0.01f) {
                        --lifetime;
                        return;
                    }
                } else {
                    BeamSparks(*this, true);
                }
            }
            break;
        case 3:
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.9f;
            scale.x = scale.x * 1.02f;
            scale.y = scale.y * 0.925f;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
                channels.blue -= 7;
                channels.green -= 7;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 4, 5)) {
                --lifetime;
                return;
            }
            if (linked_parent) {
                FollowParent(*this);
                if (linked_parent->action_data[0]) {
                    scale.x *= 0.85f;
                    scale.y = scale.x;
                    if (scale.x < 0.01f) {
                        --lifetime;
                        return;
                    }
                }
            } else {
                scale.x *= 0.85f;
                scale.y = scale.x;
                if (scale.x < 0.01f) {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5: {
            action_values[0] = action_values[0] - 20;
            rotation.z = parameters[0] *= 0.9f;
            // Measure the ground offset at the current position. AimPillar
            // moves the origin before PillarFlames applies that offset.
            const float reach = Tan(90 - parameters[0]) * position.y;
            const float& height = position.y;
            action_values[1] = sqrtf(reach * reach + height * height);
            if (parameters[0] < 5) {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                if (!AimPillar(*this, true)) {
                    action_data[0] = 1;
                    return;
                }
                PillarFlames(*this, reach);
                if (fighter->IsHit()) {
                    --lifetime;
                    return;
                }
            } else if (!CollapseColumn(*this)) {
                return;
            }
            break;
        }
        case 6:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            {
                rotation.z = static_cast<float>(RandomRange(360));
                if (!linked_parent) {
                    --lifetime;
                    return;
                }
                const float length = linked_parent->action_values[1];
                position.x = linked_parent->position.x +
                    linked_parent->direction * (Cos(-linked_parent->rotation.z) * length);
                position.y = linked_parent->position.y +
                    Sin(-linked_parent->rotation.z) * length;
                if (linked_parent->action_data[0]) {
                    scale.x = scale.y *= 0.8f;
                    if (scale.y <= 0.01f) {
                        --lifetime;
                        return;
                    }
                } else {
                    BeamSparks(*this, true);
                }
            }
            break;
        case 7:
        case 9:
            CheckGraze(0);
            if (frame >= 1) {
                scale.x += 0.01f;
                scale.y = scale.x;
            }
            if (frame <= 11 && SpawnOnHit(0, 1, 2)) {
                --lifetime;
                return;
            }
            break;
        case 8:
            scale.x += 0.025f;
            scale.y = scale.x;
            if (channels.alpha >= 8) {
                channels.alpha -= 8;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 8;
            channels.blue -= 8;
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 1 || sequence == 5) {
            SetRect(action_values[0], 0, action_values[1], 256);
        }
        if ((sequence == 7 || sequence == 9) && !frame_time && frame == 1) {
            fighter->ShakeCamera(8);
            GroundBurst(*this, true);
        }
        if (Entered(*this, 8)) {
            --lifetime;
        }
        return;

    case 816:
        skill_index = 5;
        switch (sequence) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            CheckGraze(0);
            if (sequence == 0 || sequence == 1 || sequence == 3 || sequence == 4) {
                if (SpawnOnHit(0, 3, 5)) {
                    --lifetime;
                    return;
                }
                if (sequence_time % 2 == 0) {
                    float args[3];
                    args[0] = static_cast<float>(RandomRange(360));
                    args[1] = RandomRange(3) + 15.0f;
                    args[2] = 7;
                    Spawn(816, position.x, GroundHeight(position.x), direction,
                          1 - 2 * (Sin(args[0]) >= 0), args, 3);
                }
            }
            if (sequence == 1 || sequence == 4) {
                int duration = 2;
                if (fighter->skill_levels[5] >= 2) {
                    duration = 8;
                }
                if (fighter->skill_levels[5] >= 4) {
                    duration = 20;
                }
                if (sequence_time >= duration || collision_limit <= 0) {
                    NextSequence();
                    return;
                }
            }
            break;
        case 6:
            if (!action_data[0]) {
                if (fighter->action == 525 || fighter->action == 526) {
                    position.x = fighter->position.x;
                    position.y = fighter->position.y;
                    if (fighter->frame < 14) {
                        break;
                    }
                }
                action_data[0] = 1;
            } else {
                scale.x -= 0.05f;
                scale.y = scale.x;
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                    channels.red -= 15;
                    channels.green -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            rotation.z = rotation.z + action_values[0];
            action_values[0] = action_values[0] * 0.9f;
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.94f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            ++action_values[0];
            speed.y = speed.y + action_values[0];
            if (channels.alpha >= 8) {
                channels.alpha -= 8;
                channels.blue -= 8;
                channels.green -= 8;
            } else {
                --lifetime;
                return;
            }
            position.x = position.x + direction * speed.x;
            position.y = position.y + speed.y * 0.2f;
            break;
        case 8:
            if (!action_data[0]) {
                if (linked_parent) {
                    FollowParent(*this);
                    if (linked_parent->sequence != 2 && linked_parent->sequence != 5) {
                        break;
                    }
                }
                action_data[0] = 1;
            } else {
                scale.x -= 0.05f;
                scale.y = scale.x;
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                    channels.red -= 15;
                    channels.green -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 9:
            scale.x += 0.15f;
            scale.y = scale.x;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.red -= 15;
                channels.green -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (Entered(*this, 3)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 6)) {
            --lifetime;
        }
        return;

    case 817:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (!IsRushBlast(*this) || fighter->sequence >= 2) {
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.x += parameters[1];
            scale.y = scale.x;
            parameters[1] = parameters[1] * 0.95f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
            } else {
                --lifetime;
                return;
            }
            if (channels.green < 20) {
                break;
            }
            channels.green -= 20;
            channels.red -= 20;
            break;
        case 2:
            scale.x += 0.01f;
            scale.y = scale.x;
            rotation.z = action_values[0];
            action_values[0] = action_values[0] * 0.99f;
            parameters[1] = parameters[1] * 0.98f;
            ObjectSetup::StartMotion(*this);
            speed.x = speed.x * 0.25f;
            speed.x = speed.x + action_values[1];
            action_values[1] = action_values[1] * 0.92f;
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] - 0.5f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            Move(*this);
            CheckGraze(0);
            if (collision && ++action_data[0] > 2) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            if (sequence_time >= 30) {
                center.x = static_cast<float>(attack_frame->effect_x);
                center.y = static_cast<float>(-attack_frame->effect_y);
                collision_limit = 0;
                scale.x *= 0.98f;
                scale.y = scale.x;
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
        case 4:
        case 5:
        case 6:
            if (!IsRushBlast(*this)) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                position.y = fighter->position.y - fighter->attack_frame->effect_y;
                scale.x = scale.x + 0.2f;
                if (scale.x > 1) {
                    scale.x = 1;
                    if (!action_data[1]) {
                        collision_limit = 3;
                    }
                    action_data[1] = 1;
                }
                scale.y = scale.x;
                direction = fighter->direction;
                if (fighter->sequence >= 4) {
                    action_data[0] = 1;
                }
                CheckGraze(0);
                if (collision) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (++action_data[2] > 2) {
                        action_data[2] = 0;
                        collision = kNoContact;
                    }
                }
            } else {
                collision_limit = 0;
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
                channels.green -= 20;
                channels.red -= 20;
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
        case 2:
            if (!action_data[0]) {
                if (SpawnOnHit(0, 3, 5)) {
                    --lifetime;
                    return;
                }
                position.x = fighter->position.x + direction * 38;
                position.y = fighter->position.y + 294 + action_values[0];
                action_values[0] = action_values[0] + 0.5f;
                if (fighter->action < 540 || fighter->action > 544) {
                    action_data[0] = 1;
                    return;
                }
                CheckGraze(0);
                CheckCancel(0);
                if (collision && ++action_data[1] >= 7) {
                    action_data[1] = 0;
                    collision = kNoContact;
                }
                if (fighter->sequence == 2) {
                    ReleaseRings(*this);
                    return;
                }
                if (!sequence) {
                    rotation.z = rotation.z + 10;
                    if (sequence_time % 3 == 0) {
                        RingParticle(*this, 820, 50, 6);
                    }
                    int duration = 40;
                    if (fighter->skill_levels[2] >= 2) {
                        duration = 35;
                    }
                    if (fighter->skill_levels[2] >= 3) {
                        duration = 30;
                    }
                    if (fighter->skill_levels[2] >= 4) {
                        duration = 25;
                    }
                    if (sequence_time >= duration) {
                        ChargeWave(*this, 820, 1);
                        NextSequence();
                        return;
                    }
                }
                if (sequence == 1) {
                    rotation.z = rotation.z + 5;
                    if (sequence_time % 3 == 0) {
                        RingParticle(*this, 820, 100, 6);
                    }
                    if (sequence_time % 6 == 0) {
                        RingParticle(*this, 820, 100, 5);
                    }
                    int duration = 60;
                    if (fighter->skill_levels[2] >= 2) {
                        duration = 50;
                    }
                    if (fighter->skill_levels[2] >= 2) {
                        duration = 40;
                    }
                    if (fighter->skill_levels[2] >= 4) {
                        duration = 30;
                    }
                    if (sequence_time >= duration) {
                        ChargeWave(*this, 820, 2);
                        NextSequence();
                        return;
                    }
                }
                if (sequence == 2) {
                    rotation.z = rotation.z + 2;
                    if (sequence_time % 2 == 0) {
                        RingParticle(*this, 820, 125, 6);
                    }
                    if (sequence_time % 4 == 0) {
                        RingParticle(*this, 820, 150, 5);
                    }
                }
            } else {
                collision_limit = 0;
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            scale.x *= 0.95f;
            scale.y = scale.x;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
        case 9:
            scale.x += parameters[1] * action_values[0];
            scale.y = scale.x;
            action_values[0] = action_values[0] * 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            parameters[1] = parameters[1] * 0.9f;
            scale.x = scale.x * 0.98f;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x +
                direction * (Cos(180 - parameters[0]) * parameters[1]);
            position.y = linked_parent->position.y +
                Sin(180 - parameters[0]) * parameters[1];
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            parameters[1] = parameters[1] * 0.95f;
            scale.x *= 0.99f;
            scale.y = scale.x;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x +
                direction * (Cos(180 - parameters[0]) * parameters[1]);
            position.y = linked_parent->position.y +
                Sin(180 - parameters[0]) * parameters[1];
            if (parameters[1] <= 100) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (parameters[1] == 1) {
                if (sequence_time >= 40 || collision_limit <= 0) {
                    NextSequence();
                    return;
                }
                action_values[0] = action_values[0] + 0.5f;
            }
            if (parameters[1] == 2 || parameters[1] == 3) {
                if (sequence_time >= 60 || collision_limit <= 0) {
                    NextSequence();
                    return;
                }
                action_values[0] = action_values[0] + 0.5f;
            }
            if (parameters[1] == 4 || parameters[1] == 5 || parameters[1] == 6) {
                if (sequence_time >= 90 || collision_limit <= 0) {
                    NextSequence();
                    return;
                }
                action_values[0] = action_values[0] + 0.5f;
            }
            SetVelocity(parameters[0], action_values[0]);
            Move(*this);
            break;
        case 8:
            scale.x *= 0.85f;
            scale.y = scale.x;
            if (channels.alpha >= 25) {
                channels.alpha -= 25;
            } else {
                --lifetime;
                return;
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
        case 0:
        case 1:
        case 2:
            if (!action_data[0]) {
                if (SpawnOnHit(0, 3, 5)) {
                    --lifetime;
                    return;
                }
                speed.x = direction * (fighter->position.x +
                          fighter->direction * fighter->attack_frame->effect_x - position.x) * 0.5f;
                speed.y = (fighter->position.y - fighter->attack_frame->effect_y +
                           action_values[0] - position.y) * 0.5f;
                action_values[0] = action_values[0] + 1.5f;
                Move(*this);
                if (fighter->action < 545 || fighter->action > 549) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->sequence == 2 && fighter->frame == 2) {
                    ReleaseCore(*this);
                    return;
                }
                if (!sequence) {
                    rotation.z = static_cast<float>(RandomRange(360));
                    if (sequence_time % 3 == 0) {
                        RingParticle(*this, 821, 50, 6);
                    }
                    if (sequence_time % 20 == 0) {
                        ChargeWave(*this, 821, 1);
                    }
                    if (sequence_time % 6 == 0) {
                        RingParticle(*this, 821, 100, 5);
                    }
                }
            } else {
                collision_limit = 0;
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (SpawnOnHit(0, 3, 5)) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            scale.x = scale.x + 0.2f;
            if (scale.x > 2) {
                scale.x = 2;
            }
            scale.y = scale.y * 0.98f;
            if (scale.y < 0.25f) {
                scale.y = 0.25f;
            }
            if (position.y <= GroundHeight()) {
                GroundBurst(*this);
                fighter->PlayCharacterSound(53);
                --lifetime;
                return;
            }
            if (position.x < -100 || position.x > kStageWidth + 100) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 4:
            scale.x += parameters[1] * action_values[0];
            scale.y = scale.x;
            action_values[0] = action_values[0] * 0.95f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            parameters[1] = parameters[1] * 0.9f;
            scale.x = scale.x * 0.98f;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x +
                direction * (Cos(180 - parameters[0]) * parameters[1]);
            position.y = linked_parent->position.y +
                Sin(180 - parameters[0]) * parameters[1];
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            parameters[1] = parameters[1] * 0.95f;
            scale.x *= 0.99f;
            scale.y = scale.x;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            position.x = linked_parent->position.x +
                direction * (Cos(180 - parameters[0]) * parameters[1]);
            position.y = linked_parent->position.y +
                Sin(180 - parameters[0]) * parameters[1];
            if (parameters[1] <= 100) {
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            CheckGraze(0);
            break;
        case 8:
            scale.x += 0.2f;
            scale.y = scale.x;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 9:
            parameters[1] = parameters[1] - 0.5f;
            if (parameters[1] < 2) {
                parameters[1] = 2;
            }
            rotation.z = rotation.z + action_values[0];
            action_values[0] = action_values[0] * 0.98f;
            scale.x += 0.025f;
            scale.y = scale.x;
            ObjectSetup::StartMotion(*this);
            if (channels.alpha >= 7) {
                channels.alpha -= 7;
                channels.blue -= 7;
                channels.green -= 7;
            } else {
                --lifetime;
                return;
            }
            position.x = position.x + direction * speed.x;
            position.y = position.y + speed.y * 0.2f;
            break;
        case 10:
        case 13:
            PillarRise(*this);
            if (sequence_time >= 10) {
                scale.x = 4;
                scale.y = 4;
                action_values[0] = static_cast<float>(RandomRange(256));
                NextSequence();
                return;
            }
            break;
        case 11:
        case 14:
            action_values[0] = action_values[0] + 15;
            CheckGraze(0);
            CheckCancel(3);
            scale.x = scale.x * 0.9f;
            scale.y = scale.y + 0.1f;
            if (sequence_time >= 5) {
                collision_limit = 0;
            } else {
                scale.x = scale.x - 0.005f;
            }
            if (sequence_time >= 15) {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                    channels.blue -= 20;
                    channels.green -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 12:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if ((linked_parent->sequence == 11 || linked_parent->sequence == 14) &&
                linked_parent->sequence_time >= 10) {
                scale.x *= 0.95f;
                scale.y = scale.x;
                if (!FadeToRed(*this, 10)) {
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence >= 10 && sequence <= 14 && sequence != 12) {
            SetUV(action_values[0], 0);
        }
        if (Entered(*this, 8)) {
            --lifetime;
        }
        return;

    case 822:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            scale.x += growth;
            scale.y = scale.x;
            action_values[0] = action_values[0] - 0.02f;
            if (action_values[0] <= 0.005f) {
                action_values[0] = 0.005f;
            }
            if (!FadeToRed(*this, 10)) {
                return;
            }
            break;
        case 1:
            if (!action_data[0]) {
                if (SpawnOnHit(0, 1, 6)) {
                    --lifetime;
                    return;
                }
                rotation.z = static_cast<float>(RandomRange(360));
                if (fighter->action < 550 || fighter->action > 554) {
                    action_data[0] = 1;
                } else {
                    if (fighter->sequence == 2 && fighter->frame == 3) {
                        ReleaseSatellite(*this);
                        return;
                    }
                    if (fighter->sequence >= 3) {
                        action_data[0] = 1;
                    }
                }
                if (scale.x < 1) {
                    scale.x = scale.x + 0.1f;
                    if (scale.x >= 1) {
                        scale.x = 1;
                    }
                    scale.y = scale.x;
                }
            } else {
                scale.x *= 0.9f;
                scale.y = scale.x;
                if (!FadeToRed(*this, 15)) {
                    return;
                }
            }
            Move(*this);
            break;
        case 2:
        case 3:
        case 4:
            if (SpawnOnHit(0, 1, 6)) {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            CheckGraze(0);
            CheckCancel(1);
            if (collision_limit <= 0) {
                float args[] = {0, 0, 9};
                Spawn(822, position.x, position.y, direction, 1, args, 3);
                --lifetime;
                return;
            }
            if (RandomRange(100) <= 25) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(7) + 6.0f;
                args[2] = 7;
                Spawn(800, position.x, position.y, direction, 1, args, 3);
            }
            Move(*this);
            break;
        case 5:
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.95f;
            if (!FadeToRed(*this, 6)) {
                return;
            }
            scale.x *= 0.99f;
            scale.y = scale.x;
            Move(*this);
            break;
        case 6:
            action_values[0] = action_values[0] - 20;
            action_values[1] = action_values[1] + 45;
            if (!action_data[0]) {
                SetExtraBox(-100, 80, static_cast<int>(action_values[1]), -80,
                            static_cast<short>(parameters[0]), 0, 0);
                rotation.z = parameters[0];
                CheckGraze(0);
                if (collision) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (++action_data[1] >= 3) {
                        collision = kNoContact;
                        action_data[1] = 0;
                    }
                }
                if (collision_limit <= 0) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->action <= 549 || fighter->action >= 555 ||
                    fighter->sequence == 3 || (!fighter->sequence && !fighter->frame)) {
                    action_data[0] = 1;
                    return;
                }
                if (SpawnOnHit(0, 1, 6)) {
                    --lifetime;
                    return;
                }
            } else if (!CollapseColumn(*this)) {
                return;
            }
            break;
        case 7:
            if (!BeamTip(*this)) {
                return;
            }
            break;
        case 8:
            if (!BeamOrigin(*this)) {
                return;
            }
            break;
        case 9:
            scale.x *= 0.95f;
            scale.y = scale.x;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        case 10:
            scale.x += 0.05f;
            scale.y = scale.x;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 6) {
            SetRect(action_values[0], 0, action_values[1], 256);
        }
        if (Entered(*this, 3) || Entered(*this, 4)) {
            --lifetime;
            return;
        }
        if (Entered(*this, 5)) {
            --lifetime;
        }
        return;

    case 825:
        switch (sequence) {
        case 0:
            if (!JetEmitter(*this)) {
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            if (sequence_time >= 30) {
                float args[] = {parameters[0], 2, 2};
                if (fighter->skill_levels[3] >= 2) {
                    args[2] = 4;
                }
                Spawn(825, position.x, position.y, direction, 1, args, 3);
                fighter->PlayCharacterSound(67);
                --lifetime;
                return;
            }
            break;
        case 2:
        case 4:
            if (SpawnOnHit(0, 0, 2)) {
                --lifetime;
                return;
            }
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] + 0.75f;
            if (sequence_time > (fighter->skill_levels[3] + 3) * 10 || collision) {
                if (collision) {
                    fighter->PlayCharacterSound(1);
                }
                SetSequence(3);
                speed.x = 0;
                speed.y = 0;
                scale.x = 1;
                scale.y = 1;
                return;
            }
            Move(*this);
            break;
        case 3:
            scale.x *= 0.98f;
            scale.y = scale.x;
            if (sequence_time >= 4 && !Fade(*this, 12)) {
                return;
            }
            break;
        }
        FinishAt(*this, 4);
        return;

    case 826:
        switch (sequence) {
        case 0: {
            if (SpawnOnHit(0, 2, 5)) {
                --lifetime;
                return;
            }
            rotation.z = rotation.z + 4;
            float duration = 120;
            if (fighter->skill_levels[7] >= 1) {
                duration = 180;
            }
            if (fighter->skill_levels[7] >= 3) {
                duration = 240;
            }
            if (fighter->skill_levels[7] >= 4) {
                duration = 300;
            }
            TrackOrbit(*this);
            if (sequence_time % 45 == 0) {
                float args[] = {0, 0, 1};
                SpawnChild(826, position.x, position.y, direction, 1, args, 3);
            }
            if (sequence_time % 3 == 0) {
                float args[] = {0, 0, 4};
                Spawn(826, position.x, position.y, direction, layer, args, 3);
            }
            if (sequence_time >= duration || collision_limit <= 0) {
                OrbitBurst(*this);
                return;
            }
            break;
        }
        case 1:
            if (linked_parent) {
                FollowParent(*this);
            }
            scale.x += 0.05f;
            scale.y = scale.x;
            if (!Fade(*this, 5)) {
                return;
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] * 0.94f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            if (sequence_time >= 45 && !Fade(*this, 5)) {
                return;
            }
            Move(*this);
            break;
        case 3:
            rotation.z = static_cast<float>(RandomRange(360));
            if (!action_data[0]) {
                position.x = fighter->position.x;
                position.y = fighter->position.y + 125;
                scale.x += 0.08f;
                scale.y = scale.x;
                if (fighter->action < 565 || fighter->action > 569) {
                    action_data[0] = 1;
                } else if (fighter->sequence >= 1) {
                    action_data[0] = 1;
                }
            } else {
                scale.x += 0.2f;
                scale.y = scale.x;
                if (!Fade(*this, 35)) {
                    return;
                }
            }
            break;
        case 4:
            scale.x *= 0.98f;
            scale.y = scale.x;
            if (!Fade(*this, 15)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 827:
        switch (sequence) {
        case 0:
            rotation.z = rotation.z + 2;
            if (!action_data[1]) {
                if (sequence_time % 10 == 0) {
                    float args[] = {rotation.z, 0, 7};
                    Spawn(827, position.x, position.y, direction, 1, args, 3);
                }
                if (SpawnOnHit(0, 3, 5)) {
                    --lifetime;
                    return;
                }
                if (action_data[0]) {
                    ++action_data[0];
                    if (action_data[0] % (8 - fighter->skill_levels[11]) == 2) {
                        OrbShot(*this);
                    }
                    if (action_data[0] >= 60) {
                        action_data[1] = 1;
                    }
                } else {
                    if ((fighter->action == 571 || fighter->action == 573) &&
                        fighter->sequence == 1) {
                        action_data[0] = 1;
                    }
                    if (sequence_time >= 420) {
                        action_data[1] = 1;
                    }
                }
            } else if (!Fade(*this, 7)) {
                return;
            }
            break;
        case 1:
            if (SpawnOnHit(0, 0, 3)) {
                --lifetime;
                return;
            }
            if (collision) {
                speed.x = 0;
                speed.y = 0;
                NextSequence();
                ClearTrail();
                return;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            if (position.x < -100 || position.x > kStageWidth + 100 ||
                position.y < -300 || position.y > 1000) {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x *= 0.98f;
            scale.y = scale.x;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            ExpandPulse(*this);
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 5:
            ExpandPulse(*this);
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (fighter->action < 570 || fighter->action > 573 || fighter->sequence) {
                --lifetime;
                return;
            }
            FollowAnchor(*this);
            break;
        case 6:
            if (linked_parent) {
                if (channels.alpha <= 235) {
                    channels.alpha += 20;
                } else {
                    channels.alpha = 255;
                }
                // Both phases of the parent use the same angular speed.
                if (linked_parent->action_data[0] > 0) {
                    rotation.z = rotation.z - 5;
                    rotation.y = rotation.y + direction;
                } else {
                    rotation.z = rotation.z - 5;
                    rotation.y = rotation.y + direction;
                }
                rotation.x = rotation.x + 1;
                FollowParent(*this);
            } else {
                rotation.z = rotation.z - 5;
                rotation.y = rotation.y + direction;
                rotation.x = rotation.x + 1;
                scale.x *= 0.98f;
                scale.y = scale.x;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            scale.x += 0.015f;
            scale.y = scale.x;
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
            if (fighter->action != 306 && fighter->action != 408) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            direction = fighter->direction;
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] = parameters[1] - 0.5f;
            if (parameters[1] < 0.5f) {
                parameters[1] = 0.5f;
            }
            position.x = position.x + direction * speed.x;
            position.y = position.y + speed.y * 0.25f;
            rotation.z = rotation.z + action_values[1];
            scale.x += 0.02f;
            scale.y = scale.x;
            if (sequence_time >= 0 && !FadeEarly(*this, 5)) {
                return;
            }
            position.x = position.x + direction * speed.x;
            position.y = position.y + speed.y * 0.25f;
            break;
        case 3:
            if (fighter->action != 307 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
            ForwardPosition(*this);
            break;
        case 4:
            CheckGraze(0);
            if (collision) {
                fighter->collision = collision;
            }
            if (fighter->action != 308 || !fighter->sequence ||
                (fighter->sequence < 5 && (fighter->sequence != 6 || fighter->frame > 4))) {
                --lifetime;
                return;
            }
            ForwardPosition(*this);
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
            if (sequence == 1) {
                if (!frame_time && frame == 3) {
                    MeleeSpark(*this);
                }
                if (!frame_time && frame == 4) {
                    MeleeSpark(*this);
                }
                if (!frame_time && frame == 5) {
                    MeleeSpark(*this);
                }
                if (!frame_time && frame == 6) {
                    MeleeSpark(*this);
                }
            }
            if (Entered(*this, 5)) {
                --lifetime;
            }
        }
        return;

    case 849:
        if (!sequence) {
            position.x = fighter->position.x + direction * 109;
            position.y = fighter->position.y + 84;
            if (fighter->action != 500 || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 1) {
            position.x = fighter->position.x + direction * 61;
            position.y = fighter->position.y + 232;
            if ((fighter->action != 520 && fighter->action != 521) || fighter->sequence != 1) {
                --lifetime;
                return;
            }
        }
        if (sequence == 2) {
            position.x = fighter->position.x + direction * 61;
            position.y = fighter->position.y + 232;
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
        case 1:
            if (!OutsideExplosion(*this)) {
                if (sequence_time % 5 == 0) {
                    float args[] = {0, 0, 2};
                    Spawn(850, position.x + RandomRange(150) - 75,
                          position.y + RandomRange(200) - 100, direction, 1, args, 3);
                }
                if (sequence_time % 2 == 0) {
                    float args[] = {0, 0, 5};
                    Spawn(850, position.x + RandomRange(400) - 200,
                          position.y + RandomRange(400) - 200, direction, 1, args, 3);
                }
                parameters[1] += 0.5f;
                ObjectSetup::StartMotion(*this);
                Move(*this);
                break;
            }
            --lifetime;
            return;
        case 2:
            scale.x = scale.y *= 0.8f;
            break;
        case 3:
            scale.y = scale.x *= 0.95f;
            if (sequence_time >= 12) {
                collision_limit = 0;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.blue -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            } else {
                ScaledBox(*this, 130, 130);
                CheckGraze(0);
            }
            break;
        case 4:
            GrowSpark(*this);
            break;
        case 5:
            DriftEmber(*this, rotation.z, action_values[0], 0.5f, 10);
            break;
        case 6:
            scale.y += 0.025f;
            scale.x += 0.025f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (OutsideExplosion(*this)) {
                --lifetime;
                return;
            }
            CoreParticles(*this);
            ScaledBox(*this, 48, 48);
            CheckGraze(0);
            if (collision && ++action_data[0] >= 5) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            if (collision_limit <= 0) {
                scale.y = scale.x *= 0.92f;
                parameters[1] *= 0.9f;
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
                channels.green -= 10;
                channels.blue -= 10;
            } else {
                scale.y = scale.x += growth;
                action_values[0] -= 0.01f;
                if (action_values[0] <= 0.005f) {
                    action_values[0] = 0.005f;
                }
                parameters[1] += 0.5f;
            }
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        case 8:
            scale.y = scale.x *= 0.98f;
            if (channels.alpha >= 4) {
                channels.alpha -= 4;
            } else {
                --lifetime;
                return;
            }
            channels.green -= 4;
            channels.blue -= 4;
            parameters[1] *= 0.99f;
            ObjectSetup::StartMotion(*this);
            Move(*this);
            break;
        }
        FinishExplosion(*this, 850);
        return;

    case 851: {
        switch (sequence) {
        case 0:
            if (fighter->action == 601 && fighter->sequence < 3 && !action_data[0]) {
                position.x = fighter->position.x + direction * 122;
                position.y = fighter->position.y + 138;
                if (fighter->sequence == 1) {
                    scale.y = scale.x += 0.01f;
                } else {
                    if (sequence_time % 20 == 0) {
                        float args[] = {0, 0, 1};
                        SpawnChild(851, position.x, position.y, direction, 1, args, 3);
                    }
                    scale.x = 1;
                    scale.y = 1;
                }
            } else {
                action_data[0] = 1;
            }
            if (action_data[0]) {
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.blue -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if (!linked_parent->action_data[0]) {
                FollowParent(*this);
                scale.y = scale.x += 0.1f;
            }
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
                channels.blue -= 5;
                channels.green -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 2:
            scale.x = scale.y *= 0.8f;
            break;
        case 3:
            if (sequence_time < 90 && collision_limit) {
                scale.x *= 1.02f;
                ScaledBox(*this, 130, 130);
                CheckGraze(0);
            } else {
                collision_limit = 0;
                scale.x *= 0.98f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.blue -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            scale.y = scale.x;
            speed.x += 1;
            position.x += direction * speed.x;
            if (position.x > kStageWidth + 600 || position.x < -600) {
                --lifetime;
                return;
            }
            break;
        case 4:
            GrowSpark(*this);
            break;
        case 5:
            DriftEmber(*this, rotation.z, growth, 1.5f, 15);
            break;
        case 6:
            scale.y += 0.2f;
            scale.x += 0.2f;
            if (channels.alpha >= 20) {
                channels.alpha -= 20;
                channels.blue -= 20;
                channels.green -= 20;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            if (fighter->action != 601) {
                --lifetime;
                return;
            }
            direction = fighter->direction;
            position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
            position.y = fighter->position.y - fighter->attack_frame->effect_y;
            if (sequence_time <= 30) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(250) + 100.0f;
                args[2] = 9;
                SpawnChild(851, position.x, position.y, direction, 1, args, 3);
            }
            scale.y = scale.x += parameters[1];
            parameters[1] -= 0.1f;
            if (parameters[1] <= 0.025f) {
                parameters[1] = 0.025f;
            }
            if (fighter->sequence == 2) {
                collision_limit = 1;
                parameters[1] = 0.5f;
                SetSequence(10);
                return;
            }
            break;
        case 8:
            if (fighter->action != 601) {
                --lifetime;
                return;
            }
            if (!action_data[0]) {
                if (linked_parent) {
                    FollowParent(*this);
                    scale.x = linked_parent->scale.x;
                    scale.y = linked_parent->scale.y;
                    if (linked_parent->sequence == 10) {
                        action_data[0] = 1;
                    }
                }
            } else {
                ignore_time_stop = 0;
                scale.y = scale.x += 0.2f;
                if (channels.alpha >= 15) {
                    channels.alpha -= 15;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 9:
            if (fighter->action != 601) {
                --lifetime;
                return;
            }
            if (linked_parent) {
                if (linked_parent->sequence != 7) {
                    --lifetime;
                    return;
                }
                position.x = linked_parent->position.x +
                             direction * (Cos(-parameters[0]) * parameters[1]);
                position.y = linked_parent->position.y - Sin(-parameters[0]) * parameters[1];
                parameters[1] *= 0.98f;
            }
            scale.y = scale.x *= 0.9f;
            if (channels.alpha >= 8) {
                channels.alpha -= 8;
            } else {
                --lifetime;
                return;
            }
            break;
        case 10:
            ignore_time_stop = 0;
            if (fighter->action != 601 || fighter->sequence >= 3) {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                ScaledBox(*this, 60, 48);
                CheckGraze(0);
                CheckCancel(0);
                if (collision && ++action_data[1] >= 4) {
                    action_data[1] = 0;
                    collision = kNoContact;
                    collision_limit = 1;
                }
                scale.x += parameters[1] * 3;
                scale.y += parameters[1] * 3;
                position.x = fighter->position.x +
                             direction * (scale.x * 60 + fighter->attack_frame->effect_x);
                position.y = fighter->position.y - fighter->attack_frame->effect_y;
                parameters[1] -= 0.05f;
                if (parameters[1] <= 0.05f) {
                    parameters[1] = 0.05f;
                }
            } else {
                collision_limit = 0;
                if (channels.alpha >= 8) {
                    channels.alpha -= 8;
                } else {
                    --lifetime;
                    return;
                }
                channels.green -= 8;
                channels.blue -= 8;
            }
            break;
        case 11:
            parameters[1] *= 0.9f;
            ObjectSetup::StartMotion(*this);
            scale.x *= 0.95f;
            scale.y *= 0.95f;
            if (channels.alpha >= 8) {
                channels.alpha -= 8;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        FinishExplosion(*this, 851);
        return;
    }

    case 852:
        if (!sequence) {
            CheckGraze(0);
            if (scale.y < 1.5f) {
                scale.y += 0.25f;
            } else if (sequence_time % 3 == 0) {
                collision_limit = 1;
                collision = kNoContact;
            }
            CenterRay(*this);
            if (fighter->action != 602 || fighter->sequence != 1) {
                NextSequence();
            }
            if (sequence_time > 90) {
                NextSequence();
            }
            scale.y += 0.001f;
        }
        if (sequence == 1) {
            scale.y *= 0.75f;
            scale.x += 0.2f;
            if (sequence_time == 40) {
                --lifetime;
                return;
            }
            SetVelocity(-30, 10);
            Move(*this);
        }
        if (sequence == 2) {
            CenterRay(*this);
            if (fighter->action != 602 || fighter->sequence != 1) {
                NextSequence();
            }
            if (sequence_time > 70) {
                NextSequence();
            }
        }
        if (sequence == 3) {
            scale.y -= 0.01f;
            scale.x -= 0.01f;
            if (!FadeEarly(*this, 10)) {
                return;
            }
        }
        if (sequence == 4) {
            CenterRay(*this);
            scale.y += 0.15f;
            scale.x += 0.15f;
            if (!FadeEarly(*this, 20)) {
                return;
            }
        }
        if (sequence == 5) {
            SetVelocity(-30, 60);
            Move(*this);
            rotation.z += 30;
            scale.y += 0.4f;
            scale.x += 0.4f;
            if (!FadeEarly(*this, 20)) {
                return;
            }
        }
        AdvanceLifetime(*this);
        return;

    case 853:
        switch (sequence) {
        case 0:
            ObjectSetup::StartMotion(*this);
            action_values[0] += 6;
            if (!action_data[0]) {
                if (fighter->action != 603 && fighter->action != 653) {
                    --lifetime;
                    return;
                }
                if (fighter->sequence == 3 && fighter->frame == 2) {
                    LaunchCluster(*this);
                }
            }
            if (action_data[0] == 1) {
                if (fighter->action != 603 && fighter->action != 653 &&
                    fighter->action >= 600 && fighter->action <= 689) {
                    --lifetime;
                    return;
                }
                parameters[1] -= 0.5f;
                if (parameters[1] <= 0 && !action_data[1]) {
                    action_data[1] = 1;
                    TurnTowardOpponent(180, 60, 100);
                }
            }
            if (collision && action_data[2] <= 0) {
                action_data[2] = 15;
            }
            --action_data[2];
            Move(*this);
            break;
        case 1:
            if (!action_data[0]) {
                if (!linked_parent) {
                    --lifetime;
                    return;
                }
                ignore_time_stop = linked_parent->ignore_time_stop;
                FollowParent(*this);
                {
                    const float angle = linked_parent->action_values[0];
                    rotation.x = sequence_time * 0.6f + angle * 2;
                    rotation.y = angle + sequence_time * 0.6f;
                    channels.green = static_cast<unsigned char>(
                        127 + Sin(angle * 3 + sequence_time * 2.0f) * 127);
                    channels.blue = static_cast<unsigned char>(
                        127 + Sin(angle * 3 + sequence_time * 2.0f) * 127);
                }
                if (linked_parent->action_data[0]) {
                    action_data[0] = 1;
                }
            } else {
                ignore_time_stop = 0;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (!action_data[0]) {
                CheckGraze(0);
                if (linked_parent) {
                    OrbitCluster(*this);
                } else {
                    action_data[0] = 1;
                }
            } else {
                ignore_time_stop = 0;
                collision_limit = 0;
                scale.y = scale.x *= 0.98f;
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

    case 854:
        switch (sequence) {
        case 0:
            if (!action_data[1]) {
                Spiral(*this, false);
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.blue -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            scale.y = scale.x += 0.03f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
                channels.blue -= 5;
                channels.green -= 5;
            } else {
                --lifetime;
                return;
            }
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            layer = linked_parent->layer;
            if (linked_parent->action_data[1]) {
                --lifetime;
                return;
            }
            break;
        case 2:
            rotation.z += 3;
            if (!SpiralCenter(*this, true, 0.98f, 5)) {
                return;
            }
            break;
        case 3:
            rotation.z -= 3;
            if (!SpiralCenter(*this, true, 0.98f, 10)) {
                return;
            }
            break;
        case 4:
            rotation.z = static_cast<float>(RandomRange(360));
            if (!SpiralCenter(*this, false, 0.95f, 10)) {
                return;
            }
            break;
        case 5:
            if (!action_data[1]) {
                Spiral(*this, true);
            } else {
                collision_limit = 0;
                scale.y = scale.x *= 0.8f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.blue -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 855:
        switch (sequence) {
        case 0:
            TurnSun(action_values[1], rotation.z);
            mask->position.x = position.x;
            if (action_data[0] == 0) {
                if (fighter->action != 605 && fighter->action != 655) {
                    action_data[0] = 2;
                    return;
                }
                ReleaseSun(*this);
            } else if (action_data[0] == 1) {
                ObjectSetup::StartMotion(*this);
                if (collision_limit <= 0 || position.y <= 0) {
                    action_data[0] = 2;
                }
            } else if (!Extinguish(*this)) {
                return;
            }
            if (action_data[0] < 2) {
                SunFlare(*this, 855);
            }
            Move(*this);
            break;
        case 1:
            if (!SunHalo(*this)) {
                return;
            }
            break;
        case 2:
            if (!SunSpark(*this, true)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.1f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 4:
            if (!SunGather(*this, false)) {
                return;
            }
            break;
        case 5:
            if (!SunShadow(*this, false)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 856:
        switch (sequence) {
        case 0:
            rotation.z += 3;
            if (action_data[0] == 0) {
                if (fighter->action != 606) {
                    action_data[0] = 2;
                    return;
                }
                if (!ChargeSun(*this)) {
                    return;
                }
            } else if (action_data[0] == 1) {
                if (collision_limit <= 0 || position.y <= 0) {
                    action_data[0] = 2;
                }
            } else if (!Extinguish(*this)) {
                return;
            }
            if (action_data[0] < 2) {
                SunFlare(*this, 856);
            }
            Move(*this);
            break;
        case 1:
            if (!SunHalo(*this)) {
                return;
            }
            break;
        case 2:
            if (!SunSpark(*this, false)) {
                return;
            }
            break;
        case 3:
            if (linked_parent) {
                FollowParent(*this);
            }
            scale.y = scale.x *= 0.96f;
            if (!Fade(*this, 10)) {
                return;
            }
            break;
        case 4:
            if (!SunGather(*this, true)) {
                return;
            }
            break;
        case 5:
            if (!SunShadow(*this, true)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 857:
        switch (sequence) {
        case 0:
            scale.y = scale.x += growth;
            action_values[0] *= 0.8f;
            break;
        case 1:
            if (sequence_time >= 10) {
                NextSequence();
                return;
            }
            break;
        case 3:
            PillarRise(*this);
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if (linked_parent->sequence > 1) {
                scale.x = 4;
                scale.y = 4;
                action_values[0] = static_cast<float>(RandomRange(256));
                NextSequence();
                return;
            }
            break;
        case 4:
            action_values[0] += 15;
            CheckGraze(0);
            CheckCancel(3);
            scale.x *= 0.9f;
            scale.y += 0.1f;
            if (sequence_time >= 5) {
                collision_limit = 0;
            } else {
                scale.x -= 0.005f;
            }
            if (sequence_time >= 15) {
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                    channels.blue -= 20;
                    channels.green -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 5:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if (linked_parent->sequence == 4 && linked_parent->sequence_time >= 10) {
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
        case 6:
            scale.y = scale.x += 0.4f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.blue -= 15;
                channels.green -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            scale.y = scale.x += 0.01f;
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            action_values[1] += 0.1f;
            speed.y += action_values[1];
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
                channels.blue -= 5;
                channels.green -= 5;
            } else {
                --lifetime;
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.25f;
            break;
        case 8:
            if (sequence_time % 10 == 0) {
                fighter->PlayCharacterSound(109);
                float args[] = {0, 0, 0};
                Spawn(857, position.x, GroundHeight(), direction, 1, args, 3);
            }
            position.x += direction * 17.5f;
            if (sequence_time >= 180 || position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 3 || sequence == 4) {
            SetUV(action_values[0], 0);
        }
        if (Entered(*this, 1)) {
            PillarFlare(*this);
        }
        if (Entered(*this, 3)) {
            --lifetime;
        }
        return;

    case 858:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            if (fighter->action != 608) {
                --lifetime;
                return;
            }
            if (fighter->sequence >= 2) {
                --lifetime;
                return;
            }
            break;
        case 1:
            scale.y = scale.x += 0.3f;
            if (!FadeSun(*this, 10)) {
                return;
            }
            break;
        case 2:
            scale.x += 0.1f;
            scale.y *= 0.98f;
            if (sequence_time >= 15 && !FadeSun(*this, 15)) {
                return;
            }
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.98f;
            Move(*this);
            break;
        case 3:
            if (!action_data[0]) {
                HoldOrb(*this);
                scale.x += 0.2f;
                if (scale.x > 1) {
                    scale.x = 1;
                    action_data[0] = 1;
                    collision_limit = 5;
                }
                scale.y = scale.x;
            }
            if (action_data[0] == 1) {
                PulseOrb(*this);
            }
            if (action_data[0] == 2) {
                collision_limit = 0;
                scale.x += 0.005f;
                scale.y *= 0.95f;
                if (!FadeSun(*this, 10)) {
                    return;
                }
            }
            break;
        }
        FinishAt(*this, 2);
        return;

    case 859:
        switch (sequence) {
        case 0:
        case 1:
        case 2:
            if ((fighter->action != 609 && fighter->action != 659) ||
                (fighter->sequence != 2 && fighter->sequence != 3)) {
                --lifetime;
                return;
            }
            position.x = fighter->position.x;
            position.y = fighter->position.y;
            break;
        case 3:
            scale.y = scale.x += 0.02f;
            if (!Fade(*this, 6)) {
                return;
            }
            parameters[1] *= 0.98f;
            ObjectSetup::StartMotion(*this);
            speed.y *= 0.15f;
            break;
        }
        Move(*this);
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        return;

    case 860: {
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || !IsRushSpell(*this, 1)) {
                --lifetime;
                return;
            }
            RushRing(*this, growth, true);
            break;
        case 1:
            action_values[0] = Cos(sequence_time * 4.0f) * 300;
            scale.y = scale.x = Sin(sequence_time * 4.0f) * 4;
            position.x = fighter->position.x + direction * (action_values[0] - 150);
            position.y = fighter->position.y + 115;
            direction = fighter->direction;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            if (fighter->action != 610 && fighter->action != 660) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 1) {
                --lifetime;
                return;
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.blue -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!IsRushSpell(*this, 1)) {
                --lifetime;
                return;
            }
            RushTrail(*this);
            RushGlow(*this);
            break;
        case 4:
            if (!IsRushSpell(*this, 1)) {
                --lifetime;
                return;
            }
            RushGlow(*this);
            break;
        case 5: {
            if (IsRushSpell(*this, 0)) {
                rotation.z = static_cast<float>(RandomRange(360));
                const float x = fighter->position.x;
                float y = fighter->position.y + 120;
                if (fighter->action == 660) {
                    y = fighter->position.y + 125;
                }
                position.y = y;
                position.x = x;
                scale.y = scale.x += 0.01f;
            } else {
                --lifetime;
                return;
            }
            break;
        }
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        return;
    }

    case 861:
        switch (sequence) {
        case 0:
            CoronaPosition(*this);
            ++action_data[2];
            CoronaRay(*this);
            if (!action_data[0]) {
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.2f + 1;
                if (!CoronaActive(*this)) {
                    if (fighter->action >= 300 &&
                        (fighter->action != 611 || fighter->sequence <= 0)) {
                        action_data[0] = 1;
                        collision_limit = 0;
                    }
                    if (CoronaExpired(*this)) {
                        action_data[0] = 1;
                        collision_limit = 0;
                    }
                } else {
                    NextSequence();
                    scale.x = 1;
                    scale.y = 1;
                    collision = kNoContact;
                    return;
                }
            } else {
                scale.y = scale.x *= 0.98f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.blue -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            CoronaBurst(*this);
            if (!CoronaActive(*this)) {
                SetSequence(0);
                scale.x = 1;
                scale.y = 1;
                return;
            }
            if (CoronaExpired(*this)) {
                action_data[0] = 1;
                collision_limit = 0;
                SetSequence(0);
                scale.x = 1;
                scale.y = 1;
                return;
            }
            break;
        case 3:
            if (!CoronaLayer(*this)) {
                return;
            }
            break;
        case 4:
            if (!CoronaDebris(*this)) {
                return;
            }
            break;
        case 5:
            CoronaSpark(*this);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (!CoronaFlicker(*this)) {
                return;
            }
            break;
        case 7:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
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
        AdvanceLifetime(*this);
        return;

    case 862:
        switch (sequence) {
        case 0:
            TurnSun(action_values[1], rotation.z);
            mask->position.x = position.x;
            ObjectSetup::StartMotion(*this);
            if (action_data[0] == 0) {
                parameters[1] *= 0.95f;
                if (parameters[1] <= 1) {
                    parameters[1] = 0;
                    action_data[0] = 1;
                    sequence_time = 0;
                }
                PullToSun(*this);
            } else if (action_data[0] == 1) {
                if (sequence_time <= 450) {
                    SunVolley(*this);
                } else {
                    action_data[0] = 2;
                    collision_limit = 0;
                }
            } else if (!Extinguish(*this)) {
                return;
            }
            if (action_data[0] < 2) {
                SunFlare(*this, 862);
            }
            Move(*this);
            break;
        case 1:
            if (!SunHalo(*this, true)) {
                return;
            }
            break;
        case 2:
            if (!SunSpark(*this, true, true)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += 0.2f;
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
                channels.blue -= 5;
                channels.green -= 5;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            if (!SunGather(*this, false, false)) {
                return;
            }
            break;
        case 5:
            if (!action_data[0]) {
                if (sequence_time <= 20) {
                    scale.x += growth;
                    action_values[0] *= 0.9f;
                    if (action_values[0] <= 0.01f) {
                        action_values[0] = 0.01f;
                    }
                    scale.y = scale.x;
                    Brighten(*this);
                }
                if (sequence_time == 20) {
                    SunEruption(*this);
                }
                if (sequence_time >= 20 && sequence_time <= 60) {
                    float args[] = {static_cast<float>(RandomRange(360)), 25, 7};
                    Spawn(862, position.x, position.y, direction,
                                 1 - 2 * (Sin(args[0]) > 0), args, 3);
                }
                if (sequence_time >= 80) {
                    scale.y = scale.x *= 1.01f;
                    if (channels.alpha >= 5) {
                        channels.alpha -= 5;
                        channels.green -= 5;
                        channels.blue -= 5;
                    } else {
                        --lifetime;
                        return;
                    }
                }
            } else if (!FadeFlare(*this, 15)) {
                return;
            }
            break;
        case 6:
            if (!SunWave(*this)) {
                return;
            }
            break;
        case 7:
            if (!SunFragment(*this)) {
                return;
            }
            break;
        case 8:
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            parameters[1] *= 1.02f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time > 180 || collision || position.y < GroundHeight()) {
                NextSequence();
                rotation.z = static_cast<float>(RandomRange(360));
                speed.x = 0;
                speed.y = 0;
                scale.x = 1;
                scale.y = 1;
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 9:
            scale.y = scale.x *= 0.98f;
            break;
        }
        FinishAt(*this, 10);
        return;

    case 863:
        // Hold the plasma in front of the fighter until its release or timeout.
        switch (sequence) {
        case 0:
        case 1:
            if (action_data[0] <= 1) {
                if (!HoldPlasma(*this)) {
                    return;
                }
            } else if (!Extinguish(*this)) {
                return;
            }
            break;
        case 2:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
            if (!FadeSun(*this, 6)) {
                return;
            }
            break;
        case 3:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.9f;
            if (!FadeSun(*this, 15)) {
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 864:
        switch (sequence) {
        case 0:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 115;
            scale.y = scale.x = (RandomRange(10) * 0.01f + 0.95f) * action_values[1];
            if (action_data[0] == 0) {
                action_values[1] += 0.075f;
                if (action_values[1] >= 1) {
                    action_values[1] = 1;
                    action_data[0] = 1;
                    collision_limit = 99;
                }
            } else if (action_data[0] == 1) {
                action_values[1] += 0.02f;
                SunBox(*this, 200);
                if (fighter->action != 614) {
                    action_data[0] = 2;
                    collision_limit = 0;
                } else if (fighter->action != 614 || fighter->sequence >= 5) {
                    action_data[0] = 2;
                    collision_limit = 0;
                }
            } else {
                action_values[1] *= 0.99f;
                collision_limit = 0;
                if (channels.alpha >= 6) {
                    channels.alpha -= 6;
                    channels.green -= 6;
                    channels.red -= 6;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (action_data[0] < 2) {
                SunFlare(*this, 864);
            }
            Move(*this);
            break;
        case 1:
            if (!linked_parent) {
                --lifetime;
                return;
            }
            if (linked_parent->action_data[0] == 2) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
                    channels.green -= 12;
                    channels.red -= 12;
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
            position.x = linked_parent->position.x + direction *
                                (Cos(-parameters[0]) * parameters[1]);
            position.y = linked_parent->position.y +
                                Sin(-parameters[0]) * parameters[1];
            parameters[1] *= 0.96f;
            scale.y = scale.x *= 0.98f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.green -= 10;
                channels.red -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (sequence_time % 8 == 0) {
                rotation.z = static_cast<float>(RandomRange(360));
            }
            if (fighter->action == 614 && fighter->sequence == 4) {
                action_data[0] = 1;
            }
            if (fighter->action != 614) {
                action_data[0] = 1;
            }
            if (!action_data[0]) {
                scale.y = scale.x += 0.05f;
            } else {
                scale.y = scale.x += 0.1f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                    channels.green -= 20;
                    channels.red -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            if (fighter->hp <= 0 || opponent->hp <= 0) {
                fighter->glow_intensity = 0;
                --lifetime;
                return;
            }
            if (fighter->action == 614 && fighter->sequence >= 2) {
                --lifetime;
                return;
            }
            if (sequence_time % 6 == 0) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = (RandomRange(75) + 50.0f) * scale.x;
                args[2] = 2;
                SpawnChild(864, position.x, position.y, direction, 1, args, 3);
            }
            if (!action_data[1]) {
                position.x = fighter->position.x;
                position.y = fighter->position.y + 100;
                if (fighter->action < 50 || fighter->action > 199) {
                    ++action_data[0];
                    if (action_data[0] % 2 == 0) {
                        ++fighter->glow_intensity;
                    }
                    if (fighter->glow_intensity >= 255) {
                        fighter->glow_intensity = 255;
                    }
                    if (CanDetonate(*this) && action_data[0] >= 600 &&
                        fighter->clamp_horizontal == true) {
                        fighter->SetAction(614, 1);
                        fighter->rotation.z = 0;
                        action_data[1] = 1;
                        ignore_time_stop = 1;
                        return;
                    }
                }
            }
            if (sequence_time % 8 == 0) {
                rotation.z = static_cast<float>(RandomRange(360));
            }
            scale.y = scale.x = action_data[0] * 0.01f + 1;
            break;
        case 5:
            if (!SupernovaShadow(*this)) {
                return;
            }
            break;
        case 6:
            scale.x += growth;
            action_values[0] *= 0.98f;
            if (action_values[0] < 0.01f) {
                action_values[0] = 0.01f;
            }
            scale.y = scale.x;
            if (channels.alpha >= 4) {
                channels.alpha -= 4;
                channels.blue -= 4;
                channels.green -= 4;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            scale.y = scale.x += 0.01f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
                channels.blue -= 6;
                channels.green -= 6;
            } else {
                --lifetime;
                return;
            }
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.98f;
            action_values[1] += 0.5f;
            speed.y += action_values[1];
            position.x += direction * speed.x;
            position.y += speed.y * 0.2f;
            break;
        case 8:
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            parameters[1] *= 1.02f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time > 180 || collision || position.y < GroundHeight()) {
                NextSequence();
                rotation.z = static_cast<float>(RandomRange(360));
                speed.x = 0;
                speed.y = 0;
                scale.x = 1;
                scale.y = 1;
                return;
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 9:
            scale.y = scale.x *= 0.98f;
            break;
        case 10:
            position.x = fighter->position.x;
            position.y = fighter->position.y + 115;
            scale.y = scale.x = (RandomRange(10) * 0.01f + 0.95f) * action_values[1];
            if (action_data[0] == 0) {
                action_values[1] += 0.075f;
                if (action_values[1] >= 1) {
                    action_values[1] = 1;
                    action_data[0] = 1;
                }
            } else if (action_data[0] == 1) {
                action_values[1] += 0.02f;
                if (fighter->action != 614 || fighter->sequence >= 5) {
                    action_data[0] = 2;
                    collision_limit = 0;
                }
            } else {
                action_values[1] *= 0.99f;
                collision_limit = 0;
                if (channels.alpha >= 6) {
                    channels.alpha -= 6;
                    channels.green -= 6;
                    channels.red -= 6;
                } else {
                    --lifetime;
                    return;
                }
            }
            Move(*this);
            break;
        }
        FinishAt(*this, 10);
        return;

    case 866:
        switch (sequence) {
        case 0:
            CoronaPosition(*this, 125);
            ++action_data[2];
            CoronaRay(*this, 866);
            if (!action_data[0]) {
                scale.y = scale.x = Sin(sequence_time * 3.0f) * 0.2f + 1;
                if (fighter->action <= 49 || fighter->action >= 200) {
                    ++action_data[4];
                }
                if (action_data[4] >= 45) {
                    NextSequence();
                    scale.x = 1;
                    scale.y = 1;
                    action_data[4] = 0;
                    return;
                }
                if (fighter->barrier_time <= 0) {
                    action_data[0] = 1;
                    scale.x = 1;
                    scale.y = 1;
                    return;
                }
            } else {
                scale.y = scale.x *= 0.98f;
                if (channels.alpha >= 5) {
                    channels.alpha -= 5;
                    channels.blue -= 5;
                    channels.green -= 5;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            CoronaParticles(*this, 866);
            if (fighter->action >= 50 && fighter->action <= 199) {
                action_data[4] = 0;
                SetSequence(0);
                scale.x = 1;
                scale.y = 1;
                return;
            }
            CheckGraze(0);
            CheckCancel(0);
            CoronaPosition(*this, 125);
            ++action_data[4];
            if (action_data[4] == 15) {
                CoronaVolley(*this);
            }
            if (action_data[4] == 60) {
                action_data[4] = 0;
            }
            if (fighter->barrier_time <= 0) {
                action_data[0] = 1;
                collision_limit = 0;
                SetSequence(0);
                scale.x = 1;
                scale.y = 1;
                return;
            }
            break;
        case 3:
            if (!CoronaLayer(*this, true)) {
                return;
            }
            break;
        case 4:
            if (!CoronaDebris(*this)) {
                return;
            }
            break;
        case 5:
            CoronaSpark(*this);
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 6:
            if (!CoronaFlicker(*this)) {
                return;
            }
            break;
        case 7:
            scale.y = scale.x += parameters[1];
            parameters[1] *= 0.95f;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            break;
        case 8:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.99f;
            scale.y = scale.x += 0.05f;
            Move(*this);
            break;
        case 9:
            scale.y = scale.x += growth;
            action_values[0] *= 0.95f;
            if (sequence_time >= 6 && !FadeFlare(*this, 10)) {
                return;
            }
            break;
        case 10:
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            action_values[1] += 0.2f;
            speed.y += action_values[1];
            scale.y = scale.x += 0.01f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
                channels.green -= 6;
                channels.blue -= 6;
            } else {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        }
        FinishAt(*this, 9);
        return;

    case 900:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                CurvingShot(*this, true);
            } else {
                speed.x = 0;
                speed.y = 0;
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 1:
            scale.y = scale.x *= 0.98f;
            if (sequence_time >= 4) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 2:
            if (action_data[0] == 0) {
                if (fighter->action == 710) {
                    if (fighter->sequence == 0 || fighter->sequence == 1) {
                        FollowStoryShot(*this);
                    } else if (fighter->sequence >= 2) {
                        FollowStoryShot(*this);
                        action_data[0] = 1;
                    } else {
                        action_data[0] = 2;
                    }
                } else {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 1) {
                scale.x += 0.1f;
                if (scale.x > 1) {
                    scale.x = 1;
                }
                scale.y = scale.x;
                if (FiringStoryShot(*this)) {
                    FollowStoryShot(*this);
                } else {
                    action_data[0] = 2;
                }
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.95f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 3:
            if (!action_data[0]) {
                scale.y = scale.x += parameters[1];
                parameters[1] *= 0.9f;
                if (!FiringStoryShot(*this)) {
                    action_data[0] = 1;
                } else {
                    FollowStoryShot(*this);
                }
            } else {
                scale.y = scale.x += 0.05f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 4:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 1.03f;
            if (sequence_time > 180 || collision) {
                fighter->PlayCharacterSound(1);
                SetSequence(1);
                speed.x = 0;
                speed.y = 0;
                scale.x = 1;
                scale.y = 1;
                return;
            }
            break;
        case 5:
            if (!action_data[0]) {
                CurvingShot(*this, false);
            } else {
                speed.x = 0;
                speed.y = 0;
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 6:
            if (!action_data[0]) {
                direction = fighter->direction;
                speed.x = (fighter->position.x + direction *
                                  fighter->attack_frame->effect_x - position.x) *
                                  direction * 0.75f;
                speed.y = (fighter->position.y - fighter->attack_frame->effect_y -
                                  position.y) * 0.75f;
                if (fighter->action != 400 && fighter->action != 402 &&
                    fighter->action != 404 && fighter->action != 406) {
                    action_data[0] = 1;
                    ClearTrail();
                    return;
                }
                if (!action_data[1]) {
                    FireSpread(*this, 20, 5);
                } else {
                    FireSpread(*this, 40, 9);
                }
            } else {
                speed.x = 0;
                speed.y = 0;
                scale.y = scale.x *= 0.9f;
                if (channels.alpha >= 20) {
                    channels.alpha -= 20;
                } else {
                    --lifetime;
                    return;
                }
            }
            break;
        case 7:
            parameters[1] *= 0.92f;
            scale.y = scale.x *= 0.92f;
            if (parameters[1] <= 0.5f) {
                parameters[1] = 0.5f;
            }
            ObjectSetup::StartMotion(*this);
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
        return;

    case 910: {
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || !StoryRushing(*this)) {
                --lifetime;
                return;
            }
            CheckGraze(0);
            CheckCancel(0);
            if (collision && ++action_data[0] >= 10) {
                action_data[0] = 0;
                collision = kNoContact;
                collision_limit = 1;
            }
            RushRing(*this, growth, true);
            break;
        case 1:
            action_values[0] = Cos(sequence_time * 4.0f) * 300;
            scale.y = scale.x = Sin(sequence_time * 4.0f) * 4;
            position.x = fighter->position.x + direction * (action_values[0] - 150);
            position.y = fighter->position.y + 115;
            direction = fighter->direction;
            if (channels.alpha >= 10) {
                channels.alpha -= 10;
                channels.blue -= 10;
                channels.green -= 10;
            } else {
                --lifetime;
                return;
            }
            if (fighter->action != 720) {
                --lifetime;
                return;
            }
            if (fighter->sequence != 3) {
                --lifetime;
                return;
            }
            break;
        case 2:
            ObjectSetup::StartMotion(*this);
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.99f;
            if (sequence_time >= 20) {
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                    channels.blue -= 10;
                    channels.green -= 10;
                } else {
                    --lifetime;
                    return;
                }
            }
            if (position.x > kStageWidth + 100 || position.x < -100) {
                --lifetime;
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!StoryRushing(*this)) {
                --lifetime;
                return;
            }
            RushTrail(*this, 910);
            RushGlow(*this);
            break;
        case 4:
            if (!StoryRushing(*this)) {
                --lifetime;
                return;
            }
            RushGlow(*this);
            break;
        case 5: {
            if (fighter->action != 720 || fighter->sequence >= 3) {
                --lifetime;
                return;
            }
            rotation.z = static_cast<float>(RandomRange(360));
            const float x = fighter->position.x;
            position.y = fighter->position.y + 120;
            position.x = x;
            scale.y = scale.x += 0.01f;
            break;
        }
        case 6:
        case 7:
            if (!StoryStreak(*this)) {
                return;
            }
            break;
        }
        if (!fighter->hit_stop) {
            AdvanceLifetime(*this);
        }
        if (sequence == 6 || sequence == 7) {
            SetRect(action_values[0], 0, kStageWidth, 64);
        }
        return;
    }

    case 911:
        if (collision == kClashCanceled) {
            --lifetime;
            return;
        }
        if (Outside(*this)) {
            --lifetime;
            return;
        }
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                --lifetime;
                return;
            }
            scale.y = scale.x = Sin(sequence_time * 6) * 0.3f + 1;
            parameters[1] *= 0.98f;
            ObjectSetup::StartMotion(*this);
            if (sequence_time > static_cast<int>(parameters[3]) || collision) {
                NextSequence();
                speed.x = 0;
                speed.y = 0;
                scale.x = 1;
                scale.y = 1;
                return;
            }
            break;
        case 1:
            scale.y = scale.x *= 0.98f;
            if (sequence_time >= 4) {
                if (channels.alpha >= 12) {
                    channels.alpha -= 12;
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
            rotation.x += 3;
            rotation.y -= 7;
            FollowParent(*this);
            ExpandFlare(*this, 0.94f);
            if (linked_parent->sequence == 1) {
                --lifetime;
                return;
            }
            break;
        case 3:
            if (linked_parent) {
                rotation.x -= 3;
                rotation.y += 7;
                FollowParent(*this);
                ExpandFlare(*this, 0.96f);
                if (linked_parent->sequence == 1) {
                    --lifetime;
                    return;
                }
            } else {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 920:
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                ExpandOrbit(*this, false);
                if (fighter->sequence == 3) {
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1 && !FallingOrbit(*this, false)) {
                return;
            }
            if (action_data[0] == 2 && !FadeOrbit(*this)) {
                return;
            }
            break;
        case 1:
        case 2:
        case 3:
            CheckGraze(0);
            CheckCancel(0);
            if (sequence == 2 && sequence_time >= static_cast<int>(parameters[0])) {
                NextSequence();
                return;
            }
            break;
        case 4:
            if (!StoryFlash(*this)) {
                return;
            }
            break;
        case 7:
            if (!StoryFlash(*this)) {
                return;
            }
            break;
        case 5:
            if (!StoryEmber(*this, true)) {
                return;
            }
            break;
        case 6:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                ExpandOrbit(*this, true);
                if (fighter->sequence == 3) {
                    action_data[0] = 1;
                    float args[] = {0, 0.5f, 7};
                    Spawn(920, position.x, position.y, direction, 1, args, 3);
                    SetSequence(0);
                    return;
                }
            }
            if (action_data[0] == 1 && !FallingOrbit(*this, true)) {
                return;
            }
            if (action_data[0] == 2 && !FadeOrbit(*this)) {
                return;
            }
            break;
        case 8:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                ObjectSetup::StartMotion(*this);
                CheckGraze(0);
                CheckCancel(0);
                if (collision && ++action_data[1] >= 20) {
                    action_data[1] = 0;
                    collision = kNoContact;
                    collision_limit = 1;
                }
            }
            if (action_data[0] == 2 && !FadeOrbit(*this)) {
                return;
            }
            if (position.x > kStageWidth + 300 || position.x < -300 ||
                position.y < -600 || position.y > 1280) {
                --lifetime;
                return;
            }
            break;
        }
        Move(*this);
        FinishAt(*this, 4);
        return;

    case 930:
        switch (sequence) {
        case 0:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                SpiralPosition(*this, 10);
                scale.x += 0.05f;
                if (scale.x > 1) {
                    scale.x = 1;
                    scale.y = 1;
                    collision_limit = 1;
                    NextSequence();
                    return;
                }
                scale.y = scale.x;
            }
            if (action_data[0] == 2) {
                scale.y = scale.x *= 0.98f;
                speed.x = 0;
                speed.y = 0;
                collision_limit = 0;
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
        case 1:
            if (fighter->IsHit()) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                SpiralPosition(*this, 1);
                CheckGraze(5);
                if (hp < 0 || parameters[1] >= 960 || collision_limit <= 0) {
                    action_data[0] = 2;
                    return;
                }
            }
            if (action_data[0] == 2) {
                if (!action_data[1]) {
                    action_data[1] = 1;
                    float args[] = {0, 0.2f, 3};
                    Spawn(930, position.x, position.y, direction, 1, args, 3);
                    for (int i = 0; i < 12; ++i) {
                        args[0] = static_cast<float>(RandomRange(360));
                        args[1] = static_cast<float>(RandomRange(15));
                        args[1] += 7.5f;
                        args[2] = 4;
                        Spawn(930, position.x, position.y, direction, 1, args, 3);
                    }
                }
                scale.y = scale.x *= 0.98f;
                speed.x = 0;
                speed.y = 0;
                collision_limit = 0;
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
        case 2:
            if (fighter->IsHit() || !linked_parent) {
                action_data[0] = 2;
            }
            if (linked_parent && linked_parent->action_data[0] == 2) {
                action_data[0] = 2;
            }
            if (!action_data[0]) {
                SpiralPosition(*this, 10);
                scale.x += 0.05f;
                if (scale.x > 1) {
                    scale.x = 1;
                    action_data[0] = 1;
                    collision_limit = 1;
                }
                scale.y = scale.x;
            }
            if (action_data[0] == 1) {
                CheckGraze(10);
                if (collision_limit <= 0) {
                    action_data[0] = 2;
                }
                SpiralPosition(*this, 1);
                if (!RandomRange(10)) {
                    float args[] = {0, 0, 6};
                    Spawn(930, position.x + 100 - RandomRange(200),
                                 position.y + 100 - RandomRange(200), direction, 1, args, 3);
                }
            }
            if (action_data[0] == 2) {
                if (!action_data[1]) {
                    action_data[1] = 1;
                    float args[] = {0, 0.2f, 3};
                    Spawn(930, position.x, position.y, direction, 1, args, 3);
                    for (int i = 0; i < 12; ++i) {
                        args[0] = static_cast<float>(RandomRange(360));
                        args[1] = static_cast<float>(RandomRange(15));
                        args[1] += 7.5f;
                        args[2] = 4;
                        Spawn(930, position.x, position.y, direction, 1, args, 3);
                    }
                }
                scale.y = scale.x *= 0.98f;
                speed.x = 0;
                speed.y = 0;
                collision_limit = 0;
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
            scale.y = scale.x += parameters[1];
            parameters[1] -= 0.05f;
            if (parameters[1] <= 0.025f) {
                parameters[1] = 0.025f;
            }
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 4:
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            parameters[1] *= 0.9f;
            if (parameters[1] <= 0.5f) {
                parameters[1] = 0.5f;
            }
            ObjectSetup::StartMotion(*this);
            scale.y = scale.x *= 0.98f;
            if (channels.alpha >= 6) {
                channels.alpha -= 6;
                channels.green -= 6;
                channels.blue -= 6;
            } else {
                --lifetime;
                return;
            }
            action_values[0] += 0.25f;
            speed.y += action_values[0];
            break;
        case 5:
            rotation.z += 2;
            if (!linked_parent) {
                --lifetime;
                return;
            }
            FollowParent(*this);
            if (linked_parent->action_data[0] == 2) {
                --lifetime;
                return;
            }
            break;
        case 6:
            scale.y = scale.x *= 0.95f;
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
                channels.green -= 15;
                channels.blue -= 15;
            } else {
                --lifetime;
                return;
            }
            break;
        case 7:
            ShotBox(*this);
            if (!collision_limit || fighter->IsHit()) {
                if (!action_data[0]) {
                    fighter->PlayCharacterSound(1);
                    action_data[0] = 1;
                }
                scale.x *= 0.9f;
                scale.y *= 0.9f;
                parameters[1] *= 0.98f;
                ObjectSetup::StartMotion(*this);
                if (channels.alpha >= 10) {
                    channels.alpha -= 10;
                } else {
                    --lifetime;
                    return;
                }
            } else if (RandomRange(100) <= 25) {
                float args[3];
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = static_cast<float>(RandomRange(7));
                args[1] += 3;
                args[2] = 7;
                Spawn(800, position.x, position.y, direction, 1, args, 3);
            }
            if (!(position.x > kStageWidth + 200 || position.x < -200 ||
                  position.y > 1280 || position.y < -300)) {
                break;
            }
            --lifetime;
            return;
        }
        Move(*this);
        FinishAt(*this, 4);
        return;

    case 970: {
        float& angle = rotation.z;
        const float& rate = action_values[0];
        switch (sequence) {
        case 0:
        case 1:
            parameters[1] *= 0.95f;
            scale.y = scale.x *= 0.98f;
            angle = angle + rate;
            if (!StoryDust(*this)) {
                return;
            }
            break;
        case 2:
        case 3:
            position.x = 0;
            action_values[0] += parameters[1];
            action_values[1] += 6;
            channels.alpha = static_cast<unsigned char>(128 - Cos(action_values[1]) * 127);
            if (sequence_time >= parameters[3] && channels.alpha <= 5) {
                --lifetime;
                return;
            }
            break;
        case 4:
        case 5:
            position.x += parameters[1];
            position.y = parameters[0];
            if (sequence_time >= parameters[3]) {
                if (!Fade(*this, 15)) {
                    return;
                }
            } else if (channels.alpha <= 230) {
                channels.alpha += 25;
            } else {
                channels.alpha = 255;
            }
            break;
        case 6:
            if (sequence_time % 60 == 0) {
                fighter->PlayCharacterSound(13);
            }
            if (sequence_time >= parameters[3]) {
                --lifetime;
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        if (sequence == 2 || sequence == 3) {
            SetRect(action_values[0], 0, 1024, 64);
        }
        return;
    }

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
        case 0:
            speed.x = direction * (fighter->position.x + fighter->direction *
                       fighter->attack_frame->anchor_x - position.x) * 0.1f;
            speed.y = (fighter->position.y - fighter->attack_frame->anchor_y - position.y) * 0.1f;
            Move(*this);
            break;
        case 1:
            Satellite(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 998:
        if (!action_data[0]) {
            if (fighter->action > 153 && fighter->action < 158) {
                position.x = fighter->position.x + direction * 57;
                position.y = fighter->position.y + 60;
            }
            if (fighter->action > 149 && fighter->action < 154) {
                position.x = fighter->position.x + direction * 57;
                position.y = fighter->position.y + 132;
            }
            if (fighter->action == 158) {
                position.x = fighter->position.x + direction * 57;
                position.y = fighter->position.y + 132;
            }
            if (fighter->action < 150 || fighter->action > 158) {
                action_data[0] = 1;
                fighter->guard_effect_active = 0;
            }
        } else if (!Fade(*this, 20)) {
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
