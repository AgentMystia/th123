#pragma once

// Play a short, numbered interface or battle sound effect.
void PlaySystemSound(unsigned int id);

// Request a stage track. A null name resumes the current track.
void PlayStageTrack(const char* path);
