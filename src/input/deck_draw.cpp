#include "input/deck_edit.h"
#include "graphics/renderer.h"

// Both the thumbnail grid and the copy-count digit widen the signed byte to an int.
static inline int DisplayCount(CProfileDeckEdit::Counts::iterator item) {
    return item->second;
}

void CProfileDeckEdit::Draw() {
    CSprite card;
    list_anchor->offset.y = (card_cursor.index - card_cursor.first) * 16.0f;
    count_number->visible = deck_size != BattleDeck::kDeckSize;
    full_number->visible = !count_number->visible;
    portrait->Draw(-64.0f, 0.0f);
    if (choosing_deck) {
        DrawMenuCursor(32.0f, 114.0f, 384.0f);
    } else {
        DrawMenuCursor(list_anchor->position.x + 8.0f,
                       list_anchor->position.y + list_anchor->offset.y, 384.0f);
    }
    DrawProfile(profile, 0.0f, 0.0f);
    faces.Draw(246.0f, 106.0f, deck_cursor.index, 0);

    float left = layout[1]->position.x + 304.0f - 128.0f;
    float top = layout[1]->position.y + 64.0f + 2.0f;

    // Expand the per-ID counts into a ten-column grid in card-ID order.
    int index = 0;
    int remaining = 0;
    Counts::iterator current;
    current = selected->begin();
    while ((current != selected->end() || remaining > 0) && index < kMaxVisible) {
        if (!remaining) {
            remaining = DisplayCount(current);
            if (remaining) {
                card.SetTexture(catalog.Find(current->first)->image, 0, 0,
                                g_CardWidth, g_CardHeight);
                card.SetScale(0.5f, 0.5f);
            }
            ++current;
            if (!remaining) {
                continue;
            }
        }
        float x = static_cast<float>(index % 10) * (g_CardWidth / 2 + 4) + left;
        float y = static_cast<float>(index / 10) * (g_CardHeight / 2 + 6) + top + 128.0f + 2.0f;
        if (index >= 33) {
            card.SetColor(((kMaxVisible - 1 - index) * 40u << 24) | 0xffffff);
        }
        card.Draw(x, y);
        ++index;
        --remaining;
    }
    design.Draw();

    // VC8 validates the system catalog before walking the combined list.
    system_cards->begin();

    for (int i = 0; i < kVisibleRows; ++i) {
        if (card_cursor.first + i >= static_cast<int>(entries.size())) {
            break;
        }
        float x = list_anchor->position.x + 16.0f;
        float y = 16.0f * i + list_anchor->position.y;
        int owned = OwnedCopies(card_cursor.first + i);
        if (owned) {
            card.SetTexture(entries[card_cursor.first + i]->second.text, 0,
                            entries[card_cursor.first + i]->second.text_y, 300, 16);
            float scale = min(1.0f, 189.0f /
                             (entries[card_cursor.first + i]->second.name.size() * 7.0f));
            g_Renderer.SetFilterMode(kFilterLinear);
            card.SetScale(scale, 1.0f);
            card.Draw(x, y);
            g_Renderer.SetFilterMode(kFilterPoint);
        } else {
            card.SetTexture(digits_texture, 0, 160, 160, 16);
            card.SetScale(1.0f, 1.0f);
            card.Draw(x, y);
        }

        int copies = 0;
        Counts::iterator found;
        found = selected->find(static_cast<short>(entries[card_cursor.first + i]->first));
        if (found != selected->end()) {
            copies = DisplayCount(found);
        }
        // The hundreds digit uses a separate pair of columns with a leading slash.
        digits.Draw(layout[0]->position.x + 40.0f + 21.0f, y, DigitColumn(i), owned % 10);
        digits.Draw(layout[0]->position.x + 40.0f + 14.0f, y, DigitColumn(i), owned / 10 % 10);
        digits.Draw(layout[0]->position.x + 40.0f, y, DigitColumn(i) + 2, owned / 100);
        digits.Draw(layout[0]->position.x + 40.0f - 7.0f, y, DigitColumn(i), copies);
    }

    if (OwnedCopies(card_cursor.index)) {
        card.SetTexture(entries[card_cursor.index]->second.text, 0,
                        entries[card_cursor.index]->second.text_y, 300, 16);
        float scale = min(1.0f, 231.0f / (entries[card_cursor.index]->second.name.size() * 7.0f));
        g_Renderer.SetFilterMode(kFilterLinear);
        card.SetScale(scale, 1.0f);
        card.Draw(left + 56.0f, top + 4.0f);
        g_Renderer.SetFilterMode(kFilterPoint);
        if (entries[card_cursor.index]->second.image) {
            preview.Draw(left, top);
        }
        description.Draw(left, top);
    }
    name.Draw(0.0f, 0.0f);
    DrawDialog();
    for (int i = 0; i < kGuides; ++i) {
        guides[i].Draw();
    }
}
