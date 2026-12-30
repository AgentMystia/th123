#include "game/character_stage.h"
#include "battle/weather.h"
#include "sound/track_state.h"

std::map<int, signed char> g_CharacterStages;
std::map<int, signed char> g_CharacterTracks;
std::set<unsigned int> g_QuietTracks;
std::map<int, int> g_WeatherEffects;
