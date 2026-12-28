#include "battle/battle_manager.h"

int CBattleManagerBase::Intersect(const Box& diagonal, const BoxEdges& edges, const Box& box) {
    if (!(((diagonal.y1 + edges.upper_y - box.y2) & (box.y1 - diagonal.y1 - edges.lower_y) &
         (diagonal.x1 - box.x2) & (box.x1 - diagonal.x2)) & 0x80000000u))
        return 0;
    if ((box.y2 - diagonal.y1) * edges.upper_x - (box.x2 - diagonal.x1) * edges.upper_y < 0)
        return 0;
    if ((box.x2 - diagonal.x1) * edges.lower_y - (box.y1 - diagonal.y1) * edges.lower_x < 0)
        return 0;
    if ((box.x1 - diagonal.x2) * edges.lower_y - (box.y2 - diagonal.y2) * edges.lower_x > 0)
        return 0;
    if ((box.y1 - diagonal.y2) * edges.upper_x - (box.x1 - diagonal.x2) * edges.upper_y > 0)
        return 0;
    IncludeOverlap(diagonal, edges, box);
    return 1;
}
