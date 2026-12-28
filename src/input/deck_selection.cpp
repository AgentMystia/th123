#include "input/deck_edit.h"
#include "input/progress.h"

int CProfileDeckEdit::OwnedCopies(unsigned index) {
    GameProgress::CardCounts::const_iterator it =
        GetGameProgress()->character_cards[character].find(entries[index]->first);
    if (it != GetGameProgress()->character_cards[character].end()) {
        return it->second < 999 ? it->second : 999;
    }
    it = GetGameProgress()->system_cards.find(entries[index]->first);
    if (it != GetGameProgress()->system_cards.end()) {
        return it->second < 999 ? it->second : 999;
    }
    return 0;
}

void CProfileDeckEdit::UpdatePreview() {
    if (OwnedCopies(card_cursor.index)) {
        SetPreview(&entries[card_cursor.index]->second);
    } else {
        HidePreview();
    }
}

void CProfileDeckEdit::SelectDeck(int slot) {
    selected = &decks[slot];
    deck_size = static_cast<char>(CountCards(selected));
    SelectCategory(0);
}
