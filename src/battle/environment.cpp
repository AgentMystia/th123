#include "battle/animation.h"

#include "core/sound.h"

void Environment::SetGroundHeight(float left, float right, float height) {
    int first = static_cast<int>(left);
    if (first < 0) {
        first = 0;
    }
    int last = static_cast<int>(right);
    if (last >= kStageWidth) {
        last = kStageWidth - 1;
    }
    for (int i = first; i <= last; ++i) {
        g_GroundHeight[i] = height;
    }
}

void Camera::Apply(CSpriteEx& sprite) {
    sprite.Translate(offset.x, offset.y, 0);
    sprite.ScaleX(scale);
    sprite.ScaleY(scale);
}

void Camera::Apply(CSpriteEx& sprite, float x_factor, float y_factor) {
    sprite.Translate((640 - (shake.x + position.x)) * x_factor + 320 / scale,
                     420 / scale - (shake.y + position.y) * y_factor, 0);
    sprite.ScaleX(scale);
    sprite.ScaleY(scale);
}

void Camera::Shake(float amplitude) {
    shake_amplitude = amplitude;
}

void Camera::OverrideX(bool enabled, float x) {
    fixed_position.x = x;
    lock_x = enabled;
}

void Camera::OverrideY(bool enabled, float y) {
    fixed_position.y = y;
    lock_y = enabled;
}

void Camera::OverrideScale(bool enabled, float value) {
    fixed_scale = value;
    lock_scale = enabled;
}

void Camera::Snap() {
    Track();
    position.x = target.x;
    position.y = target.y;
    scale = target_scale;
    // Vertical tracking depends on the actual zoom.
    Track();
}

void Camera::BindFighters(const float* left_x, const float* left_y,
                          const float* right_x, const float* right_y) {
    fighter_x[0] = left_x;
    fighter_y[0] = left_y;
    fighter_x[1] = right_x;
    fighter_y[1] = right_y;
}

void Camera::Initialize(const float* left_x, const float* left_y,
                        const float* right_x, const float* right_y) {
    shake.x = 0;
    shake.y = 0;
    shake_amplitude = 0;
    shake_angle.x = 0;
    shake_angle.y = 0;
    lock_x = false;
    lock_y = false;
    lock_scale = false;
    BindFighters(left_x, left_y, right_x, right_y);
    scale = 1;
    Snap();
    Update();
}

// The height map is sampled at the nearest column, extending both boundary
// heights beyond the stage. Check X before rounding it to an integer.
float AnimationObject::GroundHeight(float x) {
    if (x <= 0) {
        return g_GroundHeight[0];
    }
    int index = static_cast<int>(x + 0.5);
    if (index >= kStageWidth) {
        return g_GroundHeight[kStageWidth - 1];
    }
    return g_GroundHeight[index];
}

char AnimationObject::WallDirection() {
    if (position.x - kWallMargin <= 0) {
        return 1;
    }
    if (position.x + kWallMargin >= kStageWidth) {
        return -1;
    }
    return 0;
}

bool AnimationObject::StepBlocked(float dx) {
    return position.y + kStepHeight < GroundHeight(position.x + dx);
}

float AnimationObject::GroundHeight() {
    return GroundHeight(position.x);
}

bool AnimationObject::OnGround() {
    return position.y <= GroundHeight();
}

void AnimationObject::PlayCommonSound(unsigned int id) {
    PlaySystemSound(id);
}
