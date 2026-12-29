#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Youmu : public CharacterEx {
public:
    explicit Youmu(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void UpdateState();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    // One sample of the delayed sprite. The oldest sample is discarded after
    // the deque reaches 60 frames.
    struct Pose {
        CharacterFrameData* frame;
        Vec2 position;
        Vec2 center;
        Vec2 scale;
        Vec3 rotation;
        char direction;
        char collision_limit;
    };
    TH123_SIZE(Pose, 0x2c);
    TH123_OFFSET(Pose, collision_limit, 0x29);
    Pose current_pose;
    std::deque<Pose> poses;
    bool companion_spawned;
    bool companion_busy;
    short companion_command;
    short companion_delay;
    // While active, the companion uses the pose recorded ten ticks ago.
    short echo_time;
    short suppress_card_gain;
    // Object 930 records this line for the secondary projectiles.
    Vec2 split_line_origin;
    float split_line_angle;
    bool split_line_active;
};

TH123_SIZE(Youmu, 0x8ec);
TH123_OFFSET(Youmu, current_pose, 0x890);
TH123_OFFSET(Youmu, poses, 0x8bc);
TH123_OFFSET(Youmu, companion_spawned, 0x8d0);
TH123_OFFSET(Youmu, companion_busy, 0x8d1);
TH123_OFFSET(Youmu, companion_command, 0x8d2);
TH123_OFFSET(Youmu, companion_delay, 0x8d4);
TH123_OFFSET(Youmu, echo_time, 0x8d6);
TH123_OFFSET(Youmu, suppress_card_gain, 0x8d8);
TH123_OFFSET(Youmu, split_line_origin, 0x8dc);
TH123_OFFSET(Youmu, split_line_angle, 0x8e4);
TH123_OFFSET(Youmu, split_line_active, 0x8e8);

class YoumuObject : public CharacterObjectEx<Youmu, YoumuObject> {
public:
    // Read a pose from the original fighter, with the newest sample at index zero.
    void ApplyPose(unsigned int index);

    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(YoumuObject, 0x3ac);
