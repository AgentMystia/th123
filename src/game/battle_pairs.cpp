#include "battle/battle_manager.h"
#include "battle/attack_object.h"

namespace {

__forceinline int Overlap(CBattleManagerBase& battle, const Box& first, const Box& second) {
    if (((second.y1 - first.y2) & (first.y1 - second.y2) &
         (first.x1 - second.x2) & (second.x1 - first.x2)) & 0x80000000u) {
        battle.IncludeOverlap(first, second);
        return 1;
    }
    return 0;
}

} // namespace

// The two passes accumulate every pair that intersects, even when the
// first pair has already hit. Separate loops keep the source array and
// the live edge pointer in the same registers as the VC8 build.
int CBattleManagerBase::OverlapAttack(AttackObject* first, AttackObject* second) {
    CollisionSnapshot& a = first->snapshot;
    CollisionSnapshot& b = second->snapshot;
    int result = 0;
    for (char i = 0; i < a.hit_count; ++i) {
        if (a.hit_edges[i]) {
            for (char j = 0; j < b.hurt_count; ++j) {
                if (b.hurt_edges[j]) {
                    result |= Intersect(a.hitboxes[i], *a.hit_edges[i],
                                        b.hurtboxes[j], *b.hurt_edges[j]);
                } else {
                    result |= Intersect(a.hitboxes[i], *a.hit_edges[i], b.hurtboxes[j]);
                }
            }
        } else {
            for (char j = 0; j < b.hurt_count; ++j) {
                if (b.hurt_edges[j]) {
                    result |= Intersect(b.hurtboxes[j], *b.hurt_edges[j], a.hitboxes[i]);
                } else {
                    result |= Overlap(*this, a.hitboxes[i], b.hurtboxes[j]);
                }
            }
        }
    }
    return result;
}

int CBattleManagerBase::OverlapHurtboxes(AttackObject* first, AttackObject* second) {
    CollisionSnapshot& a = first->snapshot;
    CollisionSnapshot& b = second->snapshot;
    int result = 0;
    for (char i = 0; i < a.hurt_count; ++i) {
        if (a.hurt_edges[i]) {
            for (char j = 0; j < b.hurt_count; ++j) {
                if (b.hurt_edges[j]) {
                    result |= Intersect(a.hurtboxes[i], *a.hurt_edges[i],
                                        b.hurtboxes[j], *b.hurt_edges[j]);
                } else {
                    result |= Intersect(a.hurtboxes[i], *a.hurt_edges[i], b.hurtboxes[j]);
                }
            }
        } else {
            for (char j = 0; j < b.hurt_count; ++j) {
                if (b.hurt_edges[j]) {
                    result |= Intersect(b.hurtboxes[j], *b.hurt_edges[j], a.hurtboxes[i]);
                } else {
                    result |= Overlap(*this, a.hurtboxes[i], b.hurtboxes[j]);
                }
            }
        }
    }
    return result;
}

int CBattleManagerBase::OverlapPushbox(AttackObject* attacker, AttackObject* target) {
    CollisionSnapshot& a = attacker->snapshot;
    int result = 0;
    if (!target->snapshot.pushbox)
        return 0;
    for (char i = 0; i < a.hit_count; ++i) {
        BoxEdges* edges = a.hit_edges[i];
        if (edges)
            result |= Intersect(a.hitboxes[i], *edges, *target->snapshot.pushbox);
        else
            result |= Overlap(*this, a.hitboxes[i], *target->snapshot.pushbox);
    }
    return result;
}
