#include "battle/character.h"
#include "battle/effect_object.h"
#include "battle/environment.h"
#include "battle/weather.h"
#include "battle/weather_actions.h"
#include "core/math.h"
#include "game/mode.h"

namespace {

__forceinline void AdvanceOnce(InfoEffectObject& effect) {
    if (effect.Advance()) {
        --effect.lifetime;
    }
}

__forceinline void UpdateMessage(InfoEffectObject& effect, float threshold, int hold) {
    if (effect.scale.x <= threshold) {
        effect.scale.x += 0.2f;
        effect.scale.y += 0.2f;
    } else {
        effect.scale.x += 0.001f;
        effect.scale.y += 0.001f;
    }
    if (effect.sequence_time >= hold) {
        effect.scale.x += 0.5f;
        effect.scale.y += 0.5f;
        if (effect.channels.alpha >= 15) {
            effect.channels.alpha -= 15;
        } else {
            --effect.lifetime;
            return;
        }
    }
    AdvanceOnce(effect);
}

__forceinline void Brighten(InfoEffectObject& effect) {
    if (effect.channels.alpha < 245) {
        effect.channels.alpha += 10;
    } else {
        effect.channels.alpha = 255;
    }
}

// A few weather types use the sky currently on screen and suppress the title
// in mode zero. Other types check the gameplay weather directly.
__forceinline void UpdateWeatherBase(InfoEffectObject& effect, int id, int weather,
                                     bool use_visible_weather) {
    if (!effect.sequence_time) {
        effect.CreateHudEffect(id + 3, effect.position.x, effect.position.y - 10, 1, 1);
        if (use_visible_weather) {
            if (g_VisibleWeather == weather && g_WeatherId != Character::kNoWeather && GameMode()) {
                effect.CreateHudEffect(id + 5, 320, 120, 1, 1);
            }
        } else if (g_WeatherId == weather) {
            effect.CreateHudEffect(id + 5, 320, 120, 1, 1);
        }
    }
    if (!effect.phase) {
        Brighten(effect);
        if (effect.sequence_time % 60 == 0) {
            effect.CreateHudEffect(id + 1, effect.position.x, effect.position.y, 1, 2);
        }
    } else if (effect.channels.alpha > 10) {
        effect.channels.alpha -= 10;
    } else {
        --effect.lifetime;
        return;
    }
    if (g_VisibleWeather != weather) {
        effect.phase = 1;
    }
    AdvanceOnce(effect);
}

__forceinline void Settle(InfoEffectObject& effect) {
    effect.scale.x -= 0.1f;
    if (effect.scale.x < 1) {
        effect.scale.x = 1;
    }
    effect.scale.y = effect.scale.x;
}

// A change starts a one-way fade, even if the same weather soon returns.
__forceinline void UpdateWeatherMark(InfoEffectObject& effect, const int& current, int weather) {
    Settle(effect);
    if (!effect.phase) {
        Brighten(effect);
    } else if (effect.channels.alpha > 20) {
        effect.channels.alpha -= 20;
    } else {
        --effect.lifetime;
        return;
    }
    if (current != weather) {
        effect.phase = 1;
    }
    AdvanceOnce(effect);
}

// Unlike the marks above, these effects can brighten again mid-fade.
__forceinline void FollowWeather(InfoEffectObject& effect, const int& current, int weather) {
    if (current == weather) {
        Brighten(effect);
    } else if (effect.channels.alpha > 20) {
        effect.channels.alpha -= 20;
    } else {
        --effect.lifetime;
        return;
    }
    AdvanceOnce(effect);
}

__forceinline void UpdateWeatherTitle(InfoEffectObject& effect, int weather) {
    if (!effect.phase) {
        effect.scale.y = effect.scale.x -= 0.25f;
        if (effect.scale.x <= 1) {
            if (effect.channels.alpha <= 240) {
                effect.channels.alpha += 15;
            } else {
                effect.channels.alpha = 255;
            }
            effect.scale.x = 1;
            effect.scale.y = 1;
            effect.phase = 1;
        }
    } else {
        effect.phase += 1;
        if (effect.phase >= 90) {
            effect.scale.y *= 0.95f;
            effect.scale.x += 0.1f;
            if (effect.channels.alpha > 15) {
                effect.channels.alpha -= 15;
            } else {
                --effect.lifetime;
                return;
            }
        }
    }
    FollowWeather(effect, g_VisibleWeather, weather);
}

} // namespace

// Each group has distinct switch targets. The first slot drives the icons,
// slots 3 and 4 follow the active weather and forecast, and slot 5 is the title.
#define WEATHER_MARKS(base, weather, visible)                   \
    case base:                                                  \
        UpdateWeatherBase(*this, base, weather, visible);       \
        return;                                                 \
    case base + 3:                                              \
        UpdateWeatherMark(*this, g_VisibleWeather, weather);    \
        return;                                                 \
    case base + 4:                                              \
        UpdateWeatherMark(*this, g_ForecastId, weather);        \
        return

#define WEATHER_BLOCK(base, weather, visible)                   \
    WEATHER_MARKS(base, weather, visible);                      \
    case base + 5:                                              \
        UpdateWeatherTitle(*this, weather);                     \
        return

void InfoEffectObject::Update() {
    switch (action) {
    case 1:
        scale.x += 0.2f;
        scale.y += 0.2f;
        AdvanceOnce(*this);
        return;
    case 32:
    case 33:
        AdvanceOnce(*this);
        return;
    case 2:
        if (!sequence_time) {
            PlayCommonSound(47);
        }
        AdvanceOnce(*this);
        return;
    case 10:
    case 11:
    case 12:
    case 13:
        if (!sequence_time) {
            CreateHudEffect(20, position.x, position.y, 1, 1);
        }
        if (sequence_time < 15) {
            scale.y = scale.x = Cos(sequence_time * 6.0f) + 1;
        } else {
            scale.x -= 0.001f;
            scale.y -= 0.001f;
            if (sequence_time == 90) {
                CreateHudEffect(15, position.x, position.y, 1, 1);
                CreateHudEffect(21, position.x, position.y, 1, 1);
                --lifetime;
                return;
            }
        }
        AdvanceOnce(*this);
        return;
    case 15:
        // The round countdown creates this cue at tick 90.
        if (sequence_time == 30) {
            SetFightReady(1);
        }
        UpdateMessage(*this, 1.5f, 30);
        return;
    case 16:
        if (!sequence_time) {
            CreateHudEffect(22, position.x, position.y, 1, 1);
            PlayCommonSound(44);
        }
        UpdateMessage(*this, 1.5f, 60);
        return;
    case 17:
        if (!sequence_time) {
            CreateHudEffect(22, position.x, position.y, 1, 1);
        }
        UpdateMessage(*this, 2, 120);
        return;
    case 18:
        if (!sequence_time) {
            CreateHudEffect(22, position.x, position.y, 1, 1);
        }
        UpdateMessage(*this, 1.5f, 60);
        return;
    case 20:
        scale.x += 0.001f;
        scale.y += 0.001f;
        if (sequence_time == 90) {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 21:
    case 22:
        scale.x += 0.3f;
        scale.y += 0.3f;
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 30:
    case 31:
        channels.alpha = static_cast<unsigned char>(127 - Cos(sequence_time * 12.0f) * 127);
        ++sequence_time;
        return;
    TH123_WEATHER_CASES(1):
        channels.alpha =
            static_cast<unsigned char>(Sin(static_cast<float>(sequence_time * 3)) * 255);
        scale.y = scale.x += 0.01f;
        if (sequence_time >= 60) {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    TH123_WEATHER_CASES(2):
        if (channels.alpha > 10) {
            channels.alpha -= 10;
        } else {
            --lifetime;
            return;
        }
        if (sequence_time >= 30) {
            sequence_time = 30;
        }
        scale.y = scale.x = Sin(static_cast<float>(sequence_time * 3)) * 20 + 1;
        AdvanceOnce(*this);
        return;
    WEATHER_BLOCK(100, 0, true);
    WEATHER_BLOCK(110, 1, false);
    WEATHER_BLOCK(120, 2, false);
    WEATHER_BLOCK(130, 3, false);
    WEATHER_BLOCK(140, 4, false);
    WEATHER_BLOCK(150, 5, false);
    WEATHER_BLOCK(160, 6, false);
    WEATHER_BLOCK(170, 7, false);
    WEATHER_BLOCK(180, 8, false);
    WEATHER_BLOCK(190, 9, false);
    WEATHER_MARKS(200, 16, false);
    WEATHER_BLOCK(210, 10, true);
    WEATHER_BLOCK(220, 11, false);
    WEATHER_BLOCK(230, 12, false);
    WEATHER_BLOCK(240, 13, false);
    WEATHER_BLOCK(250, 14, false);
    WEATHER_BLOCK(260, 15, false);
    WEATHER_MARKS(270, 16, false);
    // These two groups use the same title update.
    case 205:
    case 275:
        UpdateWeatherTitle(*this, 16);
        return;
    WEATHER_BLOCK(280, 17, false);
    WEATHER_BLOCK(290, 18, false);
    WEATHER_BLOCK(300, 19, true);
    // Group 310 follows the current weather directly and has no title.
    case 310:
        if (!sequence_time) {
            CreateHudEffect(313, position.x, position.y - 10, 1, 1);
        }
        if (g_VisibleWeather == 20) {
            Brighten(*this);
            if (sequence_time % 60 == 0) {
                CreateHudEffect(311, position.x, position.y, 1, 2);
            }
        } else if (channels.alpha > 10) {
            channels.alpha -= 10;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 313:
        Settle(*this);
        FollowWeather(*this, g_VisibleWeather, 20);
        return;
    case 314:
        Settle(*this);
        FollowWeather(*this, g_ForecastId, 20);
        return;
    case 320:
        if (!sequence_time) {
            CreateHudEffect(323, position.x, position.y - 10, 1, 1);
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 323:
        if (g_VisibleWeather == Character::kNoWeather && g_ForecastId == Character::kNoWeather) {
            if (channels.alpha < 240) {
                channels.alpha += 15;
            } else {
                channels.alpha = 255;
            }
        } else if (channels.alpha > 20) {
            channels.alpha -= 20;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 394:
        Settle(*this);
        FollowWeather(*this, g_ForecastId, Character::kNoWeather);
        return;
    // Track labels slide in over thirty ticks and start fading after tick 150.
    case 900: case 901: case 902: case 903: case 904: case 905: case 906: case 907: case 908:
    case 909: case 910: case 911: case 912: case 913: case 914: case 915: case 916: case 917:
    case 918: case 919: case 920: case 921: case 922:
    case 930: case 931: case 932: case 933: case 934: case 935:
    case 940: case 941: case 942: case 943:
        if (frame_time > 150) {
            unsigned char& alpha = channels.alpha;
            alpha -= 5;
            if (!alpha) {
                --lifetime;
            }
        }
        if (frame_time < 30) {
            position.x = (1 - Sin(frame_time * 3.0f)) * 480 + 640;
        }
        AdvanceOnce(*this);
        return;
    }
}

#undef TH123_WEATHER_CASES
#undef WEATHER_BLOCK
#undef WEATHER_MARKS
