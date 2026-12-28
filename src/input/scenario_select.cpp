#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "core/character_name.h"
#include "core/math.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/scene_menus.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/profile_select.h"
#include "sound/track.h"

void CSelectScenario::RefreshPortrait(int id) {
    g_TextureManager.Release(portrait_texture);
    portrait_texture = 0;
    if (id != kPlayableCharacters) {
        char path[MAX_PATH];
        unsigned int width, height;
        wsprintfA(path, "data/stand/%s.bmp", CharacterName(id));
        portrait_texture = g_TextureManager.Load(path, &width, &height);
        portrait.SetTexture(portrait_texture, 0, 0, width, height, 64, 0);
    }
}

int CSelectScenario::Update() {
    if (HasVisibleMenu()) {
        return g_RequestedMenu == kSceneTitle ? kSceneTitle : kSceneSelectScenario;
    }
    if (input && input->held.buttons[2] == 1) {
        PlaySystemSound(kMenuConfirm);
        OpenMenu(new CMenuSelect);
        return kSceneSelectScenario;
    }
    if (KeyPressed(DIK_ESCAPE)) {
        return kSceneTitle;
    }
    return UpdateSelection();
}

void CSelectScenario::Enter(int previous_id) {
    setup = GetMatchSetup();
    if (previous_id != kSceneTitle) {
        PlayStageTrack("data/bgm/op2.ogg");
    }
    input = PlayerInput(0);
    character_cursor.Bind(input, MenuCursor::kVertical, count);
    row_cursor.Bind(input, MenuCursor::kVertical, 2);
    difficulty_cursor.Bind(input, MenuCursor::kHorizontal, kDifficultyCount);
    deck_cursor.Bind(input, MenuCursor::kHorizontal, kDeckCount);

    bool found = false;
    for (int i = 0; i < count; ++i) {
        if (setup->players[0].character == characters[i]) {
            character_cursor.index = i;
            found = true;
            break;
        }
    }
    if (!found) {
        setup->players[0].character = characters[0];
    }
    setup->players[0].palette = 0;
    difficulty_cursor.index = setup->difficulty;
    deck_cursor.index = setup->players[0].deck_slot;
    RefreshPortrait(setup->players[0].character);
    state = kCharacter;
    if (GameMode() == kStoryMode) {
        if (count > 1) {
            labels[2]->visible = true;
        }
    } else {
        labels[1]->visible = true;
    }
}

int CSelectScenario::UpdateSelection() {
    guides[0].Update();
    guides[1].Update();
    if (slide_frames != 0) {
        --slide_frames;
        slide_offset = static_cast<float>((1.0 - Cos(slide_frames * 18)) * 0.5 * slide_start);
    }
    if (state == kCharacter) {
        guides[0].visible = true;
        guides[1].visible = false;
        if (input->held.buttons[0] == 1) {
            PlaySystemSound(kMenuConfirm);
            state = kOptions;
            return kSceneSelectScenario;
        }
        if (character_cursor.Update()) {
            PlaySystemSound(kMenuMove);
            if (count > 1) {
                setup->players[0].character = characters[character_cursor.index];
                RefreshPortrait(setup->players[0].character);
                // Add a row to any slide still in progress.
                if (input->held.vertical > 0) {
                    slide_frames = 10;
                    slide_start = slide_offset += 1.0;
                } else {
                    slide_frames = 10;
                    slide_start = slide_offset -= 1.0;
                }
            }
        } else if (input->held.buttons[1] == 1) {
            PlaySystemSound(kMenuCancel);
            return kSceneTitle;
        }
    } else {
        guides[0].visible = false;
        guides[1].visible = true;
        if (row_cursor.Update()) {
            PlaySystemSound(kMenuMove);
        }
        if (row_cursor.index == 0) {
            if (difficulty_cursor.Update()) {
                PlaySystemSound(kMenuMove);
                setup->difficulty = difficulty_cursor.index;
            }
        } else if (deck_cursor.Update()) {
            PlaySystemSound(kMenuMove);
            setup->players[0].deck_slot = static_cast<signed char>(deck_cursor.index);
        }
        if (input->held.buttons[0] == 1) {
            PlaySystemSound(61);
            if (GameMode() == kStoryMode) {
                PrepareStoryMatch();
            } else if (GameMode() == kArcadeMode) {
                PrepareVersusMatch();
            }
            FadeOutStageTrack(1000, 0);
            return kSceneLoading;
        }
        if (input->held.buttons[1] == 1) {
            PlaySystemSound(kMenuCancel);
            state = kCharacter;
        }
    }
    return kSceneSelectScenario;
}

void CSelectScenario::Leave(int) {
    CloseSceneMenus();
}
