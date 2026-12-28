#include "framework/scenes.h"
#include "graphics/design_elements.h"
#include "core/math.h"

#include <math.h>

static float SlideProgress(int frame) {
    if (frame <= 0) {
        return 0.0f;
    }
    if (frame >= CTitle::kSlideFrames) {
        return 1.0f;
    }
    return Square(frame / static_cast<float>(CTitle::kSlideFrames));
}

void CTitle::Animate() {
    if (state == kCommands) {
        ++slide;
        const float damping = 0.8f;
        highlight->offset.y = highlight->offset.y * damping
                            + cursor.index * row_height * (1.0f - damping);
        float progress = SlideProgress(slide);
        headings[0]->visible = true;
        headings[1]->visible = true;
        panel->visible = true;
        headings[0]->offset.x = 80.0f * progress;
        headings[1]->offset.x = 80.0f * progress;
        panel->offset.x = (progress - 1.0f) * 160.0f;
        label_anchor->offset.x = (progress - 1.0f) * 160.0f;
    }
    ++frame;
    layer_anchors[1]->offset.x += 0.05f;
    if (layer_anchors[1]->offset.x > 512.0f) {
        layer_anchors[1]->offset.x -= 512.0f;
    }
    layer_anchors[2]->offset.y = fabsf(Sin(frame) * 3.0f);
    layers[2].transform.rotation = Sin(frame) * 3.0f;
    layer_anchors[3]->offset.x += 0.1f;
    if (layer_anchors[3]->offset.x > 640.0f) {
        layer_anchors[3]->offset.x -= 640.0f;
    }
    layer_anchors[4]->offset.x += 0.2f;
    if (layer_anchors[4]->offset.x > 768.0f) {
        layer_anchors[4]->offset.x -= 768.0f;
    }
}
