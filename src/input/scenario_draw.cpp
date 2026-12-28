#include "framework/scenes.h"
#include "battle/match_setup.h"
#include "game/match.h"
#include "game/mode.h"
#include "graphics/design_elements.h"
#include "graphics/renderer.h"
#include "input/menu.h"
#include "input/progress.h"
#include <math.h>

bool CSelectScenario::Draw() {
    if (!g_Renderer.BeginScene()) {
        return false;
    }
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.Clear();
    DrawMenuDoors(255);
    design.Draw(501);
    float spacing = count > 3 ? 80.0f : 120.0f;
    for (int i = 0; i < 7; ++i) {
        if (count == 1 && i != 3) {
            continue;
        }
        // The selected character sits in row 3. Wrap names on either side.
        int index = (count * 3 + character_cursor.index - 3 + i) % count;
        float offset = i - 3 + slide_offset;
        offset *= spacing;
        double opacity = 255.0 - fabsf(offset);
        if (opacity < 0.0f) {
            opacity = 0.0f;
        }
        unsigned char alpha = static_cast<unsigned char>(opacity);
        unsigned color = (static_cast<unsigned>(alpha) << 24) | 0xffffff;
        names[characters[index]].SetColor(color);
        names[characters[index]].Draw(name_anchor->position.x, name_anchor->position.y + offset);
    }
    DrawMenuGears(255 - g_MenuOpacity);
    portrait.Draw(0, 0);
    design.Draw();
    profile_name->Draw(static_cast<float>(profile_anchor->position.x + 88.0),
                       static_cast<float>(profile_anchor->position.y + 10.0));
    g_Renderer.SetFilterMode(kFilterPoint);
    if (state == kOptions) {
        options[0].Draw(224, 192);
        DrawMenuCursor(258, static_cast<float>(row_cursor.index * 32.0 + 208.0 + 9.0), 160);
        options[1].Draw(258, 208);
        difficulties[difficulty_cursor.index].Draw(376, 212);
        deck_icons.Draw(360, 240, deck_cursor.index, 0);
        if (GameMode() == kStoryMode
            && (GetGameProgress()->story_clears[setup->players[0].character]
                & (1 << setup->difficulty))) {
            clear_mark.Draw(332, 211);
        }
    }
    guides[0].Draw();
    guides[1].Draw();
    g_Renderer.EndScene();
    return true;
}
