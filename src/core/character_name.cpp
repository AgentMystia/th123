#include "core/character_name.h"
#include <cstring>

CharacterNames g_CharacterNames;

const char* CharacterName(int id) {
    return g_CharacterNames.find(id)->second.c_str();
}

int FindCharacterId(std::string name) {
    for (CharacterNames::iterator it = g_CharacterNames.begin();
         it != g_CharacterNames.end(); ++it) {
        if (_stricmp(it->second.c_str(), name.c_str()) == 0)
            return it->first;
    }
    return 0;
}
