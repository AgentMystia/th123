#include "battle/character.h"
#include "battle/effect_object.h"

#include "background/manager.h"

namespace {

__forceinline void ApplyPose(AnimationObject& object, const FrameData& frame) {
    // Keep both converted origins alive through the whole transform. The
    // sprite is reset after reading them, before applying the facing mirror.
    const float& x = frame.origin_x;
    const float& y = frame.origin_y;
    object.sprite.ResetTransform();
    object.sprite.ScaleX(object.direction);
    object.sprite.ScaleX(object.scale.x, object.direction * (object.center.x + x));
    object.sprite.ScaleY(object.scale.y, y - object.center.y);
    object.sprite.Rotate(object.rotation.x, object.rotation.y, object.direction * object.rotation.z,
                         (object.center.x + x) * object.direction, y - object.center.y, 0);
    object.sprite.Translate(-object.direction * x, -y, 0);
}

} // namespace

void AnimationObject::Transform() {
    ApplyPose(*this, *frame_data);
    if (screen_space) {
        sprite.Translate(position.x, position.y, 0);
    } else {
        sprite.Translate(position.x, -position.y, 0);
        g_Camera.Apply(sprite);
    }
}

void AnimationObject::RenderShadow() {
    if (!shadow) {
        return;
    }
    ApplyPose(*this, *frame_data);
    sprite.Translate(position.x, -position.y - shadow_offset, 0);
    g_BackgroundManager->TransformShadow(sprite);
    g_Camera.Apply(sprite);
    sprite.Draw();
}

void CSelectObject::Transform() {
    const float& x = frame_data->origin_x;
    const float& y = frame_data->origin_y;
    sprite.ResetTransform();
    sprite.Translate(-direction * x, -y, 0);
    sprite.Translate(position.x, position.y, 0);
}

void Character::Transform() {
    ApplyPose(*this, *attack_frame);
    if (hit_stop > 0 && IsHit()) {
        sprite.Translate(position.x + (2 - (hit_stop % 2) * 4), -position.y, 0);
    } else {
        sprite.Translate(position.x, -position.y, 0);
    }
    // Save the world-space pose, before the camera transforms it.
    if (!hit_stop && !opponent->time_stop) {
        trail.Add(sprite, Afterimage::kSubtract);
        if (trail_time <= 0) {
            trail.Pop();
            trail.Pop();
        }
    }
    g_Camera.Apply(sprite);
}
