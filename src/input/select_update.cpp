#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "core/sound.h"
#include "game/match.h"
#include "input/menu.h"
#include "sound/track.h"

int CSelect::UpdateCharacters() {
    bool cancel[2] = {false, false};
    for (int i = 0; i < 2; ++i) {
        if (!inputs[i]) {
            continue;
        }
        switch (ready[i]) {
        case kReady:
            if (inputs[i]->held.buttons[1] == 1) {
                PlaySystemSound(kMenuCancel);
                ready[i] = kChoosingCharacter;
                if (setup->players[i].character == kRandom) {
                    setup->players[i].character = characters[character_cursors[i].index];
                    RefreshPortrait(i, setup->players[i].character);
                }
            }
            break;
        case kChoosingDirection:
            // The fifth deck slot opens a radial choice. A horizontal edge
            // wins when the user presses two directions on the same frame.
            if (inputs[i]->held.vertical == -1) {
                PlaySystemSound(kMenuMove);
                setup->players[i].deck_slot = 0;
            }
            if (inputs[i]->held.vertical == 1) {
                PlaySystemSound(kMenuMove);
                setup->players[i].deck_slot = 1;
            }
            if (inputs[i]->held.horizontal == -1) {
                PlaySystemSound(kMenuMove);
                setup->players[i].deck_slot = 2;
            }
            if (inputs[i]->held.horizontal == 1) {
                PlaySystemSound(kMenuMove);
                setup->players[i].deck_slot = 3;
            }
            if (inputs[i]->held.buttons[3] == 1) {
                PlaySystemSound(kMenuConfirm);
                setup->players[i].deck_slot = static_cast<signed char>(RandomRange(kDeckSlots));
                stands[i]->SetAction(1);
                ready[i] = kReady;
            } else if (inputs[i]->held.buttons[1] == 1) {
                PlaySystemSound(kMenuCancel);
                ready[i] = kChoosingDeck;
            } else if (inputs[i]->held.buttons[0] == 1) {
                PlaySystemSound(kMenuConfirm);
                stands[i]->SetAction(1);
                ready[i] = kReady;
            }
            break;
        case kChoosingDeck:
            if (inputs[i]->held.buttons[3] == 1) {
                PlaySystemSound(kMenuConfirm);
                setup->players[i].deck_slot = static_cast<signed char>(RandomRange(kDeckSlots));
                stands[i]->SetAction(1);
                random_deck[i] = true;
                ready[i] = kReady;
            } else if (inputs[i]->held.buttons[1] == 1) {
                PlaySystemSound(kMenuCancel);
                ready[i] = kChoosingCharacter;
                random_deck[i] = false;
            } else if (options[i].Update()) {
                PlaySystemSound(kMenuMove);
                random_deck[i] = options[i].horizontal.index == kDeckSlots;
                if (ready[1 - i] && setup->players[0].character == setup->players[1].character &&
                    setup->players[1 - i].palette == options[i].vertical.index) {
                    if (inputs[i]->held.vertical > 0) {
                        options[i].vertical.index = (options[i].vertical.index + 1) % kPaletteCount;
                    }
                    if (inputs[i]->held.vertical < 0) {
                        options[i].vertical.index =
                            (options[i].vertical.index + kPaletteCount - 1) % kPaletteCount;
                    }
                }
                setup->players[i].palette = static_cast<char>(options[i].vertical.index);
                RefreshStand(i, setup->players[i].character, setup->players[i].palette, false);
            } else if (inputs[i]->held.buttons[0] == 1) {
                PlaySystemSound(kMenuConfirm);
                if (options[i].horizontal.index == kDeckSlots) {
                    setup->players[i].deck_slot = static_cast<signed char>(RandomRange(kDeckSlots));
                    random_deck[i] = true;
                    ready[i] = kChoosingDirection;
                } else {
                    setup->players[i].deck_slot =
                        static_cast<signed char>(options[i].horizontal.index);
                    random_deck[i] = false;
                    stands[i]->SetAction(1);
                    ready[i] = kReady;
                }
            }
            break;
        case kChoosingCharacter:
            if (character_cursors[i].Update()) {
                PlaySystemSound(kMenuMove);
                setup->players[i].character =
                    characters[static_cast<char>(character_cursors[i].index)];
                RefreshPortrait(i, setup->players[i].character);
            } else if (inputs[i]->held.buttons[0] == 1) {
                PlaySystemSound(kMenuConfirm);
                ready[i] = kChoosingDeck;
                setup->players[i].deck_slot = static_cast<signed char>(options[i].horizontal.index);
                if (setup->players[i].deck_slot != kDeckSlots) {
                    random_deck[i] = false;
                }
                if (ready[1 - i] && setup->players[0].character == setup->players[1].character &&
                    setup->players[1 - i].palette == options[i].vertical.index) {
                    options[i].vertical.index = (options[i].vertical.index + 1) % kPaletteCount;
                }
                setup->players[i].palette = static_cast<char>(options[i].vertical.index);
                RefreshStand(i, setup->players[i].character, setup->players[i].palette, true);
            } else if (inputs[i]->held.buttons[1] == 1) {
                PlaySystemSound(kMenuCancel);
                cancel[i] = true;
            } else if (inputs[i]->held.buttons[3] == 1) {
                PlaySystemSound(kMenuConfirm);
                setup->players[i].character = kRandom;
                RefreshPortrait(i, setup->players[i].character);
                ready[i] = kReady;
            }
            break;
        }
    }
    if (ready[0] == kReady && ready[1] == kReady) {
        state = kStages;
        opacity = -900; // Allow sixty frames at 15 units per tick.
        return kSceneSelect;
    }
    if (cancel[0] || (cancel[1] && inputs[0] != inputs[1])) {
        return kSceneTitle;
    }
    return kSceneSelect;
}

int CSelect::UpdateStages() {
    shared_input.Update();
    if (track_cursor.Update()) {
        PlaySystemSound(kMenuMove);
    }
    if (stage_cursor.Update()) {
        PlaySystemSound(kMenuMove);
        track_cursor.index = stage_cursor.index;
        stage_slide_frames = 10;
        if (shared_input.held.vertical > 0) {
            slide_start = slide_offset += 1.0;
        } else {
            slide_start = slide_offset -= 1.0;
        }
    } else if (shared_input.held.buttons[0] == 1) {
        if (opacity >= 0) {
            PlaySystemSound(61);
            ResolveRandomChoices();
            PrepareVersusMatch();
            FadeOutStageTrack(1000, 0);
            return kSceneLoading;
        }
    } else if (shared_input.held.buttons[1] == 1) {
        PlaySystemSound(kMenuCancel);
        state = kCharacters;
        for (int i = 0; i < 2; ++i) {
            ready[i] = kChoosingCharacter;
            if (setup->players[i].character == kRandom) {
                setup->players[i].character = characters[character_cursors[i].index];
                RefreshPortrait(i, setup->players[i].character);
            }
        }
    }
    return kSceneSelect;
}
