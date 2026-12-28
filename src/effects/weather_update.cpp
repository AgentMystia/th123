#include "battle/effect_object.h"
#include "background/manager.h"
#include "core/math.h"
#include "core/random.h"
#include "effects/stage_weather.h"

namespace {

// Changing weather starts an irreversible fade. A few effects check only for
// area zero. Others exclude areas 1 and 2 explicitly.
__forceinline void CheckWeather(WeatherEffectObject& object, int weather, short area) {
    if (g_StageWeather != weather || area == 1 || area == 2) {
        object.state = 1;
    }
}

__forceinline void CheckOutdoor(WeatherEffectObject& object, int weather, short area) {
    if (g_StageWeather != weather || area != 0) {
        object.state = 1;
    }
}

__forceinline void Tick(WeatherEffectObject& object) {
    if (object.Advance()) {
        --object.lifetime;
    }
}

// Exactly one step of alpha leaves the object alive at zero until its next update.
__forceinline bool FadeOut(WeatherEffectObject& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        return true;
    } else {
        --object.lifetime;
        return false;
    }
}

__forceinline void FadeIn(WeatherEffectObject& object, int step, int cap = 255) {
    if (object.channels.alpha <= cap - step) {
        object.channels.alpha += step;
    } else {
        object.channels.alpha = cap;
    }
}

__forceinline bool Transition(WeatherEffectObject& object, int in, int out, int cap = 255) {
    if (object.state == 1) {
        return FadeOut(object, out);
    }
    FadeIn(object, in, cap);
    return true;
}

__forceinline bool Pulse(WeatherEffectObject& object) {
    if (object.state == 1) {
        return FadeOut(object, 20);
    }
    object.channels.alpha = static_cast<unsigned char>(Sin(object.sequence_time) * 255.0f);
    return true;
}

// The fourth ray moves before its animation advances. The other three move after.
__forceinline void UpdateRay(WeatherEffectObject& object, short area, int weather,
                             int direction, bool move_first = false) {
    if (weather == 8) {
        CheckWeather(object, weather, area);
    } else {
        CheckOutdoor(object, weather, area);
    }
    if (!Pulse(object)) {
        return;
    }
    if (!move_first) {
        Tick(object);
    }
    object.position.x += direction;
    if (move_first) {
        Tick(object);
    }
    if (object.sequence_time >= 180) {
        --object.lifetime;
    }
}

// Drifting particles fade on age or height even while the weather is active.
__forceinline void Drift(WeatherEffectObject& object, short area, int weather,
                         int speed, int grow_time, int in, int out) {
    CheckWeather(object, weather, area);
    if (object.state == 1 && !FadeOut(object, 20)) {
        return;
    }
    Tick(object);
    if (weather == 1 || weather == 18) {
        object.position.y += Sin(-100) * speed;
        object.position.x += Cos(-100) * speed;
    } else if (weather == 9) {
        object.position.y += Sin(-object.rotation.z) * speed;
        object.position.x += Cos(-object.rotation.z) * speed * object.direction;
    } else {
        object.position.y += Sin(-object.rotation.z - 90.0f) * speed;
        object.position.x += Cos(-object.rotation.z - 90.0f) * speed;
    }
    if (object.sequence_time <= grow_time) {
        if (object.channels.alpha < 255 - in) {
            object.channels.alpha += in;
        } else {
            object.channels.alpha = 255;
        }
    }
    if (object.sequence_time >= 180 || object.position.y < 480.0f) {
        if (object.channels.alpha > out) {
            object.channels.alpha -= out;
        } else {
            --object.lifetime;
        }
    }
}

__forceinline void Bounce(WeatherEffectObject& object, float rebound) {
    object.frame = 1;
    object.frame_time = 0;
    object.speed.x *= 0.5f;
    object.speed.y = -object.speed.y * rebound;
}

__forceinline void UpdateDrop(WeatherEffectObject& object, short area, bool near_layer) {
    CheckWeather(object, 4, area);
    if (object.state == 1 && !FadeOut(object, 20)) {
        return;
    }
    if (object.frame == 0) {
        // A floor hit skips the random check. Each contact changes the frame
        // immediately, without advancing the clock or moving the drop.
        if (object.position.y + object.speed.y <= (near_layer ? 0.0f : -100.0f)) {
            Bounce(object, 0.15f);
            return;
        }
        if ((near_layer ? object.position.y < 50.0f : object.position.y <= 0)
            && RandomRange(100) <= 30) {
            Bounce(object, near_layer ? 0.15f : 0.25f);
            return;
        }
    }
    if (object.frame == 1) {
        object.speed.y -= near_layer ? 0.5f : 0.75f;
        if (!FadeOut(object, 10)) {
            return;
        }
    }
    object.position.y += object.speed.y;
    object.position.x += object.speed.x;
    Tick(object);
}

// Only the weather 6 texture advances its animation along with the UV offset.
__forceinline void Scroll(WeatherEffectObject& object, short area, int weather,
                          int fade, float step) {
    CheckWeather(object, weather, area);
    if (Transition(object, 3, fade, 128)) {
        object.phase += step;
        object.SetUV(object.phase, 0);
        if (weather == 6) {
            Tick(object);
        }
    }
}

__forceinline bool Dissolve(WeatherEffectObject& object, int time, int cap) {
    if (object.state == 1 || object.sequence_time > time) {
        return FadeOut(object, 3);
    }
    FadeIn(object, 3, cap);
    return true;
}

__forceinline void Slide(WeatherEffectObject& object, short area, int weather,
                         float step, int cap) {
    CheckWeather(object, weather, area);
    if (Dissolve(object, 180, cap)) {
        object.position.x += step;
        Tick(object);
    }
}

__forceinline void MoveAndTick(WeatherEffectObject& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y;
    Tick(object);
}

__forceinline void UpdateFlake(WeatherEffectObject& object, short area, float sway) {
    CheckWeather(object, 7, area);
    if (!Dissolve(object, 240, 255)) {
        return;
    }
    if (object.position.y < -200.0f) {
        --object.lifetime;
        return;
    }
    object.speed.x += Sin(object.sequence_time * 4) * sway;
    MoveAndTick(object);
}

// Stage 5 can keep this layer visible outside weather 19. The area 4 check
// is present even though this update only classifies stages into areas 0 to 2.
__forceinline void CheckSky(WeatherEffectObject& object, short area) {
    if ((g_StageWeather != 19 && g_StageId != 5)
        || (g_StageWeather == 21 && g_StageId == 5) || g_StageWeather == 20 || area == 4) {
        object.state = 1;
    }
}

__forceinline void GrowRay(WeatherEffectObject& object, short area, bool move_first) {
    CheckSky(object, area);
    if (!Pulse(object)) {
        return;
    }
    if (!move_first) {
        Tick(object);
    }
    object.rotation.z += object.phase;
    object.scale.y += 0.01f;
    if (move_first) {
        Tick(object);
    }
    if (object.sequence_time >= 180) {
        --object.lifetime;
    }
}

} // namespace

void WeatherEffectObject::Update() {
    const int& weather = g_StageWeather;
    // This per-stage classification differs from the one used for spawning.
    short area = 0;
    switch (static_cast<char>(g_StageId)) {
    case 0: area = 0; break;
    case 1: area = 0; break;
    case 2: area = 0; break;
    case 3: area = 0; break;
    case 4: area = 1; break;
    case 5: area = 2; break;
    case 6: area = 1; break;
    case 10: area = 0; break;
    case 11: area = 0; break;
    case 12: area = 0; break;
    case 13: area = 0; break;
    case 14: area = 1; break;
    case 15: area = 0; break;
    case 16: area = 1; break;
    case 17: area = 0; break;
    case 18: area = 0; break;
    }

    switch (action) {
    case 1: UpdateRay(*this, area, 0, -1); break;
    case 2: UpdateRay(*this, area, 0, 1); break;
    case 3: UpdateRay(*this, area, 0, -1); break;
    case 4: UpdateRay(*this, area, 0, 1, true); break;
    case 5:
        if (weather != 0 || area != 0) {
            state = 1;
        }
        if (Transition(*this, 20, 20)) {
            Advance();
        }
        break;
    case 11: Drift(*this, area, 1, 6, 60, 5, 10); break;
    case 41: UpdateDrop(*this, area, false); break;
    case 42: UpdateDrop(*this, area, true); break;
    case 61: Scroll(*this, area, 6, 10, 0.25f); break;
    case 62:
    case 63: Slide(*this, area, 6, -0.6f, 128); break;
    case 71: UpdateFlake(*this, area, 0.02f); break;
    case 72:
        rotation.z += 1.0f;
        UpdateFlake(*this, area, 0.05f);
        break;
    case 81:
        CheckWeather(*this, 8, area);
        if (Transition(*this, 3, 20)) {
            Tick(*this);
        }
        break;
    case 82: UpdateRay(*this, area, 8, -1); break;
    case 83: UpdateRay(*this, area, 8, 1); break;
    case 84: UpdateRay(*this, area, 8, -1); break;
    case 85: UpdateRay(*this, area, 8, 1, true); break;
    case 86:
        CheckWeather(*this, 8, area);
        Transition(*this, 20, 20);
        break;
    case 91: Drift(*this, area, 9, 60, 20, 15, 25); break;
    case 101: Scroll(*this, area, 16, 20, 0.5f); break;
    case 111: Drift(*this, area, 10, 40, 20, 15, 25); break;
    case 121:
        SetVelocity(-10, 100);
        if (position.x > 1880.0f) {
            --lifetime;
            return;
        }
        position.x += speed.x;
        position.y += speed.y;
        break;
    case 131: Scroll(*this, area, 12, 20, -0.5f); break;
    case 132: Slide(*this, area, 12, -0.8f, 255); break;
    case 141: Drift(*this, area, 13, 60, 20, 15, 25); break;
    case 151:
        if (initial_weather != weather) {
            state = 1;
        } else {
            CheckSky(*this, area);
        }
        if (Transition(*this, 3, 20)) {
            Tick(*this);
        }
        break;
    case 152: GrowRay(*this, area, false); break;
    case 153: GrowRay(*this, area, false); break;
    case 154: GrowRay(*this, area, false); break;
    case 155: GrowRay(*this, area, true); break;
    case 170:
        if (FadeOut(*this, 3)) {
            Tick(*this);
        }
        break;
    case 185:
        if (weather != 14 || area != 0) {
            state = 1;
        }
        if (Transition(*this, 20, 20)) {
            Advance();
        }
        break;
    case 191: Scroll(*this, area, 15, 20, 2.5f); break;
    case 192: Slide(*this, area, 15, 3.5f, 192); break;
    case 193:
        rotation.z = -Atan2(speed.y, speed.x);
        CheckWeather(*this, 15, area);
        if (state == 1 || sequence_time > 50) {
            if (!FadeOut(*this, 6)) {
                return;
            }
        } else {
            FadeIn(*this, 5);
        }
        MoveAndTick(*this);
        break;
    case 194:
        CheckWeather(*this, 15, area);
        rotation.z += 2.0f;
        if (state == 1 || sequence_time > 50) {
            if (!FadeOut(*this, 6)) {
                return;
            }
        } else {
            scale.y = scale.x *= 0.99f;
            FadeIn(*this, 5);
        }
        MoveAndTick(*this);
        break;
    case 201: UpdateRay(*this, area, 17, -1); break;
    case 202: UpdateRay(*this, area, 17, 1); break;
    case 203: UpdateRay(*this, area, 17, -1); break;
    case 204: UpdateRay(*this, area, 17, 1, true); break;
    case 205:
        CheckOutdoor(*this, 17, area);
        rotation.z += 0.2f;
        Transition(*this, 20, 20);
        break;
    case 206:
        CheckOutdoor(*this, 17, area);
        rotation.z -= 0.2f;
        Transition(*this, 20, 20);
        break;
    case 211: Drift(*this, area, 18, 6, 60, 5, 10); break;
    }
}
