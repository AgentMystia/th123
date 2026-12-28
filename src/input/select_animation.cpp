#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "graphics/design_elements.h"
#include "input/select_slide.h"

int CSelect::UpdateSelection() {
    guides[0].Update();
    guides[1].Update();
    if (stands[0]) {
        stands[0]->Update();
    }
    if (stands[1]) {
        stands[1]->Update();
    }
    for (int i = 0; i < 2; ++i) {
        // The smoothing coefficient was rounded to float before promotion.
        const double weight = 0.8f;
        selection_markers[i]->offset.x = static_cast<float>(
            selection_markers[i]->offset.x * weight
            + (character_cursors[i].index * icon_spacing + icon_offset) * (1.0 - weight));
        circle_angles[i] += 0.5;
        if (slide_frames[i]) {
            --slide_frames[i];
        }
        if (setup->players[i].character != kRandom) {
            if (portrait_frames[i]) {
                --portrait_frames[i];
            }
        } else if (portrait_frames[i] < 15) {
            ++portrait_frames[i];
        }
        if (ready[i] > kChoosingCharacter && setup->players[i].character != kRandom) {
            if (stand_frames[i]) {
                --stand_frames[i];
            }
        } else if (stand_frames[i] < 15) {
            ++stand_frames[i];
        }
        if (ready[i] == kChoosingDirection) {
            roulette_frames[i] = min(roulette_frames[i] + 1, 15);
        } else {
            roulette_frames[i] = max(roulette_frames[i] - 1, 0);
        }
        if (ready[i] != kChoosingDeck) {
            deck_frames[i] = min(deck_frames[i] + 1, 15);
        } else {
            deck_frames[i] = max(deck_frames[i] - 1, 0);
        }
        float deck = SelectionSlide(deck_frames[i]);
        deck_horizontal[i]->offset.x = static_cast<float>(-256.0 * deck);
        deck_vertical[i]->offset.y = static_cast<float>(deck * 144.0 * (1 - i * 2));
    }
    strips[0]->offset.x -= 0.5;
    if (strips[0]->offset.x < 0) {
        strips[0]->offset.x += 640.0;
    }
    strips[1]->offset.x += 0.5;
    if (strips[1]->offset.x > 640.0f) {
        strips[1]->offset.x -= 640.0;
    }
    if (intro_frames) {
        float intro = SelectionSlide(--intro_frames);
        profile_anchors[0]->offset.x = static_cast<float>(256.0 * intro);
        profile_frames[0]->offset.x = static_cast<float>(intro * 192.0);
        profile_anchors[1]->offset.x = static_cast<float>(256.0 * intro);
        profile_frames[1]->offset.x = static_cast<float>(intro * 192.0);
        title->offset.y = static_cast<float>(intro * -32.0);
    }
    if (state == kCharacters) {
        guides[0].visible = true;
        guides[1].visible = false;
        if (opacity >= 0) {
            opacity -= 15;
        }
    } else {
        guides[0].visible = false;
        guides[1].visible = true;
        if (opacity < 255) {
            opacity += 15;
        }
    }
    if (stage_slide_frames) {
        --stage_slide_frames;
        slide_offset = static_cast<float>((1.0 - Cos(stage_slide_frames * 18)) * 0.5 * slide_start);
    }
    frame = (frame + 1) % 1024;
    panels[0].SetUV(0, static_cast<float>(0.5 * frame));
    panels[1].SetUV(0, static_cast<float>(-static_cast<float>(frame) * 0.5));
    switch (state) {
    case kCharacters:
        return UpdateCharacters();
    case kStages:
        return UpdateStages();
    }
    return kSceneSelect;
}
