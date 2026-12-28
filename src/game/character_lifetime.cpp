#include "game/character_manager.h"

#include "battle/character.h"

#include <objbase.h>
#include <string.h>

CharacterManager* g_CharacterManager;

CharacterManager::CharacterManager() {
    g_CharacterManager = this;
    running = true;
    load_event = CreateEventA(0, FALSE, FALSE, 0);
    release_event = CreateEventA(0, FALSE, FALSE, 0);
    loader.Start(LoadThread, this);
    disposer.Start(ReleaseThread, this);
    disposer.SetPriority(THREAD_PRIORITY_IDLE);
    memset(slots, 0, sizeof(slots));
    memset(active, 0, sizeof(active));
}

CharacterManager::~CharacterManager() {
    running = false;
    SetEvent(load_event);
    SetEvent(release_event);
    loader.Join();
    disposer.Join();
    CloseHandle(load_event);
    CloseHandle(release_event);
    // A worker can exit before its first wait. Drain any remaining objects here.
    while (retired.size()) {
        delete retired.front();
        retired.pop_front();
    }
    for (int i = 0; i < kSlots; ++i) {
        if (slots[i]) {
            delete slots[i];
            slots[i] = 0;
        }
    }
}

DWORD WINAPI CharacterManager::LoadThread(void* data) {
    if (SUCCEEDED(CoInitialize(0))) {
        static_cast<CharacterManager*>(data)->ProcessLoads();
        CoUninitialize();
    }
    return 0;
}

DWORD WINAPI CharacterManager::ReleaseThread(void* data) {
    if (SUCCEEDED(CoInitialize(0))) {
        static_cast<CharacterManager*>(data)->ProcessReleases();
        CoUninitialize();
    }
    return 0;
}

void CharacterManager::ProcessLoads() {
    while (running) {
        WaitForSingleObject(load_event, INFINITE);
        while (!pending.empty()) {
            Create(pending.front().slot, pending.front().player);
            pending.pop_front();
        }
    }
}

void CharacterManager::ProcessReleases() {
    while (running) {
        WaitForSingleObject(release_event, INFINITE);
        while (!retired.empty()) {
            delete retired.front();
            retired.pop_front();
        }
    }
}
