#include "input/deck_edit.h"
#include "input/menu_assets.h"

void CProfileDeckEdit::SetPreview(CardDefinition* card) {
    if (!card) {
        HidePreview();
        return;
    }
    g_TextureManager.Release(description_texture);
    if (card->image) {
        preview.SetTexture(card->image, 0, 0, g_CardWidth, g_CardHeight, -5, -5);
    }
    description_texture = g_TextureManager.CreateText(card->description.c_str(), &g_DialogFont,
                                                       220, 256, 0, 0);
    description.SetTexture(description_texture, 0, 0, 220, 256, -70, -26);
    cost = static_cast<char>(card->cost);
    if (card->type == CardDefinition::kSkill) {
        for (int i = 0; i < 5; ++i) {
            skills[i]->visible = cost == i;
        }
        system_icon->visible = false;
        spell_icon->visible = false;
        cost = 1;
        cost_number->visible = false;
    } else {
        cost_number->visible = true;
        if (card->type == CardDefinition::kSpell) {
            system_icon->visible = false;
            spell_icon->visible = true;
        } else {
            system_icon->visible = true;
            spell_icon->visible = false;
        }
        HideSkills();
    }
}
