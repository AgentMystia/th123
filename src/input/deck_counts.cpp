#include "input/deck_edit.h"

int CProfileDeckEdit::CountCards(Counts* cards) {
    int total = 0;
    for (Counts::iterator it = cards->begin(); it != cards->end(); ++it) {
        total += it->second;
    }
    return total;
}

void CProfileDeckEdit::ImportDeck(CardDeck* deck, Counts* cards) {
    cards->clear();
    for (CardDeck::iterator it = deck->begin(); it != deck->end(); ++it) {
        Counts::iterator count = cards->find(*it);
        if (count == cards->end()) {
            cards->insert(std::make_pair(*it, 1));
        } else if (count->second < kCopies) {
            ++count->second;
        }
    }
}

void CProfileDeckEdit::SaveDeck(CardDeck* deck, Counts* cards) {
    deck->clear();
    for (Counts::iterator it = cards->begin(); it != cards->end(); ++it) {
        for (int i = 0; i < it->second && i < kCopies; ++i) {
            deck->push_back(it->first);
        }
    }
}
