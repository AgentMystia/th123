#include "object_support.h"
#include "battle/sprite_trail.h"

int main() {
    SpriteTrail trail;
    assert(trail.capacity == 15 && trail.interval == 5);
    trail.Pop();
    assert(trail.images.empty());
    trail.SetColorMask(0x00ff00ff);
    capture.record_trail = true;
    trail.Draw();
    assert(capture.samples == 0);

    // Start with a fully initialized quad. Add copies it, even when reused next tick.
    CSpriteEx source = CSpriteEx();
    source.vertices[0].color = 0xff112233;
    for (int i = 0; i < 16; ++i) {
        source.texture = i;
        trail.Add(source, static_cast<char>(i % 3));
    }
    assert(trail.images.size() == 15);
    assert(trail.images.front().sprite.texture == 1);
    assert(trail.images.back().sprite.texture == 15);
    trail.Draw();
    assert(capture.samples == 3);
    assert(capture.sample_texture[0] == 5 && capture.sample_blend[0] == kBlendSubtract);
    assert(capture.sample_texture[1] == 10 && capture.sample_blend[1] == kBlendAdd);
    assert(capture.sample_texture[2] == 15 && capture.sample_blend[2] == kBlendAlpha);
    assert(capture.sample_color[0] == 0x44110033);
    assert(capture.sample_color[1] == 0x99110033);
    assert(capture.sample_color[2] == 0xee110033);
    assert(trail.images.back().sprite.vertices[0].color == 0xff112233);

    trail.SetInterval(0);
    trail.Draw();
    trail.SetInterval(-1);
    trail.Draw();
    assert(capture.samples == 3);
    for (int i = 0; i < 12; ++i) {
        trail.Pop();
    }
    trail.SetInterval(1);
    trail.Draw();
    assert(capture.samples == 6);
    assert(capture.sample_texture[3] == 13 && capture.sample_color[3] == 0x00110033);
    assert(capture.sample_texture[5] == 15 && capture.sample_color[5] == 0x22110033);
    return 0;
}
