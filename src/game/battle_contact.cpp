#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/effect_manager.h"
#include "battle/info_manager.h"

#include <cstring>

void CBattleManagerBase::ResetCombo(Character* attacker, Character* target) {
    target->previous_hp = target->hp;
    target->limit = 0;
    attacker->combo_hits = 0;
    attacker->combo_rate = 1.0f;
    attacker->combo_damage = 0;
    attacker->combo_limit = 0;
    attacker->combo_flags = 0;
    g_InfoManager->combos[attacker->player_index].Reset();
}

void CBattleManagerBase::ResetOverlap() {
    overlap.x1 = -10000;
    overlap.y1 = -10000;
    overlap.x2 = 10000;
    overlap.y2 = 10000;
}

template <class Rect>
static __forceinline void ClipX(Box& limits, const Rect& box) {
    if (box.x1 < box.x2) {
        if (limits.x1 < box.x1)
            limits.x1 = static_cast<int>(box.x1);
        if (limits.x2 > box.x2)
            limits.x2 = static_cast<int>(box.x2);
    } else {
        if (limits.x1 < box.x2)
            limits.x1 = static_cast<int>(box.x2);
        if (limits.x2 > box.x1)
            limits.x2 = static_cast<int>(box.x1);
    }
}

template <class Rect>
static __forceinline void ClipToBoxes(Box& limits, const Rect& first, const Rect& second) {
    ClipX(limits, first);
    ClipX(limits, second);
    if (limits.y1 < first.y1)
        limits.y1 = static_cast<int>(first.y1);
    if (limits.y1 < second.y1)
        limits.y1 = static_cast<int>(second.y1);
    if (limits.y2 > first.y2)
        limits.y2 = static_cast<int>(first.y2);
    if (limits.y2 > second.y2)
        limits.y2 = static_cast<int>(second.y2);
}

void CBattleManagerBase::IncludeOverlap(const Box& first, const Box& second) {
    ClipToBoxes(overlap, first, second);
}

void CBattleManagerBase::IncludeOverlap(const FloatBox& first, const FloatBox& second) {
    ClipToBoxes(overlap, first, second);
}

void CBattleManagerBase::WorldBox(Character* player, const Box& box, FloatBox& result) {
    if (player->direction == 1) {
        result.x1 = player->position.x + box.x1;
        result.x2 = player->position.x + box.x2;
    } else {
        result.x1 = player->position.x - box.x2;
        result.x2 = player->position.x - box.x1;
    }
    result.y1 = box.y1 - player->position.y;
    result.y2 = box.y2 - player->position.y;
}

// All four rounded differences must have their sign bits set. A strict
// floating-point comparison behaves differently for negative zero.
int CBattleManagerBase::Intersect(const FloatBox& first, const FloatBox& second) {
    FloatBox delta;
    delta.x1 = second.x1 - first.x2;
    delta.x2 = first.x1 - second.x2;
    delta.y1 = second.y1 - first.y2;
    delta.y2 = first.y1 - second.y2;
    unsigned int bits[4];
    std::memcpy(bits, &delta, sizeof(bits));
    if ((bits[3] & bits[1] & bits[2] & bits[0]) & 0x80000000u) {
        IncludeOverlap(first, second);
        return 1;
    }
    return 0;
}

// The two edge vectors start at the left endpoint. Their y components
// give the top and bottom extrema relative to this endpoint.
static inline void Bounds(const Box& box, const BoxEdges& edges, Box& result) {
    result.x1 = box.x1;
    result.x2 = box.x2;
    result.y1 = box.y1 + edges.upper_y;
    result.y2 = box.y1 + edges.lower_y;
}

void CBattleManagerBase::IncludeOverlap(const Box& first, const BoxEdges& edges,
                                        const Box& second) {
    Box bounds;
    Bounds(first, edges, bounds);
    IncludeOverlap(bounds, second);
}

void CBattleManagerBase::IncludeOverlap(const Box& first, const BoxEdges& first_edges,
                                        const Box& second, const BoxEdges& second_edges) {
    Box a, b;
    Bounds(first, first_edges, a);
    Bounds(second, second_edges, b);
    IncludeOverlap(a, b);
}

void CBattleManagerBase::CreateContactEffect(short id, char direction) {
    float x = float(overlap.x1 + overlap.x2);
    float y = float(overlap.y1 + overlap.y2);
    g_EffectManager->Create(id, float(x * 0.5), float(-y * 0.5), direction, 1, 0);
}
