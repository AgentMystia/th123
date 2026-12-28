#pragma once

// Identifier used to look up the current track's label on the battle HUD.
unsigned int CurrentTrackKey();

// Prepare a track synchronously. A null path leaves the current track alone.
void CueStageTrack(const char* path);
void CrossfadeStageTrack(const char* path, int duration, bool synchronize);

void StopStageTrack();
void FadeOutStageTrack(int duration, int delay);
void FadeStageTrack(int duration, int percent);
