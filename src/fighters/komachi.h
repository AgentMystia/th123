#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Komachi : public CharacterEx {
public:
    explicit Komachi(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    int spirit_trigger_time;
};

TH123_SIZE(Komachi, 0x898);
TH123_OFFSET(Komachi, spirit_trigger_time, 0x894);

class KomachiObject : public CharacterObjectEx<Komachi, KomachiObject> {
public:
    virtual void Update();
    virtual void InitializeAction();

    // True when a replacement was spawned. The caller retires the source.
    bool TriggerSpirit();
};

TH123_SIZE(KomachiObject, 0x3ac);
