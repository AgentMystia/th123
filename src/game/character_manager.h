#pragma once

#include "core/worker_thread.h"

#include <list>
#include <vector>

class Character;
struct PlayerInfo;

class CharacterManager {
public:
    enum { kSlots = 4, kOpponentReserve = 2 };

    CharacterManager();
    ~CharacterManager();

    // Get, IsActive, Swap and Activate expect valid slot indices.
    Character* Get(unsigned int slot) const;
    bool IsActive(unsigned int slot) const;
    // Swap preserves the current draw order until the next roster rebuild.
    void Swap(unsigned int first, unsigned int second);
    bool Activate(unsigned int slot);
    void Release(unsigned int slot);
    void Reset();
    // For asynchronous loads the caller keeps player alive until Create finishes.
    void Load(unsigned int slot, PlayerInfo* player, bool async);

    void Update();
    void AdvanceFrame();
    void DrawShadows();
    void DrawObjects(char layer);
    void DrawCharacters();
    void DrawTrails();
    void DrawCutIns();

    struct Request {
        unsigned int slot;
        PlayerInfo* player;
    };
    // Only active slots enter the roster. A released character leaves it before
    // the disposer takes ownership through the retired list.
    std::list<Request> pending;
    bool running;
    WorkerThread loader;
    WorkerThread disposer;
    HANDLE load_event;
    HANDLE release_event;
    Character* slots[kSlots];
    bool active[kSlots];
    std::vector<Character*> roster;
    std::list<Character*> retired;

private:
    CharacterManager(const CharacterManager&);
    CharacterManager& operator=(const CharacterManager&);

    static DWORD WINAPI LoadThread(void* data);
    static DWORD WINAPI ReleaseThread(void* data);
    void ProcessLoads();
    void ProcessReleases();
    void Create(unsigned int slot, PlayerInfo* player);
    void RebuildRoster();
};

TH123_SIZE(CharacterManager, 0x58);
TH123_OFFSET(CharacterManager, loader, 0x10);
TH123_OFFSET(CharacterManager, load_event, 0x20);
TH123_OFFSET(CharacterManager, slots, 0x28);
TH123_OFFSET(CharacterManager, active, 0x38);
TH123_OFFSET(CharacterManager, roster, 0x3c);
TH123_OFFSET(CharacterManager, retired, 0x4c);

extern CharacterManager* g_CharacterManager;
