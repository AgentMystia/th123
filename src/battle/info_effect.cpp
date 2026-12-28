#include "battle/info_manager.h"
#include "battle/weather_actions.h"

#include "core/math.h"

void InfoEffectObject::Transform() {
    AnimationObject::Transform();
    float offset = (1 - Cos(g_InfoManager->slide_time * 3)) * 200.0 * slide_direction;
    sprite.Translate(0, offset, 0);
}

void InfoEffectObject::InitializeAction() {
    if (action >= 900) {
        slide_direction = 0;
    } else if (action >= 100) {
        slide_direction = -1;
    } else if (action < 30 && action >= 10) {
        slide_direction = 0;
    } else {
        slide_direction = 1;
    }
    screen_space = true;
    switch (action) {
    case 10:
    case 11:
    case 12:
    case 13:
        scale.x = 2;
        scale.y = 2;
        break;
    case 15:
    case 16:
    case 17:
    case 18:
        scale.x = 0.5f;
        scale.y = 0.5f;
        break;
    case 20:
        channels.alpha = 128;
        break;
    case 22:
        PlayCommonSound(44);
        break;
    case 30:
    case 31:
        channels.alpha = 0;
        break;
    case 32:
        center.x = 20;
        center.y = -33;
        break;
    TH123_WEATHER_CASES(0):
    TH123_WEATHER_CASES(1):
        channels.alpha = 0;
        phase = 0;
        break;
    TH123_WEATHER_CASES(2):
        phase = 0;
        break;
    TH123_WEATHER_CASES(3):
    TH123_WEATHER_CASES(4):
        scale.x = 4;
        scale.y = 4;
        channels.alpha = 0;
        phase = 0;
        break;
    TH123_WEATHER_CASES(5):
        phase = 0;
        channels.alpha = 0;
        scale.x = 5;
        scale.y = 5;
        break;
    case 320:
    case 323:
        channels.alpha = 0;
        break;
    }
}

#undef TH123_WEATHER_CASES
