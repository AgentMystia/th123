#include "battle/attack_object.h"

#include "core/math.h"

#include <cmath>

namespace {

// Truncate each projected component separately before combining them. Rounding
// the final coordinate would move some corners by a pixel.
int RotateX(int x, int y, short pivot_x, short pivot_y, float cosine, float sine) {
    return int((x - pivot_x) * cosine) - int((y - pivot_y) * sine) + pivot_x;
}

int RotateY(int x, int y, short pivot_x, short pivot_y, float cosine, float sine) {
    return int((x - pivot_x) * sine) + int((y - pivot_y) * cosine) + pivot_y;
}

} // namespace

void AttackObject::PlaceBox(const Box& local, Box& world) {
    if (direction == 1) {
        world.x1 = static_cast<int>(std::ceil(position.x)) + local.x1;
        world.x2 = static_cast<int>(std::ceil(position.x)) + local.x2;
    } else {
        world.x1 = static_cast<int>(std::ceil(position.x)) - local.x2;
        world.x2 = static_cast<int>(std::ceil(position.x)) - local.x1;
    }
    world.y1 = local.y1 - static_cast<int>(std::ceil(position.y));
    world.y2 = local.y2 - static_cast<int>(std::ceil(position.y));
}

void AttackObject::PlaceDiagonal(const Box& local, Box& world) {
    if (direction == 1) {
        world.x1 = static_cast<int>(std::ceil(position.x)) + local.x1;
        world.x2 = static_cast<int>(std::ceil(position.x)) + local.x2;
        world.y1 = local.y1 - static_cast<int>(std::ceil(position.y));
        world.y2 = local.y2 - static_cast<int>(std::ceil(position.y));
    } else {
        world.x1 = static_cast<int>(std::ceil(position.x)) - local.x2;
        world.x2 = static_cast<int>(std::ceil(position.x)) - local.x1;
        world.y1 = local.y2 - static_cast<int>(std::ceil(position.y));
        world.y2 = local.y1 - static_cast<int>(std::ceil(position.y));
    }
}

void AttackObject::RotateBox(const Box& box, short angle, short pivot_x, short pivot_y,
                             Box& diagonal, BoxEdges& edges) {
    float cosine = Cos(angle);
    float sine = Sin(angle);
    // The quadrant determines which original corner becomes the left endpoint.
    // In each case the two edge vectors start at that same corner.
    if (sine >= 0) {
        if (cosine >= 0) {
            diagonal.x1 = RotateX(box.x1, box.y2, pivot_x, pivot_y, cosine, sine);
            diagonal.y1 = RotateY(box.x1, box.y2, pivot_x, pivot_y, cosine, sine);
            diagonal.x2 = RotateX(box.x2, box.y1, pivot_x, pivot_y, cosine, sine);
            diagonal.y2 = RotateY(box.x2, box.y1, pivot_x, pivot_y, cosine, sine);
            edges.upper_x = int(box.Height() * sine);
            edges.upper_y = -int(box.Height() * cosine);
            edges.lower_x = int(box.Width() * cosine);
            edges.lower_y = int(box.Width() * sine);
        } else {
            diagonal.x1 = RotateX(box.x2, box.y2, pivot_x, pivot_y, cosine, sine);
            diagonal.y1 = RotateY(box.x2, box.y2, pivot_x, pivot_y, cosine, sine);
            diagonal.x2 = RotateX(box.x1, box.y1, pivot_x, pivot_y, cosine, sine);
            diagonal.y2 = RotateY(box.x1, box.y1, pivot_x, pivot_y, cosine, sine);
            edges.upper_x = -int(box.Width() * cosine);
            edges.upper_y = -int(box.Width() * sine);
            edges.lower_x = int(box.Height() * sine);
            edges.lower_y = -int(box.Height() * cosine);
        }
    } else if (cosine >= 0) {
        diagonal.x1 = RotateX(box.x1, box.y1, pivot_x, pivot_y, cosine, sine);
        diagonal.y1 = RotateY(box.x1, box.y1, pivot_x, pivot_y, cosine, sine);
        diagonal.x2 = RotateX(box.x2, box.y2, pivot_x, pivot_y, cosine, sine);
        diagonal.y2 = RotateY(box.x2, box.y2, pivot_x, pivot_y, cosine, sine);
        edges.upper_x = int(box.Width() * cosine);
        edges.upper_y = int(box.Width() * sine);
        edges.lower_x = -int(box.Height() * sine);
        edges.lower_y = int(box.Height() * cosine);
    } else {
        diagonal.x1 = RotateX(box.x2, box.y1, pivot_x, pivot_y, cosine, sine);
        diagonal.y1 = RotateY(box.x2, box.y1, pivot_x, pivot_y, cosine, sine);
        diagonal.x2 = RotateX(box.x1, box.y2, pivot_x, pivot_y, cosine, sine);
        diagonal.y2 = RotateY(box.x1, box.y2, pivot_x, pivot_y, cosine, sine);
        edges.upper_x = -int(box.Height() * sine);
        edges.upper_y = int(box.Height() * cosine);
        edges.lower_x = -int(box.Width() * cosine);
        edges.lower_y = -int(box.Width() * sine);
    }
}

namespace {

// A sprite center uses positive Y up. Local box coordinates use positive Y down.
__forceinline void RotateFrameBox(AttackObject& object, const Box& box,
                                  Box& diagonal, BoxEdges& edges) {
    object.RotateBox(box, static_cast<short>(object.rotation.z),
                     static_cast<short>(object.center.x),
                     -static_cast<short>(object.center.y), diagonal, edges);
}

__forceinline void StoreEdges(char direction, const BoxEdges& edges, BoxEdges*& target) {
    if (direction > 0) {
        *target = edges;
    } else {
        target->upper_x = edges.lower_x;
        target->upper_y = -edges.lower_y;
        target->lower_x = edges.upper_x;
        target->lower_y = -edges.upper_y;
    }
}

} // namespace

void AttackObject::UpdateCollision() {
    snapshot.hp = hp;
    snapshot.collision = collision;
    snapshot.collision_limit = collision_limit;
    snapshot.action = action;
    snapshot.direction = direction;
    snapshot.pattern = pattern;
    // The frame fixes which edge pointers are live. The box coordinates below
    // still change with position, facing and rotation on every tick.
    if (snapshot.frame != attack_frame) {
        snapshot.frame = attack_frame;
        snapshot.hit_count = static_cast<char>(attack_frame->hitboxes.size());
        snapshot.hurt_count = static_cast<char>(attack_frame->hurtboxes.size());
        for (int i = 0; i < snapshot.hit_count; ++i) {
            if (!attack_frame->hit_edges[i] &&
                !(attack_frame->frame_flags & CharacterFrameData::kRotateHitboxes)) {
                snapshot.hit_edges[i] = 0;
            } else {
                snapshot.hit_edges[i] = &snapshot.hit_edge_storage[i];
            }
        }
        for (int i = 0; i < snapshot.hurt_count; ++i) {
            if (attack_frame->frame_flags & CharacterFrameData::kRotateHurtboxes) {
                snapshot.hurt_edges[i] = &snapshot.hurt_edge_storage[i];
            } else {
                snapshot.hurt_edges[i] = 0;
            }
        }
    }

    Box diagonal;
    BoxEdges edges;
    for (int i = 0; i < static_cast<int>(attack_frame->hitboxes.size()); ++i) {
        if (attack_frame->hit_edges[i]) {
            PlaceDiagonal(attack_frame->hitboxes.at(i), snapshot.hitboxes[i]);
            if (direction > 0) {
                *snapshot.hit_edges[i] = *attack_frame->hit_edges[i];
            } else {
                snapshot.hit_edges[i]->upper_x = attack_frame->hit_edges[i]->lower_x;
                snapshot.hit_edges[i]->upper_y = -attack_frame->hit_edges[i]->lower_y;
                snapshot.hit_edges[i]->lower_x = attack_frame->hit_edges[i]->upper_x;
                snapshot.hit_edges[i]->lower_y = -attack_frame->hit_edges[i]->upper_y;
            }
        } else if (attack_frame->frame_flags & CharacterFrameData::kRotateHitboxes) {
            RotateFrameBox(*this, attack_frame->hitboxes.at(i), diagonal, edges);
            PlaceDiagonal(diagonal, snapshot.hitboxes[i]);
            StoreEdges(direction, edges, snapshot.hit_edges[i]);
        } else {
            PlaceBox(attack_frame->hitboxes.at(i), snapshot.hitboxes[i]);
        }
    }

    if (attack_frame->frame_flags & CharacterFrameData::kRotateHurtboxes) {
        for (int i = 0; i < static_cast<int>(attack_frame->hurtboxes.size()); ++i) {
            RotateFrameBox(*this, attack_frame->hurtboxes.at(i), diagonal, edges);
            PlaceDiagonal(diagonal, snapshot.hurtboxes[i]);
            StoreEdges(direction, edges, snapshot.hurt_edges[i]);
        }
    } else {
        for (int i = 0; i < static_cast<int>(attack_frame->hurtboxes.size()); ++i) {
            PlaceBox(attack_frame->hurtboxes.at(i), snapshot.hurtboxes[i]);
        }
    }

    if (extra_box) {
        char index = static_cast<char>(attack_frame->hitboxes.size());
        snapshot.hit_count = index + 1;
        if (extra_box->angle) {
            snapshot.hit_edges[index] = &snapshot.hit_edge_storage[index];
            RotateBox(extra_box->box, extra_box->angle, extra_box->pivot_x, extra_box->pivot_y,
                      diagonal, edges);
            PlaceDiagonal(diagonal, snapshot.hitboxes[index]);
            StoreEdges(direction, edges, snapshot.hit_edges[index]);
        } else {
            snapshot.hit_edges[index] = 0;
            PlaceBox(extra_box->box, snapshot.hitboxes[index]);
        }
        if (attack_frame->frame_flags & CharacterFrameData::kExtraHurtbox) {
            int hurt_index = static_cast<int>(attack_frame->hurtboxes.size());
            // The original publishes the hit count here, even if the two frame
            // vectors have different lengths. Placement still uses the hurt index.
            snapshot.hurt_count = index + 1;
            snapshot.hurtboxes[hurt_index] = snapshot.hitboxes[index];
            snapshot.hurt_edges[hurt_index] = snapshot.hit_edges[index];
        }
    }

    if (attack_frame->pushbox) {
        snapshot.pushbox = &snapshot.pushbox_storage;
        PlaceBox(*attack_frame->pushbox, snapshot.pushbox_storage);
    } else {
        snapshot.pushbox = 0;
    }
}
