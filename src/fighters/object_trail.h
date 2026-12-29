#pragma once

#include "graphics/renderer.h"
#include "graphics/sprite.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

#include <deque>

class AnimationObject;
class FrameData;

// The strip updates after its owner and renders before the sprite.
class ObjectTrail {
public:
    ObjectTrail();
    ~ObjectTrail();

    // Call once before advancing. The owner and its texture outlive the strip.
    void Initialize(AnimationObject* object, FrameData* frame, float half_width, int length,
                    int subdivisions, BlendMode mode);
    // Tint the entire allocated strip, including pairs that have not been sampled yet.
    void SetColor(unsigned long color);
    void Advance();
    void Draw();

    AnimationObject* owner;
    int max_samples;
    int steps;
    int unknown_0c;
    float radius;
    BlendMode blend;
    float uv_width;
    float uv_height;
    TextureHandle texture;
    bool sampling;
    char decay;

    // Newest samples first. Two points form the left and right edges of each cross-section.
    std::deque<D3DXVECTOR2> path;
    std::deque<D3DXVECTOR2> points;
    SpriteVertex* vertices;

private:
    ObjectTrail(const ObjectTrail&);
    ObjectTrail& operator=(const ObjectTrail&);
};

TH123_SIZE(ObjectTrail, 0x54);
TH123_OFFSET(ObjectTrail, blend, 0x14);
TH123_OFFSET(ObjectTrail, texture, 0x20);
TH123_OFFSET(ObjectTrail, path, 0x28);
TH123_OFFSET(ObjectTrail, points, 0x3c);
TH123_OFFSET(ObjectTrail, vertices, 0x50);
