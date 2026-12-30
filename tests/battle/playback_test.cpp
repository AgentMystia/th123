#include "object_support.h"
#include "battle/effect_object.h"

#include <math.h>

namespace {

class Effect : public EffectObjectBase {
public:
    virtual void Update() {}
    virtual void InitializeAction() {}
};

void SetFrameFields(FrameData& frame, short duration, short texture) {
    frame.origin_x = 14;
    frame.origin_y = -9;
    frame.duration = duration;
    frame.texture = texture;
    frame.x = 7;
    frame.y = 9;
    frame.width = 32;
    frame.height = 28;
    frame.type = FrameData::kActualSize;
    frame.style = 0;
}

void TestPlayback() {
    FrameData frame;
    PatternData first;
    PatternData last;
    assert(first.frames.empty() && last.frames.empty());
    SetFrameFields(frame, 2, 0);
    first.frames.push_back(frame);
    SetFrameFields(frame, 1, 1);
    first.frames.push_back(frame);
    SetFrameFields(frame, 0, 2);
    last.frames.push_back(frame);
    first.previous = 0;
    first.next = &last;
    last.previous = &first;
    last.next = &first;
    first.loop = false;
    last.loop = false;

    std::vector<TextureHandle> textures;
    textures.push_back(100);
    textures.push_back(101);
    textures.push_back(102);
    std::map<int, PatternData*> patterns;
    patterns[25] = &first;
    Effect effect;
    effect.patterns = &patterns;
    effect.textures = &textures;
    effect.SetAction(25);
    assert(effect.action == 25 && effect.sequence == 0 && effect.frame_count == 2);
    assert(effect.duration == 2 && effect.sprite.texture == 100);
    assert(capture.x == 7 && capture.y == 9 && capture.width == 32 && capture.height == 28);
    effect.SetRect(0, 0, 32, 28);
    effect.SetUV(32, 28);
    assert(capture.uv_updates == 1 && capture.uv_x == 32 && capture.uv_y == 28);
    assert(!effect.Advance());
    assert(effect.frame == 0 && effect.frame_time == 1 && effect.sequence_time == 1);
    assert(!effect.Advance());
    assert(effect.frame == 1 && effect.frame_time == 0 && effect.sequence_time == 2);
    assert(effect.sprite.texture == 101 && effect.duration == 1);

    // The old sequence first visits frame zero. The subsequent sequence change
    // installs a second frame during the same tick.
    int commits = capture.commits;
    assert(!effect.Advance());
    assert(capture.commits == commits + 2);
    assert(effect.pattern == &last && effect.sequence == 1 && effect.sequence_time == 0);
    assert(effect.frame == 0 && effect.duration == 0 && effect.sprite.texture == 102);
    assert(effect.Advance());
    assert(effect.pattern == &first && effect.sequence == 0 && effect.sequence_time == 0);

    effect.SetAction(25, 1);
    assert(effect.pattern == &last && effect.frame_count == 1);
    last.loop = true;
    assert(!effect.Advance());
    assert(!effect.Advance());
    assert(effect.sequence_time == 2 && effect.pattern == &last);
    effect.PreviousSequence();
    assert(effect.sequence_time == 0 && effect.pattern == &first);
    effect.PreviousFrame();
    assert(effect.frame == 1 && effect.frame_data == &first.frames[1]);
    assert(effect.NextFrame());
    assert(effect.frame == 0 && effect.pattern == &first);

    assert(!effect.Advance());
    effect.PreviousSequence();
    assert(effect.sequence_time == 1 && effect.frame_time == 0);

    effect.owner = &effect;
    effect.Detach(0);
    assert(effect.owner == &effect);
    effect.Detach(&effect);
    assert(!effect.owner);

    effect.direction = -1;
    effect.position.x = 100;
    effect.position.y = 50;
    effect.layer = -1;
    effect.color = 0xff765432;
    int draws = capture.draws;
    effect.RenderLayer(1);
    assert(capture.draws == draws);
    effect.RenderLayer(-1);
    assert(capture.draws == draws + 1);
    assert(capture.blend == kBlendAlpha && effect.sprite.vertices[0].color == effect.color);
}

void TestAttackFrameAndMask() {
    CharacterFrameData frame;
    SetFrameFields(frame, 1, 0);
    CharacterPatternData pattern;
    pattern.frames.push_back(frame);
    pattern.previous = 0;
    pattern.next = &pattern;
    pattern.loop = false;
    std::map<int, CharacterPatternData*> patterns;
    patterns[300] = &pattern;
    std::vector<TextureHandle> textures(1, TextureHandle(123));

    Hit hit;
    hit.patterns = &patterns;
    hit.textures = &textures;
    hit.SetAction(300);
    assert(hit.starts == 1 && hit.attack_frame == &pattern.frames[0]);
    assert(hit.Advance());
    assert(hit.starts == 1);
    hit.attack_frame->type = FrameData::kDoubleSize;
    hit.SetAction(300, 0);
    assert(hit.starts == 2);
    assert(capture.scale_x == 2 && capture.scale_y == 2);

    FrameStyle* style = new FrameStyle;
    style->blend = kBlendAdd;
    style->color = 0x80402010;
    style->scale.x = 1.25f;
    style->scale.y = 2.5f;
    style->rotation.x = style->rotation.y = 0;
    style->rotation.z = 90;
    hit.attack_frame->type = FrameData::kStyled;
    hit.attack_frame->style = style;
    hit.SetFrame(0);
    assert(capture.scale_x == 1.25f && capture.scale_y == 2.5f);
    assert(capture.rotation_z == 90);
    hit.direction = 1;
    hit.position.x = 20;
    hit.position.y = 30;
    hit.color = 0xff001122;
    hit.Render();
    assert(capture.blend == kBlendAdd && hit.sprite.vertices[0].color == style->color);
    assert(capture.multiplier == hit.color);

    hit.SetMask(300);
    hit.SetMask(300);
    assert(hit.mask->sprite.texture == 123);
    assert(hit.mask->origin.x == 14 && hit.mask->origin.y == -9);
    assert(hit.mask->scale.x == 1 && hit.mask->scale.y == 1 && hit.mask->rotation == 0);
    hit.mask->position.x = hit.mask->position.y = 0;
    hit.mask->direction = 1;
    g_StencilValue = 250;
    capture.stencil_count = 0;
    hit.Render();
    assert(capture.stencil_count == 4 && g_StencilValue == 252);
    assert(capture.stencil[1].mode == kStencilWrite && capture.stencil[1].value == 252);
    assert(capture.stencil[2].mode == kStencilTest && capture.stencil[2].value == 251);
    capture.stencil_count = 0;
    hit.Render();
    assert(capture.stencil_count == 5 && g_StencilValue == 2);
    assert(capture.stencil[0].mode == kStencilClear);
    assert(capture.stencil[2].mode == kStencilWrite && capture.stencil[2].value == 2);

    hit.ClearMask();
    assert(!hit.mask);
    hit.ClearMask();
    capture.stencil_count = 0;
    hit.Render();
    assert(!capture.stencil_count);
    hit.SetMask(300);
    assert(hit.mask && hit.mask->sprite.texture == 123);
}

void TestPose() {
    Effect effect;
    FrameData frame;
    SetFrameFields(frame, 1, 0);
    effect.frame_data = &frame;
    effect.direction = -1;
    effect.center.x = 4;
    effect.center.y = 6;
    effect.position.x = 106;
    effect.position.y = 23;
    effect.scale.x = 1.5f;
    effect.scale.y = 3;
    effect.rotation.z = 30;
    effect.screen_space = true;
    effect.Transform();
    assert(capture.rotation_z == -30 && capture.pivot_x == -18 && capture.pivot_y == -15);
    assert(capture.scale_x == 1.5f && capture.scale_y == 3);
    assert(capture.translations == 2);
    assert(capture.positions_x[0] == 14 && capture.positions_y[0] == 9);
    assert(capture.positions_x[1] == 106 && capture.positions_y[1] == 23);

    effect.screen_space = false;
    g_Camera.offset.x = 11;
    g_Camera.offset.y = 15;
    g_Camera.scale = 0.75f;
    effect.Transform();
    assert(capture.translations == 3);
    assert(capture.positions_x[1] == 106 && capture.positions_y[1] == -23);
    assert(capture.positions_x[2] == 11 && capture.positions_y[2] == 15);
    assert(capture.scale_x == 0.75f && capture.scale_y == 0.75f);

    BackgroundManager background;
    g_BackgroundManager = &background;
    int draws = capture.draws;
    effect.RenderShadow();
    assert(!capture.shadows && capture.draws == draws);
    effect.shadow = true;
    effect.shadow_offset = 7;
    effect.RenderShadow();
    assert(capture.shadows == 1 && capture.shadow_y == -30);
    assert(capture.draws == draws + 1 && capture.positions_y[2] == 15);
    g_BackgroundManager = 0;

    CSelectObject item;
    assert(!item.handle.value && item.lifetime == 1 && !item.mask);
    item.frame_data = &frame;
    item.direction = 1;
    item.position.x = 84;
    item.position.y = 19;
    item.Transform();
    assert(capture.translations == 2);
    assert(capture.positions_x[0] == -14 && capture.positions_y[0] == 9);
    assert(capture.positions_x[1] == 84 && capture.positions_y[1] == 19);
}

void TestCamera() {
    Camera camera = kEmptyCamera;
    float x1 = 200, x2 = 440, y1 = 0, y2 = 0;
    camera.Initialize(&x1, &y1, &x2, &y2);
    assert(camera.scale == 1 && camera.position.x == 320 && camera.position.y == 0);
    assert(camera.left == 0 && camera.right == 640);
    assert(camera.top == 420 && camera.bottom == -60);

    // Tracking uses the original addresses as their values change.
    x2 = 1080;
    camera.Track();
    assert(camera.target.x == 640 && camera.target_scale == 2.0f / 3.0f);
    assert(camera.position.x == 320 && camera.scale == 1);
    camera.Update();
    assert(camera.scale > 0.93f && camera.scale < 0.94f);
    assert(camera.position.x > 340 && fabs(camera.left) < 0.0001f);

    camera.OverrideX(true, 1000);
    camera.OverrideY(true, 75);
    camera.OverrideScale(true, 0.25f);
    camera.Track();
    assert(camera.target.x == 960 && camera.target_scale == 0.5f);
    assert(camera.target.y < -60 && camera.target.y > -75);
    camera.Snap();
    assert(camera.target.y == 0);
    camera.Update();
    assert(camera.position.x == 640 && camera.position.y == 0);
    assert(camera.left == 0 && camera.right == kStageWidth);

    camera.OverrideX(false, 0);
    camera.OverrideY(false, 0);
    camera.OverrideScale(true, 1);
    camera.Snap();
    y1 = 300;
    y2 = 420;
    camera.Track();
    assert(camera.target.y == -300 && camera.midpoint.y == 360);
    y1 = 560;
    y2 = 450;
    camera.Track();
    assert(camera.target.y == -420);
    y1 = y2 = 0;
    camera.Snap();
    camera.Shake(2);
    camera.Update();
    assert(camera.shake.x == 2 && camera.shake.y == 0);
    assert(camera.shake_amplitude == 1.9f);
    assert(camera.shake_angle.x == 83 && camera.shake_angle.y == 107);

    // Changing actors mid-scene preserves the current shot and active shake.
    const float new_x1 = 400, new_y1 = 90, new_x2 = 600, new_y2 = 110;
    const float old_x = camera.position.x;
    camera.BindFighters(&new_x1, &new_y1, &new_x2, &new_y2);
    assert(camera.fighter_x[0] == &new_x1 && camera.fighter_y[0] == &new_y1);
    assert(camera.fighter_x[1] == &new_x2 && camera.fighter_y[1] == &new_y2);
    assert(camera.position.x == old_x && camera.lock_scale);
    assert(camera.shake.x == 2 && camera.shake_amplitude == 1.9f);
    camera.Track();
    assert(camera.midpoint.x == 500 && camera.midpoint.y == 100);

    camera.Shake(1);
    camera.Update();
    assert(camera.shake_amplitude == 0 && camera.shake.x == 0 && camera.shake.y == 0);
}

void TestEffectManager() {
    CEffectManager<CSelectObject> selection;
    selection.Load("sample", 3);
    assert(selection.pool.entries.size() == 3 && selection.pool.free_slots.size() == 3);
    assert(selection.active.empty());

    PatternData intro;
    PatternData idle;
    intro.frames.resize(1);
    idle.frames.resize(1);
    SetFrameFields(intro.frames[0], 1, 0);
    SetFrameFields(idle.frames[0], 2, 0);
    intro.previous = idle.previous = 0;
    intro.next = &intro;
    idle.next = &idle;
    intro.loop = false;
    idle.loop = true;
    selection.patterns[1] = &intro;
    selection.patterns[2] = &idle;
    g_EffectManager = &selection;

    Effect owner;
    Effect other;
    EffectObjectBase* first = owner.CreateEffect(1, 50, -10, -1, 3);
    EffectObjectBase* second = other.CreateEffect(2, 70, 15, 1, 4);
    ResourceHandle old = first->handle;
    assert(first->owner == &owner && first->action == 1 && first->direction == -1);
    assert(first->position.x == 50 && first->position.y == -10);
    assert(first->handle.parts.index == 2 && second->handle.parts.index == 1);
    assert(selection.active.size() == 2 && selection.pool.free_slots.size() == 1);
    int draws = capture.draws;
    selection.Draw(7);
    assert(capture.draws == draws);
    selection.Draw(3);
    assert(capture.draws == draws + 1 && capture.translate_x == 50);

    selection.Detach(&owner);
    assert(!first->owner && second->owner == &other);
    selection.Update();
    assert(first->action == 2 && second->frame_time == 1);
    first->lifetime = 0;
    selection.Update();
    assert(selection.active.size() == 1 && selection.active.front() == second);
    assert(!selection.pool.generations[old.parts.index]);

    // A handle from the old occupant cannot release the recycled slot.
    selection.pool.generation = 0xffff;
    EffectObjectBase* reused = owner.CreateEffect(2, 0, 0, 1, -1);
    assert(reused->handle.parts.index == old.parts.index);
    assert(reused->handle.parts.generation == 1 && reused->lifetime == 1);
    selection.pool.Free(old);
    assert(selection.pool.generations[old.parts.index] == 1);
    assert(selection.pool.free_slots.size() == 1);
    selection.ClearObjects();
    assert(selection.active.empty() && selection.pool.free_slots.size() == 3);
    assert(selection.textures.size() == 1);
    int releases = capture.releases;
    selection.Clear();
    assert(selection.textures.empty() && capture.releases == releases + 1);
    g_EffectManager = 0;
}

void TestParallax() {
    CSpriteEx sprite;
    Camera camera = kEmptyCamera;
    camera.scale = 2;
    camera.position.x = 490;
    camera.position.y = 80;
    camera.shake.x = -10;
    camera.shake.y = 20;
    camera.Apply(sprite, 0.5f, 0.25f);
    assert(capture.translate_x == 240 && capture.translate_y == 185);
    assert(capture.scale_x == 2 && capture.scale_y == 2);
    camera.Apply(sprite, 0, 0);
    assert(capture.translate_x == 160 && capture.translate_y == 210);
}

} // namespace

int main() {
    TestPlayback();
    TestAttackFrameAndMask();
    TestPose();
    TestCamera();
    TestParallax();
    TestEffectManager();
    return 0;
}
