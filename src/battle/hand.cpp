#include "battle/character.h"
#include "battle/info_manager.h"

void Character::DrawCard() {
    // A missing definition still consumes the id and resets the gauge.
    if (static_cast<char>(hand.size()) < max_cards && deck.pile.size()) {
        card_gauge = 0;
        HandCard card;
        card.id = deck.Draw();
        CardDefinition* data = deck.Find(card.id);
        if (data) {
            card.cost = data->cost;
            if (data->type == CardDefinition::kSkill) {
                card.cost = 1;
            }
            if (data->image) {
                card.sprite.SetTexture(data->image, 0, 0, g_CardWidth, g_CardHeight);
            }
            hand.push_back(card);
            cards = static_cast<char>(hand.size());
        }
    }
}

void Character::ReshuffleHand() {
    int count = hand.size();
    for (int i = 0; i < count; ++i) {
        deck.Return(hand[i].id);
    }
    hand.clear();
    deck.Shuffle();
    for (int i = 0; i < count; ++i) {
        DrawCard();
    }
}

void Character::UseCard(char index, char cost, int duration) {
    if (!cards) {
        return;
    }
    std::deque<HandCard>::iterator it = hand.begin() + index;
    char count;
    if (cost) {
        count = cost - (weather == kCheaperCards) < 1 ? 1 : cost - (weather == kCheaperCards);
    } else {
        count = it->cost - (weather == kCheaperCards) < 1 ?
                1 : it->cost - (weather == kCheaperCards);
    }
    if (it->id >= kFirstSpellCard && duration > 0) {
        cut_in.Start();
    }
    g_InfoManager->card_banners[player_index].Show(it->id, duration);
    used_cards.push_back(it->id);
    for (char i = 0; i < count && it != hand.end(); ++i) {
        it = hand.erase(it);
    }
    cards = static_cast<char>(hand.size());
}

void Character::CycleCard() {
    if (hand.size() > 0) {
        HandCard first = hand.front();
        hand.pop_front();
        hand.push_back(first);
        cards = static_cast<char>(hand.size());
    }
}
