#include "core/resource_key.h"
#include "core/sound.h"
#include "game/state.h"
#include "input/progress.h"
#include "sound/stream.h"
#include "sound/settings.h"
#include "sound/track.h"
#include "sound/track_state.h"

#include <assert.h>
#include <string.h>

GameProgress g_GameProgress;
StreamManager g_Streams;
ResourceHandle g_CurrentTrack;
std::string g_TrackPath;
std::set<unsigned int> g_QuietTracks;

// Observe the requests at the streaming boundary. No audio file is opened.
template<> CHandleManagerEx<BgmBuffer>::~CHandleManagerEx() {
    assert(entries.empty());
}

namespace {

enum Request { kAllocate, kOpen, kPlay, kFadeOut, kFadeTo, kSync, kStop, kVolume };

struct Event {
    Request kind;
    unsigned int stream;
    int duration;
    int delay;
    float gain;
};

Event events[8];
int count;
unsigned int next_id = 1;

void Record(Request kind, ResourceHandle id, int duration = 0, int delay = 0, float gain = 0) {
    assert(count < 8);
    Event event = {kind, id.value, duration, delay, gain};
    events[count++] = event;
}

void Check(int i, Request kind, unsigned int id, int duration = 0, int delay = 0, float gain = 0) {
    assert(i < count && events[i].kind == kind && events[i].stream == id);
    assert(events[i].duration == duration && events[i].delay == delay && events[i].gain == gain);
}

bool asynchronous;
unsigned int sync_source;

void TestCueAndResume() {
    const char path[] = "sample/test-a.bin";
    unsigned int key = ResourceKey(path, strlen(path));
    g_QuietTracks.insert(key);
    CueStageTrack(0);
    assert(!count && !g_CurrentTrack && !CurrentTrackKey());
    CueStageTrack(path);
    assert(count == 3 && g_CurrentTrack == 1 && !asynchronous);
    Check(0, kAllocate, 1);
    Check(1, kOpen, 1, 0, 0, 1.0f);
    Check(2, kFadeTo, 1, 0, 0, 0.9f);
    assert(g_TrackPath == path && CurrentTrackKey() == key);
    assert(g_GameProgress.heard_tracks.count(key) == 1);

    count = 0;
    PlayStageTrack(0);
    assert(count == 1 && g_TrackPath == path && g_CurrentTrack == 1);
    Check(0, kPlay, 1);

    count = 0;
    PlayStageTrack("SAMPLE/TEST-A.BIN");
    assert(count == 5 && g_CurrentTrack == 2 && asynchronous);
    Check(0, kFadeOut, 1, 1000);
    Check(1, kAllocate, 2);
    Check(2, kOpen, 2, 0, 0, 1.0f);
    Check(3, kFadeTo, 2, 0, 0, 0.9f);
    Check(4, kPlay, 2, 0, 500);
    assert(CurrentTrackKey() == key && g_GameProgress.heard_tracks.size() == 1);
}

void TestTransition() {
    count = 0;
    CrossfadeStageTrack("test-b", 701, true);
    assert(count == 5 && g_CurrentTrack == 3 && asynchronous && sync_source == 2);
    Check(0, kFadeOut, 2, 701, 350);
    Check(1, kAllocate, 3);
    Check(2, kOpen, 3);
    Check(3, kSync, 3);
    Check(4, kFadeTo, 3, 701, 1000, 1.0f);
    assert(g_GameProgress.heard_tracks.count(CurrentTrackKey()) == 1);

    // Updating the name and issuing playback requests do not depend on
    // whether this session may change the saved list of heard tracks.
    SetReplayMode(2);
    count = 0;
    CrossfadeStageTrack("test-c", 1000, false);
    assert(count == 5 && g_CurrentTrack == 4);
    Check(0, kFadeOut, 3, 1000, 500);
    Check(3, kPlay, 4);
    Check(4, kFadeTo, 4, 1000, 1000, 1.0f);
    assert(!g_GameProgress.heard_tracks.count(CurrentTrackKey()));
    SetReplayMode(0);

    int token;
    g_Network = reinterpret_cast<CNetworkBase*>(&token);
    count = 0;
    PlayStageTrack("test-d");
    assert(count == 4 && g_CurrentTrack == 5);
    Check(3, kPlay, 5, 0, 500);
    assert(!g_GameProgress.heard_tracks.count(CurrentTrackKey()));
    g_Network = 0;
    assert(g_GameProgress.heard_tracks.size() == 2);
}

void TestVolumeControls() {
    count = 0;
    ResourceHandle id = g_CurrentTrack;
    assert(id);
    StopStageTrack();
    Check(0, kStop, id);
    assert(g_CurrentTrack == id);

    FadeStageTrack(350, 56);
    Check(1, kFadeTo, id, 350, 0, 0.56f);
    SetTrackVolume(100);
    Check(2, kVolume, 0, 0, 0, 0.75f);
    SetTrackVolume(0);
    Check(3, kVolume, 0);
    FadeOutStageTrack(200, 75);
    Check(4, kFadeOut, id, 200, 75);
    assert(!g_CurrentTrack && count == 5);
}

} // namespace

ResourceHandle StreamManager::Allocate() {
    ResourceHandle id(next_id++);
    Record(kAllocate, id);
    return id;
}

bool StreamManager::Open(ResourceHandle id, const char* path, bool deferred, float gain) {
    assert(g_TrackPath == path);
    asynchronous = deferred;
    Record(kOpen, id, 0, 0, gain);
    return true;
}

void StreamManager::Play(ResourceHandle id, int delay) {
    Record(kPlay, id, 0, delay);
}

void StreamManager::Stop(ResourceHandle id) {
    Record(kStop, id);
}

void StreamManager::SetVolume(float gain) {
    Record(kVolume, 0, 0, 0, gain);
}

void StreamManager::FadeOut(ResourceHandle id, int duration, int delay, bool release) {
    assert(release);
    Record(kFadeOut, id, duration, delay);
}

void StreamManager::FadeTo(ResourceHandle id, int duration, int delay, float gain) {
    Record(kFadeTo, id, duration, delay, gain);
}

void StreamManager::Sync(ResourceHandle id, ResourceHandle other) {
    assert(g_CurrentTrack.value == other.value);
    sync_source = other;
    Record(kSync, id);
}

int main() {
    TestCueAndResume();
    TestTransition();
    TestVolumeControls();
    return 0;
}
