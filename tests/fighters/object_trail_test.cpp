#include "../battle/test_support.h"

#include "fighters/character_object.h"
#include "fighters/object_trail.h"
#include "../support/direct_input_stub.h"

#include <math.h>

#pragma comment(lib, "d3dx9.lib")

namespace {

class Owner : public CharacterObjectExBase {
public:
    virtual void InitializeAction() { assert(false); }
    virtual void Update() { assert(false); }
    virtual CharacterObject* Spawn(short, float, float, char, char, const float*, int) {
        assert(false);
        return 0;
    }
    virtual CharacterObject* SpawnChild(short, float, float, char, char, const float*, int) {
        assert(false);
        return 0;
    }
};

static unsigned int draws;
static unsigned int triangles;
static SpriteVertex submitted[14];

static void Close(float actual, float expected) {
    assert(fabs(actual - expected) < 0.0001);
}

static void CheckPair(const ObjectTrail& trail, int index, float x, float y) {
    const D3DXVECTOR2& a = trail.points[2 * index];
    const D3DXVECTOR2& b = trail.points[2 * index + 1];
    Close((a.x + b.x) * 0.5f, x);
    Close((a.y + b.y) * 0.5f, y);
    const D3DXVECTOR2 edge = b - a;
    Close(D3DXVec2Length(&edge), 2 * trail.radius);
}

} // namespace

void CRenderer::Draw(TextureHandle texture, D3DPRIMITIVETYPE type, unsigned int count,
                     const void* vertices, unsigned int stride, DWORD fvf) {
    assert(texture == g_CardBannerTexture);
    assert(type == D3DPT_TRIANGLESTRIP && count + 2 <= 14);
    assert(stride == sizeof(SpriteVertex));
    assert(fvf == (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1));
    assert(capture.blend == kBlendAdd && capture.filter == kFilterLinear);
    ++draws;
    triangles = count;
    memcpy(submitted, vertices, stride * (count + 2));
}

int main() {
    std::vector<TextureHandle> textures;
    CharacterPatternData full, cropped;
    std::map<int, CharacterPatternData*> patterns;
    Owner owner;
    textures.push_back(0);
    textures.push_back(g_CardBannerTexture);
    owner.textures = &textures;
    owner.position.x = owner.position.y = 0;
    CharacterFrameData frame;
    frame.texture = 1;
    frame.width = 290;
    frame.height = 40;
    full.frames.push_back(frame);
    frame.width = 145;
    frame.height = 20;
    cropped.frames.push_back(frame);
    cropped.frames.push_back(full.frames[0]);
    patterns[990] = &full;
    patterns[991] = &cropped;
    owner.patterns = &patterns;

    assert(!owner.trail);
    owner.SetTrailAlpha(0x7f);
    assert(!owner.trail);
    owner.SetTrail(990, 2, 4, 1, kBlendAlpha);
    assert(owner.trail->owner == &owner && owner.trail->texture == g_CardBannerTexture);
    assert(owner.trail->uv_width == 1 && owner.trail->uv_height == 1);
    assert(owner.trail->radius == 2 && owner.trail->blend == kBlendAlpha);

    // Select the larger second frame, then use the default first frame.
    owner.SetTrail(991, 1, 5, 120, 1, kBlendAdd);
    assert(owner.trail->uv_width == 1 && owner.trail->uv_height == 1);
    assert(owner.trail->radius == 5 && owner.trail->max_samples == 120);
    owner.SetTrail(991, 1, 3, 2, kBlendAdd);
    ObjectTrail& trail = *owner.trail;
    assert(trail.owner == &owner && trail.max_samples == 3 && trail.steps == 2);
    assert(trail.radius == 1 && trail.blend == kBlendAdd);
    assert(trail.path.size() == 1 && trail.points.size() == 2);
    assert(trail.uv_width == 0.5f && trail.uv_height == 0.5f);
    assert(trail.sampling && trail.decay == 0);
    trail.Draw();
    assert(!draws);

    // At this point only two of the fourteen vertices have a position.
    // The tint also applies to the six pairs that will grow in later.
    trail.SetColor(0x92345678);
    for (int i = 0; i < 14; ++i) {
        assert(trail.vertices[i].color == 0x92345678);
    }
    owner.SetTrailAlpha(0);
    assert(trail.vertices[0].color == 0x00ffffff);
    owner.SetTrailAlpha(0xff);
    assert(trail.vertices[13].color == 0xffffffff);

    owner.position.x = 4;
    trail.Advance();
    assert(trail.path.size() == 2 && trail.points.size() == 6);
    CheckPair(trail, 0, 4, 0);
    CheckPair(trail, 1, 2, 0);
    CheckPair(trail, 2, 0, 0);

    g_Camera.offset.x = 2;
    g_Camera.offset.y = 3;
    g_Camera.scale = 2;
    trail.Draw();
    assert(draws == 1 && triangles == 4 && capture.filter == kFilterPoint);
    assert(submitted[0].x == 12 && submitted[0].y == 8);
    assert(submitted[1].x == 12 && submitted[1].y == 4);
    for (int i = 0; i < 6; ++i) {
        assert(submitted[i].z == 0 && submitted[i].rhw == 1);
        assert(submitted[i].color == 0xffffffff);
        assert(submitted[i].u == (i % 2) * 0.5f);
        Close(submitted[i].v, (i / 2) / 6.0f);
    }

    // A new sample changes the previous segment as well as the leading one.
    owner.position.x = 8;
    owner.position.y = 4;
    trail.Advance();
    assert(trail.points.size() == 10);
    CheckPair(trail, 1, 7, 2.5f);
    CheckPair(trail, 3, 1, -0.5f);

    owner.position.x = 12;
    trail.Advance();
    assert(trail.path.size() == 4 && trail.points.size() == 14);
    CheckPair(trail, 0, 12, 4);
    owner.position.x = 16;
    trail.Advance();
    assert(trail.path.size() == 4 && trail.points.size() == 14);
    CheckPair(trail, 0, 16, 4);
    CheckPair(trail, 6, 4, 0);
    owner.SetTrailAlpha(0x80);
    trail.Draw();
    assert(draws == 2 && triangles == 12);
    for (int i = 0; i < 14; ++i) {
        assert(submitted[i].color == 0x80ffffff);
    }

    trail.sampling = false;
    trail.decay = 1;
    trail.Advance();
    assert(trail.path.size() == 3 && trail.points.size() == 10);
    trail.Advance();
    trail.Advance();
    assert(trail.path.size() == 1 && trail.points.size() == 2);
    trail.Draw();
    assert(draws == 2);
    trail.Advance();
    assert(trail.path.empty() && trail.points.empty());

    trail.sampling = true;
    trail.decay = 0;
    trail.Advance();
    assert(trail.path.size() == 1 && trail.points.size() == 2);
    owner.ClearTrail();
    owner.SetTrailAlpha(1);
    assert(!owner.trail);
    return 0;
}
