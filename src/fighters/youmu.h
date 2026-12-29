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
    bool unknown_8d1;
    short unknown_8d2[4];
    float unknown_8dc[3];
    bool unknown_8e8;
};

TH123_SIZE(Youmu, 0x8ec);
TH123_OFFSET(Youmu, current_pose, 0x890);
TH123_OFFSET(Youmu, poses, 0x8bc);
TH123_OFFSET(Youmu, companion_spawned, 0x8d0);

class YoumuObject : public CharacterObjectEx<Youmu, YoumuObject> {
public:
    // Read a pose from the original fighter, with the newest sample at index zero.
    void ApplyPose(unsigned int index);

    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(YoumuObject, 0x3ac);
