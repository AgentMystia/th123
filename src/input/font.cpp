#include "input/font.h"

CFont::CFont() {
    dc = NULL;
    font = NULL;
    previous = NULL;
    destination = NULL;
    gradient = NULL;
    base_gradient = NULL;
}

CFont::~CFont() {
    while (!gradients.empty()) {
        delete[] gradients.front();
        gradients.pop_front();
    }
    if (base_gradient) {
        delete[] base_gradient;
        base_gradient = NULL;
    }
}

void CFont::SetStyle(const FontStyle& config) {
    style = config;
    if (style.red_top == style.red_bottom && style.green_top == style.green_bottom &&
        style.blue_top == style.blue_bottom) {
        color = (style.red_top << 16) | (style.green_top << 8) | style.blue_top;
    } else {
        if (base_gradient) {
            delete[] base_gradient;
        }
        base_gradient = new unsigned[style.height];
        int last = style.height - 1;
        for (int i = 0; i <= last; ++i) {
            int r = style.red_top + (style.red_bottom - style.red_top) * i / last;
            int g = style.green_top + (style.green_bottom - style.green_top) * i / last;
            int b = style.blue_top + (style.blue_bottom - style.blue_top) * i / last;
            base_gradient[i] = (r << 16) | (g << 8) | b;
        }
        gradient = base_gradient;
    }
    while (!gradients.empty()) {
        delete[] gradients.front();
        gradients.pop_front();
    }
}
