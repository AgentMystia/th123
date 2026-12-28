#include "sound/settings.h"
#include "sound/stream.h"
#include "sound/track.h"
#include "sound/track_state.h"

void StopStageTrack() {
    g_Streams.Stop(g_CurrentTrack);
}

void FadeOutStageTrack(int duration, int delay) {
    g_Streams.FadeOut(g_CurrentTrack, duration, delay, true);
    g_CurrentTrack = 0;
}

void FadeStageTrack(int duration, int percent) {
    g_Streams.FadeTo(g_CurrentTrack, duration, 0, static_cast<float>(percent / 100.0));
}

void SetTrackVolume(int percent) {
    g_Streams.SetVolume(MasterVolume(percent));
}
