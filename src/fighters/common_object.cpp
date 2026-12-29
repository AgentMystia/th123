#include "fighters/character_object.h"

#include "battle/character.h"
#include "battle/hue.h"
#include "core/math.h"
#include "core/random.h"

#include <cmath>

void CharacterObjectExBase::TransformPolar(float angle, float length, float rotation,
                                           float scale_x, float scale_y) {
    float x = Cos(angle) * length;
    float y = Sin(angle) * length;
    x *= scale_x;
    y *= scale_y;
    const float theta = -rotation;
    const float dx = Cos(theta) * x - Sin(theta) * y;
    const float dy = Cos(theta) * y + Sin(theta) * x;
    transformed_angle = Atan2(dy, dx);
    transformed_length = std::sqrt(x * x + y * y);
}

void CharacterObjectExBase::SetHue(int hue) {
    hue %= 360;
    ApplyHue(channels, hue);
}

void CharacterObjectExBase::UpdateParticles() {
    switch (sequence) {
    case 0:
        if (sequence_time >= parameters[1]) {
            --lifetime;
            return;
        }
        if (sequence_time % 2 == 0) {
            float args[] = { action_values[0] + action_values[1] * sequence_time, 1, 1 };
            Spawn(980, position.x, position.y, direction, layer, args, 3);
        }
        break;
    case 1:
        if (action_data[0] == 0) {
            if (channels.alpha <= 250) {
                channels.alpha += 5;
            } else {
                channels.alpha = 255;
                action_data[0] = 1;
            }
        } else {
            if (channels.alpha >= 4) {
                channels.alpha -= 4;
            } else {
                --lifetime;
                return;
            }
        }
        scale.y = scale.x += 0.0025f;
        rotation.z += 2;
        speed.x *= 0.99f;
        speed.y += 0.01f;
        if (speed.y > 2) {
            speed.y = 2;
        }
        parameters[0] += 3;
        action_values[0] += 0.05f;
        position.x += direction * speed.x;
        position.y += speed.y;
        break;
    }
}

void CharacterObjectExBase::InitializeParticles() {
    if (parameters[2] > 0) {
        SetSequence(static_cast<short>(parameters[2]));
    }
    if (sequence == 0) {
        action_values[0] = static_cast<float>(RandomRange(360));
        action_values[1] = RandomRange(10) * 0.01f;
        action_values[1] += 2;
        action_data[0] = static_cast<short>(position.x - source->position.x);
        action_data[1] = static_cast<short>(position.y - source->position.y);
    }
    if (sequence == 1) {
        SetVelocity(parameters[0], parameters[1]);
        speed.y = 1;
        scale.y = scale.x = RandomRange(5) * 0.01f + 0.2f;
        channels.alpha = 0;
        action_values[0] = 0;
    }
}

void CharacterObjectExBase::TurnTowardOpponent(float offset, float step, float height) {
    float target = -Atan2(opponent->position.y + height - position.y,
                           direction * (opponent->position.x - position.x));
    float difference = target + offset - parameters[0];
    float delta = static_cast<float>(static_cast<int>(difference) % 360);
    if (delta > 180) {
        delta -= 360;
    }
    if (delta < -180) {
        delta += 360;
    }
    if (std::fabs(delta) <= step) {
        parameters[0] = target + offset;
    } else if (delta < 0) {
        parameters[0] -= step;
    } else if (delta > 0) {
        parameters[0] += step;
    }
}

bool CharacterObjectExBase::CheckCancel(int limit) {
    if (collision == kClashWon) {
        ++cancel_count;
        if (limit > 0 && cancel_count >= limit) {
            return true;
        }
        ++collision_limit;
        collision = kNoContact;
    }
    if (collision == kClashLost) {
        collision_limit = 0;
        return true;
    }
    return false;
}

bool CharacterObjectExBase::SpawnOnHit(int mode, int sparks, int smoke) {
    if (mode == 0) {
        if (source->action <= 49 || source->action >= 150) {
            return false;
        }
    } else if (mode == 1) {
        if (source->action <= 70 || source->action >= 150) {
            return false;
        }
    } else {
        return false;
    }
    for (int i = 0; i < sparks; ++i) {
        CreateEffect(200, position.x, position.y, direction, 1);
    }
    for (int i = 0; i < smoke; ++i) {
        CreateEffect(201, position.x, position.y, direction, 1);
    }
    return true;
}

void CharacterObjectExBase::FollowSource(int offset_x, int offset_y) {
    direction = source->direction;
    position.x = source->position.x + source->direction * (speed.x + offset_x);
    position.y = source->position.y + offset_y + speed.y;
}

bool CharacterObjectExBase::IsLanding() {
    return position.y <= GroundHeight() && speed.y < 0;
}

namespace {

__forceinline void RandomizeSprite(CharacterObjectExBase& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.scale.y = object.scale.x = RandomRange(50) * 0.01f + 0.75f;
}

__forceinline void InitializeBurst(CharacterObjectExBase& object) {
    object.SetSequence(static_cast<short>(object.parameters[2]));
    if (object.sequence == 1) {
        object.action_data[0] = 0;
        object.scale.y = object.scale.x = 0;
        for (int i = 0; i < 12; ++i) {
            float args[] = {
                -static_cast<float>(RandomRange(180)), RandomRange(75) * 0.1f + 13, 3
            };
            object.Spawn(1016, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    if (object.sequence == 2) {
        object.channels.alpha = 0;
        object.action_values[0] = static_cast<float>(RandomRange(9)) - 4;
        RandomizeSprite(object);
    }
    if (object.sequence == 3) {
        RandomizeSprite(object);
        object.SetVelocity(object.parameters[0], object.parameters[1]);
    }
}

__forceinline void InitializeCounter(CharacterObjectExBase& object) {
    object.SetSequence(static_cast<short>(object.parameters[2]));
    object.ignore_time_stop = 1;
    object.screen_space = true;
    if (object.source->hp <= 0) {
        --object.lifetime;
        return;
    }
    if (object.sequence == 0) {
        float args[] = { 0, 0, 1 };
        object.Spawn(1203, object.position.x, object.position.y + 10, 1, 3, args, 3);
        args[2] = 3;
        object.Spawn(1203, object.position.x, object.position.y + 10, 1, 3, args, 3);
    }
    if (object.sequence == 1) {
        if (static_cast<CharacterEx*>(object.source)->story_countdown <= 10) {
            object.SetSequence(2);
        }
        if (static_cast<CharacterEx*>(object.source)->story_countdown >= 0) {
            object.SetFrame(static_cast<CharacterEx*>(object.source)->story_countdown / 10);
        }
    }
    if (object.sequence == 3) {
        if (static_cast<CharacterEx*>(object.source)->story_countdown <= 10) {
            object.SetSequence(4);
            object.position.x -= 17;
        }
        if (static_cast<CharacterEx*>(object.source)->story_countdown >= 0) {
            object.SetFrame(static_cast<CharacterEx*>(object.source)->story_countdown % 10);
        }
    }
    if (object.sequence == 6) {
        object.scale.y = object.scale.x = 0.5f;
        object.action_values[0] = 0.25f;
    }
}

} // namespace

void CharacterObjectExBase::InitializeCommonAction() {
    action_values[4] = action_values[3] = action_values[2] =
        action_values[1] = action_values[0] = 0;
    action_data[4] = action_data[3] = action_data[2] = action_data[1] = action_data[0] = 0;
    counter_damage_scale = 1;
    scale.y = scale.x = 1;
    forced_counters = 0;
    collision_limit = 0;
    collision = kNoContact;

    switch (action) {
    case 1002:
        SetSequence(static_cast<short>(parameters[2]));
        ignore_time_stop = 1;
        channels.alpha = 0;
        break;
    case 1006:
        SetSequence(static_cast<short>(parameters[2]));
        if (sequence == 1) {
            collision_limit = 1;
        }
        break;
    case 1007:
        SetSequence(static_cast<short>(parameters[2]));
        if (sequence == 1) {
            rotation.z = static_cast<float>(RandomRange(360));
            collision_limit = 1;
            scale.y = scale.x = RandomRange(20) * 0.01f + 0.9f;
        }
        if (sequence == 2) {
            RandomizeSprite(*this);
        }
        if (sequence == 3) {
            RandomizeSprite(*this);
        }
        break;
    case 1010:
        SetSequence(static_cast<short>(parameters[2]));
        break;
    case 1016:
        InitializeBurst(*this);
        break;
    case 1020:
        SetSequence(static_cast<short>(parameters[2]));
        if (sequence == 7) {
            collision_limit = 1;
        }
        if (sequence == 8) {
            action_values[0] = static_cast<float>(RandomRange(9)) - 4;
            RandomizeSprite(*this);
        }
        break;
    case 1110:
        SetSequence(static_cast<short>(parameters[2]));
        if (sequence == 0) {
            channels.alpha = 0;
            action_data[0] = 0;
        }
        if (sequence == 1) {
            channels.alpha = 0;
            action_values[0] = RandomRange(30) * 0.1f - 1.5f;
            scale.x = RandomRange(10) * 0.1f + 0.5f;
            scale.y = RandomRange(10) * 0.1f + 0.5f;
        }
        break;
    case 1201:
        SetSequence(static_cast<short>(parameters[2]));
        ignore_time_stop = 1;
        screen_space = true;
        if (sequence == 0) {
            float args[] = { 0, 0, 1 };
            Spawn(1201, position.x, position.y, 1, 2, args, 3);
        }
        if (sequence == 2) {
            center.x = static_cast<float>(attack_frame->effect_x);
            center.y = static_cast<float>(attack_frame->effect_y);
        }
        break;
    case 1202:
        SetSequence(static_cast<short>(parameters[2]));
        ignore_time_stop = 1;
        if (sequence == 1) {
            float args[] = { 0, 0, 4 };
            channels.alpha = 0;
            SpawnChild(1202, position.x, position.y, 1, 2, args, 3);
        }
        break;
    case 1203:
        InitializeCounter(*this);
        break;
    case 1250:
    case 1251:
        if (parameters[3] != 0) {
            SetSequence(static_cast<short>(parameters[3]));
        }
        screen_space = true;
        ignore_time_stop = 1;
        channels.alpha = 0;
        break;
    case 1260:
        channels.alpha = 0;
        scale.y = scale.x = RandomRange(50) * 0.01f + 0.75f;
        rotation.y = static_cast<float>(RandomRange(360));
        ignore_time_stop = 1;
        break;
    }
}
