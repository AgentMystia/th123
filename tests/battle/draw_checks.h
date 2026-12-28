#pragma once

namespace {

struct RecordedEdge {
    float x1, y1, x2, y2;
    D3DCOLOR color;
};

RecordedEdge lines[32];
int line_count;
RecordedEdge recovery_bar;
int bar_count;

void ExpectEdge(const RecordedEdge& edge, float x1, float y1, float x2, float y2, D3DCOLOR color) {
    assert(edge.color == color && edge.x1 == x1 && edge.y1 == y1);
    assert(edge.x2 == x2 && edge.y2 == y2);
}

} // namespace

void CRenderer::DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color) {
    assert(line_count < 32);
    const RecordedEdge line = {x1, y1, x2, y2, color};
    lines[line_count++] = line;
}

void CRenderer::DrawRect(float x, float y, float right, float bottom, D3DCOLOR color, bool filled) {
    assert(filled);
    const RecordedEdge bar = {x, y, right, bottom, color};
    recovery_bar = bar;
    ++bar_count;
}

namespace {

void TestOverlay() {
    CharacterFrameData frame;
    Hit object;
    object.attack_frame = &frame;
    object.collision_limit = 1;
    g_Camera.offset.x = 10;
    g_Camera.offset.y = 40;
    g_Camera.scale = 0.5f;

    const Box box = {2, 4, 10, 12};
    frame.hurtboxes.push_back(box);
    frame.hitboxes.push_back(box);
    CollisionSnapshot& state = object.snapshot;
    state.pushbox_storage = box;
    state.pushbox = &state.pushbox_storage;
    state.hurt_count = state.hit_count = 1;
    state.hurtboxes[0] = state.hitboxes[0] = box;
    state.hurt_edges[0] = 0;
    BoxEdges edges = {6, -2, 2, 10};
    state.hit_edges[0] = &edges;

    object.DrawCollision();
    assert(line_count == 12 && !bar_count);
    ExpectEdge(lines[0], 6, 22, 10, 22, 0xff00ffff);
    ExpectEdge(lines[7], 6, 26, 6, 22, 0xff0000ff);
    ExpectEdge(lines[8], 6, 22, 9, 21, 0xffff0000);
    ExpectEdge(lines[11], 10, 26, 7, 27, 0xffff0000);

    // Suppress the red outline during contact and when the hit count is exhausted.
    line_count = 0;
    object.collision = 2;
    object.DrawCollision();
    assert(line_count == 8);
    line_count = 0;
    object.collision = 0;
    object.collision_limit = 0;
    object.DrawCollision();
    assert(line_count == 8);
}

void TestRecoveryBar() {
    class Fighter : public CharacterEx {
    public:
        virtual void InitializeAction() {}
        virtual void Update() {}
        virtual bool HandleCustomEvent(int) { return false; }
        virtual void HandleInput() {}
        virtual void CpuInput() {}
        virtual void NoCardInput() {}
    };

    CharacterFrameData frame;
    Fighter fighter;
    fighter.direction = 1;
    fighter.attack_frame = &frame;
    fighter.owner = &fighter;
    fighter.position.x = 100;
    fighter.position.y = 20;
    fighter.snapshot.pushbox = 0;
    fighter.snapshot.hit_count = fighter.snapshot.hurt_count = 0;
    fighter.recovery_delay = 400;
    g_Camera.offset.x = 10;
    g_Camera.offset.y = 40;
    g_Camera.scale = 0.5f;
    line_count = 0;
    fighter.DrawCollision();
    assert(!line_count && bar_count == 1);
    ExpectEdge(recovery_bar, 55, 10, 205, 12, 0xffff0000);
    fighter.direction = -1;
    fighter.DrawCollision();
    assert(!line_count && bar_count == 2);
    ExpectEdge(recovery_bar, 55, 10, -145, 12, 0xffff0000);
}

} // namespace
