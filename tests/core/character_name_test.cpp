#include "core/character_name.h"

#include <assert.h>
#include <cstring>

int main() {
    assert(g_CharacterNames.empty() && FindCharacterId("missing") == 0);
    g_CharacterNames[9] = "Alice";
    g_CharacterNames[3] = "aLICE";
    g_CharacterNames[15] = "Sanae";

    assert(FindCharacterId("ALICE") == 3);
    assert(FindCharacterId("sanae") == 15);
    assert(FindCharacterId("Sana") == 0 && FindCharacterId("Alice ") == 0);
    assert(!std::strcmp(CharacterName(9), "Alice"));

    const std::string name(40, 'A');
    g_CharacterNames[5] = name;
    assert(FindCharacterId(std::string(40, 'a')) == 5);
    assert(FindCharacterId(name) == 5 && g_CharacterNames[5] == name);
    assert(g_CharacterNames.size() == 4);
    return 0;
}
