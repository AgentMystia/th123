#include "game/character_stage.h"
#include "battle/cards.h"
#include "battle/weather.h"
#include "sound/track_state.h"

CardReader g_CardReader;
std::map<int, signed char> g_CharacterStages;
std::map<int, signed char> g_CharacterTracks;
std::map<int, int> g_WeatherEffects;
std::set<unsigned int> g_QuietTracks;
