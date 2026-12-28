#include "framework/scenes.h"
#include "graphics/design_elements.h"
#include "graphics/renderer.h"

bool CTitle::Draw() {
    if (!g_Renderer.BeginScene()) {
        return false;
    }
    g_Renderer.SetFilterMode(kFilterLinear);
    layers[0].Draw(0.0f, 0.0f);

    if (layer_anchors[1]->offset.x < 128.0f) {
        layers[1].Draw(layer_anchors[1]->position.x + layer_anchors[1]->offset.x + 512.0f,
                       layer_anchors[1]->position.y);
    }
    layers[1].Draw(layer_anchors[1]->position.x + layer_anchors[1]->offset.x,
                   layer_anchors[1]->position.y);
    layers[1].Draw(layer_anchors[1]->position.x + layer_anchors[1]->offset.x - 512.0f,
                   layer_anchors[1]->position.y);
    layers[2].Draw(layer_anchors[2]->position.x,
                   layer_anchors[2]->position.y + layer_anchors[2]->offset.y);
    layers[3].Draw(layer_anchors[3]->position.x + layer_anchors[3]->offset.x,
                   layer_anchors[3]->position.y);
    layers[3].Draw(layer_anchors[3]->position.x + layer_anchors[3]->offset.x - 640.0f,
                   layer_anchors[3]->position.y);
    layers[4].Draw(layer_anchors[4]->position.x + layer_anchors[4]->offset.x,
                   layer_anchors[4]->position.y);
    layers[4].Draw(layer_anchors[4]->position.x + layer_anchors[4]->offset.x - 768.0f,
                   layer_anchors[4]->position.y);

    gear.transform.rotation = highlight->offset.y * 1.2f;
    gear.SetColor(0xff000000);
    gear.Draw(gear_anchor->position.x + 4.0f, gear_anchor->position.y + highlight->offset.y + 4.0f);
    gear.SetColor(0xffffffff);
    gear.Draw(gear_anchor->position.x, gear_anchor->position.y + highlight->offset.y);
    design.Draw();
    for (int i = 0; i < kCommandCount; ++i) {
        labels.Draw(label_anchor->position.x + label_anchor->offset.x,
                       i * row_height + label_anchor->position.y, 0, i);
    }
    selected_label.Draw(label_anchor->position.x + label_anchor->offset.x,
                   cursor.index * row_height + label_anchor->position.y, 0, cursor.index);
    if (state == kOpening) {
        opening.Draw();
    }
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.EndScene();
    return true;
}
