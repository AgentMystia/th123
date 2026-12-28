#pragma once

// Audio settings take integer percentages for both volume controls.
void SetTrackVolume(int percent);
void SetSoundVolume(int percent);

// The scale starts as a rounded single-precision percentage before the
// double-precision multiply. One hundred percent maps to a gain of 0.75.
inline float MasterVolume(int percent) {
    return static_cast<float>(percent * static_cast<double>(0.01f) * 0.75);
}
