#pragma once

#include <map>

extern std::map<int, signed char> g_CharacterStages;
extern std::map<int, signed char> g_CharacterTracks;
signed char CharacterStage(int character);
signed char CharacterTrack(int character);
