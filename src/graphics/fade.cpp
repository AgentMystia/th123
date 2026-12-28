#include "graphics/fade.h"

bool CFade::Initialize() {
    frame = 0;
    color = 0;
    return true;
}

void CFade::Shutdown() {}

bool CFade::Update() {
    if (frame == kEndFrame) {
        frame = 0;
        color = 0;
    }
    if (frame) {
        ++frame;
    }
    return true;
}

bool CFade::FadeOut() {
    if (frame == kOpaqueFrame) {
        return true;
    }
    if (frame > kOpaqueFrame) {
        frame = kEndFrame - frame;
    }
    ++frame;
    return false;
}

bool CFade::Draw() {
    if (!frame) {
        return true;
    }
    if (g_Renderer.BeginScene()) {
        unsigned int alpha = frame > kOpaqueFrame
            ? (kEndFrame - frame) * 255 / kOpaqueFrame
            : frame * 255 / kOpaqueFrame;
        g_Renderer.DrawRect(0, 0, 640, 480, color | (alpha << 24), true);
        g_Renderer.EndScene();
        return true;
    }
    return false;
}
