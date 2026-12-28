#include "game/character_manager.h"

#include "battle/character.h"
#include "core/character_id.h"
#include "graphics/renderer.h"

// Keep the current priority when both fighters are in the same action range.
static char s_FrontPlayer;

void CharacterManager::DrawCharacters() {
    if (roster[1]->character_id == kNamazu) {
        s_FrontPlayer = 0;
    } else if (roster[1]->action >= Character::kFirstSkill) {
        if (roster[0]->action < Character::kFirstSkill) {
            s_FrontPlayer = 1;
        }
    } else if (roster[0]->action >= Character::kFirstSkill) {
        s_FrontPlayer = 0;
    }

    g_Renderer.SetDepth(true, true);
    g_Renderer.SetDepthFunc(D3DCMP_ALWAYS);
    roster[1 - s_FrontPlayer]->Render();
    roster[s_FrontPlayer]->Render();
    g_Renderer.SetDepth(false, false);

    for (size_t i = 2; i < roster.size(); ++i) {
        roster[i]->Render();
    }
}

void CharacterManager::DrawShadows() {
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->objects->DrawShadows();
    }
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->RenderShadow();
    }
}

void CharacterManager::DrawObjects(char layer) {
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->objects->Draw(layer);
    }
}

void CharacterManager::DrawTrails() {
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->trail.Draw();
    }
}

void CharacterManager::DrawCutIns() {
    for (size_t i = 0; i < roster.size(); ++i) {
        roster[i]->cut_in.Render();
    }
}
