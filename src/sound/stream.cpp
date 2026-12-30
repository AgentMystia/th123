#include "sound/stream.h"

#include "core/handle_manager_ex_impl.h"
#include "sound/gain.h"
#include "sound/stream_buffer.h"

// The original inlines the Win32 calls for streams. Keep object slots on
// the shared allocation path while selecting the direct guard for this type.
template <> struct SlotLock<BgmBuffer> {
    typedef NativeSectionGuard Guard;
    static void Enter(CCriticalSection& lock) { Guard::Enter(lock); }
    static void Leave(CCriticalSection& lock) { Guard::Leave(lock); }
};

// Keep VC8 from assuming that the worker's 8-byte stack alignment also
// applies at these entries. Both helpers disappear into the queue operations.
#pragma optimize("g", off)
static __forceinline bool LoadStream(BgmBuffer& buffer) {
    return buffer.Load();
}

static __forceinline bool UpdateStream(BgmBuffer& buffer) {
    return buffer.Update();
}
#pragma optimize("", on)

void UpdateStreams();
void LoadStreams();

DWORD WINAPI StreamUpdateThread(void*) {
    if (SUCCEEDED(CoInitialize(0))) {
        UpdateStreams();
        CoUninitialize();
    }
    return 0;
}

DWORD WINAPI StreamLoadThread(void*) {
    if (SUCCEEDED(CoInitialize(0))) {
        LoadStreams();
        CoUninitialize();
    }
    return 0;
}

void StreamManager::Initialize() {
    running = true;
    tick = CreateEventA(0, FALSE, FALSE, 0);
    wake = CreateEventA(0, FALSE, FALSE, 0);
    SetThreadPriority(updater.Launch(StreamUpdateThread, 0), THREAD_PRIORITY_TIME_CRITICAL);
    loader.Launch(StreamLoadThread, 0);
    master = gain = 1.0f;
}

void StreamManager::Shutdown() {
    running = false;
    if (wake)
        SetEvent(wake);
    updater.Join();
    loader.Join();
    if (tick) {
        CloseHandle(tick);
        tick = 0;
    }
    if (wake) {
        CloseHandle(wake);
        wake = 0;
    }
    // No worker may still own a slot when the three queues are drained.
    typedef std::list<ResourceHandle>::iterator Iterator;
    for (Iterator it = active.begin(); it != active.end(); ++it)
        buffers.Free(*it);
    for (Iterator it = pending.begin(); it != pending.end(); ++it)
        buffers.Free(*it);
    for (Iterator it = retired.begin(); it != retired.end(); ++it)
        buffers.Free(*it);
    active.clear();
    pending.clear();
    retired.clear();
}

ResourceHandle StreamManager::Allocate() {
    ResourceHandle result;
    buffers.Allocate(&result);
    return result;
}

bool StreamManager::Open(ResourceHandle stream, const char* path, bool asynchronous, float gain) {
    BgmBuffer* buffer = buffers.Lookup(stream);
    if (buffer) {
        buffer->Prepare(path, master * this->gain, gain);
        if (asynchronous) {
            // The newest request is read first when several cues overlap.
            pending.push_front(stream);
            SetEvent(wake);
        } else if (LoadStream(*buffer)) {
            EnterCriticalSection(&lock.section);
            active.push_back(stream);
            LeaveCriticalSection(&lock.section);
        } else {
            retired.push_back(stream);
            SetEvent(wake);
        }
    }
    // Completion and failure are reported through the queues.
    return true;
}

void StreamManager::Play(ResourceHandle stream, int delay) {
    EnterCriticalSection(&lock.section);
    BgmBuffer* buffer = buffers.Lookup(stream);
    if (buffer) {
        buffer->state = BgmBuffer::kPlaying;
        if (delay)
            buffer->play_time = timeGetTime() + delay;
        else if (buffer->loaded) {
            buffer->play_time = 0;
            buffer->output.PlayLooping();
        } else {
            buffer->play_time = timeGetTime();
        }
    }
    LeaveCriticalSection(&lock.section);
}

void StreamManager::Stop(ResourceHandle stream) {
    EnterCriticalSection(&lock.section);
    BgmBuffer* buffer = buffers.Lookup(stream);
    if (buffer) {
        buffer->state = BgmBuffer::kStopped;
        if (buffer->loaded)
            buffer->output.Stop();
    }
    LeaveCriticalSection(&lock.section);
}

void StreamManager::FadeOut(ResourceHandle stream, int duration, int delay, bool release) {
    EnterCriticalSection(&lock.section);
    BgmBuffer* buffer = buffers.Lookup(stream);
    if (buffer)
        buffer->Fade(duration, delay, 0.0f, release);
    LeaveCriticalSection(&lock.section);
}

void StreamManager::FadeTo(ResourceHandle stream, int duration, int delay, float gain) {
    EnterCriticalSection(&lock.section);
    BgmBuffer* buffer = buffers.Lookup(stream);
    if (buffer)
        buffer->Fade(duration, delay, gain, false);
    LeaveCriticalSection(&lock.section);
}

void StreamManager::Sync(ResourceHandle stream, ResourceHandle other) {
    EnterCriticalSection(&lock.section);
    BgmBuffer* first = buffers.Lookup(stream);
    BgmBuffer* second = buffers.Lookup(other);
    if (first && second)
        first->Sync(second);
    LeaveCriticalSection(&lock.section);
}

void StreamManager::SetVolume(float volume) {
    const __declspec(align(8)) float requested = volume;
    if (requested < 0.0f) {
        master = 0.0f;
    } else if (requested > 1.0f) {
        master = 1.0f;
    } else {
        master = requested;
    }
    EnterCriticalSection(&lock.section);
    for (std::list<ResourceHandle>::iterator it = active.begin(); it != active.end(); ++it) {
        BgmBuffer* buffer = buffers.Lookup(*it);
        if (buffer) {
            buffer->master = master * gain;
            if (buffer->loaded) {
                float combined = buffer->master * buffer->level;
                buffer->output.SetVolume(BufferVolume(combined));
            }
        }
    }
    LeaveCriticalSection(&lock.section);
}

void UpdateStreams() {
    while (g_Streams.running) {
        WaitForSingleObject(g_Streams.tick, 16);
        EnterCriticalSection(&g_Streams.lock.section);
        std::list<ResourceHandle>::iterator it = g_Streams.active.begin();
        while (it != g_Streams.active.end()) {
            BgmBuffer* buffer = g_Streams.buffers.Lookup(*it);
            if (buffer && UpdateStream(*buffer)) {
                g_Streams.retired.push_back(*it);
                it = g_Streams.active.erase(it);
                SetEvent(g_Streams.wake);
            } else {
                ++it;
            }
        }
        LeaveCriticalSection(&g_Streams.lock.section);
    }
}

void LoadStreams() {
    StreamManager& streams = g_Streams;
    while (streams.running) {
        WaitForSingleObject(streams.wake, INFINITE);
        while (!streams.pending.empty()) {
            WaitForSingleObject(streams.wake, 1);
            BgmBuffer* buffer = streams.buffers.Lookup(streams.pending.front());
            if (buffer) {
                if (LoadStream(*buffer)) {
                    EnterCriticalSection(&streams.lock.section);
                    streams.active.push_back(streams.pending.front());
                    LeaveCriticalSection(&streams.lock.section);
                } else {
                    streams.retired.push_back(streams.pending.front());
                }
            }
            streams.pending.pop_front();
        }
        while (!streams.retired.empty()) {
            WaitForSingleObject(streams.wake, 1);
            streams.buffers.Free(streams.retired.front());
            streams.retired.pop_front();
        }
    }
}
