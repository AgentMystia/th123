#include "input/deck_edit.h"

void CProfileDeckEdit::SelectCategory(char choice) {
    // Delay erasure while editing so zeroing a card cannot move the cursor.
    Counts::iterator item = selected->begin();
    while (item != selected->end()) {
        if (item->second == 0) {
            item = selected->erase(item);
        } else {
            ++item;
        }
    }
    if (tabs[category]) {
        tabs[category]->visible = false;
    }

    typedef std::map<int, CardMap::iterator> SortedCards;
    SortedCards ordered;
    entries.clear();
    switch (choice) {
    case kAll:
        for (CardMap::iterator it = system_cards->begin(); it != system_cards->end(); ++it) {
            entries.push_back(it);
        }
        for (CardMap::iterator it = character_cards->begin(); it != character_cards->end(); ++it) {
            entries.push_back(it);
        }
        break;
    case kSystem:
        for (CardMap::iterator it = system_cards->begin(); it != system_cards->end(); ++it) {
            entries.push_back(it);
        }
        break;
    case kSkills:
        for (CardMap::iterator it = character_cards->begin(); it != character_cards->end(); ++it) {
            if (it->second.type == CardDefinition::kSkill) {
                entries.push_back(it);
            }
        }
        break;
    case kSpells:
        for (CardMap::iterator it = character_cards->begin(); it != character_cards->end(); ++it) {
            if (it->second.type == CardDefinition::kSpell) {
                entries.push_back(it);
            }
        }
        break;
    case kCurrentDeck:
        // Skip an empty deck tab in the direction the user was heading.
        if (!deck_size) {
            if (category == kAll) {
                SelectCategory(kSpells);
            } else {
                SelectCategory(kAll);
            }
            return;
        }
        for (CardMap::iterator it = system_cards->begin(); it != system_cards->end(); ++it) {
            if (selected->find(static_cast<short>(it->first)) != selected->end()) {
                entries.push_back(it);
            }
        }
        for (CardMap::iterator it = character_cards->begin(); it != character_cards->end(); ++it) {
            if (selected->find(static_cast<short>(it->first)) != selected->end()) {
                entries.push_back(it);
            }
        }
        break;
    }

    category = choice;
    tab_cursor.index = choice;
    for (Entries::iterator it = entries.begin(); it != entries.end(); ++it) {
        int order = (*it)->second.display_order;
        ordered.insert(std::make_pair(order, *it));
    }
    entries.clear();
    for (SortedCards::iterator it = ordered.begin(); it != ordered.end(); ++it) {
        entries.push_back(it->second);
    }
    if (tabs[category]) {
        tabs[category]->visible = true;
    }
    card_cursor.Bind(g_MenuController, MenuCursor::kVertical, entries.size(), kVisibleRows);
    UpdatePreview();
}
