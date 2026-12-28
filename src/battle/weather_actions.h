#pragma once

// The twenty-two ten-ID groups share a slot layout. Group 200 and group 270
// both track weather 16, so a weather ID cannot be inferred from the group.
#define TH123_WEATHER_CASES(layer) \
    case 100 + layer: case 110 + layer: case 120 + layer: case 130 + layer: case 140 + layer: \
    case 150 + layer: case 160 + layer: case 170 + layer: case 180 + layer: case 190 + layer: \
    case 200 + layer: case 210 + layer: case 220 + layer: case 230 + layer: case 240 + layer: \
    case 250 + layer: case 260 + layer: case 270 + layer: case 280 + layer: case 290 + layer: \
    case 300 + layer: case 310 + layer
