#include "fighters/chirno.h"

// Keep the call to fabs(float) in the trap proximity test.
#pragma inline_depth(0)
#include "fighters/chirno_object_shots.h"
#include "fighters/chirno_object_skills.h"
#include "fighters/chirno_object_spells.h"
#include "fighters/chirno_object_story.h"

void ChirnoObject::Update() {
    using namespace chirno_objects;
    Chirno* player = fighter;

    // The ice effects reuse a floating-point loop counter and a temporary
    // for rounded scale changes and spawn offsets.
    float flake;
    float scale_step;
    float* const& values = parameters;
    float& width = scale.x;
    switch (action) {
    case 800:
        if (collision == kClashCanceled || OutsideStage(*this)) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
        case 7:
            if (SpawnOnHit(0, 0, 3)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            parameters[1] += 0.25f;
            if (frame_time > 180 || collision != kNoContact || position.y <= GroundHeight()) {
                Shatter(*this, 800);
                return;
            }
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!Fade(*this, 25)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!Shrink(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 5:
            if (!Bounce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!Shrink(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 801:
        if (collision == kClashCanceled || OutsideStage(*this)) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 2, 2)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            parameters[1] += 0.75f;
            if (parameters[1] >= 22.5f) {
                parameters[1] = 22.5f;
            }
            CheckGraze(0);
            if (collision == kClashLost) {
                collision_limit = 0;
            }
            if (collision != kNoContact && collision != kClashLost) {
                parameters[1] = 3;
            }
            if (collision != kNoContact && collision_limit > 0 && ++action_data[0] >= 2) {
                action_data[0] = 0;
                collision = kNoContact;
            }
            HeavyTrail(*this);
            if (frame_time > 180 || collision_limit <= 0 || position.y <= GroundHeight()) {
                Shatter(*this, 801);
                return;
            }
            break;
        case 1:
            scale_step = width + 0.1f;
            scale.y = width = scale_step;
            rotation.z += 8;
            if (!Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!Shrink(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 5:
            if (!Bounce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!Shrink(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 802:
        if (collision == kClashCanceled || OutsideStage(*this)) {
            Retire(*this);
            return;
        }
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 0, 3)) {
                Retire(*this);
                return;
            }
            StartMotion(*this);
            parameters[1] += 0.25f;
            if (frame_time > 180 || collision != kNoContact) {
                Shatter(*this, 802);
                return;
            }
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!Fade(*this, 25)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!Shrink(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 5:
            if (!Bounce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!Shrink(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if (SpawnOnHit(0, 2, 3)) {
                Retire(*this);
                return;
            }
            if (position.y <= GroundHeight()) {
                GroundSpray(*this, flake);
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 805:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || SpawnOnHit(0, 1, 4)) {
                Retire(*this);
                return;
            }
            parameters[1] *= 0.92f;
            StartMotion(*this);
            if (sequence_time % 3 == 0) {
                CrystalTrail(*this, 805);
            }
            if (sequence_time % 4 == 0) {
                Flake(*this, 805, 50, 5, 4);
            }
            if (CheckGraze(10)) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                if (collision == kClashLost) {
                    collision_limit = 0;
                } else if (++action_data[0] >= 10) {
                    collision = kNoContact;
                    action_data[0] = 0;
                }
            }
            if (OutsideStage(*this) || sequence_time > 45 ||
                collision_limit <= 0 || parameters[1] <= 3) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 1:
        case 2:
            if (sequence_time >= 40) {
                speed.y -= 0.3f;
                rotation.z += action_values[0];
                if (!Fade(*this, 16)) {
                    Retire(*this);
                    return;
                }
            } else {
                GrowCrystal(*this);
            }
            Move(*this);
            break;
        case 3:
            scale.y = width *= 0.65f;
            if (!Fade(*this, 40)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 806:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || SpawnOnHit(0, 2, 5)) {
                Retire(*this);
                return;
            }
            TurnTowardOpponent(0, 1, 100);
            StartMotion(*this);
            if (sequence_time % 3 == 0) {
                CrystalTrail(*this, 806);
            }
            if (sequence_time % 3 == 0) {
                Flake(*this, 806, 100, 10, 4);
            }
            if (sequence_time % 2 == 0) {
                float args[3] = {0, 0, 5};
                Spawn(806, position.x, position.y, direction, 1, args, 3);
            }
            if (OutsideStage(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 1:
        case 2:
            if (sequence_time >= 40 || SpawnOnHit(0, 0, 0)) {
                fighter->PlayCharacterSound(1);
                Retire(*this);
                float args[3];
                Burst(*this, args, 806, 2, 3, 3, 6);
                Burst(*this, args, 806, 2, 4, 4, 7);
            } else {
                GrowCrystal(*this);
            }
            Move(*this);
            break;
        case 3:
            scale_step = width + 0.1f;
            scale.y = width = scale_step;
            if (sequence_time >= 2) {
                collision_limit = 0;
            }
            if (!Fade(*this, 40)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 5:
            if (SpawnOnHit(0, 0, 0)) {
                Retire(*this);
                return;
            }
            if (sequence_time >= 40) {
                Retire(*this);
                float args[3] = {static_cast<float>(RandomRange(360)), 0, 3};
                Spawn(806, position.x, position.y, direction, 1, args, 3);
                Burst(*this, args, 806, 3, 4, 6, 4);
                return;
            }
            break;
        case 6:
        case 7:
            if (!SmallBounce(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 807:
        switch (sequence) {
        case 0:
            if (player->action != 412) {
                Retire(*this);
                return;
            }
            FollowHand(*this, player);
            if (!player->sequence && player->frame == 4) {
                NextSequence();
                fighter->PlayCharacterSound(3);
                speed.x = 5;
                speed.y = 17.5f;
                return;
            }
            if (player->sequence == 4 && player->frame == 2) {
                SetSequence(2);
                fighter->PlayCharacterSound(3);
                speed.x = 2.5f;
                speed.y = 35;
                return;
            }
            break;
        case 1:
        case 2:
            if (collision == kClashCanceled || SpawnOnHit(0, 2, 5)) {
                Retire(*this);
                return;
            }
            rotation.z -= 12;
            CheckGraze(0);
            {
                const int low = static_cast<int>(width * -20);
                const int high = static_cast<int>(width * 20);
                SetExtraBox(low, high, high, low, static_cast<short>(parameters[0]), 0, 0);
            }
            if (position.y < GroundHeight() || collision_limit <= 0 || hp <= -1000) {
                BreakIce(*this, 807);
                Retire(*this);
                return;
            }
            if (!Fall(*this, 807, 0.5f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!Drift(*this, false, 0.05f, 0.95f, 10)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 4:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 6:
        case 7:
            if (!SmallBounce(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 808:
        switch (sequence) {
        case 0:
            if (sequence_time % 6 == 0) {
                float args[3] = {static_cast<float>(RandomRange(360)), 2, 4};
                Spawn(808, position.x, position.y - attack_frame->effect_y * scale.y,
                      direction, 1, args, 3);
            }
            if ((fighter->action != 416 && fighter->action != 412) || fighter->sequence == 3) {
                Retire(*this);
                return;
            }
            FollowHand(*this, fighter);
            if (fighter->sequence == 2 && fighter->frame == 1) {
                fighter->PlayCharacterSound(3);
                NextSequence();
                speed.x = fighter->speed.x + 7.5f;
                speed.y = fighter->speed.y + 10;
                return;
            }
            break;
        case 1:
        case 2:
            if (collision == kClashCanceled || SpawnOnHit(0, 2, 5)) {
                Retire(*this);
                return;
            }
            CheckGraze(0);
            SetExtraBox(static_cast<int>(width * -25), static_cast<int>(scale.y * -50),
                        static_cast<int>(width * 25), 0, static_cast<short>(parameters[0]), 0, 0);
            if (position.y < GroundHeight() || collision_limit <= 0 || hp <= -1000) {
                BreakIce(*this, 808);
                Retire(*this);
                return;
            }
            if (!Fall(*this, 808, 0.75f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
            if (!Drift(*this, false, 0.05f, 0.95f, 10)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 4:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 6:
        case 7:
            if (!SmallBounce(*this)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 810:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (player->action < 500 || player->action > 503 || player->sequence > 1) {
                    action_data[0] = 1;
                } else {
                    Hover(*this, player, 220);
                    if (sequence_time % (17 - fighter->action_data[0]) == 0) {
                        float args[3] = {0, 0, 1};
                        Spawn(810, position.x + 50 - RandomRange(100),
                              position.y + 50 - RandomRange(100),
                              direction, 1, args, 3);
                    }
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == kClashCanceled || SpawnOnHit(0, 0, 4)) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                ScatterIce(*this, 810, 4);
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
            {
                float& spin = rotation.z;
                spin += values[0];
            }
            values[0] *= 0.95f;
            values[1] *= 0.85f;
            if (values[1] <= 0.025f) {
                values[1] = 0.025f;
            }
            scale_step = values[1] + width;
            scale.y = width = scale_step;

            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (OutsideStage(*this)) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 811:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            if (!action_data[0]) {
                if (fighter->action < 505 || fighter->action > 508) {
                    Retire(*this);
                    return;
                }
                Hover(*this, fighter, 300);
                if (fighter->sequence == 2) {
                    action_data[0] = 1;
                }
            } else {
                StartMotion(*this);
                if (position.y < GroundHeight()) {
                    FrozenGround(*this);
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            Grow(*this, 0.2f);
            if (!FadeThrough(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == AttackObject::kClashCanceled) {
                Retire(*this);
                return;
            }
            if (action_values[0] <= width * 100) {
                action_values[0] += 20;
                position.x += Cos(-parameters[0]) * 20 * direction;
                position.y += Sin(-parameters[0]) * 20;
            } else {
                collision_limit = 0;
            }
            if (sequence_time >= parameters[1]) {
                scale_step = width * 0.99f;
                scale.y = width = scale_step;
                if (!Fade(*this, 7)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 6:
            if (!Rise(*this, scale_step, 230, 50, 0.98f)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
            if (SpawnOnHit(0, 0, 0) || opponent->hp <= 0) {
                Retire(*this);
                return;
            }
            if (sequence_time >= (fighter->skill_levels[4] + 4) * 60 +
                                 static_cast<int>(parameters[3]) ||
                ((fighter->action == 505 || fighter->action == 506) && !fighter->sequence)) {
                Retire(*this);
                return;
            }
            if (sequence_time % 6 == 0) {
                TrapRing(*this);
            }
            if (!opponent->IsDown() && !opponent->IsWakingUp() &&
                fabs(opponent->position.x - position.x) < 150 &&
                fabs(opponent->position.y - position.y) < 100) {
                TriggerTrap(*this, flake, true);
                Retire(*this);
                return;
            }
            break;
        case 11:
            if (sequence_time >= 10) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 812:
        switch (sequence) {
        case 0:
            if (position.x > 1600 || position.x < -320 || position.y < -480 || position.y > 1280) {
                Retire(*this);
                return;
            }
            if (!action_data[4] &&
                (player->action < 510 || player->action > 514 || player->sequence >= 5)) {
                action_values[0] = action_values[1];
                action_data[4] = 1;
            }
            action_values[1] += 15;
            if (action_values[1] >= action_values[0]) {
                action_values[1] = action_values[0];
                StartMotion(*this);
            }
            if (!action_data[0]) {
                SetExtraBox(0, static_cast<int>(scale.y * 20), static_cast<int>(action_values[1]),
                            static_cast<int>(scale.y * -20),
                            static_cast<short>(parameters[0]), 0, 0);
                CheckGraze(0);
                if (collision != kNoContact && ++action_data[1] >= 3) {
                    collision = kNoContact;
                    action_data[1] = 0;
                }
                if (collision_limit <= 0) {
                    action_data[0] = 1;
                    return;
                }
                if (fighter->action > 49 && fighter->action < 150) {
                    Retire(*this);
                    return;
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.85f;
                if (scale.y <= 0.05f) {
                    Retire(*this);
                    return;
                }
            }
            Move(*this);
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 0, 2)) {
                Retire(*this);
                return;
            }
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->action_data[0]) {
                    scale.y = width *= 0.85f;
                    if (width < 0.05f) {
                        Retire(*this);
                        return;
                    }
                }
            } else {
                scale.y = width *= 0.85f;
                if (width < 0.01f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 2: {
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 1, 4) || !linked_parent) {
                Retire(*this);
                return;
            }
            float length = linked_parent->action_values[1];
            position.x = linked_parent->position.x +
                         Cos(-linked_parent->rotation.z) * length * linked_parent->direction;
            position.y = linked_parent->position.y + Sin(-linked_parent->rotation.z) * length;
            if (linked_parent->action_data[0]) {
                width = scale.y *= 0.8f;
                if (scale.y <= 0.05f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        }
        }
        AdvanceLifetime(*this);
        if (!sequence) {
            SetRect(0, 0, action_values[1], 256);
        }
        return;

    case 815:
        switch (sequence) {
        case 0:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.y = width = linked_parent->scale.x;
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 6:
            if (player->hit_stop <= 0) {
                rotation.z += player->speed.x / (width * 310) * 360;
            }
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (Rolling(player)) {
                if (player->sequence == 1 && !action_data[0]) {
                    action_data[0] = 1;
                    collision_limit = 99;
                    float args[3] = {0, 0, 0};
                    SpawnChild(815, position.x, position.y, direction, -1, args, 3);
                }
                if (fighter->sequence == 3) {
                    collision_limit = 1;
                    collision = kNoContact;
                    SetSequence(7);
                    speed.x = fighter->speed.x + 2;
                    return;
                }
                if (fighter->speed.x > 0 && fighter->hit_stop <= 0) {
                    width += 0.02f;
                }
            }
            scale.y = width;
            SnowballBox(*this);
            position.x = fighter->position.x + direction * (width * 50 + 40);
            position.y = fighter->position.y + scale.y * 50;
            if (sequence_time % 2 == 0) {
                float args[3];
                SnowballTrail(*this, 815, args);
            }
            RollingContact(*this);
            if (hp <= 0 || position.y - scale.y * 50 < GroundHeight() ||
                ((position.x > 1280 || position.x < 0) &&
                 fighter->sequence_time >= 30 && fighter->sequence == 1) ||
                (fighter->action != 520 && fighter->action != 521)) {
                float args[3];
                BreakSnowball(*this, flake, 815, args, false);
                if (Rolling(fighter)) {
                    fighter->action_data[0] = 1;
                }
                fighter->PlayCharacterSound(10);
                Retire(*this);
                return;
            }
            break;
        case 7:
            rotation.z += speed.x / (width * 310) * 360;
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            SnowballBox(*this);
            if (sequence_time % 2 == 0) {
                float args[3];
                SnowballTrail(*this, 815, args);
            }
            FollowSlope(*this);
            CheckGraze(0);
            if (hp <= 0 || position.y - scale.y * 50 + 5 < GroundHeight() ||
                collision != kNoContact) {
                float args[3];
                BreakSnowball(*this, flake, 815, args, false);
                fighter->PlayCharacterSound(10);
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 816:
        switch (sequence) {
        case 0:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.y = width = linked_parent->scale.x;
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 6: {
            float args[3];
            if (player->action >= 525 && player->action <= 528) {
                if (player->sequence == 1) {
                    position.x = player->position.x;
                    position.y = player->position.y;
                    if (sequence_time % 2 == 0) {
                        SnowballTrail(*this, 816, args);
                    }
                    break;
                }
                BreakSnowball(*this, flake, 816, args, true);
                Retire(*this);
                return;
            } else {
                BreakSnowball(*this, flake, 816, args, true);
                Retire(*this);
                return;
            }
        }
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 817:
        switch (sequence) {
        case 0:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.y = width = linked_parent->scale.x;
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 6:
            if (!CarriedIce(*this, flake, player, 817)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 820: {
        float args[3];
        switch (sequence) {
        case 0:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            scale.y = width = linked_parent->scale.x;
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!action_data[0]) {
                width += 0.08f;
                if (width > 1) {
                    width = 1;
                }
                scale.y = width;
                if (player->action < 540 || player->action > 544) {
                    BreakSnowball(*this, flake, 820, args, true);
                    Retire(*this);
                    return;
                }
                Hand(*this, player);
                if (player->sequence == 2 && player->frame == 1) {
                    action_data[0] = 1;
                    speed.x = fighter->attack_frame->unknown_a0[1];
                    speed.y = fighter->attack_frame->unknown_a0[2];
                    collision_limit = 1;
                    return;
                }
            } else {
                if (collision == kClashCanceled || SpawnOnHit(0, 4, 3)) {
                    Retire(*this);
                    return;
                }
                CheckGraze(0);
                CheckCancel(2);
                speed.y -= 0.5f;
                if (position.y <= GroundHeight() || collision != kNoContact) {
                    fighter->ShakeCamera(5);
                    fighter->PlayCharacterSound(10);
                    if (position.y <= GroundHeight()) {
                        args[0] = 0;
                        args[1] = 0.35f;
                        args[2] = 10;
                        Spawn(820, position.x, GroundHeight(), direction, -1, args, 3);
                    }
                    BreakSnowball(*this, flake, 820, args, true, 8, 6);
                    Retire(*this);
                    return;
                }
            }
            if (sequence_time % 2 == 0) {
                SnowballTrail(*this, 820, args);
            }
            Move(*this);
            break;
        case 6:
            speed.y -= 0.35f;
            if (collision != kNoContact || (position.y <= GroundHeight() && speed.y < 0)) {
                fighter->PlayCharacterSound(4);
                BreakSnowball(*this, flake, 820, args, false, 3, 2);
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
            if (sequence_time % 5 == 0) {
                GroundSpikes(*this, player->skill_levels[2]);
            }
            width = values[1] + width;
            values[1] *= 0.9f;
            scale.y = width;
            if (sequence_time >= 20 && !Fade(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 11:
            position.y = parameters[1] + position.y;
            parameters[1] *= 0.9f;
            if (position.y >= GroundHeight()) {
                position.y = GroundHeight();
            }
            if (sequence_time >= 15 || collision == kClashWon ||
                collision == kClashLost || collision == kGrazed) {
                collision_limit = 0;
                width -= 0.001f;
                scale.y -= 0.005f;
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        }
        // Sequences 5 and 6 also move inside the switch.
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }

    case 821:
        switch (sequence) {
        case 0: {
            rotation.z = static_cast<float>(RandomRange(360));
            if (SpawnOnHit(0, 3, 2)) {
                Retire(*this);
                return;
            }
            float args[3];
            OrbTrail(*this, args);
            if ((position.x - opponent->position.x) * (position.x - opponent->position.x) +
                (position.y - opponent->position.y - 100) *
                    (position.y - opponent->position.y - 100) < 180 * 180 &&
                sequence_time >= 20) {
                OrbRing(*this, args);
                Retire(*this);
                return;
            }
            if (sequence_time >= (fighter->skill_levels[6] + 7) * 15) {
                Retire(*this);
                return;
            }
            parameters[1] *= 0.98f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            break;
        }
        case 1:
            if (linked_parent) {
                FollowOrb(*this);
            }
            Grow(*this, 0.15f);
            if (channels.alpha >= 13) {
                channels.alpha -= 13;
            } else {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            FollowOrb(*this);
            if (!action_data[0]) {
                width += 0.1f;
                if (width > parameters[1]) {
                    width = parameters[1];
                    action_data[0] = 1;
                }
                scale.y = width;
            } else {
                width += 0.005f;
                scale.y *= 0.99f;
                if (channels.alpha >= 13) {
                channels.alpha -= 13;
            } else {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 3:
            if (collision == kClashCanceled || SpawnOnHit(0, 0, 2)) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact || sequence_time >= fighter->skill_levels[6] * 2 + 10) {
                for (int i = 0; i < 4; ++i) {
                    float args[3] = {-static_cast<float>(RandomRange(180)), RandomRange(5) + 5.0f,
                                     4.0f + (RandomRange(10) > 5)};
                    Spawn(821, position.x, position.y, direction, 1, args, 3);
                }
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 5:
            if (!IceShard(*this, 0.5f)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 822:
        switch (sequence) {
        case 0: {
            if (player->action != 550 && player->action != 551) {
                Retire(*this);
                return;
            }
            CheckGraze(0);
            if (collision == kHitContact && !fighter->sequence) {
                fighter->action_data[0] = 1;
            }
            FreezeFlakes(*this);
            int duration = 10;
            if (fighter->skill_levels[10] >= 2) {
                duration = 11;
            }
            if (fighter->skill_levels[10] >= 3) {
                duration = 13;
            }
            if (sequence_time >= duration) {
                Retire(*this);
                return;
            }
            break;
        }
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            width += 0.1f;
            if (width > 1.5f) {
                width = 1.5f;
            }
            scale.y = width;
            if (!action_data[0]) {
                opponent->position.x = position.x;
                opponent->position.y = position.y + 20;
                FallToGround(*this);
                if (fighter->sequence == 2 && fighter->frame == 6) {
                    fighter->CreateEffect(4,
                        fighter->position.x + fighter->direction * fighter->attack_frame->effect_x,
                        fighter->position.y - fighter->attack_frame->effect_y,
                        direction, 1);
                    fighter->PlayCommonSound(3);
                    action_data[0] = 2;
                }
                if (fighter->action != 550 && fighter->action != 551) {
                    BreakFreeze(*this);
                    opponent->knockback.x = 5;
                    opponent->knockback.y = 12.5f;
                    fighter->PlayCharacterSound(10);
                    opponent->SetAction(71);
                    opponent->recovery_delay = 6000;
                    Retire(*this);
                    return;
                }
            } else {
                if (sequence_time % 2 == 0) {
                    FreezeFlakes(*this);
                }
                opponent->position.x = position.x;
                opponent->position.y = position.y + 20;
                speed.x = -25;
                FallToGround(*this);
                if (WallDirection() || position.y < GroundHeight()) {
                    WallImpact(*this, player);
                    Retire(*this);
                    return;
                }
            }
            break;
        case 6:
            speed.y -= 0.35f;
            if (collision != kNoContact || (position.y <= GroundHeight() && speed.y < 0)) {
                float args[3];
                float particle;
                BreakSnowball(*this, particle, 820, args, false, 3, 2);
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 825:
        switch (sequence) {
        case 0:
            if (collision == kClashCanceled || SpawnOnHit(0, 0, 5)) {
                Retire(*this);
                return;
            }
            parameters[1] *= 0.9f;
            if (parameters[1] < 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            if (sequence_time % 3 == 0) {
                CrystalTrail(*this, 825, 100);
            }
            if (sequence_time % 2 == 0) {
                Flake(*this, 825, 50, 5, 4);
            }
            CheckGraze(0);
            if (OutsideStage(*this) || sequence_time > 13) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 1:
        case 2:
            if (sequence_time >= 40) {
                speed.y -= 0.3f;
                rotation.z += action_values[0];
                if (!Fade(*this, 16)) {
                    Retire(*this);
                    return;
                }
            } else {
                GrowCrystal(*this);
            }
            Move(*this);
            break;
        case 3:
            scale.y = width *= 0.85f;
            if (!Fade(*this, 40)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        }
        AdvanceLifetime(*this);
        return;

    case 826:
        switch (sequence) {
        case 0:
            if (SpawnOnHit(0, 3, 5)) {
                Retire(*this);
                return;
            }
            if (!action_data[0]) {
                if (fighter->action < 505 || fighter->action > 508) {
                    Retire(*this);
                    return;
                }
                Hover(*this, fighter, 300);
                if (fighter->sequence == 2) {
                    action_data[0] = 1;
                }
            } else {
                StartMotion(*this);
                if (position.y < GroundHeight()) {
                    FrozenGround(*this);
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            Grow(*this, 0.2f);
            if (!FadeThrough(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == AttackObject::kClashCanceled) {
                Retire(*this);
                return;
            }
            if (action_values[0] <= width * 100) {
                action_values[0] += 20;
                position.x += Cos(-parameters[0]) * 20 * direction;
                position.y += Sin(-parameters[0]) * 20;
            } else {
                collision_limit = 0;
            }
            if (sequence_time >= parameters[1]) {
                scale_step = width * 0.99f;
                scale.y = width = scale_step;
                if (!Fade(*this, 7)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 6:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (!action_data[0]) {
                if (action_values[0] <= width * 115) {
                    action_values[0] += 25;
                    position.x += Cos(-parameters[0]) * 25 * direction;
                    position.y += Sin(-parameters[0]) * 25;
                } else {
                    if (!action_data[2]) {
                        collision_limit = 1;
                        action_data[2] = 1;
                    }
                }
                if (SpawnOnHit(0, 1, 2)) {
                    Retire(*this);
                    return;
                }
                if (fighter->action < 565 || fighter->action > 569) {
                    BreakLance(*this);
                    Retire(*this);
                    return;
                }
                if (fighter->sequence == 2 && fighter->frame == 4) {
                    action_data[0] = 1;
                    collision_limit = 1;
                    collision = kNoContact;
                    parameters[1] = RandomRange(25) + 35.0f;
                    return;
                }
            }
            if (action_data[0] == 1) {
                StartMotion(*this);
                CheckGraze(0);
                if (sequence_time % 5 == 0) {
                    float args[3] = {static_cast<float>(RandomRange(360)),
                                     RandomRange(5) + 5.0f, 3};
                    Spawn(826, position.x, position.y, direction, 1, args, 3);
                }
                if (collision != kNoContact && collision != kHitContact) {
                    BreakLance(*this);
                    Retire(*this);
                    return;
                }
                if (position.y >= 1480) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
            if (SpawnOnHit(0, 0, 0) || opponent->hp <= 0 || sequence_time >= 300) {
                Retire(*this);
                return;
            }
            if ((fighter->action == 505 || fighter->action == 506) && !fighter->sequence) {
                Retire(*this);
                return;
            }
            if (sequence_time % 6 == 0) {
                TrapRing(*this);
            }
            if (fabs(opponent->position.x - position.x) < 150 &&
                fabs(opponent->position.y - position.y) < 100) {
                float args[3];
                args[1] = 30;
                args[2] = 5;
                for (float shard = 0; shard < 6; ++shard) {
                    args[0] = -85.0f - RandomRange(10);
                    scale_step = RandomRange(40) - 40 * 0.5f;
                    Spawn(811, position.x + RandomRange(100) - 175 + shard * 50,
                          position.y + scale_step - 120, direction,
                          1 - 2 * (scale_step > 0), args, 3);
                }
                args[2] = 6;
                for (float shard = 0; shard < 3; ++shard) {
                    args[0] = -85.0f - RandomRange(10);
                    scale_step = RandomRange(20) - 20 * 0.5f;
                    Spawn(811, position.x + RandomRange(60) - 130 + shard * 100,
                          position.y + scale_step - 240, direction,
                          1 - 2 * (scale_step > 0), args, 3);
                }
                args[2] = 11;
                Spawn(811, position.x, position.y, direction, 1, args, 3);
                Retire(*this);
                return;
            }
            break;
        case 11:
            if (sequence_time >= 10) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 827:
        switch (sequence) {
        case 1:
        case 2:
            scale.y = width -= 0.001f;
            rotation.z += action_values[0];
            speed.y -= 0.5f;
            if (!Fade(*this, 4) || position.x > 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
            scale.y = width *= 0.995f;
            rotation.z += action_values[0];
            action_values[0] *= 0.99f;
            action_values[1] -= 0.1f;
            if (!FadingSpeed(*this)) {
                Retire(*this);
                return;
            }
            speed.y += action_values[1];
            Move(*this);
            break;
        case 4:
            Grow(*this, 0.001f);
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            if (!FadingSpeed(*this)) {
                Retire(*this);
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
            break;
        case 5:
            Grow(*this, 0.3f);
            if (!Fade(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            scale.y = width *= 0.9f;
            if (!Fade(*this, 30)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
        case 8:
        case 10:
        case 11:
            if (player->action < 570 || player->action > 574 ||
                (player->sequence > 1 && player->sequence != 3)) {
                Retire(*this);
                return;
            }
            position.x = player->position.x;
            position.y = player->position.y;
            break;
        case 9:
        case 12:
            if (player->action < 570 || player->action > 574 || player->sequence != 2) {
                Retire(*this);
                return;
            }
            position.x = player->position.x;
            position.y = player->position.y;
            if (player->frame >= 5) {
                Retire(*this);
                return;
            }
            break;
        }
        if (fighter->action < 570 || fighter->action > 574 ||
            fighter->sequence != 2 || fighter->hit_stop <= 0) {
            AdvanceLifetime(*this);
            if (!sequence && EnteredFrame(*this, 1)) {
                IceFan(*this);
            }
            if (EnteredSequence(*this, 13)) {
                Retire(*this);
            }
        }
        return;

    case 848:
        switch (sequence) {
        case 0:
            position.x = player->position.x;
            position.y = player->position.y;
            if (player->action != 322 && player->action != 418 && player->action != 696) {
                Retire(*this);
                return;
            }
            break;
        case 1:
            if (player->action != 408) {
                Retire(*this);
                return;
            }
            position.x = fighter->position.x +
                         direction * (Cos(-parameters[0]) * action_values[0] + 58);
            position.y = fighter->position.y + 107 + Sin(-parameters[0]) * action_values[0];
            if (!fighter->hit_stop) {
                ++action_data[0];
                ObjectMotion::Accumulate(action_values[0], values[1]);
                values[1] *= 0.9f;
                scale.y *= 0.9f;
                if (sequence_time % 6 == 0) {
                    float args[3] = {static_cast<float>(RandomRange(360)),
                                     static_cast<float>(RandomRange(6)), 3};
                    Spawn(848, position.x + RandomRange(40) - 20, position.y + RandomRange(40) - 20,
                          direction, 1, args, 3);
                }
                if (action_data[0] >= 10) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 2:
            scale.y = width *= 0.8f;
            if (width <= 0.5f && !Fade(*this, 40)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!HandFlake(*this, 10)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 4:
            if ((player->action != 301 && player->action != 321) ||
                (!player->sequence && !player->frame)) {
                Retire(*this);
                return;
            }
            if (player->frame <= 9) {
                direction = player->direction;
                Hand(*this, fighter);
                if (sequence_time % 2 == 0) {
                    float args[3] = {static_cast<float>(RandomRange(360)),
                                     RandomRange(8) + 8.0f, 3};
                    Spawn(848, position.x, position.y, direction, 1, args, 3);
                }
                if (sequence_time % 2 == 0) {
                    float args[3] = {static_cast<float>(RandomRange(360)),
                                     RandomRange(4) + 4.0f, 5};
                    Spawn(848, position.x, position.y, direction, 1, args, 3);
                }
            } else {
                scale.y = width *= 0.98f;
            }
            break;
        case 5:
            if (!HandFlake(*this, 5)) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 6:
            scale.y = width *= 0.9f;
            if (sequence_time >= 4) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            if ((player->action != 304 && player->action != 418) ||
                (!player->frame && !player->sequence)) {
                Retire(*this);
                return;
            }
            if (player->action == 304 && !HandGlow(*this, player, 11, 9)) {
                Retire(*this);
                return;
            }
            if (fighter->action == 418 && !HandGlow(*this, fighter, 7, 5)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (sequence != 4 && sequence != 6) {
            if (fighter->hit_stop) {
                return;
            }
            AdvanceLifetime(*this);
            if (EnteredSequence(*this, 1)) {
                Retire(*this);
            }
            if (EnteredSequence(*this, 2)) {
                Retire(*this);
            }
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 849:
        if (!sequence) {
            position.x = player->position.x + direction * 109;
            position.y = player->position.y + 84;
            if (player->action != 500 || player->sequence != 1) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 1) {
            position.x = player->position.x + direction * 61;
            position.y = player->position.y + 232;
            if ((player->action != 520 && player->action != 521) || player->sequence != 1) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 2) {
            position.x = player->position.x + direction * 61;
            position.y = player->position.y + 232;
            if (player->action != 606 || player->sequence != 1) {
                Retire(*this);
                return;
            }
        }
        if (sequence == 3 || sequence == 4 || sequence == 5) {
            skill_index = 5;
            if (collision == kGrazed) {
                ++collision_limit;
                collision = kNoContact;
            }
            if (collision != kNoContact && ++action_data[0] > 5) {
                collision = kNoContact;
                action_data[0] = 0;
            }
            FollowSource(38, 54);
            if ((fighter->action != 525 || fighter->sequence != 1) &&
                (fighter->action != 526 || fighter->sequence != 1)) {
                Retire(*this);
                return;
            }
        }
        if (fighter->hit_stop) {
            return;
        }
        AdvanceLifetime(*this);
        return;

    case 850:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if ((player->action == 600 || player->action == 650) && player->sequence <= 1) {
                    SpellHand(*this, player);
                    scale.y = width = action_values[0] + Sin(sequence_time * 2.0f) * 0.25f;
                    action_values[0] += 0.01f;
                    if (sequence_time % 10 == 0) {
                        float args[3] = {0, 0, 1};
                        Spawn(850, position.x + 50 - RandomRange(100),
                              position.y + 50 - RandomRange(100),
                              direction, 1, args, 3);
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == kClashCanceled || SpawnOnHit(0, 0, 4)) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                ScatterIce(*this, 850, 4);
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (OutsideStage(*this)) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 851:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (player->action < 505 || player->action > 508) {
                    Retire(*this);
                    return;
                }
                Hover(*this, player, 300);
                if (fighter->sequence == 2) {
                    action_data[0] = 1;
                }
            } else {
                StartMotion(*this);
                if (position.y < GroundHeight()) {
                    FrozenGround(*this);
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            Grow(*this, 0.2f);
            if (!FadeThrough(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!RisingPillar(*this, 100, 20, 3, 100)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!RisingPillar(*this, 230, 50, 4, 150)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this, 0.5f)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
            position.x += direction * 30;
            position.y = GroundHeight();
            if (position.x >= 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
            if (sequence_time % 4 == 0) {
                TrapRing(*this, 851);
            }
            if (sequence_time % 3 == 0) {
                PillarPair(*this);
            }
            break;
        case 11:
        case 12:
        case 13:
        case 14:
            if (sequence_time >= 60) {
                scale.y = width -= 0.005f;
                if (!FadeThrough(*this, 6)) {
                    Retire(*this);
                    return;
                }
            } else {
                width += 0.1f;
                if (width > parameters[1]) {
                    width = parameters[1];
                }
                scale.y = width;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 852:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (linked_parent) {
                    position.x = linked_parent->position.x;
                    position.y = linked_parent->position.y;
                    scale.y = width = Sin(static_cast<float>(sequence_time)) * 0.3f + 1;
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            if (!IceOrbit(*this, 852)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 6:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                ScatterIce(*this, 852, 3);
                Retire(*this);
                return;
            }
            if (sequence_time >= 30) {
                collision_limit = 0;
                scale.y = width *= 0.98f;
                if (!FadeThrough(*this, 15)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 7:
            scale_step = width + 0.05f;
            scale.y = width = scale_step;
            if (!FadeThrough(*this, 10)) {
                Retire(*this);
                return;
            }
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            speed.y -= 0.2f;
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            if (!FadeThrough(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (position.x > 1580 || position.x < -300 || position.y > 1000 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 854:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (player->action == 604 || player->action == 654) {
                    if (player->sequence >= 1) {
                        ignore_time_stop = 0;
                        float args[3] = {static_cast<float>(RandomRange(360)), 25, 4};
                        Spawn(854, position.x, position.y, direction, 1, args, 3);
                        if (sequence_time % 10 == 0) {
                            args[0] = 0;
                            args[1] = 0;
                            args[2] = 1;
                            SpawnChild(854, position.x, position.y, direction, 1, args, 3);
                        }
                        if (sequence_time % 6 == 0) {
                            fighter->PlayCharacterSound(102);
                            args[0] = static_cast<float>(RandomRange(360));
                            args[1] = RandomRange(4) + 4.0f;
                            args[2] = 2;
                            Spawn(854, position.x, position.y, direction, 1, args, 3);
                        }
                        if (sequence_time % 12 == 0) {
                            args[0] = static_cast<float>(RandomRange(360));
                            args[1] = RandomRange(10) + 8.0f;
                            args[2] = 3;
                            Spawn(854, position.x, position.y, direction, 1, args, 3);
                        }
                    }
                    player = fighter;
                    if (player->sequence < 2 || player->frame < 9) {
                        Hand(*this, player);
                        width += 0.1f;
                        if (width > 1) {
                            width = 1;
                        }
                        scale.y = width;
                    } else {
                        action_data[0] = 1;
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            Grow(*this, 0.3f);
            if (!FadeThrough(*this, 10)) {
                Retire(*this);
                return;
            }
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            StartMotion(*this);
            parameters[1] *= 0.98f;
            if (parameters[1] <= 3) {
                parameters[1] = 3;
            }
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (collision == kClashLost || collision == kGrazed) {
                TurnCrystal(*this);
                return;
            }
            if (OutsideBlizzard(*this)) {
                Retire(*this);
                return;
            }
            if (fighter->action == 604 || fighter->action == 654) {
                if (!action_data[0] && fighter->sequence == 2 && fighter->action_data[0] == 1) {
                    speed.x = 0;
                    speed.y = 0;
                    parameters[1] = 0;
                    SetSequence(5);
                    return;
                }
            } else {
                action_data[0] = 1;
            }
            break;
        case 5:
            if (sequence_time >= 90) {
                SetSequence(6);
                parameters[0] = static_cast<float>(RandomRange(360));
                collision = kNoContact;
                collision_limit = 1;
                return;
            }
            break;
        case 6:
            StartMotion(*this);
            parameters[1] += 0.1f;
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                TurnCrystal(*this);
                return;
            }
            if (OutsideBlizzard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            Grow(*this, action_values[0]);
            action_values[0] *= 0.92f;
            speed.x = 0;
            speed.y = 0;
            if (sequence_time >= 15 && !FadeThrough(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            speed.y -= 0.2f;
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            if (!FadeThrough(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        case 12:
            scale_step = width * 0.99f;
            scale.y = width = scale_step;
            if (sequence_time >= 5) {
                collision_limit = 0;
                if (!FadeThrough(*this, 8)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 13: {
            Grow(*this, 0.6f);
            float args[3];
            float radius;
            BlizzardShard(*this, args, radius, true);
            BlizzardShard(*this, args, radius, false);
            BlizzardShard(*this, args, radius, false);
            if (sequence_time >= 20 && !FadeThrough(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        }
        case 14:
            scale_step = width + values[1];
            scale.y = width = scale_step;
            values[1] *= 0.92f;
            if (sequence_time >= 10 && !FadeThrough(*this, 4)) {
                Retire(*this);
                return;
            }
            break;
        case 15:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            position.x = linked_parent->position.x;
            position.y = linked_parent->position.y;
            if (linked_parent->sequence != 4) {
                Retire(*this);
                return;
            }
            break;
        }
        if (position.x > 1580 || position.x < -300 || position.y > 1000 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 855:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (linked_parent) {
                    position.x = linked_parent->position.x;
                    position.y = linked_parent->position.y;
                    scale.y = width = Sin(static_cast<float>(sequence_time)) * 0.3f + 1;
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            if (!IceOrbit(*this, 855)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
        case 6:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                ScatterIce(*this, 855, 3, false);
                Retire(*this);
                return;
            }
            if (sequence_time >= 12) {
                collision_limit = 0;
                scale.y = width *= 0.98f;
                if (!FadeThrough(*this, 15)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 7:
            scale_step = width + 0.05f;
            scale.y = width = scale_step;
            if (!FadeThrough(*this, 10)) {
                Retire(*this);
                return;
            }
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            speed.y -= 0.2f;
            rotation.z += action_values[0];
            action_values[0] *= 0.98f;
            if (!FadeThrough(*this, 5)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (position.x > 1580 || position.x < -300 || position.y > 1000 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 856: {
        // Bind both live pointers once for the two orbits. This keeps the
        // same angle spill slot and x87 multiplication order on both paths.
        float* const& orbit = parameters;
        Object* const& center = linked_parent;
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                position.x = player->position.x;
                position.y = player->position.y + 115;
                if (player->action != 606) {
                    action_data[0] = 1;
                } else if (player->sequence != 0 &&
                           (player->sequence != 4 || player->sequence_time < 120)) {
                    width += 0.1f;
                    if (width >= 10) {
                        width = 10;
                    }
                    scale.y = width * 0.3f;
                    SetExtraBox(static_cast<int>(width * -80), static_cast<int>(scale.y * 80),
                                static_cast<int>(width * 80),
                                static_cast<int>(scale.y * -80), 0, 0, 0);
                    CheckGraze(0);
                    CheckCancel(0);
                    if (collision != kNoContact && ++action_data[1] >= 8) {
                        action_data[1] = 0;
                        collision = kNoContact;
                        collision_limit = 1;
                    }
                    if (sequence_time % 2 == 0) {
                        EllipseParticle(*this, false);
                    }
                    if (sequence_time % 18 == 0) {
                        float args[3] = {0, 0, 4};
                        // The draw is unsigned. It wraps before scaling when below 100.
                        SpawnChild(856, position.x + (RandomRange(200) - 100) * width,
                                   position.y + (RandomRange(200) - 100) * scale.y,
                                   direction, 1 - 2 * (Sin(args[0]) >= 0), args, 3);
                    }
                    if (sequence_time % 12 == 0) {
                        EllipseParticle(*this, true);
                    }
                    if (sequence_time % 8 == 0) {
                        float args[3] = {static_cast<float>(RandomRange(360)),
                                         RandomRange(50) + 50.0f, 7};
                        SpawnChild(856, position.x, position.y,
                                   1 - 2 * (RandomRange(100) >= 50), 1, args, 3);
                    }
                } else {
                    action_data[0] = 1;
                }
            } else {
                width *= 1.005f;
                scale.y *= 1.005f;
                if (!FadeThrough(*this, 8)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            OrbitParent(*this, orbit, center);
            width = (1 - Sin(-parameters[0]) * 0.3f) * action_values[1] *
                    (fabs(Sin(-parameters[0])) + 1);
            scale.y = (1 - Sin(-parameters[0]) * 0.3f) * action_values[1];
            action_values[1] *= 0.95f;
            if (!Fade(*this, 9)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 4:
            scale.y = width *= 0.8f;
            if (!FadeThrough(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            if (collision != kNoContact) {
                ScatterIce(*this, 852, 3, false);
                Retire(*this);
                return;
            }
            if (sequence_time >= 30) {
                collision_limit = 0;
                scale.y = width *= 0.98f;
                if (!FadeThrough(*this, 15)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 6:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
            rotation.z += 12;
            Grow(*this, 0.01f);
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            rotation.z += action_values[2];
            OrbitParent(*this, orbit, center);
            action_values[1] *= 0.999f;
            if (!Fade(*this, 9)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (position.x > 1580 || position.x < -300 || position.y > 1000 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;
    }

    case 857:
        switch (sequence) {
        case 1:
        case 2:
            scale.y = width -= 0.001f;
            rotation.z += action_values[0];
            speed.y -= 0.5f;
            if (!Fade(*this, 4) || position.x > 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
            scale.y = width *= 0.995f;
            rotation.z += action_values[0];
            action_values[0] *= 0.99f;
            action_values[1] -= 0.1f;
            if (!SlowChip(*this)) {
                Retire(*this);
                return;
            }
            speed.y += action_values[1];
            Move(*this);
            break;
        case 4:
            Grow(*this, 0.001f);
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            if (!SlowChip(*this)) {
                Retire(*this);
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
            break;
        case 5:
            Grow(*this, 0.3f);
            if (!Fade(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            scale.y = width *= 0.9f;
            if (!Fade(*this, 30)) {
                Retire(*this);
                return;
            }
            break;
        case 7:
        case 8:
            if (player->action != 607 || player->sequence != 1) {
                Retire(*this);
                return;
            }
            position.x = player->position.x;
            position.y = player->position.y;
            break;
        case 9:
            if (player->action != 607 || player->sequence != 2) {
                Retire(*this);
                return;
            }
            position.x = player->position.x;
            position.y = player->position.y;
            if (player->frame >= 11) {
                Retire(*this);
                return;
            }
            break;
        }
        if (fighter->action == 607 && fighter->sequence == 2 && fighter->hit_stop > 0) {
            return;
        }
        AdvanceLifetime(*this);
        ChipBurst(*this);
        return;

    case 858:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (player->action != 608) {
                    Retire(*this);
                    return;
                }
                position.x = player->position.x;
                position.y = player->position.y;
                if (player->frame == 10) {
                    action_data[0] = 1;
                }
            } else if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            break;
        case 1:
        case 2:
            scale.y = width -= 0.001f;
            rotation.z += action_values[0];
            speed.y -= 0.5f;
            if (!Fade(*this, 4) || position.x > 1380 || position.x < -100) {
                Retire(*this);
                return;
            }
            Move(*this);
            break;
        case 3:
            scale.y = width *= 0.995f;
            rotation.z += action_values[0];
            action_values[0] *= 0.99f;
            action_values[1] -= 0.1f;
            if (!SlowChip(*this)) {
                Retire(*this);
                return;
            }
            speed.y += action_values[1];
            Move(*this);
            break;
        case 4:
            Grow(*this, 0.001f);
            rotation.z += action_values[0];
            action_values[0] *= 0.95f;
            if (!SlowChip(*this)) {
                Retire(*this);
                return;
            }
            position.x += direction * speed.x;
            position.y += speed.y * 0.15f;
            break;
        case 5:
            Grow(*this, 0.3f);
            if (!Fade(*this, 20)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            scale.y = width *= 0.9f;
            if (!Fade(*this, 30)) {
                Retire(*this);
                return;
            }
            break;
        }
        AdvanceLifetime(*this);
        ChipBurst(*this);
        return;

    case 860:
        switch (sequence) {
        case 0:
            position.x = player->position.x;
            position.y = player->position.y + 110;
            width = scale_step = width + 0.05f;
            if (scale_step > 2) {
                width = 2;
            }
            scale.y = width;
            if (!action_data[0]) {
                if (channels.alpha <= 245) {
                    channels.alpha += 10;
                } else {
                    channels.alpha = 255;
                }
                if (fighter->effect_timer <= 0) {
                    action_data[0] = 1;
                }
                if (sequence_time % 8 == 0) {
                    float args[3] = {static_cast<float>(RandomRange(360)),
                                     static_cast<float>(RandomRange(5)), 2};
                    Spawn(860, position.x, position.y, direction, -1, args, 3);
                }
                if (sequence_time % 8 == 0 && fighter->action != 610) {
                    float args[3] = {0, 0, 6};
                    Spawn(860, position.x, position.y, direction, -1, args, 3);
                }
            } else {
                scale.y = width *= 0.98f;
                if (!Fade(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 6: {
            float args[3];
            if (sequence_time % 15 == 0) {
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = static_cast<float>(RandomRange(5));
                args[2] = 2;
                Spawn(860, position.x, position.y, direction, -1, args, 3);
            }
            if (sequence_time >= 60) {
                args[0] = 0;
                args[1] = 0;
                args[2] = 4;
                Spawn(860, position.x, position.y, direction, 1, args, 3);
                float particle;
                BreakSnowball(*this, particle, 860, args, true, 12, 6, 60);
                Retire(*this);
                return;
            }
            break;
        }
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 863:
        switch (sequence) {
        case 0:
            action_values[1] += 35;
            if ((player->action == 613 || player->action == 663) && player->sequence >= 4) {
                action_data[4] = 1;
            }
            if (fighter->action != 613 && fighter->action != 663) {
                action_data[4] = 1;
            }
            if (!action_data[4]) {
                Hand(*this, fighter);
            } else {
                StartMotion(*this);
            }
            if (!action_data[0]) {
                AimBeam(*this);
                SetExtraBox(0, static_cast<int>(scale.y * 20), static_cast<int>(action_values[1]),
                            static_cast<int>(scale.y * -20),
                            static_cast<short>(parameters[0]), 0, 0);
                CheckGraze(0);
                if (collision != kNoContact) {
                    if (collision == kClashLost) {
                        collision_limit = 0;
                    }
                    if (++action_data[1] >= 3) {
                        collision = kNoContact;
                        action_data[1] = 0;
                    }
                }
                if (collision_limit <= 0 || sequence_time >= 300) {
                    action_data[0] = 1;
                    return;
                }
            } else {
                collision_limit = 0;
                scale.y *= 0.85f;
                if (scale.y <= 0.05f) {
                    Retire(*this);
                    return;
                }
            }
            Move(*this);
            break;
        case 1:
            rotation.z = static_cast<float>(RandomRange(360));
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->action_data[0]) {
                    scale.y = width *= 0.85f;
                    if (width < 0.05f) {
                        Retire(*this);
                        return;
                    }
                }
            } else {
                scale.y = width *= 0.85f;
                if (width < 0.01f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 2: {
            rotation.z = static_cast<float>(RandomRange(360));
            if (!linked_parent) {
                Retire(*this);
                return;
            }
            float length = linked_parent->action_values[1];
            position.x = linked_parent->position.x +
                         Cos(-linked_parent->rotation.z) * length * linked_parent->direction;
            position.y = linked_parent->position.y + Sin(-linked_parent->rotation.z) * length;
            if (linked_parent->action_data[0]) {
                width = scale.y *= 0.8f;
                if (scale.y <= 0.05f) {
                    Retire(*this);
                    return;
                }
            }
            break;
        }
        }
        AdvanceLifetime(*this);
        if (!sequence) {
            SetRect(0, 0, action_values[1], 256);
        }
        return;

    case 900:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (player->action < 710 || player->action > 714 || player->sequence > 2) {
                    action_data[0] = 1;
                } else {
                    Hover(*this, player, 220);
                }
            } else {
            // Sequences 0 and 14 share the fade once their owner stops casting.
            fade_cloud:
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
        case 7:
            if (!StoryIce(*this, 0.35f, true)) {
                Retire(*this);
                return;
            }
            break;
        case 6:
            if (!StoryIce(*this, 0.1f, true)) {
                Retire(*this);
                return;
            }
            break;
        case 8:
        case 9:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            if (!StoryFlake(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 12:
        case 13:
            if (!StoryFlake(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        case 14:
            if (!action_data[0]) {
                if (player->action == 712 && player->sequence <= 3) {
                    Hover(*this, player, 100, 0.005f);
                } else {
                    action_data[0] = 1;
                }
            } else {
                goto fade_cloud;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 900 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 910:
        switch (sequence) {
        case 0:
            if (!action_data[0]) {
                if (player->action < 720 || player->action > 724 || player->sequence > 1) {
                    action_data[0] = 1;
                } else {
                    Hover(*this, player, 100);
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 1:
        case 4:
            scale.y = width *= 0.85f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        case 2:
            if (!Drift(*this, false, 0.1f)) {
                Retire(*this);
                return;
            }
            break;
        case 3:
            if (!FallingIce(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 5:
            if (!StoryIce(*this, 0.05f, false)) {
                Retire(*this);
                return;
            }
            break;
        case 6: {
            if (collision == kClashCanceled) {
                Retire(*this);
                return;
            }
            rotation.z = parameters[0];
            parameters[1] -= 0.5f;
            if (parameters[1] <= 1) {
                parameters[1] = 1;
            }
            StartMotion(*this);
            float args[3];
            if (sequence_time % 15 == 0) {
                args[0] = static_cast<float>(RandomRange(360));
                args[1] = RandomRange(5) + 2.0f;
                args[2] = 2;
                Spawn(910, position.x, position.y, direction, 1, args, 3);
            }
            if (fighter->IsHit() || hp < 0) {
                fighter->PlayCharacterSound(1);
                StorySplinters(*this, args);
                Retire(*this);
                return;
            }
            if (sequence_time >= 180) {
                fighter->PlayCharacterSound(1);
                StorySplinters(*this, args);
                StoryBurst(*this, args);
                Retire(*this);
                return;
            }
            break;
        }
        case 8:
        case 9:
        case 16:
        case 17:
            if (!IceShard(*this)) {
                Retire(*this);
                return;
            }
            break;
        case 10:
        case 11:
            if (!StoryFlake(*this, false)) {
                Retire(*this);
                return;
            }
            break;
        case 12:
        case 13:
            if (!StoryFlake(*this, true)) {
                Retire(*this);
                return;
            }
            break;
        case 14:
            if (!action_data[0]) {
                if (player->action == 712 && player->sequence <= 3) {
                    Hover(*this, player, 100, 0.005f);
                } else {
                    action_data[0] = 1;
                }
            } else {
                scale.y = width *= 0.9f;
                if (!FadeThrough(*this, 10)) {
                    Retire(*this);
                    return;
                }
            }
            break;
        case 15:
            scale_step = width + values[1];
            scale.y = width = scale_step;
            values[1] *= 0.92f;
            if (!FadeThrough(*this, 15)) {
                Retire(*this);
                return;
            }
            break;
        }
        if (position.x > 1380 || position.x < -100 || position.y > 900 || position.y < -100) {
            Retire(*this);
            return;
        }
        Move(*this);
        AdvanceLifetime(*this);
        return;

    case 980:
        UpdateParticles();
        AdvanceLifetime(*this);
        return;

    case 989:
        if (player->action < 300) {
            Retire(*this);
            return;
        }
        if (player->hit_stop > 0) {
            return;
        }
        if (sequence == 0) {
            position.x = player->position.x + direction * parameters[0];
            position.y = player->position.y + parameters[1];
            width += 0.001f;
            scale.y += 0.001f;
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
            width -= 0.002f;
            scale.y -= 0.002f;
            if (linked_parent) {
                position.x = linked_parent->position.x;
                position.y = linked_parent->position.y;
                if (linked_parent->sequence == 2) {
                    Retire(*this);
                    return;
                }
            }
        }
        if (sequence == 2) {
            if (channels.alpha < 10) {
                Retire(*this);
                return;
            }
            scale.y = width *= 0.9f;
            channels.alpha -= 10;
            channels.green -= 10;
            channels.red -= 10;
        }
        if (sequence == 3) {
            if (channels.alpha < 5) {
                Retire(*this);
                return;
            }
            width += 0.1f;
            scale.y += 0.1f;
            channels.alpha -= 5;
            channels.green -= 5;
            channels.red -= 5;
        }
        AdvanceLifetime(*this);
        return;

    case 990:
        if (!sequence) {
            if (player->action == 302) {
                if ((!player->sequence && player->frame <= 9) ||
                    (player->sequence == 1 && player->frame <= 11)) {
                    direction = player->direction;
                    position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else if (frame <= 6) {
                    SetFrame(7);
                    return;
                }
            } else if (player->action == 307) {
                if (player->frame <= 13) {
                    direction = player->direction;
                    position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else if (frame <= 6) {
                    SetFrame(7);
                    return;
                }
            } else if (player->action == 322) {
                if (player->frame <= 8) {
                    direction = player->direction;
                    position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else if (frame <= 6) {
                    SetFrame(7);
                    return;
                }
            } else if (player->action == 696) {
                if (player->frame <= 13) {
                    direction = player->direction;
                    position.x = fighter->position.x + direction * fighter->attack_frame->effect_x;
                    position.y = fighter->position.y - fighter->attack_frame->effect_y;
                } else if (frame <= 6) {
                    SetFrame(7);
                    return;
                }
            } else if (frame <= 6) {
                SetFrame(7);
                return;
            }
        }
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
            Retire(*this);
        }
        return;

    case 998:
        if (!sequence) {
            if (player->action > 153 && player->action < 158) {
                GuardPoint(*this, player, 60);
            }
            if (player->action > 149 && player->action < 154) {
                GuardPoint(*this, player, 94);
            }
            if (player->action == 158) {
                GuardPoint(*this, player, 100);
            }
            if (player->action < 150 || player->action > 158) {
                NextSequence();
                fighter->guard_effect_active = 0;
            }
        }
        if (sequence == 1) {
            speed.y -= 0.2f;
            width *= 0.99f;
            scale.y *= 0.99f;
            if (!Fade(*this, 10)) {
                Retire(*this);
                return;
            }
            position.y += speed.y;
        }
        AdvanceLifetime(*this);
        return;

    case 999:
        switch (sequence) {
        case 0:
        case 1:
            player->position.x = position.x;
            if (position.x > 1480 || position.x < -200) {
                Retire(*this);
                return;
            }
            if (sequence >= 1) {
                speed.y -= gravity.y;
            }
            break;
        }
        Move(*this);
        AdvanceLifetime(*this);
        if (EnteredSequence(*this, 1)) {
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
