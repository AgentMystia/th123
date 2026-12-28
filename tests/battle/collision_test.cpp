#define TH123_TEST_COLLISION_RENDER
#include "object_support.h"
#include "draw_checks.h"

namespace {

void TestAttackObjectLifetime() {
    Hit first;
    Hit last;
    {
        Hit parent;
        first.parent = &parent;
        last.parent = &parent;
        parent.children.push_back(&first);
        {
            Hit middle;
            middle.parent = &parent;
            parent.children.push_back(&middle);
            parent.children.push_back(&last);
        }
        assert(parent.children.size() == 2);
        assert(parent.children.front() == &first && parent.children.back() == &last);
        assert(first.parent == &parent && last.parent == &parent);
    }
    assert(!first.parent && !last.parent);
}

void TestGeometry() {
    Hit hit;
    const Box local = {-3, -5, 9, 4};
    Box placed;
    hit.SetVelocity(90, 5);
    assert(hit.speed.x == 0 && hit.speed.y == -5);
    SeedRandom(0);
    assert(hit.RandomBetween(-5, 5) == 0);
    hit.position.x = 10.25f;
    hit.position.y = -2.75f;
    hit.direction = 1;
    hit.PlaceBox(local, placed);
    assert(placed.x1 == 8 && placed.x2 == 20 && placed.y1 == -3 && placed.y2 == 6);
    hit.direction = -1;
    hit.PlaceBox(local, placed);
    assert(placed.x1 == 2 && placed.x2 == 14 && placed.y1 == -3 && placed.y2 == 6);
    hit.PlaceDiagonal(local, placed);
    assert(placed.x1 == 2 && placed.x2 == 14 && placed.y1 == 6 && placed.y2 == -3);

    BoxEdges edges;
    hit.RotateBox(local, 0, 0, 0, placed, edges);
    assert(placed.x1 == -3 && placed.y1 == 4 && placed.x2 == 9 && placed.y2 == -5);
    assert(edges.upper_x == 0 && edges.upper_y == -9);
    assert(edges.lower_x == 12 && edges.lower_y == 0);
    hit.RotateBox(local, 90, 1, 2, placed, edges);
    assert(placed.x1 == -1 && placed.y1 == -2 && placed.x2 == 8 && placed.y2 == 10);
    hit.RotateBox(local, 180, 0, 0, placed, edges);
    assert(placed.x1 == -9 && placed.y1 == -4 && placed.x2 == 3 && placed.y2 == 5);
    hit.RotateBox(local, 270, 0, 0, placed, edges);
    assert(placed.x1 == -5 && placed.y1 == 3 && placed.x2 == 4 && placed.y2 == -9);
    hit.RotateBox(local, 225, 0, 0, placed, edges);
    assert(placed.x1 == -9 && placed.y1 == -3 && placed.x2 == 4 && placed.y2 == 0);
    hit.RotateBox(local, 45, 0, 0, placed, edges);
    assert(placed.x1 == -4 && placed.y1 == 0 && placed.x2 == 9 && placed.y2 == 3);

    hit.SetGroundHeight(-4, 1.9f, 7);
    hit.SetGroundHeight(1279, 1400, 9);
    hit.SetGroundHeight(400, 100, 3);
    assert(g_GroundHeight[0] == 7 && g_GroundHeight[1] == 7 && g_GroundHeight[2] == 0);
    assert(g_GroundHeight[200] == 0 && g_GroundHeight[1279] == 9);
}

void ExpectBox(const Box& box, int x1, int y1, int x2, int y2) {
    assert(box.x1 == x1 && box.y1 == y1 && box.x2 == x2 && box.y2 == y2);
}

void ExpectEdges(const BoxEdges* edges, int upper_x, int upper_y, int lower_x, int lower_y) {
    assert(edges);
    assert(edges->upper_x == upper_x && edges->upper_y == upper_y);
    assert(edges->lower_x == lower_x && edges->lower_y == lower_y);
}

void TestCollisionSnapshot() {
    const Box local = {-3, -5, 9, 4};
    const Box diagonal = {2, 9, 11, 0};
    const BoxEdges edges = {3, -4, 8, 7};

    CharacterFrameData first;
    first.pushbox = new Box(local);
    first.hurtboxes.push_back(local);
    first.hitboxes.push_back(local);
    first.hit_edges.push_back(0);
    first.hitboxes.push_back(diagonal);
    first.hit_edges.push_back(new BoxEdges(edges));

    CharacterFrameData rotated;
    rotated.hurtboxes.push_back(local);
    rotated.hitboxes.push_back(local);
    rotated.hit_edges.push_back(0);
    rotated.frame_flags = CharacterFrameData::kRotateHitboxes |
                          CharacterFrameData::kRotateHurtboxes |
                          CharacterFrameData::kExtraHurtbox;

    Hit hit;
    CollisionSnapshot& state = hit.snapshot;
    assert(!state.frame && !state.pushbox && !hit.extra_box);
    assert(state.hurt_count == 0 && state.hit_count == 0);
    assert(!state.hit_edges[0] && !state.hurt_edges[4]);
    hit.pattern = 0;
    hit.hp = 9200;
    hit.action = 302;
    hit.collision = 2;
    hit.collision_limit = 3;
    hit.attack_frame = &first;
    hit.position.x = 10.25f;
    hit.position.y = -2.75f;
    hit.direction = 1;
    hit.UpdateCollision();
    assert(state.frame == &first && state.hp == 9200 && state.action == 302);
    assert(state.direction == 1 && state.collision == 2 && state.collision_limit == 3);
    assert(state.hurt_count == 1 && state.hit_count == 2);
    assert(!state.hit_edges[0] && !state.hurt_edges[0]);
    assert(state.pushbox && state.pushbox != first.pushbox);
    ExpectBox(*state.pushbox, 8, -3, 20, 6);
    ExpectBox(state.hitboxes[0], 8, -3, 20, 6);
    ExpectBox(state.hurtboxes[0], 8, -3, 20, 6);
    ExpectBox(state.hitboxes[1], 13, 11, 22, 2);
    ExpectEdges(state.hit_edges[1], 3, -4, 8, 7);

    // Moving or turning on the same frame still updates the world coordinates.
    hit.direction = -1;
    hit.position.x = 12;
    hit.UpdateCollision();
    ExpectBox(*state.pushbox, 3, -3, 15, 6);
    ExpectBox(state.hitboxes[1], 1, 2, 10, 11);
    ExpectEdges(state.hit_edges[1], 8, -7, 3, 4);
    ExpectEdges(first.hit_edges[1], 3, -4, 8, 7);

    hit.attack_frame = &rotated;
    hit.direction = 1;
    hit.center.x = 1.9f;
    hit.center.y = -2.1f;
    hit.rotation.z = 90.5f;
    const ExtraBox extra = {local, 0, 0, 0};
    hit.extra_box = new ExtraBox(extra);
    hit.UpdateCollision();
    assert(state.frame == &rotated && !state.pushbox);
    assert(state.hurt_count == 2 && state.hit_count == 2);
    ExpectBox(state.hurtboxes[0], 11, 0, 20, 12);
    ExpectBox(state.hitboxes[0], 11, 0, 20, 12);
    ExpectEdges(state.hit_edges[0], 9, 0, 0, 12);
    ExpectEdges(state.hurt_edges[0], 9, 0, 0, 12);
    assert(!state.hit_edges[1] && !state.hurt_edges[1]);
    ExpectBox(state.hitboxes[1], 9, -3, 21, 6);
    ExpectBox(state.hurtboxes[1], 9, -3, 21, 6);

    hit.extra_box->angle = 270;
    hit.direction = -1;
    hit.UpdateCollision();
    ExpectBox(state.hitboxes[1], 8, -7, 17, 5);
    ExpectBox(state.hurtboxes[1], 8, -7, 17, 5);
    assert(state.hit_edges[1] == state.hurt_edges[1]);
    ExpectEdges(state.hit_edges[1], 9, 0, 0, 12);
    ExpectEdges(state.hurt_edges[0], 0, -12, 9, 0);
}

} // namespace

int main() {
    TestAttackObjectLifetime();
    TestGeometry();
    TestCollisionSnapshot();
    TestOverlay();
    TestRecoveryBar();
    return 0;
}
