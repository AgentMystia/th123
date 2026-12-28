#include "battle/battle_manager.h"
#include "battle/character.h"

typedef CharacterFrameData Frame;

static __forceinline bool CanClash(CBattleManagerBase::Contacts::iterator& it) {
    return !((*it)->snapshot.frame->frame_flags & Frame::kDestructible) &&
           (*it)->snapshot.collision_limit > 0 &&
           !((*it)->snapshot.frame->frame_flags & Frame::kReflector);
}

// Same-side contacts are opt-in. Opposing shots are compared once per pair.
void CBattleManagerBase::ResolveObjectClashes() {
    typedef Contacts::iterator Iterator;
    for (int i = 0; i < 2; ++i) {
        for (Iterator first = targets[i].begin(), end = targets[i].end(); first != end; ++first) {
            if (!((*first)->snapshot.frame->attack_flags & Frame::kHitOwnSide))
                continue;
            if (!CanClash(first))
                continue;
            for (Iterator next = targets[i].begin(), last = targets[i].end();
                 next != last; ++next) {
                if (!CanClash(next))
                    continue;
                if (*next != *first)
                    Clash(*first, *next);
            }
        }
    }
    for (Iterator first = targets[0].begin(), end = targets[0].end(); first != end; ++first) {
        if (!CanClash(first))
            continue;
        for (Iterator next = targets[1].begin(), last = targets[1].end(); next != last; ++next) {
            if (!CanClash(next))
                continue;
            Clash(*first, *next);
        }
    }
}

void CBattleManagerBase::ResolveObjectHits() {
    typedef Contacts::iterator Iterator;
    for (int i = 0; i < 2; ++i) {
        int side = players[i]->player_index;
        for (Iterator it = projectiles[side].begin(), end = projectiles[side].end();
             it != end; ++it) {
            if ((*it)->collision || (*it)->collision_limit <= 0)
                continue;
            int other = players[i]->opponent->player_index;
            for (Iterator target = targets[other].begin(), last = targets[other].end();
                 target != last; ++target) {
                if (!ReflectGroup(*it, *target))
                    DamageGroup(*it, *target);
            }
            if ((*it)->snapshot.frame->attack_flags & Frame::kHitOwnSide) {
                for (Iterator target = targets[side].begin(), last = targets[side].end();
                     target != last; ++target) {
                    if (*it != *target && !ReflectGroup(*it, *target))
                        DamageGroup(*it, *target);
                }
            }
        }
    }
}
