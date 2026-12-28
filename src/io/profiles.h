#pragma once

// Create either missing default file in profile/, preserving existing files.
void EnsureDefaultProfiles();

// Reload both players, fall back to defaults and refresh the name sprites.
void ReloadPlayerProfiles();

// Read the selected profile names and fall back to the per-player defaults.
void LoadPlayerProfiles();
void SavePlayerSelection();
