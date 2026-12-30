#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Alice : public CharacterEx {
public:
    explicit Alice(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    enum DollCount { kStored, kPlaced };
    short doll_counts[4];
    short orbit_angle;
    short wave_doll_count;
    float doll_x[4];
    float doll_y[4];
    bool release_doll;
    bool advance_doll[4];
};

TH123_SIZE(Alice, 0x8c4);
TH123_OFFSET(Alice, doll_counts, 0x890);
TH123_OFFSET(Alice, orbit_angle, 0x898);
TH123_OFFSET(Alice, doll_x, 0x89c);
TH123_OFFSET(Alice, doll_y, 0x8ac);
TH123_OFFSET(Alice, release_doll, 0x8bc);
TH123_OFFSET(Alice, advance_doll, 0x8bd);

class AliceObject : public CharacterObjectEx<Alice, AliceObject> {
public:
    virtual void Update();
    virtual void InitializeAction();

    short doll_slot;
    unsigned char unknown_3ae[2];

protected:
    bool UpdateThread(short last_sequence);
    bool ReturnToOwner();
};

TH123_SIZE(AliceObject, 0x3b0);
TH123_OFFSET(AliceObject, doll_slot, 0x3ac);
