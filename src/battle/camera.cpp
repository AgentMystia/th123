#include "battle/environment.h"
#include "core/math.h"

#include <cmath>

// The process-wide camera starts in zero-initialized storage. Initialize
// installs the viewport and tracking targets at the start of a battle.
Camera::Camera() {}

void Camera::Track() {
    // Leave room between each fighter and the screen edge. Weight the
    // vertical separation by 1.5 when calculating the zoom.
    float dx = std::fabs(*fighter_x[0] - *fighter_x[1]) + 80;
    float dy = std::fabs(*fighter_y[0] - *fighter_y[1]);
    if (dy < 0) {
        dy = 0;
    }
    if (dx < 640) {
        dx = 640;
    }
    float distance = std::sqrt(dx * dx + dy * dy * 1.5f * 1.5f);
    // The original sets a provisional scale before the division. With finite
    // positions the horizontal minimum above already keeps distance positive.
    if (distance <= 0) {
        target_scale = 1;
    }
    target_scale = 640 / distance;
    if (lock_scale) {
        target_scale = fixed_scale;
    }
    if (target_scale < 0.5f) {
        target_scale = 0.5f;
    }

    if (lock_x) {
        target.x = fixed_position.x;
    } else {
        target.x = (*fighter_x[0] + *fighter_x[1]) * 0.5f;
    }
    if (target.x > 960) {
        target.x = 960;
    }
    if (target.x < 640 / target_scale * 0.5f) {
        target.x = 640 / target_scale * 0.5f;
    }

    // Vertical tracking fades to zero at minimum zoom.
    float factor = (scale - 0.5f) * 2;
    if (lock_y) {
        target.y = -fixed_position.y * factor;
        if (target.y < factor * -420) {
            target.y = factor * -420;
        }
    } else {
        float lower = *fighter_y[0] < *fighter_y[1] ? *fighter_y[0] : *fighter_y[1];
        target.y = -std::fabs(*fighter_y[0] - *fighter_y[1]) * 0.2f * factor;
        if (lower > 270) {
            target.y = -lower * factor;
        }
        if (target.y < factor * -420) {
            target.y = factor * -420;
        }
    }

    midpoint.x = (*fighter_x[0] + *fighter_x[1]) * 0.5f;
    midpoint.y = (*fighter_y[0] + *fighter_y[1]) * 0.5f;
}

void Camera::Update() {
    // Move a fraction of the remaining distance plus a small fixed step.
    // Every axis clamps at the target to avoid overshooting.
    if (scale > target_scale) {
        scale -= (scale - target_scale) / 5 + 0.002f;
        if (scale < target_scale) {
            scale = target_scale;
        }
    } else if (scale < target_scale) {
        scale -= (scale - target_scale) / 80 - 0.002f;
        if (scale > target_scale) {
            scale = target_scale;
        }
    }
    if (scale < 0.5f) {
        scale = 0.5f;
    }

    if (position.x < target.x) {
        position.x -= (position.x - target.x) / 30 - 5;
        if (position.x > target.x) {
            position.x = target.x;
        }
    } else {
        position.x -= (position.x - target.x) / 30 + 5;
        if (position.x < target.x) {
            position.x = target.x;
        }
    }
    if (position.x > kStageWidth - 640 / scale * 0.5f) {
        position.x = kStageWidth - 640 / scale * 0.5f;
    }
    if (position.x < 640 / scale * 0.5f) {
        position.x = 640 / scale * 0.5f;
    }

    float factor = (scale - 0.5f) * 2;
    if (lock_y) {
        if (position.y < target.y) {
            position.y -= (position.y - target.y) / 10 - 1;
            if (position.y > target.y) {
                position.y = target.y;
            }
        } else {
            position.y -= (position.y - target.y) / 10 + 1;
            if (position.y < target.y) {
                position.y = target.y;
            }
        }
    } else if (position.y < target.y) {
        position.y -= (position.y - target.y) / 20 - 1;
        if (position.y > target.y) {
            position.y = target.y;
        }
    } else {
        float lower = *fighter_y[0] < *fighter_y[1] ? *fighter_y[0] : *fighter_y[1];
        if (lower > 270) {
            position.y -= (position.y - target.y) / 10 + 1;
            if (position.y < target.y) {
                position.y = target.y;
            }
        } else {
            position.y -= (position.y - target.y) / 30 + 1;
            if (position.y < target.y) {
                position.y = target.y;
            }
        }
    }
    if (position.y < factor * -420) {
        position.y = factor * -420;
    } else if (position.y > 0) {
        position.y = 0;
    }

    // The two shake axes advance at different angular velocities.
    if (shake_amplitude >= 1) {
        shake.x = Cos(shake_angle.x) * shake_amplitude;
        shake.y = Sin(shake_angle.y) * shake_amplitude;
        shake_angle.x += 83;
        if (shake_angle.x >= 360) {
            shake_angle.x -= 360;
        }
        shake_angle.y += 107;
        if (shake_angle.y >= 360) {
            shake_angle.y -= 360;
        }
        shake_amplitude *= 0.95f;
        if (shake_amplitude < 1) {
            shake_amplitude = 0;
            shake.x = 0;
            shake.y = 0;
        }
    }

    offset.x = 320 / scale - (shake.x + position.x);
    offset.y = 420 / scale - (shake.y + position.y);
    left = -offset.x;
    right = 640 / scale - offset.x;
    top = offset.y;
    bottom = offset.y - 480 / scale;
}
