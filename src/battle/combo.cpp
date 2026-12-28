#include "battle/combo.h"
#include "battle/character.h"
#include "core/math.h"
#include "graphics/design_elements.h"
#include "graphics/renderer.h"

namespace {

inline CDesignNumber* FindNumber(CDesignBase& design, int id) {
    CDesignNumber* number;
    design.Find(number, id);
    return number;
}

template<class T>
__forceinline void BindNumber(CDesignBase& design, int id, T* data) {
    CDesignNumber* number = FindNumber(design, id);
    number->number.Bind(data);
    number->visible = true;
}

} // namespace

void ComboLayout::Load() {
    design.Load("data/battle/combo.dat");
    BindNumber(design, 1000, &hits);
    BindNumber(design, 1001, &rate);
    BindNumber(design, 1002, &limit);
    BindNumber(design, 1003, &damage);

    design.Find(labels[0], 2103);
    design.Find(labels[1], 2104);
    design.Find(labels[2], 2105);
    design.Find(labels[3], 2100);
    design.Find(labels[4], 2101);
    design.Find(labels[5], 2102);
}

void ComboLayout::Clear() {
    design.Clear();
}

void ComboDisplay::Initialize(ComboLayout* layout, Character* player) {
    this->layout = layout;
    this->player = player;
    slide_time = 90;
    time = 0;
    flags = 0;
}

void ComboDisplay::Update() {
    if (player->combo_hits != hits) {
        hits = player->combo_hits;
        if (hits >= 2) {
            time = 180;
        }
        // The game interprets the arithmetic increase as a set of new labels.
        if (player->combo_flags > flags) {
            for (int i = 0; i < 6; ++i) {
                if ((player->combo_flags - flags) & (1 << i)) {
                    ComboLabel label;
                    label.offset = 0;
                    label.slide_time = 10;
                    label.index = static_cast<unsigned char>(i);
                    labels.push_back(label);
                }
            }
            flags = player->combo_flags;
        }
    }
    if (time) {
        --time;
        if (slide_time) {
            offset = (1 - Cos(slide_time * 9)) * 300;
            --slide_time;
        } else {
            offset = 0;
        }
        for (std::deque<ComboLabel>::iterator it = labels.begin(); it != labels.end(); ++it) {
            if (it->slide_time) {
                --it->slide_time;
                if (!player->player_index) {
                    it->offset = (1 - Cos(it->slide_time * 9)) * -300;
                } else {
                    it->offset = (1 - Cos(it->slide_time * 9)) * 300;
                }
            }
        }
    }
}

void ComboDisplay::Reset() {
    slide_time = 10;
    time = 0;
    hits = 0;
    flags = 0;
    labels.clear();
}

void ComboLayout::Render(float x, float y, Character* player, std::deque<ComboLabel>& entries) {
    damage = player->combo_damage;
    hits = player->combo_hits > 99 ? 99 : player->combo_hits;
    rate = player->combo_rate * 100;
    limit = player->combo_limit;
    float row = 0;
    for (int i = 0; i < 6; ++i) {
        labels[i]->visible = false;
    }
    for (std::deque<ComboLabel>::iterator it = entries.begin(); it != entries.end(); ++it) {
        labels[it->index]->visible = true;
        labels[it->index]->offset.x = it->offset;
        labels[it->index]->offset.y = row;
        row += 12;
    }
    design.Draw(x, y);
}

void ComboDisplay::Render() {
    if (time) {
        float x;
        if (player->player_index == 0) {
            x = 0 - offset;
        } else {
            x = 520 + offset;
        }
        y = 0;
        unsigned char alpha = 255;
        if (time < 30) {
            alpha = static_cast<unsigned char>(time * 255 / 30);
        }
        g_Renderer.SetBlendMode(kBlendAlpha);
        layout->design.SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
        layout->Render(x, y, player, labels);
    }
}
