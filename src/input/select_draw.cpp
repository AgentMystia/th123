#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "graphics/design_elements.h"
#include "graphics/renderer.h"
#include "input/menu.h"
#include "input/select_slide.h"
#include <math.h>

// The left icon sweeps an extra turn on the vertical axis.
static __forceinline void DrawDeckIcon(CTile& icons, CDesignObjectBase* const& anchor, int slot,
                                       float radius, float t, double arc_x, double arc_y) {
    icons.Draw(static_cast<float>(anchor->position.x - 16.0
                                  + Cos(static_cast<float>(t * arc_x + 145.0)) * radius),
               static_cast<float>(anchor->position.y - 16.0
                                  + Sin(static_cast<float>(t * arc_y + 145.0)) * radius), slot, 0);
}

static __forceinline double StandOffset(float slide, int player) {
    return slide * 192.0 * (player * 2 - 1);
}

void CSelect::DrawCharacters() {
    float stand[2], slide[2], portrait[2];
    for (int i = 0; i < 2; ++i) {
        slide[i] = SelectionSlide(slide_frames[i]);
        portrait[i] = SelectionSlide(portrait_frames[i]);
        stand[i] = SelectionSlide(stand_frames[i]);
    }
    character_design.Draw(1001);
    strips[0]->Draw(-640, 0);
    strips[1]->Draw(-640, 0);
    character_design.Draw(801);
    for (int i = 0; i < 2; ++i) {
        if (portrait_textures[i] && enabled[i]) {
            portraits[i].Draw(
                static_cast<float>(portrait_anchors[i]->position.x - portrait[i] * 640.0),
                portrait_anchors[i]->position.y);
            if (stands[i]) {
                g_Renderer.SetBlendMode(kBlendAdd);
                circles[i].transform.rotation = circle_angles[i];
                circles[i].Draw(circle_anchors[i]->position.x,
                                static_cast<float>(circle_anchors[i]->position.y
                                                   + StandOffset(stand[i], i)));
                g_Renderer.SetBlendMode(kBlendAlpha);
                stands[i]->position.y =
                    static_cast<float>(stand_anchors[i]->position.y
                                       + StandOffset(stand[i], i));
                if (stands[i]->layer == 0) {
                    stands[i]->AnimationObject::Render();
                }
                if (roulette_frames[i]) {
                    float t = SelectionSlide(roulette_frames[i]);
                    float radius = static_cast<float>(10.0 * t + 50.0);
                    DrawDeckIcon(deck_icons, circle_anchors[i], 1, radius, t, 305.0, 305.0);
                    DrawDeckIcon(deck_icons, circle_anchors[i], 3, radius, t, 215.0, 215.0);
                    DrawDeckIcon(deck_icons, circle_anchors[i], 0, radius, t, 125.0, 125.0);
                    DrawDeckIcon(deck_icons, circle_anchors[i], 2, radius, t, 35.0, 395.0);
                }
                if (roulette_frames[i] < 15) {
                    deck_icons.Draw(deck_anchors[i]->position.x,
                                    static_cast<float>(deck_anchors[i]->position.y
                                                       + StandOffset(stand[i], i)),
                                    random_deck[i] ? kDeckSlots : options[i].horizontal.index, 0);
                }
            }
        }
        CDesignObjectBase* const& anchor = wheel_anchors[i];
        CDesignSprite* const& marker = selection_markers[i];
        wheels[i].transform.rotation =
            static_cast<float>(marker->offset.x * (1 - i * 2) * 2.4f);
        wheels[i].SetColor(0xff000000);
        wheels[i].Draw(
            static_cast<float>(anchor->position.x + marker->offset.x + 1.0),
            static_cast<float>(anchor->position.y + 1.0));
        wheels[i].SetColor(0xffffffff);
        wheels[i].Draw(anchor->position.x + marker->offset.x, anchor->position.y);
    }
    character_design.Draw(500);
    for (int i = 0; i < character_count; ++i) {
        icons[i].Draw(i * icon_spacing + icon_anchor->position.x + icon_offset,
                      icon_anchor->position.y);
    }
    for (int i = 0; i < 2; ++i) {
        if (setup->random_character[i]) {
            names[kRandom].Draw(static_cast<float>(name_anchors[i]->position.x + slide[i] * 200.0),
                                name_anchors[i]->position.y);
        } else {
            names[setup->players[i].character].Draw(
                static_cast<float>(name_anchors[i]->position.x + slide[i] * 200.0),
                name_anchors[i]->position.y);
        }
    }
    character_design.Draw();
    for (int i = 0; i < 2; ++i) {
        if (enabled[i] && profile_anchors[i]->visible) {
            profile_names[i]->Draw(static_cast<float>(profile_anchors[i]->position.x
                                     + profile_anchors[i]->offset.x + 88.0),
                                   static_cast<float>(profile_anchors[i]->position.y + 10.0));
        }
    }
}

void CSelect::DrawStages() {
    if (opacity <= 0) {
        return;
    }
    DrawMenuDoors(static_cast<unsigned char>(opacity));
    g_Renderer.DrawRect(0, static_cast<float>(preview_anchor->position.y - 6.0), 640,
                      static_cast<float>(preview_anchor->position.y + 80.0 - 6.0),
                      (opacity / 2 << 24) | 0xffffff, true);
    stage_design.SetColor((opacity << 24) | 0xffffff);
    // Only the center row uses the independent track selection.
    for (int i = 0; i < 7; ++i) {
        int index = (stage_count * 3 + stage_cursor.index - 3 + i) % stage_count;
        float offset = i - 3 + slide_offset;
        offset = static_cast<float>(offset * 80.0);
        float x = preview_anchor->position.x;
        float y = preview_anchor->position.y + offset;
        float name_x = stage_anchor->position.x;
        float name_y = stage_anchor->position.y + offset;
        float track_x = track_anchor->position.x;
        float track_y = track_anchor->position.y + offset;
        double fade = (255.0 - fabsf(offset)) * opacity / 255.0;
        if (fade < 0.0) {
            fade = 0.0;
        }
        unsigned char alpha = static_cast<unsigned char>(fade);
        unsigned color = (static_cast<unsigned>(alpha) << 24) | 0xffffff;
        previews[index].SetColor(color);
        stage_names[index].SetColor(color);
        previews[index].Draw(x, y);
        stage_names[index].Draw(name_x, name_y);
        if (i == 3) {
            track_names[track_cursor.index].SetColor(color);
            track_names[track_cursor.index].Draw(track_x, track_y);
        } else {
            track_names[index].SetColor(color);
            track_names[index].Draw(track_x, track_y);
        }
    }
    double fade = (1.0 - fabsf(slide_offset)) * opacity;
    if (fade < 0.0f) {
        fade = 0.0f;
    }
    unsigned char alpha = static_cast<unsigned char>(fade);
    unsigned color = (static_cast<unsigned>(alpha) << 24) | 0xffffff;
    for (int i = 0; i < 3; ++i) {
        labels[i]->SetColor(color);
    }
    stage_design.Draw();
}
