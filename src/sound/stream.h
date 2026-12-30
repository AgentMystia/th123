#pragma once

#include "core/handle_manager_ex.h"
#include "core/worker_thread.h"

class BgmBuffer;

// Opening and playing a stream are separate operations. Preparation can run
// either on the caller's thread or on the background loader.
class StreamManager {
public:
    StreamManager() {
        tick = 0;
        wake = 0;
        running = false;
    }
    void Initialize();
    void Shutdown();

    ResourceHandle Allocate();
    bool Open(ResourceHandle stream, const char* path, bool asynchronous, float gain);
    void Play(ResourceHandle stream, int delay);
    void Stop(ResourceHandle stream);
    void SetVolume(float volume);
    void FadeOut(ResourceHandle stream, int duration, int delay, bool release);
    void FadeTo(ResourceHandle stream, int duration, int delay, float gain);
    void Sync(ResourceHandle stream, ResourceHandle other);

    WorkerThread updater;
    WorkerThread loader;
    HANDLE tick;
    HANDLE wake;
    bool running;
    CCriticalSection lock;
    CHandleManagerEx<BgmBuffer> buffers;
    std::list<ResourceHandle> active;
    std::list<ResourceHandle> pending;
    std::list<ResourceHandle> retired;
    float master;
    float gain;
};

TH123_SIZE(StreamManager, 0xb4);
TH123_OFFSET(StreamManager, tick, 0x10);
TH123_OFFSET(StreamManager, wake, 0x14);
TH123_OFFSET(StreamManager, lock, 0x1c);
TH123_OFFSET(StreamManager, buffers, 0x38);
TH123_OFFSET(StreamManager, active, 0x88);
TH123_OFFSET(StreamManager, pending, 0x94);
TH123_OFFSET(StreamManager, retired, 0xa0);
TH123_OFFSET(StreamManager, master, 0xac);
extern StreamManager g_Streams;
