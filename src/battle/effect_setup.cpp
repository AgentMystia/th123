#include "battle/effect_object.h"
#include "core/math.h"
#include "core/random.h"

namespace {

// Effects use both the remainder and quotient forms of angle selection.
// The same random word produces a different angle in each form.
__forceinline float RandomAngle() {
    return static_cast<float>(RandomU32() % 360);
}

__forceinline float RandomDirection() {
    return static_cast<float>(RandomRange(360));
}

} // namespace

void EffectObject::InitializeAction() {
    // Keep the per-action entries. VC8 gives several otherwise identical cases
    // their own switch targets and combines the common tail of others.
    switch (action) {
    case 51:
        scale.y = scale.x = 2;
        break;
    case 53:
        rotation.z = RandomAngle();
        break;
    case 54:
        rotation.z = RandomAngle();
        break;
    case 59:
        rotation.z = 90;
        break;
    case 62:
        scale.y = scale.x = 0.1f;
        break;
    case 64:
        rotation.z = RandomAngle();
        break;
    case 65:
        rotation.z = RandomAngle();
        break;
    case 66:
        rotation.z = RandomAngle();
        break;
    case 67:
        rotation.z = RandomAngle();
        break;
    case 68:
        rotation.z = RandomAngle();
        break;
    case 69:
        rotation.z = RandomAngle();
        break;
    case 101:
        scale.y = scale.x = RandomU32() % 200 * 0.01f + 0.1f;
        speed.x = static_cast<float>(RandomU32() % 60) - 30;
        speed.y = static_cast<float>(RandomU32() % 60) - 30;
        break;
    case 102:
    case 103: {
        scale.x = RandomU32() % 1400 * 0.01f + 2;
        scale.y = RandomU32() % 300 * 0.01f + 1;
        float angle = RandomAngle();
        float magnitude = static_cast<float>(RandomU32() % 20) + 5;
        speed.x = Cos(angle) * magnitude;
        speed.y = Sin(angle) * magnitude;
        rotation.z = -angle;
        break;
    }
    case 112:
        parameters[0] = scale.y = scale.x = 3;
        parameters[1] = 0;
        rotation.z = RandomDirection();
        break;
    case 137:
        parameters[0] = scale.y = scale.x = 1;
        parameters[1] = 0;
        rotation.z = RandomDirection();
        break;
    case 125:
        // This effect follows a specific action of the owning object.
        if (owner->action == 214 && (owner->sequence == 1 || owner->sequence == 2)) {
            rotation.z = owner->rotation.z;
        }
        if (owner->action == 214 && (owner->sequence == 3 || owner->sequence == 4)) {
            rotation.z = owner->rotation.z + 180;
        }
        break;
    case 135:
        rotation.x = 80;
        break;
    case 136:
        // Round each random increment to single precision before adding the base scale.
        scale.x = static_cast<float>(RandomRange(15) * 0.1f) + 0.5f;
        scale.y = static_cast<float>(RandomRange(10) * 0.1f) + 1;
        channels.alpha = 0;
        break;
    case 138:
        rotation.z = RandomDirection();
        scale.y = scale.x = 2;
        break;
    case 140:
        parameters[0] = 1;
        rotation.z = RandomDirection();
        rotation.x = static_cast<float>(RandomRange(140)) - 70;
        rotation.y = static_cast<float>(RandomRange(140)) - 70;
        break;
    case 142:
        parameters[0] = 1;
        break;
    case 150:
    case 152:
    case 154:
        parameters[0] = 0;
        break;
    case 151:
    case 153:
    case 155:
        parameters[0] = 0;
        channels.alpha = 0;
        break;
    case 160:
        // The spent card creates two effects of each variant and a single effect 165.
        rotation.z = RandomDirection();
        speed.y = RandomRange(30) * 0.1f + 6;
        speed.x = RandomRange(50) * 0.1f + 10;
        CreateEffect(162, position.x, position.y, direction, 1);
        CreateEffect(162, position.x, position.y, direction, 1);
        CreateEffect(163, position.x, position.y, direction, 1);
        CreateEffect(163, position.x, position.y, direction, 1);
        CreateEffect(164, position.x, position.y, direction, 1);
        CreateEffect(164, position.x, position.y, direction, 1);
        CreateEffect(165, position.x, position.y, direction, 1);
        PlayCommonSound(58);
        break;
    case 161:
        rotation.z = RandomDirection();
        speed.y = 0;
        break;
    case 162:
    case 163:
    case 164:
        rotation.z = RandomDirection();
        scale.x = RandomRange(60) * 0.01f + 0.7f;
        parameters[0] = static_cast<float>(RandomRange(6)) + 4;
        parameters[1] = 7 - static_cast<float>(RandomRange(14));
        scale.y = scale.x;
        speed.y = RandomRange(120) * 0.1f + 2;
        speed.x = RandomRange(300) * 0.1f + 20;
        break;
    case 165:
        rotation.z = RandomDirection();
        break;
    case 200:
        rotation.z = RandomDirection();
        break;
    case 201:
        rotation.z = RandomDirection();
        break;
    case 202:
        scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
        rotation.z = RandomDirection();
        break;
    case 302:
        rotation.z = 80 - static_cast<float>(RandomRange(25));
        speed.x = Cos(rotation.z) * 60;
        speed.y = Sin(rotation.z) * -60;
        break;
    case 303:
        rotation.z = 80 - static_cast<float>(RandomRange(25));
        speed.x = Cos(rotation.z) * 50;
        speed.y = Sin(rotation.z) * -50;
        break;
    case 304:
        rotation.z = static_cast<float>(RandomRange(15)) + 30;
        channels.alpha = 0;
        break;
    case 300:
        channels.alpha = 0;
        rotation.z = 10;
        break;
    case 301:
    case 306:
    case 307:
    case 308:
    case 309:
        channels.alpha = 0;
        rotation.z = 10;
        break;
    }
}
