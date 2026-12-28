#include "input/deck_edit.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/profile.h"
#include "core/sound.h"

bool CProfileDeckEdit::Update() {
    for (int i = 0; i < kGuides; ++i) {
        guides[i].Update();
        guides[i].visible = false;
    }
    if (message) {
        guides[3].visible = true;
        if (UpdateMessage() != kDialogWaiting) {
            message = false;
        }
        return true;
    }
    if (confirming) {
        guides[2].visible = true;
        switch (UpdateConfirmation()) {
        case kDialogCanceled:
            confirming = false;
            break;
        case kDialogYes:
            // Validate all four slots before replacing the first stored deck.
            for (int i = 0; i < kSlots; ++i) {
                if (CountCards(&decks[i]) != BattleDeck::kDeckSize) {
                    ShowMessage("デッキが20枚ではありません");
                    message = true;
                    confirming = false;
                    return true;
                }
            }
            for (int i = 0; i < kSlots; ++i) {
                SaveDeck(profile->GetDeck(NULL, character, static_cast<signed char>(i)), &decks[i]);
            }
            profile->Save();
            return false;
        case kDialogNo:
            return false;
        }
        return true;
    }

    int repeat_interval = 6;
    if (choosing_deck) {
        guides[4].visible = true;
        int vertical = g_MenuController->held.vertical;
        if (vertical == -1 || (vertical % repeat_interval == 0 && vertical < -30)) {
            if (card_cursor.index == 0) {
                card_cursor.Update();
                UpdatePreview();
            }
            choosing_deck = false;
            PlaySystemSound(kMenuMove);
        } else if (vertical == 1 || (vertical % repeat_interval == 0 && vertical > 30)) {
            if (card_cursor.index != 0) {
                card_cursor.Update();
                UpdatePreview();
            }
            choosing_deck = false;
            PlaySystemSound(kMenuMove);
        } else if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuCancel);
            ShowConfirmation("構築を終了します。編集内容をセーブしますか？", false);
            confirming = true;
        } else if (deck_cursor.Update()) {
            SelectDeck(deck_cursor.index);
            PlaySystemSound(kMenuMove);
        }
        return true;
    }

    // An unavailable card that remains in an imported deck can still be removed.
    Counts::iterator item;
    item = selected->find(static_cast<short>(entries[card_cursor.index]->first));
    if (g_MenuController->held.buttons[0] == 1) {
        if (OwnedCopies(card_cursor.index)) {
            PlaySystemSound(kMenuConfirm);
            editing = !editing;
        } else if (item != selected->end() && item->second) {
            PlaySystemSound(kMenuConfirm);
            editing = !editing;
        }
    } else if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        if (editing) {
            editing = false;
        } else {
            ShowConfirmation("構築を終了します。編集内容をセーブしますか？", false);
            confirming = true;
        }
    }

    if (editing) {
        guides[1].visible = true;
        if (g_MenuController->held.horizontal == 1 || g_MenuController->held.vertical == -1) {
            PlaySystemSound(kMenuMove);
            if (item == selected->end()) {
                selected->insert(Counts::value_type(
                    static_cast<short>(entries[card_cursor.index]->first), 0));
                item = selected->find(static_cast<short>(entries[card_cursor.index]->first));
            }
            if (item->second < OwnedCopies(card_cursor.index) && item->second < kCopies) {
                ++item->second;
                ++deck_size;
            }
        } else if (g_MenuController->held.horizontal == -1 ||
                   g_MenuController->held.vertical == 1) {
            PlaySystemSound(kMenuMove);
            if (item != selected->end() && item->second > 0) {
                --item->second;
                --deck_size;
            }
        }
    } else {
        if (KeyPressed(DIK_F1)) {
            for (Counts::iterator it = selected->begin(); it != selected->end(); ++it) {
                it->second = 0;
            }
            deck_size = 0;
            PlaySystemSound(kMenuCancel);
        }
        guides[0].visible = true;
        if (card_cursor.index == 0 && g_MenuController->held.vertical < 0) {
            int vertical = g_MenuController->held.vertical;
            if (vertical == -1 || (vertical % repeat_interval == 0 && vertical < -30)) {
                PlaySystemSound(kMenuMove);
                choosing_deck = true;
            }
        } else if (card_cursor.index == entries.size() - 1 && g_MenuController->held.vertical > 0) {
            int vertical = g_MenuController->held.vertical;
            if (vertical == 1 || (vertical % repeat_interval == 0 && vertical > 30)) {
                PlaySystemSound(kMenuMove);
                choosing_deck = true;
            }
        } else {
            if (card_cursor.Update()) {
                UpdatePreview();
                PlaySystemSound(kMenuMove);
            }
            if (tab_cursor.Update()) {
                SelectCategory(static_cast<char>(tab_cursor.index));
                PlaySystemSound(kMenuMove);
            }
        }
    }
    return true;
}
