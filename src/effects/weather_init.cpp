#include "battle/effect_object.h"
#include "core/math.h"
#include "core/random.h"
#include "effects/stage_weather.h"

static __forceinline void RandomizeStretch(WeatherEffectObject& object) {
    object.channels.alpha = 0;
    object.scale.x = RandomRange(100) * 0.01f + 1.0f;
    object.scale.y = RandomRange(100) * 0.01f + 1.0f;
    object.state = 0;
}

static __forceinline void StartDrift(WeatherEffectObject& object) {
    object.channels.alpha = 0;
    object.state = 0;
    object.speed.x = -12.5f - RandomRange(50) * 0.1f;
    object.speed.y = RandomRange(100) * 0.1f - 5.0f;
    object.scale.y = object.scale.x = RandomRange(10) * 0.1f + 0.5f;
}

void WeatherEffectObject::InitializeAction() {
    phase = 0;
    unknown_17c = 0;
    state = 0;
    initial_weather = 0;

    switch (action) {
    case 41:
        rotation.z = 80.0f - RandomRange(25);
        speed.x = Cos(rotation.z) * 60.0f;
        speed.y = Sin(rotation.z) * -60.0f;
        break;
    case 42:
        rotation.z = 80.0f - RandomRange(25);
        speed.x = Cos(rotation.z) * 50.0f;
        speed.y = Sin(rotation.z) * -50.0f;
        break;
    case 61:
        channels.alpha = 0;
        state = 0;
        if (position.y >= 480.0f) {
            rotation.z = 180;
        }
        break;
    case 62:
    case 63:
        RandomizeStretch(*this);
        break;
    // Round the random velocity component before applying the bias.
    case 71:
        channels.alpha = 0;
        state = 0;
        speed.x = float(RandomRange(40) * 0.1f) - 2.0;
        speed.y = -2.0 - float(RandomRange(150) * 0.01f);
        scale.y = scale.x = RandomRange(75) * 0.01f + 0.25f;
        break;
    case 72:
        channels.alpha = 0;
        state = 0;
        speed.x = float(RandomRange(40) * 0.1f) - 2.0;
        speed.y = -3.0 - float(RandomRange(200) * 0.01f);
        scale.y = scale.x = RandomRange(100) * 0.01f + 0.5f;
        break;
    case 81:
        state = 0;
        // Fall through.
    case 205:
    case 206:
        channels.alpha = 0;
        break;
    case 86:
        state = 0;
        break;
    case 91:
        state = 0;
        rotation.z = 95.0f - RandomRange(10);
        channels.alpha = 0;
        scale.y = scale.x = RandomRange(100) * 0.01f + 1.0f;
        break;
    case 101:
        scale.x = 1.5f;
        channels.alpha = 0;
        state = 0;
        break;
    case 111:
        rotation.z = RandomRange(15) + 30.0f;
        channels.alpha = 0;
        break;
    case 121:
        scale.y = scale.x = RandomRange(100) * 0.01f + 1.0f;
        rotation.z = -10;
        break;
    case 131:
    case 191:
        channels.alpha = 0;
        state = 0;
        break;
    case 132:
    case 133:
        RandomizeStretch(*this);
        break;
    case 141:
        rotation.z = RandomRange(15) + 30.0f;
        channels.alpha = 0;
        break;
    case 151:
        channels.alpha = 0;
        scale.y = 2;
        initial_weather = g_StageWeather;
        break;
    case 152:
    case 153:
    case 154:
    case 155:
        rotation.z = RandomRange(50) - 25.0f;
        channels.alpha = 0;
        phase = RandomRange(10) * 0.01f;
        break;
    case 170:
        scale.x = 3;
        scale.y = 1.5f;
        break;
    case 192:
        RandomizeStretch(*this);
        break;
    case 193:
        StartDrift(*this);
        break;
    case 194:
        StartDrift(*this);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 11:
    case 82:
    case 83:
    case 84:
    case 85:
    case 201:
    case 202:
    case 203:
    case 204:
    case 211:
        channels.alpha = 0;
        rotation.z = 10;
        break;
    }
}
