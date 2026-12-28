#include "battle/battle_manager.h"
#include "fighters/character_object.h"
#include "game/battle_health.h"

typedef CharacterFrameData Frame;

void CBattleManagerBase::ResolveAttacks() {
    for (int i = 0; i < 2; ++i) {
        attackers[i].clear();
        targets[i].clear();
        projectiles[i].clear();
        hp_delta[i] = 0;
        card_delta[i] = 0;
    }

    // Snapshot both sides before resolving contact. A reflected shot stays
    // in the original owner's list but is sorted by its current controller.
    for (int i = 0; i < 2; ++i) {
        players[i]->UpdateCollision();
        players[i]->knockout_snapshot = players[i]->knocked_out;
        typedef std::list<CharacterObject*>::iterator Iterator;
        for (Iterator it = players[i]->objects->Active().begin(),
                      end = players[i]->objects->Active().end(); it != end; ++it) {
            int side = (*it)->controller->player_index;
            int hits = (*it)->attack_frame->hitboxes.size();
            int hurts = (*it)->attack_frame->hurtboxes.size();
            if ((*it)->extra_box) {
                ++hits;
                if ((*it)->attack_frame->frame_flags & CharacterFrameData::kExtraHurtbox)
                    ++hurts;
            }
            if ((*it)->parent) {
                (*it)->UpdateCollision();
                if (hurts)
                    targets[side].push_back(*it);
            } else if (hits && !(*it)->collision && (*it)->collision_limit > 0) {
                (*it)->UpdateCollision();
                attackers[side].push_back(*it);
                if (hurts)
                    targets[side].push_back(*it);
                projectiles[side].push_back(*it);
            } else if (hurts) {
                (*it)->UpdateCollision();
                targets[side].push_back(*it);
                projectiles[side].push_back(*it);
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        if (players[i]->snapshot.hit_count && !players[i]->collision &&
            players[i]->collision_limit > 0) {
            attackers[i].push_back(players[i]);
            projectiles[i].push_back(players[i]);
        }
    }

    ResolveObjectClashes();
    ResolveObjectHits();

    for (int i = 0; i < 2; ++i) {
        Character* target = players[i]->opponent;
        for (Contacts::iterator it = attackers[i].begin(), end = attackers[i].end();
             it != end; ++it) {
            HitCharacter(*it, target);
            if ((*it)->snapshot.frame->attack_flags & Frame::kHitOwnSide)
                HitCharacter(*it, players[i]);
        }
    }

    // Apply drains only after the last attack, preserving double knockouts.
    for (int i = 0; i < 2; ++i) {
        if (!players[i]->knocked_out)
            players[i]->hp = AdjustedHp(players[i], static_cast<short>(hp_delta[i]));
        if (card_delta[i] < 0)
            players[i]->SpendCardGauge(-card_delta[i]);
    }
}
