#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Yuyuko : public CharacterEx {
public:
    explicit Yuyuko(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    enum StateIndex {
        kRingTimer,
        kSecondTimer,
        kRingCount,
        // +0x89c remains unidentified.
        kOrbitLevel = 4,
        kCaptureCount,
        kCaptureTimer,
        kStateCount
    };
    int state[kStateCount];
};

TH123_OFFSET(Yuyuko, state, 0x890);
TH123_SIZE(Yuyuko, 0x8ac);

class YuyukoObject : public CharacterObjectEx<Yuyuko, YuyukoObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(YuyukoObject, 0x3ac);
