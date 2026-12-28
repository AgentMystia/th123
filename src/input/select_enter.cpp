#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "graphics/design_elements.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/profile_select.h"
#include "io/game_config.h"

static inline void AddSource(CInputManagerCluster& input, CInputManager* source) {
    input.sources.push_back(source);
}

void CSelect::Enter(int) {
    setup = GetMatchSetup();
    PlayStageTrack("data/bgm/select.ogg");
    enabled[0] = true;
    enabled[1] = GameMode() != kStoryMode && GameMode() != kArcadeMode;
    for (int i = 0; i < 2; ++i) {
        inputs[i] = PlayerInput(i);
        if (inputs[i]) {
            AddSource(shared_input, inputs[i]);
        }
        character_cursors[i].Bind(inputs[i], MenuCursor::kHorizontal, character_count);
        options[i].Bind(inputs[i], kDeckSlots + 1, kPaletteCount);
        random_deck[i] = false;
    }
    allow_join = true;
    profile_anchors[0]->visible = enabled[0];
    profile_anchors[1]->visible = enabled[1]
        & (GameMode() != kVersusCpuMode && GameMode() != kPracticeMode);
    stage_cursor.Bind(&shared_input, MenuCursor::kVertical, stage_count);
    track_cursor.Bind(&shared_input, MenuCursor::kHorizontal, track_count);
    ready[0] = kChoosingCharacter;
    ready[1] = kChoosingCharacter;
    state = kCharacters;
    for (int i = 0; i < 2; ++i) {
        if (setup->random_deck[i]) {
            options[i].horizontal.index = kDeckSlots;
            setup->random_deck[i] = false;
        } else {
            options[i].horizontal.index = setup->players[i].deck_slot;
        }
        options[i].vertical.index = setup->players[i].palette;
        for (int j = 0; j < character_count; ++j) {
            if (setup->players[i].character == characters[j]) {
                character_cursors[i].index = j;
                break;
            }
        }
        selection_markers[i]->offset.x = character_cursors[i].index * icon_spacing;
        setup->random_character[i] = false;
    }
    // Start the two cursors off opposite sides of the strip.
    selection_markers[0]->offset.x = 3200.0f;
    selection_markers[1]->offset.x = -2560.0f;
    if (!setup->random_stage) {
        for (int i = 0; i < stage_count; ++i) {
            if (stages[i] == setup->stage) {
                stage_cursor.index = i;
                break;
            }
        }
    }
    if (!setup->random_track) {
        for (int i = 0; i < track_count; ++i) {
            if (setup->music == tracks[i]) {
                track_cursor.index = i;
                break;
            }
        }
    }
    labels[2]->visible = true;
    setup->difficulty = GetGameConfig()->difficulty;
    RefreshPortrait(0, setup->players[0].character);
    RefreshPortrait(1, setup->players[1].character);
}

static inline void SetAxis(MenuCursor& cursor, CInputManager* input, MenuCursor::Axis axis) {
    if (input) {
        cursor.axis = axis == MenuCursor::kHorizontal ? &input->held.horizontal
                                                      : &input->held.vertical;
    } else {
        cursor.axis = NULL;
    }
}

static inline void SetAxes(MenuGrid& grid, CInputManager* input) {
    SetAxis(grid.horizontal, input, MenuCursor::kHorizontal);
    SetAxis(grid.vertical, input, MenuCursor::kVertical);
}

static __forceinline void BindSingleController(CSelect& scene) {
    if (!scene.ready[1]) {
        scene.inputs[0] = PlayerInput(0);
    } else {
        scene.inputs[0] = NULL;
    }
    if (scene.ready[0] == CSelect::kReady) {
        scene.inputs[1] = PlayerInput(0);
    } else {
        scene.inputs[1] = NULL;
    }
}

int CSelect::Update() {
    if (HasVisibleMenu()) {
        return g_RequestedMenu == kSceneTitle ? kSceneTitle : kSceneSelect;
    }
    for (int i = 0; i < 2; ++i) {
        if (inputs[i] && inputs[i]->held.buttons[2] == 1) {
            PlaySystemSound(kMenuConfirm);
            OpenMenu(new CMenuSelect);
            return kSceneSelect;
        }
    }
    if (KeyPressed(DIK_ESCAPE)) {
        return kSceneTitle;
    }
    // In CPU mode the first controller moves to the other side after
    // confirmation. A second device can join during local versus selection.
    if (GameMode() != kVersusPlayerMode) {
        BindSingleController(*this);
        if (!ready[0] && ready[1] == kReady) {
            inputs[0] = PlayerInput(0);
            inputs[1] = NULL;
            ready[1] = kChoosingCharacter;
        }
    } else if (allow_join) {
        AssignDevice(1, true);
        CInputManager* second = PlayerInput(1);
        if (second) {
            inputs[0] = PlayerInput(0);
            inputs[1] = second;
            allow_join = false;
        } else if (PlayerDevice(0) == kKeyboardDevice) {
            BindSingleController(*this);
        } else {
            inputs[0] = PlayerInput(0);
            inputs[1] = NULL;
        }
    } else {
        inputs[0] = PlayerInput(0);
        inputs[1] = PlayerInput(1);
        if (!inputs[1]) {
            allow_join = true;
        }
    }

    for (int i = 0; i < 2; ++i) {
        SetAxis(character_cursors[i], inputs[i], MenuCursor::kHorizontal);
        SetAxes(options[i], inputs[i]);
    }
    shared_input.sources.clear();
    if (inputs[0]) {
        AddSource(shared_input, inputs[0]);
    }
    if (inputs[1]) {
        AddSource(shared_input, inputs[1]);
    }
    return UpdateSelection();
}
