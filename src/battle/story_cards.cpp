#include "battle/story_phase.h"
#include "battle/info_manager.h"
#include "input/progress.h"

void Character::RemoveTopCard() {
    if (hand.size() > 0) {
        // The original checks the front iterator before destroying its card.
        hand.front();
        hand.pop_front();
        cards = static_cast<char>(hand.size());
        if (cards && static_cast<unsigned char>(CurrentPhase(*this).type) == 0xff) {
            max_hp = CurrentPhase(*this).story_hp;
        }
    }
}

void Character::ShowStoryCard(int duration) {
    if (cards) {
        if (duration) {
            if (story_duration >= 0) {
                story_time = story_duration;
            }
            GetGameProgress()->RecordStoryCard(opponent->character_id, character_id, hand[0].id);
            cut_in.Start();
        }
        g_InfoManager->card_banners[player_index].Show(hand[0].id, duration);
    }
}

bool Character::CanUseCard(char index) {
    if (cards <= index) {
        return false;
    }
    int cost = hand[index].cost - (weather == kCheaperCards) < 1 ?
               1 : hand[index].cost - (weather == kCheaperCards);
    if (cards >= cost) {
        return true;
    }
    if (cards > 0 && weather == kEndOnCardUse) {
        return true;
    }
    return false;
}

bool Character::NextStoryCard() {
    if (control_mode != kStoryOpponent) {
        return false;
    }
    if (cards <= 0) {
        return false;
    }
    g_InfoManager->card_banners[player_index].Show(hand[0].id, 0);
    if (story_card_captured && hand[0].id < kFirstSpellCard) {
        GetGameProgress()->CompleteStoryCard(opponent->character_id, character_id,
                                             hand[0].id, story_time);
    }
    RemoveTopCard();
    if (cards > 0) {
        max_hp = CurrentPhase(*this).cost;
        if (hand[0].id < kFirstSpellCard) {
            story_duration = CurrentPhase(*this).story_duration;
        } else {
            story_duration = -1;
        }
        story_time = -1;
        story_card_captured = false;
        return true;
    }
    story_duration = -1;
    story_time = -1;
    story_card_captured = false;
    return false;
}

void Character::SpendCardGauge(short amount) {
    if (control_mode == kStoryOpponent) {
        return;
    }
    if (card_gauge < amount) {
        if (cards > 0) {
            card_gauge += kCardCost - amount;
            if (weather == kShortenOnCardLoss) {
                g_WeatherTimer = static_cast<short>(g_WeatherTimer * 3 / 4);
            }
            CreateEffect(160, position.x, position.y + 100, direction, 1);
            RemoveTopCard();
        } else {
            card_gauge = 0;
        }
    } else {
        card_gauge -= amount;
    }
}
