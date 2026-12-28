#pragma once

#include "battle/hud.h"

#include <assert.h>
#include <string.h>

// Exercise the real typed design index and value adapters with synthetic
// elements. No .dat file, graphics device, profile or external player is needed.
namespace {

struct HudDraw {
    CDesignBase* design;
    float x;
    float y;
    int stop_id;
};

HudDraw hud_draws[16];
int hud_draw_count;
unsigned long combo_color;

void RecordHudDraw(CDesignBase* design, float x, float y, int stop_id) {
    assert(hud_draw_count < 16);
    HudDraw& draw = hud_draws[hud_draw_count++];
    draw.design = design;
    draw.x = x;
    draw.y = y;
    draw.stop_id = stop_id;
}

template <class T>
T* AddElement(CDesignBase& layout, int id) {
    T* item = new T;
    item->position.x = static_cast<float>(id * 2);
    item->position.y = static_cast<float>(id);
    item->visible = false;
    assert(!layout.by_id.count(id));
    layout.by_id[id] = item;
    layout.objects.push_back(item);
    return item;
}

} // namespace

void CRenderer::SetCullMode(D3DCULL mode) { assert(mode == D3DCULL_NONE); }
void CGage::Draw(float, float) { assert(false); }
void CGage::DrawWorld(float, float) { assert(false); }
void CDesignNumber::Draw() { assert(false); }
void CDesignNumber::Draw(float, float) { assert(false); }
void CDesignBase::SetColor(unsigned long color) { combo_color = color; }
void CDesignBase::SetColors(const unsigned long*) { assert(false); }
void CDesignBase::MultiplyColor(unsigned long) { assert(false); }
void CDesignBase::Draw() { assert(false); }
void CDesignBase::Draw(int) { assert(false); }
void CDesignBase::Draw(float x, float y) { RecordHudDraw(this, x, y, -1); }
void CDesignBase::Draw(float x, float y, int stop_id) { RecordHudDraw(this, x, y, stop_id); }

void CDesignBase::Load(const char* path) {
    assert(objects.empty());
    if (strcmp(path, "data/battle/combo.dat") == 0) {
        for (int i = 0; i < 4; ++i) {
            AddElement<CDesignNumber>(*this, 1000 + i);
        }
        for (int i = 0; i < 6; ++i) {
            AddElement<CDesignSprite>(*this, 2100 + i);
        }
    } else if (strcmp(path, "data/battle/battleUpper.dat") == 0 ||
               strcmp(path, "data/battle/battleUpperStory.dat") == 0) {
        for (int side = 0; side < 2; ++side) {
            AddElement<CDesignGage>(*this, 10 + side);
            AddElement<CDesignGage>(*this, 15 + side);
            for (int i = 0; i < 3; ++i) {
                AddElement<CDesignSprite>(*this, 20 + side * 5 + i);
            }
            AddElement<CDesignNumber>(*this, 100 + side);
            AddElement<CDesignNumber>(*this, 110 + side);
            AddElement<CDesignSprite>(*this, 120 + side);
        }
    } else {
        assert(strcmp(path, "data/battle/battleUnder.dat") == 0 ||
               strcmp(path, "data/battle/battleUnderStory.dat") == 0);
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < 5; ++i) {
                int slot = side * 10 + i;
                AddElement<CDesignGage>(*this, 20 + slot);
                AddElement<CDesignSprite>(*this, 40 + slot);
                AddElement<CDesignSprite>(*this, 60 + slot);
                AddElement<CDesignSprite>(*this, 80 + slot);
                AddElement<CDesignGage>(*this, 100 + slot);
                AddElement<CDesignGage>(*this, 120 + slot)->gage.width = i ? 32.0f : 64.0f;
                AddElement<CDesignSprite>(*this, 140 + slot);
                AddElement<CDesignSprite>(*this, 200 + slot);
                AddElement<CDesignSprite>(*this, 205 + slot);
            }
        }
    }
    cursor = objects.begin();
}

void CDesignBase::Clear() {
    for (Objects::iterator it = objects.begin(); it != objects.end(); ++it) {
        delete *it;
    }
    objects.clear();
    by_id.clear();
    cursor = objects.end();
}
