#pragma once

#include "core/vector.h"
#include "layout.h"

class CSpriteEx;

enum { kStageWidth = 1280, kWallMargin = 40, kStepHeight = 5 };

extern unsigned int g_BattleFrame;
extern int g_WeatherId;
extern int g_ForecastId;
extern int g_Difficulty;
extern float g_GroundHeight[kStageWidth];

// Shared by the stage, the battle manager and animated objects.
class Environment {
public:
    void ChangeStage(int stage, int fade_frames);
    void SetBackgroundOffset(float x, float y);
    void SetWeather(int weather);
    void SetForecast(int weather);
    void ActivateWeather(int weather, bool update_sky);

    // Replace an inclusive span of the stage height map. Both endpoints truncate to pixels.
    void SetGroundHeight(float left, float right, float height);
};

class Camera {
public:
    Camera();

    void Apply(CSpriteEx& sprite);
    void Apply(CSpriteEx& sprite, float x_factor, float y_factor);

    void Shake(float amplitude);
    void OverrideX(bool enabled, float x);
    void OverrideY(bool enabled, float y);
    void OverrideScale(bool enabled, float value);
    void Snap();
    // The coordinates are borrowed for subsequent tracking and updates.
    void BindFighters(const float* left_x, const float* left_y,
                      const float* right_x, const float* right_y);
    void Initialize(const float* left_x, const float* left_y,
                    const float* right_x, const float* right_y);
    void Track();
    void Update();

    Vec2 target;
    float target_scale;
    Vec2 offset;
    float scale;
    Vec2 position;
    Vec2 fixed_position;
    float fixed_scale;
    bool lock_x;
    bool lock_y;
    bool lock_scale;
    Vec2 shake;
    Vec2 shake_angle;
    float shake_amplitude;
    const float* fighter_x[2];
    const float* fighter_y[2];
    Vec2 midpoint;
    float left;
    float top;
    float right;
    float bottom;
};

TH123_OFFSET(Camera, offset, 0x0c);
TH123_OFFSET(Camera, scale, 0x14);
TH123_OFFSET(Camera, position, 0x18);
TH123_OFFSET(Camera, shake, 0x30);
TH123_OFFSET(Camera, fighter_x, 0x44);
TH123_OFFSET(Camera, fighter_y, 0x4c);
TH123_OFFSET(Camera, midpoint, 0x54);
TH123_OFFSET(Camera, left, 0x5c);

extern Camera g_Camera;
