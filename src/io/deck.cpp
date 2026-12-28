#include "input/profile.h"
#include "core/character_name.h"
#include "io/csv.h"

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck* destination, int character) {
    if (!destination) {
        return 0;
    }

    std::string path = "data/csv/" + std::string(CharacterName(character)) + "/deck.csv";
    Csv csv;
    csv.Load(path.c_str());
    destination->clear();
    for (int i = 0; i < 20; ++i) {
        destination->push_back(static_cast<short>(csv.ReadInt()));
    }
    return destination;
}
