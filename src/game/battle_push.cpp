#include "battle/battle_manager.h"
#include "battle/character.h"

// Keep the first fighter at each wall until that fighter moves away.
static char m_LeftWallPlayer = -1;
static char m_RightWallPlayer = -1;

static __forceinline void ReleaseWall(char& owner, const char* walls, char side) {
    if (owner == 0) {
        if (walls[0] != side)
            owner = -1;
    } else if (owner == 1) {
        if (walls[1] != side)
            owner = -1;
    }
}

static __forceinline void ClaimWall(char& owner, const char* walls, char side) {
    if (walls[0] == side && owner < 0)
        owner = 0;
    else if (walls[1] == side && owner < 0)
        owner = 1;
}

void CBattleManagerBase::ResolvePush() {
    players[0]->push_x = 0;
    players[1]->push_x = 0;
    if (!players[0]->attack_frame->pushbox || !players[1]->attack_frame->pushbox)
        return;

    // Closing speed excludes recoil. The velocities used for separation
    // also include the recoil applied by the opposing fighter.
    float speed0 = players[0]->movement_scale.x * players[0]->speed.x;
    float speed1 = players[1]->movement_scale.x * players[1]->speed.x;
    float move0 = (players[1]->recoil_x + players[0]->speed.x) * players[0]->movement_scale.x;
    float move1 = (players[0]->recoil_x + players[1]->speed.x) * players[1]->movement_scale.x;
    char walls[2];
    walls[0] = players[0]->WallDirection();
    walls[1] = players[1]->WallDirection();

    ReleaseWall(m_RightWallPlayer, walls, -1);
    ReleaseWall(m_LeftWallPlayer, walls, 1);

    ClaimWall(m_RightWallPlayer, walls, -1);
    ClaimWall(m_LeftWallPlayer, walls, 1);

    FloatBox a, b;
    WorldBox(players[0], *players[0]->attack_frame->pushbox, a);
    WorldBox(players[1], *players[1]->attack_frame->pushbox, b);
    if (!Intersect(a, b))
        return;
    ResetOverlap();

    if (walls[0] == -1 && m_RightWallPlayer == 0) {
        players[1]->position.x -= b.x2 - a.x1 - 1.0;
        if (move0 * players[0]->direction + move1 * players[1]->direction >= 0 &&
            move1 * players[1]->direction >= 0) {
            players[0]->push_x = -move0;
            players[1]->push_x = -move1;
        }
        return;
    }
    if (walls[1] == -1 && m_RightWallPlayer == 1) {
        players[0]->position.x -= a.x2 - b.x1 - 1.0;
        if (move1 * players[1]->direction + move0 * players[0]->direction >= 0 &&
            move0 * players[0]->direction >= 0) {
            players[0]->push_x = -move0;
            players[1]->push_x = -move1;
        }
        return;
    }
    if (walls[1] == 1 && m_LeftWallPlayer == 1) {
        players[0]->position.x += b.x2 - a.x1 - 1.0;
        if (move1 * players[1]->direction + move0 * players[0]->direction <= 0 &&
            move0 * players[0]->direction <= 0) {
            players[0]->push_x = -move0;
            players[1]->push_x = -move1;
        }
        return;
    }
    if (walls[0] == 1 && m_LeftWallPlayer == 0) {
        players[1]->position.x += a.x2 - b.x1 - 1.0;
        if (move0 * players[0]->direction + move1 * players[1]->direction <= 0 &&
            move1 * players[1]->direction <= 0) {
            players[0]->push_x = -move0;
            players[1]->push_x = -move1;
        }
        return;
    }

    // Away from the walls, split the excess overlap evenly, keeping one
    // pixel of contact. A blocked step only cancels that player's half.
    // Compare the sums of the endpoints, breaking ties by vertical center.
    float average;
    if (a.x1 + a.x2 > b.x1 + b.x2 ||
        (a.x1 + a.x2 == b.x1 + b.x2 && a.y1 + a.y2 < b.y1 + b.y2)) {
        float delta = b.x2 - a.x1 - 1.0;
        if (delta < 0)
            delta = 0;
        if (!players[0]->StepBlocked(delta * 0.5))
            players[0]->position.x += delta * 0.5;
        if (!players[1]->StepBlocked(-delta * 0.5))
            players[1]->position.x -= delta * 0.5;
        if (players[0]->direction * speed0 <= players[1]->direction * speed1) {
            average = (move0 * players[0]->direction + move1 * players[1]->direction) * 0.5;
            move0 = average * players[0]->direction;
            move1 = average * players[1]->direction;
            // Only this ordering subtracts the unscaled speeds.
            players[0]->push_x = move0 - players[0]->speed.x;
            players[1]->push_x = move1 - players[1]->speed.x;
        }
    } else {
        float delta = a.x2 - b.x1 - 1.0;
        if (delta < 0)
            delta = 0;
        if (!players[0]->StepBlocked(-delta * 0.5))
            players[0]->position.x -= delta * 0.5;
        if (!players[1]->StepBlocked(delta * 0.5))
            players[1]->position.x += delta * 0.5;
        if (speed1 * players[1]->direction <= speed0 * players[0]->direction) {
            average = (move0 * players[0]->direction + move1 * players[1]->direction) * 0.5;
            move0 = average * players[0]->direction;
            move1 = average * players[1]->direction;
            players[0]->push_x = move0 - speed0;
            players[1]->push_x = move1 - speed1;
        }
    }
}
