#include "battle/battle_manager.h"

// Each projection must be nonpositive. Subtracting one before the
// arithmetic shift keeps points on the boundary inside.
int CBattleManagerBase::Contains(const Box& box, const BoxEdges& edges, int x, int y) {
    return ((edges.upper_x * (box.x1 - x) + edges.upper_y * (box.y1 - y) - 1) >> 31) &
           ((edges.upper_x * (x - box.x2) + edges.upper_y * (y - box.y2) - 1) >> 31) &
           ((edges.lower_x * (box.x1 - x) + edges.lower_y * (box.y1 - y) - 1) >> 31) &
           ((edges.lower_x * (x - box.x2) + edges.lower_y * (y - box.y2) - 1) >> 31);
}

// Opposite signs mean the endpoints straddle the other line. Zero is
// grouped with positive values, so reversing an edge can change a tie.
int CBattleManagerBase::Crosses(int ax, int ay, int bx, int by, int cx, int cy, int dx, int dy) {
    return ((((ax - cx) * (dy - cy) - (ay - cy) * (dx - cx)) ^
             ((bx - cx) * (dy - cy) - (by - cy) * (dx - cx))) >> 31) &
           ((((cx - ax) * (by - ay) - (cy - ay) * (bx - ax)) ^
             ((dx - ax) * (by - ay) - (dy - ay) * (bx - ax))) >> 31);
}

int CBattleManagerBase::Intersect(const Box& a, const BoxEdges& u, const Box& b, const BoxEdges& v) {
    if (((a.y1 + u.upper_y - b.y1 - v.lower_y) & (b.y1 + v.upper_y - a.y1 - u.lower_y) &
         (b.x1 - a.x2) & (a.x1 - b.x2)) & 0x80000000u) {
        if (Contains(b, v, a.x1, a.y1) || Contains(a, u, b.x1, b.y1)) {
            IncludeOverlap(a, u, b, v);
            return 1;
        }
        // Compare all four edges with the other four. Expanding the
        // comparisons lets VC8 reuse corner coordinates across calls.
        if (Crosses(a.x1, a.y1, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x1, b.y1, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x1, a.y1, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x1, b.y1, b.x1 + v.lower_x, b.y1 + v.lower_y) ||
            Crosses(a.x1, a.y1, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x2, b.y2, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x1, a.y1, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x2, b.y2, b.x1 + v.lower_x, b.y1 + v.lower_y) ||

            Crosses(a.x1, a.y1, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x1, b.y1, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x1, a.y1, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x1, b.y1, b.x1 + v.lower_x, b.y1 + v.lower_y) ||
            Crosses(a.x1, a.y1, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x2, b.y2, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x1, a.y1, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x2, b.y2, b.x1 + v.lower_x, b.y1 + v.lower_y) ||

            Crosses(a.x2, a.y2, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x1, b.y1, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x2, a.y2, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x1, b.y1, b.x1 + v.lower_x, b.y1 + v.lower_y) ||
            Crosses(a.x2, a.y2, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x2, b.y2, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x2, a.y2, a.x1 + u.upper_x, a.y1 + u.upper_y,
                    b.x2, b.y2, b.x1 + v.lower_x, b.y1 + v.lower_y) ||

            Crosses(a.x2, a.y2, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x1, b.y1, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x2, a.y2, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x1, b.y1, b.x1 + v.lower_x, b.y1 + v.lower_y) ||
            Crosses(a.x2, a.y2, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x2, b.y2, b.x1 + v.upper_x, b.y1 + v.upper_y) ||
            Crosses(a.x2, a.y2, a.x1 + u.lower_x, a.y1 + u.lower_y,
                    b.x2, b.y2, b.x1 + v.lower_x, b.y1 + v.lower_y)) {
            IncludeOverlap(a, u, b, v);
            return 1;
        }
    }
    return 0;
}
