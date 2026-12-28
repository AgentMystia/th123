#include "input/opening_script.h"
#include "graphics/texture.h"

OpeningLayer::OpeningLayer() {
    start_x = x = 0;
    start_y = y = 0;
    start_u = u = 0;
    start_v = v = 0;
    start_scale_x = scale_x = 1;
    start_scale_y = scale_y = 1;
    start_angle = angle = 0;
    interval = 1000;
    start_red = red = 255;
    start_green = green = 255;
    start_blue = blue = 255;
    start_alpha = alpha = 0;
    frame = 0;
}

OpeningLayer::~OpeningLayer() {
    while (textures.size() != 0) {
        g_TextureManager.Release(textures.front());
        textures.pop_front();
    }
}

OpeningScript::OpeningScript() {}
OpeningScript::~OpeningScript() {}

void OpeningScript::Clear() {
    cues.clear();
    layers.clear();
    layers_by_id.clear();
    script.Clear();
}
