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

    // Remove a node with both neighbors, retaining a reference to the successor.
    CharacterNames::iterator next = g_CharacterNames.find(15);
    assert(g_CharacterNames.erase(g_CharacterNames.find(9)) == next);
    assert(next->second == "Sanae" && FindCharacterId("alice") == 3);

    // A half-open range drops the allocated string and preserves its upper bound.
    assert(g_CharacterNames.erase(g_CharacterNames.begin(), next) == next);
    assert(g_CharacterNames.size() == 1 && FindCharacterId(name) == 0);
    assert(g_CharacterNames.erase(next, next) == next);
    assert(g_CharacterNames.erase(g_CharacterNames.begin(), g_CharacterNames.end())
           == g_CharacterNames.end());
    assert(g_CharacterNames.empty());

    // Leave a non-empty tree for the registered exit handler.
    g_CharacterNames[5] = name;
    assert(FindCharacterId(name) == 5);
    return 0;
}
