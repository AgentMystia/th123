#pragma once

#include "layout.h"

// An ordinary box stores its top-left and bottom-right corners. For a rotated box,
// the two points are opposite corners ordered from left to right instead.
struct Box {
    int x1;
    int y1;
    int x2;
    int y2;

    int Width() const {
        return x2 - x1;
    }

    int Height() const {
        return y2 - y1;
    }
};

// Offsets from the left endpoint to the remaining two corners.
struct BoxEdges {
    int upper_x;
    int upper_y;
    int lower_x;
    int lower_y;
};

TH123_SIZE(Box, 0x10);
TH123_SIZE(BoxEdges, 0x10);

// Extra boxes are appended after the boxes supplied by the current frame.
struct ExtraBox {
    Box box;
    short angle;
    short pivot_x;
    short pivot_y;
};

TH123_OFFSET(ExtraBox, angle, 0x10);

class CharacterFrameData;
class CharacterPatternData;

// The battle step compares the saved state of each object, including its world-space boxes.
struct CollisionSnapshot {
    enum { kMaxBoxes = 5 };

    short hp;
    int collision;
    char collision_limit;
    CharacterFrameData* frame;
    CharacterPatternData* pattern;
    short action;
    char direction;
    char hit_count;
    char hurt_count;
    Box hurtboxes[kMaxBoxes];
    Box hitboxes[kMaxBoxes];
    BoxEdges hit_edge_storage[kMaxBoxes];
    BoxEdges hurt_edge_storage[kMaxBoxes];
    Box pushbox_storage;
    BoxEdges* hit_edges[kMaxBoxes];
    BoxEdges* hurt_edges[kMaxBoxes];
    Box* pushbox;
};

TH123_SIZE(CollisionSnapshot, 0x198);
TH123_OFFSET(CollisionSnapshot, hitboxes, 0x6c);
TH123_OFFSET(CollisionSnapshot, hit_edges, 0x16c);
TH123_OFFSET(CollisionSnapshot, pushbox, 0x194);
