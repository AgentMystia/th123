#pragma once

#include "core/math.h"

template<class Quad>
static __forceinline void PlaceQuad(Quad& quad, float x, float y) {
    quad.vertices[0].x = x - quad.transform.origin.x * quad.transform.scale.x - 0.5f;
    quad.vertices[0].y = y - quad.transform.origin.y * quad.transform.scale.y - 0.5f;
    quad.vertices[1].x = quad.vertices[0].x + quad.width * quad.transform.scale.x;
    quad.vertices[1].y = quad.vertices[0].y;
    quad.vertices[2].x = quad.vertices[0].x;
    quad.vertices[2].y = quad.vertices[0].y + quad.height * quad.transform.scale.y;
    quad.vertices[3].x = quad.vertices[1].x;
    quad.vertices[3].y = quad.vertices[2].y;
}

template<class Quad>
static __forceinline void RotateQuad(Quad& quad, float x, float y) {
    if (quad.transform.rotation != 0) {
        float c = Cos(quad.transform.rotation);
        float s = Sin(quad.transform.rotation);
        for (int i = 0; i < 4; ++i) {
            float px = quad.vertices[i].x;
            float py = quad.vertices[i].y;
            quad.vertices[i].x = x + (px - x) * c - (py - y) * s;
            quad.vertices[i].y = y + (px - x) * s + (py - y) * c;
        }
    }
}
