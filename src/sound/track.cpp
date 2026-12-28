#include "sound/track.h"

#include "core/resource_key.h"
#include "core/sound.h"
#include "input/progress.h"
#include "sound/stream.h"
#include "sound/track_state.h"

#include <cstring>

unsigned int CurrentTrackKey() {
    return ResourceKey(g_TrackPath.c_str(), g_TrackPath.size());
}

namespace {

__forceinline void PrepareTrack(const char* path, bool asynchronous) {
    g_TrackPath = path;
    if (g_CurrentTrack)
        g_Streams.FadeOut(g_CurrentTrack, 1000, 0, true);

    g_CurrentTrack = g_Streams.Allocate();
    g_Streams.Open(g_CurrentTrack, path, asynchronous, 1.0f);
    if (g_QuietTracks.find(ResourceKey(path, std::strlen(path))) != g_QuietTracks.end())
        g_Streams.FadeTo(g_CurrentTrack, 0, 0, 0.9f);
}

} // namespace

void CueStageTrack(const char* path) {
    if (path) {
        PrepareTrack(path, false);
        g_GameProgress.MarkTrackHeard(path);
    }
}

void PlayStageTrack(const char* path) {
    if (path) {
        PrepareTrack(path, true);
        g_Streams.Play(g_CurrentTrack, 500);
        g_GameProgress.MarkTrackHeard(path);
    } else {
        g_Streams.Play(g_CurrentTrack, 0);
    }
}

void CrossfadeStageTrack(const char* path, int duration, bool synchronize) {
    g_TrackPath = path;
    g_Streams.FadeOut(g_CurrentTrack, duration, duration / 2, true);
    ResourceHandle next = g_Streams.Allocate();
    g_Streams.Open(next, path, true, 0.0f);
    if (synchronize)
        g_Streams.Sync(next, g_CurrentTrack);
    else
        g_Streams.Play(next, 0);
    g_Streams.FadeTo(next, duration, 1000, 1.0f);
    g_GameProgress.MarkTrackHeard(path);
    g_CurrentTrack = next;
}
