#pragma once

#include "layout.h"

#include <deque>

// The deck editor uses these IDs directly as signed keys. Replay input
// words are a separate, unsigned type even though both occupy two bytes.
typedef std::deque<short> CardDeck;

TH123_SIZE(CardDeck, 0x14);
