#include "battle/animation.h"

#include "core/math.h"
#include "core/random.h"

void AnimationObjectBase::Reset() {
    center.x = center.y = 0;
    render_mode = kNormal;
    color = 0xffffffff;
    scale.x = scale.y = 1.0f;
    rotation.x = rotation.y = rotation.z = 0;
}

void AnimationObjectBase::SetVelocity(float degrees, float magnitude) {
    speed.x = Cos(degrees) * magnitude;
    speed.y = -Sin(degrees) * magnitude;
}

int AnimationObjectBase::RandomBetween(int low, int high) {
    return low + RandomRange(high - low);
}
