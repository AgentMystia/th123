#pragma once

#include <map>
#include <string>

typedef std::map<int, std::string> CharacterNames;

extern CharacterNames g_CharacterNames;

// Return the name used in asset paths. The character must have been registered.
const char* CharacterName(int id);

// First case-insensitive match in ID order, or zero if the name is absent.
int FindCharacterId(std::string name);
