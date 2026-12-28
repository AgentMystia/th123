#include "effects/stage_weather.h"
#include "background/manager.h"
#include "battle/weather.h"
#include "core/random.h"
#include "core/sound.h"

namespace {

// The retail build inlines these schedules in the weather switch. The frame
// counter is read again after each spawn, including within a single schedule.

__forceinline void Tint(float red, float green, float blue) {
    g_WeatherManager->tint.x = red;
    g_WeatherManager->tint.y = green;
    g_WeatherManager->tint.z = blue;
}

__forceinline void Tint(float value) {
    Tint(value, value, value);
}

// Stage 5 substitutes this sky for ordinary weather. Its blue tint keeps
// the negative zero stored in the original data.
__forceinline void SpecialSky() {
    Tint(-0.5f, -0.5f, -0.0f);
    if (g_StageWeatherFrame == 0) {
        CreateStageEffect(151, 0, 900, 1, -2);
    }
    if (g_StageWeatherFrame % 180 == 0) {
        CreateStageEffect(152, RandomRange(640) + 320.0f, 1980, 1, 1);
    }
    if (g_StageWeatherFrame % 180 == 45) {
        CreateStageEffect(153, RandomRange(640) + 320.0f, 1980, -1, 1);
    }
    if (g_StageWeatherFrame % 180 == 90) {
        CreateStageEffect(154, RandomRange(640) + 320.0f, 1980, 1, 1);
    }
    if (g_StageWeatherFrame % 180 == 135) {
        CreateStageEffect(155, RandomRange(640) + 320.0f, 1980, -1, 1);
    }
}

__forceinline void Rays(short first, unsigned int period) {
    if (g_StageWeatherFrame % period == 0) {
        CreateStageEffect(first, RandomRange(1280), 900, 1, 1);
    }
    if (g_StageWeatherFrame % period == period / 4) {
        CreateStageEffect(first + 1, RandomRange(1280), 900, 1, 1);
    }
    if (g_StageWeatherFrame % period == period / 2) {
        CreateStageEffect(first + 2, RandomRange(1280), 900, 1, 1);
    }
    if (g_StageWeatherFrame % period == period * 3 / 4) {
        CreateStageEffect(first + 3, RandomRange(1280), 900, 1, 1);
    }
}

__forceinline bool OpenArea(short area) {
    return area == 0 || area == 3 || area == 4;
}

__forceinline void StartSound(int id) {
    if (g_StageWeatherFrame == 0) {
        PlaySystemSound(id);
    }
}

__forceinline void ClearSky(short area, short action) {
    Tint(0);
    if (area == 0) {
        if (g_StageWeatherFrame == 0) {
            CreateStageEffect(action, 1280, 900, 1, 1);
        }
        Rays(1, 180);
    }
}

__forceinline void Wind(short action) {
    StartSound(100);
    Tint(0);
    if (g_StageWeatherFrame % 90 == 0) {
        CreateStageEffect(action, -float(RandomRange(480)), 1560, 1, 1);
    }
}

__forceinline void Squall(short action, float tint) {
    StartSound(104);
    Tint(tint);
    if (g_StageWeatherFrame % 20 == 0) {
        CreateStageEffect(action, RandomRange(640) + 556, 2400, 1, 1);
    }
}

__forceinline void Fog(short action) {
    if (g_StageWeatherFrame % 90 == 0) {
        if (RandomRange(100) <= 50) {
            CreateStageEffect(action, RandomRange(1600), -float(RandomRange(40)), 1, 1);
        } else {
            CreateStageEffect(action, RandomRange(1600), RandomRange(40), 1, -1);
        }
    }
}

} // namespace

void UpdateStageWeather(int weather) {
    ++g_StageWeatherFrame;
    if (g_StageWeather != weather) {
        g_StageWeather = weather;
        g_StageWeatherFrame = 0;
    }

    // Stages 17 and 32 share some outdoor effects but suppress others.
    short area = 0;
    switch (static_cast<char>(g_StageId)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 10:
    case 11:
    case 12:
    case 13:
    case 15:
    case 18:
    case 30:
    case 31:
        area = 0;
        break;
    case 5:
        area = 2;
        break;
    case 17:
        area = 3;
        break;
    case 32:
        area = 4;
        break;
    case 4:
    case 6:
    case 14:
    case 16:
    case 33:
    case 34:
    case 35:
        area = 1;
        break;
    }

    switch (weather) {
    case 21:
        Tint(0);
        break;
    case 0:
        if (area == 2) {
            SpecialSky();
        } else {
            ClearSky(area, 5);
        }
        break;
    case 1:
        if (area == 2) {
            SpecialSky();
        } else if (OpenArea(area)) {
            Wind(11);
        }
        break;
    case 2:
        if (area == 2) {
            SpecialSky();
        } else if (area != 0 && area != 3) {
            Tint(0);
        } else {
            Tint(-0.03f);
        }
        break;
    case 3:
        if (area == 2) {
            SpecialSky();
        } else {
            Tint(0);
        }
        break;
    case 4:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Tint(-0.1f);
            StartSound(105);
            if (g_StageWeatherFrame % 4 == 0) {
                CreateStageEffect(41, RandomRange(1280) - 480.0f,
                                  1560.0f - RandomRange(280), 1, 1);
            }
            if (g_StageWeatherFrame % 4 == 2) {
                CreateStageEffect(42, RandomRange(1280) - 480.0f,
                                  1560.0f - RandomRange(280), 1, -1);
            }
        }
        break;
    case 5:
        if (area == 2) {
            SpecialSky();
        } else {
            Tint(0);
        }
        break;
    case 6:
        if (area == 2) {
            SpecialSky();
        } else if (!(area == 0 || g_StageId == 16 || area == 3 || area == 4)) {
            Tint(0);
        } else {
            Tint(0.05f);
            if (g_StageWeatherFrame == 0) {
                CreateStageEffect(61, 640, -150, 1, 1);
            }
            if (g_StageWeatherFrame % 30 == 0) {
                CreateStageEffect(62, RandomRange(1280), RandomRange(480), 1, 1);
            }
            if (g_StageWeatherFrame % 30 == 15) {
                CreateStageEffect(63, RandomRange(1280), RandomRange(480), 1, 1);
            }
        }
        break;
    case 7:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Tint(-0.1f);
            if (g_StageWeatherFrame == 0) {
                CreateStageEffect(151, 0, 900, 1, -2);
            }
            if (g_StageWeatherFrame % 6 == 0) {
                if (RandomRange(100) <= 50) {
                    CreateStageEffect(71, RandomRange(1280), RandomRange(640) + 480.0f, 1, 1);
                } else {
                    CreateStageEffect(71, RandomRange(1280), RandomRange(640) + 480.0f, -1, 1);
                }
            }
            if (g_StageWeatherFrame % 90 == 0) {
                CreateStageEffect(72, RandomRange(1280), RandomRange(640) + 480.0f, 1, 1);
            }
        }
        break;
    case 8:
        if (area == 2) {
            SpecialSky();
        } else if (area == 0) {
            Tint(0);
            if (g_StageWeatherFrame == 0) {
                PlaySystemSound(101);
                CreateStageEffect(81, 0, 860, 1, 1);
                CreateStageEffect(86, 0, 0, 1, -1);
            }
            Rays(82, 240);
        } else if (area == 3 || area == 4) {
            Tint(0);
            if (g_StageWeatherFrame == 0) {
                PlaySystemSound(101);
                CreateStageEffect(81, 0, 860, 1, 1);
            }
        }
        break;
    case 9:
        if (area == 2) {
            SpecialSky();
        } else if (OpenArea(area)) {
            StartSound(100);
            Tint(0);
            if (g_StageWeatherFrame % 3 == 0) {
                if (RandomRange(100) <= 50) {
                    CreateStageEffect(91, RandomRange(1280), RandomRange(320) + 960.0f, 1, 1);
                } else {
                    CreateStageEffect(91, RandomRange(1280), RandomRange(320) + 960.0f, -1, 1);
                }
            }
        }
        break;
    case 16:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Tint(0, 0, -0.15f);
            if (g_StageWeatherFrame == 0) {
                PlaySystemSound(104);
                CreateStageEffect(101, 0, -120, 1, 1);
            }
        }
        break;
    case 10:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Squall(111, -0.1f);
        }
        break;
    case 11:
        if (area == 2) {
            SpecialSky();
        } else if (area != 0) {
            Tint(0);
        } else {
            StartSound(104);
            Tint(0);
            if (g_StageWeatherFrame % 15 == 0) {
                // The unsigned subtraction happens before conversion to float.
                CreateStageEffect(121, -400.0f - RandomRange(128), RandomRange(640) - 180, 1, 1);
            }
        }
        break;
    case 12:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Tint(-0.05f);
            if (g_StageWeatherFrame == 0) {
                CreateStageEffect(131, 0, -240, 1, 1);
            }
            Fog(132);
        }
        break;
    case 13:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Squall(141, -0.2f);
        }
        break;
    case 19:
        if (area == 0 || area == 2 || area == 3) {
            SpecialSky();
        } else if (area == 4) {
            Tint(-0.5f, -0.5f, -0.0f);
        } else {
            Tint(0);
        }
        break;
    case 20:
        Tint(0);
        break;
    case 14:
        if (area == 2) {
            SpecialSky();
        } else {
            ClearSky(area, 185);
        }
        break;
    case 15:
        if (area == 2) {
            SpecialSky();
        } else if (!OpenArea(area)) {
            Tint(0);
        } else {
            Tint(0);
            if (g_StageWeatherFrame == 0) {
                CreateStageEffect(191, 0, -240, 1, 1);
            }
            if (g_StageWeatherFrame % 4 == 0) {
                if (RandomRange(100) <= 50) {
                    CreateStageEffect(193, RandomRange(1600), RandomRange(150), 1, 1);
                } else {
                    CreateStageEffect(194, RandomRange(1600), RandomRange(150), 1, 1);
                }
            }
            Fog(192);
        }
        break;
    case 17:
        if (area == 2) {
            SpecialSky();
        } else {
            Tint(0.05f);
            if (area == 0) {
                if (g_StageWeatherFrame == 0) {
                    CreateStageEffect(206, 640, 1000, 1, 1);
                    CreateStageEffect(205, 640, 1000, 1, 1);
                }
                Rays(201, 180);
            }
        }
        break;
    case 18:
        if (area == 2) {
            SpecialSky();
        } else if (OpenArea(area)) {
            Wind(211);
        }
        break;
    default:
        break;
    }
}
